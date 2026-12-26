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
- Intro videos and main menu
- Hero creation, hero list, saving and deleting heroes
- Data tables, map tiles (DT1) and map layouts (DS1)
- The Act I town, drawn from the user's own game files
- An animated hero (COF/DCC) that walks and runs around the town, with collision and pathfinding
- The people, animals and objects of the Act I town; they walk around and show their names, nothing more
- The Blood Moor around the town, generated from the seed of the hero, with a road to the Den of Evil
- The control panel, the inventory, the belt and the stash; heroes start with the items of their class, and items are saved
- Monsters in the Blood Moor, melee combat, experience, levels, healing potions, death and return to the town
- The Den of Evil, a cave of seven rooms generated from the seed of the hero; levels keep their state until the game is left
- Bows and crossbows shoot arrows and bolts that use up the quiver; Shift attacks without walking
- Loot: monsters leave items and gold by the treasure classes of the game files; heroes pick them up and drop items
- Sounds of shots and of items that fall and land on the ground, as named and set in the game files
- Trading with Akara, Gheed and Charsi, with the wares and prices of the game files
- Smooth scaling of the finished 800x600 picture (`Smoothing` in `abyss.ini`)
- Softened images of the map and the characters (`TextureBlur` in `abyss.ini`)
- Heroes show their armor, helmet, weapon and shield, and stand and fight as the weapon demands
- Using items with a right click: putting them on, healing potions, town portal scrolls and books

Not implemented: there is no way to the Cold Plains, and the Den of Evil has neither its quest nor its unique monster.
The rules that arrange the wilderness and the cave are our own, only the pieces come from the game files. Caves are not dark. Nobody can be talked to, traders open their shop at once. They do not repair or gamble, and
the level at which they offer better items is our own choice. The waypoint does nothing and animated tiles stand still. Items can be moved
around, equipped, dropped, picked up, bought and sold. Potions for mana, stamina, poison and cold, keys and identify
scrolls only say that there is no need for them, because what they are for does not exist yet. A town portal is gone when
the game is left. Damage and
defense of items count, their requirements do not. Gold can be collected and spent, but not
put into the stash. Found items are always plain, without magic properties, and what lies on the ground is
gone when the game is left. The amount of gold in a pile is our own approximation. Monsters come back with every new game and are never champions or uniques. Monsters
and thrown weapons only hit from close by. Fights are silent except for shots, as is everything but music and falling items. Death costs nothing, levels give no points to spend, and mana and stamina
are always full. The behavior of monsters, their numbers and the combat formulas in `src/common/Combat.c` are our own
approximations. The character, skill,
map, quest and menu buttons only say that they are not implemented.

The game files hold data only: places, paths, stats, images and texts. The behavior of NPCs and monsters is not in them
and has to be written from observation. The numbers of the things on a map are not explained by the files either; the
ones we know are listed in `src/drawing/Population.c`.

## Roadmap

A rough order, not a contract:

1. Load game data tables, map tiles (DT1) and map layouts (DS1) (done)
2. Render the Act I town with a camera (done, animated tiles are missing)
3. Animated characters (DCC/COF), walking, collision and pathfinding (done for the hero)
4. In-game UI: health and mana, inventory (done), character and skill panels
5. Monsters, combat, skills, experience and death (skills, thrown weapons and most sounds are missing)
6. Items, loot, vendors and the stash (magic items, repairs and gambling are missing)
7. NPCs, dialogs, quests, waypoints and generated levels (the Blood Moor and the Den of Evil are done)
8. All five acts, difficulty levels and complete hero saves

Update this section and "Current state" when a milestone lands.

## Hard rules

- **Clean room.** Never use, copy or paraphrase original, decompiled or leaked game code. Work from
  public file format documentation and observed behavior.
- **No game assets.** Never commit MPQ files or anything extracted from them, including sprites,
  sounds, videos, fonts and data tables. Assets are loaded at runtime from the user's own copy.
- **No local files.** Never commit build output, binaries, logs, screenshots of game assets, saves,
  a personal `abyss.ini`, absolute home paths or credentials.
- **English only** in code, comments, documentation, log messages and commit messages. Localized
  in-game text is the only exception.
- Compatibility with original save files and multiplayer is not a goal.

## Layout

| Path            | Contents                                                      |
|-----------------|---------------------------------------------------------------|
| `src/common`    | Configuration, file access, logging, hero saves, items and inventory, combat rules, treasure, shops, pathfinding, walking and flying, wilderness and cave generators, resource paths |
| `src/types`     | Game file formats: MPQ, DC6, DCC, COF, DT1, DS1, data tables, palettes, fonts |
| `src/util`      | Decompression, crypto, bit reader, mutex                      |
| `src/audio`     | Audio streams, the sound table and the mixer for short sounds                 |
| `src/drawing`   | Sprites, labels, buttons, text boxes, cursor, game panels, characters, level maps, their population, monsters, missiles and loot |
| `src/managers`  | Input, audio and video singletons                             |
| `src/scenes`    | Game screens and the scene manager                            |
| `tests`         | Unit tests run by CTest                                       |
| `content`       | Template `abyss.ini`                                          |

## Build and test

Dependencies: CMake 3.20+, Ninja, SDL2, zlib, libarchive, FFmpeg. Local builds on macOS and Linux also
need `clang-format`.

```bash
cmake -S . -B build-ninja -G Ninja
cmake --build build-ninja
ctest --test-dir build-ninja --output-on-failure
```

On macOS every local build runs `clang-format` on `src/`. Elsewhere, run
`cmake --build build-ninja --target clang-format` before committing.

Running the game requires the original MPQ files and a configured `abyss.ini`; see `README.md`.
Pass `--nointro` to skip the intro videos.

Run test programs that draw without a window (`SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`) and with a time limit.
Never block on a running game: start it in the background.

## Code conventions

- C99, 4 spaces, 120 columns. Formatting is defined by `.clang-format`.
- Name public functions `Module_Action`, for example `Button_Create`. Make everything else `static`.
- Pair each `X_Create` with an `X_Destroy(X **)` that frees the object and clears the pointer.
- Check allocations with `FAIL_IF_NULL`. Always put braces around `LOG_FATAL`: it expands to two statements.
- Add new source files to the `CMakeLists.txt` in their directory.
- Put resource paths in `src/common/ResourcePaths.h`, not inline.
- Treat file contents as untrusted: check sizes, offsets and counts before using them.
- Keep platform-specific code small and make sure all three supported platforms still have a branch.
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
