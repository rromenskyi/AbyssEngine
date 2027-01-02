# AGENTS.md

Instructions for coding agents and humans working in this repository.

## Goal

Deliver a complete, working game: Diablo II + Lord of Destruction, playable from the main menu
through all five acts, on a portable clean-room engine written in C99.

The original engine is closed and tied to old platforms. We want one that builds natively on
Windows, macOS and Linux, and that is easy to read, fix and mod. Menus and tech demos are steps on
the way, not the goal. When choosing what to do next, prefer the work that brings a playable game closer.

## Current state

Working:

- MPQ reading, DC6 sprites, palettes, fonts, audio and video playback
- Several players in the local network fight the same monsters in the same world, and share allies, town portals, items, chests and the progress in quests (`src/common/Session.c`, `docs/PROTOCOL.md`)
- Players whose connection breaks come back to the game, and nothing gets lost (`Session_Return`)
- Those players write (Enter) and talk (V) to each other (`ChatPanel.c`, `src/audio/Voice.c`)
- A version for iPads (`src/common/Touch.c`, `src/ios`, `extra/ios`) with buttons for fights (`Game__UpdateButtons`) and
  buttons for what can be done with an item (`GamePanels__ListCard`). It is tried on a Mac with `--touch`
- A first start that asks for the folder of the game and writes `abyss.ini` (`src/common/FirstStart.c`)
- Builds of `main` for three systems on GitHub, which update themselves from the main menu (`src/common/Updater.c`)
- A page about the project and its license at every start, the intro videos and the main menu
- Hero creation, hero list, saving and deleting heroes
- Levels of the wilderness continue each other: `LevelMap_Join` puts the next map behind a pass, and the hero changes to it
  while running. Towns, the Monastery and everything inside still begin at their entrance
- Monsters surround their target (`src/common/Tactics.c`), tell friends nearby about it, step back if they shoot, and
  sometimes run to others when they are badly hurt
- The third act: the docks of Kurast with its people, the jungle and the city (`src/common/Jungle.c`), all caves, sewers,
  temples and the Durance, and its six quests. The relics of Khalim and the Golden Bird have stages of their own
- The fourth act: the Pandemonium Fortress with its people, the plains (`src/common/Mesa.c`), the river of flame and the
  sanctuary, with the quests of Izual, the Hellforge and Diablo. He wakes up when all five seals are open, and a seal
  opens once its guard is dead
- The fifth act: Harrogath with its people, the battlefield and the mountain (`src/common/Mountain.c`), the ice caves, the
  halls of Nihlathak, the gates to hell and the Worldstone Keep, with all six quests. The Ancients wake up when somebody
  touches their altar, and Baal sends five waves of servants before he leaves for the Worldstone
- Three difficulties. Each one has its own quests and waypoints in the hero, and opens after Baal died in the one before.
  In a network game everybody plays at the difficulty of the host
- The Horadric Cube with the recipes of the game files (`src/common/Cube.c`), also the portal to the cows
- Roofs disappear while the hero is below them, and the map names the ways to other levels that were seen
- Wide windows show more of the world on both sides. Everything else counts from 0 to 800, see `src/drawing/Screen.h`
- Heroes that are the same on all devices of a player in the local network, see [docs/SYNC.md](docs/SYNC.md)
- Data tables, map tiles (DT1) and map layouts (DS1)
- The Act I town, drawn from the user's own game files
- An animated hero (COF/DCC) that walks and runs around the town, with collision and pathfinding
- The people, animals and objects of the Act I town; they walk around and show their names, nothing more
- The Blood Moor around the town, generated from the seed of the hero, with a road to the Den of Evil
- The Cold Plains behind a pass in the border of the Blood Moor, with their own monsters and the camp of Bishibosh
- Monsters with weapons and several looks of each kind
- Skeletons, clay golems, ravens and spirit wolves that fight for the hero, follow through portals and levels, and are
  attacked by monsters (`Monsters.c` keeps them apart from the monsters)
- All of the wilderness from the Cold Plains to the Tamoe Highland with its caves, their second levels and the
  Underground Passage. Special tiles and the table of levels tell where entrances and stairs lead
- Archers and quill rats that shoot at the hero and the allies
- The search for Cain: the tree of Inifuss, the Cairn Stones, Tristram with Griswold, and Cain in the town, who
  identifies items
- The Burial Grounds beside the Cold Plains with the Crypt and the Mausoleum, Blood Raven, who calls the dead out of
  their graves, and the quest of Kashya
- Rogues who follow the hero for gold, or as the reward for Blood Raven. They shoot, learn, are saved with the hero and
  come back from the dead. They use bows, armor and helmets from the hero, and healing potions
  (`src/common/Hirelings.c`; on the map they are allies like those of skills)
- Guards of Act II with an aura for the hero, Iron Wolves of Act III and barbarians of Act V. Until those acts exist,
  Warriv finds them for heroes who have reached the first level of each kind
- All quests of the first two acts. `src/common/Quests.c` describes them in one table, only the search for Cain and the
  Horadric Staff have steps of their own. `src/common/Regions.c` tells which monster of a level ends a quest
- The Tower below the Black Marsh and the Monastery behind the Tamoe Highland down to Andariel, joined at their edges
- The second act with all six quests, from the town where Warriv takes heroes after Andariel to Duriel. The desert is
  generated by `src/common/Desert.c`. The parts of the Horadric Staff are not items, the hero just has them
- Waypoints with the lists of all acts, saved with the hero
- Potions, javelins, knives and axes that are thrown and used up
- Loose rocks and hidden stashes with small treasures, and bodies with better ones than chests. Flies buzz around them
- A list of the keys on H (`HelpPanel.c`, new keys belong there)
- Voices of monsters and allies when they attack, are hit and die
- Shadows of everybody who stands, and a menu on Esc that stops the game
- The control panel, the inventory, the belt and the stash; heroes start with the items of their class, and items are saved
- Monsters in the Blood Moor, melee combat, experience, levels, healing potions, death and return to the town
- The Den of Evil, a cave of seven rooms generated from the seed of the hero; levels keep their state until the game is left
- Bows and crossbows shoot arrows and bolts that use up the quiver; Shift attacks without walking
- Loot: monsters leave items and gold by the treasure classes of the game files; heroes pick them up and drop items
- Sounds of shots and of items that fall and land on the ground, as named and set in the game files
- Talking to Akara, Kashya, Charsi, Gheed and Warriv, with the texts and voices of the game files
- The Den of Evil quest from Akara to its reward, with Corpsefire, the list of quests and saved progress
- Chests in the wilderness, chosen by the tables of the game files and placed by the seed of the hero, with loot by
  their treasure classes
- Skills of all seven classes: the skill tree, a skill point for each level, a skill for each mouse button, function keys
  and mana. The table in `src/common/Skills.c` lists the skills that work, and `src/common/SkillText.c` tells the player
  what the current and the next level do
- The automap over the picture of the game, put together from the table and the images of the game files
- The character panel, with five points for the attributes at each new level
- A second weapon and shield to swap with
- Magic and rare items with the affixes of the game files, which count in fights, and identifying them
- Charms that work in the backpack, and the different images of charms, rings, amulets and jewels
- Unique items and sets with their bonuses, sockets for gems, runes and jewels, and runewords
- Requirements of items, durability, and repairs by Charsi
- Low, superior and ethereal items (`ItemMagic_GetForm` tells what is left of the numbers of the kind), and the name of
  the hero on an item, which Charsi writes for gold
- Crushing blows, open wounds, poison, fear, blindness, absorbed fire and skills that start by themselves on items
- Gold in the stash, as much as the level allows
- Items that add to skills, or that have charges of a skill of any class
- Darkness in the cave, with light around the hero, fires, portals and missiles
- Trading with Akara, Gheed and Charsi, with the wares and prices of the game files, and gambling with Gheed
- Smooth scaling of the finished 800x600 picture and sharpening (`Smoothing` and `Sharpness` in `abyss.ini`)
- Texts and the cursor with all pixels of the window, if the user has an archive with outline fonts. `Screen.c` keeps
  the order of everything that is drawn
- Fallen shamans that shoot fire and raise the dead
- A picture with twice the pixels each way, and images that are enlarged along their lines when they are seen for the first
  time (`src/util/Enlarge.c`, `Detail.c`, `FineTextures` in `abyss.ini`). Tiles are released when the hero leaves the map
- Softened images of the map and the characters without them (`TextureBlur`)
- Heroes show their armor, helmet, weapon and shield, and stand and fight as the weapon demands
- Using items with a right click: putting them on, healing and mana potions, town portal scrolls and books

Not implemented: The quests and the wilderness of the later acts. Andariel only fights with her claws. Hirelings never
use Inner Sight, show heavy armor and long bows only when they move (the images of those who stand are the same), get
nothing from sets, resistances and stolen life, and do not wear their things out. The men are silent, and Jab is one
hard blow of a guard. Their prices, how fast they learn, their auras and the damage of their arrows, spells and hard
blows are our own choice. So is everything about Blood Raven that is not in the tables: how she moves, how often she
calls the dead and how much life she has. The special chests of the Mausoleum are missing. Corpsefire has none of his
special abilities, and how much stronger he is than others is our own approximation. If the game is left before the
cave is cleared, all of its monsters come back. The rules that arrange the wilderness and the cave are our own, only
the pieces come from the game files. The level at which they offer better items is our own
choice, and so are the prices and the luck of gambling. Animated tiles stand still. Items can be moved around,
equipped, dropped, picked up, bought and sold. Potions against poison and cold can be drunk but do nothing, and keys only say that
there is no need for them, because what they are for does not exist yet. A town portal is gone when the game is left. Affixes
with an effect that does not exist yet are never used, and unique items tell how many of their properties do not work,
like shorter poison, magic arrows and everything about stamina; the ones that work are in
`src/common/ItemProperties.c`. How often items are magic, rare, unique, part of a set or have sockets is our own
choice, and so are the wear of items, the cost of repairs and the size of lights. Items with charges cannot be
recharged. How often items are low, superior or ethereal, what a crushing blow takes, how much open wounds bleed and
the price of a name are our own choice, and items only start skills that shoot, hit an area or curse. Shops neither
sell magic items, except for gambling, nor take them back into stock. What lies on the ground is gone when the game is
left. The amount of gold in a pile is our own approximation, and so is how often shots of monsters hit. The number and the places of chests are our own choice as
well; they may stand on the road, are never locked or trapped, open without a sound, and are full again in every new
game. The other things that the object groups of a level ask for, like wells and shrines, are missing. Monsters come
back with every new game and are never champions or random uniques. How many followers shamans have, how often they
cast and that raised monsters leave nothing is our own choice, as is the number of monsters for the density in the
tables. Catapults only throw spikes, and the last video is only shown to those who play alone. Steps and the pain of the hero are silent. Death costs nothing. How fast stamina is used up and comes back is our own choice. Only fire is ever
used against heroes, so other resistances have no effect. All skills can be learned, but some are simpler than the
original: Cleansing has nothing to do, Telekinesis does not pick anything up, an Iron Golem is not made of an item,
Cold Mastery adds damage instead of lowering resistances, the walls of bone only distract monsters, and nobody needs
two weapons for two blows. Auras, buffs and curses are silent, are not shown on the hero, and only help the hero.
Numbers that the tables do not have are named at the top of `src/common/Skills.c`. The angles between missiles, the
radius of rings, the speed at which mana comes back and what mana potions give are our own choice. What the automap
has shown is forgotten when the game is left. The behavior of monsters, their numbers and the combat formulas in
`src/common/Combat.c` are our own approximations. The message button only says that it is not implemented.

The game files hold data only: places, paths, stats, images and texts. The behavior of NPCs and monsters is not in them
and has to be written from observation. The numbers of the things on a map are not explained by the files either; the
ones we know are listed in `src/drawing/Population.c`.

## Roadmap

The milestones and their order are in [ROADMAP.md](ROADMAP.md). When something lands, tick it off there and update
"Current state" above.

## Hard rules

- **Clean room.** Never use, copy or paraphrase original, decompiled or leaked game code. Work from
  public file format documentation and observed behavior.
- **No game assets.** Never commit MPQ files or anything extracted from them, including sprites,
  sounds, videos, fonts and data tables. Assets are loaded at runtime from the user's own copy.
- **No local files.** Never commit build output, binaries, logs, screenshots of game assets, saves,
  a personal `abyss.ini`, absolute home paths or credentials.
- **English only** in code, comments, documentation, log messages and commit messages. Localized
  in-game text is the only exception.
- Compatibility with original save files is not a goal. Multiplayer has its own protocol.

## Layout

| Path            | Contents                                                      |
|-----------------|---------------------------------------------------------------|
| `src/common`    | Configuration, file access, logging, hero saves, items and inventory, combat rules, treasure, chests, magic items, skills, the rules of the automap, shops, conversations and texts, pathfinding, walking and flying, wilderness and cave generators, resource paths |
| `src/types`     | Game file formats: MPQ, DC6, DCC, COF, DT1, DS1, data and string tables, palettes, fonts |
| `src/util`      | Decompression, crypto, bit reader, mutex                      |
| `src/audio`     | Audio streams, the sound table and the mixer for short sounds                 |
| `src/drawing`   | Sprites, labels, buttons, text boxes, cursor, game panels, characters, level maps, their population, monsters, missiles and loot, dialogs and the list of quests |
| `src/managers`  | Input, audio and video singletons                             |
| `src/scenes`    | Game screens and the scene manager                            |
| `docs`          | The network protocol. It has to be kept up to date                 |
| `external`      | Code of others: the font rasterizer `stb_truetype.h`, in the public domain |
| `tests`         | Unit tests run by CTest                                       |
| `content`       | Template `abyss.ini`                                          |

## Build and test

Dependencies: CMake 3.20+, Ninja, SDL 3.4+, zlib, libarchive, FFmpeg. Local builds on macOS and Linux also
need `clang-format`.

```bash
cmake -S . -B build-ninja -G Ninja
cmake --build build-ninja
ctest --test-dir build-ninja --output-on-failure
```

On macOS every local build runs `clang-format` on `src/`. Elsewhere, run
`cmake --build build-ninja --target clang-format` before committing.

Running the game requires the original MPQ files and a configured `abyss.ini`; see `README.md`.
Pass `--nointro` to skip the intro videos, or `--testmode` to start in the town at once with the first hero.
With `--testmode --host` and `--testmode --join 127.0.0.1` two copies play together on one computer; give each its own
`HOME`, so that they have different heroes.

Run test programs that draw without a window (`SDL_VIDEO_DRIVER=dummy`, `SDL_AUDIO_DRIVER=dummy`) and with a time limit.
Never block on a running game: start it in the background.

Each push to `main` that changes more than Markdown files becomes a release after the tests pass on all three systems
(`.github/workflows/ci.yml`), and running games offer it to their users. To try an update without publishing it, build
with `-DABYSS_BUILD_NUMBER=1` and define `ABYSS_UPDATE_URL` and `ABYSS_UPDATE_PROTOCOL` for a local web server.

## Code conventions

- C99, 4 spaces, 120 columns. Formatting is defined by `.clang-format`.
- Name public functions `Module_Action`, for example `Button_Create`. Make everything else `static`.
- Pair each `X_Create` with an `X_Destroy(X **)` that frees the object and clears the pointer.
- Check allocations with `FAIL_IF_NULL`. Always put braces around `LOG_FATAL`: it expands to two statements.
- Add new source files to the `CMakeLists.txt` in their directory.
- Put resource paths in `src/common/ResourcePaths.h`, not inline.
- Treat file contents as untrusted: check sizes, offsets and counts before using them.
- Keep platform-specific code small and make sure all three supported platforms still have a branch.
- Most functions of SDL return `true` when they worked. `Draw.h` draws rectangles of whole pixels.
- Never send the bytes of a struct to another computer. Every change of a message or of the world generators raises
  `SESSION_VERSION` and is described in `docs/PROTOCOL.md`. Whatever a saved hero gets that an older version would
  lose, like another quest, raises `HERO_SAVE_FORMAT`.
- Do not add compiler warnings or new dependencies without a good reason.

### Scenes

A scene implements `_Create`, `_Render`, `_Update` and `_Free`, and is registered with
`DEFINE_SCENE_CALLBACKS`. Switch scenes with `Scene_Set(SCENE_REF(Name))`. The switch happens on the
next update, and queuing a second scene before then is fatal, so return right after calling it.

## Definition of done

1. The project builds without new warnings and all tests pass.
2. Logic that does not need SDL or game assets has a unit test in `tests`.
3. Visible changes were checked in the running game. If that was not possible, say so.
4. Memory-sensitive changes were run with AddressSanitizer and UndefinedBehaviorSanitizer.
5. Unfinished features say so in the UI or log instead of failing silently.

## Commits

- Keep each commit to one topic, with a short imperative subject line.
- Review `git status` and the staged diff before committing. Stage files by name.
- Report known problems honestly, including the ones you did not fix.
- Push only when the repository owner asks. Never force-push `main`.
