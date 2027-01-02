# Network protocol, version 11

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
| 2       | Shared monsters, allies and portals: ENTER, OWNER and EVENT, defense in *hero*, safe in *pose* |
| 3       | Shared items, chests and quests: the events 9 to 16, damage to attackers in *ally* |
| 4       | Writing and talking to each other: the events 17 and 18 |
| 5       | Broken connections come back: tickets and counters in HELLO, WELCOME and PING, AWAY and BYE |
| 6       | How well an item is made, whether it is ethereal and whose name it has in *item*, more stats for items |
| 7       | Areas have the ids of their levels in the table of the game |
| 8       | The Stony Field, the Black Marsh and the Tamoe Highland lead to more levels, so their maps are others. PROGRESS tells about all quests (4) |
| 9       | The levels and quests of the second act, the parts of the Horadric Staff in PROGRESS (5), and its portals (6). Areas up to 159 |
| 10      | Nests of crows among the monsters. The messages are the same |
| 11      | The levels and quests of the last three acts, the relics of Khalim (7) and the figurine (8) in PROGRESS, and the portal behind Mephisto |

## Roles

One player is the host, with number 0. The others, up to 7, are connected to the host only, who passes on what they say.
The host listens on TCP port 27512. Each player decides about the own hero, nobody else can change it: the host ignores
the number in messages of clients and uses the one that belongs to the connection.

If a client leaves, its number is free again. If the host leaves, everybody goes on alone in the same world.

## Coming back

Connections break, above all those of tablets, which stop programs that nobody sees. So everybody can come back:

- All messages after WELCOME are counted, in both directions. The sender keeps them until the other side has confirmed
  them. PING does so every 2 seconds, with the number of messages that have arrived. An older number than the last one
  means nothing.
- The client gets a ticket with WELCOME. When the connection breaks, it connects again every 1.5 seconds and sends HELLO
  with the ticket and the number of messages that it has got. The host answers with the same number of the player, the
  same ticket, and its own count. Then both send again what the other side has not got. So every message arrives once
  and in the right order, however often the connection breaks.
- Poses and voices are not sent while there is no connection. Everything else waits, up to 4 MiB.
- Whoever goes to the background says so with AWAY before, and again with 0 after coming back.
- The place of a player who is gone without BYE is kept for 60 seconds, after AWAY for 10 minutes. Meanwhile somebody
  else takes care of the area, and nobody can attack the hero. Whoever comes back sends ENTER again.
- While the host is away or cannot be reached, the games of the others stand still. They can also go on alone.
- A client with an unknown ticket gets REFUSED with 4.

## Monsters

All computers create the same monsters from the seed, so their number in the list is enough to name one. Each area is
controlled by one of the players who are there, its owner. Only the owner lets the monsters think, walk, attack and die.
All others there show what the owner tells, and send the owner what their hero and allies do to the monsters.

- The host decides about the owners. The first player in an area becomes its owner. When the owner leaves, the player
  with the lowest number who is still there takes over, and without anybody the area stands still.
- Whoever enters an area says so with ENTER, also when returning. The answer is all that the host remembers about the
  monsters there (CATCH_UP), then OWNER. Until OWNER arrives, nobody is known to control the area.
- The owner sends the records of all monsters that have changed 10 times per second, and all of them after taking over.
- The one who attacks rolls the dice and sends the certain damage. Only the owner decides that a monster is dead.
- Everybody within 60 subtiles of a monster that dies gets its experience. The owner lets the treasure fall, once.
- Whoever is attacked decides about the own life. The owner sends the damage, or the arrow and lets it fly there.
- Whoever takes over begins the attacks of the monsters again, and carries out own blows that were not sent yet.
- Whoever leaves the game sends the last changes first, and closes the connection when the host has read them.
- Two players can use the same corpse if they do it at the same moment.
- Allies like skeletons and hirelings are controlled by their player, who sends the list of them 10 times per second.
  Whoever is not in the list is gone. Monsters attack the allies of all players, and their player gets the damage as a
  WOUND.

## Items and chests

What only one player can have is decided by the host, for all areas, and remembered until the end of the game.

- Whoever drops something sends DROP with the place. The host gives it an id and tells everybody in the area with ITEMS,
  also the one who dropped it, so nothing appears before that.
- Whoever wants something sends TAKE. The first one gets the item with GIVEN, and everybody sees it disappear with GONE.
  Those who were too late only get GONE. What does not fit into the inventory is dropped again.
- OPEN and OPENED do the same for chests, bodies and hiding places. The one named in OPENED lets the treasure fall.
- Whoever enters an area gets everything that lies there and the chests that are open, before OWNER. Old ones make no
  noise and do not fall.
- Whoever leaves the game waits a moment for an item that was asked for.
- At most 512 things lie in an area, then the oldest one disappears.

## Quests

The quests belong to the heroes and are saved with them, but the company advances together: PROGRESS tells everybody what
was achieved, wherever they are, and whoever was not that far goes on from there. Rewards are given to each hero by the
people in the town. Those who join later only have what they achieved before.
The portals that quests open are there for everybody: whoever knows one tells the others every 2 seconds.

## Voices

A microphone is only open while the player holds the key. The host passes voices on like everything else. If more than
32768 bytes wait for a connection, voices for it are left out until it is faster again. The receiver waits for 120
milliseconds of a voice before it plays it, because the network does not deliver evenly.

## Portals

Each player can have one town portal, and everybody can use all of them. Whoever makes one tells everybody at once and
then every 2 seconds, so that those who come later learn about it. It closes when the player who made it comes back
through it, makes another one, or leaves the game.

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
| 0    | HELLO   | client        | u32 magic `0x59424121`, u16 version, u32 ticket (0 for new players), u32 number of messages that have arrived, *hero* |
| 1    | WELCOME | host          | u8 number of the client, u32 seed of the world, u8 difficulty (0 normal, 1 nightmare, 2 hell), u32 ticket, u32 number of messages that have arrived |
| 2    | REFUSED | host          | u8 reason: 2 other version, 3 the game is full, 4 unknown ticket |
| 3    | HERO    | both          | u8 number, u8 1 if the player has joined just now, *hero*     |
| 4    | POSE    | both          | u8 number, *pose*                                             |
| 5    | LEFT    | host          | u8 number                                                     |
| 6    | PING    | both          | u32 number of messages that have arrived                      |
| 7    | ENTER   | client        | u8 number, u8 area                                            |
| 8    | OWNER   | host          | u8 area, u8 number of the owner, 255 for nobody               |
| 9    | EVENT   | both          | u8 number of the sender, u8 kind, u8 target, content          |
| 10   | AWAY    | both          | u8 number, u8 1 if the player is away, 0 after coming back    |
| 11   | BYE     | both          | nothing. The sender leaves for good                           |

**hero**: text name (up to 15 characters), u32 build (0 if it was not published), u8 class (0 Amazon, 1 Assassin,
2 Necromancer, 3 Barbarian, 4 Paladin, 5 Sorceress, 6 Druid), u8 level, u8 shape (0 human, 1 wolf, 2 bear), text weapon
class (up to 3), 16 texts with the look of the body parts (up to 4 each), in the order of `enum BodyPart` in
`src/common/HeroLook.h`. The looks only consist of letters and digits, as they become parts of file names. Then what matters when the hero is attacked: u32 defense, u8 block, u8 dodge, u8 dodge of
missiles (all three in percent), u16 damage to attackers, u16 the same in percent of their damage.

**pose**: u8 area (the id of the level in the table of the game; the town of the first act belongs to level 2), position x, position y, u8 animation (the
order of `CharacterMode` in `src/drawing/Character.h`), u8 1 if it is played once and 0 if it repeats, u8 a counter of
those that were played once, u16 direction (a full circle is 65536), u8 life in percent, u8 1 if the hero cannot be
attacked.

### Events

The host passes events on. The target is an area, or a player for HURT. The content of most kinds is a list that goes on
until the end of the message.

| Kind | Name     | Goes to              | Content                                                        |
|------|----------|----------------------|----------------------------------------------------------------|
| 0    | MONSTERS | everybody in the area | list of *records*, only from the owner                        |
| 1    | CATCH_UP | who has just come    | the same, only from the host. Deaths in it are old             |
| 2    | ORDERS   | the owner, even if that is the sender by now | list of *orders*                                               |
| 3    | HURT     | a player             | u8 area where it happened, u16 damage. Ignored in another area |
| 4    | SHOTS    | everybody in the area | list of position x, y, u16 direction, u16 damage, u16 number in the table of missiles (0 is the fire of shamans), only from the owner |
| 5    | MISSILES | everybody in the area | list of u8 kind (`MissileKind`), position x, y, u16 direction, position range, u32 milliseconds. They only look like missiles |
| 6    | ALLIES   | everybody in the area | list of *allies*, all that the sender has there               |
| 7    | WOUND    | a player             | u8 area, u16 number of the ally, u16 damage                    |
| 8    | PORTAL   | everybody            | u8 1 if it is open, u8 area outside, then the ends in the town and outside: u16 x, u16 y in subtiles |
| 9    | PROGRESS | everybody            | u8 quest (0 Den of Evil, 1 Blood Raven, 2 Cain, 3 a Cairn Stone, 4 any other quest is done, 5 parts of the Horadric Staff, 6 a portal of a quest is open, 7 relics of Khalim, 8 the figurine of jade was found, 9 Anya is free), u8 stage: of `CainQuest`, the number of the quest in `QuestId`, how many stones, the sum of `StaffQuest`, the portal (0 Tristram, 1 Canyon of the Magi, 2 Duriel, 3 hell, 4 the stairs in Travincal, 5 to 9 the seals of Diablo, 10 to 12 the cages in the highlands, 13 the portal to Harrogath, 14 that to the temple of Nihlathak, 15 the altar of the Ancients, 16 the keep behind them, 17 the portal of Baal, 18 the one of Tyrael, 19 that to the cows), the sum of `KhalimQuest`, or zero |
| 10   | DROP     | the host             | list of *items* with id 0                                      |
| 11   | ITEMS    | everybody in the area | u8 1 if they lie there for a while, list of *items*           |
| 12   | TAKE     | the host             | u32 id                                                         |
| 13   | GIVEN    | the one who asked    | *item*                                                         |
| 14   | GONE     | everybody in the area | u32 id                                                        |
| 15   | OPEN     | the host             | u16 index of the chest in the population of the area           |
| 16   | OPENED   | everybody in the area | u8 1 if it is open for a while, u8 number of the player, u16 index |
| 17   | CHAT     | everybody            | text of up to 70 printable ASCII characters                    |
| 18   | VOICE    | everybody            | 640 samples of 40 milliseconds, one byte each (mu-law, 16000 per second) |

The host closes the connection of clients that send kinds 1, 11, 13, 14 or 16. The target of DROP, ITEMS, TAKE, GIVEN,
GONE, OPEN and OPENED is the area.

**item**: u32 id, u16 x and u16 y in subtiles, text code in the item tables, u32 quantity, u8 quality (`ItemQuality`),
u8 1 if it is not identified, u8 grade (`ItemGrade`), u8 1 if it is ethereal, text name of the hero on it, text title,
u32 origin (with a sign), u8 required level, u32 wear, u8 sockets, u8 gems in them, a text with the code of each gem,
u16 skill with charges, u8 its level, u16 charges, u16 most charges, u8 number of properties, for each of them u16
stat (`ItemStat`), u32 value and u32 parameter (both with a sign).
Items with values that a saved hero could not have are refused.

**ally**: u16 number of its own, u16 row in the table of monsters, u8 variant of the images, position x, position y, u8
animation, u8 flags (1 played once, 2 looks like its hero, 4 monsters ignore it, 8 dying, 16 wears something), u8
counter of animations that were played once, u16 direction, u8 life in percent, u8 level, u32 defense, u16 damage to attackers, u16 the same in percent. With flag 16 the
16 texts of its look follow, as in *hero*.

**record**: u16 number of the monster, position x, position y, u8 state (`MonsterState` in `src/drawing/Monsters.c`), u8
animation, u8 flags (1 played once, 2 the corpse is gone, 4 it was raised, 8 it came out of a grave, 16 slow), u8 counter of animations that were played once, u16 direction, u16 life (65535 is all), u8 curse, u16 its
percent, u8 aura, u16 its percent, u32 damage that the poison still does times 256, u16 milliseconds of it.

**order**: u8 type (0 blow, 1 curse, 2 aura, 3 scare, 4 drain, 5 the corpse is used), u16 number of the monster, position
x, position y (the center of the circle, or where the blow comes from), position radius, u8 curse, u16 percent, u32
milliseconds, damage and poison (both like positions), u32 time of the poison, u32 time it is slow, u32 time it cannot
move, position how far it is thrown back, u32 time it changes sides. What a type does not need is zero.

## Course of a connection

1. The client connects and sends HELLO. The version stays at the same place in all versions of the protocol, so that the
   host can always answer.
2. The host sends REFUSED and closes the connection, or WELCOME, followed by HERO and POSE of everybody who is there.
3. The others get the HERO of the new player, with the 1.
4. Both sides send a POSE 20 times per second, and HERO when something about the hero changes. The host passes both on.
5. Both send a PING every 2 seconds. Without any bytes for 30 seconds the connection counts as broken, after AWAY only after 10 minutes. Loading a level
   may take long, so this time is not short.
6. Whoever leaves sends BYE and closes the connection. The host tells the others with LEFT.

The receiver moves the image of a hero to a new place within about 100 milliseconds. If the distance is more than 12
subtiles, or the area is another one, the hero appears there at once.

## Search

Those who look for a game send a UDP packet to port 27512 of the whole local network and of the own computer, once per
second. Every third time they also ask each address that only differs from the own one in the last number, because iPads
are not allowed to use the other way. The question contains the u32 `0x3F425941`. Every host answers to the sender: u32 `0x21425941`, u16 version, u32 a random
number of the game (one computer may answer from several addresses), u8 number of players, text name of the hero of the
host. A game that does not answer for 7.5 seconds disappears from the list.

## Safety

The protocol is made for people who know each other in a home network. Nothing is encrypted, there are no passwords, and
whoever reaches the port can join. Do not open the port to the internet. All contents are checked, and wrong ones only
close the connection they came from.
