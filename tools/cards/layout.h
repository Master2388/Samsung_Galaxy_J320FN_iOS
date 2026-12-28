/* Where the cards of the solitaire game lie on the screen, and which one is under a finger.  In points; needs solitaire.h. */
#define BAR 50.f                        /* the buttons at the bottom */
struct lay { float W, H, cw, ch, gap, top, cols; };
static void lay_make(struct lay *l, float W, float H)
{
    l->W = W; l->H = H; l->gap = 4.f;
    l->cw = (float)(int)((W - 8.f * l->gap) * (1.f / 7.f)); l->ch = (float)(int)(l->cw * 1.42f);
    l->gap = (W - 7.f * l->cw) * .125f; l->top = 26.f; l->cols = l->top + l->ch + 12.f;
}
static float slot_x(const struct lay *l, uint32_t k) { return l->gap + (float)k * (l->cw + l->gap); }
static void place(const struct lay *l, const struct game *g, uint32_t p, uint32_t i, float *x, float *y)
{
    uint32_t k, down = 0, up;
    float open = l->ch * .36f, shut = l->ch * .15f, need, room, f = 1.f;
    if (p < COL0) { *x = slot_x(l, p == STOCK ? 6u : p == WASTE ? 5u : p - HOME0); *y = l->top; return; }
    for (k = 0; k < g->n[p]; k++) down += !(g->c[p][k] & UP);
    up = g->n[p] - down;
    need = (float)down * shut + (up > 1u ? (float)(up - 1u) * open : 0.f); room = l->H - BAR - 4.f - l->cols - l->ch;
    if (need > room) f = room / need;                       /* a long column moves closer together */
    *x = slot_x(l, p - COL0);
    *y = l->cols + f * (i < down ? (float)i * shut : (float)down * shut + (float)(i - down) * open);
}
/* The pile (and the card in it) at a point; an empty pile gives card 0. */
static int find(const struct lay *l, const struct game *g, float px, float py, uint32_t *p, uint32_t *i)
{
    uint32_t q, k;
    float x, y;
    for (q = 0; q < PILES; q++) {
        place(l, g, q, 0, &x, &y);
        if (px < x - l->gap * .5f || px >= x + l->cw + l->gap * .5f || py < y) continue;
        for (k = g->n[q]; k-- > 1u; ) { place(l, g, q, k, &x, &y); if (py >= y) break; }
        if (!g->n[q]) k = 0;                                /* the loop ran below 0 */
        place(l, g, q, k, &x, &y);
        if (py >= y + l->ch) continue;
        *p = q; *i = k;
        return 1;
    }
    return 0;
}
/* The pile that takes the dragged cards when the first one is dropped with its middle at this point. */
static uint32_t drop_place(const struct lay *l, const struct game *g, uint32_t p, uint32_t i, float mx, float my)
{
    uint32_t to, best = PILES;
    float x, y, d, near = (l->cw + l->gap) * .8f;
    for (to = HOME0; to < PILES; to++) {
        if ((my < l->cols - 6.f) != (to < COL0) || !can_put(g, p, i, to)) continue;
        place(l, g, to, 0, &x, &y);
        d = x + l->cw * .5f - mx; if (d < 0) d = -d;
        if (d < near) { near = d; best = to; }
    }
    return best;
}
