#undef NDEBUG
#include "../src/common/Session.h"
#include "../src/common/Logging.h"
#include "../src/common/Message.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A bad connection inside of the test: it takes and gives any number of bytes, late, and can break
#define PIPE_SIZE 200000

typedef struct Pipe {
    uint8_t data[PIPE_SIZE];
    size_t  written;
    size_t  read;
    int     users;
    bool    broken;
} Pipe;

typedef struct End {
    Pipe *in;
    Pipe *out;
} End;

static uint32_t random_state = 1;

// The real one shows a window
void Log_Message(enum LogLevel level, const char *file, int line, const char *format, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)format;
}

static uint32_t next_random(uint32_t limit) {
    random_state = (random_state * 1103515245U) + 12345U;
    return (random_state >> 16) % limit;
}

static int pipe_send(void *context, const void *data, size_t size) {
    Pipe *pipe = ((End *)context)->out;
    if (pipe->broken) {
        return -1;
    }
    size_t count = next_random(40);
    count        = count < size ? count : size;
    assert(pipe->written + count <= PIPE_SIZE);
    memcpy(&pipe->data[pipe->written], data, count);
    pipe->written += count;
    return (int)count;
}

static int pipe_receive(void *context, void *data, size_t size) {
    Pipe        *pipe  = ((End *)context)->in;
    const size_t there = pipe->written - pipe->read;
    size_t       count = next_random(4) == 0 ? 0 : next_random(30) + 1; // Often a part of a message, or nothing at all
    count              = count < there ? count : there;
    count              = count < size ? count : size;
    memcpy(data, &pipe->data[pipe->read], count);
    pipe->read += count;
    return count == 0 && there == 0 && pipe->broken ? -1 : (int)count;
}

static void pipe_leave(Pipe *pipe) {
    pipe->broken = true;
    if (--pipe->users == 0) {
        free(pipe);
    }
}

static void pipe_close(void *context) {
    End *end = context;
    pipe_leave(end->in);
    pipe_leave(end->out);
    free(end);
}

static Pipe *create_pipe(void) {
    Pipe *result = calloc(1, sizeof(Pipe));
    assert(result != NULL);
    result->users = 2;
    return result;
}

static void create_links(Link *a, Link *b) {
    End *ends[] = {malloc(sizeof(End)), malloc(sizeof(End))};
    assert(ends[0] != NULL && ends[1] != NULL);
    *ends[0] = (End){create_pipe(), create_pipe()};
    *ends[1] = (End){ends[0]->out, ends[0]->in};
    *a       = (Link){ends[0], pipe_send, pipe_receive, pipe_close};
    *b       = (Link){ends[1], pipe_send, pipe_receive, pipe_close};
}

static SessionHero create_hero(const char *name) {
    SessionHero result = {.hero_class = HERO_CLASS_PALADIN, .level = 7};
    snprintf(result.name, sizeof(result.name), "%s", name);
    snprintf(result.look.weapon_class, sizeof(result.look.weapon_class), "1hs");
    snprintf(result.look.parts[BODY_PART_HEAD], sizeof(result.look.parts[0]), "cap");
    return result;
}

static Session *join(Session *host, const char *name) {
    Link              near_end;
    Link              far_end;
    const SessionHero hero = create_hero(name);
    create_links(&near_end, &far_end);
    Session_AddLink(host, &far_end);
    return Session_CreateClient(&hero, &near_end);
}

static void run(Session **sessions, int count, int steps) {
    for (int i = 0; i < steps; i++) {
        for (int k = 0; k < count; k++) {
            if (sessions[k] != NULL) {
                Session_Update(sessions[k], 20);
            }
        }
    }
}

static bool take_news(Session *session, const char *expected_name, SessionNewsType expected) {
    char            name[HERO_NAME_MAX_LENGTH + 1];
    SessionNewsType type;
    return Session_TakeNews(session, name, &type) && strcmp(name, expected_name) == 0 && type == expected;
}

// Says good-bye before
static void leave(Session **session) {
    Session_Leave(*session);
    for (int i = 0; i < 1000 && !Session_Flush(*session); i++) {
    }
    Session_Destroy(session);
}

static void test_message(void) {
    Message message = {0};
    char    text[4];
    Message_WriteU16(&message, 0xABCD);
    Message_WritePosition(&message, 123.75);
    Message_WriteText(&message, "abc");
    assert(message.data[0] == 0xCD && message.data[1] == 0xAB); // The same on every computer
    assert(Message_ReadU16(&message) == 0xABCD && fabs(Message_ReadPosition(&message) - 123.75) < 0.01);
    assert(!Message_IsComplete(&message));
    Message_ReadText(&message, text, sizeof(text));
    assert(strcmp(text, "abc") == 0 && Message_IsComplete(&message));
    assert(Message_ReadU32(&message) == 0 && message.broken);
    message.broken   = false;
    message.position = 6;
    Message_ReadText(&message, text, 3); // No room
    assert(message.broken && text[0] == '\0');
}

static void test_players(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[3] = {Session_CreateHost(&dad, 4711, 2)};
    sessions[1]                   = join(sessions[0], "Ann");
    assert(Session_GetState(sessions[1]) == SESSION_STATE_CONNECTING);
    run(sessions, 2, 200);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_OPEN && Session_GetSeed(sessions[1]) == 4711);
    assert(Session_GetOwnNumber(sessions[1]) == 1 && Session_CountPlayers(sessions[1]) == 2);
    assert(take_news(sessions[0], "Ann", SESSION_NEWS_JOINED) && !take_news(sessions[0], "", SESSION_NEWS_JOINED));

    const SessionPose place = {3, 100.5, 42.25, 2, true, 9, 40000, 80, true};
    Session_SetPose(sessions[1], &place);
    run(sessions, 2, 100);
    sessions[2] = join(sessions[0], "Bob"); // Learns at once where the others are
    run(sessions, 3, 300);
    for (int i = 0; i < 3; i++) {
        const SessionPlayer *ann = Session_GetPlayer(sessions[i], 1);
        assert(ann->present && ann->placed && strcmp(ann->hero.name, "Ann") == 0);
        assert(ann->pose.area == 3 && fabs(ann->pose.x - 100.5) < 0.01 && fabs(ann->pose.y - 42.25) < 0.01);
        assert(ann->pose.mode == 2 && ann->pose.once && ann->pose.plays == 9 && ann->pose.facing == 40000);
        assert(ann->pose.life == 80 && strcmp(ann->hero.look.parts[BODY_PART_HEAD], "cap") == 0);
        assert(Session_CountPlayers(sessions[i]) == 3);
    }
    assert(take_news(sessions[1], "Bob", SESSION_NEWS_JOINED));

    // Changes reach everybody
    SessionHero hero = create_hero("Ann");
    snprintf(hero.look.parts[BODY_PART_HEAD], sizeof(hero.look.parts[0]), "crn");
    Session_SetHero(sessions[1], &hero);
    run(sessions, 3, 300);
    assert(strcmp(Session_GetPlayer(sessions[2], 1)->hero.look.parts[BODY_PART_HEAD], "crn") == 0);

    // Somebody leaves, and the number is free again
    leave(&sessions[1]);
    run(sessions, 3, 300);
    assert(take_news(sessions[0], "Bob", SESSION_NEWS_JOINED) && take_news(sessions[0], "Ann", SESSION_NEWS_LEFT));
    assert(take_news(sessions[2], "Ann", SESSION_NEWS_LEFT) && !Session_GetPlayer(sessions[2], 1)->present);
    sessions[1] = join(sessions[0], "Eve");
    run(sessions, 3, 300);
    assert(Session_GetOwnNumber(sessions[1]) == 1 && Session_CountPlayers(sessions[2]) == 3);

    // Without the host the game is over for the others
    leave(&sessions[0]);
    run(sessions, 3, 300);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_LOST && Session_CountPlayers(sessions[1]) == 1);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[2]);
}

static void test_full(void) {
    const SessionHero dad                               = create_hero("Dad");
    Session          *sessions[SESSION_MAX_PLAYERS + 1] = {Session_CreateHost(&dad, 1, 0)};
    for (int i = 1; i <= SESSION_MAX_PLAYERS; i++) {
        sessions[i] = join(sessions[0], "Kid");
        run(sessions, i + 1, 200);
    }
    assert(Session_CountPlayers(sessions[0]) == SESSION_MAX_PLAYERS);
    assert(Session_GetState(sessions[SESSION_MAX_PLAYERS]) == SESSION_STATE_REFUSED_FULL);
    for (int i = 0; i <= SESSION_MAX_PLAYERS; i++) {
        Session_Destroy(&sessions[i]);
    }
}

// Whatever arrives, only that connection may suffer
static void test_nonsense(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[2] = {Session_CreateHost(&dad, 1, 0)};
    sessions[1]                   = join(sessions[0], "Ann");
    run(sessions, 2, 200);
    for (int i = 0; i < 400; i++) {
        Link    near_end;
        Link    far_end;
        uint8_t bytes[64];
        create_links(&near_end, &far_end);
        Session_AddLink(sessions[0], &far_end);
        for (size_t k = 0; k < sizeof(bytes); k++) {
            bytes[k] = (uint8_t)next_random(256);
        }
        // Many of them look like the start of a real message
        const uint8_t start[] = {60, 0, 0, 0x21, 0x41, 0x42, 0x59, SESSION_VERSION, 0};
        memcpy(bytes, start, i % 2 == 0 ? sizeof(start) : 0);
        End *end = near_end.context;
        memcpy(end->out->data, bytes, sizeof(bytes));
        end->out->written = sizeof(bytes);
        run(sessions, 2, 12);
        near_end.close(near_end.context);
        run(sessions, 2, 3);
    }
    run(sessions, 2, 400);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_OPEN && Session_GetPlayer(sessions[0], 1)->present);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[0]);
}

// A real player who suddenly sends anything, one after the other
static void test_strange_player(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[2] = {Session_CreateHost(&dad, 1, 0)};
    sessions[1]                   = join(sessions[0], "Ann");
    run(sessions, 2, 200);
    for (int i = 0; i < 600; i++) {
        Link              near_end;
        Link              far_end;
        const SessionHero hero = create_hero("Odd");
        create_links(&near_end, &far_end);
        Session_AddLink(sessions[0], &far_end);
        Pipe    *pipe    = ((End *)near_end.context)->out;
        Session *strange = Session_CreateClient(&hero, &near_end);
        for (int k = 0; k < 20; k++) {
            Session_Update(strange, 0); // The greeting
        }
        for (int k = 0; k < 20; k++) {
            const size_t size           = 1 + next_random(80);
            pipe->data[pipe->written++] = (uint8_t)size;
            pipe->data[pipe->written++] = 0;
            pipe->data[pipe->written++] = (uint8_t)(3 + next_random(9));
            for (size_t b = 1; b < size; b++) {
                pipe->data[pipe->written++] = (uint8_t)next_random(next_random(2) == 0 ? 8 : 256);
            }
        }
        run(sessions, 2, 60);
        SessionEvent event;
        while (Session_TakeEvent(sessions[0], &event) || Session_TakeEvent(sessions[1], &event)) {
        }
        leave(&strange);
        run(sessions, 2, 5);
    }
    run(sessions, 2, 1500);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_OPEN && Session_CountPlayers(sessions[0]) == 2);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[0]);
}

// A program with another version is told so
static void test_version(void) {
    const SessionHero dad  = create_hero("Dad");
    Session          *host = Session_CreateHost(&dad, 1, 0);
    Link              near_end;
    Link              far_end;
    const uint8_t     hello[] = {8, 0, 0, 0x21, 0x41, 0x42, 0x59, SESSION_VERSION + 1, 0, 77};
    create_links(&near_end, &far_end);
    Session_AddLink(host, &far_end);
    End *end = near_end.context;
    memcpy(end->out->data, hello, sizeof(hello));
    end->out->written = sizeof(hello);
    run(&host, 1, 50);
    assert(end->in->written == 4 && end->in->data[0] == 2 && end->in->data[3] == SESSION_STATE_REFUSED_VERSION);
    assert(Session_CountPlayers(host) == 1);
    near_end.close(near_end.context);
    Session_Destroy(&host);
}

// If this fails, the messages have changed: raise SESSION_VERSION, describe the change in docs/PROTOCOL.md, and put the
// new version and sum here
static void test_format(void) {
    SessionHero hero = create_hero("Dad");
    hero.build       = 77;
    Session *host    = Session_CreateHost(&hero, 4711, 1);
    End     *ends[2] = {NULL, NULL};
    uint32_t sum     = 2166136261U;
    Link     near_end;
    Link     far_end;
    create_links(&near_end, &far_end);
    ends[0]                = near_end.context;
    ends[1]                = far_end.context;
    Pipe *to_host          = ends[0]->out;
    Pipe *to_client        = ends[0]->in;
    to_host->users         = 3; // Look at them after they were closed
    to_client->users       = 3;
    const SessionPose pose = {3, 100.5, 42.25, 2, true, 9, 40000, 80, true};
    Session_SetPose(host, &pose); // Part of the welcome
    Session_AddLink(host, &far_end);
    Session *sessions[] = {host, Session_CreateClient(&hero, &near_end)};
    for (int i = 0; i < 1000; i++) { // No time passes, so nothing is sent twice
        Session_Update(sessions[0], 0);
        Session_Update(sessions[1], 0);
    }
    assert(Session_GetPlayer(sessions[1], SESSION_HOST)->placed);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[0]);
    const Pipe *pipes[] = {to_host, to_client};
    for (int i = 0; i < 2; i++) {
        for (size_t k = 0; k < pipes[i]->written; k++) {
            sum = (sum ^ pipes[i]->data[k]) * 16777619U;
        }
    }
    // The lists in events
    const MonsterRecord record = {.index         = 513,
                                  .x             = 70000,
                                  .y             = 80000,
                                  .state         = 1,
                                  .mode          = 2,
                                  .once          = true,
                                  .plays         = 3,
                                  .facing        = 4000,
                                  .life          = 5000,
                                  .curse         = 6,
                                  .curse_percent = 700,
                                  .aura          = 8,
                                  .aura_percent  = 900,
                                  .raised        = true,
                                  .poison        = 100000,
                                  .poison_time   = 1100};
    const MonsterOrder  order  = {
        MONSTER_ORDER_CURSE, 300, 1, 2, 3, 4, 500, 60000, 7, 8, 90000, 100000, 110000, 12, 130000};
    Message content = Session_StartEvent();
    MonsterRecord_Write(&content, &record);
    MonsterOrder_Write(&content, &order);
    assert(MonsterRecord_IsSame(&record, &(MonsterRecord){0}) == false);
    const MonsterRecord read = MonsterRecord_Read(&content);
    assert(MonsterRecord_IsSame(&record, &read) && MonsterOrder_Read(&content).convert_time == 130000);
    assert(Message_IsComplete(&content));
    AllyRecord ally = {.number  = 1,
                       .row     = 300,
                       .variant = 2,
                       .x       = 5,
                       .y       = 6,
                       .mode    = 1,
                       .life    = 90,
                       .dressed = true,
                       .level   = 9,
                       .defense = 70000};
    snprintf(ally.look.parts[BODY_PART_HEAD], sizeof(ally.look.parts[0]), "med");
    AllyRecord_Write(&content, &ally);
    const AllyRecord friend = AllyRecord_Read(&content);
    assert(Message_IsComplete(&content) && friend.row == 300 && friend.defense == 70000 && friend.dressed);
    assert(strcmp(friend.look.parts[BODY_PART_HEAD], "med") == 0);
    for (size_t k = 0; k < content.size; k++) {
        sum = (sum ^ content.data[k]) * 16777619U;
    }
    printf("messages: %d and %d bytes, sum 0x%08X\n", (int)to_host->written, (int)to_client->written, (unsigned)sum);
    fflush(stdout);
    assert(SESSION_VERSION == 11 && sum == 0x5B099BDBU);
    pipe_leave(to_host);
    pipe_leave(to_client);
}

static void send_record(Session *session, int area, uint16_t index, uint8_t state) {
    const MonsterRecord record  = {.index = index, .x = 2560, .y = 512, .state = state, .life = 100, .raised = true};
    Message             content = Session_StartEvent();
    MonsterRecord_Write(&content, &record);
    Session_SendEvent(session, SESSION_EVENT_MONSTERS, area, &content);
}

// Counts the records of that kind of event and returns the state of the last one
static int count_records(Session *session, SessionEventType type, int area, int *state) {
    SessionEvent event;
    int          result = 0;
    while (Session_TakeEvent(session, &event)) {
        assert(event.type == type && event.target == area);
        while (!Message_IsComplete(&event.content)) {
            const MonsterRecord record = MonsterRecord_Read(&event.content);
            assert(!event.content.broken && record.x == 2560 && record.raised && !record.used);
            *state = record.state;
            result++;
        }
    }
    return result;
}

static void test_areas(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[3] = {Session_CreateHost(&dad, 1, 0)};
    SessionEvent      event;
    int               state = 0;
    sessions[1]             = join(sessions[0], "Ann");
    sessions[2]             = join(sessions[0], "Bob");
    run(sessions, 3, 300);
    assert(Session_GetOwner(sessions[1], 5) == SESSION_NOBODY);

    // The first one there takes care of the monsters, and the others hear about them
    Session_Enter(sessions[1], 5);
    run(sessions, 3, 100);
    Session_Enter(sessions[2], 5);
    run(sessions, 3, 100);
    for (int i = 0; i < 3; i++) {
        assert(Session_GetOwner(sessions[i], 5) == 1);
        assert(!Session_TakeEvent(sessions[i], &event));
    }
    for (int i = 0; i < 300; i++) {
        send_record(sessions[1], 5, (uint16_t)i, 1);
    }
    send_record(sessions[1], 5, 7, 6);
    send_record(sessions[2], 5, 7, 2); // Has no right to
    run(sessions, 3, 2000);
    assert(count_records(sessions[2], SESSION_EVENT_MONSTERS, 5, &state) == 301 && state == 6);
    assert(!Session_TakeEvent(sessions[0], &event) && !Session_TakeEvent(sessions[1], &event)); // Not there

    // Blows go to the one in charge, even if that is the sender by now, and wounds to their player
    Message own = Session_StartEvent();
    MonsterOrder_Write(&own, &(MonsterOrder){.index = 3});
    Session_SendEvent(sessions[1], SESSION_EVENT_ORDERS, 5, &own);
    run(sessions, 3, 100);
    assert(Session_TakeEvent(sessions[1], &event) && event.type == SESSION_EVENT_ORDERS && event.from == 1);
    const MonsterOrder order = {.type = MONSTER_ORDER_BLOW, .index = 9, .damage = 12.5, .x = 3, .y = 4, .chill = 70000};
    Message            content = Session_StartEvent();
    MonsterOrder_Write(&content, &order);
    Session_SendEvent(sessions[2], SESSION_EVENT_ORDERS, 5, &content);
    run(sessions, 3, 100);
    assert(!Session_TakeEvent(sessions[0], &event) && Session_TakeEvent(sessions[1], &event));
    const MonsterOrder same = MonsterOrder_Read(&event.content);
    assert(event.type == SESSION_EVENT_ORDERS && event.from == 2 && Message_IsComplete(&event.content));
    assert(same.index == 9 && fabs(same.damage - 12.5) < 0.01 && same.chill == 70000);
    content = Session_StartEvent();
    Message_WriteU16(&content, 33);
    Session_SendEvent(sessions[1], SESSION_EVENT_HURT, 0, &content);
    run(sessions, 3, 100);
    assert(Session_TakeEvent(sessions[0], &event) && event.type == SESSION_EVENT_HURT && event.target == 0);
    assert(Message_ReadU16(&event.content) == 33);

    // Whoever comes later learns everything at once
    Session_Enter(sessions[0], 5);
    assert(count_records(sessions[0], SESSION_EVENT_CATCH_UP, 5, &state) == 300);
    // The last level of the game is an area like all others, and nothing behind it is one
    assert(Session_GetOwner(sessions[1], SESSION_MAX_AREAS) == SESSION_NOBODY);
    assert(Session_GetOwner(sessions[1], -1) == SESSION_NOBODY);
    Session_Enter(sessions[2], SESSION_MAX_AREAS - 1);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[0], SESSION_MAX_AREAS - 1) == 2);
    Session_Enter(sessions[2], 5);
    run(sessions, 3, 100);
    // The next one takes over, and nobody is left at the end
    Session_Enter(sessions[1], 6);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[2], 5) == 0 && Session_GetOwner(sessions[1], 6) == 1);
    Session_Enter(sessions[0], 6);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[2], 5) == 2 && Session_GetOwner(sessions[0], 6) == 1);
    leave(&sessions[2]);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[1], 5) == SESSION_NOBODY);
    Session_Enter(sessions[1], 5);
    run(sessions, 3, 2000);
    assert(Session_GetOwner(sessions[0], 5) == 1 && Session_GetOwner(sessions[0], 6) == 0);
    assert(count_records(sessions[1], SESSION_EVENT_CATCH_UP, 5, &state) == 300);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[0]);
}

static ItemRecord create_item(void) {
    ItemRecord result = {.x = 70, .y = 80};
    HeroItem  *item   = &result.item;
    snprintf(item->code, sizeof(item->code), "lsd");
    snprintf(item->title, sizeof(item->title), "Sharp Sword");
    item->quantity       = 1;
    item->quality        = ITEM_QUALITY_RARE;
    item->origin         = 12;
    item->socket_count   = 2;
    item->gem_count      = 1;
    item->property_count = 2;
    item->properties[0]  = (ItemProperty){ITEM_STAT_LIFE, -25, 0};
    item->properties[1]  = (ItemProperty){ITEM_STAT_STRENGTH, 7000, 3};
    snprintf(item->gems[0], sizeof(item->gems[0]), "r07");
    return result;
}

static void test_item_records(void) {
    ItemRecord record    = create_item();
    Message    content   = Session_StartEvent();
    record.item.ethereal = true;
    record.item.grade    = ITEM_GRADE_SUPERIOR;
    snprintf(record.item.maker, sizeof(record.item.maker), "Ann");
    ItemRecord_Write(&content, &record);
    const ItemRecord same = ItemRecord_Read(&content);
    assert(Message_IsComplete(&content) && strcmp(same.item.title, "Sharp Sword") == 0 && same.item.origin == 12);
    assert(same.item.properties[0].value == -25 && same.item.properties[1].param == 3);
    assert(strcmp(same.item.gems[0], "r07") == 0 && same.item.quality == ITEM_QUALITY_RARE);
    assert(same.item.ethereal && same.item.grade == ITEM_GRADE_SUPERIOR && strcmp(same.item.maker, "Ann") == 0);
    snprintf(record.item.maker, sizeof(record.item.maker), "a b\n"); // No name of a hero
    content = Session_StartEvent();
    ItemRecord_Write(&content, &record);
    ItemRecord_Read(&content);
    assert(content.broken);
    record.item.maker[0] = '\0';
    snprintf(record.item.title, sizeof(record.item.title), "a\nitem=xyz"); // Must not get into a save file
    content = Session_StartEvent();
    ItemRecord_Write(&content, &record);
    ItemRecord_Read(&content);
    assert(content.broken);
}

static bool is_accepted(const ItemRecord *record) {
    Message content = Session_StartEvent();
    ItemRecord_Write(&content, record);
    ItemRecord_Read(&content);
    return !content.broken;
}

// A hero with such things could not be loaded again
static void test_wrong_items(void) {
    ItemRecord record = create_item();
    assert(is_accepted(&record));
    record.item.origin = -1;
    assert(!is_accepted(&record));
    record                          = create_item();
    record.item.properties[0].value = ITEM_VALUE_MAX + 1;
    assert(!is_accepted(&record));
    record                          = create_item();
    record.item.properties[1].param = -1;
    assert(!is_accepted(&record));
    record                   = create_item();
    record.item.charge_skill = 5;
    assert(!is_accepted(&record));
    record.item.charge_level = ITEM_CHARGE_LEVEL_MAX;
    assert(is_accepted(&record));
}

static void expect(Session *session, SessionEventType type, SessionEvent *event) {
    assert(Session_TakeEvent(session, event) && event->type == type);
}

// Everything exists only once, whoever is faster
static void test_things(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[3] = {Session_CreateHost(&dad, 1, 0)};
    SessionEvent      event;
    sessions[1] = join(sessions[0], "Ann");
    sessions[2] = join(sessions[0], "Bob");
    run(sessions, 3, 300);
    Session_Enter(sessions[0], 2);
    Session_Enter(sessions[1], 2);
    run(sessions, 3, 100);

    const ItemRecord record  = create_item();
    Message          content = Session_StartEvent();
    ItemRecord_Write(&content, &record);
    ItemRecord_Write(&content, &record);
    Session_SendEvent(sessions[1], SESSION_EVENT_DROP, 2, &content);
    run(sessions, 3, 300);
    uint32_t ids[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 2; k++) {
            expect(sessions[k], SESSION_EVENT_ITEMS, &event);
            assert(Message_ReadU8(&event.content) == 0);
            const ItemRecord seen = ItemRecord_Read(&event.content);
            assert(seen.x == 70 && Message_IsComplete(&event.content) && (k == 0 || ids[i] == seen.id));
            ids[i] = seen.id;
        }
    }
    assert(ids[0] != ids[1]);

    // Both want the first one
    content = Session_StartEvent();
    Message_WriteU32(&content, ids[0]);
    Session_SendEvent(sessions[1], SESSION_EVENT_TAKE, 2, &content);
    Session_SendEvent(sessions[0], SESSION_EVENT_TAKE, 2, &content);
    run(sessions, 3, 200);
    expect(sessions[0], SESSION_EVENT_GONE, &event);
    expect(sessions[0], SESSION_EVENT_GIVEN, &event);
    assert(ItemRecord_Read(&event.content).id == ids[0]);
    expect(sessions[1], SESSION_EVENT_GONE, &event);
    expect(sessions[1], SESSION_EVENT_GONE, &event);
    assert(!Session_TakeEvent(sessions[0], &event)); // The answer to Ann is only for Ann

    // Both open the same chest
    content = Session_StartEvent();
    Message_WriteU16(&content, 17);
    Session_SendEvent(sessions[1], SESSION_EVENT_OPEN, 2, &content);
    run(sessions, 3, 100);
    Session_SendEvent(sessions[0], SESSION_EVENT_OPEN, 2, &content);
    run(sessions, 3, 100);
    for (int i = 0; i < 2; i++) {
        expect(sessions[i], SESSION_EVENT_OPENED, &event);
        assert(Message_ReadU8(&event.content) == 0);
        assert(Message_ReadU8(&event.content) == Session_GetOwnNumber(sessions[1]));
        assert(Message_ReadU16(&event.content) == 17 && !Session_TakeEvent(sessions[i], &event));
    }

    // Whoever comes later sees what is left
    Session_Enter(sessions[2], 2);
    run(sessions, 3, 200);
    expect(sessions[2], SESSION_EVENT_ITEMS, &event);
    assert(Message_ReadU8(&event.content) == 1 && ItemRecord_Read(&event.content).id == ids[1]);
    assert(Message_IsComplete(&event.content));
    expect(sessions[2], SESSION_EVENT_OPENED, &event);
    assert(Message_ReadU8(&event.content) == 1 && !Session_TakeEvent(sessions[2], &event));

    // Progress reaches everybody, wherever they are
    Session_Enter(sessions[2], 9);
    content = Session_StartEvent();
    Message_WriteU8(&content, 1);
    Session_SendEvent(sessions[1], SESSION_EVENT_PROGRESS, 0, &content);
    run(sessions, 3, 100);
    expect(sessions[0], SESSION_EVENT_PROGRESS, &event);
    expect(sessions[2], SESSION_EVENT_PROGRESS, &event);
    assert(event.from == Session_GetOwnNumber(sessions[1]) && !Session_TakeEvent(sessions[1], &event));
    for (int i = 2; i >= 0; i--) {
        Session_Destroy(&sessions[i]);
    }
}

static void break_link(Session *session, Link *near_end) {
    End *end         = near_end->context;
    end->in->broken  = true;
    end->out->broken = true;
    (void)session;
}

static Message create_number(uint32_t number) {
    Message content = Session_StartEvent();
    Message_WriteU32(&content, number);
    return content;
}

// Connections break again and again, but every message arrives once and in the right order
static void test_return(void) {
    const SessionHero dad         = create_hero("Dad");
    const SessionHero ann         = create_hero("Ann");
    Session          *sessions[2] = {Session_CreateHost(&dad, 5, 0)};
    SessionEvent      event;
    Link              near_end;
    Link              far_end;
    uint32_t          sent[2] = {0, 0};
    uint32_t          seen[2] = {0, 0};
    int               returns = 0;
    create_links(&near_end, &far_end);
    Session_AddLink(sessions[0], &far_end);
    sessions[1] = Session_CreateClient(&ann, &near_end);
    run(sessions, 2, 200);
    for (int i = 0; i < 3000; i++) {
        for (int k = 0; k < 2; k++) {
            if (next_random(3) == 0) { // Portals reach everybody
                const Message content = create_number(++sent[k]);
                Session_SendEvent(sessions[k], SESSION_EVENT_PORTAL, 0, &content);
            }
        }
        if (Session_NeedsLink(sessions[1]) && next_random(4) == 0) {
            assert(Session_IsWaiting(sessions[1]) && Session_GetPatience(sessions[1]) > 0);
            create_links(&near_end, &far_end);
            Session_AddLink(sessions[0], &far_end);
            Session_Return(sessions[1], &near_end);
        } else if (!Session_NeedsLink(sessions[1]) && next_random(60) == 0) {
            break_link(sessions[1], &near_end); // Also in the middle of a greeting
        }
        run(sessions, 2, 3);
        returns += Session_TakeReturn(sessions[1]);
        for (int k = 0; k < 2; k++) {
            while (Session_TakeEvent(sessions[k], &event)) {
                assert(event.type == SESSION_EVENT_PORTAL && Message_ReadU32(&event.content) == ++seen[1 - k]);
            }
        }
    }
    while (Session_NeedsLink(sessions[1]) || !Session_GetPlayer(sessions[0], 1)->present ||
           Session_IsWaiting(sessions[1])) {
        if (Session_NeedsLink(sessions[1])) {
            create_links(&near_end, &far_end);
            Session_AddLink(sessions[0], &far_end);
            Session_Return(sessions[1], &near_end);
        }
        run(sessions, 2, 3);
    }
    run(sessions, 2, 2000);
    for (int k = 0; k < 2; k++) {
        while (Session_TakeEvent(sessions[k], &event)) {
            assert(Message_ReadU32(&event.content) == ++seen[1 - k]);
        }
        assert(sent[k] > 500 && seen[k] == sent[k]);
    }
    assert(returns > 10 && Session_GetOwnNumber(sessions[1]) == 1 && Session_CountPlayers(sessions[0]) == 2);

    // Nobody waits forever
    break_link(sessions[1], &near_end);
    run(sessions, 2, 100);
    assert(Session_GetPlayer(sessions[0], 1)->present && Session_GetPlayer(sessions[0], 1)->away);
    run(sessions, 2, 3200);
    assert(!Session_GetPlayer(sessions[0], 1)->present && Session_GetState(sessions[1]) == SESSION_STATE_LOST);

    // Nor longer than the player wants to, and other games do not know the ticket
    sessions[1] = (Session_Destroy(&sessions[1]), join(sessions[0], "Bob"));
    run(sessions, 2, 200);
    Session_GiveUp(sessions[1]);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_LOST && !Session_IsWaiting(sessions[1]));
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[0]);
}

// Tablets in the background
static void test_away(void) {
    const SessionHero dad         = create_hero("Dad");
    Session          *sessions[3] = {Session_CreateHost(&dad, 5, 0)};
    sessions[1]                   = join(sessions[0], "Ann");
    run(sessions, 2, 200);
    sessions[2] = join(sessions[0], "Bob");
    run(sessions, 3, 300);
    Session_Enter(sessions[1], 4);
    run(sessions, 3, 100);
    Session_Enter(sessions[0], 4);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[2], 4) == 1);
    while (take_news(sessions[2], "Ann", SESSION_NEWS_JOINED) || take_news(sessions[2], "Bob", SESSION_NEWS_JOINED)) {
    }

    // Somebody else takes care of the monsters in the meantime, for up to ten minutes
    Session_SetAway(sessions[1], true);
    run(sessions, 3, 100);
    assert(Session_GetOwner(sessions[2], 4) == 0 && Session_GetPlayer(sessions[2], 1)->away);
    assert(take_news(sessions[2], "Ann", SESSION_NEWS_AWAY));
    Session *others[] = {sessions[0], sessions[2]};
    run(others, 2, 25000);
    assert(Session_GetPlayer(sessions[0], 1)->present);
    Session_SetAway(sessions[1], false);
    assert(Session_TakeReturn(sessions[1]) && !Session_TakeReturn(sessions[1]));
    run(sessions, 3, 200);
    assert(take_news(sessions[2], "Ann", SESSION_NEWS_BACK) && !Session_GetPlayer(sessions[2], 1)->away);

    // Without the host everybody waits
    Session_SetAway(sessions[0], true);
    run(sessions, 3, 100);
    assert(Session_IsWaiting(sessions[1]) && Session_IsWaiting(sessions[2]) && !Session_IsWaiting(sessions[0]));
    run(&sessions[1], 2, 25000);
    assert(Session_GetState(sessions[2]) == SESSION_STATE_OPEN);
    Session_SetAway(sessions[0], false);
    run(sessions, 3, 200);
    assert(!Session_IsWaiting(sessions[1]) && !Session_IsWaiting(sessions[2]));
    for (int i = 2; i >= 0; i--) {
        Session_Destroy(&sessions[i]);
    }
}

int main(void) {
    for (uint32_t i = 1; i <= 10; i++) {
        random_state = i;
        test_return();
        test_away();
    }
    test_format();
    test_areas();
    test_item_records();
    test_wrong_items();
    test_things();
    test_message();
    for (uint32_t i = 1; i <= 20; i++) {
        random_state = i;
        test_players();
    }
    test_full();
    test_nonsense();
    test_strange_player();
    test_version();
    return 0;
}
