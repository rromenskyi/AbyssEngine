# The same heroes on all devices, version 1

How the devices of one player keep their heroes the same in a local network, without any server. It is independent of
the games that are played together (see [PROTOCOL.md](PROTOCOL.md)). The rules for copies are in
`src/common/HeroStamp.c` and `HeroVault.c`, the messages in `SyncPeer.c`, and the search in `HeroSync.c`.

`SYNC_VERSION` in `src/common/SyncPeer.h` is the version of the messages, `HERO_SAVE_FORMAT` in `HeroSave.h` that of the
heroes. Devices exchange heroes only if both are equal. **Whatever a hero gets that an older version would lose, like
another quest, raises the format.** `tests/SyncTest.c` reminds of it.

## Which copy is newer

Clocks may be wrong, so they only matter for what the player reads. A shared hero has an id and a *stamp*: for each
device, how often it has saved the hero. A copy is newer if no number in it is smaller and at least one is bigger. If
both have bigger ones, somebody played on two devices, and the copies are split.

- A newer copy replaces the older one.
- Of split copies all are kept, those from elsewhere in the folder `other`. Before the hero is played again, the player
  chooses. The stamp of the chosen one becomes that of both together, so it is newer than both for all devices.
- While a hero is in a game, no other device can start it, as long as they are connected. Nothing arrives during games.
- If two devices start the same hero within the same moment, both may play. That ends in split copies.
- A deleted hero remains in the folder `deleted` with its stamp, on all devices as it was at the end, so that no other device brings it back. The page with
  the devices can restore it. If it was played on another device after that, it lives.
- If a hero was deleted on several devices with different progress, all of them keep the one that got further.
- Two different heroes with the same name are never mixed: the one from elsewhere does not come.

Nothing gets lost: the copy that was not chosen is in the folder `lost`, and an older copy of each hero in `previous`.
All of them are usual files that can be copied back into the folder of the heroes.

## Search

UDP and TCP port 27513, and only after the player has opened the page with the devices for the first time. Questions and
answers have the same content: u32 kind (`0x3F534241` or `0x21534241`), u32 number of the device, u32 random number of
the running program, u32 that depends on the key of the player (0 without one), u8 1 while the page with the code is
open. Whoever gets an answer of an own device connects to it. If both do, the connection that was opened by the device
with the smaller number remains.

## Messages

The frame is that of PROTOCOL.md: u16 size, u8 type, content. From type 3 on, the last 16 bytes are a signature: the
beginning of HMAC-SHA-256 with the key of the connection, over u8 1 if the caller sends it, u32 number of the signed
message in this direction, and the message itself. A wrong one closes the connection.

| Type | Name    | Content                                                                                  |
|------|---------|------------------------------------------------------------------------------------------|
| 0    | HELLO   | u32 magic `0x59534241`, u16 version, u16 format, u32 device, u8 1 with a code, 16 random bytes, text name |
| 1    | PROOF   | 32 bytes, a signature with the key or the code                                           |
| 2    | REFUSED | nothing                                                                                  |
| 3    | KEY     | u8 1 if there is one, 32 bytes                                                           |
| 4    | HERO    | u64 id, u8 1 if it is deleted, u8 number of devices in the stamp, for each of them u32 device and u32 saves. Without any the sender has the hero only for itself |
| 5    | PLAYING | u64 id of the hero in the game, or 0                                                     |
| 6    | GET     | u64 id                                                                                   |
| 7    | BEGIN   | u64 id, u8 1 if it is deleted, u32 size of the text, 0 if it is not there                                 |
| 8    | PART    | the next bytes of the text                                                               |
| 9    | PING    | nothing, every 3 seconds                                                                 |

1. The caller sends HELLO, the other one answers with its own.
2. The caller sends PROOF first, then the other one. It signs the random bytes and the numbers of both devices, so it is
   worth nothing for another connection.
3. Devices that know each other use their common key. A new one uses the code of six digits that the other one shows.
   Then both send KEY, hidden by a signature with the code. The one that shows the code decides: its own key, or that of
   the caller, or a new one. All other connections end, as the key may have changed. Each code is for one device, and there is another one after five wrong tries.
4. Both send HERO for all shared heroes, and again after each change. Whoever needs one asks with GET.

A hero is the text of its file. The receiver reads it like any other file and writes what it has understood, and only
after everything has arrived.

## Safety

Only devices with the key can read or change anything. The heroes themselves are not encrypted. Six digits are enough
against somebody who tries them, but not against somebody who listens or interferes in the network during the minute in
which two devices get to know each other, so do that at home. The key is in `devices.txt` next to the settings. A file
with it must not be given to others.
