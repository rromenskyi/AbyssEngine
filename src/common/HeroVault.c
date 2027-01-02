#include "HeroVault.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FOLDER_DELETED  "deleted"
#define FOLDER_OTHER    "other"    // Copies that wait for a decision
#define FOLDER_LOST     "lost"     // Those that were not chosen
#define FOLDER_PREVIOUS "previous" // One older copy of each hero
#define PREVIOUS_AGE    3600       // Seconds between it and the one that replaces it
#define FILE_NAME_SIZE  56

static void HeroVault__GetFileName(uint64_t id, char out[FILE_NAME_SIZE]) {
    snprintf(out, FILE_NAME_SIZE, "%016llx", (unsigned long long)id);
}

// Copies of the same hero have different stamps
static void HeroVault__GetCopyName(const HeroSave *hero, char out[FILE_NAME_SIZE]) {
    uint32_t sum = 2166136261U;
    for (int i = 0; i < hero->stamp.count; i++) {
        sum = (sum ^ hero->stamp.devices[i]) * 16777619U;
        sum = (sum ^ hero->stamp.saves[i]) * 16777619U;
    }
    snprintf(out, FILE_NAME_SIZE, "%016llx-%08x", (unsigned long long)hero->id, (unsigned)sum);
}

// Nothing may be replaced if this returns false
static bool HeroVault__KeepLost(const HeroSave *hero) {
    char file_name[FILE_NAME_SIZE];
    HeroVault__GetCopyName(hero, file_name);
    return HeroSave_StoreIn(FOLDER_LOST, file_name, hero) == HERO_SAVE_OK;
}

static bool HeroVault__RemoveOther(const HeroSave *other) {
    char file_name[FILE_NAME_SIZE];
    HeroVault__GetCopyName(other, file_name);
    return HeroSave_RemoveFrom(FOLDER_OTHER, file_name) == HERO_SAVE_OK;
}

static bool HeroVault__LoseOther(const HeroSave *other) {
    return HeroVault__KeepLost(other) && HeroVault__RemoveOther(other);
}

// Heroes of other devices arrive every few seconds while somebody plays, so the one right before is of little use
static bool HeroVault__KeepPrevious(const HeroSave *hero) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave previous;
    HeroVault__GetFileName(hero->id, file_name);
    return (HeroSave_LoadFrom(FOLDER_PREVIOUS, file_name, &previous) &&
            hero->modified - previous.modified < PREVIOUS_AGE) ||
           HeroSave_StoreIn(FOLDER_PREVIOUS, file_name, hero) == HERO_SAVE_OK;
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

HeroSave *HeroVault_ListOthers(size_t *count) { return HeroSave_ListIn(FOLDER_OTHER, count); }

// Takes those of one hero to the front of the list
static size_t HeroVault__ListOthersOf(uint64_t id, HeroSave **list) {
    size_t all;
    size_t count = 0;
    *list        = HeroVault_ListOthers(&all);
    for (size_t i = 0; i < all; i++) {
        if ((*list)[i].id == id) {
            (*list)[count++] = (*list)[i];
        }
    }
    return count;
}

bool HeroVault_GetOther(uint64_t id, HeroSave *other) {
    HeroSave  own;
    HeroSave *list;
    bool      found = false;
    if (id == 0) {
        return false;
    }
    const size_t count = HeroVault__ListOthersOf(id, &list);
    const bool   lives = count > 0 && HeroVault__FindById(id, &own);
    for (size_t i = 0; i < count && !found; i++) {
        // What the living one goes on from is decided, even if the file could not be removed
        found = !lives || HeroStamp_Compare(&list[i].stamp, &own.stamp) == HERO_STAMP_SPLIT;
        if (found) {
            *other = list[i];
        }
    }
    free(list);
    return found;
}

bool HeroVault_Delete(const char *name) {
    HeroSave hero;
    if (!HeroSave_Load(name, &hero)) {
        return false; // Otherwise the other devices would bring it back
    }
    if (hero.shared) {
        char         file_name[FILE_NAME_SIZE];
        HeroSave    *others;
        bool         kept  = true;
        const size_t count = HeroVault__ListOthersOf(hero.id, &others);
        for (size_t i = 0; i < count && kept; i++) {
            hero.stamp = HeroStamp_Merge(&hero.stamp, &others[i].stamp);
            kept       = HeroVault__LoseOther(&others[i]);
        }
        free(others);
        // The others only follow if this is newer than what they have
        HeroVault__GetFileName(hero.id, file_name);
        if (!kept || HeroSave_Save(&hero) != HERO_SAVE_OK ||
            HeroSave_StoreIn(FOLDER_DELETED, file_name, &hero) != HERO_SAVE_OK) {
            return false;
        }
    } else if (hero.id != 0) { // The others keep theirs, but it must not come back from there
        char file_name[FILE_NAME_SIZE];
        HeroVault__GetFileName(hero.id, file_name);
        if (HeroSave_StoreIn(FOLDER_DELETED, file_name, &hero) != HERO_SAVE_OK) {
            return false;
        }
    }
    return HeroSave_Delete(name) == HERO_SAVE_OK;
}

HeroSave *HeroVault_ListDeleted(size_t *count) { return HeroSave_ListIn(FOLDER_DELETED, count); }

bool HeroVault_LoadDeleted(uint64_t id, HeroSave *hero) {
    char file_name[FILE_NAME_SIZE];
    HeroVault__GetFileName(id, file_name);
    return HeroSave_LoadFrom(FOLDER_DELETED, file_name, hero) && hero->id == id;
}

bool HeroVault_Restore(uint64_t id) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave hero;
    if (!HeroVault_LoadDeleted(id, &hero) || HeroSave_Exists(hero.name) || HeroSave_Save(&hero) != HERO_SAVE_OK) {
        return false;
    }
    HeroVault__GetFileName(id, file_name);
    HeroSave_RemoveFrom(FOLDER_DELETED, file_name);
    return true;
}

// The hero is not here, but it may have been deleted
static VaultResult HeroVault__ReceiveNew(const HeroSave *hero) {
    char       file_name[FILE_NAME_SIZE];
    HeroSave   deleted;
    const bool was_deleted = HeroVault_LoadDeleted(hero->id, &deleted);
    HeroVault__GetFileName(hero->id, file_name);
    if (!was_deleted && HeroSave_ExistsIn(FOLDER_DELETED, file_name)) {
        return VAULT_RESULT_FAILED; // A newer version has deleted it, and this one cannot read that
    }
    if (was_deleted && !deleted.shared) {
        return VAULT_RESULT_KNOWN; // Only this device has deleted it
    }
    if (was_deleted && HeroStamp_Compare(&hero->stamp, &deleted.stamp) != HERO_STAMP_NEWER) {
        return VAULT_RESULT_KNOWN;
    }
    if (HeroSave_Exists(hero->name)) {
        return VAULT_RESULT_NAME_TAKEN;
    }
    if ((was_deleted && !HeroVault__KeepLost(&deleted)) || !HeroVault__Store(hero)) {
        return VAULT_RESULT_FAILED;
    }
    if (was_deleted) {
        HeroSave_RemoveFrom(FOLDER_DELETED, file_name);
    }
    return VAULT_RESULT_STORED;
}

// Neither goes on from the other one
static VaultResult HeroVault__ReceiveSplit(const HeroSave *hero, const HeroSave *others, size_t count) {
    char file_name[FILE_NAME_SIZE];
    for (size_t i = 0; i < count; i++) {
        const HeroStampOrder order = HeroStamp_Compare(&hero->stamp, &others[i].stamp);
        if (order == HERO_STAMP_SAME || order == HERO_STAMP_OLDER) {
            return VAULT_RESULT_KNOWN;
        }
    }
    HeroVault__GetCopyName(hero, file_name);
    if (HeroSave_StoreIn(FOLDER_OTHER, file_name, hero) != HERO_SAVE_OK) {
        return VAULT_RESULT_FAILED;
    }
    for (size_t i = 0; i < count; i++) {
        if (HeroStamp_Compare(&hero->stamp, &others[i].stamp) == HERO_STAMP_NEWER) {
            HeroVault__RemoveOther(&others[i]);
        }
    }
    return VAULT_RESULT_SPLIT;
}

static VaultResult HeroVault__ReceiveNewer(const HeroSave *hero, const HeroSave *own, const HeroSave *others,
                                           size_t count) {
    // With other copies somebody has chosen on another device, and maybe not this one
    if (count > 0 ? !HeroVault__KeepLost(own) : !HeroVault__KeepPrevious(own)) {
        return VAULT_RESULT_FAILED;
    }
    if (!HeroVault__Store(hero)) {
        return VAULT_RESULT_FAILED;
    }
    for (size_t i = 0; i < count; i++) {
        if (HeroStamp_Compare(&others[i].stamp, &hero->stamp) != HERO_STAMP_SPLIT) {
            HeroVault__LoseOther(&others[i]);
        }
    }
    return VAULT_RESULT_STORED;
}

VaultResult HeroVault_Receive(const HeroSave *hero) {
    HeroSave own;
    if (hero->id == 0 || !hero->shared) {
        return VAULT_RESULT_FAILED;
    }
    if (!HeroVault__FindById(hero->id, &own)) {
        return HeroVault__ReceiveNew(hero);
    }
    if (!own.shared || strcmp(own.name, hero->name) != 0) {
        return VAULT_RESULT_KNOWN;
    }
    HeroSave            *others;
    VaultResult          result = VAULT_RESULT_KNOWN;
    const size_t         count  = HeroVault__ListOthersOf(hero->id, &others);
    const HeroStampOrder order  = HeroStamp_Compare(&hero->stamp, &own.stamp);
    if (order == HERO_STAMP_SPLIT) {
        result = HeroVault__ReceiveSplit(hero, others, count);
    } else if (order == HERO_STAMP_NEWER) {
        result = HeroVault__ReceiveNewer(hero, &own, others, count);
    }
    free(others);
    return result;
}

// Somebody has deleted it without knowing about this copy, so it lives
static VaultResult HeroVault__Keep(HeroSave *hero, const HeroStamp *deleted) {
    hero->stamp = HeroStamp_Merge(&hero->stamp, deleted);
    return HeroSave_Save(hero) == HERO_SAVE_OK ? VAULT_RESULT_STORED : VAULT_RESULT_FAILED;
}

static VaultResult HeroVault__Bury(const HeroSave *hero, const HeroSave *own, HeroSave *others, size_t count) {
    char file_name[FILE_NAME_SIZE];
    for (size_t i = 0; i < count; i++) {
        const HeroStampOrder order = HeroStamp_Compare(&hero->stamp, &others[i].stamp);
        if (order != HERO_STAMP_NEWER && order != HERO_STAMP_SAME) {
            if (!HeroVault__KeepLost(own)) {
                return VAULT_RESULT_FAILED;
            }
            HeroSave          living = others[i];
            const VaultResult result = HeroVault__Keep(&living, &hero->stamp);
            for (size_t k = 0; k < count && result == VAULT_RESULT_STORED; k++) { // The deletion knew these
                if (k != i && HeroStamp_Compare(&others[k].stamp, &living.stamp) != HERO_STAMP_SPLIT) {
                    HeroVault__LoseOther(&others[k]);
                }
            }
            if (result == VAULT_RESULT_STORED) {
                HeroVault__RemoveOther(&others[i]);
            }
            return result;
        }
    }
    for (size_t i = 0; i < count; i++) {
        if (!HeroVault__LoseOther(&others[i])) {
            return VAULT_RESULT_FAILED;
        }
    }
    HeroVault__GetFileName(hero->id, file_name);
    if (!HeroVault__KeepPrevious(own) || HeroSave_StoreIn(FOLDER_DELETED, file_name, hero) != HERO_SAVE_OK ||
        HeroSave_Delete(own->name) != HERO_SAVE_OK) {
        return VAULT_RESULT_FAILED;
    }
    return VAULT_RESULT_STORED;
}

static bool HeroVault__GotFurther(const HeroSave *hero, const HeroSave *other) {
    if (hero->experience != other->experience) {
        return hero->experience > other->experience;
    }
    if (hero->modified != other->modified) {
        return hero->modified > other->modified;
    }
    char first[FILE_NAME_SIZE]; // All devices have to decide the same
    char second[FILE_NAME_SIZE];
    HeroVault__GetCopyName(hero, first);
    HeroVault__GetCopyName(other, second);
    return strcmp(first, second) > 0;
}

// It is deleted here as well, but it may have been played in between. All devices keep the same one to be restored.
static VaultResult HeroVault__ReplaceDeleted(const HeroSave *hero) {
    char     file_name[FILE_NAME_SIZE];
    HeroSave deleted;
    HeroVault__GetFileName(hero->id, file_name);
    if (!HeroVault_LoadDeleted(hero->id, &deleted)) {
        return HeroSave_ExistsIn(FOLDER_DELETED, file_name) ? VAULT_RESULT_FAILED : VAULT_RESULT_KNOWN;
    }
    if (!deleted.shared) {
        return VAULT_RESULT_KNOWN;
    }
    const HeroStampOrder order = HeroStamp_Compare(&hero->stamp, &deleted.stamp);
    if (order != HERO_STAMP_NEWER && order != HERO_STAMP_SPLIT) {
        return VAULT_RESULT_KNOWN;
    }
    const bool own  = order == HERO_STAMP_SPLIT && HeroVault__GotFurther(&deleted, hero);
    HeroSave   kept = own ? deleted : *hero;
    kept.stamp      = HeroStamp_Merge(&hero->stamp, &deleted.stamp);
    if (HeroStamp_Compare(&kept.stamp, &hero->stamp) == HERO_STAMP_SPLIT) {
        return VAULT_RESULT_KNOWN; // Too many devices for one stamp, so they would never agree
    }
    return HeroVault__KeepLost(own ? hero : &deleted) &&
                   HeroSave_StoreIn(FOLDER_DELETED, file_name, &kept) == HERO_SAVE_OK
               ? VAULT_RESULT_STORED
               : VAULT_RESULT_FAILED;
}

VaultResult HeroVault_ReceiveDeletion(const HeroSave *hero) {
    HeroSave own;
    if (hero->id == 0 || !hero->shared) {
        return VAULT_RESULT_KNOWN;
    }
    if (!HeroVault__FindById(hero->id, &own)) {
        return HeroVault__ReplaceDeleted(hero);
    }
    if (!own.shared) {
        return VAULT_RESULT_KNOWN;
    }
    const HeroStampOrder order = HeroStamp_Compare(&hero->stamp, &own.stamp);
    if (order == HERO_STAMP_SPLIT) {
        return HeroVault__Keep(&own, &hero->stamp);
    }
    if (order != HERO_STAMP_NEWER) {
        return VAULT_RESULT_KNOWN;
    }
    HeroSave         *others;
    const size_t      count  = HeroVault__ListOthersOf(hero->id, &others);
    const VaultResult result = HeroVault__Bury(hero, &own, others, count);
    free(others);
    return result;
}

bool HeroVault_Choose(const char *name, bool other) {
    HeroSave copies[2];
    if (!HeroSave_Load(name, &copies[0]) || !HeroVault_GetOther(copies[0].id, &copies[1])) {
        return false;
    }
    HeroSave chosen = copies[other ? 1 : 0];
    if (!HeroVault__KeepLost(&copies[other ? 0 : 1])) {
        return false;
    }
    chosen.stamp = HeroStamp_Merge(&copies[0].stamp, &copies[1].stamp);
    return HeroSave_Save(&chosen) == HERO_SAVE_OK && HeroVault__RemoveOther(&copies[1]);
}
