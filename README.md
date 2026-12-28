# Abyss Engine

Abyss Engine clean-room reimplementation of **Diablo 2**, written in C.
The goal is to recreate the original game engine, but on a portable platform that can also easily be modded and
extended.

This is **not** a reverse-engineering project, and no original code from the game is used. It will also not be
compaible with the original game's save files or multiplayer systems.

What works and what comes next is listed in the [roadmap](ROADMAP.md).

Before running the engine, make sure it is [configured](#configuration) properly.

You can hang out with the developers and other community members on `#AbyssEngine` at `irc.libera.chat`.
We no longer maintain a Discord presence. Any such servers are not affiliated with this project.

## Absolutely no piracy

This is an engine, not a game. There are no graphics, sounds, texts or other game files in this repository, and there
never will be. Do not ask where to download them, and do not post links to copies.

To play, you need your own copy of Diablo II **and** the expansion Lord of Destruction. If you still have the discs,
you are all set. If not, Blizzard still offers the classic games:

1. Look for *Diablo II* and *Diablo II: Lord of Destruction* in the [Battle.net shop](https://us.shop.battle.net/). These
   are the games from 2000 and 2001, not *Diablo II: Resurrected*, whose files do not work here. The expansion can only
   be bought by those who [own the first game](https://support.blizzard.com/en/article/285447). Old keys from a box can
   be redeemed on the account.
2. Log in to your [Battle.net account](https://account.battle.net/games) in a browser and find the classic games there.
   The keys and the installers are on the same page. The Battle.net app does not list these games.
3. Install both, and point the engine to the folder with the MPQ files, see [below](#quick-start-on-macos).

What is on sale differs between countries and may change. Please support the people who made this wonderful game.

Diablo and Blizzard Entertainment are trademarks of Blizzard Entertainment, Inc. This project is not affiliated with or
endorsed by them.

## Supported Platforms

* Windows 10+ (x64, Arm64)
* macOS (Arm64)
* Linux (x64, Arm64)

Other platforms may work, but are not officially supported.

## Downloads

Every change of the `main` branch is built for macOS (Arm64), Windows (x64) and Linux (x64). The newest build is on the
[releases page](https://github.com/rromenskyi/AbyssEngine/releases/latest).

1. Unpack the archive, and move the program to a folder that you may change, for example `Applications` on macOS.
2. Copy the `abyss.ini` beside it to the [right folder](#abyssini), and set `BasePath` to the folder with your MPQ files.
3. Start the program. Nobody has signed it, so there is a warning the first time:
   - **macOS**: close the warning, open *System Settings > Privacy & Security*, and click *Open Anyway*.
   - **Windows**: click *More info* and *Run anyway*.

### Updates

At every start a downloaded build asks GitHub for a newer one. If there is one, the main menu gets a button that
downloads it, compares its checksum, replaces the program and starts it again. Nothing is installed without that click.
Heroes and settings stay as they are. Set `CheckForUpdates = false` in the `[General]` section of `abyss.ini` to never
ask. Programs that you built yourself never look for updates.

The checksum comes from the same place as the program: it finds broken downloads, but the trust is in GitHub and the
owner of the repository.

## Quick start on macOS

You need [Homebrew](https://brew.sh), the Xcode command line tools (`xcode-select --install`) and the MPQ files of your
own copy of Diablo II with Lord of Destruction.

1. Install the tools and libraries:

   ```bash
   brew install cmake ninja clang-format sdl2 ffmpeg libarchive
   ```

2. Get the source and build it:

   ```bash
   git clone https://github.com/rromenskyi/AbyssEngine.git
   cd AbyssEngine
   cmake -S . -B build-ninja -G Ninja
   cmake --build build-ninja
   ```

3. Create the configuration file, only once:

   ```bash
   mkdir -p ~/Library/Application\ Support/abyss
   cp -n content/abyss.ini ~/Library/Application\ Support/abyss/
   open -e ~/Library/Application\ Support/abyss/abyss.ini
   ```

   Set `BasePath` to the folder with the MPQ files, for example `BasePath = /Users/you/Games/Diablo II/`.

4. Start the game, without the intro videos:

   ```bash
   open build-ninja/AbyssEngine.app --args --nointro
   ```

Texts and the cursor are much sharper with the fonts and images of [D2GL](https://github.com/bayaraa/d2gl). If you have
it, add its archive at the end of the list `[MPQs]` in `abyss.ini`. The path starts at `BasePath`, for example
`../Diablo II HD/d2gl.mpq`.

After changing the code, repeat `cmake --build build-ninja` and start the game again.

## Controls

| Input                | Action                                                        |
|----------------------|---------------------------------------------------------------|
| Left mouse button    | Walk, attack, pick up or drop an item, open the stash, talk, enter or leave the cave |
| `Shift` + left button | Stand still and attack towards the mouse, with a bow or without |
| Right mouse button   | Use the skill on the right, use or put on an item, or buy it from a trader. To sell something, carry it to the trader |
| `F1` - `F8`          | Select a skill. While choosing one, give the key to the skill below the mouse |
| `C` or `A`           | Character and attributes                                      |
| `W`                  | Swap to the other weapon and shield                           |
| `S`                  | Skill tree                                                    |
| `O`                  | Things of the hireling. A right click on her picture does the same |
| `Tab`                | Automap                                                       |
| `1` - `4`            | Drink a potion from the belt                                  |
| `I` or `B`           | Inventory                                                     |
| `Q`                  | Quests                                                        |
| `R`                  | Walk or run                                                   |
| `Alt`                | Show the names of all items on the ground while held, they can be clicked |
| `Space`              | Close all panels                                              |
| `Esc`                | Stop a speech, close a menu or panel, return to the town after death, or exit        |
| Left `Alt` + `Enter` | Full screen                                                   |

## Building

### Prerequisites

* CMake 3.20 or later and Ninja
* A C99 compliant compiler (GCC, Clang, MSVC)
* SDL2, zlib, libarchive and FFmpeg
* `clang-format` for local builds on macOS and Linux

On Debian and Ubuntu, install these packages: `build-essential cmake ninja-build clang-format libsdl2-dev zlib1g-dev
libarchive-dev libavcodec-dev libavformat-dev libavutil-dev libswscale-dev libswresample-dev`.

On Windows, the libraries are listed in `vcpkg.json`; open the folder in Visual Studio 2022 with vcpkg enabled.

### Compiling

```bash
cmake -S . -B build-ninja -G Ninja
cmake --build build-ninja
```

CLion and VSCode (with the CMake Tools extension) can open the project folder directly. For Xcode, generate a project
with `cmake -S . -B build-xcode -G Xcode`.

### Tests

The tests do not need the game files:

```bash
ctest --test-dir build-ninja --output-on-failure
```

### Running

Create the [configuration](#configuration) first.

- **macOS**: `open build-ninja/AbyssEngine.app`
- **Linux**: `./build-ninja/AbyssEngine`
- **Windows**: `AbyssEngine.exe` in the build directory

To see the log on macOS, run the binary inside of the app bundle:

```bash
./build-ninja/AbyssEngine.app/Contents/MacOS/AbyssEngine --nointro
```

### Command Line Options

- `--nointro`: skip the intro videos. The page about the project and its license is always shown

With `open`, options go after `--args`.

### Troubleshooting

- **`Could not find '...'`** in the log: `BasePath` is wrong, or an MPQ file listed in `abyss.ini` is missing.
- **`clang-format not found`** while configuring: install it, see above.
- **Libraries are not found after a Homebrew update**: delete the `build-ninja` folder and build again.

Heroes are stored in the `saves` folder next to `abyss.ini`.

## Configuration

### MPQ files

This engine requires the original Diablo 2+LOD MPQ files to run. These files are not included in the repository.
You can legally obtain them by purchasing a physical copy of the game, or from a digital distribution platform
such as battle.net.

There are a lot of pirated versions of the game available online, but we do not condone piracy, and most of them
are modded in a way that is not supported by the engine. Please don't waste developer resources by reporting issues
while using pirated versions of the game.

### abyss.ini

In order for Abyss Engine to run, it needs to load abyss.ini. A template of this file is located at
`/content/abyss.ini` in the source repo, and should be placed in the local settings folder for abyss
based on the platform:

- Windows: `%APPDATA%/abyss/abyss.ini`
- Linux: `~/.config/abyss/abyss.ini`
- MacOS: `~/Library/Application Support/abyss/abyss.ini`

Please make sure that you have copied the template file into that location, and updated it to match your system.

Set `Smoothing = false` in the `[Graphics]` section for sharp pixels when the window is larger than 800x600.

### Texture blur

`TextureBlur` in the `[Graphics]` section of `abyss.ini` sets how soft the map, the hero, the people and the monsters
look. Panels, items and text always stay sharp.

```ini
[Graphics]
TextureBlur = 0.75
```

- `0.0` is sharp, `1.0` is the softest.
- Without this line the game uses `0.75`. An `abyss.ini` from an older version does not have it, so add it yourself.
- Restart the game after changing it.

### Volume

`SfxVolume` in the `[Audio]` section sets the volume of sounds such as falling items, from `0.0` to `1.0`.
