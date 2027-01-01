#include "SyncHome.h"
#include "../util/Random.h"
#include "HeroVault.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <sys/stat.h>
#endif // _WIN32

bool SyncHome_Load(SyncHome *home, const char *path) {
    char  line[128];
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned value;
        if (sscanf(line, "device=%8x", &value) == 1) {
            home->device = value;
        } else if (strncmp(line, "key=", 4) == 0) {
            int count = 0;
            while (count < SHA256_SIZE && sscanf(&line[4 + (count * 2)], "%2x", &value) == 1) {
                home->key[count++] = (uint8_t)value;
            }
            home->paired = count == SHA256_SIZE;
        }
    }
    fclose(file);
    return home->device != 0;
}

bool SyncHome_Save(const SyncHome *home, const char *path) {
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        return false;
    }
#ifndef _WIN32
    chmod(path, 0600); // Who knows the key can change the heroes
#endif                 // _WIN32
    fprintf(file, "device=%08x\n", (unsigned)home->device);
    if (home->paired) {
        fprintf(file, "key=");
        for (int i = 0; i < SHA256_SIZE; i++) {
            fprintf(file, "%02x", home->key[i]);
        }
        fprintf(file, "\n");
    }
    return fclose(file) == 0;
}

bool SyncHome_CreateKey(SyncHome *home) {
    home->paired = Random_Fill(home->key, sizeof(home->key));
    return home->paired;
}

void SyncHome_Clear(SyncHome *home) {
    free(home->entries);
    home->entries = NULL;
    home->count   = 0;
}

static void SyncHome__Add(SyncHome *home, const HeroSave *hero, bool deleted) {
    if (hero->id == NO_HERO_ID || SyncHome_Find(home, hero->id) != NULL) {
        return;
    }
    home->entries[home->count++] =
        (SyncEntry){.id = hero->id, .stamp = hero->stamp, .deleted = deleted, .shared = hero->shared};
}

static void SyncHome__SetChanged(SyncHome *home) {
    home->version++;
    home->version += home->version == 0;
}

void SyncHome_Refresh(SyncHome *home) {
    const uint32_t changes = HeroSave_GetChanges();
    if (home->read && changes == home->changes) {
        return;
    }
    size_t     counts[3];
    HeroSave  *lists[3] = {HeroSave_List(&counts[0]), HeroVault_ListDeleted(&counts[1]),
                           HeroVault_ListOthers(&counts[2])};
    SyncEntry *entries  = calloc(counts[0] + counts[1] + 1, sizeof(SyncEntry));
    if (entries != NULL) { // Otherwise the old ones have to do until the next time
        free(home->entries);
        home->entries = entries;
        home->count   = 0;
        home->read    = true;
        home->changes = changes;
        for (size_t i = 0; i < counts[0]; i++) {
            SyncHome__Add(home, &lists[0][i], false);
        }
        for (size_t i = 0; i < counts[1]; i++) {
            SyncHome__Add(home, &lists[1][i], true);
        }
        for (size_t i = 0; i < counts[2]; i++) {
            for (int k = 0; k < home->count; k++) {
                SyncEntry *entry = &home->entries[k];
                if (entry->id == lists[2][i].id && entry->other_count < SYNC_MAX_COPIES) {
                    entry->others[entry->other_count++] = lists[2][i].stamp;
                }
            }
        }
        SyncHome__SetChanged(home);
    }
    for (int i = 0; i < 3; i++) {
        free(lists[i]);
    }
}

void SyncHome_SetGame(SyncHome *home, bool in_game, uint64_t playing) {
    home->in_game = in_game;
    home->playing = playing;
    SyncHome__SetChanged(home); // What had to wait is possible now
}

const SyncEntry *SyncHome_Find(const SyncHome *home, uint64_t id) {
    for (int i = 0; i < home->count; i++) {
        if (home->entries[i].id == id) {
            return &home->entries[i];
        }
    }
    return NULL;
}
