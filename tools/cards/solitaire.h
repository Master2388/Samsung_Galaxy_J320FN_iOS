/* Klondike solitaire, one card at a time: only the rules, no screen (tests/cards_test.c).
 * A card is suit * 13 + rank (suits: 0 spades, 1 hearts, 2 clubs, 3 diamonds; rank 0 = ace), + UP when it lies face up. */
#include <stdint.h>
#define UP 0x40u
enum { STOCK, WASTE, HOME0, COL0 = 6, PILES = 13, ROOM = 24 };
struct game { uint8_t n[PILES], c[PILES][ROOM]; };
struct moves { struct game old[256]; uint32_t at, count; };

static uint32_t rank_of(uint32_t c) { c &= 63u; return c < 13u ? c : c < 26u ? c - 13u : c < 39u ? c - 26u : c - 39u; }
static uint32_t suit_of(uint32_t c) { c &= 63u; return c < 13u ? 0 : c < 26u ? 1u : c < 39u ? 2u : 3u; }

static void shuffle(uint8_t *d, uint32_t r)
{
    uint32_t i, k;
    if (!r) r = 1u;
    for (i = 0; i < 52u; i++) d[i] = (uint8_t)i;
    for (i = 51u; i; i--) {             /* no division: there is no library for it */
        uint8_t t;
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        k = (r >> 16) * (i + 1u) >> 16;
        t = d[i]; d[i] = d[k]; d[k] = t;
    }
}
static void game_deal(struct game *g, uint32_t seed)
{
    uint8_t d[52];
    uint32_t i, k;
    shuffle(d, seed);
    for (i = 0; i < PILES; i++) g->n[i] = 0;
    for (k = 0, i = 0; i < 7u; i++) {
        while (g->n[COL0 + i] <= i) g->c[COL0 + i][g->n[COL0 + i]++] = d[k++];
        g->c[COL0 + i][i] |= UP;
    }
    while (k < 52u) g->c[STOCK][g->n[STOCK]++] = d[k++];
}

/* All 52 cards once, piles as they can be: for a saved game. */
static int game_good(const struct game *g)
{
    uint64_t seen = 0;
    uint32_t p, i;
    for (p = 0; p < PILES; p++) {
        if (g->n[p] > ROOM || (p >= HOME0 && p < COL0 && g->n[p] > 13u)) return 0;
        for (i = 0; i < g->n[p]; i++) {
            uint32_t c = g->c[p][i], up = (c & UP) != 0;
            if ((c & ~(UP | 63u)) || (c & 63u) > 51u || (seen >> (c & 63u) & 1u)) return 0;
            if (up != (p != STOCK) && p < COL0) return 0;
            if (p >= HOME0 && p < COL0 && (rank_of(c) != i || suit_of(c) != suit_of(g->c[p][0]))) return 0;
            if (p >= COL0 && ((i + 1u == g->n[p] && !up) || (i && (g->c[p][i - 1u] & UP) && !up))) return 0;
            seen |= 1ull << (c & 63u);
        }
    }
    return seen == (1ull << 52) - 1u;
}

/* May the cards from place i of pile p be picked up? */
static int can_take(const struct game *g, uint32_t p, uint32_t i)
{
    if (p >= PILES || p == STOCK || i >= g->n[p] || !(g->c[p][i] & UP)) return 0;
    return p >= COL0 || i + 1u == g->n[p];
}
static int can_put(const struct game *g, uint32_t p, uint32_t i, uint32_t to)
{
    uint32_t c, t, n;
    if (!can_take(g, p, i) || to >= PILES || to == p || to < HOME0) return 0;
    c = g->c[p][i]; n = g->n[to]; t = n ? g->c[to][n - 1u] : 0;
    if (to < COL0) {
        if (i + 1u != g->n[p]) return 0;
        return n ? suit_of(t) == suit_of(c) && rank_of(c) == rank_of(t) + 1u : rank_of(c) == 0;
    }
    return n ? ((suit_of(t) ^ suit_of(c)) & 1u) && rank_of(t) == rank_of(c) + 1u : rank_of(c) == 12u;
}

static void remember(struct moves *m, const struct game *g)
{
    m->old[m->at] = *g;
    m->at = (m->at + 1u) & 255u;
    if (m->count < 256u) m->count++;
}
static int move_back(struct moves *m, struct game *g)
{
    if (!m->count) return 0;
    m->count--;
    m->at = (m->at - 1u) & 255u;
    *g = m->old[m->at];
    return 1;
}
static int move_cards(struct moves *m, struct game *g, uint32_t p, uint32_t i, uint32_t to)
{
    uint32_t k;
    if (!can_put(g, p, i, to)) return 0;
    remember(m, g);
    for (k = i; k < g->n[p]; k++) g->c[to][g->n[to]++] = g->c[p][k];
    g->n[p] = (uint8_t)i;
    if (p >= COL0 && i) g->c[p][i - 1u] |= UP;
    return 1;
}
/* A touch on the stock: next card, or turn the waste over. */
static int next_card(struct moves *m, struct game *g)
{
    if (!g->n[STOCK] && !g->n[WASTE]) return 0;
    remember(m, g);
    if (g->n[STOCK])
        g->c[WASTE][g->n[WASTE]++] = g->c[STOCK][--g->n[STOCK]] | UP;
    else
        while (g->n[WASTE]) g->c[STOCK][g->n[STOCK]++] = g->c[WASTE][--g->n[WASTE]] & 63u;
    return 1;
}
/* Where a tapped card goes by itself: home first, then onto another column, an empty one last (never a king from the bottom of one). */
static uint32_t best_place(const struct game *g, uint32_t p, uint32_t i)
{
    uint32_t to;
    if (p < HOME0 || p >= COL0)
        for (to = HOME0; to < COL0; to++) if (can_put(g, p, i, to)) return to;
    for (to = COL0; to < PILES; to++) if (g->n[to] && can_put(g, p, i, to)) return to;
    for (to = COL0; to < PILES; to++) if (!(p >= COL0 && !i) && can_put(g, p, i, to)) return to;
    return PILES;
}
static int game_won(const struct game *g) { return g->n[2] + g->n[3] + g->n[4] + g->n[5] == 52; }
