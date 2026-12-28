#include "Network.h"
#include "Logging.h"
#include "Message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif // _WIN32

#define QUESTION        0x3F425941U
#define ANSWER          0x21425941U
#define ASK_INTERVAL    1000 // Milliseconds
#define SWEEP_QUESTIONS 3    // Every so many questions go to each address
#define FORGET_TIME     7500
#define PACKETS_A_FRAME 16
#define GOODBYE_TIME    300
#define WAIT_TIME       5
#define RETRY_INTERVAL  1500 // To connect again

struct Network {
    Session *session;
    Socket  *listener;   // Only of the host
    Socket  *answers;    // For those who search
    Socket  *connection; // Of a client to the host, belongs to the session
    uint32_t id;
    uint16_t port;
    char     address[SOCKET_ADDRESS_LENGTH]; // Of the host
    uint64_t retry_time;
};

struct NetworkSearch {
    Socket   *socket; // NULL without a network
    uint16_t  port;
    uint64_t  time; // Until the next question
    int       questions;
    FoundGame games[NETWORK_MAX_FOUND];
    int       count;
};

static int Network__Send(void *context, const void *data, size_t size) { return Socket_Send(context, data, size); }

static int Network__Receive(void *context, void *data, size_t size) { return Socket_Receive(context, data, size); }

static void Network__Close(void *context) {
    Socket *socket = context;
    Socket_Destroy(&socket);
}

static Link Network__CreateLink(Socket *socket) {
    return (Link){socket, Network__Send, Network__Receive, Network__Close};
}

Network *Network_Host(const SessionHero *hero, uint32_t seed, uint16_t port) {
    Socket *listener = Socket_Listen(port);
    if (listener == NULL) {
        return NULL;
    }
    Network *result = calloc(1, sizeof(Network));
    FAIL_IF_NULL(result);
    result->listener = listener;
    result->id       = (uint32_t)time(NULL) ^ (uint32_t)(uintptr_t)result ^ seed;
    result->answers  = Socket_OpenPackets(port); // Without it the address has to be typed
    result->session  = Session_CreateHost(hero, seed);
    result->port     = Socket_GetPort(listener);
    Session_SetSalt(result->session, result->id);
    return result;
}

Network *Network_Join(const SessionHero *hero, const char *address, uint16_t port) {
    Socket *socket = Socket_Connect(address, port);
    if (socket == NULL) {
        return NULL;
    }
    Network *result = calloc(1, sizeof(Network));
    FAIL_IF_NULL(result);
    const Link link    = Network__CreateLink(socket);
    result->session    = Session_CreateClient(hero, &link);
    result->connection = socket;
    result->port       = port;
    snprintf(result->address, sizeof(result->address), "%s", address);
    return result;
}

static void Network__Wait(void) {
#ifdef _WIN32
    Sleep(WAIT_TIME);
#else  // _WIN32
    nanosleep(&(struct timespec){0, WAIT_TIME * 1000000}, NULL);
#endif // _WIN32
}

// Lets the last messages arrive, but not at any price
static void Network__SayGoodbye(Network *network) {
    Session_Leave(network->session);
    for (int i = 0; i < GOODBYE_TIME / WAIT_TIME && !Session_Flush(network->session); i++) {
        Network__Wait();
    }
    // Otherwise the session has closed the connection already
    if (Session_GetState(network->session) != SESSION_STATE_OPEN || network->connection == NULL ||
        Session_NeedsLink(network->session)) {
        return;
    }
    // Closing at once would throw away what the other side has not read yet, so wait until it closes, too
    Socket_FinishSending(network->connection);
    for (int i = 0; i < GOODBYE_TIME / WAIT_TIME; i++) {
        uint8_t rest[1024];
        int     count;
        while ((count = Socket_Receive(network->connection, rest, sizeof(rest))) > 0) {
        }
        if (count == SOCKET_BROKEN) {
            return;
        }
        Network__Wait();
    }
}

void Network_Destroy(Network **network) {
    if (*network == NULL) {
        return;
    }
    Network__SayGoodbye(*network);
    Session_Destroy(&(*network)->session);
    Socket_Destroy(&(*network)->listener);
    Socket_Destroy(&(*network)->answers);
    free(*network);
    *network = NULL;
}

static void Network__Answer(Network *network) {
    Message  message = {0};
    char     address[SOCKET_ADDRESS_LENGTH];
    uint16_t port;
    for (int i = 0; i < PACKETS_A_FRAME; i++) {
        const int size = Socket_ReceivePacket(network->answers, message.data, sizeof(message.data), address, &port);
        if (size <= 0) {
            return;
        }
        message.size     = (size_t)size;
        message.position = 0;
        message.broken   = false;
        if (Message_ReadU32(&message) != QUESTION || !Message_IsComplete(&message)) {
            continue;
        }
        Message answer = {0};
        Message_WriteU32(&answer, ANSWER);
        Message_WriteU16(&answer, SESSION_VERSION);
        Message_WriteU32(&answer, network->id);
        Message_WriteU8(&answer, (uint32_t)Session_CountPlayers(network->session));
        Message_WriteText(&answer, Session_GetPlayer(network->session, SESSION_HOST)->hero.name);
        Socket_SendPacket(network->answers, address, port, answer.data, answer.size);
    }
}

// The connection of a client has broken. The host may be gone for a moment only.
static void Network__Reconnect(Network *network, uint64_t delta) {
    if (!Session_NeedsLink(network->session)) {
        network->retry_time = 0;
        return;
    }
    network->connection  = NULL; // The session has closed it
    network->retry_time += delta;
    if (network->retry_time < RETRY_INTERVAL) {
        return;
    }
    network->retry_time = 0;
    Socket *socket      = Socket_Connect(network->address, network->port);
    if (socket != NULL) {
        const Link link     = Network__CreateLink(socket);
        network->connection = socket;
        Session_Return(network->session, &link);
    }
}

void Network_SetAway(Network *network, bool away) {
    Session_SetAway(network->session, away);
    if (away) {
        for (int i = 0; i < GOODBYE_TIME / WAIT_TIME && !Session_Flush(network->session); i++) {
            Network__Wait();
        }
        return;
    }
    if (network->listener != NULL) { // The system may have closed them without a word
        Socket_Destroy(&network->listener);
        Socket_Destroy(&network->answers);
        network->listener = Socket_Listen(network->port);
        network->answers  = Socket_OpenPackets(network->port);
        if (network->listener == NULL) {
            LOG_WARN("Nobody can come back to this game");
        }
    }
}

void Network_Update(Network *network, uint64_t delta) {
    Network__Reconnect(network, delta);
    Socket *socket = network->listener == NULL ? NULL : Socket_Accept(network->listener);
    for (int i = 0; socket != NULL && i < SESSION_MAX_PLAYERS; i++) {
        const Link link = Network__CreateLink(socket);
        Session_AddLink(network->session, &link);
        socket = i + 1 < SESSION_MAX_PLAYERS ? Socket_Accept(network->listener) : NULL;
    }
    if (network->answers != NULL) {
        Network__Answer(network);
    }
    Session_Update(network->session, delta);
}

uint16_t Network_GetPort(const Network *network) { return Socket_GetPort(network->listener); }

Session *Network_GetSession(const Network *network) { return network->session; }

NetworkSearch *NetworkSearch_Create(uint16_t port) {
    NetworkSearch *result = calloc(1, sizeof(NetworkSearch));
    FAIL_IF_NULL(result);
    result->socket = Socket_OpenPackets(0);
    result->port   = port;
    return result;
}

void NetworkSearch_Destroy(NetworkSearch **search) {
    if (*search != NULL) {
        Socket_Destroy(&(*search)->socket);
        free(*search);
        *search = NULL;
    }
}

static void NetworkSearch__Add(NetworkSearch *search, const FoundGame *game) {
    int index = 0;
    while (index < search->count && search->games[index].id != game->id) {
        index++;
    }
    if (index < NETWORK_MAX_FOUND) {
        search->games[index] = *game;
        search->count        = index == search->count ? index + 1 : search->count;
    }
}

// iPads neither send nor get what is meant for the whole network, and neither do some routers. So ask every address
// that only differs from the own one in the last number, which is all of a usual home network.
static void NetworkSearch__AskEach(const NetworkSearch *search, const Message *question) {
    char  own[SOCKET_ADDRESS_LENGTH];
    char  address[SOCKET_ADDRESS_LENGTH + 4];
    char *last = Socket_GetOwnAddress(own) ? strrchr(own, '.') : NULL;
    if (last == NULL) {
        return;
    }
    *last = '\0';
    for (int i = 1; i < 255; i++) {
        snprintf(address, sizeof(address), "%s.%d", own, i);
        Socket_SendPacket(search->socket, address, search->port, question->data, question->size);
    }
}

void NetworkSearch_Update(NetworkSearch *search, uint64_t delta) {
    if (search->socket == NULL) {
        return;
    }
    search->time = search->time > delta ? search->time - delta : 0;
    if (search->time == 0) {
        Message question = {0};
        Message_WriteU32(&question, QUESTION);
        Socket_SendPacket(search->socket, NULL, search->port, question.data, question.size);
        Socket_SendPacket(search->socket, "127.0.0.1", search->port, question.data,
                          question.size); // Not always included
        search->time = ASK_INTERVAL;
        search->questions++;
        if (search->questions % SWEEP_QUESTIONS == 1) {
            NetworkSearch__AskEach(search, &question);
        }
    }
    for (int i = 0; i < PACKETS_A_FRAME; i++) {
        Message   message = {0};
        FoundGame game    = {0};
        uint16_t  port;
        const int size = Socket_ReceivePacket(search->socket, message.data, sizeof(message.data), game.address, &port);
        if (size <= 0) {
            break;
        }
        message.size           = (size_t)size;
        const uint32_t kind    = Message_ReadU32(&message);
        const uint16_t version = Message_ReadU16(&message);
        game.id                = Message_ReadU32(&message);
        game.players           = Message_ReadU8(&message);
        Message_ReadText(&message, game.host, sizeof(game.host));
        game.playable = version == SESSION_VERSION && game.players < SESSION_MAX_PLAYERS;
        if (kind == ANSWER && port == search->port && !message.broken) {
            NetworkSearch__Add(search, &game);
        }
    }
    for (int i = search->count - 1; i >= 0; i--) {
        search->games[i].age += (int)delta;
        if (search->games[i].age > FORGET_TIME) {
            search->count--;
            memmove(&search->games[i], &search->games[i + 1], (size_t)(search->count - i) * sizeof(FoundGame));
        }
    }
}

int NetworkSearch_GetCount(const NetworkSearch *search) { return search->count; }

const FoundGame *NetworkSearch_GetGame(const NetworkSearch *search, int index) { return &search->games[index]; }
