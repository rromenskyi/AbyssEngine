#include "HeroSync.h"
#include "../util/Random.h"
#include "../util/Socket.h"
#include "HeroVault.h"
#include "Logging.h"
#include "Message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUESTION         0x3F534241U
#define ANSWER           0x21534241U
#define PAIRING_INTERVAL 1500 // Milliseconds between two questions
#define MENU_INTERVAL    4000
#define GAME_INTERVAL    20000
#define SWEEP_QUESTIONS  4 // Every so many questions go to each address
#define MAX_PEERS        (SYNC_MAX_DEVICES * 2)
#define MAX_TRIES        5     // Of wrong codes, then there is another one
#define CODE_TIME        15000 // To find the device with the code that was entered
#define PACKETS_A_FRAME  16
#define GOODBYE_TIME     1500
#define GOODBYE_STEP     10
#define REFUSED_TIME     500 // To deliver the reason
#define MAX_PATH_LENGTH  4200

typedef struct HeroSync {
    SyncHome  home;
    char      path[MAX_PATH_LENGTH];
    uint16_t  port;
    uint32_t  instance; // Of this program, to recognize the own answers
    bool      listening;
    Socket   *listener; // NULL if there is no network
    Socket   *answers;
    Socket   *questions;
    uint64_t  ask_time;
    int       asked;
    SyncPeer *peers[MAX_PEERS];
    uint64_t  ended[MAX_PEERS];   // Time since a peer stopped to work
    bool      dropped[MAX_PEERS]; // It has to go
    int       peer_count;
    bool      pairing; // The page with the code is open
    int       tries;
    char      entered[SYNC_CODE_LENGTH + 1];
    uint64_t  entered_time;
    char      news[96];
} HeroSync;

static HeroSync *sync_singleton = NULL;

static int HeroSync__Send(void *context, const void *data, size_t size) { return Socket_Send(context, data, size); }

static int HeroSync__Receive(void *context, void *data, size_t size) { return Socket_Receive(context, data, size); }

static void HeroSync__Close(void *context) {
    Socket *socket = context;
    Socket_Destroy(&socket);
}

static void HeroSync__Listen(HeroSync *sync) {
    // Another copy of the program on this computer may have the port, then that one is found instead
    sync->listener  = Socket_Listen(sync->port);
    sync->answers   = sync->listener == NULL ? NULL : Socket_OpenPackets(sync->port);
    sync->questions = Socket_OpenPackets(0);
    sync->ask_time  = 0;
    sync->listening = true;
}

static void HeroSync__StopListening(HeroSync *sync) {
    Socket_Destroy(&sync->listener);
    Socket_Destroy(&sync->answers);
    Socket_Destroy(&sync->questions);
    sync->listening = false;
}

static void HeroSync__SaveSettings(const HeroSync *sync) {
    if (!SyncHome_Save(&sync->home, sync->path)) {
        LOG_ERROR("Could not write '%s'", sync->path);
    }
}

static void HeroSync__CreateDevice(HeroSync *sync) {
    while (sync->home.device == 0 && Random_Fill(&sync->home.device, sizeof(sync->home.device))) {
    }
    HeroSave_SetDevice(sync->home.device);
    HeroSync__SaveSettings(sync);
}

void HeroSync_CreateSingleton(const char *settings_path, uint16_t port) {
    sync_singleton = calloc(1, sizeof(HeroSync));
    FAIL_IF_NULL(sync_singleton);
    HeroSync *sync = sync_singleton;
    sync->port     = port;
    snprintf(sync->path, sizeof(sync->path), "%s", settings_path);
    Random_Fill(&sync->instance, sizeof(sync->instance));
    Socket_GetDeviceName(sync->home.name, sizeof(sync->home.name));
    if (SyncHome_Load(&sync->home, settings_path)) {
        HeroSave_SetDevice(sync->home.device);
    } else {
        HeroSync__CreateDevice(sync);
    }
}

static bool HeroSync__IsActive(const HeroSync *sync) { return sync->home.paired || sync->home.code[0] != '\0'; }

static void HeroSync__AddPeer(HeroSync *sync, Socket *socket, bool caller, const char *code) {
    const Link link = {socket, HeroSync__Send, HeroSync__Receive, HeroSync__Close};
    SyncPeer  *peer = sync->peer_count < MAX_PEERS ? SyncPeer_Create(&link, &sync->home, caller, code) : NULL;
    if (peer == NULL) {
        Socket_Destroy(&socket);
        return;
    }
    sync->ended[sync->peer_count]   = 0;
    sync->dropped[sync->peer_count] = false;
    sync->peers[sync->peer_count++] = peer;
}

static void HeroSync__RemovePeer(HeroSync *sync, int index) {
    SyncPeer_Destroy(&sync->peers[index]);
    sync->peer_count--;
    sync->peers[index]   = sync->peers[sync->peer_count];
    sync->ended[index]   = sync->ended[sync->peer_count];
    sync->dropped[index] = sync->dropped[sync->peer_count];
}

// The devices of one player recognize each other by this. It does not tell the key.
static uint32_t HeroSync__GetGroup(const HeroSync *sync) {
    uint8_t sign[SHA256_SIZE];
    if (!sync->home.paired) {
        return 0;
    }
    Sha256_Sign(sync->home.key, SHA256_SIZE, "group", 5, sign);
    return ((uint32_t)sign[0] << 24) | ((uint32_t)sign[1] << 16) | ((uint32_t)sign[2] << 8) | sign[3];
}

static Message HeroSync__CreatePacket(const HeroSync *sync, uint32_t kind) {
    Message result = {0};
    Message_WriteU32(&result, kind);
    Message_WriteU32(&result, sync->home.device);
    Message_WriteU32(&result, sync->instance);
    Message_WriteU32(&result, HeroSync__GetGroup(sync));
    Message_WriteU8(&result, sync->home.code[0] != '\0');
    return result;
}

static void HeroSync__Answer(HeroSync *sync) {
    char     address[SOCKET_ADDRESS_LENGTH];
    uint16_t port;
    for (int i = 0; i < PACKETS_A_FRAME && sync->answers != NULL; i++) {
        Message   message = {0};
        const int size    = Socket_ReceivePacket(sync->answers, message.data, sizeof(message.data), address, &port);
        if (size <= 0) {
            return;
        }
        message.size = (size_t)size;
        if (Message_ReadU32(&message) != QUESTION) {
            continue;
        }
        Message_ReadU32(&message);
        if (Message_ReadU32(&message) != sync->instance && !message.broken) {
            const Message answer = HeroSync__CreatePacket(sync, ANSWER);
            Socket_SendPacket(sync->answers, address, port, answer.data, answer.size);
        }
    }
}

static bool HeroSync__HasDevice(const HeroSync *sync, uint32_t device) {
    for (int i = 0; i < sync->peer_count; i++) {
        const SyncState state = SyncPeer_GetState(sync->peers[i]);
        if (state == SYNC_STATE_GREETING ||
            (state == SYNC_STATE_OPEN && SyncPeer_GetDevice(sync->peers[i]) == device)) {
            return true;
        }
    }
    return false;
}

static void HeroSync__ReadAnswers(HeroSync *sync) {
    char     address[SOCKET_ADDRESS_LENGTH];
    uint16_t port;
    for (int i = 0; i < PACKETS_A_FRAME && sync->questions != NULL; i++) {
        Message   message = {0};
        const int size    = Socket_ReceivePacket(sync->questions, message.data, sizeof(message.data), address, &port);
        if (size <= 0) {
            return;
        }
        message.size            = (size_t)size;
        const uint32_t kind     = Message_ReadU32(&message);
        const uint32_t device   = Message_ReadU32(&message);
        const uint32_t instance = Message_ReadU32(&message);
        const uint32_t group    = Message_ReadU32(&message);
        const bool     waits    = Message_ReadU8(&message) != 0;
        if (kind != ANSWER || port != sync->port || message.broken || instance == sync->instance) {
            continue;
        }
        const bool pairs = waits && sync->entered[0] != '\0';
        const bool known = sync->home.paired && group == HeroSync__GetGroup(sync) && !HeroSync__HasDevice(sync, device);
        Socket    *socket = pairs || known ? Socket_Connect(address, sync->port) : NULL;
        if (socket != NULL) {
            HeroSync__AddPeer(sync, socket, true, pairs ? sync->entered : NULL);
        }
        if (pairs) {
            sync->entered[0] = '\0'; // Only one of them, otherwise wrong codes would count for all
        }
    }
}

static void HeroSync__Ask(HeroSync *sync, uint64_t delta) {
    sync->ask_time = sync->ask_time > delta ? sync->ask_time - delta : 0;
    if (sync->ask_time > 0 || sync->questions == NULL) {
        return;
    }
    const Message question = HeroSync__CreatePacket(sync, QUESTION);
    Socket_SendPacket(sync->questions, NULL, sync->port, question.data, question.size);
    Socket_SendPacket(sync->questions, "127.0.0.1", sync->port, question.data, question.size); // Not always included
    if (sync->asked++ % SWEEP_QUESTIONS == 0) {
        Socket_SendPacketToEach(sync->questions, sync->port, question.data, question.size);
    }
    sync->ask_time =
        sync->home.code[0] != '\0' ? PAIRING_INTERVAL : (sync->home.in_game ? GAME_INTERVAL : MENU_INTERVAL);
}

static void HeroSync__CreateCode(HeroSync *sync) {
    uint32_t number = 0;
    Random_Fill(&number, sizeof(number));
    snprintf(sync->home.code, sizeof(sync->home.code), "%06u", (unsigned)(number % 1000000));
    sync->tries = 0;
}

// Both may have called each other. The connection that the smaller number has opened remains.
static bool HeroSync__IsDouble(const HeroSync *sync, int index) {
    const SyncPeer *peer   = sync->peers[index];
    const uint32_t  device = SyncPeer_GetDevice(peer);
    const bool      wanted = SyncPeer_IsCaller(peer) == (sync->home.device < device);
    for (int i = 0; i < sync->peer_count; i++) {
        if (i != index && SyncPeer_GetState(sync->peers[i]) == SYNC_STATE_OPEN &&
            SyncPeer_GetDevice(sync->peers[i]) == device &&
            (!wanted || (i < index && SyncPeer_IsCaller(sync->peers[i]) == SyncPeer_IsCaller(peer)))) {
            return true;
        }
    }
    return false;
}

static void HeroSync__SetNews(HeroSync *sync, const char *text) {
    snprintf(sync->news, sizeof(sync->news), "%s", text);
}

// Something happened to a connection for the first time
static void HeroSync__HandleEnd(HeroSync *sync, const SyncPeer *peer) {
    const bool pairing = SyncPeer_IsPairing(peer);
    switch (SyncPeer_GetState(peer)) {
    case SYNC_STATE_REFUSED:
        if (pairing && SyncPeer_IsCaller(peer)) {
            HeroSync__SetNews(sync, "The code is wrong. Look at the other device again");
        } else if (pairing && sync->home.code[0] != '\0' && ++sync->tries >= MAX_TRIES) {
            HeroSync__CreateCode(sync);
        }
        break;
    case SYNC_STATE_OTHER_VERSION:
        HeroSync__SetNews(sync, "The other device has another version. Update both of them");
        break;
    case SYNC_STATE_SAME_DEVICE:
        LOG_WARN("Another device has the same number, so this one gets a new one");
        sync->home.device = 0;
        HeroSync__CreateDevice(sync);
        break;
    default:
        if (pairing && SyncPeer_IsCaller(peer)) {
            HeroSync__SetNews(sync, "The connection is gone. Try it again");
        }
        break;
    }
}

static void HeroSync__UpdatePeers(HeroSync *sync, uint64_t delta) {
    for (int i = sync->peer_count - 1; i >= 0; i--) {
        SyncPeer *peer = sync->peers[i];
        SyncPeer_Update(peer, delta);
        const SyncState state = SyncPeer_GetState(peer);
        if (SyncPeer_TakePaired(peer)) {
            HeroSync__SaveSettings(sync);
            if (sync->pairing) {
                HeroSync__CreateCode(sync); // Each code is for one device
            }
            for (int k = 0; k < sync->peer_count; k++) { // They may have another key now, and come back if not
                sync->dropped[k] = k != i;
            }
            snprintf(sync->news, sizeof(sync->news), "Connected with %s", SyncPeer_GetName(peer));
            LOG_INFO("Paired with another device");
        }
        if (state == SYNC_STATE_OPEN && HeroSync__IsDouble(sync, i)) {
            HeroSync__RemovePeer(sync, i);
        } else if (state != SYNC_STATE_OPEN && state != SYNC_STATE_GREETING) {
            if (sync->ended[i] == 0) {
                HeroSync__HandleEnd(sync, peer);
            }
            sync->ended[i] += delta + 1;
            if (sync->ended[i] > REFUSED_TIME || state == SYNC_STATE_LOST) {
                HeroSync__RemovePeer(sync, i);
            }
        }
    }
    for (int i = sync->peer_count - 1; i >= 0; i--) {
        if (sync->dropped[i]) {
            HeroSync__RemovePeer(sync, i);
        }
    }
}

void HeroSync_Update(uint64_t delta) {
    HeroSync *sync = sync_singleton;
    if (sync == NULL) {
        return;
    }
    // Nobody is bothered with questions of the system about the network before it is needed
    if (HeroSync__IsActive(sync) != sync->listening) {
        sync->listening ? HeroSync__StopListening(sync) : HeroSync__Listen(sync);
    }
    if (!sync->listening) {
        return;
    }
    Socket *socket;
    while (sync->listener != NULL && (socket = Socket_Accept(sync->listener)) != NULL) {
        HeroSync__AddPeer(sync, socket, false, NULL);
    }
    HeroSync__Answer(sync);
    HeroSync__Ask(sync, delta);
    HeroSync__ReadAnswers(sync);
    HeroSync__UpdatePeers(sync, delta);
    if (sync->entered[0] != '\0') {
        sync->entered_time += delta;
        if (sync->entered_time > CODE_TIME) {
            sync->entered[0] = '\0';
            HeroSync__SetNews(sync, "No device found. Open this page on the other one, too");
        }
    }
}

void HeroSync_Flush(void) {
    HeroSync *sync  = sync_singleton;
    bool      waits = sync != NULL && sync->peer_count > 0;
    for (int time = 0; time < GOODBYE_TIME && waits; time += GOODBYE_STEP) {
        HeroSync__UpdatePeers(sync, GOODBYE_STEP);
        waits = false;
        for (int i = 0; i < sync->peer_count; i++) {
            waits |= SyncPeer_GetState(sync->peers[i]) == SYNC_STATE_OPEN && !SyncPeer_IsSettled(sync->peers[i]);
        }
        Socket_Wait(GOODBYE_STEP);
    }
}

void HeroSync_DestroySingleton(void) {
    HeroSync *sync = sync_singleton;
    if (sync == NULL) {
        return;
    }
    HeroSync_EndGame();
    HeroSync_Flush();
    while (sync->peer_count > 0) {
        HeroSync__RemovePeer(sync, sync->peer_count - 1);
    }
    HeroSync__StopListening(sync);
    SyncHome_Clear(&sync->home);
    free(sync);
    sync_singleton = NULL;
}

void HeroSync_Restart(void) {
    HeroSync *sync = sync_singleton;
    if (sync == NULL) {
        return;
    }
    while (sync->peer_count > 0) {
        HeroSync__RemovePeer(sync, sync->peer_count - 1);
    }
    HeroSync__StopListening(sync); // The next update begins again
}

bool HeroSync_IsPaired(void) { return sync_singleton != NULL && sync_singleton->home.paired; }

bool HeroSync_Forget(void) {
    HeroSync *sync = sync_singleton;
    if (sync == NULL || !sync->home.paired) {
        return false;
    }
    while (sync->peer_count > 0) {
        HeroSync__RemovePeer(sync, sync->peer_count - 1);
    }
    sync->home.paired = false;
    memset(sync->home.key, 0, sizeof(sync->home.key));
    HeroSync__SaveSettings(sync);
    HeroSync__SetNews(sync, "This device is on its own now");
    return true;
}

int HeroSync_GetDevices(SyncDevice devices[SYNC_MAX_DEVICES]) {
    int count = 0;
    for (int i = 0; sync_singleton != NULL && i < sync_singleton->peer_count && count < SYNC_MAX_DEVICES; i++) {
        const SyncPeer *peer = sync_singleton->peers[i];
        if (SyncPeer_GetState(peer) == SYNC_STATE_OPEN) {
            devices[count++] = (SyncDevice){SyncPeer_GetName(peer), SyncPeer_IsSettled(peer)};
        }
    }
    return count;
}

void HeroSync_StartPairing(void) {
    if (sync_singleton != NULL) {
        sync_singleton->pairing = true;
        HeroSync__CreateCode(sync_singleton);
        HeroSync__SetNews(sync_singleton, "");
        sync_singleton->ask_time = 0;
    }
}

void HeroSync_StopPairing(void) {
    if (sync_singleton != NULL) {
        sync_singleton->pairing      = false;
        sync_singleton->home.code[0] = '\0';
        sync_singleton->entered[0]   = '\0';
        for (int i = sync_singleton->peer_count - 1; i >= 0; i--) {
            if (SyncPeer_IsPairing(sync_singleton->peers[i])) { // Nobody waits for it any more
                HeroSync__RemovePeer(sync_singleton, i);
            }
        }
    }
}

const char *HeroSync_GetCode(void) { return sync_singleton == NULL ? "" : sync_singleton->home.code; }

const char *HeroSync_GetNews(void) { return sync_singleton == NULL ? "" : sync_singleton->news; }

void HeroSync_EnterCode(const char *code) {
    if (sync_singleton == NULL) {
        return;
    }
    snprintf(sync_singleton->entered, sizeof(sync_singleton->entered), "%s", code);
    sync_singleton->entered_time = 0;
    sync_singleton->ask_time     = 0;
    sync_singleton->asked        = 0; // Ask each address at once
    HeroSync__SetNews(sync_singleton, "Looking for the other device...");
}

bool HeroSync_Share(const char *name, bool shared) {
    uint64_t id = NO_HERO_ID;
    while (id == NO_HERO_ID) {
        if (!Random_Fill(&id, sizeof(id))) {
            return false;
        }
    }
    return HeroVault_Share(name, shared, id);
}

void HeroSync_StartGame(uint64_t hero) {
    if (sync_singleton != NULL) {
        SyncHome_SetGame(&sync_singleton->home, true, hero);
    }
}

void HeroSync_EndGame(void) {
    if (sync_singleton != NULL && sync_singleton->home.in_game) {
        SyncHome_SetGame(&sync_singleton->home, false, NO_HERO_ID);
    }
}

const char *HeroSync_FindPlayer(uint64_t hero) {
    for (int i = 0; sync_singleton != NULL && hero != NO_HERO_ID && i < sync_singleton->peer_count; i++) {
        if (SyncPeer_GetPlaying(sync_singleton->peers[i]) == hero) {
            return SyncPeer_GetName(sync_singleton->peers[i]);
        }
    }
    return NULL;
}

bool HeroSync_MissesName(void) {
    for (int i = 0; sync_singleton != NULL && i < sync_singleton->peer_count; i++) {
        if (SyncPeer_MissesName(sync_singleton->peers[i])) {
            return true;
        }
    }
    return false;
}
