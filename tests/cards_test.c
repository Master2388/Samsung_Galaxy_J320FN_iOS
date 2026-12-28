/* cc -Wall -Wextra -Werror -fsanitize=address,undefined -o t tests/cards_test.c && ./t : the rules of the card game */
#include <assert.h>
#include <stdio.h>
#include "../tools/cards/solitaire.h"
#include "../tools/cards/blackjack.h"
#include "../tools/cards/layout.h"
static uint32_t R = 7;
static uint32_t rnd(uint32_t n) { R = R * 1664525u + 1013904223u; return (R >> 16) % n; }
/* every card on the screen, above the buttons, and a touch in its visible part finds it */
static void places(const struct game *g)
{
    static const float size[3][2] = { {320, 568}, {360, 640}, {320, 480} };
    for (int z = 0; z < 3; z++) {
        struct lay l; lay_make(&l, size[z][0], size[z][1]);
        for (uint32_t p = 0; p < PILES; p++) for (uint32_t i = 0; i < g->n[p]; i++) {
            float x, y; uint32_t hp, hi;
            place(&l, g, p, i, &x, &y);
            assert(x >= 0 && x + l.cw <= l.W && y >= 20 && y + l.ch <= l.H - BAR + .01f);
            if (p < COL0 && i + 1u < g->n[p]) continue;
            assert(find(&l, g, x + l.cw / 2, y + 2.f, &hp, &hi) && hp == p && hi == i);
            for (uint32_t to = HOME0; to < PILES; to++) {               /* dropped on a pile that takes it: there; back where it was: nowhere else it may not go */
                float tx, ty; place(&l, g, to, g->n[to] ? g->n[to] - 1u : 0, &tx, &ty);
                uint32_t got = drop_place(&l, g, p, i, tx + l.cw / 2, ty + l.ch / 2);
                assert(got == PILES || can_put(g, p, i, got)); if (can_put(g, p, i, to)) assert(got == to);
            }
        }
    }
}
static void blackjack(void)
{
    struct bj b = { .chips = 100, .bet = 10 }; long won = 0, lost = 0, even = 0, naturals = 0; uint8_t h[4] = {0, 13, 9, 0};
    assert(bj_value(h, 2) == 12 && bj_value(h, 3) == 12); h[1] = 12; assert(bj_value(h, 2) == 21);
    for (int k = 0; k < 200000; k++) {      /* plays like the dealer, doubles at random: such a player wins about 4 hands in 10 */
        int before, stake; uint64_t seen = 0;
        b.bet = 10 * (int)(1 + rnd(10));
        if (b.chips < 10 || b.chips > 100000) b.chips = 1000;
        before = b.chips; bj_deal(&b, R ^ (uint32_t)k * 2654435761u);
        if (!rnd(6)) (void)bj_double(&b);
        while (b.state == BJ_PLAY) { if (bj_value(b.me, b.nm) < 17) bj_hit(&b); else bj_stand(&b); }
        stake = b.stake; assert(b.state == BJ_END && stake >= 10 && b.chips >= 0 && b.nm <= 12 && b.nd <= 12);
        int d = b.chips - before, me = bj_value(b.me, b.nm), dl = bj_value(b.dl, b.nd);
        int nat = me == 21 && b.nm == 2, dn = dl == 21 && b.nd == 2;
        if (me > 21) assert(d == -stake); else if (nat && !dn) { assert(d == stake + stake / 2); naturals++; }
        else if (dn && !nat) assert(d == -stake); else if (dl > 21 || me > dl) assert(d == stake); else assert(d == (me == dl ? 0 : -stake));
        if (me <= 21 && !nat && !dn) assert(dl >= 17);
        for (int i = 0; i < b.nm + b.nd; i++) { uint32_t c = i < b.nm ? b.me[i] : b.dl[i - b.nm]; assert(c < 52 && !(seen >> c & 1)); seen |= 1ull << c; }
        won += d > 0; lost += d < 0; even += !d;
    }
    printf("blackjack ok (won %ld, lost %ld, even %ld, blackjacks %ld of 200000)\n", won, lost, even, naturals); assert(won > 76000 && won < 86000 && lost > 90000 && naturals > 8000 && naturals < 10500);
}
int main(void)
{
    static struct moves m; struct game g, a; uint32_t s, k, i, won = 0, moves = 0, first[52] = {0};
    for (s = 1; s <= 20000; s++) {
        game_deal(&g, s * 2654435761u); assert(game_good(&g)); assert(g.n[STOCK] == 24 && g.n[COL0 + 6] == 7);
        first[g.c[COL0][0] & 63]++;
        if (s > 3000) continue;
        m.at = m.count = 0;
        for (k = 0; k < 600 && !game_won(&g); k++) {
            uint32_t p = rnd(PILES), to = rnd(PILES);
            a = g;
            for (i = 0; i <= PILES; i++, p = p + 1 == PILES ? 0 : p + 1) {          /* prefer taps, sometimes anything */
                uint32_t at = g.n[p] ? rnd(g.n[p]) : 0, t = k & 7 ? best_place(&g, p, at) : to;
                if (t < PILES && (p < HOME0 || p >= COL0 || !rnd(20)) && move_cards(&m, &g, p, at, t)) break;
            }
            if (i > PILES && !next_card(&m, &g)) break;
            moves++;
            assert(game_good(&g)); assert(m.count); if (!(moves & 511)) places(&g);
            if (!rnd(9)) { struct game now = g; assert(move_back(&m, &a)); (void)now; g = a; assert(game_good(&g)); }
        }
        won += game_won(&g);
        while (move_back(&m, &g)) assert(game_good(&g));
    }
    for (i = 0; i < 52; i++) assert(first[i] > 250 && first[i] < 530);  /* every card comes about as often (384) */
    /* refused */
    game_deal(&g, 5); assert(!can_take(&g, STOCK, 23) && !can_take(&g, COL0 + 6, 0) && !can_take(&g, 13, 0) && !can_put(&g, COL0, 0, WASTE) && !can_put(&g, COL0, 0, COL0));
    a = g; a.c[COL0][0] = a.c[COL0 + 1][1]; assert(!game_good(&a)); a = g; a.n[3] = 200; assert(!game_good(&a)); a = g; a.c[COL0][0] &= 63; assert(!game_good(&a));
    /* red on black, one lower; ace home; king on empty */
    for (i = 0; i < PILES; i++) g.n[i] = 0;
    g.n[6] = 1; g.c[6][0] = 5 | UP; g.n[7] = 1; g.c[7][0] = (13 + 4) | UP; g.n[8] = 1; g.c[8][0] = (26 + 4) | UP; g.n[9] = 1; g.c[9][0] = 39 | UP; g.n[10] = 1; g.c[10][0] = 12 | UP;
    assert(can_put(&g, 7, 0, 6) && !can_put(&g, 8, 0, 6) && !can_put(&g, 6, 0, 7) && can_put(&g, 9, 0, 2) && !can_put(&g, 7, 0, 2) && can_put(&g, 10, 0, 11) && !can_put(&g, 7, 0, 11) && best_place(&g, 10, 0) == PILES);
    blackjack();
    printf("solitaire ok (%u moves, %u of 3000 random games won)\n", moves, won); assert(won);
    return 0;
}
