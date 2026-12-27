# Map of the original

The original is Computer Scrabble De Luxe for the Spectrum +3, Leisure Genius 1987. Its file is a disk image, `Scrabble De-Luxe.dsk`, 194560 bytes, CRC32 0x3033F933. `tools/map/map.json` has the place of every item in the file, and `tools/map/check.py` decodes them all. `tools/map/disk.py` and `tools/map/orig.py` give the disk's files and the memory of the game to the other tools.

Addresses are those of the running game. Numbers of windows, messages, prompts, filters and glyphs count from 1 and are hexadecimal, as in the code.

## The disk

An extended CPC disk image with 40 tracks of 9 sectors of 512 bytes. Sector ids are 1 to 9, in another order on each track. Track 0 is reserved and has ids and a bad sector that only the protection reads. The +3DOS directory is at the start of track 1, and blocks are 1K. Each file starts with a +3DOS header of 128 bytes.

| File | Address | What it is |
|---|---|---|
| `DISK` | | BASIC, which loads `LCC` |
| `LCC` | 0xE8CF | the protected loader: layers of code, each decodes the next |
| `SCRAB.BIN` | 0x4000 | the loading screen, as it is on the screen |
| `CODE1.BIN` | 0x639C to 0x89CC | the library, and the start of the game's code |
| `CODE2.BIN` | 0x89D0 to 0xBC33 | the game, its state and its tables |
| `CODE3.BIN` | bank 0, 0xC000 | windows, texts, glyphs |
| `DICT1.BIN` | bank 4, 0xC000 | words from A to O |
| `DICT2.BIN` | bank 6, 0xC000 | words from P to Z |

Only `LCC` is changed in its place. All the others are in memory as they are in the file, so nothing here needs the loader.

In no item: sectors that no file uses (0xE5), and what is left of the last block of a file after its end, which is old memory of the computer that wrote the disk. 0xDDA4 to 0xFFFF of bank 0 has no use as data. The game saves its state there, from 0xF618.

## The library, 0x639C to 0x89CC

It finds things by type and number in the list at 0xC09E: entries of type, number and address.

| Type and number | Address | What it is |
|---|---|---|
| 21/02 | 0xC0D8 | glyphs of the board, 102 of 10 x 10 |
| 21/22 | 0xD33A | glyphs of the texts, 74 of 6 x 8 |
| 21/01 | 0xD5E0 | glyphs of the title and the rack, 33 of 20 x 20 |
| 2E/03 | 0xC8D8 | windows, 22 of 11 bytes |
| 0B/05, 0B/10, 0B/11 | 0xC9D0, 0xD592, 0xD599 | maps from characters to glyphs |
| 03/06 | 0xCA2E | text buffers, 16 |
| 08/08 | 0xCB1F | prompts, 30 of 6 bytes |
| 09/09 | 0xCBD9 | key filters, 10 of 6 bytes |
| 04/0E | 0xCC1B | messages, 97 |
| 04/14 | 0xB380 | endings of words, 74 |
| 04/15 | 0xB543 | sets of endings, 241 |

**Glyphs** have a head of 8 bytes: type, number, length, count, bytes in a glyph, width, height. Rows are from the top. The first byte of a row has the first `width mod 8` pixels in its high bits, and whole bytes follow. A set bit is white.

**A window** is: map (0: a character is the glyph's number), glyph set, 0, colour, first row, first column, last row, last column, offset down, offset right, cursor glyph. Rows and columns count cells of the glyph's size, from 1, and the offsets are pixels. Every colour is white on black. A line after the last goes to the first line of the window.

**A map** has its count in byte 4, its first character in byte 6, then a glyph for each character. A character outside it is the glyph of its number less the first.

**A message** is a length and the characters. 0x0D is a new line. A text buffer ends with 0x0D.

**A prompt** is: row, column, type and number of the text, type and number of the filter. The text is in the middle of the line, with one character of space for the answer, or as many as a name has. The answer goes 2 characters after the start of the last character, that start being cut to a multiple of 8 pixels.

**A filter** starts with 0 for any key, 0x32 for a name (letters only, byte 1 the shortest, byte 2 the longest), or 0x41 for the characters of the message in byte 4, and ENTER. 0x40 does not take ENTER. The result is also the place of the character in the message, from 1, or 0 for ENTER.

**Keys** come from the ROM's scan. CAPS SHIFT and 0 deletes, and with 5 to 8 the cursor moves. A key that is held counts again after about 0.16 seconds, and after about 0.26 in a name. CAPS SHIFT with 3 changes the ink and with 4 the paper, through all 8 colours. A wrong key gives a tick of the speaker of 1260 T-states, a good one a tick of 1836.

**The delay** at 0x9BF4 takes n x n x n x 21 T-states. The routine at 0x9BE3 sets n to 4 times its argument. All waits below give that argument.

**Random numbers**, 0x7171, for a number n: `seed = seed * (t * 256 + 0xFD) + 1`, and the result is `(seed * (n + 1)) >> 16`, 0 to n. All of it is in 16 bits, the products in 32. The seed starts at 0x0175. `t` counts each look at the keys while the game waits for one. When the low byte of the seed is 0, the original compares with a byte of the ROM and can skip the first product. The new game always multiplies.

## The state, 0xADA0 to 0xB37F

`src/game/state.h` has a name for each part. A player's record is 12 bytes, at 0xADCB and every 13 after it: level (0 a person), number of the name's buffer, count of tiles, 7 tiles, tiles to draw, number of the score. The record of the player in turn is copied to 0xADAC, and back at the end of the turn. Scores are words at 0xAE5D: 1 to 4 the players, 5 the score that ends a search, 6 the move, 7 the best move, 8 its rating, 9 the rating of the move.

The board is there twice: 15 rows at 0xAF0F and 15 columns at 0xAFF0. A cell is 2 plain, 3 double letter, 4 triple letter, 5 double word, 6 triple word, 7 the centre, or a letter, with bit 7 when it is a blank. The list of premiums is at 0xB0DC, as row, column and value, and ends with 0. The 30 lines have 3 bytes each at 0xAE79: bit 7 if a word can touch the line, then the first and the last place with a letter.

Tables by letter have A to Z, then the blank: values 0xB1E9, tiles in a new bag 0xB204, tiles in the bag 0xB23A, tiles on the board 0xB255, bonus 0xB270 and penalty 0xB28B of the rating.

## The dictionary

The index at 0xB2FD has the start of each letter. A word is a record that changes the word before it:

- Byte 0: bits 4 to 6, how many letters stay. Bits 1 to 3, how many new letters follow. Bit 0, there is a set of endings. Bit 7, the word without an ending is not a word.
- The number of the set, if there is one.
- The new letters.

A set is a list of endings, taken from its last to its first. A 0 before a record starts the rare words of the letter. Two 0 bytes end a letter, and three end the bank Z. Levels 1 to 4 go on to the next letter at the first 0.

A person's word is compared with every word of its first letter, the rare ones too.

## The rules

**Start.** Two to four names of at most 8 letters. An empty third or fourth name ends the list. Each has a level: ENTER or 0 is a person, 1 to 8 a computer. Then: see the computer think (ENTER is Y), view racks (ENTER is Y), placement speed 0 to 8 (ENTER is 3), use the clock. The clock's time is minutes and seconds, 10 seconds at least.

**Who starts** is a random number from 0 to the number of players, again until it is a player. The players get their 7 tiles from the first one backwards.

**A tile from the bag**: a random number from 1 to the count of the bag, then the letters are counted from the blank down to A.

**A turn of a person**: a word of 2 to 15 letters, with those that are on the board. SPACE and a letter is a blank, at most 2. The word needs each of its letters in the rack or somewhere on the board. Then the place of its first letter, with the cursor keys, and A across, D down or X to type again.

**A move is legal** when the line can touch a word, the cells before and after it have no letter, letters on the board are those of the word, all others are in the rack, at least one tile is used, and it goes through a letter or the centre or has a letter or the centre beside or under it.

**Score**: the sum of the letters with their premiums, times the premium of the words, for the word and for each word that crosses a new tile. The centre doubles. A blank is 0. All 7 tiles give 50.

**A word that is not in the dictionary** is challenged. With Y the player keeps it, and with any other key the turn is over.

**A good play**: after a word of 7 tiles a message about the bonus. Otherwise, in half of the turns, one that depends on the score: from 20, from 15, from 10, below. Only the one from 20 has a text, and the others are an empty message with its delay.

**The commands**, typed instead of a word: 0 the list of them, 1 save and quit, 2 pass, 3 premiums, 4 values, 5 tiles, 6 change tiles, 7 juggle, 8 hint. 0 to 5 work during a computer's turn, and 2 then makes it play the best word that it has.

**The clock** counts up in each turn from 0. At its limit the turn is a pass. Letters that are typed are deleted.

**A round** is a turn of each player, from the first one. The game ends when a player has no tiles, or when the bag is empty and every player passes in one round.

**At the end** each player loses the values of the tiles that are left, and a player with none gets them all. A negative score shows as 0. Of equal best scores the game is drawn.

**Saving** writes 1542 bytes: 0xADA0 to 0xB376, the 40 bytes of the names, the clock (6 bytes) and if it is used (1 byte).

## The computer's search

It starts at the letter after the one where the last search of any player ended, and goes through the dictionary until it ends for one of these:

- The rating of the best move is not below the goal of the level.
- LIMIT words in a row were not better. LIMIT starts with what the last search left. After each better move it is the level plus `patience`, which goes down by 2 each time. `patience` is 0xF6 when the play starts, 0x13 from the second turn, and 0x0D after a game is resumed. All of these are bytes that wrap.
- It comes back to where it started for the second time.

The goal of each level is at 0xAE0F, for levels 1 to 8. The entry of the table of lengths that a level starts with is at 0xAE17, for levels 0 to 8. A higher level starts with a later entry.

The table of lengths is at 0xAE21 (longest + 1) and 0xAE31 (shortest). Each time that the search comes back to its start, the entry goes down by 1.

For each word: it takes letters from the rack, then blanks, and at most the last letter that is missing from the board. From level 3 a word can be one letter longer than the tiles that it uses. Then it tries every line that can touch a word, rows first, from the top left. A move that makes a wrong cross word is left out.

**The rating** is the score, plus the bonus of each tile used (0xB270), less its penalty (0xB28B), less twice the number of tiles in a word of 5 letters or more.

With no move and 8 tiles or more in the bag, the computer changes all tiles but S and the blanks. Otherwise it passes.

## Delays

| When | Argument |
|---|---|
| each letter of the title, and after each word | 8 |
| each notice of the title | 0x1C |
| each cell of the cursor and each tile of a word | placement speed + 3 |
| a message in the middle | 0x14 |
| a hint | 0x0E |
| the end: the tiles, then the winner | 0x1F each |
