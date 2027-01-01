#ifndef ABYSS_HERO_SYNC_H
#define ABYSS_HERO_SYNC_H

#include "SyncPeer.h"

// Finds the other devices of the player in the local network and keeps the shared heroes the same on all of them. It
// works all the time, whatever the player does.
#define SYNC_MAX_DEVICES 8
#define HERO_SYNC_PORT   27513

typedef struct SyncDevice {
    const char *name;
    bool        settled; // Has the same heroes
} SyncDevice;

void HeroSync_CreateSingleton(const char *settings_path, uint16_t port);
void HeroSync_DestroySingleton(void); // Waits a moment for the others
void HeroSync_Update(uint64_t delta);
void HeroSync_Flush(void);   // Waits a moment until the others have everything, before the system stops the program
void HeroSync_Restart(void); // After the system has closed all connections

bool HeroSync_IsPaired(void);
bool HeroSync_Forget(void);                                     // This device does not belong to the others any more
int  HeroSync_GetDevices(SyncDevice devices[SYNC_MAX_DEVICES]); // Those that are connected now

// While the player sees the code of this device, others can use it, and that of another one can be entered
void        HeroSync_StartPairing(void);
void        HeroSync_StopPairing(void);
const char *HeroSync_GetCode(void);
void        HeroSync_EnterCode(const char *code);
const char *HeroSync_GetNews(void); // What became of it, or an empty text

// Shares a hero with the other devices or not
bool HeroSync_Share(const char *name, bool shared);

// Tells the others that somebody plays, and nothing arrives meanwhile. The id may be NO_HERO_ID.
void        HeroSync_StartGame(uint64_t hero);
void        HeroSync_EndGame(void);
const char *HeroSync_FindPlayer(uint64_t hero); // Name of the device on which it is in a game now, or NULL
bool        HeroSync_MissesName(void);          // A hero cannot come because its name is taken here

#endif // ABYSS_HERO_SYNC_H
