#ifndef ABYSS_HERO_VAULT_H
#define ABYSS_HERO_VAULT_H

#include "HeroSave.h"

// Heroes that are on several devices. Nothing of a player gets lost here: whatever is replaced or deleted is kept in a
// folder next to the heroes.

typedef enum VaultResult {
    VAULT_RESULT_STORED,
    VAULT_RESULT_SPLIT,      // Both copies are kept until the player chooses one
    VAULT_RESULT_KNOWN,      // There is nothing new in it
    VAULT_RESULT_NAME_TAKEN, // By another hero of this device
    VAULT_RESULT_FAILED
} VaultResult;

// Shares a hero with the other devices or not. The new id is for those that had none. Copies elsewhere remain.
bool HeroVault_Share(const char *name, bool shared, uint64_t new_id);

// Shared heroes disappear from all devices, and can come back
bool      HeroVault_Delete(const char *name);
HeroSave *HeroVault_ListDeleted(size_t *count); // Free the result with free()
bool      HeroVault_Restore(uint64_t id);

// What came from another device. Deleted heroes come as they were at the end, so that they can be restored here, too.
VaultResult HeroVault_Receive(const HeroSave *hero);
VaultResult HeroVault_ReceiveDeletion(const HeroSave *hero);
bool        HeroVault_LoadDeleted(uint64_t id, HeroSave *hero);

// The copies of other devices, if somebody played the same hero on several ones. Free the list with free().
HeroSave *HeroVault_ListOthers(size_t *count);
bool      HeroVault_GetOther(uint64_t id, HeroSave *other); // One of them. Returns false if there is none
bool      HeroVault_Choose(const char *name, bool other);   // The player goes on with one of them, on all devices

#endif // ABYSS_HERO_VAULT_H
