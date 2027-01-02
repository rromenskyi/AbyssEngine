#ifndef ABYSS_NETWORK_H
#define ABYSS_NETWORK_H

#include "../util/Socket.h"
#include "Session.h"

// Connects a session with other computers of the local network
#define NETWORK_PORT      27512
#define NETWORK_MAX_FOUND 4

typedef struct Network Network;

// These return NULL if it is impossible, for example because there is another host on this computer
Network *Network_Host(const SessionHero *hero, uint32_t seed, int difficulty, uint16_t port);
uint16_t Network_GetPort(const Network *network); // Of the host, which may have asked for any
Network *Network_Join(const SessionHero *hero, const char *address, uint16_t port);
void     Network_Destroy(Network **network);
void     Network_Update(Network *network, uint64_t delta);
Session *Network_GetSession(const Network *network);

// Tablets stop programs that nobody sees, and close their connections. Call it right before and after.
void Network_SetAway(Network *network, bool away);

typedef struct FoundGame {
    uint32_t id; // One computer may answer from several addresses
    char     address[SOCKET_ADDRESS_LENGTH];
    char     host[HERO_NAME_MAX_LENGTH + 1];
    int      players;
    bool     playable; // Same version, and there is room
    int      age;      // Milliseconds since the last sign of it
} FoundGame;

// Looks for hosts in the local network, by asking everybody again and again
typedef struct NetworkSearch NetworkSearch;

NetworkSearch   *NetworkSearch_Create(uint16_t port); // Never returns NULL, it just finds nothing without a network
void             NetworkSearch_Destroy(NetworkSearch **search);
void             NetworkSearch_Update(NetworkSearch *search, uint64_t delta);
int              NetworkSearch_GetCount(const NetworkSearch *search);
const FoundGame *NetworkSearch_GetGame(const NetworkSearch *search, int index);

#endif // ABYSS_NETWORK_H
