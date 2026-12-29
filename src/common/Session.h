#ifndef ABYSS_SESSION_H
#define ABYSS_SESSION_H

#include "HeroLook.h"
#include "ItemRecord.h"
#include "MonsterRecord.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// A game that several players share. One of them is the host, all others are connected to the host only, who passes
// everything on. It knows nothing about sockets and drawing.
// Has to change with every message, only equal ones can play together. The messages are described in docs/PROTOCOL.md
#define SESSION_VERSION     8
#define SESSION_MAX_PLAYERS 8
#define SESSION_HOST        0 // The number of the host
#define SESSION_MAX_AREAS   64
#define SESSION_NOBODY      (-1)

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
    Fighter  fighter; // Only what matters when the hero is attacked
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
    bool     safe;   // Cannot be attacked, in the town or after death
} SessionPose;

typedef struct SessionPlayer {
    bool        present;
    uint32_t    visit; // Another one for everybody who gets this number after somebody else
    SessionHero hero;
    bool        away;   // For a moment, the place is kept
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

// Sends what is still waiting, as far as it is possible now. Returns true when nothing is left.
bool Session_Flush(Session *session);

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

// The monsters of an area are controlled by one of the players who are there. All others there follow. Tell where the
// hero is with Session_Enter; the answer is the last known state of the monsters, and who controls them.
void Session_Enter(Session *session, int area);
int  Session_GetOwner(const Session *session, int area); // SESSION_NOBODY until it is known

typedef enum SessionEventType {
    SESSION_EVENT_MONSTERS, // To the area, from the owner: monster records until the end of the message
    SESSION_EVENT_CATCH_UP, // The same from the host for somebody who has just come, nothing of that is news
    SESSION_EVENT_ORDERS,   // To the owner of an area: monster orders until the end
    SESSION_EVENT_HURT,     // To a player: damage
    SESSION_EVENT_SHOTS,    // To the area: what monsters shoot
    SESSION_EVENT_MISSILES, // To the area: what heroes shoot, only for show
    SESSION_EVENT_ALLIES,   // To the area: all who fight for the sender
    SESSION_EVENT_WOUND,    // To a player: what a monster did to one of those
    SESSION_EVENT_PORTAL,   // To everybody: the town portal of the sender
    SESSION_EVENT_PROGRESS, // To everybody: what was achieved in a quest
    SESSION_EVENT_DROP,     // To the host: item records without an id, something falls to the ground in the area
    SESSION_EVENT_ITEMS,    // To the area, from the host: u8 1 if they lie there for a while, then item records
    SESSION_EVENT_TAKE,     // To the host: u32 id, somebody wants the item
    SESSION_EVENT_GIVEN,    // To that player, from the host: the item record
    SESSION_EVENT_GONE,     // To the area, from the host: u32 id, somebody else has it
    SESSION_EVENT_OPEN,     // To the host: u16 index of a chest, somebody wants to open it
    SESSION_EVENT_OPENED,   // To the area, from the host: u8 1 if it is old, u8 number of the player, u16 index
    SESSION_EVENT_CHAT,     // To everybody: a text
    SESSION_EVENT_VOICE,    // To everybody: samples of a voice until the end. Left out if the connection is too slow
    SESSION_EVENT_COUNT
} SessionEventType;

// Something that happened on another computer
typedef struct SessionEvent {
    SessionEventType type;
    int              from;
    int              target;  // The area, or the own number. Zero for everybody
    Message          content; // Ready to be read
} SessionEvent;

Message Session_StartEvent(void); // Empty, for the content
void    Session_SendEvent(Session *session, SessionEventType type, int target, const Message *content);
bool    Session_TakeEvent(Session *session, SessionEvent *event); // Returns false if there are no more

typedef enum SessionNewsType {
    SESSION_NEWS_JOINED,
    SESSION_NEWS_LEFT,
    SESSION_NEWS_AWAY, // But may come back
    SESSION_NEWS_BACK
} SessionNewsType;

// Who came or left since the last call. Returns false if there is nothing new.
bool Session_TakeNews(Session *session, char name[HERO_NAME_MAX_LENGTH + 1], SessionNewsType *type);

// Tablets stop programs that nobody sees. Say so before and after, then the others wait longer.
void Session_SetAway(Session *session, bool away);
void Session_Leave(Session *session); // For good. Otherwise the others wait for a new connection

// A client whose connection breaks can come back with a new link, and nothing that was sent is lost. Until then, or
// while the host is away, the game has to wait.
bool     Session_IsWaiting(const Session *session);
uint64_t Session_GetPatience(const Session *session); // Milliseconds until the session gives up
bool     Session_NeedsLink(const Session *session);
void     Session_Return(Session *session, const Link *link); // Takes the link in any case
bool     Session_TakeReturn(Session *session);               // True once after coming back. Enter the area again then
void     Session_GiveUp(Session *session);                   // Do not wait any longer

void Session_SetSalt(Session *session, uint32_t salt); // Any number, so that nobody comes back to another game

#endif // ABYSS_SESSION_H
