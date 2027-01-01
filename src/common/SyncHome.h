#ifndef ABYSS_SYNC_HOME_H
#define ABYSS_SYNC_HOME_H

#include "../util/Sha256.h"
#include "HeroSave.h"

#define SYNC_MAX_COPIES  6 // Of one hero that wait for a decision
#define SYNC_NAME_LENGTH 31
#define SYNC_CODE_LENGTH 6 // Digits
#define NO_HERO_ID       0

// What is known about a hero that several devices may have
typedef struct SyncEntry {
    uint64_t  id;
    HeroStamp stamp;
    bool      deleted;
    bool      shared;      // Otherwise this device does not want to hear about it
    int       other_count; // Other copies, with these stamps:
    HeroStamp others[SYNC_MAX_COPIES];
} SyncEntry;

// This device and its heroes, for all connections to others
typedef struct SyncHome {
    uint32_t   device;
    char       name[SYNC_NAME_LENGTH + 1];
    bool       paired; // All devices of a player have the same key
    uint8_t    key[SHA256_SIZE];
    char       code[SYNC_CODE_LENGTH + 1]; // For new devices while the player waits for one, otherwise empty
    uint64_t   playing;                    // Id of the hero in the game, or NO_HERO_ID
    bool       in_game;                    // Heroes only arrive outside of games
    SyncEntry *entries;
    int        count;
    bool       read;
    uint32_t   changes; // See HeroSave_GetChanges
    uint32_t   version; // Another number after the entries have changed
} SyncHome;

bool             SyncHome_Load(SyncHome *home, const char *path); // False if there is no such file yet
bool             SyncHome_Save(const SyncHome *home, const char *path);
void             SyncHome_Clear(SyncHome *home); // Frees the entries
bool             SyncHome_CreateKey(SyncHome *home);
void             SyncHome_Refresh(SyncHome *home); // Reads the heroes again if they have changed
void             SyncHome_SetGame(SyncHome *home, bool in_game, uint64_t playing);
const SyncEntry *SyncHome_Find(const SyncHome *home, uint64_t id);

#endif // ABYSS_SYNC_HOME_H
