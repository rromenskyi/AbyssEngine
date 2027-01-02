# Roadmap

The goal is the complete game: Diablo II + Lord of Destruction, from the main menu through all five acts.
See [AGENTS.md](AGENTS.md) for the rules of the project and the details of what works today.

The order is a plan, not a contract. Each milestone ends with something that can be played, and is done when
everything under "Done when" can be done in the running game.

## Done

- [x] Main menu, hero creation, hero list and saves
- [x] The same heroes on all devices of a player, see [docs/SYNC.md](docs/SYNC.md)
- [x] Act I town with its people, animals and objects
- [x] Walking, running, collision and pathfinding
- [x] Control panel, inventory, belt and stash
- [x] Blood Moor and Den of Evil, generated for each hero
- [x] Monsters, melee combat, bows and crossbows, experience and levels
- [x] Loot, gold and trading
- [x] Equipment shown on the hero, town portals
- [x] Chests with loot in the Blood Moor
- [x] File lookups are case-insensitive so the game loads on macOS

## M1: The first quest

The first complete piece of the game, from accepting a quest to its reward.

- [x] Read names and texts from the string tables of the game
- [x] Talking to people: a menu with talk and trade, texts and speech
- [x] Quest states, saved with the hero, and the quest panel
- [x] The Den of Evil quest with Corpsefire and the counter of remaining monsters
- [ ] Champions and random unique monsters, and the special abilities of unique monsters

**Done when** Akara gives the quest, the cave can be cleared, and she gives the reward, also after a restart.

## M2: Growing heroes

Levels start to matter, and classes start to play differently.

- [x] Character panel with strength, dexterity, vitality and energy, and points to spend
- [x] Mana that is used up and comes back, and the potions for it
- [x] The same for stamina
- [x] Requirements of items
- [x] Skill panel, skill points and skills on the left and right mouse button
- [x] The first working skills of each class
- [x] Fallen shamans that cast and raise the dead
- [ ] Thrown weapons, and two weapons for barbarians and assassins

**Done when** two heroes of different classes, built differently, fight differently.

## M3: Items worth finding

- [x] Magic and rare items with random properties that count in combat
- [x] Identifying items
- [x] Set and unique items
- [x] Sockets, gems, runes and runewords
- [x] Durability and repairs
- [x] Gambling
- [x] Low, superior and ethereal items, and names on them
- [x] Crushing blows, open wounds, poison and skills that items start
- [x] Gold in the stash
- [ ] The cost of death

**Done when** a magic item can be found, identified, worn and felt in a fight.

## M4: All of Act I

- [x] Cold Plains with Bishibosh
- [x] Waypoints of the town, the Cold Plains and the Stony Field
- [x] Stony Field, Dark Wood, Black Marsh and Tamoe Highland with their caves
- [x] Caves, the Burial Grounds and their crypts
- [x] The Tower, the Monastery, the Jail, the Cathedral and the Catacombs
- [x] The automap
- [ ] Waypoints of the other levels
- [x] The quests of the Den of Evil, Blood Raven and Cain
- [x] The quests of the Countess, the Smith and Andariel
- [ ] The remaining monsters of the act
- [x] Hirelings of the first act
- [x] Equipment of hirelings
- [x] Hirelings of the other acts, hired from Warriv until those acts exist
- [x] Andariel, and the journey to the east

**Done when** a new hero can play from the first step in the town to the death of Andariel.

## M5: Acts II to V

One act at a time, each with its town, areas, monsters, quests and boss.

- [x] Act II: Lut Gholein, the desert, the tombs, and Duriel
- [x] The Horadric Cube with its recipes
- [x] Act III: Kurast, the jungle, Mephisto
- [x] Act IV: the Pandemonium Fortress, Diablo
- [ ] Act V: Harrogath, Mount Arreat, Baal
- [x] The remaining skills of all seven classes

**Done when** the whole story can be played with every class.

## M6: The complete game

- [ ] Nightmare and Hell, with resistances and immunities
- [ ] Runewords, the recipes of the cube, charms and jewels
- [ ] Options menu, key bindings, and the videos between the acts
- [ ] Balance, and long play sessions without crashes
- [x] Ready-made builds for Windows, macOS and Linux

## Alongside the milestones

To be picked up when a milestone touches them.

- [ ] Sounds of hits, monsters, potions, portals and buttons
- [ ] Animated tiles
- [x] Darkness and light in caves
- [x] Shadows
- [x] Menu with "Save and exit" and "Return to game"
- [x] Skeletons, the clay golem, ravens and spirit wolves
- [ ] Rogues that look around instead of facing the same way
- [ ] Split `src/scenes/SceneGame.c` and `src/drawing/GamePanels.c`, best before M1 adds dialogs and panels
- [ ] Fix the undefined shift in `src/util/Crypto.c`
- [ ] Build regularly on Windows and Linux; recent work was only tested on macOS

## Known risks

- **Behavior is not in the game files.** Monsters, quests, skills and level generation are written from observation,
  so they will take most of the work and will differ from the original.
- **Skills are many.** There are 210 of them. Shared building blocks, such as missiles, auras and summons, have to
  come before single skills.
- **Saves change with every milestone.** Older heroes should keep loading, so each change of the format needs a test.

## Later

- [ ] Multiplayer, not designed yet

## Not planned

- Compatibility with original save files
