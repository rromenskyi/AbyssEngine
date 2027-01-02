#undef NDEBUG
#include "../src/common/Network.h"
#include "../src/common/Logging.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define WAIT() Sleep(5)
#else // _WIN32
#include <time.h>
#define WAIT() nanosleep(&(struct timespec){0, 5000000}, NULL)
#endif // _WIN32

#define MAX_STEPS 1500

// The real one shows a window
void Log_Message(enum LogLevel level, const char *file, int line, const char *format, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)format;
}

static SessionHero create_hero(const char *name) {
    SessionHero result = {.hero_class = HERO_CLASS_AMAZON, .level = 3};
    snprintf(result.name, sizeof(result.name), "%s", name);
    return result;
}

static SessionState join_and_wait(Network *host, Network *client) {
    for (int i = 0; i < MAX_STEPS && Session_GetState(Network_GetSession(client)) == SESSION_STATE_CONNECTING; i++) {
        if (host != NULL) {
            Network_Update(host, 5);
        }
        Network_Update(client, 5);
        WAIT();
    }
    return Session_GetState(Network_GetSession(client));
}

int main(void) {
    const SessionHero dad  = create_hero("Dad");
    const SessionHero ann  = create_hero("Ann");
    Network          *host = Network_Host(&dad, 99, 1, 0); // Any port, others may run this at the same time
    assert(host != NULL);
    const uint16_t port   = Network_GetPort(host);
    Network       *client = Network_Join(&ann, "127.0.0.1", port);
    assert(client != NULL && Network_Join(&ann, "not an address", port) == NULL);
    assert(join_and_wait(host, client) == SESSION_STATE_OPEN);
    assert(Session_GetSeed(Network_GetSession(client)) == 99);

    const SessionPose pose = {.area = 1, .x = 10, .y = 20};
    Session_SetPose(Network_GetSession(client), &pose);
    for (int i = 0; i < MAX_STEPS && !Session_GetPlayer(Network_GetSession(host), 1)->placed; i++) {
        Network_Update(client, 5);
        Network_Update(host, 5);
        WAIT();
    }
    assert(Session_GetPlayer(Network_GetSession(host), 1)->pose.area == 1);

    // The host is a tablet that goes to the background. Afterwards it listens again, and the client finds it.
    Network_SetAway(host, true);
    for (int i = 0; i < MAX_STEPS && !Session_IsWaiting(Network_GetSession(client)); i++) {
        Network_Update(client, 5);
        WAIT();
    }
    assert(Session_IsWaiting(Network_GetSession(client)));
    Network_SetAway(host, false);
    for (int i = 0; i < MAX_STEPS && Session_IsWaiting(Network_GetSession(client)); i++) {
        Network_Update(client, 5);
        Network_Update(host, 5);
        WAIT();
    }
    assert(!Session_IsWaiting(Network_GetSession(client)));
    assert(Session_GetPlayer(Network_GetSession(host), 1)->present);

    // What is sent at the very end still arrives, and the other side notices that somebody is gone
    Session *last = Network_GetSession(client);
    Session_Enter(last, 3);
    for (int i = 0; i < MAX_STEPS && Session_GetOwner(last, 3) != 1; i++) {
        Network_Update(client, 5);
        Network_Update(host, 5);
        WAIT();
    }
    Session_Enter(Network_GetSession(host), 3);
    for (uint16_t i = 0; i < 1500; i++) {
        const MonsterRecord record  = {.index = i, .state = 7};
        Message             content = Session_StartEvent();
        MonsterRecord_Write(&content, &record);
        Session_SendEvent(last, SESSION_EVENT_MONSTERS, 3, &content);
    }
    Network_Destroy(&client);
    int          arrived = 0;
    SessionEvent event;
    for (int i = 0; i < MAX_STEPS && arrived < 1500; i++) {
        Network_Update(host, 5);
        while (Session_TakeEvent(Network_GetSession(host), &event)) {
            arrived += event.type == SESSION_EVENT_MONSTERS;
        }
        WAIT();
    }
    assert(arrived == 1500);
    for (int i = 0; i < MAX_STEPS && Session_CountPlayers(Network_GetSession(host)) > 1; i++) {
        Network_Update(host, 5);
        WAIT();
    }
    assert(Session_CountPlayers(Network_GetSession(host)) == 1);

    // Nobody listens there any more
    Network_Destroy(&host);
    client = Network_Join(&ann, "127.0.0.1", port);
    assert(client == NULL || join_and_wait(NULL, client) == SESSION_STATE_LOST);
    Network_Destroy(&client);

    // Finding a game. The port for this is fixed, so somebody else may have it
    host = Network_Host(&dad, 99, 1, NETWORK_PORT);
    if (host != NULL) {
        NetworkSearch *search = NetworkSearch_Create(NETWORK_PORT);
        for (int i = 0; i < MAX_STEPS && NetworkSearch_GetCount(search) == 0; i++) {
            NetworkSearch_Update(search, 5);
            Network_Update(host, 5);
            WAIT();
        }
        assert(NetworkSearch_GetCount(search) == 1);
        const FoundGame *game = NetworkSearch_GetGame(search, 0);
        assert(strcmp(game->host, "Dad") == 0 && game->players == 1 && game->playable);
        Network_Destroy(&host);
        NetworkSearch_Update(search, 100000);
        NetworkSearch_Update(search, 100000);
        assert(NetworkSearch_GetCount(search) == 0);
        NetworkSearch_Destroy(&search);
    }
    return 0;
}
