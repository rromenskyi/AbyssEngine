// Two devices in one program. Each one has its own folder, and the connection between them is a bad one.
#undef NDEBUG
#include "../src/common/HeroVault.h"
#include "../src/common/SyncPeer.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define REMOVE_FOLDER       _rmdir
#define CREATE_FOLDER(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define REMOVE_FOLDER       rmdir
#define CREATE_FOLDER(path) mkdir(path, 0755)
#endif

#define PIPE_SIZE (4 * 1024 * 1024)

typedef struct Pipe {
    uint8_t data[PIPE_SIZE];
    size_t  written;
    size_t  read;
    size_t  limit; // The connection breaks after so many bytes
    size_t  spoil; // This byte arrives wrong
    bool    broken;
} Pipe;

typedef struct End {
    Pipe *in;
    Pipe *out;
} End;

typedef struct Device {
    const char *folder;
    SyncHome    home;
    SyncPeer   *peer;
    End         end;
} Device;

static Pipe     pipes[2];
static uint32_t random_state = 7;
static Device   mac          = {.folder = "sync_test_mac"};
static Device   pad          = {.folder = "sync_test_pad"};

static uint32_t next_random(uint32_t limit) {
    random_state = (random_state * 1103515245U) + 12345U;
    return (random_state >> 16) % limit;
}

static int pipe_send(void *context, const void *data, size_t size) {
    Pipe *pipe = ((End *)context)->out;
    if (pipe->broken) {
        return -1;
    }
    size_t count = next_random(3000);
    count        = count < size ? count : size;
    assert(pipe->written + count <= PIPE_SIZE);
    memcpy(&pipe->data[pipe->written], data, count);
    pipe->written += count;
    if (pipe->limit > 0 && pipe->written > pipe->limit) {
        pipes[0].broken = pipes[1].broken = true;
    }
    return (int)count;
}

static int pipe_receive(void *context, void *data, size_t size) {
    Pipe  *pipe  = ((End *)context)->in;
    size_t count = next_random(3000);
    count        = count < pipe->written - pipe->read ? count : pipe->written - pipe->read;
    count        = count < size ? count : size;
    if (count == 0) {
        return pipe->broken ? -1 : 0;
    }
    memcpy(data, &pipe->data[pipe->read], count);
    if (pipe->spoil >= pipe->read && pipe->spoil < pipe->read + count && pipe->spoil > 0) {
        ((uint8_t *)data)[pipe->spoil - pipe->read] ^= 1;
    }
    pipe->read += count;
    return (int)count;
}

static void pipe_close(void *context) {
    ((End *)context)->in->broken  = true;
    ((End *)context)->out->broken = true;
}

// All functions for heroes work with this one from now on
static void use(const Device *device) {
    HeroSave_SetDirectory(device->folder);
    HeroSave_SetDevice(device->home.device);
}

static void disconnect(void) {
    SyncPeer_Destroy(&mac.peer);
    SyncPeer_Destroy(&pad.peer);
}

// The iPad calls
static void link_up(const char *code, size_t limit, size_t spoil) {
    disconnect();
    for (int i = 0; i < 2; i++) {
        pipes[i].written = pipes[i].read = 0;
        pipes[i].broken                  = false;
        pipes[i].limit                   = limit;
        pipes[i].spoil                   = spoil;
    }
    mac.end  = (End){&pipes[0], &pipes[1]};
    pad.end  = (End){&pipes[1], &pipes[0]};
    mac.peer = SyncPeer_Create(&(Link){&mac.end, pipe_send, pipe_receive, pipe_close}, &mac.home, false, NULL);
    pad.peer = SyncPeer_Create(&(Link){&pad.end, pipe_send, pipe_receive, pipe_close}, &pad.home, true, code);
    assert(mac.peer != NULL && pad.peer != NULL);
}

static void run(int steps) {
    for (int i = 0; i < steps; i++) {
        use(&mac);
        SyncPeer_Update(mac.peer, 10);
        use(&pad);
        SyncPeer_Update(pad.peer, 10);
    }
}

static void meet(void) {
    link_up(NULL, 0, 0);
    run(400);
    assert(SyncPeer_GetState(mac.peer) == SYNC_STATE_OPEN && SyncPeer_GetState(pad.peer) == SYNC_STATE_OPEN);
}

static HeroSave load(const Device *device, const char *name) {
    HeroSave hero;
    use(device);
    assert(HeroSave_Load(name, &hero));
    return hero;
}

static bool exists(const Device *device, const char *name) {
    use(device);
    return HeroSave_Exists(name);
}

// As if somebody played for a while
static void play(const Device *device, const char *name, int gold) {
    HeroSave hero = load(device, name);
    hero.gold     = gold;
    assert(HeroSave_Save(&hero) == HERO_SAVE_OK);
}

static void create(const Device *device, const char *name, uint64_t id) {
    use(device);
    assert(HeroSave_Create(name, HERO_CLASS_DRUID) == HERO_SAVE_OK);
    assert(HeroVault_Share(name, true, id));
}

static size_t count_in(const Device *device, const char *folder) {
    size_t count;
    use(device);
    free(HeroSave_ListIn(folder, &count));
    return count;
}

// As the vault calls them
static void get_copy_name(const HeroSave *hero, char *name, size_t size) {
    uint32_t sum = 2166136261U;
    for (int i = 0; i < hero->stamp.count; i++) {
        sum = (sum ^ hero->stamp.devices[i]) * 16777619U;
        sum = (sum ^ hero->stamp.saves[i]) * 16777619U;
    }
    snprintf(name, size, "%016llx-%08x", (unsigned long long)hero->id, (unsigned)sum);
}

static void clean(const Device *device) {
    static const char *const folders[] = {"deleted", "other", "lost", "previous", NULL};
    use(device);
    for (int i = 0; i < 5; i++) {
        size_t    count;
        HeroSave *list = HeroSave_ListIn(folders[i], &count);
        for (size_t k = 0; k < count; k++) {
            char name[64];
            if (folders[i] == NULL) {
                HeroSave_GetStem(list[k].name, name, sizeof(name));
            } else if (i == 1 || i == 2) {
                get_copy_name(&list[k], name, sizeof(name));
            } else {
                snprintf(name, sizeof(name), "%016llx", (unsigned long long)list[k].id);
            }
            HeroSave_RemoveFrom(folders[i], name);
        }
        free(list);
        char path[128];
        snprintf(path, sizeof(path), "%s%s%s", device->folder, folders[i] == NULL ? "" : "/",
                 folders[i] == NULL ? "" : folders[i]);
        REMOVE_FOLDER(path);
    }
}

static void test_pairing(void) {
    // Nobody waits for a new device
    link_up("123456", 0, 0);
    run(100);
    assert(SyncPeer_GetState(pad.peer) == SYNC_STATE_REFUSED && !pad.home.paired && !mac.home.paired);
    // Without a key and without a code
    snprintf(mac.home.code, sizeof(mac.home.code), "123456");
    link_up(NULL, 0, 0);
    run(100);
    assert(SyncPeer_GetState(mac.peer) != SYNC_STATE_OPEN && SyncPeer_GetState(pad.peer) != SYNC_STATE_OPEN);
    link_up("123457", 0, 0);
    run(100);
    assert(SyncPeer_GetState(mac.peer) == SYNC_STATE_REFUSED && !pad.home.paired && !mac.home.paired);
    link_up("123456", 0, 0);
    run(200);
    assert(SyncPeer_GetState(mac.peer) == SYNC_STATE_OPEN && SyncPeer_GetState(pad.peer) == SYNC_STATE_OPEN);
    assert(mac.home.paired && pad.home.paired && memcmp(mac.home.key, pad.home.key, SHA256_SIZE) == 0);
    assert(SyncPeer_TakePaired(mac.peer) && SyncPeer_TakePaired(pad.peer) && !SyncPeer_TakePaired(pad.peer));
    assert(strcmp(SyncPeer_GetName(mac.peer), "iPad") == 0 && SyncPeer_GetDevice(pad.peer) == 1);
    mac.home.code[0] = '\0';

    // Somebody else with another key
    uint8_t key[SHA256_SIZE];
    memcpy(key, pad.home.key, sizeof(key));
    pad.home.key[3] ^= 1;
    link_up(NULL, 0, 0);
    run(100);
    assert(SyncPeer_GetState(pad.peer) == SYNC_STATE_REFUSED);
    memcpy(pad.home.key, key, sizeof(key));

    // Another version. The number is behind the size, the type and the magic.
    link_up(NULL, 0, 7);
    run(100);
    assert(SyncPeer_GetState(mac.peer) == SYNC_STATE_OTHER_VERSION);
    assert(SyncPeer_GetState(pad.peer) == SYNC_STATE_OTHER_VERSION);

    // A copy of the same device
    pad.home.device = mac.home.device;
    link_up(NULL, 0, 0);
    run(100);
    assert(SyncPeer_GetState(mac.peer) == SYNC_STATE_SAME_DEVICE);
    pad.home.device = 2;
}

static void test_transfer(void) {
    create(&mac, "Bob", 11);
    use(&mac);
    assert(HeroSave_Create("Secret", HERO_CLASS_AMAZON) == HERO_SAVE_OK);
    meet();
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));
    assert(load(&pad, "Bob").id == 11 && !exists(&pad, "Secret"));

    // The iPad goes on, and the other way round, also while connected
    play(&pad, "Bob", 100);
    run(400);
    assert(load(&mac, "Bob").gold == 100);
    play(&mac, "Bob", 200);
    play(&mac, "Bob", 300);
    run(400);
    assert(load(&pad, "Bob").gold == 300 && count_in(&pad, "other") == 0);

    // A full hero, and a connection that breaks at any place
    HeroSave hero  = load(&mac, "Bob");
    hero.has_items = true;
    for (hero.item_count = 0; hero.item_count < HERO_ITEMS_MAX; hero.item_count++) {
        HeroItem *item = &hero.items[hero.item_count];
        *item          = (HeroItem){.code = "dgr", .place = ITEM_PLACE_STASH, .quality = ITEM_QUALITY_RARE};
        snprintf(item->title, sizeof(item->title), "Very Long Name Of Some Dagger");
        for (item->property_count = 0; item->property_count < 20; item->property_count++) {
            item->properties[item->property_count] = (ItemProperty){ITEM_STAT_STRENGTH, 5, item->property_count};
        }
    }
    hero.gold = 400;
    assert(HeroSave_Save(&hero) == HERO_SAVE_OK);
    for (size_t limit = 300; limit < 40000; limit = limit * 3 / 2) {
        link_up(NULL, limit, 0);
        run(300);
        assert(SyncPeer_GetState(pad.peer) == SYNC_STATE_LOST && load(&pad, "Bob").gold == 300);
    }
    // Somebody changes what is sent
    link_up(NULL, 0, 20000);
    run(300);
    assert(SyncPeer_GetState(pad.peer) == SYNC_STATE_LOST && load(&pad, "Bob").gold == 300);
    meet();
    assert(load(&pad, "Bob").gold == 400 && load(&pad, "Bob").item_count == HERO_ITEMS_MAX);
}

static void test_split(void) {
    // Nothing arrives while the iPad plays
    SyncHome_SetGame(&pad.home, true, 11);
    play(&mac, "Bob", 500);
    run(300);
    assert(load(&pad, "Bob").gold == 400 && SyncPeer_GetPlaying(mac.peer) == 11);
    play(&pad, "Bob", 600);
    run(300);
    SyncHome_SetGame(&pad.home, false, NO_HERO_ID);
    run(300);
    HeroSave other;
    assert(load(&pad, "Bob").gold == 600 && HeroVault_GetOther(11, &other) && other.gold == 500);
    assert(load(&mac, "Bob").gold == 500 && HeroVault_GetOther(11, &other) && other.gold == 600);
    assert(!SyncPeer_IsSettled(mac.peer) && SyncPeer_GetPlaying(mac.peer) == NO_HERO_ID);

    // The other copy goes on before somebody decides
    play(&pad, "Bob", 650);
    run(300);
    use(&mac);
    assert(HeroVault_GetOther(11, &other) && other.gold == 650);
    assert(HeroVault_Choose("Bob", true));
    run(300);
    assert(load(&mac, "Bob").gold == 650 && !HeroVault_GetOther(11, &other) && count_in(&mac, "lost") == 1);
    assert(load(&pad, "Bob").gold == 650 && !HeroVault_GetOther(11, &other));
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));

    // Both decide at the same time without a connection, for different ones
    disconnect();
    play(&mac, "Bob", 1);
    play(&pad, "Bob", 2);
    meet();
    disconnect();
    use(&mac);
    assert(HeroVault_Choose("Bob", false));
    use(&pad);
    assert(HeroVault_Choose("Bob", false));
    meet();
    assert(load(&mac, "Bob").gold == 1 && load(&pad, "Bob").gold == 2 && count_in(&pad, "other") == 1);
    use(&pad);
    assert(HeroVault_Choose("Bob", false));
    run(300);
    assert(load(&mac, "Bob").gold == 2 && load(&pad, "Bob").gold == 2 && count_in(&mac, "other") == 0);
}

static void test_deleting(void) {
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    run(300);
    assert(!exists(&pad, "Bob") && !exists(&mac, "Bob"));
    meet(); // It does not come back
    assert(!exists(&pad, "Bob") && !exists(&mac, "Bob") && SyncPeer_IsSettled(pad.peer));
    use(&pad);
    assert(HeroVault_Restore(11) && !HeroVault_Restore(11));
    run(300);
    assert(load(&mac, "Bob").gold == 2 && count_in(&mac, "deleted") == 0);

    // Deleted here and played there
    disconnect();
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    play(&pad, "Bob", 77);
    meet();
    assert(load(&mac, "Bob").gold == 77 && load(&pad, "Bob").gold == 77 && count_in(&mac, "deleted") == 0);

    // Not shared any more
    use(&pad);
    assert(HeroVault_Share("Bob", false, 0));
    play(&mac, "Bob", 88);
    run(300);
    assert(load(&pad, "Bob").gold == 77);
    use(&pad);
    assert(HeroVault_Share("Bob", true, 0));
    run(300);
    assert(load(&pad, "Bob").gold == 88);
}

// What a review found
static void test_rare_cases(void) {
    // The iPad never had the last progress, but can bring it back
    meet();
    disconnect();
    play(&mac, "Bob", 1000);
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    meet();
    use(&pad);
    assert(!HeroSave_Exists("Bob") && HeroVault_Restore(11));
    run(300);
    assert(load(&pad, "Bob").gold == 1000 && load(&mac, "Bob").gold == 1000);

    // Both delete it
    disconnect();
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    use(&pad);
    assert(HeroVault_Delete("Bob"));
    meet();
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));
    use(&pad);
    assert(HeroVault_Restore(11));
    run(300);
    assert(load(&mac, "Bob").gold == 1000 && SyncPeer_IsSettled(mac.peer));

    // Something is in the way of the file, and goes away while nothing else changes
    assert(CREATE_FOLDER("sync_test_pad/bob.hero.new") == 0);
    play(&mac, "Bob", 1040);
    run(300);
    assert(load(&pad, "Bob").gold == 1000 && !SyncPeer_IsSettled(pad.peer));
    assert(REMOVE_FOLDER("sync_test_pad/bob.hero.new") == 0);
    run(3200);
    assert(load(&pad, "Bob").gold == 1040 && SyncPeer_IsSettled(pad.peer));

    // Both delete it, but one of them has played before
    disconnect();
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    HeroSave far   = load(&pad, "Bob");
    far.experience = 5000;
    far.gold       = 1050;
    assert(HeroSave_Save(&far) == HERO_SAVE_OK && HeroVault_Delete("Bob"));
    meet();
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));
    use(&mac);
    assert(HeroVault_Restore(11));
    run(300);
    assert(load(&pad, "Bob").gold == 1050 && load(&mac, "Bob").gold == 1050);

    // A hero that is no longer shared cannot delete anything elsewhere
    HeroSave own = load(&mac, "Bob");
    own.shared   = false;
    HeroStamp_Count(&own.stamp, 1);
    assert(HeroVault_ReceiveDeletion(&own) == VAULT_RESULT_KNOWN && HeroSave_Exists("Bob"));

    // Deleted on both, then restored, played and deleted again on one of them
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    run(300);
    disconnect();
    use(&mac);
    assert(HeroVault_Restore(11));
    play(&mac, "Bob", 1100);
    use(&mac);
    assert(HeroVault_Delete("Bob"));
    meet();
    use(&pad);
    assert(HeroVault_Restore(11));
    run(300);
    assert(load(&pad, "Bob").gold == 1100 && load(&mac, "Bob").gold == 1100);

    // Copies of several devices wait side by side, each of them once
    use(&mac);
    for (uint32_t device = 7; device < 10; device++) {
        HeroSave hero = load(&mac, "Bob");
        hero.gold     = (int)device;
        hero.stamp    = (HeroStamp){0};
        assert(HeroStamp_Add(&hero.stamp, device, 1));
        assert(HeroVault_Receive(&hero) == VAULT_RESULT_SPLIT && HeroVault_Receive(&hero) == VAULT_RESULT_KNOWN);
    }
    assert(count_in(&mac, "other") == 3);
    // Somebody deletes the hero without knowing one of them, so that one lives
    HeroSave deleted = load(&mac, "Bob");
    assert(HeroStamp_Add(&deleted.stamp, 7, 1) && HeroStamp_Add(&deleted.stamp, 8, 1));
    HeroStamp_Count(&deleted.stamp, 8);
    assert(HeroVault_ReceiveDeletion(&deleted) == VAULT_RESULT_STORED);
    assert(load(&mac, "Bob").gold == 9);
    // It knew the others, so there is nothing left to choose
    assert(!HeroVault_Choose("Bob", false) && count_in(&mac, "other") == 0);
    run(300);
    assert(load(&pad, "Bob").gold == 9 && SyncPeer_IsSettled(pad.peer));

    // The longest name, and a hero that only one side wants to share
    create(&mac, "Abcdefghijklmno", 31);
    run(300);
    assert(load(&pad, "Abcdefghijklmno").id == 31);
    use(&pad);
    assert(HeroVault_Share("Abcdefghijklmno", false, 0));
    play(&mac, "Abcdefghijklmno", 5);
    run(300);
    assert(load(&pad, "Abcdefghijklmno").gold == 0);
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));

    // Deleting the own copy does not bring back that of the others
    use(&pad);
    assert(HeroVault_Delete("Abcdefghijklmno"));
    play(&mac, "Abcdefghijklmno", 6);
    run(300);
    assert(!exists(&pad, "Abcdefghijklmno") && exists(&mac, "Abcdefghijklmno"));
    assert(SyncPeer_IsSettled(mac.peer) && SyncPeer_IsSettled(pad.peer));

    // Nothing happens while nothing changes
    use(&mac);
    const uint32_t changes = HeroSave_GetChanges();
    const size_t   written = pipes[0].written + pipes[1].written;
    run(100);
    assert(HeroSave_GetChanges() == changes && pipes[0].written + pipes[1].written < written + 200);
}

static void test_names(void) {
    create(&mac, "Alice", 21);
    create(&pad, "aLICE", 22);
    run(300);
    assert(load(&mac, "Alice").id == 21 && load(&pad, "Alice").id == 22);
    assert(SyncPeer_MissesName(mac.peer) && SyncPeer_MissesName(pad.peer));
    const size_t written = pipes[0].written + pipes[1].written;
    run(100);
    assert(pipes[0].written + pipes[1].written < written + 200); // Nobody asks again and again
    use(&mac);
    assert(!HeroVault_Share("Nobody", true, 5));
}

// An older version would lose what is new in a hero. If this fails, raise HERO_SAVE_FORMAT and change the numbers.
static void test_format(void) {
    assert(HERO_SAVE_FORMAT == 4 && QUEST_COUNT == 18 && ITEM_PLACE_COUNT == 8 && ITEM_QUALITY_COUNT == 5 &&
           HIRELING_KIND_COUNT == 9);
    static const char newer[] = "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\nformat=5\n";
    HeroSave          hero;
    assert(!HeroSave_Parse(newer, sizeof(newer) - 1, &hero));
}

static void test_settings(void) {
    static SyncHome again;
    assert(SyncHome_Save(&mac.home, "sync_test.txt") && SyncHome_Load(&again, "sync_test.txt"));
    assert(again.device == 1 && again.paired && memcmp(again.key, mac.home.key, SHA256_SIZE) == 0);
    remove("sync_test.txt");
    assert(!SyncHome_Load(&again, "sync_test.txt"));
}

// The second test of RFC 4231
static void test_signature(void) {
    static const uint8_t expected[] = {0x5b, 0xdc, 0xc1, 0x46, 0xbf, 0x60, 0x75, 0x4e};
    uint8_t              result[SHA256_SIZE];
    Sha256_Sign("Jefe", 4, "what do ya want for nothing?", 28, result);
    assert(memcmp(result, expected, sizeof(expected)) == 0);
}

int main(void) {
    clean(&mac);
    clean(&pad);
    mac.home.device = 1;
    pad.home.device = 2;
    snprintf(mac.home.name, sizeof(mac.home.name), "Mac");
    snprintf(pad.home.name, sizeof(pad.home.name), "iPad");
    test_signature();
    test_format();
    test_pairing();
    test_transfer();
    test_split();
    test_deleting();
    test_rare_cases();
    test_names();
    test_settings();
    disconnect();
    clean(&mac);
    clean(&pad);
    SyncHome_Clear(&mac.home);
    SyncHome_Clear(&pad.home);
    return 0;
}
