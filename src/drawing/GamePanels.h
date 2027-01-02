#ifndef ABYSS_GAME_PANELS_H
#define ABYSS_GAME_PANELS_H

#include "../common/Combat.h"
#include "../common/Conversation.h"
#include "../common/HeroLook.h"
#include "../common/ItemMagic.h"
#include "../common/ItemTable.h"
#include "../common/Skills.h"
#include "../common/Stamina.h"
#include "../common/Touch.h"
#include "WaypointPanel.h"
#include <SDL3/SDL.h>
#include <stdint.h>

// The control panel at the bottom of the screen, the inventory, the stash and the shops. Takes care of the items, the
// life and the experience of the hero.
typedef struct GamePanels GamePanels;

// New heroes get their first items. Changes are written to the file of the hero.
GamePanels *GamePanels_Create(const HeroSave *hero, const char *palette_name);
void        GamePanels_Save(GamePanels *panels);     // Happens by itself when panels are closed and at the end
void        GamePanels_Destroy(GamePanels **panels); // Saves the items
void        GamePanels_Update(GamePanels *panels, uint64_t delta);
void        GamePanels_UpdateTime(GamePanels *panels, uint64_t delta); // Only what goes on by itself, without any input
void        GamePanels_Draw(GamePanels *panels); // Call this last, it also draws the item in the hand

bool GamePanels_IsMouseOver(const GamePanels *panels);
bool GamePanels_IsOver(const GamePanels *panels, int x, int y); // The same for any place
int  GamePanels_FindBelt(int x, int y);                         // The column of the belt, or -1

TouchPlace GamePanels_GetTouchPlace(const GamePanels *panels, int x, int y); // Only for places over the panels

// The buttons for fingers. Each has the skill of a function key.
int  GamePanels_GetSlotSkill(const GamePanels *panels, int slot); // The index, or NO_SKILL if it is free
void GamePanels_ChooseSlot(GamePanels *panels, int slot);         // Lets the player choose its skill
void GamePanels_StartAura(GamePanels *panels, int index);
void GamePanels_DrinkHealth(GamePanels *panels); // The first potion in the belt that helps
bool GamePanels_DrawSlot(GamePanels *panels, int slot, const SDL_Rect *area);
bool GamePanels_DrawHealth(GamePanels *panels, const SDL_Rect *area); // Returns false if there is no potion
void GamePanels_DrawAttack(GamePanels *panels, const SDL_Rect *area);
void GamePanels_OpenStash(GamePanels *panels);
void GamePanels_OpenShop(GamePanels *panels, Trader trader);
void GamePanels_OpenGamble(GamePanels *panels, Trader trader); // Other wares every time
bool GamePanels_IsOpen(const GamePanels *panels);              // Anything but the control panel
bool GamePanels_IsTrading(const GamePanels *panels);
void GamePanels_ShowMessage(GamePanels *panels, const char *text);
bool GamePanels_Close(GamePanels *panels);               // Returns false if nothing was open
int  GamePanels_GetViewCenter(const GamePanels *panels); // The middle of the visible part of the map
// What the hero can shoot with
typedef enum Shot { SHOT_NONE, SHOT_EMPTY, SHOT_ARROW, SHOT_BOLT, SHOT_THROW } Shot;

void GamePanels_ToggleRunning(GamePanels *panels);
bool GamePanels_IsRunning(const GamePanels *panels); // Never if the hero is tired
void GamePanels_UseStamina(GamePanels *panels, StaminaUse use, uint64_t delta);

Fighter  GamePanels_GetFighter(const GamePanels *panels); // The hero with everything that is equipped
Shot     GamePanels_GetShot(GamePanels *panels);          // Takes a new quiver from the backpack if necessary
Shot     GamePanels_TakeShot(GamePanels *panels);         // The same, but uses it up
void     GamePanels_ExplainEmpty(GamePanels *panels);     // Tells the player what the bow needs
HeroLook GamePanels_GetLook(const GamePanels *panels);
void     GamePanels_SetInTown(GamePanels *panels, bool in_town); // Portals only lead to the town
void     GamePanels_SetAct(GamePanels *panels, int act);         // Whose quests are shown
bool     GamePanels_TakePortal(GamePanels *panels);              // True once after the hero used a town portal
bool     GamePanels_TakeMap(GamePanels *panels);                 // True once after the button of the automap
bool     GamePanels_TakeGameMenu(GamePanels *panels);            // The same for the button of the game menu
void     GamePanels_TakeDamage(GamePanels *panels, int damage);
int      GamePanels_GetHeroLevel(const GamePanels *panels);
bool     GamePanels_IsDead(const GamePanels *panels);
int      GamePanels_GetLifePercent(const GamePanels *panels);
int      GamePanels_GetMaxLife(const GamePanels *panels);
void     GamePanels_Revive(GamePanels *panels);
void     GamePanels_AddExperience(GamePanels *panels, int experience, int monster_level);
void     GamePanels_RaiseLevel(GamePanels *panels); // By one, whatever is missing

int        GamePanels_GetQuest(const GamePanels *panels, QuestId quest); // The stage
const int *GamePanels_GetQuests(const GamePanels *panels);               // Of all quests
void       GamePanels_SetQuest(GamePanels *panels, QuestId quest, int stage);
void       GamePanels_SetMonstersLeft(GamePanels *panels, int count); // In the Den of Evil, for the list of quests

const ItemTable *GamePanels_GetItemTable(const GamePanels *panels);
bool GamePanels_PickUp(GamePanels *panels, const ItemKind *kind, const HeroItem *found); // Returns false without room

// Takes something from the ground. Without room it stays in the hand if the inventory is open. Returns false if it
// cannot be kept.
bool GamePanels_TakeLoot(GamePanels *panels, const ItemKind *kind, const HeroItem *found);
int  GamePanels_AddGold(GamePanels *panels, int amount); // Returns how much of it the hero could take

// Takes the item out of the hand. Returns NULL if there is none.
bool            GamePanels_IsHolding(const GamePanels *panels); // Something is in the hand
const ItemKind *GamePanels_TakeHeld(GamePanels *panels, HeroItem *item);
const ItemKind *GamePanels_TakeDropped(GamePanels *panels, HeroItem *item); // The same after the button to drop it
SDL_Color       GamePanels_GetColor(const HeroItem *item);                  // For its name

// What magic items do. The first one returns the sum of everything that is worn.
int GamePanels_GetItemStat(const GamePanels *panels, ItemStat stat);
int GamePanels_ReduceBlow(const GamePanels *panels, int damage);        // Returns what is left
int GamePanels_ReduceFire(GamePanels *panels, int damage);              // A part may heal instead
int GamePanels_RollCast(GamePanels *panels, ItemStat stat, int *level); // The id of a skill that works now, or zero
const DataTable   *GamePanels_GetSkillTable(const GamePanels *panels);
const MagicTables *GamePanels_GetMagic(const GamePanels *panels);
void               GamePanels_WearWeapon(GamePanels *panels);             // After a blow that hit
void               GamePanels_WearArmor(GamePanels *panels);              // After a blow of a monster
void GamePanels_AddItemDamage(const GamePanels *panels, Hit *hit);        // Fire, cold and lightning of the weapon
void GamePanels_Steal(GamePanels *panels, double damage, const Hit *hit); // Life and mana, after a blow

// The skills of the hero, by index or NO_SKILL for the normal attack
const Skills *GamePanels_GetSkills(const GamePanels *panels);
SkillBonuses  GamePanels_GetBonuses(const GamePanels *panels); // The fighter already has those of a fight
int           GamePanels_GetChosenSkill(const GamePanels *panels, bool right);

// Returns why a skill cannot be used now, or NULL. The text is empty if it is only a matter of a moment.
const char *GamePanels_GetSkillObstacle(const GamePanels *panels, int index);
bool        GamePanels_LacksMana(const GamePanels *panels, int index);

// Why something is impossible, for the voice of the hero
typedef enum Complaint {
    COMPLAINT_NONE,
    COMPLAINT_MANA,
    COMPLAINT_CARRY, // Too much
    COMPLAINT_USE,   // Not yet
    COMPLAINT_TOWN,
    COMPLAINT_IMPOSSIBLE
} Complaint;

void      GamePanels_Refuse(GamePanels *panels, Complaint complaint, const char *text); // Shows the text as well
Complaint GamePanels_TakeComplaint(GamePanels *panels);                                 // The last one, only once
void      GamePanels_PayForSkill(GamePanels *panels, int index);                        // Takes the mana
void      GamePanels_StartBuff(GamePanels *panels, int index);
void      GamePanels_SetAllies(GamePanels *panels, int skill, int count); // Who fights for the hero, by index
void      GamePanels_BuildUp(GamePanels *panels, int index);              // After a hit with a skill
void      GamePanels_ClearStored(GamePanels *panels);                     // Of the martial arts
void      GamePanels_EndShape(GamePanels *panels);
void      GamePanels_SetGuard(GamePanels *panels, int percent);   // Changes the defense during an attack
void      GamePanels_LoseLife(GamePanels *panels, double amount); // Never kills

// The list of waypoints. The one with the given number is known from then on.
void GamePanels_OpenWaypoints(GamePanels *panels, int waypoint);
bool GamePanels_KnowsWaypoint(const GamePanels *panels, int waypoint);
void GamePanels_CloseWaypoints(GamePanels *panels);
void GamePanels_Heal(GamePanels *panels, double life, double mana);
void GamePanels_HealPart(GamePanels *panels, int life, int mana); // The same in percent of all
int  GamePanels_TakeWaypoint(GamePanels *panels);                 // The one that was chosen just now, or NO_WAYPOINT

// Fills in what the weapon in the hand does when it is thrown and returns it, or NULL if it stays in the hand
const ItemKind *GamePanels_GetThrow(const GamePanels *panels, Hit *hit);

const ItemKind *GamePanels_GetWeapon(const GamePanels *panels); // In the hand of the hero, or NULL

void GamePanels_SetCairnOrder(GamePanels *panels, const int order[CAIRN_STONES]); // For the list of quests

// Somebody hired by the hero. Changes are saved. Returns false if the hero has not enough gold.
const HeroHireling *GamePanels_GetHireling(const GamePanels *panels);
bool                GamePanels_Hire(GamePanels *panels, const HeroHireling *hireling, int price);
void                GamePanels_LoseHireling(GamePanels *panels);                        // Died, but can come back
bool   GamePanels_TeachHireling(GamePanels *panels, int experience, int monster_level); // True for a new level
void   GamePanels_SetHirelingLife(GamePanels *panels, double part); // For the picture, between 0 and 1
Summon GamePanels_GetHirelingSummon(const GamePanels *panels);      // With everything that is worn
bool   GamePanels_TakeHirelingChange(GamePanels *panels);           // True once after other things were put on
double GamePanels_TakeHirelingHealing(GamePanels *panels);          // What potions gave since the last time
const DataTable *GamePanels_GetHirelingTable(const GamePanels *panels);
const char      *GamePanels_GetHirelingName(const HeroHireling *hireling);

// The smith puts the name of the hero on the item that is clicked next
void GamePanels_StartNaming(GamePanels *panels);

// The reward of Charsi: the next plain item that is clicked becomes a rare one, and her quest is over
void GamePanels_StartImbuing(GamePanels *panels);
void GamePanels_SetCowRefusal(GamePanels *panels, const char *text); // Why there is no portal now, or NULL. Not copied
bool GamePanels_TakeCowPortal(GamePanels *panels);  // Whether the cube has opened it since the last call
void GamePanels_StartDrilling(GamePanels *panels);  // Larzuk adds sockets to an item, his reward
void GamePanels_StartEngraving(GamePanels *panels); // Anya puts the name of the hero on an item, her reward
int  GamePanels_GetNamePrice(const GamePanels *panels);

int GamePanels_IdentifyAll(GamePanels *panels); // Returns how many there were

#endif // ABYSS_GAME_PANELS_H
