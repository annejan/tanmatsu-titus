# Notes

## The human's answers

- Go ahead with the port. Players buy the game on GOG; the README says so.
- The owner has the GOG release. No other game data is used.
- The badge is shared: wait for the coordinator's turn. Installs go over
  badgelink only.

## Decisions

| What | Choice | Why |
|---|---|---|
| Engine | OpenTitusCEnhanced (e7f4e8a), an unchanged submodule | below |
| SDL | none: `shim/` and `port/tt_sdl.c`, `tt_surface.c`, `tt_window.c` | the engine uses a small part of SDL 2 |
| Music | taken from the player's own `FOX.COM` or `Moktar.exe` (`port/tt_music.c`) | OpenTitus wants a cut-out `music.bin`, which is game data |
| AdLib | DOSBox's emulator with `float` (`opl2/`) | the P4 has no `double` in hardware; the engine's Nuked OPL3 costs much more |
| Picture | 320x200 as 4:3 (default), square pixels, or exactly two times; F5 | `settings.txt` keeps the choice |
| Two games | a question at the start when both are there; `game.txt` with a number answers it | tests without hands |
| Memory | engine `.bss` in PSRAM, the port's own in internal RAM | `linker.lf` |
| Saves | the last level reached, `saves/titus` and `saves/moktar` | the game itself has level codes only |

### The engine

| Repository | State | Result |
|---|---|---|
| stople/OpenTitus | 8 commits, 2012, SDL 1.2 | the original; too old |
| usineur/opentitus | 17 commits to 2020, PS Vita | its two fixes are in Enhanced too |
| gtalis/OpenTitus | 9 commits to 2020, SDL 2 | adds a joystick; holds the game files of Moktar in the repository |
| mynameiswanderson/OpenTitusCEnhanced | 43 commits to December 2025 | **chosen**: holds the history of stople, one SDL 2 screen, smooth scrolling, fixes of overruns, plain C, GPL-3.0-or-later |

The changes to the engine are in `components/titus/sources.cmake`, each with
its reason. The build stops when a line to change is not found.

## Game data

On the card: `/sd/titus/FOX` and `/sd/titus/MOKTAR`; one of them is enough, or
the files of one game directly in `/sd/titus`.

- Titus the Fox: `FONTS TITUS TITRE MENU SPREXP` and `LEVEL0` to `LEVEL9`,
  `LEVELA LEVELB LEVELC LEVELE LEVELG LEVELJ`, all `.SQZ`; `FOX.COM` for the
  music.
- Moktar: `FONTS TITUS TITRE MENU SPRITES` and `LEVEL0` to `LEVEL9`, `LEVELB
  LEVELC LEVELE LEVELF LEVELG LEVELJ`, all `.SQZ`; `Moktar.exe` for the music.

The GOG release has all of them. Its other files are not read.

`FOX.COM` (44389 bytes) is packed ("ZIVpackED by Eric ZMIRO 1991"): an LZW
stream as in the `.SQZ` files. Unpacked it has 63985 bytes, and its music
(18749 bytes at 28677) is the same, byte for byte, as OpenTitus' `music.bin`.
`Moktar.exe` (59082 bytes) is not packed: music at 24560, 18030 bytes. This is
another release than the one OpenTitus' `music.bin` came from, and it has no
AdLib table of sound effects: neither the 14 instruments nor their first halves
are anywhere in the file. It has a driver for the PC speaker (port 42h, at
1859h in the file), so the effects are probably played there. The table of OpenTitus' `music.bin` for
Moktar, from another release, is the same 154 bytes as in `FOX.COM`, so the
port takes it from there when the folder `FOX` is next to `MOKTAR`.

## Measured on a PC

Host build with the GOG files, input by script, pictures looked at.

"Checks" means AddressSanitizer and UndefinedBehaviorSanitizer.

| What | Result |
|---|---|
| Logo, title, menu, level 1 played by script (run, jump, enemies, objects) | right |
| Code screen, last level, pause, three picture sizes, lost life, game over, Esc to the menu, Esc out | right |
| Tour with the engine's test keys, 581 s of game time, both games, checks on | no finding |
| Random keys from a fixed seed, 320 s in each of the 15 levels of Titus and 16 of Moktar, checks on | 330,000 pictures, ends in every level. The checks report shifts of negative numbers only, which GCC defines |
| The autotest scripts, also with the start 5 s later, both games, checks on | right: 14 pictures each, last level and its end seen, clean quit |
| The last level of both games | the unchanged engine hangs there for ever, found by the random keys; changed in `scroll.c` |
| Heap, 32-bit build, whole tour | at most 1,783,816 bytes (Titus), 1,784,936 (Moktar); 1,786,392 with the last level |
| Music and effects | both games play; peaks 12,025 to 31,830 of 32,767 |
| Mixer | 2.4 to 4.5 ms for a second of sound, without checks; up to 9.5 in the 32-bit build |
| Own surfaces against the real SDL 2 | 14,586 of 14,799 pictures the same; the other 213 are in fades (rounding) |

## Measured on the badge build

| What | Debug | Release |
|---|---|---|
| `application.bin` | 757,840 bytes (12 pages of AppFS) | 591,120 bytes (10 pages) |
| Internal RAM, static (`.iram0.text`, `.dram0.data`, `.dram0.bss`) | 124,932 | 115,332 |
| PSRAM, static (`.ext_ram.bss`) | 12,244 | 12,244 |

Estimate: about 2 MB of PSRAM for the engine, plus the pictures of the port
kit. Memory is no concern.

## Licences

The app as a whole is GPL-3.0-or-later, because of the engine. The owner,
26 December 2026: their own GPL files "can always become MIT". So the port's
files are MIT now, apart from `components/titus/sources.cmake`, which quotes
lines of the engine. Before that each file was compared with the engine
sources in the other ports: tanmatsu-prehistorik2 `NOTES.md`, "Licences", has
the method and the result.

## Measured on the badge

26 December 2026, commit 72a31ae, files of the GOG release, volume 100, input
from the scripts in `tools/autotest`. Four runs, each ended by itself in the
launcher, without a crash or an error in the log: debug `titus` (113 s), debug
`moktar` (113 s), debug `titus-last` and release `titus-last` (60 s each). Of
the debug `titus-last` only the log was read. `moktar-last` ran on the PC only.

| | Debug | Release |
|---|---|---|
| Pictures in a level | 29 to 35 a second | 31 to 33 |
| Pictures in the menu | up to 77 | up to 72 |
| Converting a picture | 0.9 to 1.2 ms | 0.9 to 1.1 ms |
| Spare time of the game's core in a level | 81 to 92% | 82 to 87% |
| Sound, of one core | at most 71% (music and OPL2) | at most 69% |
| Longest sound block | 22 ms | 23 ms |
| Sound frames a second | 44,034 to 44,188 | 44,007 to 44,136 |
| PSRAM free, least | 29.36 MB | 29.98 MB |
| Internal memory free, least | 131 KB | 159 KB |

- The last levels, 15 of Titus and 16 of Moktar, run. Both freeze in the
  unchanged engine.
- `titus` did not reach level 15: on the badge the play went another way, a
  life was lost, and the Esc fell in the wrong moment. `titus-last` goes there
  straight from the menu.
- The microphone of the PC heard -29 to -34 dBFS in play and -50 dBFS before
  the start.
- On the PC, `char` signed or unsigned in the port's own files gives the same
  pictures (3862 and 3954) and the same sound. The engine's files are always
  built with signed `char`.

## Not tested

- Play by hand: keys of the badge, two keys at once, F5, the volume keys, the
  question which game to play.
- A gamepad. The sound by ear.
- Level ends reached by play. The tour uses the engine's own test keys.

## Test plan for the badge

`tools/card.py` talks to the card with badgelink's command line tool. Its
head explains the commands. Done on the badge on 26 December 2026, but for
step 6.

1. `make install DEVICE=tanmatsu RELEASE=1`, then
   `tools/card.py data <MANIFEST>`: folders, 44
   files, then names and sizes are compared.
2. `tools/card.py test titus`, `make run DEVICE=tanmatsu`. The run takes 113
   seconds and ends in the launcher: title, menu, level 1 with keys, 14
   pictures, quit. `titus-last` and `moktar-last` (60 seconds) go straight to
   the last level, the one that froze.
3. `tools/card.py fetch titus <folder>`: `test-record.txt` has the heartbeat
   (frames, memory, sound in ms a second, sound frames a second and the
   loudest sample) and "quitting to the launcher".
4. The same with `moktar` (code 3B9C, level 16).
5. `tools/card.py clean titus`. Without this the script starts at every start.
6. By hand: two keys at once, F5, volume keys, Esc, a USB gamepad, the sound
   by ear.

## Builds

| Date | Build | State |
|---|---|---|
| 26 December 2026 | 0.1.0, first link | not installed: autotest scripts, sound counters, Moktar effects from FOX.COM |
| 26 December 2026 | 0.1.0, a gamepad stays alive when another USB device is unplugged (72a31ae) | debug and release passed the scripts; the release build stays on the badge for the play test |

## Lessons for the skill

- OpenTitus' `music.bin` is cut out of the game's program and need not be
  asked of the player: `FOX.COM` is a small loader and an LZW stream of the
  same kind as the `.SQZ` files. Look for an engine's "extracted" file in the
  original program first. Source: `components/titus/port/tt_music.c`. Badge:
  no. Belongs: choosing.md.
- A fork of an open engine can hold game files in its repository
  (gtalis/OpenTitus has those of Moktar, others have `music.bin`). List the
  tree on GitHub before a clone. Source: "The engine", above. Badge: no.
  Belongs: choosing.md.
- An engine file with the name of a system header (`malloc.h`) is found by
  `<malloc.h>` when its folder is an `-I` folder. `-iquote` keeps it to the
  engine's own `"malloc.h"`. Source: `components/titus/sources.cmake`,
  `TT_ENGINE_OPTIONS`. Badge: no. Belongs: scaffold/toolchain.md.
- `uint32_t delay = target - now; if (delay < 0)` is never true: a late
  picture waits 49 days. Search a new engine for unsigned waits. Source:
  `sources.cmake`, the change to `draw.c`. Badge: no. Belongs:
  symptoms/6-slow.md.
- An engine that "plays all levels" may not have been played to the end: the
  last level of OpenTitusCEnhanced hangs in `INIT_SCREENM`, since its smooth
  scrolling. A tour with skip keys that stops one level short does not see it.
  Start every level by itself and check the count. Source: `sources.cmake`,
  the change to `scroll.c`. Badge: yes, both last levels run. Belongs:
  diagnostics.md.
- A script made with a fast PC build plays another game on the badge: an enemy
  hits, a life goes, and the next key lands in the wrong screen. Reach a level
  that must be tested in a script of its own, from the menu, with no play before
  it. Source: `tools/autotest/titus-last.txt`, "Measured on the badge". Badge:
  yes. Belongs: diagnostics.md.
