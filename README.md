# Titus the Fox for Tanmatsu

The DOS platform game Titus the Fox (Titus Interactive, 1992), and Moktar,
the French game it was made from, on the
[Tanmatsu](https://tanmatsu.cloud) badge (ESP32-P4, 800x480, no GPU). The
engine is
[OpenTitus](https://github.com/mynameiswanderson/OpenTitusCEnhanced).

**Status:** in development, tested on a PC, not yet on the badge.

You need the files of the game. The app and this repository contain no game
data: **buy Titus the Fox on [GOG](https://www.gog.com)**. The GOG release has
both games.

## Game data

Install the game on a PC, or unpack the installer, and look for the folders
`FOX` and `MOKTAR`. Copy one or both to the SD card:

| On the card | Game |
|---|---|
| `/titus/FOX` | Titus the Fox |
| `/titus/MOKTAR` | Moktar |

Copy the program files `FOX.COM` and `Moktar.exe` too: the music is inside
them. When both games are there, the app asks which one to play. When a file
is missing, it says which one.

The last level and the settings go into `/titus/saves`.

## Keys

| Key | Does |
|---|---|
| Left, Right | walk |
| Up | jump, climb |
| Down | crouch, crawl with Left or Right |
| Space | pick up or throw; go on in a menu |
| E | show the energy |
| P | pause |
| F1 (red cross) | lose a life and start the level again |
| F2 (orange triangle) | end the game |
| F3 (yellow square) | music on and off |
| F4 (green circle) | show the level and the lives |
| F5 (blue cloud) | size of the picture: 4:3, square pixels, exactly two times |
| Esc | from a level to the menu; from the menu out of the game |
| Volume keys | volume |
| Power button | save the settings and leave the game |

On the code screen, type the code of a level, or press Enter at once to go on
at the last level you reached.

| USB gamepad | Does |
|---|---|
| Stick or D-pad | walk, climb, crouch |
| B | jump |
| A or X | pick up, throw |
| Y | show the energy |
| Start | pause |
| Back | Esc |

**Moktar's sound effects** need the folder `FOX` on the card too. The
program of the Moktar in the GOG release has no AdLib table for them. The app takes the table from `FOX.COM`: it is the same,
byte for byte, as the one another release of Moktar has. With only the folder
`MOKTAR` there is music and no effects.

## Build

```
git clone https://github.com/annejan/tanmatsu-titus
cd tanmatsu-titus
git submodule update --init
make badgelink                 # once: the upload tool
make build DEVICE=tanmatsu
make install DEVICE=tanmatsu   # over badgelink, with the launcher running
```

ESP-IDF v6.0.2. `RELEASE=1` builds without log and console. The engine is an
unchanged submodule; `components/titus/sources.cmake` says what is built of
it and which lines the build changes in a copy. `components/titus/shim` and
`port` stand in for SDL 2: no SDL is built.

`host/` builds the same engine and port for a PC without a window: input comes
from a script, pictures and sound go to files. `NOTES.md` has the decisions
and the measurements.

## Licence

GPL-3.0-or-later as a whole. `LICENSE` lists the parts.

Titus the Fox and Moktar are the property of their owners. This port is not
made, endorsed or supported by them, by GOG or by the OpenTitus developers.
