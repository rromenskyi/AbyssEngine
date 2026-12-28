#include "Session.h"
#include "Logging.h"
#include "Message.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC           0x59424121U
#define HEADER_SIZE     2       // The size of the message
#define MAX_QUEUE       1048576 // Whoever cannot take more is gone
#define POSE_INTERVAL   50      // Milliseconds
#define SILENCE_LIMIT   30000   // Loading a level may take long
#define PING_INTERVAL   2000
#define GREETING_LIMIT  5000
#define MAX_NEWS        16
#define NOBODY_YET      (-1)
#define NO_OWNER        255 // In messages
#define EVENT_HEADER    4
#define MAX_EVENTS      4096
#define MAX_VOICE_QUEUE 32768
#define MAX_ITEMS       512 // On the ground of an area, the oldest ones disappear
#define MAX_OPENED      512
#define ITEMS_SIZE      3000 // Of a message with several of them, one more always fits

typedef enum MessageType {
    MESSAGE_HELLO,   // From a new player: magic, version, hero
    MESSAGE_WELCOME, // The answer: number, seed
    MESSAGE_REFUSED, // Or this one: state
    MESSAGE_HERO,    // Number, whether the player has come just now, hero
    MESSAGE_POSE,    // Number, pose
    MESSAGE_LEFT,    // Number
    MESSAGE_PING,    // Nothing, but shows that somebody is there
    MESSAGE_ENTER,   // Number, area
    MESSAGE_OWNER,   // Area, number
    MESSAGE_EVENT    // Number of the sender, type, target, content
} MessageType;

typedef struct Peer {
    bool     used;
    Link     link;
    bool     greeted; // The number is valid
    int      number;  // Of the player at the other end
    bool     leaving; // Closed as soon as everything is sent
    uint64_t silence; // Milliseconds since the last bytes
    uint8_t  input[HEADER_SIZE + MESSAGE_MAX_SIZE];
    size_t   input_size;
    uint8_t *output;
    size_t   output_size;
    size_t   output_capacity;
} Peer;

typedef struct News {
    char name[HERO_NAME_MAX_LENGTH + 1];
    bool joined;
} News;

typedef struct Event {
    struct Event    *next;
    SessionEventType type;
    int              from;
    int              target;
    size_t           size;
    uint8_t          data[]; // The content
} Event;

// What the host remembers about an area
typedef struct AreaMemory {
    MonsterRecord *records; // By index, NULL until something has changed
    bool          *known;
    ItemRecord    *items; // From the oldest to the newest
    int            item_count;
    uint16_t       opened[MAX_OPENED]; // Chests
    int            opened_count;
} AreaMemory;

struct Session {
    bool          host;
    SessionState  state;
    uint32_t      seed;
    int           number;
    SessionPlayer players[SESSION_MAX_PLAYERS];
    SessionPlayer self;                       // Until there is a number
    Peer          peers[SESSION_MAX_PLAYERS]; // Clients only have the first one, the host has a spare one for refusals
    uint64_t      pose_time;
    uint64_t      ping_time;
    News          news[MAX_NEWS];
    int           news_count;
    int           areas[SESSION_MAX_PLAYERS]; // Where they are, only the host knows about the others
    int           owners[SESSION_MAX_AREAS];
    AreaMemory    memory[SESSION_MAX_AREAS];
    Event        *first_event;
    Event        *last_event;
    int           event_count;
    uint32_t      last_item; // The last id
    uint32_t      visits;
};

static void Session__AddNews(Session *session, const char *name, bool joined) {
    if (session->news_count < MAX_NEWS) {
        News *news = &session->news[session->news_count++];
        snprintf(news->name, sizeof(news->name), "%s", name);
        news->joined = joined;
    }
}

static void Session__Send(Peer *peer, const Message *message) {
    const size_t size = HEADER_SIZE + message->size;
    if (!peer->used || message->broken) {
        return;
    }
    if (peer->output_size + size > peer->output_capacity) {
        peer->output_capacity = (peer->output_size + size) * 2;
        peer->output          = realloc(peer->output, peer->output_capacity);
        FAIL_IF_NULL(peer->output);
    }
    uint8_t *target = &peer->output[peer->output_size];
    target[0]       = (uint8_t)message->size;
    target[1]       = (uint8_t)(message->size >> 8);
    memcpy(&target[HEADER_SIZE], message->data, message->size);
    peer->output_size += size;
}

// The host sends to everybody except for one player, a client only knows the host
static void Session__SendAll(Session *session, const Message *message, int except) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (session->peers[i].greeted && session->peers[i].number != except) {
            Session__Send(&session->peers[i], message);
        }
    }
}

static int Session__Limit(int value, int limit) { return value < 0 ? 0 : (value > limit ? limit : value); }

static void Session__WriteHero(Message *message, const SessionHero *hero) {
    Message_WriteText(message, hero->name);
    Message_WriteU32(message, hero->build);
    Message_WriteU8(message, hero->hero_class);
    Message_WriteU8(message, hero->level);
    Message_WriteU8(message, hero->shape);
    Message_WriteText(message, hero->look.weapon_class);
    for (int i = 0; i < BODY_PART_COUNT; i++) {
        Message_WriteText(message, hero->look.parts[i]);
    }
    Message_WriteU32(message, (uint32_t)Session__Limit(hero->fighter.defense, 1000000));
    Message_WriteU8(message, (uint32_t)Session__Limit(hero->fighter.block, 100));
    Message_WriteU8(message, (uint32_t)Session__Limit(hero->fighter.dodge, 100));
    Message_WriteU8(message, (uint32_t)Session__Limit(hero->fighter.avoid, 100));
    Message_WriteU16(message, (uint32_t)Session__Limit(hero->fighter.thorns, 65535));
    Message_WriteU16(message, (uint32_t)Session__Limit(hero->fighter.thorns_percent, 65535));
}

// The names become parts of paths
static bool Session__IsPlain(const char *text) {
    while (isalnum((unsigned char)*text)) {
        text++;
    }
    return *text == '\0';
}

static bool Session__ReadHero(Message *message, SessionHero *hero) {
    memset(hero, 0, sizeof(*hero));
    Message_ReadText(message, hero->name, sizeof(hero->name));
    hero->build      = Message_ReadU32(message);
    hero->hero_class = Message_ReadU8(message);
    hero->level      = Message_ReadU8(message);
    hero->shape      = Message_ReadU8(message);
    Message_ReadText(message, hero->look.weapon_class, sizeof(hero->look.weapon_class));
    bool valid = Session__IsPlain(hero->look.weapon_class);
    for (int i = 0; i < BODY_PART_COUNT; i++) {
        Message_ReadText(message, hero->look.parts[i], sizeof(hero->look.parts[i]));
        valid = valid && Session__IsPlain(hero->look.parts[i]);
    }
    hero->fighter.level          = hero->level;
    hero->fighter.defense        = Session__Limit((int)(Message_ReadU32(message) & 0x7FFFFFFF), 1000000);
    hero->fighter.block          = Message_ReadU8(message);
    hero->fighter.dodge          = Message_ReadU8(message);
    hero->fighter.avoid          = Message_ReadU8(message);
    hero->fighter.thorns         = Message_ReadU16(message);
    hero->fighter.thorns_percent = Message_ReadU16(message);
    for (const char *ch = hero->name; *ch != '\0'; ch++) {
        valid = valid && isprint((unsigned char)*ch);
    }
    return valid && !message->broken && hero->name[0] != '\0' && hero->hero_class < HERO_CLASS_COUNT;
}

static bool Session__IsSameHero(const SessionHero *a, const SessionHero *b) {
    bool same = strcmp(a->name, b->name) == 0 && a->build == b->build && a->hero_class == b->hero_class &&
                a->level == b->level && a->shape == b->shape &&
                strcmp(a->look.weapon_class, b->look.weapon_class) == 0 && a->fighter.defense == b->fighter.defense &&
                a->fighter.block == b->fighter.block && a->fighter.dodge == b->fighter.dodge &&
                a->fighter.avoid == b->fighter.avoid && a->fighter.thorns == b->fighter.thorns &&
                a->fighter.thorns_percent == b->fighter.thorns_percent;
    for (int i = 0; i < BODY_PART_COUNT && same; i++) {
        same = strcmp(a->look.parts[i], b->look.parts[i]) == 0;
    }
    return same;
}

static void Session__WritePose(Message *message, const SessionPose *pose) {
    Message_WriteU8(message, pose->area);
    Message_WritePosition(message, pose->x);
    Message_WritePosition(message, pose->y);
    Message_WriteU8(message, pose->mode);
    Message_WriteU8(message, pose->once);
    Message_WriteU8(message, pose->plays);
    Message_WriteU16(message, pose->facing);
    Message_WriteU8(message, pose->life);
    Message_WriteU8(message, pose->safe);
}

static SessionPose Session__ReadPose(Message *message) {
    SessionPose pose;
    pose.area   = Message_ReadU8(message);
    pose.x      = Message_ReadPosition(message);
    pose.y      = Message_ReadPosition(message);
    pose.mode   = Message_ReadU8(message);
    pose.once   = Message_ReadU8(message) != 0;
    pose.plays  = Message_ReadU8(message);
    pose.facing = Message_ReadU16(message);
    pose.life   = Message_ReadU8(message);
    pose.safe   = Message_ReadU8(message) != 0;
    return pose;
}

static Message Session__Start(MessageType type) {
    Message message;
    message.size     = 0;
    message.position = 0;
    message.broken   = false;
    Message_WriteU8(&message, type);
    return message;
}

static Message Session__CreateHeroMessage(const Session *session, int number, bool fresh) {
    Message message = Session__Start(MESSAGE_HERO);
    Message_WriteU8(&message, (uint32_t)number);
    Message_WriteU8(&message, fresh);
    Session__WriteHero(&message, &session->players[number].hero);
    return message;
}

static Message Session__CreatePoseMessage(const Session *session, int number) {
    Message message = Session__Start(MESSAGE_POSE);
    Message_WriteU8(&message, (uint32_t)number);
    Session__WritePose(&message, &session->players[number].pose);
    return message;
}

static Peer *Session__FindPeer(Session *session, int number) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (session->peers[i].greeted && session->peers[i].number == number) {
            return &session->peers[i];
        }
    }
    return NULL;
}

static void Session__AddEvent(Session *session, SessionEventType type, int from, int target, const uint8_t *data,
                              size_t size) {
    if (session->event_count >= MAX_EVENTS) {
        return; // Nobody takes them
    }
    Event *event = malloc(sizeof(Event) + size);
    FAIL_IF_NULL(event);
    event->next   = NULL;
    event->type   = type;
    event->from   = from;
    event->target = target;
    event->size   = size;
    memcpy(event->data, data, size);
    if (session->last_event == NULL) {
        session->first_event = event;
    } else {
        session->last_event->next = event;
    }
    session->last_event = event;
    session->event_count++;
}

// Gives an event to one player, who may be the one at this computer
static void Session__GiveEvent(Session *session, int number, SessionEventType type, int from, int target,
                               const uint8_t *data, size_t size) {
    if (number == session->number) {
        Session__AddEvent(session, type, from, target, data, size);
        return;
    }
    Peer   *peer    = Session__FindPeer(session, session->host ? number : SESSION_HOST);
    Message message = Session__Start(MESSAGE_EVENT);
    Message_WriteU8(&message, (uint32_t)from);
    Message_WriteU8(&message, (uint32_t)type);
    Message_WriteU8(&message, (uint32_t)target);
    if (type == SESSION_EVENT_VOICE && peer != NULL && peer->output_size > MAX_VOICE_QUEUE) {
        return; // Nobody wants to hear it much later
    }
    if (peer != NULL && message.size + size <= sizeof(message.data)) {
        memcpy(&message.data[message.size], data, size);
        message.size += size;
        Session__Send(peer, &message);
    }
}

static bool Session__Remember(Session *session, int area, const uint8_t *data, size_t size) {
    AreaMemory *memory  = &session->memory[area];
    Message     message = Session_StartEvent();
    memcpy(message.data, data, size);
    message.size = size;
    if (memory->records == NULL) {
        memory->records = calloc(MONSTER_RECORD_MAX_INDEX, sizeof(MonsterRecord));
        memory->known   = calloc(MONSTER_RECORD_MAX_INDEX, sizeof(bool));
        FAIL_IF_NULL(memory->records);
        FAIL_IF_NULL(memory->known);
    }
    while (!Message_IsComplete(&message) && !message.broken) {
        const MonsterRecord record = MonsterRecord_Read(&message);
        if (!message.broken) {
            memory->records[record.index] = record;
            memory->known[record.index]   = true;
        }
    }
    return !message.broken;
}

static void Session__TellArea(Session *session, SessionEventType type, int area, const Message *content, int except) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (i != except && session->players[i].present && session->areas[i] == area) {
            Session__GiveEvent(session, i, type, SESSION_HOST, area, content->data, content->size);
        }
    }
}

// The host decides about everything that only one player can have
static bool Session__DropItems(Session *session, int area, Message *list) {
    AreaMemory *memory = &session->memory[area];
    if (memory->items == NULL) {
        memory->items = calloc(MAX_ITEMS, sizeof(ItemRecord));
        FAIL_IF_NULL(memory->items);
    }
    while (!Message_IsComplete(list)) {
        ItemRecord record  = ItemRecord_Read(list);
        Message    content = Session_StartEvent();
        if (list->broken) {
            return false;
        }
        if (memory->item_count == MAX_ITEMS) {
            Message gone = Session_StartEvent();
            Message_WriteU32(&gone, memory->items[0].id);
            Session__TellArea(session, SESSION_EVENT_GONE, area, &gone, SESSION_NOBODY);
            memory->item_count--;
            memmove(&memory->items[0], &memory->items[1], (size_t)memory->item_count * sizeof(ItemRecord));
        }
        record.id                           = ++session->last_item;
        memory->items[memory->item_count++] = record;
        Message_WriteU8(&content, 0);
        ItemRecord_Write(&content, &record);
        Session__TellArea(session, SESSION_EVENT_ITEMS, area, &content, SESSION_NOBODY);
    }
    return true;
}

static void Session__GiveItem(Session *session, int number, int area, uint32_t id) {
    AreaMemory *memory = &session->memory[area];
    Message     gone   = Session_StartEvent();
    int         index  = 0;
    Message_WriteU32(&gone, id);
    while (index < memory->item_count && memory->items[index].id != id) {
        index++;
    }
    if (index == memory->item_count || session->areas[number] != area) { // Somebody else was faster
        Session__GiveEvent(session, number, SESSION_EVENT_GONE, SESSION_HOST, area, gone.data, gone.size);
        return;
    }
    Message content = Session_StartEvent();
    ItemRecord_Write(&content, &memory->items[index]);
    memory->item_count--;
    memmove(&memory->items[index], &memory->items[index + 1],
            (size_t)(memory->item_count - index) * sizeof(ItemRecord));
    Session__TellArea(session, SESSION_EVENT_GONE, area, &gone, SESSION_NOBODY);
    Session__GiveEvent(session, number, SESSION_EVENT_GIVEN, SESSION_HOST, area, content.data, content.size);
}

static Message Session__CreateOpened(bool old, int number, uint16_t index) {
    Message content = Session_StartEvent();
    Message_WriteU8(&content, old);
    Message_WriteU8(&content, (uint32_t)number);
    Message_WriteU16(&content, index);
    return content;
}

static void Session__OpenChest(Session *session, int number, int area, uint16_t index) {
    AreaMemory *memory = &session->memory[area];
    for (int i = 0; i < memory->opened_count; i++) {
        if (memory->opened[i] == index) {
            return;
        }
    }
    if (session->areas[number] == area && memory->opened_count < MAX_OPENED) {
        const Message content                  = Session__CreateOpened(false, number, index);
        memory->opened[memory->opened_count++] = index;
        Session__TellArea(session, SESSION_EVENT_OPENED, area, &content, SESSION_NOBODY);
    }
}

// Things that lie or are open for a while already
static void Session__ShowThings(Session *session, int number, int area) {
    const AreaMemory *memory = &session->memory[area];
    Message           list   = Session_StartEvent();
    Message_WriteU8(&list, 1);
    for (int i = 0; i < memory->item_count; i++) {
        ItemRecord_Write(&list, &memory->items[i]);
        if (list.size > ITEMS_SIZE || i == memory->item_count - 1) {
            Session__GiveEvent(session, number, SESSION_EVENT_ITEMS, SESSION_HOST, area, list.data, list.size);
            list = Session_StartEvent();
            Message_WriteU8(&list, 1);
        }
    }
    for (int i = 0; i < memory->opened_count; i++) {
        const Message content = Session__CreateOpened(true, SESSION_HOST, memory->opened[i]);
        Session__GiveEvent(session, number, SESSION_EVENT_OPENED, SESSION_HOST, area, content.data, content.size);
    }
}

// Requests that the host answers itself. Returns false if the sender may not do this.
static bool Session__Decide(Session *session, SessionEventType type, int from, int area, const uint8_t *data,
                            size_t size) {
    Message content = Session_StartEvent();
    memcpy(content.data, data, size);
    content.size = size;
    if (type == SESSION_EVENT_DROP) {
        return Session__DropItems(session, area, &content);
    }
    const uint32_t wish = type == SESSION_EVENT_TAKE ? Message_ReadU32(&content) : Message_ReadU16(&content);
    if (!Message_IsComplete(&content)) {
        return false;
    }
    if (type == SESSION_EVENT_TAKE) {
        Session__GiveItem(session, from, area, wish);
    } else {
        Session__OpenChest(session, from, area, (uint16_t)wish);
    }
    return true;
}

// The host passes events on to those they are for. Returns false if the sender may not do this.
static bool Session__Route(Session *session, SessionEventType type, int from, int target, const uint8_t *data,
                           size_t size) {
    if (type == SESSION_EVENT_HURT || type == SESSION_EVENT_WOUND) {
        if (target < 0 || target >= SESSION_MAX_PLAYERS) {
            return false;
        }
        if (session->players[target].present) {
            Session__GiveEvent(session, target, type, from, target, data, size);
        }
        return true;
    }
    if (type == SESSION_EVENT_PORTAL || type == SESSION_EVENT_PROGRESS || type == SESSION_EVENT_CHAT ||
        type == SESSION_EVENT_VOICE) {
        for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
            if (i != from && session->players[i].present) {
                Session__GiveEvent(session, i, type, from, 0, data, size);
            }
        }
        return true;
    }
    if (target < 0 || target >= SESSION_MAX_AREAS) {
        return false;
    }
    if (type == SESSION_EVENT_DROP || type == SESSION_EVENT_TAKE || type == SESSION_EVENT_OPEN) {
        return Session__Decide(session, type, from, target, data, size);
    }
    if (type == SESSION_EVENT_ORDERS) {
        const int owner = session->owners[target];
        if (owner != SESSION_NOBODY) { // Also back to the sender, who may have become the owner in the meantime
            Session__GiveEvent(session, owner, type, from, target, data, size);
        }
        return true;
    }
    if (type == SESSION_EVENT_MONSTERS || type == SESSION_EVENT_SHOTS) {
        if (session->owners[target] != from) {
            return true; // Too late, somebody else has taken over
        }
        if (type == SESSION_EVENT_MONSTERS && !Session__Remember(session, target, data, size)) {
            return false;
        }
    } else if (type != SESSION_EVENT_MISSILES && type != SESSION_EVENT_ALLIES) {
        return false;
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (i != from && session->players[i].present && session->areas[i] == target) {
            Session__GiveEvent(session, i, type, from, target, data, size);
        }
    }
    return true;
}

static void Session__SetOwner(Session *session, int area, int number) {
    Message message       = Session__Start(MESSAGE_OWNER);
    session->owners[area] = number;
    Message_WriteU8(&message, (uint32_t)area);
    Message_WriteU8(&message, number == SESSION_NOBODY ? NO_OWNER : (uint32_t)number);
    Session__SendAll(session, &message, NOBODY_YET);
}

// Somebody else has to take care of the area if the owner is not there any more. Without anybody it stays as it is.
static void Session__LeaveArea(Session *session, int number) {
    const int area         = session->areas[number];
    session->areas[number] = SESSION_NOBODY;
    if (area == SESSION_NOBODY || session->owners[area] != number) {
        return;
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (session->players[i].present && session->areas[i] == area) {
            Session__SetOwner(session, area, i);
            return;
        }
    }
    Session__SetOwner(session, area, SESSION_NOBODY);
}

// Only for the host. Whoever comes gets to know what happened there.
static void Session__EnterArea(Session *session, int number, int area) {
    const AreaMemory *memory = &session->memory[area];
    Message           list   = Session_StartEvent();
    int               count  = 0;
    Session__LeaveArea(session, number);
    session->areas[number] = area;
    for (int i = 0; memory->records != NULL && i < MONSTER_RECORD_MAX_INDEX; i++) {
        if (memory->known[i]) {
            MonsterRecord_Write(&list, &memory->records[i]);
            count++;
        }
        if (count == MONSTER_RECORDS_A_TIME || (i == MONSTER_RECORD_MAX_INDEX - 1 && count > 0)) {
            Session__GiveEvent(session, number, SESSION_EVENT_CATCH_UP, SESSION_HOST, area, list.data, list.size);
            list  = Session_StartEvent();
            count = 0;
        }
    }
    Session__ShowThings(session, number, area);
    Session__SetOwner(session, area, session->owners[area] == SESSION_NOBODY ? number : session->owners[area]);
}

static void Session__RemovePlayer(Session *session, int number) {
    if (session->players[number].present) {
        if (session->host) {
            Session__LeaveArea(session, number);
        }
        Session__AddNews(session, session->players[number].hero.name, false);
        memset(&session->players[number], 0, sizeof(SessionPlayer));
    }
}

static void Session__ClosePeer(Session *session, Peer *peer) {
    if (!peer->used) {
        return;
    }
    peer->link.close(peer->link.context);
    free(peer->output);
    const bool greeted = peer->greeted;
    const int  number  = peer->number;
    memset(peer, 0, sizeof(*peer));
    if (session->host && greeted) {
        Message message = Session__Start(MESSAGE_LEFT);
        Message_WriteU8(&message, (uint32_t)number);
        Session__RemovePlayer(session, number);
        Session__SendAll(session, &message, number);
    } else if (!session->host && session->state <= SESSION_STATE_OPEN) {
        session->state = SESSION_STATE_LOST;
        for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
            if (i != session->number) {
                Session__RemovePlayer(session, i);
            }
        }
    }
}

static Peer *Session__OpenPeer(Session *session, const Link *link) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Peer *peer = &session->peers[i];
        if (!peer->used) {
            memset(peer, 0, sizeof(*peer));
            peer->used   = true;
            peer->link   = *link;
            peer->number = NOBODY_YET;
            return peer;
        }
    }
    link->close(link->context);
    return NULL;
}

static Session *Session__Create(const SessionHero *hero) {
    Session *result = calloc(1, sizeof(Session));
    FAIL_IF_NULL(result);
    result->self.present = true;
    result->self.hero    = *hero;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        result->areas[i] = SESSION_NOBODY;
    }
    for (int i = 0; i < SESSION_MAX_AREAS; i++) {
        result->owners[i] = SESSION_NOBODY;
    }
    return result;
}

Session *Session_CreateHost(const SessionHero *hero, uint32_t seed) {
    Session *result               = Session__Create(hero);
    result->host                  = true;
    result->state                 = SESSION_STATE_OPEN;
    result->seed                  = seed;
    result->number                = SESSION_HOST;
    result->players[SESSION_HOST] = result->self;
    return result;
}

Session *Session_CreateClient(const SessionHero *hero, const Link *link) {
    Session *result = Session__Create(hero);
    Peer    *peer   = Session__OpenPeer(result, link);
    Message  hello  = Session__Start(MESSAGE_HELLO);
    result->number  = NOBODY_YET;
    Message_WriteU32(&hello, MAGIC);
    Message_WriteU16(&hello, SESSION_VERSION);
    Session__WriteHero(&hello, hero);
    Session__Send(peer, &hello);
    return result;
}

void Session_AddLink(Session *session, const Link *link) { Session__OpenPeer(session, link); }

void Session_Destroy(Session **session) {
    if (*session == NULL) {
        return;
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Peer *peer = &(*session)->peers[i];
        if (peer->used) {
            peer->link.close(peer->link.context);
            free(peer->output);
        }
    }
    for (int i = 0; i < SESSION_MAX_AREAS; i++) {
        free((*session)->memory[i].records);
        free((*session)->memory[i].known);
        free((*session)->memory[i].items);
    }
    while ((*session)->first_event != NULL) {
        Event *next = (*session)->first_event->next;
        free((*session)->first_event);
        (*session)->first_event = next;
    }
    free(*session);
    *session = NULL;
}

static void Session__Refuse(Peer *peer, SessionState reason) {
    Message message = Session__Start(MESSAGE_REFUSED);
    Message_WriteU8(&message, reason);
    Session__Send(peer, &message);
    peer->leaving = true;
}

// Returns false if the other side is no player
static bool Session__Greet(Session *session, Peer *peer, Message *hello) {
    SessionHero hero;
    int         number = NOBODY_YET;
    if (peer->greeted || Message_ReadU32(hello) != MAGIC) {
        return false;
    }
    if (Message_ReadU16(hello) != SESSION_VERSION) {
        Session__Refuse(peer, SESSION_STATE_REFUSED_VERSION); // The rest may look different
        return true;
    }
    if (!Session__ReadHero(hello, &hero) || !Message_IsComplete(hello)) {
        return false;
    }
    for (int i = SESSION_MAX_PLAYERS - 1; i > SESSION_HOST; i--) {
        number = session->players[i].present ? number : i;
    }
    if (number == NOBODY_YET) {
        Session__Refuse(peer, SESSION_STATE_REFUSED_FULL);
        return true;
    }
    Message welcome = Session__Start(MESSAGE_WELCOME);
    Message_WriteU8(&welcome, (uint32_t)number);
    Message_WriteU32(&welcome, session->seed);
    Session__Send(peer, &welcome);
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (session->players[i].present) {
            const Message other = Session__CreateHeroMessage(session, i, false);
            Session__Send(peer, &other);
        }
        if (session->players[i].placed) {
            const Message pose = Session__CreatePoseMessage(session, i);
            Session__Send(peer, &pose);
        }
    }
    session->players[number] = (SessionPlayer){.present = true, .visit = ++session->visits, .hero = hero};
    peer->greeted            = true;
    peer->number             = number;
    const Message news       = Session__CreateHeroMessage(session, number, true);
    Session__SendAll(session, &news, number);
    Session__AddNews(session, hero.name, true);
    return true;
}

// Returns false if the message makes no sense, the connection is closed then
static bool Session__Handle(Session *session, Peer *peer, Message *message) {
    const MessageType type = (MessageType)Message_ReadU8(message);
    if (session->host && type == MESSAGE_HELLO) {
        return Session__Greet(session, peer, message);
    }
    if (!session->host && !peer->greeted) {
        if (type == MESSAGE_REFUSED) {
            const uint8_t reason = Message_ReadU8(message);
            session->state =
                reason == SESSION_STATE_REFUSED_FULL ? SESSION_STATE_REFUSED_FULL : SESSION_STATE_REFUSED_VERSION;
            peer->leaving = true;
            return !message->broken;
        }
        const int number = Message_ReadU8(message);
        session->seed    = Message_ReadU32(message);
        if (type != MESSAGE_WELCOME || number == SESSION_HOST || number >= SESSION_MAX_PLAYERS ||
            !Message_IsComplete(message)) {
            return false;
        }
        session->number          = number;
        session->players[number] = session->self;
        session->state           = SESSION_STATE_OPEN;
        peer->greeted            = true;
        peer->number             = SESSION_HOST;
        return true;
    }
    if (!peer->greeted) {
        return false;
    }

    if (type == MESSAGE_PING) {
        return Message_IsComplete(message);
    }

    if (!session->host && type == MESSAGE_OWNER) {
        const int area  = Message_ReadU8(message);
        const int owner = Message_ReadU8(message);
        if (!Message_IsComplete(message) || area >= SESSION_MAX_AREAS ||
            (owner != NO_OWNER && owner >= SESSION_MAX_PLAYERS)) {
            return false;
        }
        session->owners[area] = owner == NO_OWNER ? SESSION_NOBODY : owner;
        return true;
    }
    if (type == MESSAGE_EVENT) {
        const int      from   = Message_ReadU8(message);
        const int      event  = Message_ReadU8(message);
        const int      target = Message_ReadU8(message);
        const uint8_t *data   = &message->data[message->position];
        const size_t   size   = message->size - message->position;
        if (message->broken || event >= SESSION_EVENT_COUNT || from >= SESSION_MAX_PLAYERS) {
            return false;
        }
        if (session->host) {
            return Session__Route(session, (SessionEventType)event, peer->number, target, data, size);
        }
        Session__AddEvent(session, (SessionEventType)event, from, target, data, size);
        return true;
    }

    // Clients can only speak for themselves
    const int told   = Message_ReadU8(message);
    const int number = session->host ? peer->number : told;
    if (number >= SESSION_MAX_PLAYERS || (!session->host && number == session->number)) {
        return false;
    }
    SessionPlayer *player = &session->players[number];
    switch (type) {
    case MESSAGE_HERO: {
        SessionHero hero;
        const bool  fresh = Message_ReadU8(message) != 0;
        if (!Session__ReadHero(message, &hero) || !Message_IsComplete(message)) {
            return false;
        }
        if (fresh && !player->present) {
            Session__AddNews(session, hero.name, true);
        }
        player->visit   = player->present ? player->visit : ++session->visits;
        player->present = true;
        player->hero    = hero;
        break;
    }
    case MESSAGE_POSE: {
        const SessionPose pose = Session__ReadPose(message);
        if (!Message_IsComplete(message) || !player->present) {
            return false;
        }
        player->pose   = pose;
        player->placed = true;
        break;
    }
    case MESSAGE_ENTER: {
        const int area = Message_ReadU8(message);
        if (!session->host || !Message_IsComplete(message) || area >= SESSION_MAX_AREAS) {
            return false;
        }
        Session__EnterArea(session, number, area);
        return true;
    }
    case MESSAGE_LEFT:
        if (session->host || !Message_IsComplete(message)) {
            return false;
        }
        Session__RemovePlayer(session, number);
        return true;
    default:
        return false;
    }
    if (session->host) {
        const Message copy = type == MESSAGE_HERO ? Session__CreateHeroMessage(session, number, false)
                                                  : Session__CreatePoseMessage(session, number);
        Session__SendAll(session, &copy, number);
    }
    return true;
}

// Returns false if the connection has to be closed
static bool Session__Receive(Session *session, Peer *peer) {
    while (!peer->leaving) {
        const int count = peer->link.receive(peer->link.context, &peer->input[peer->input_size],
                                             sizeof(peer->input) - peer->input_size);
        if (count <= 0) {
            return count == 0;
        }
        peer->silence     = 0;
        peer->input_size += (size_t)count;
        size_t start      = 0;
        while (peer->input_size - start >= HEADER_SIZE) {
            const size_t size = peer->input[start] | ((size_t)peer->input[start + 1] << 8);
            if (size == 0 || size > MESSAGE_MAX_SIZE) {
                return false;
            }
            if (peer->input_size - start < HEADER_SIZE + size) {
                break;
            }
            Message message = Session__Start(MESSAGE_HELLO);
            message.size    = size;
            memcpy(message.data, &peer->input[start + HEADER_SIZE], size);
            start += HEADER_SIZE + size;
            if (!Session__Handle(session, peer, &message)) {
                LOG_WARN("A player sent something wrong");
                return false;
            }
        }
        peer->input_size -= start;
        memmove(peer->input, &peer->input[start], peer->input_size);
    }
    return true;
}

static bool Session__Flush(Peer *peer) {
    size_t sent = 0;
    while (sent < peer->output_size) {
        const int count = peer->link.send(peer->link.context, &peer->output[sent], peer->output_size - sent);
        if (count < 0) {
            return false;
        }
        if (count == 0) {
            break;
        }
        sent += (size_t)count;
    }
    peer->output_size -= sent;
    if (sent > 0) {
        memmove(peer->output, &peer->output[sent], peer->output_size);
    }
    return peer->output_size <= MAX_QUEUE && !(peer->leaving && peer->output_size == 0);
}

void Session_Update(Session *session, uint64_t delta) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Peer *peer = &session->peers[i];
        if (!peer->used) {
            continue;
        }
        const uint64_t limit  = peer->greeted || !session->host ? SILENCE_LIMIT : GREETING_LIMIT;
        peer->silence        += delta < 1000 ? delta : 1000; // The program itself may have been busy
        if (!Session__Receive(session, peer) || peer->silence > limit) {
            Session__ClosePeer(session, peer);
        }
    }
    session->ping_time += delta;
    if (session->ping_time >= PING_INTERVAL) {
        const Message message = Session__Start(MESSAGE_PING);
        session->ping_time    = 0;
        Session__SendAll(session, &message, NOBODY_YET);
    }
    session->pose_time += delta;
    if (session->pose_time >= POSE_INTERVAL && session->number != NOBODY_YET &&
        session->players[session->number].placed) {
        const Message message = Session__CreatePoseMessage(session, session->number);
        session->pose_time    = 0;
        Session__SendAll(session, &message, session->number);
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (session->peers[i].used && !Session__Flush(&session->peers[i])) {
            Session__ClosePeer(session, &session->peers[i]);
        }
    }
}

bool Session_Flush(Session *session) {
    bool result = true;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Peer *peer = &session->peers[i];
        if (peer->used && peer->output_size > 0) {
            if (Session__Flush(peer)) {
                result = result && peer->output_size == 0;
            } else {
                peer->output_size = 0; // It cannot be reached any more
            }
        }
    }
    return result;
}

SessionState Session_GetState(const Session *session) { return session->state; }

bool Session_IsHost(const Session *session) { return session->host; }

uint32_t Session_GetSeed(const Session *session) { return session->seed; }

int Session_GetOwnNumber(const Session *session) { return session->number; }

const SessionPlayer *Session_GetPlayer(const Session *session, int number) { return &session->players[number]; }

int Session_CountPlayers(const Session *session) {
    int result = 0;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        result += session->players[i].present;
    }
    return result;
}

void Session_SetHero(Session *session, const SessionHero *hero) {
    if (session->number == NOBODY_YET || Session__IsSameHero(&session->players[session->number].hero, hero)) {
        return;
    }
    session->players[session->number].hero = *hero;
    const Message message                  = Session__CreateHeroMessage(session, session->number, false);
    Session__SendAll(session, &message, session->number);
}

void Session_SetPose(Session *session, const SessionPose *pose) {
    if (session->number != NOBODY_YET) {
        session->players[session->number].pose   = *pose;
        session->players[session->number].placed = true;
    }
}

void Session_Enter(Session *session, int area) {
    if (session->number == NOBODY_YET || area < 0 || area >= SESSION_MAX_AREAS) {
        return;
    }
    if (session->host) {
        Session__EnterArea(session, session->number, area);
        return;
    }
    Message message       = Session__Start(MESSAGE_ENTER);
    session->owners[area] = SESSION_NOBODY; // What was known may be old
    Message_WriteU8(&message, (uint32_t)session->number);
    Message_WriteU8(&message, (uint32_t)area);
    Session__SendAll(session, &message, NOBODY_YET);
}

int Session_GetOwner(const Session *session, int area) { return session->owners[area]; }

Message Session_StartEvent(void) {
    Message message;
    message.size     = 0;
    message.position = 0;
    message.broken   = false;
    return message;
}

void Session_SendEvent(Session *session, SessionEventType type, int target, const Message *content) {
    if (session->number == NOBODY_YET || content->broken || content->size + EVENT_HEADER > MESSAGE_MAX_SIZE) {
        return;
    }
    if (session->host) {
        Session__Route(session, type, session->number, target, content->data, content->size);
    } else {
        Session__GiveEvent(session, SESSION_HOST, type, session->number, target, content->data, content->size);
    }
}

bool Session_TakeEvent(Session *session, SessionEvent *event) {
    Event *first = session->first_event;
    if (first == NULL) {
        return false;
    }
    event->type    = first->type;
    event->from    = first->from;
    event->target  = first->target;
    event->content = Session_StartEvent();
    memcpy(event->content.data, first->data, first->size);
    event->content.size  = first->size;
    session->first_event = first->next;
    if (session->first_event == NULL) {
        session->last_event = NULL;
    }
    session->event_count--;
    free(first);
    return true;
}

bool Session_TakeNews(Session *session, char name[HERO_NAME_MAX_LENGTH + 1], bool *joined) {
    if (session->news_count == 0) {
        return false;
    }
    memcpy(name, session->news[0].name, sizeof(session->news[0].name));
    *joined = session->news[0].joined;
    session->news_count--;
    memmove(&session->news[0], &session->news[1], (size_t)session->news_count * sizeof(News));
    return true;
}
