# Scrabble

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Scrabble.nex`. `make release` builds `build/release/Scrabble.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## How the game works

The rules, the screens and the search are those of the original, and `docs/map.md` describes all of them. Read it before a change. The game reads its texts, windows, dictionary, tables and glyph shapes from the original's file, so no source file has a text of the original.

| Part | Where |
|---|---|
| start, drawing, interrupt, keys, clock, files | `src/main.c`, `src/game/core.h`: main memory |
| rules, random numbers, dictionary | `src/game/rules.c`, `turn.c`: bank 16, `rules` |
| the computer's search | `src/game/search.c`: bank 16 |
| windows, texts, prompts, key filters | `src/screen/win.c`: bank 17, `screen` |
| the course of the game, commands, title, end | `src/screen/flow.c`: bank 17 |
| colours | `src/screen/colours.c`: bank 17 |

**State.** `v` in main memory is the original's block 0xADA0 to 0xBC33, with every byte at its own place. `src/game/state.h` names the parts. A saved game is the original's own set of bytes, so the layout must not change.

**Pages.**

| Pages | What is there |
|---|---|
| 18 to 23 | Layer 2, 256 x 192 |
| 32, 33 | code: bank `rules` |
| 34, 35 | code: bank `screen`, with a copy of the original's windows and messages |
| 48 | region `state`: the start values of `v` |
| 49 | region `glyphs`: the original's glyphs and texts |
| 50 to 53 | region `words`: the dictionary |
| 54 to 58 | the finished glyphs |

**The two banks** both run at 0xC000. `screen` calls `rules` through `far_rules` and `far_rules_u8`. The search calls `search_poll`, `search_show_word` and `search_show_place`, which are in main memory and call `screen`. An argument or a result that both banks use is a variable in main memory.

**The dictionary** is read at 0x0000, in MMU0 and MMU1 (`dict_map`). `file_save` and `file_load` put the ROM back first. The interrupt uses no ROM.

**Drawing.** `glyph_draw` and `rect_fill` map Layer 2 at MMU6 and glyphs at MMU7, so they and their arguments are in main memory. The cursor is hardware sprite 0, with one pattern for the board and one for the texts.

**Time.** The interrupt counts frames, reads the keys and counts the clock. `pause` takes the T-states of the original's delay and turns them into frames, at 50 and 60 Hz, and carries the rest. The computer searches as fast as the Next can.

**Sound.** The original has two ticks of the speaker. `tick_sound` makes them at 3.5 MHz with interrupts off.

**Differences from the original.** Saved games go to the SD card, in the folder of the NEX, as NAME.SRB, and the question that chooses disk or tape is not there. The loading screen stays for 4 seconds or until a key.

### Pictures

`tools/art/paint.py` paints all pictures from the shapes in `original/`, and writes the palettes and the masks. Change a colour there and run it. Indexes 1 (the paper) and 8 to 15 (the ink) are also in `src/screen/colours.h`, because CAPS SHIFT with 3 and 4 changes them.

`tools/map/tables.py` writes `gfx/pictures.json`. `tools/map/places.py` writes `tools/map/map.json`.

### Rules for a change

- `src/game/` also builds on a computer, for the comparison in `test/`. Keep the hardware out of it.
- After a change in `src/game/`, run the comparison (`test/README.md`).
- Counters of the search are bytes that wrap, and `LIMIT` starts with what the last search left. That is not a fault.

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

`gfx/pictures.json` gives out the pages that the original's data and pictures
use, from 48 up. `src/spooge.h` has the ones below.
