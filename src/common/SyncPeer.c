#include "SyncPeer.h"
#include "../util/Random.h"
#include "HeroVault.h"
#include "Message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC          0x59534241U
#define NONCE_SIZE     16
#define TAG_SIZE       16
#define HEADER_SIZE    2
#define PART_SIZE      2048          // Of a hero, in one message
#define HERO_MAX_SIZE  (1024 * 1024) // Of the text
#define GREETING_LIMIT 10000         // Milliseconds
#define SILENCE_LIMIT  15000
#define PING_INTERVAL  3000
#define ASK_LIMIT      20000 // Then a hero that was asked for is asked for again
#define MAX_WAITING    (4 * 1024 * 1024)
#define RECEIVE_SIZE   16384
#define MAX_REMOTE     4096  // Heroes of the other side
#define FAIL_PAUSE     30000 // Milliseconds before a hero that could not be stored is asked for again

enum MessageType {
    TYPE_HELLO,
    TYPE_PROOF,
    TYPE_REFUSED,
    TYPE_KEY,     // The following ones are signed
    TYPE_HERO,    // What the sender knows about one
    TYPE_PLAYING, // Which one is in a game
    TYPE_GET,
    TYPE_BEGIN, // The size of a hero, then its parts
    TYPE_PART,
    TYPE_PING
};

typedef struct RemoteEntry {
    uint64_t  id;
    HeroStamp stamp;
    bool      deleted;
    bool      unwanted; // The other side has it only for itself
    uint32_t  tried;    // Version of the own list for which there was nothing to do
    uint64_t  failed;   // Time until the next try, if it could not be stored
} RemoteEntry;

struct SyncPeer {
    Link       link;
    SyncHome  *home;
    SyncState  state;
    bool       caller;
    bool       pairing;
    bool       paired; // The key has changed
    bool       greeted;
    bool       proven; // The other side knows the key or the code
    bool       name_taken;
    char       code[SYNC_CODE_LENGTH + 1];
    uint8_t    nonce[NONCE_SIZE];
    uint8_t    transcript[2 * (NONCE_SIZE + 4)]; // The numbers of the caller, then those of the other one
    uint8_t    secret[SHA256_SIZE];              // To prove who one is
    uint8_t    session[SHA256_SIZE];             // To sign the messages
    uint32_t   sent_count;
    uint32_t   received_count;
    uint32_t   device;
    char       name[SYNC_NAME_LENGTH + 1];
    uint64_t   playing;      // Of the other side
    uint64_t   told_playing; // What it knows about this one
    uint32_t   told_version;
    SyncEntry *told;
    int        told_count;

    RemoteEntry *remote;
    int          remote_count;

    uint64_t asked; // The hero that is on its way
    uint64_t asked_time;
    char    *incoming;
    size_t   incoming_size;
    size_t   incoming_count;
    bool     incoming_deleted;

    uint8_t  in[HEADER_SIZE + MESSAGE_MAX_SIZE];
    size_t   in_size;
    uint8_t *out;
    size_t   out_size;
    size_t   out_sent;
    size_t   out_capacity;
    uint64_t silence;
    uint64_t ping_time;
};

static void SyncPeer__WriteU64(Message *message, uint64_t value) {
    Message_WriteU32(message, (uint32_t)value);
    Message_WriteU32(message, (uint32_t)(value >> 32));
}

static uint64_t SyncPeer__ReadU64(Message *message) {
    const uint64_t low = Message_ReadU32(message);
    return low | ((uint64_t)Message_ReadU32(message) << 32);
}

static void SyncPeer__WriteBytes(Message *message, const void *data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        Message_WriteU8(message, ((const uint8_t *)data)[i]);
    }
}

static void SyncPeer__ReadBytes(Message *message, void *data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        ((uint8_t *)data)[i] = Message_ReadU8(message);
    }
}

// Takes the same time for all wrong ones, so that nobody can guess byte by byte
static bool SyncPeer__IsEqual(const uint8_t *first, const uint8_t *second, size_t size) {
    unsigned difference = 0;
    for (size_t i = 0; i < size; i++) {
        difference |= (unsigned)(first[i] ^ second[i]);
    }
    return difference == 0;
}

static void SyncPeer__Close(SyncPeer *peer, SyncState state) {
    peer->state = state;
    if (peer->link.context != NULL) {
        peer->link.close(peer->link.context);
        peer->link.context = NULL;
    }
}

// Signs a text with the numbers of both sides, so that it is worth nothing for another connection
static void SyncPeer__Sign(const SyncPeer *peer, const uint8_t *key, const char *purpose, uint8_t out[SHA256_SIZE]) {
    uint8_t      data[sizeof(peer->transcript) + 32];
    const size_t length = strlen(purpose);
    memcpy(data, purpose, length);
    memcpy(&data[length], peer->transcript, sizeof(peer->transcript));
    Sha256_Sign(key, SHA256_SIZE, data, length + sizeof(peer->transcript), out);
}

static void SyncPeer__GetTag(const SyncPeer *peer, bool from_caller, uint32_t number, const uint8_t *data, size_t size,
                             uint8_t out[SHA256_SIZE]) {
    uint8_t signed_data[MESSAGE_MAX_SIZE + 5];
    signed_data[0] = from_caller ? 1 : 0;
    for (int i = 0; i < 4; i++) {
        signed_data[1 + i] = (uint8_t)(number >> (i * 8));
    }
    memcpy(&signed_data[5], data, size);
    Sha256_Sign(peer->session, SHA256_SIZE, signed_data, size + 5, out);
}

static Message SyncPeer__Start(enum MessageType type) {
    Message result = {0};
    Message_WriteU8(&result, (uint32_t)type);
    return result;
}

static void SyncPeer__Send(SyncPeer *peer, Message *message) {
    if (message->data[0] >= TYPE_KEY) {
        uint8_t tag[SHA256_SIZE];
        SyncPeer__GetTag(peer, peer->caller, peer->sent_count++, message->data, message->size, tag);
        SyncPeer__WriteBytes(message, tag, TAG_SIZE);
    }
    const size_t needed = peer->out_size + HEADER_SIZE + message->size;
    if (message->broken || needed - peer->out_sent > MAX_WAITING) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    if (needed > peer->out_capacity) {
        uint8_t *bigger = realloc(peer->out, needed * 2);
        if (bigger == NULL) {
            SyncPeer__Close(peer, SYNC_STATE_LOST);
            return;
        }
        peer->out          = bigger;
        peer->out_capacity = needed * 2;
    }
    peer->out[peer->out_size]     = (uint8_t)message->size;
    peer->out[peer->out_size + 1] = (uint8_t)(message->size >> 8);
    memcpy(&peer->out[peer->out_size + HEADER_SIZE], message->data, message->size);
    peer->out_size = needed;
}

static void SyncPeer__SendHello(SyncPeer *peer) {
    Message message = SyncPeer__Start(TYPE_HELLO);
    Message_WriteU32(&message, MAGIC);
    Message_WriteU16(&message, SYNC_VERSION);
    Message_WriteU16(&message, HERO_SAVE_FORMAT);
    Message_WriteU32(&message, peer->home->device);
    Message_WriteU8(&message, peer->pairing);
    SyncPeer__WriteBytes(&message, peer->nonce, NONCE_SIZE);
    Message_WriteText(&message, peer->home->name);
    SyncPeer__Send(peer, &message);
}

SyncPeer *SyncPeer_Create(const Link *link, SyncHome *home, bool caller, const char *code) {
    SyncPeer *result = calloc(1, sizeof(SyncPeer));
    if (result == NULL) {
        return NULL;
    }
    result->link    = *link;
    result->home    = home;
    result->caller  = caller;
    result->pairing = code != NULL;
    snprintf(result->code, sizeof(result->code), "%s", code == NULL ? "" : code);
    if (!Random_Fill(result->nonce, NONCE_SIZE)) {
        SyncPeer__Close(result, SYNC_STATE_LOST);
    } else if (caller) {
        SyncPeer__SendHello(result);
    }
    return result;
}

void SyncPeer_Destroy(SyncPeer **peer) {
    if (*peer != NULL) {
        SyncPeer__Close(*peer, SYNC_STATE_LOST);
        free((*peer)->incoming);
        free((*peer)->out);
        free((*peer)->told);
        free((*peer)->remote);
        free(*peer);
        *peer = NULL;
    }
}

static void SyncPeer__SendProof(SyncPeer *peer) {
    uint8_t proof[SHA256_SIZE];
    Message message = SyncPeer__Start(TYPE_PROOF);
    SyncPeer__Sign(peer, peer->secret, peer->caller ? "caller" : "called", proof);
    SyncPeer__WriteBytes(&message, proof, sizeof(proof));
    SyncPeer__Send(peer, &message);
}

// The key of the group is hidden by the code, which only both sides know
static void SyncPeer__SendKey(SyncPeer *peer) {
    uint8_t mask[SHA256_SIZE];
    Message message = SyncPeer__Start(TYPE_KEY);
    SyncPeer__Sign(peer, peer->secret, peer->caller ? "key of caller" : "key of called", mask);
    Message_WriteU8(&message, peer->home->paired);
    for (int i = 0; i < SHA256_SIZE; i++) {
        Message_WriteU8(&message, peer->home->paired ? (uint32_t)(peer->home->key[i] ^ mask[i]) : 0);
    }
    SyncPeer__Send(peer, &message);
}

static void SyncPeer__ReadHello(SyncPeer *peer, Message *message) {
    uint8_t        nonce[NONCE_SIZE];
    const uint32_t magic   = Message_ReadU32(message);
    const uint16_t version = Message_ReadU16(message);
    const uint16_t format  = Message_ReadU16(message);
    peer->device           = Message_ReadU32(message);
    const bool pairing     = Message_ReadU8(message) != 0;
    SyncPeer__ReadBytes(message, nonce, sizeof(nonce));
    Message_ReadText(message, peer->name, sizeof(peer->name));
    if (magic != MAGIC || peer->greeted || message->broken) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    for (char *ch = peer->name; *ch != '\0'; ch++) {
        *ch = *ch < ' ' || *ch > '~' ? '?' : *ch;
    }
    peer->greeted = true;
    if (!peer->caller) {
        peer->pairing = pairing;
        SyncPeer__SendHello(peer); // Also to other versions, so that they know why
    }
    if (version != SYNC_VERSION || format != HERO_SAVE_FORMAT) {
        peer->state = SYNC_STATE_OTHER_VERSION; // The caller closes the connection
        return;
    }
    if (peer->device == peer->home->device) {
        peer->state = SYNC_STATE_SAME_DEVICE;
        return;
    }
    const uint8_t *nonces[]  = {peer->caller ? peer->nonce : nonce, peer->caller ? nonce : peer->nonce};
    const uint32_t devices[] = {peer->caller ? peer->home->device : peer->device,
                                peer->caller ? peer->device : peer->home->device};
    for (int i = 0; i < 2; i++) {
        uint8_t *part = &peer->transcript[(size_t)i * (NONCE_SIZE + 4)];
        memcpy(part, nonces[i], NONCE_SIZE);
        for (int k = 0; k < 4; k++) {
            part[NONCE_SIZE + k] = (uint8_t)(devices[i] >> (k * 8));
        }
    }
    const char *code  = peer->caller ? peer->code : peer->home->code;
    const bool  known = peer->pairing ? code[0] != '\0' : peer->home->paired;
    if (!known) {
        Message refused = SyncPeer__Start(TYPE_REFUSED);
        SyncPeer__Send(peer, &refused);
        peer->state = SYNC_STATE_REFUSED;
        return;
    }
    if (peer->pairing) {
        Sha256_Sign("abyss", 5, code, strlen(code), peer->secret);
    } else {
        memcpy(peer->secret, peer->home->key, SHA256_SIZE);
    }
    SyncPeer__Sign(peer, peer->secret, "session", peer->session);
    if (peer->caller) {
        SyncPeer__SendProof(peer);
    }
}

// The one who is called answers only to those who have proven it, so nobody can collect proofs to guess the code
static void SyncPeer__ReadProof(SyncPeer *peer, Message *message) {
    uint8_t proof[SHA256_SIZE];
    uint8_t expected[SHA256_SIZE];
    SyncPeer__ReadBytes(message, proof, sizeof(proof));
    if (!peer->greeted || peer->proven || message->broken) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    SyncPeer__Sign(peer, peer->secret, peer->caller ? "called" : "caller", expected);
    if (!SyncPeer__IsEqual(proof, expected, sizeof(proof))) {
        Message refused = SyncPeer__Start(TYPE_REFUSED);
        SyncPeer__Send(peer, &refused);
        peer->state = SYNC_STATE_REFUSED;
        return;
    }
    peer->proven = true;
    if (!peer->caller) {
        SyncPeer__SendProof(peer);
    }
    if (!peer->pairing) {
        peer->state = SYNC_STATE_OPEN;
    } else if (peer->caller) {
        SyncPeer__SendKey(peer);
    }
}

// The one with the code on its screen decides: its own key, otherwise that of the other one, or a new one
static void SyncPeer__ReadKey(SyncPeer *peer, Message *message) {
    uint8_t    mask[SHA256_SIZE];
    uint8_t    key[SHA256_SIZE];
    const bool valid = Message_ReadU8(message) != 0;
    SyncPeer__Sign(peer, peer->secret, peer->caller ? "key of called" : "key of caller", mask);
    SyncPeer__ReadBytes(message, key, sizeof(key));
    for (int i = 0; i < SHA256_SIZE; i++) {
        key[i] ^= mask[i];
    }
    if (!peer->pairing || peer->state == SYNC_STATE_OPEN || message->broken || (peer->caller && !valid)) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    SyncHome *home = peer->home;
    if (peer->caller || (!home->paired && valid)) {
        memcpy(home->key, key, sizeof(key));
        home->paired = true;
    } else if (!home->paired && !SyncHome_CreateKey(home)) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    if (!peer->caller) {
        SyncPeer__SendKey(peer);
    }
    peer->paired  = true;
    peer->pairing = false; // From now on it is one like all others
    peer->state   = SYNC_STATE_OPEN;
}

static RemoteEntry *SyncPeer__FindRemote(SyncPeer *peer, uint64_t id) {
    for (int i = 0; i < peer->remote_count; i++) {
        if (peer->remote[i].id == id) {
            return &peer->remote[i];
        }
    }
    return NULL;
}

static void SyncPeer__ReadHero(SyncPeer *peer, Message *message) {
    RemoteEntry entry = {.id = SyncPeer__ReadU64(message)};
    entry.deleted     = Message_ReadU8(message) != 0;
    const int count   = Message_ReadU8(message);
    bool      valid   = count <= HERO_STAMP_MAX_DEVICES;
    entry.unwanted    = count == 0;
    for (int i = 0; i < count && valid; i++) {
        const uint32_t device = Message_ReadU32(message);
        valid                 = HeroStamp_Add(&entry.stamp, device, Message_ReadU32(message));
    }
    if (!valid || entry.id == NO_HERO_ID || message->broken) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    RemoteEntry *old = SyncPeer__FindRemote(peer, entry.id);
    if (old != NULL) {
        *old = entry;
        return;
    }
    RemoteEntry *bigger = peer->remote_count < MAX_REMOTE
                              ? realloc(peer->remote, ((size_t)peer->remote_count + 1) * sizeof(RemoteEntry))
                              : NULL;
    if (bigger == NULL) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    peer->remote                       = bigger;
    peer->remote[peer->remote_count++] = entry;
}

// Sends nothing but the size if the hero is gone
static void SyncPeer__SendHeroText(SyncPeer *peer, uint64_t id) {
    size_t           count;
    size_t           size  = 0;
    char            *text  = NULL;
    HeroSave        *list  = HeroSave_List(&count);
    const SyncEntry *entry = SyncHome_Find(peer->home, id);
    for (size_t i = 0; i < count && text == NULL && entry != NULL && entry->shared; i++) {
        if (list[i].id == id) {
            text = HeroSave_CreateText(&list[i], &size);
        }
    }
    free(list);
    HeroSave   deleted;
    const bool is_deleted =
        text == NULL && entry != NULL && entry->deleted && entry->shared && HeroVault_LoadDeleted(id, &deleted);
    if (is_deleted && deleted.shared) {
        text = HeroSave_CreateText(&deleted, &size);
    }
    Message begin = SyncPeer__Start(TYPE_BEGIN);
    SyncPeer__WriteU64(&begin, id);
    Message_WriteU8(&begin, is_deleted);
    Message_WriteU32(&begin, (uint32_t)size);
    SyncPeer__Send(peer, &begin);
    for (size_t sent = 0; sent < size && peer->state == SYNC_STATE_OPEN; sent += PART_SIZE) {
        Message part = SyncPeer__Start(TYPE_PART);
        SyncPeer__WriteBytes(&part, &text[sent], size - sent < PART_SIZE ? size - sent : PART_SIZE);
        SyncPeer__Send(peer, &part);
    }
    free(text);
}

static void SyncPeer__ForgetIncoming(SyncPeer *peer) {
    RemoteEntry *entry = SyncPeer__FindRemote(peer, peer->asked);
    if (entry != NULL && entry->failed == 0) { // Otherwise it is tried again later, even if nothing changes
        entry->tried = peer->home->version;
    }
    free(peer->incoming);
    peer->incoming       = NULL;
    peer->incoming_size  = 0;
    peer->incoming_count = 0;
    peer->asked          = NO_HERO_ID;
}

static void SyncPeer__ReadBegin(SyncPeer *peer, Message *message) {
    const uint64_t id      = SyncPeer__ReadU64(message);
    const bool     deleted = Message_ReadU8(message) != 0;
    const uint32_t size    = Message_ReadU32(message);
    if (message->broken || size > HERO_MAX_SIZE || peer->incoming != NULL || id == NO_HERO_ID || id != peer->asked) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    peer->incoming         = size == 0 ? NULL : malloc(size);
    peer->incoming_size    = size;
    peer->incoming_deleted = deleted;
    if (peer->incoming == NULL) {
        RemoteEntry *entry = SyncPeer__FindRemote(peer, id);
        if (entry != NULL) { // Perhaps the other side could not read it just now
            entry->failed = FAIL_PAUSE;
        }
        SyncPeer__ForgetIncoming(peer);
    }
}

static void SyncPeer__ReadPart(SyncPeer *peer, Message *message) {
    const size_t count = message->size - message->position;
    if (peer->incoming == NULL || count == 0 || count > peer->incoming_size - peer->incoming_count) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    SyncPeer__ReadBytes(message, &peer->incoming[peer->incoming_count], count);
    peer->incoming_count += count;
    if (peer->incoming_count < peer->incoming_size) {
        return;
    }
    HeroSave hero;
    if (!peer->home->in_game && HeroSave_Parse(peer->incoming, peer->incoming_size, &hero) && hero.id == peer->asked) {
        const VaultResult result = peer->incoming_deleted ? HeroVault_ReceiveDeletion(&hero) : HeroVault_Receive(&hero);
        RemoteEntry      *entry  = SyncPeer__FindRemote(peer, peer->asked);
        peer->name_taken         = result == VAULT_RESULT_NAME_TAKEN;
        if (entry != NULL && result == VAULT_RESULT_FAILED) {
            entry->failed = FAIL_PAUSE;
        }
    }
    SyncPeer__ForgetIncoming(peer);
}

static void SyncPeer__Handle(SyncPeer *peer, Message *message) {
    const int type = Message_ReadU8(message);
    if (type >= TYPE_KEY) {
        uint8_t tag[SHA256_SIZE];
        bool    valid = peer->proven && message->size > TAG_SIZE;
        if (valid) {
            message->size -= TAG_SIZE;
            SyncPeer__GetTag(peer, !peer->caller, peer->received_count++, message->data, message->size, tag);
            valid = SyncPeer__IsEqual(tag, &message->data[message->size], TAG_SIZE) &&
                    (type == TYPE_KEY || peer->state == SYNC_STATE_OPEN);
        }
        if (!valid) {
            SyncPeer__Close(peer, SYNC_STATE_LOST);
            return;
        }
    }
    switch (type) {
    case TYPE_HELLO:
        SyncPeer__ReadHello(peer, message);
        break;
    case TYPE_PROOF:
        SyncPeer__ReadProof(peer, message);
        break;
    case TYPE_REFUSED:
        SyncPeer__Close(peer, peer->state == SYNC_STATE_GREETING ? SYNC_STATE_REFUSED : SYNC_STATE_LOST);
        break;
    case TYPE_KEY:
        SyncPeer__ReadKey(peer, message);
        break;
    case TYPE_HERO:
        SyncPeer__ReadHero(peer, message);
        break;
    case TYPE_PLAYING:
        peer->playing = SyncPeer__ReadU64(message);
        break;
    case TYPE_GET:
        SyncPeer__SendHeroText(peer, SyncPeer__ReadU64(message));
        break;
    case TYPE_BEGIN:
        SyncPeer__ReadBegin(peer, message);
        break;
    case TYPE_PART:
        SyncPeer__ReadPart(peer, message);
        break;
    case TYPE_PING:
        break;
    default:
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        break;
    }
    if (peer->link.context != NULL && !Message_IsComplete(message)) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
    }
}

static bool SyncPeer__IsWorking(const SyncPeer *peer) {
    return peer->link.context != NULL && (peer->state == SYNC_STATE_GREETING || peer->state == SYNC_STATE_OPEN);
}

static void SyncPeer__Receive(SyncPeer *peer) {
    for (int bytes = 0; bytes < RECEIVE_SIZE * 4 && SyncPeer__IsWorking(peer);) {
        const int count =
            peer->link.receive(peer->link.context, &peer->in[peer->in_size], sizeof(peer->in) - peer->in_size);
        if (count < 0) {
            SyncPeer__Close(peer, SYNC_STATE_LOST);
        }
        if (count <= 0) {
            return;
        }
        bytes         += count;
        peer->silence  = 0;
        peer->in_size += (size_t)count;
        size_t used    = 0;
        while (SyncPeer__IsWorking(peer) && peer->in_size - used >= HEADER_SIZE) {
            const size_t size = (size_t)peer->in[used] | ((size_t)peer->in[used + 1] << 8);
            if (size == 0 || size > MESSAGE_MAX_SIZE) {
                SyncPeer__Close(peer, SYNC_STATE_LOST);
                return;
            }
            if (peer->in_size - used - HEADER_SIZE < size) {
                break;
            }
            Message message = {.size = size};
            memcpy(message.data, &peer->in[used + HEADER_SIZE], size);
            used += HEADER_SIZE + size;
            SyncPeer__Handle(peer, &message);
        }
        peer->in_size -= used;
        memmove(peer->in, &peer->in[used], peer->in_size);
    }
}

static void SyncPeer__Flush(SyncPeer *peer) {
    while (peer->link.context != NULL && peer->out_sent < peer->out_size) {
        const int count =
            peer->link.send(peer->link.context, &peer->out[peer->out_sent], peer->out_size - peer->out_sent);
        if (count < 0) {
            SyncPeer__Close(peer, peer->state == SYNC_STATE_GREETING || peer->state == SYNC_STATE_OPEN ? SYNC_STATE_LOST
                                                                                                       : peer->state);
        }
        if (count <= 0) {
            return;
        }
        peer->out_sent += (size_t)count;
    }
    peer->out_sent = 0;
    peer->out_size = 0;
}

static const SyncEntry *SyncPeer__FindTold(const SyncPeer *peer, uint64_t id) {
    for (int i = 0; i < peer->told_count; i++) {
        if (peer->told[i].id == id) {
            return &peer->told[i];
        }
    }
    return NULL;
}

// Tells the other side what has changed here
static void SyncPeer__Tell(SyncPeer *peer) {
    const SyncHome *home = peer->home;
    if (peer->told_playing != home->playing) {
        Message message = SyncPeer__Start(TYPE_PLAYING);
        SyncPeer__WriteU64(&message, home->playing);
        SyncPeer__Send(peer, &message);
        peer->told_playing = home->playing;
    }
    if (peer->told_version == home->version) {
        return;
    }
    for (int i = 0; i < home->count; i++) {
        const SyncEntry *entry = &home->entries[i];
        const SyncEntry *told  = SyncPeer__FindTold(peer, entry->id);
        if (told != NULL && told->shared == entry->shared && told->deleted == entry->deleted &&
            (!entry->shared || HeroStamp_Compare(&told->stamp, &entry->stamp) == HERO_STAMP_SAME)) {
            continue;
        }
        const int count   = entry->shared ? entry->stamp.count : 0; // Without a stamp it is not wanted
        Message   message = SyncPeer__Start(TYPE_HERO);
        SyncPeer__WriteU64(&message, entry->id);
        Message_WriteU8(&message, entry->deleted);
        Message_WriteU8(&message, (uint32_t)count);
        for (int k = 0; k < count; k++) {
            Message_WriteU32(&message, entry->stamp.devices[k]);
            Message_WriteU32(&message, entry->stamp.saves[k]);
        }
        SyncPeer__Send(peer, &message);
    }
    SyncEntry *told = malloc(((size_t)home->count + 1) * sizeof(SyncEntry));
    if (told == NULL) {
        SyncPeer__Close(peer, SYNC_STATE_LOST);
        return;
    }
    memcpy(told, home->entries, (size_t)home->count * sizeof(SyncEntry));
    free(peer->told);
    peer->told         = told;
    peer->told_count   = home->count;
    peer->told_version = home->version;
}

// Whether this side has to ask for a hero of the other one
static bool SyncPeer__Needs(const SyncPeer *peer, const RemoteEntry *remote) {
    const SyncEntry *own = SyncHome_Find(peer->home, remote->id);
    if (remote->unwanted) {
        return false;
    }
    if (own == NULL) {
        return !remote->deleted;
    }
    const HeroStampOrder order = HeroStamp_Compare(&remote->stamp, &own->stamp);
    if (!own->shared || order == HERO_STAMP_SAME || order == HERO_STAMP_OLDER) {
        return false;
    }
    if (own->deleted && remote->deleted) {
        return true; // It was played in between, and may have got further
    }
    if (order == HERO_STAMP_NEWER || remote->deleted) {
        return true;
    }
    bool known = own->deleted || own->other_count == SYNC_MAX_COPIES;
    for (int i = 0; i < own->other_count; i++) {
        const HeroStampOrder other  = HeroStamp_Compare(&remote->stamp, &own->others[i]);
        known                      |= other == HERO_STAMP_SAME || other == HERO_STAMP_OLDER;
    }
    return !known;
}

static void SyncPeer__Ask(SyncPeer *peer) {
    if (peer->home->in_game || peer->asked != NO_HERO_ID) {
        return;
    }
    for (int i = 0; i < peer->remote_count; i++) {
        const RemoteEntry *remote = &peer->remote[i];
        if (remote->failed == 0 && remote->tried != peer->home->version && SyncPeer__Needs(peer, remote)) {
            Message message = SyncPeer__Start(TYPE_GET);
            SyncPeer__WriteU64(&message, remote->id);
            SyncPeer__Send(peer, &message);
            peer->asked      = remote->id;
            peer->asked_time = 0;
            return;
        }
    }
}

void SyncPeer_Update(SyncPeer *peer, uint64_t delta) {
    if (peer->link.context == NULL) {
        return;
    }
    SyncPeer__Receive(peer);
    peer->silence += delta;
    if (peer->state == SYNC_STATE_OPEN) {
        peer->ping_time  += delta;
        peer->asked_time += delta;
        if (peer->asked != NO_HERO_ID && peer->asked_time > ASK_LIMIT) {
            SyncPeer__Close(peer, SYNC_STATE_LOST); // A new connection begins again
            return;
        }
        for (int i = 0; i < peer->remote_count; i++) {
            RemoteEntry *remote  = &peer->remote[i];
            remote->failed      -= remote->failed > delta ? delta : remote->failed;
        }
        SyncHome_Refresh(peer->home);
        SyncPeer__Tell(peer);
        SyncPeer__Ask(peer);
        if (peer->ping_time >= PING_INTERVAL) {
            Message message = SyncPeer__Start(TYPE_PING);
            SyncPeer__Send(peer, &message);
            peer->ping_time = 0;
        }
    }
    SyncPeer__Flush(peer);
    if (peer->silence > (peer->state == SYNC_STATE_OPEN ? SILENCE_LIMIT : GREETING_LIMIT)) {
        SyncPeer__Close(peer, SyncPeer__IsWorking(peer) ? SYNC_STATE_LOST : peer->state);
    }
}

SyncState SyncPeer_GetState(const SyncPeer *peer) { return peer->state; }

uint32_t SyncPeer_GetDevice(const SyncPeer *peer) { return peer->device; }

const char *SyncPeer_GetName(const SyncPeer *peer) { return peer->name; }

bool SyncPeer_IsCaller(const SyncPeer *peer) { return peer->caller; }

bool SyncPeer_IsPairing(const SyncPeer *peer) { return peer->pairing; }

bool SyncPeer_TakePaired(SyncPeer *peer) {
    const bool result = peer->paired;
    peer->paired      = false;
    return result;
}

uint64_t SyncPeer_GetPlaying(const SyncPeer *peer) {
    return peer->state == SYNC_STATE_OPEN ? peer->playing : NO_HERO_ID;
}

bool SyncPeer_IsSettled(const SyncPeer *peer) {
    for (int i = 0; i < peer->home->count; i++) {
        const SyncEntry   *own    = &peer->home->entries[i];
        const RemoteEntry *remote = NULL;
        for (int k = 0; k < peer->remote_count; k++) {
            remote = peer->remote[k].id == own->id ? &peer->remote[k] : remote;
        }
        // Nobody needs to hear about a hero that was deleted before they had it
        if (!own->shared || (own->deleted && (remote == NULL || remote->deleted)) ||
            (remote != NULL && remote->unwanted)) {
            continue;
        }
        if (remote == NULL || remote->deleted != own->deleted ||
            HeroStamp_Compare(&remote->stamp, &own->stamp) != HERO_STAMP_SAME) {
            return false;
        }
    }
    for (int i = 0; i < peer->remote_count; i++) {
        if (SyncPeer__Needs(peer, &peer->remote[i])) {
            return false;
        }
    }
    return peer->state == SYNC_STATE_OPEN && peer->told_version == peer->home->version;
}

bool SyncPeer_MissesName(const SyncPeer *peer) { return peer->name_taken; }
