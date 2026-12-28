# Network protocol, version 1

How several copies of Abyss Engine play together in a local network. The protocol is our own and has nothing in common
with that of the original game. The code is in `src/common/Message.c` (numbers and texts), `Session.c` (messages and
players), `Network.c` (connections and search) and `src/util/Socket.c`.

## Versions

- `SESSION_VERSION` in `src/common/Session.h` is the version of the protocol. Only equal versions play together: the host
  refuses all others, and the list of games shows them as not playable.
- **Every change of a message or its meaning raises the version** and is written down here. `tests/SessionTest.c` keeps a
  checksum of the first messages and fails if the bytes change while the version does not.
- The worlds are not sent, every computer makes them from the same seed. A change of the generators needs a new version,
  too. `tests/WorldTest.c` keeps checksums of generated worlds, and runs on all three systems.
- Each player also tells the number of the build. Different builds with the same protocol may play, but get a warning.

| Version | Change |
|---------|--------|
| 1       | Players see each other: heroes, places, animations, life. Monsters, loot and quests are not shared yet |

## Roles

One player is the host, with number 0. The others, up to 7, are connected to the host only, who passes on what they say.
The host listens on TCP port 27512. Each player decides about the own hero, nobody else can change it: the host ignores
the number in messages of clients and uses the one that belongs to the connection.

If a client leaves, its number is free again. If the host leaves, everybody goes on alone in the same world.

## Numbers and texts

| Name     | Bytes                                                                             |
|----------|-----------------------------------------------------------------------------------|
| u8, u16, u32 | 1, 2 or 4 bytes without a sign, the lowest byte comes first                   |
| position | u32, a distance in subtiles times 256                                             |
| text     | u8 with the length, then so many bytes without a zero at the end                  |

## Messages

TCP delivers a stream of bytes. Each message in it starts with a u16, the number of bytes that follow (1 to 4096), then
comes a u8 with its type, then the content. A message that is too long, too short, unknown, or not allowed at that moment
closes the connection.

| Type | Name    | From          | Content                                                       |
|------|---------|---------------|---------------------------------------------------------------|
| 0    | HELLO   | client        | u32 magic `0x59424121`, u16 version, *hero*                   |
| 1    | WELCOME | host          | u8 number of the client, u32 seed of the world                |
| 2    | REFUSED | host          | u8 reason: 2 other version, 3 the game is full                |
| 3    | HERO    | both          | u8 number, u8 1 if the player has joined just now, *hero*     |
| 4    | POSE    | both          | u8 number, *pose*                                             |
| 5    | LEFT    | host          | u8 number                                                     |
| 6    | PING    | both          | nothing                                                       |

**hero**: text name (up to 15 characters), u32 build (0 if it was not published), u8 class (0 Amazon, 1 Assassin,
2 Necromancer, 3 Barbarian, 4 Paladin, 5 Sorceress, 6 Druid), u8 level, u8 shape (0 human, 1 wolf, 2 bear), text weapon
class (up to 3), 16 texts with the look of the body parts (up to 4 each), in the order of `enum BodyPart` in
`src/common/HeroLook.h`. The looks only consist of letters and digits, as they become parts of file names.

**pose**: u8 area (the order of `enum AreaId` in `src/scenes/SceneGame.c`), position x, position y, u8 animation (the
order of `CharacterMode` in `src/drawing/Character.h`), u8 1 if it is played once and 0 if it repeats, u8 a counter of
those that were played once, u16 direction (a full circle is 65536), u8 life in percent.

## Course of a connection

1. The client connects and sends HELLO. The version stays at the same place in all versions of the protocol, so that the
   host can always answer.
2. The host sends REFUSED and closes the connection, or WELCOME, followed by HERO and POSE of everybody who is there.
3. The others get the HERO of the new player, with the 1.
4. Both sides send a POSE 20 times per second, and HERO when something about the hero changes. The host passes both on.
5. Both send a PING every 2 seconds. Without any bytes for 30 seconds the connection counts as broken. Loading a level
   may take long, so this time is not short.
6. Whoever leaves closes the connection. The host tells the others with LEFT.

The receiver moves the image of a hero to a new place within about 100 milliseconds. If the distance is more than 12
subtiles, or the area is another one, the hero appears there at once.

## Search

Those who look for a game send a UDP packet to port 27512 of the whole local network and of the own computer, once per
second. It contains the u32 `0x3F425941`. Every host answers to the sender: u32 `0x21425941`, u16 version, u32 a random
number of the game (one computer may answer from several addresses), u8 number of players, text name of the hero of the
host. A game that does not answer for 3.5 seconds disappears from the list.

## Safety

The protocol is made for people who know each other in a home network. Nothing is encrypted, there are no passwords, and
whoever reaches the port can join. Do not open the port to the internet. All contents are checked, and wrong ones only
close the connection they came from.
