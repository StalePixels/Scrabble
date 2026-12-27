# Scrabble Enhancer

A mod for the ZX Spectrum Next of Computer Scrabble De Luxe, the game that Leisure Genius made for the Spectrum +3 in 1987, with 256-colour pictures. For two to four players, each a person or one of eight levels of computer.

It is the same game, with the same rules, words, screens and computer players. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/board.png" width="256" height="192" alt="A game between two computers"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title, in large tiles"> <img src="docs/screenshots/search.png" width="256" height="192" alt="A computer looks for a word">

## Get the game

The game is on SPUN, the Next's package manager: [Scrabble Enhancer](https://spun.nextbestnetwork.com/catalogue/o4jxxx). On a Next with SPUN:

```
.spun get o4jxxx
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/o4jxxx/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/scrabble](https://www.stalepixels.com/dev/spooge/scrabble/).

## What you need

- A ZX Spectrum Next.
- WiFi for the first run, or the disk image of the original.

Put `Scrabble.nex` in a folder on the SD card and open it in the NextZXOS Browser. The first run downloads the original disk image and saves it as `Scrabble De-Luxe.dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card. Saved games go in this folder too.

A key ends the loading screen. The title after it takes about 20 seconds, as in the original.

## How to play

The program asks for the names. Type a level from 1 to 8 for a computer, and press ENTER for a person. An empty name ends the list, from the third player on.

In your turn, type the whole word, with the letters that are on the board already, and press ENTER. For a blank, press SPACE and then the letter that it is. Then move the cursor to the place of the first letter, and press A for across, D for down, or X to type again.

Type a number instead of a word for a command:

| Key | What it does |
|---|---|
| 0 | shows this list |
| 1 | saves the game, or ends it |
| 2 | passes. In a computer's turn: it plays the best word it has |
| 3 | shows what the colours of the board mean |
| 4 | shows the values of the letters |
| 5 | shows how many tiles there are of each letter |
| 6 | changes some of your tiles, and ends your turn |
| 7 | puts your tiles in another order |
| 8 | gives you a hint |

DELETE takes back a letter. CAPS SHIFT and 3 changes the colour of the texts, and CAPS SHIFT and 4 that of the background.

## Build it

You need git, GNU make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

The program is then `build/release/Scrabble.nex`. The build does not need the original. [AGENTS.md](AGENTS.md) explains the code, [docs/map.md](docs/map.md) the original, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
