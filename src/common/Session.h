#ifndef ABYSS_SESSION_H
#define ABYSS_SESSION_H

#include "HeroLook.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// A game that several players share. One of them is the host, all others are connected to the host only, who passes
// everything on. It knows nothing about sockets and drawing.
// Has to change with every message, only equal ones can play together. The messages are described in docs/PROTOCOL.md
#define SESSION_VERSION     1
#define SESSION_MAX_PLAYERS 8
#define SESSION_HOST        0 // The number of the host

// A connection that delivers all bytes in order, or breaks. The functions return the number of bytes, zero if nothing
// is possible now, or a negative number if it is broken.
typedef struct Link {
    void *context;
    int (*send)(void *context, const void *data, size_t size);
    int (*receive)(void *context, void *data, size_t size);
    void (*close)(void *context); // Also frees the context
} Link;

// What a hero looks like. Changes rarely.
typedef struct SessionHero {
    char     name[HERO_NAME_MAX_LENGTH + 1];
    uint32_t build; // Number of the program, zero for those that were not published
    uint8_t  hero_class;
    uint8_t  level;
    uint8_t  shape; // Of a druid
    HeroLook look;
} SessionHero;

// Where a hero is and what it does
typedef struct SessionPose {
    uint8_t  area;
    double   x; // In subtiles
    double   y;
    uint8_t  mode;   // Of the animation
    bool     once;   // It is played a single time
    uint8_t  plays;  // Counts those, so that the same one can be played again
    uint16_t facing; // A full circle is 65536
    uint8_t  life;   // In percent
} SessionPose;

typedef struct SessionPlayer {
    bool        present;
    SessionHero hero;
    bool        placed; // Has a pose
    SessionPose pose;
} SessionPlayer;

typedef enum SessionState {
    SESSION_STATE_CONNECTING,
    SESSION_STATE_OPEN,
    SESSION_STATE_REFUSED_VERSION, // The other computer has another version of the program
    SESSION_STATE_REFUSED_FULL,
    SESSION_STATE_LOST
} SessionState;

typedef struct Session Session;

Session *Session_CreateHost(const SessionHero *hero, uint32_t seed);
Session *Session_CreateClient(const SessionHero *hero, const Link *link);
void     Session_AddLink(Session *session, const Link *link); // Somebody has connected to the host
void     Session_Destroy(Session **session);                  // Also closes all links

// Sends and receives. The time is in milliseconds since the last call.
void Session_Update(Session *session, uint64_t delta);

SessionState         Session_GetState(const Session *session);
bool                 Session_IsHost(const Session *session);
uint32_t             Session_GetSeed(const Session *session); // Of the world, the same for everybody
int                  Session_GetOwnNumber(const Session *session);
const SessionPlayer *Session_GetPlayer(const Session *session, int number); // Others and oneself
int                  Session_CountPlayers(const Session *session);

void Session_SetHero(Session *session, const SessionHero *hero); // Only sent if something is different
void Session_SetPose(Session *session, const SessionPose *pose); // Sent several times per second

// Who came or left since the last call. Returns false if there is nothing new.
bool Session_TakeNews(Session *session, char name[HERO_NAME_MAX_LENGTH + 1], bool *joined);

#endif // ABYSS_SESSION_H
