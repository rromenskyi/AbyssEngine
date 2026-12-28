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

static bool take_news(Session *session, const char *expected_name, bool expected) {
    char name[HERO_NAME_MAX_LENGTH + 1];
    bool joined;
    return Session_TakeNews(session, name, &joined) && strcmp(name, expected_name) == 0 && joined == expected;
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
    Session          *sessions[3] = {Session_CreateHost(&dad, 4711)};
    sessions[1]                   = join(sessions[0], "Ann");
    assert(Session_GetState(sessions[1]) == SESSION_STATE_CONNECTING);
    run(sessions, 2, 200);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_OPEN && Session_GetSeed(sessions[1]) == 4711);
    assert(Session_GetOwnNumber(sessions[1]) == 1 && Session_CountPlayers(sessions[1]) == 2);
    assert(take_news(sessions[0], "Ann", true) && !take_news(sessions[0], "", true));

    const SessionPose place = {3, 100.5, 42.25, 2, true, 9, 40000, 80};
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
    assert(take_news(sessions[1], "Bob", true));

    // Changes reach everybody
    SessionHero hero = create_hero("Ann");
    snprintf(hero.look.parts[BODY_PART_HEAD], sizeof(hero.look.parts[0]), "crn");
    Session_SetHero(sessions[1], &hero);
    run(sessions, 3, 300);
    assert(strcmp(Session_GetPlayer(sessions[2], 1)->hero.look.parts[BODY_PART_HEAD], "crn") == 0);

    // Somebody leaves, and the number is free again
    Session_Destroy(&sessions[1]);
    run(sessions, 3, 300);
    assert(take_news(sessions[0], "Bob", true) && take_news(sessions[0], "Ann", false));
    assert(take_news(sessions[2], "Ann", false) && !Session_GetPlayer(sessions[2], 1)->present);
    sessions[1] = join(sessions[0], "Eve");
    run(sessions, 3, 300);
    assert(Session_GetOwnNumber(sessions[1]) == 1 && Session_CountPlayers(sessions[2]) == 3);

    // Without the host the game is over for the others
    Session_Destroy(&sessions[0]);
    run(sessions, 3, 300);
    assert(Session_GetState(sessions[1]) == SESSION_STATE_LOST && Session_CountPlayers(sessions[1]) == 1);
    Session_Destroy(&sessions[1]);
    Session_Destroy(&sessions[2]);
}

static void test_full(void) {
    const SessionHero dad                               = create_hero("Dad");
    Session          *sessions[SESSION_MAX_PLAYERS + 1] = {Session_CreateHost(&dad, 1)};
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
    Session          *sessions[2] = {Session_CreateHost(&dad, 1)};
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

// A program with another version is told so
static void test_version(void) {
    const SessionHero dad  = create_hero("Dad");
    Session          *host = Session_CreateHost(&dad, 1);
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
    Session *host    = Session_CreateHost(&hero, 4711);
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
    const SessionPose pose = {3, 100.5, 42.25, 2, true, 9, 40000, 80};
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
    printf("messages: %d and %d bytes, sum 0x%08X\n", (int)to_host->written, (int)to_client->written, (unsigned)sum);
    fflush(stdout);
    assert(SESSION_VERSION == 1 && sum == 0xFD6702C9U);
    pipe_leave(to_host);
    pipe_leave(to_client);
}

int main(void) {
    test_format();
    test_message();
    for (uint32_t i = 1; i <= 20; i++) {
        random_state = i;
        test_players();
    }
    test_full();
    test_nonsense();
    test_version();
    return 0;
}
