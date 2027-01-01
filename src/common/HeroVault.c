#include "HeroVault.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FOLDER_DELETED  "deleted"
#define FOLDER_OTHER    "other"    // Copies that wait for a decision
#define FOLDER_LOST     "lost"     // Those that were not chosen
#define FOLDER_PREVIOUS "previous" // One older copy of each hero
#define PREVIOUS_AGE    3600       // Seconds between it and the one that replaces it
#define FILE_NAME_SIZE  48

static void HeroVault__GetFileName(uint64_t id, char out[FILE_NAME_SIZE]) {
    snprintf(out, FILE_NAME_SIZE, "%016llx", (unsigned long long)id);
}

static void HeroVault__KeepLost(const HeroSave *hero) {
    char file_name[FILE_NAME_SIZE];
    snprintf(file_name, sizeof(file_name), "%016llx-%lld", (unsigned long long)hero->id, (long long)hero->modified);
    HeroSave_StoreIn(FOLDER_LOST, file_name, hero);
}

// Heroes of other devices arrive every few seconds while somebody plays, so the one right before is of little use
static void HeroVault__KeepPrevious(const HeroSave *hero) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave previous;
    HeroVault__GetFileName(hero->id, file_name);
    if (!HeroSave_LoadFrom(FOLDER_PREVIOUS, file_name, &previous) ||
        hero->modified - previous.modified >= PREVIOUS_AGE) {
        HeroSave_StoreIn(FOLDER_PREVIOUS, file_name, hero);
    }
}

static bool HeroVault__FindById(uint64_t id, HeroSave *hero) {
    size_t    count;
    HeroSave *list  = HeroSave_List(&count);
    bool      found = false;
    for (size_t i = 0; i < count && !found; i++) {
        found = list[i].id == id;
        if (found) {
            *hero = list[i];
        }
    }
    free(list);
    return found;
}

// Under the own name, without counting another save
static bool HeroVault__Store(const HeroSave *hero) {
    char stem[HERO_NAME_MAX_LENGTH + 1];
    HeroSave_GetStem(hero->name, stem, sizeof(stem));
    return HeroSave_StoreIn(NULL, stem, hero) == HERO_SAVE_OK;
}

bool HeroVault_Share(const char *name, bool shared, uint64_t new_id) {
    HeroSave hero;
    if (!HeroSave_Load(name, &hero)) {
        return false;
    }
    const bool fresh = hero.id == 0;
    if (fresh) {
        hero.id = new_id;
    }
    hero.shared = shared && hero.id != 0;
    return fresh ? HeroSave_Save(&hero) == HERO_SAVE_OK : HeroVault__Store(&hero);
}

bool HeroVault_Delete(const char *name) {
    HeroSave hero;
    if (HeroSave_Load(name, &hero) && hero.shared) {
        char     file_name[FILE_NAME_SIZE];
        HeroSave other;
        HeroVault__GetFileName(hero.id, file_name);
        if (HeroVault_GetOther(hero.id, &other)) {
            hero.stamp = HeroStamp_Merge(&hero.stamp, &other.stamp);
            HeroVault__KeepLost(&other);
            HeroSave_RemoveFrom(FOLDER_OTHER, file_name);
        }
        // The others only follow if this is newer than what they have
        if (HeroSave_Save(&hero) != HERO_SAVE_OK) {
            return false;
        }
        if (HeroSave_StoreIn(FOLDER_DELETED, file_name, &hero) != HERO_SAVE_OK) {
            return false;
        }
    }
    return HeroSave_Delete(name) == HERO_SAVE_OK;
}

HeroSave *HeroVault_ListDeleted(size_t *count) { return HeroSave_ListIn(FOLDER_DELETED, count); }

bool HeroVault_Restore(uint64_t id) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave hero;
    HeroSave there;
    HeroVault__GetFileName(id, file_name);
    if (!HeroSave_LoadFrom(FOLDER_DELETED, file_name, &hero) || HeroSave_Load(hero.name, &there) ||
        HeroSave_Save(&hero) != HERO_SAVE_OK) {
        return false;
    }
    HeroSave_RemoveFrom(FOLDER_DELETED, file_name);
    return true;
}

bool HeroVault_GetOther(uint64_t id, HeroSave *other) {
    char file_name[FILE_NAME_SIZE];
    HeroVault__GetFileName(id, file_name);
    return id != 0 && HeroSave_LoadFrom(FOLDER_OTHER, file_name, other);
}

VaultResult HeroVault_Receive(const HeroSave *hero) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave own;
    HeroSave other;
    if (hero->id == 0 || !hero->shared) {
        return VAULT_RESULT_FAILED;
    }
    HeroVault__GetFileName(hero->id, file_name);
    if (!HeroVault__FindById(hero->id, &own)) {
        HeroSave   deleted;
        const bool was_deleted = HeroSave_LoadFrom(FOLDER_DELETED, file_name, &deleted);
        if (was_deleted && HeroStamp_Compare(&hero->stamp, &deleted.stamp) != HERO_STAMP_NEWER) {
            return VAULT_RESULT_KNOWN;
        }
        if (HeroSave_Exists(hero->name)) {
            return VAULT_RESULT_NAME_TAKEN;
        }
        if (!HeroVault__Store(hero)) {
            return VAULT_RESULT_FAILED;
        }
        if (was_deleted) {
            HeroSave_RemoveFrom(FOLDER_DELETED, file_name);
        }
        return VAULT_RESULT_STORED;
    }
    if (!own.shared || strcmp(own.name, hero->name) != 0) {
        return VAULT_RESULT_KNOWN;
    }
    const HeroStampOrder order     = HeroStamp_Compare(&hero->stamp, &own.stamp);
    const bool           has_other = HeroVault_GetOther(hero->id, &other);
    if (order == HERO_STAMP_SPLIT) {
        if (has_other && HeroStamp_Compare(&hero->stamp, &other.stamp) != HERO_STAMP_NEWER) {
            if (HeroStamp_Compare(&hero->stamp, &other.stamp) != HERO_STAMP_SPLIT) {
                return VAULT_RESULT_KNOWN;
            }
            HeroVault__KeepLost(&other); // From a third device
        }
        return HeroSave_StoreIn(FOLDER_OTHER, file_name, hero) == HERO_SAVE_OK ? VAULT_RESULT_SPLIT
                                                                               : VAULT_RESULT_FAILED;
    }
    if (order != HERO_STAMP_NEWER) {
        return VAULT_RESULT_KNOWN;
    }
    if (has_other) { // Somebody has chosen on another device
        HeroVault__KeepLost(&own);
    } else {
        HeroVault__KeepPrevious(&own);
    }
    if (!HeroVault__Store(hero)) {
        return VAULT_RESULT_FAILED;
    }
    if (has_other && HeroStamp_Compare(&other.stamp, &hero->stamp) != HERO_STAMP_SPLIT) {
        HeroSave_RemoveFrom(FOLDER_OTHER, file_name);
    }
    return VAULT_RESULT_STORED;
}

VaultResult HeroVault_ReceiveDeletion(uint64_t id, const HeroStamp *stamp) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave own;
    if (!HeroVault__FindById(id, &own) || !own.shared) {
        return VAULT_RESULT_KNOWN;
    }
    const HeroStampOrder order = HeroStamp_Compare(stamp, &own.stamp);
    if (order == HERO_STAMP_SPLIT) { // It was played here since then, so it lives
        own.stamp = HeroStamp_Merge(&own.stamp, stamp);
        return HeroSave_Save(&own) == HERO_SAVE_OK ? VAULT_RESULT_STORED : VAULT_RESULT_FAILED;
    }
    if (order != HERO_STAMP_NEWER) {
        return VAULT_RESULT_KNOWN;
    }
    own.stamp = *stamp;
    HeroVault__GetFileName(id, file_name);
    if (HeroSave_StoreIn(FOLDER_DELETED, file_name, &own) != HERO_SAVE_OK ||
        HeroSave_Delete(own.name) != HERO_SAVE_OK) {
        return VAULT_RESULT_FAILED;
    }
    return VAULT_RESULT_STORED;
}

bool HeroVault_Choose(const char *name, bool other) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave copies[2];
    if (!HeroSave_Load(name, &copies[0]) || !HeroVault_GetOther(copies[0].id, &copies[1])) {
        return false;
    }
    HeroSave chosen = copies[other ? 1 : 0];
    HeroVault__KeepLost(&copies[other ? 0 : 1]);
    chosen.stamp = HeroStamp_Merge(&copies[0].stamp, &copies[1].stamp);
    if (HeroSave_Save(&chosen) != HERO_SAVE_OK) {
        return false;
    }
    HeroVault__GetFileName(chosen.id, file_name);
    return HeroSave_RemoveFrom(FOLDER_OTHER, file_name) == HERO_SAVE_OK;
}
