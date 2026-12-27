# Tests

They need the original in `original/`. MAME must have the ROM sets `specpls3` and `tbblue`.

## The rules against the original

`orig.sh OUT SECONDS` runs the original on a Spectrum +3 in MAME, at full speed. `SCR_KEYS` is a list of keys with their times. `SCR_DUMPS` is a list of times at which all the RAM is saved, and `tools/map/screen.py` makes a PNG of the screen in it. With `SCR_STATE=1` it writes the state of the game to `OUT/state.txt` when the play starts and after each turn, and stops when the game is over. `$PINESY` is the MAME binary.

This is a game between a computer of level 3 and one of level 5:

```
SCR_STATE=1 SCR_KEYS="6 ENTER,74 y,92 n,96 a,97 ENTER,99 3,102 b,103 ENTER,105 5,108 ENTER,111 n,114 n,117 0,121 n" test/orig.sh $PWD/build/orig 3000
```

`host/replay.c` plays the same game with `src/game/` on your computer, and compares every byte of the state and the random seed after each turn:

```
python3 tools/map/dicts.py
cc -std=c99 -O2 -DHOST -Isrc/game -o build/replay test/host/replay.c src/game/rules.c src/game/search.c src/game/turn.c
build/replay build/map/dict1.bin build/map/dict2.bin build/orig/state.txt
```

It names each byte that differs, and ends with the number of turns that do.

## The program on a Next

The scenarios in `next/` run with the pinesy harness (`run.py SCENARIO`). Its `put` takes no name with a space, so they use a copy of the original: `cp "original/Scrabble De-Luxe.dsk" build/test/S.DSK`. Set `SCR_GAME` to the full path of the game's folder.

| Scenario | What it plays |
|---|---|
| `play.scn` | the title, the questions, and two computers |
| `person.scn` | the commands, saving, passing, the end |
| `words.scn` | words, a wrong place, cancelling, the clock |
| `blank.scn` | a blank, a word that is not in the dictionary, saving and resuming |
| `over.scn` | the last tiles, the scores, a new game with the same players |
| `nbn.scn` | the download from the server, at real speed |

A probe is a Lua file in `$PINESY_HARNESS_PROBE`, with `SCR_MAP` as the path of the link map of the same build:

| Probe | What it does |
|---|---|
| `rig.lua` | gives a player a rack. Each scenario that needs it has its `SCR_RIG` in the first lines |
| `state.lua` | writes the state after each turn to `SCR_STATE_OUT`, for `replay` |
| `peek.lua` | prints variables of main memory at the times in `SCR_PEEK` |
| `trace.lua` | prints the CPU's place in each frame from `SCR_FROM` to `SCR_TO` |

`where.py MAP ADDRESS...` names the function that an address is in.
