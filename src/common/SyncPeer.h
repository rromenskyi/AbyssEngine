#ifndef ABYSS_SYNC_PEER_H
#define ABYSS_SYNC_PEER_H

#include "Link.h"
#include "SyncHome.h"

// The version of the messages, see docs/SYNC.md. Only devices with the same one and the same format of heroes talk.
#define SYNC_VERSION 1

typedef enum SyncState {
    SYNC_STATE_GREETING,
    SYNC_STATE_OPEN,
    SYNC_STATE_REFUSED,       // The code or the key is wrong
    SYNC_STATE_OTHER_VERSION, // One of both has to be updated
    SYNC_STATE_SAME_DEVICE,   // The settings were copied from another device
    SYNC_STATE_LOST
} SyncState;

// Another device of the player
typedef struct SyncPeer SyncPeer;

// The peer closes the link. The code is for a device that is not known yet, and NULL otherwise. Those who are called
// do not need to know in advance. Returns NULL if out of memory.
SyncPeer *SyncPeer_Create(const Link *link, SyncHome *home, bool caller, const char *code);
void      SyncPeer_Destroy(SyncPeer **peer);
void      SyncPeer_Update(SyncPeer *peer, uint64_t delta);

SyncState   SyncPeer_GetState(const SyncPeer *peer);
uint32_t    SyncPeer_GetDevice(const SyncPeer *peer); // Zero while it is not known
const char *SyncPeer_GetName(const SyncPeer *peer);
bool        SyncPeer_IsCaller(const SyncPeer *peer);  // This device has opened the connection
bool        SyncPeer_IsPairing(const SyncPeer *peer); // It began with a code
bool        SyncPeer_TakePaired(SyncPeer *peer);      // True once after the key of this device has changed
uint64_t    SyncPeer_GetPlaying(const SyncPeer *peer);
bool        SyncPeer_IsSettled(const SyncPeer *peer);  // Both have the same heroes, as far as they can
bool        SyncPeer_MissesName(const SyncPeer *peer); // A hero cannot come because its name is taken here

#endif // ABYSS_SYNC_PEER_H
