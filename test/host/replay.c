/* Plays the turns of computers with the game's own rules, from the state that
 * the original had at the start of play, and compares the state after each turn
 * with the original's. usage: replay DICT1 DICT2 STATE.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "state.h"
#include "rules.h"

uint8_t v[V_SIZE], texts[256], seed_time;
uint16_t seed;
uint8_t patience, far_value, slot_a, slot_b;
const uint8_t *dict_base;
static uint8_t dict[2][16384];
void dict_map(uint8_t second) { dict_base = dict[second ? 1 : 0]; }
uint8_t search_poll(void) { return 0; }
void search_show_word(void) {}
void search_show_place(void) { CURSOR_ROW = SAVED_ROW; CURSOR_COL = SAVED_COL; }
uint8_t *text_buffer(uint8_t n)
{
    return texts + (uint16_t)((texts[4 + 2 * n] | texts[5 + 2 * n] << 8) - 0xCA2E);
}

#include "turn.h"

static void turn_play(void)
{
    player_get();
    computer_search();
    if (BEST_LEN) {
        computer_move();
        rack_keep_unused();
        move_commit();
    } else {
        tiles_change();
        ++PASSES;
        USED = TILES_USED = 0;
        SLOT(SLOT_MOVE) = SLOT(SLOT_BEST) = 0;
    }
    SLOT(SCORE_SLOT) += SLOT(SLOT_BEST);
    draw_tiles();
    player_put();
}

static void unhex(const char *s, uint8_t *to, int n)
{
    unsigned b;
    while (n--) { sscanf(s, "%2x", &b); *to++ = b; s += 2; }
}

int main(int argc, char **argv)
{
    static char line[20000], kind[10], sv[8000], st[1000], ss[20];
    static uint8_t want[V_SIZE], buf[256], sd[4];
    int turn = 0, bad = 0, i, d;
    double at;
    FILE *f;

    for (i = 0; i < 2; ++i) { f = fopen(argv[1 + i], "rb"); fread(dict[i], 1, 16384, f); fclose(f); }
    f = fopen(argv[3], "r");
    (void)argc;
    while (fgets(line, sizeof line, f)) {
        sscanf(line, "%9s %lf %7999s %999s %19s", kind, &at, sv, st, ss);
        unhex(sv, want, V_SIZE); unhex(st, buf, 241); unhex(ss, sd, 4);
        if (!strcmp(kind, "over")) { printf("over at %.0f s\n", at); break; }
        if (!strcmp(kind, "start")) {
            memcpy(v, want, V_SIZE); memcpy(texts, buf, 241);
            seed_time = sd[0]; seed = sd[2] << 8 | sd[3];
            CURRENT = FIRST_PLAYER; PASSES = 0; patience = 0xF6;
            continue;
        }
        turn_play();
        ++turn;
        printf("%2d %6.0f s  player %d level %d  %-8.*s %c%2d,%2d  scores", turn, at, CURRENT, LEVEL, BEST_LEN, text_buffer(BEST_BUFFER), BEST_DIR, BEST_ROW, BEST_COL);
        for (i = 1; i <= PLAYERS; ++i) printf(" %d/%d", SLOT(i), want[0xAE5D - V_FIRST + 2 * i] | want[0xAE5E - V_FIRST + 2 * i] << 8);
        for (i = d = 0; i < V_SIZE; ++i) if (v[i] != want[i]) {
            int a = i + V_FIRST;
            /* Not state: the place of the last look at the board, low bits of FLAGS that
             * nothing reads, digits for printing, delays, the original's windows, the
             * scratch of the score, and a pointer into the endings with its copy. */
            if ((a >= 0xAE41 && a <= 0xAE53) || a == 0xAE57 || (a >= 0xAE5A && a <= 0xAE5E) || a == 0xAE77 || a == 0xAE78 ||
                (a >= 0xB19B && a <= 0xB19F) || a == 0xB2CD || a == 0xB2CE || a == 0xB2F7 || a == 0xB2F8 ||
                a == 0xB333 || a == 0xB33C || (a >= 0xB363 && a <= 0xB365) || a >= 0xBC02) continue;
            if (d++ < 12) printf("%s %04X:%02x/%02x", d == 1 ? "\n     differs" : "", a, v[i], want[i]);
        }
        bad += d != 0;
        printf("%s\n", d ? "" : "  same");
        if (seed != (sd[2] << 8 | sd[3])) { printf("     seed %04x/%02x%02x\n", seed, sd[2], sd[3]); ++bad; }
        if (d > 40) break;
        patience = 0x13;
        if (++CURRENT == PLAYERS) CURRENT = 0;
        if (turn % PLAYERS == 0) { CURRENT = FIRST_PLAYER; PASSES = 0; }
    }
    printf("%d turns, %d differ\n", turn, bad);
    return bad != 0;
}
