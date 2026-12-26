/* A HEIC photo (HEVC still picture) unpacked in software, for the 3D cities in Maps: Apple sends their photos as HEIC today, iOS 9 knows only JPEG.
 * Only what those photos use: one picture, one slice, 8 bits, 4:2:0, no tiles.  Anything else gives an error number, never a wrong picture.
 * Written from the HEVC standard (ITU-T H.265).  No library calls and no divisions; every read of the file is checked. */
#ifndef HEICPIC_H
#define HEICPIC_H
#define HP_MAX 1024                     /* points on a side */
#define HP_ROWS (HP_MAX / 16)
typedef unsigned char hp_u8;
typedef struct { int type[3], pos[3], cls[3], off[3][4]; } hp_sao;
typedef struct {
    const hp_u8 *p, *end;               /* arithmetic decoder: value holds 9 + n bits */
    unsigned range, value; int n;
    hp_u8 ctx[180], row_ctx[180];
    int w, h, cw, ch, ctb, mincb, mintb, maxtb, depth_max, sao_on, strong, wpp, full, matrix;
    int qp, qpc[2], cqo[2], tc_off, beta_off, deblock, across, sao_y, sao_c, err;
    int u4;                             /* 4x4 blocks in a row */
    hp_u8 *pl[3], *out[3];              /* the picture, and its copy for the last filter */
    int st[3];
    hp_u8 *mode, *done, *depth, *edge;  /* for each 4x4 block */
    hp_sao *sao;
    int split_nn, luma[4], chroma;
    short coef[1024];
} hp_dec;

enum { HP_SAOM, HP_SAOT, HP_SPLIT, HP_PART = HP_SPLIT + 3, HP_PREV, HP_CHR, HP_TSPLIT, HP_CBFL = HP_TSPLIT + 3, HP_CBFC = HP_CBFL + 2,
       HP_LASTX = HP_CBFC + 4, HP_LASTY = HP_LASTX + 18, HP_CSB = HP_LASTY + 18, HP_SIG = HP_CSB + 4, HP_G1 = HP_SIG + 42, HP_G2 = HP_G1 + 24, HP_NCTX = HP_G2 + 6 };
static const hp_u8 hp_init[HP_NCTX] = { 153, 200, 139, 141, 157, 184, 184, 63, 153, 138, 138, 111, 141, 94, 138, 182, 154,
    110, 110, 124, 125, 140, 153, 125, 127, 140, 109, 111, 143, 127, 111, 79, 108, 123, 63,
    110, 110, 124, 125, 140, 153, 125, 127, 140, 109, 111, 143, 127, 111, 79, 108, 123, 63, 91, 171, 134, 141,
    111, 111, 125, 110, 110, 94, 124, 108, 124, 107, 125, 141, 179, 153, 125, 107, 125, 141, 179, 153, 125, 107, 125, 141, 179, 153, 125,
    140, 139, 182, 182, 152, 136, 152, 136, 153, 136, 139, 111, 136, 139, 111,
    140, 92, 137, 138, 140, 152, 138, 139, 153, 74, 149, 92, 139, 107, 122, 152, 140, 179, 166, 182, 140, 227, 122, 197,
    138, 153, 136, 167, 152, 152 };
static const hp_u8 hp_lps[64][4] = {
    {128,176,208,240},{128,167,197,227},{128,158,187,216},{123,150,178,205},{116,142,169,195},{111,135,160,185},{105,128,152,175},{100,122,144,166},
    {95,116,137,158},{90,110,130,150},{85,104,123,142},{81,99,117,135},{77,94,111,128},{73,89,105,122},{69,85,100,116},{66,80,95,110},
    {62,76,90,104},{59,72,86,99},{56,69,81,94},{53,65,77,89},{51,62,73,85},{48,59,69,80},{46,56,66,76},{43,53,63,72},
    {41,50,59,69},{39,48,56,65},{37,45,54,62},{35,43,51,59},{33,41,48,56},{32,39,46,53},{30,37,43,50},{29,35,41,48},
    {27,33,39,45},{26,31,37,43},{24,30,35,41},{23,28,33,39},{22,27,32,37},{21,26,30,35},{20,24,29,33},{19,23,27,31},
    {18,22,26,30},{17,21,25,28},{16,20,23,27},{15,19,22,25},{14,18,21,24},{14,17,20,23},{13,16,19,22},{12,15,18,21},
    {12,14,17,20},{11,14,16,19},{11,13,15,18},{10,12,15,17},{10,12,14,16},{9,11,13,15},{9,11,12,14},{8,10,12,14},
    {8,9,11,13},{7,9,11,12},{7,9,10,12},{7,8,10,11},{6,8,9,11},{6,7,9,10},{6,7,8,9},{2,2,2,2} };
static const hp_u8 hp_next[64] = { 0,0,1,2,2,4,4,5,6,7,8,9,9,11,11,12,13,13,15,15,16,16,18,18,19,19,21,21,22,22,23,24,24,25,26,26,27,27,28,29,29,30,30,30,31,32,32,33,
    33,33,34,34,35,35,35,36,36,36,37,37,37,38,38,63 };
static const signed char hp_dct[33] = { 64,90,90,90,89,88,87,85,83,82,80,78,75,73,70,67,64,61,57,54,50,46,43,38,36,31,25,22,18,13,9,4,0 };
static const signed char hp_angle[35] = { 0,0,32,26,21,17,13,9,5,2,0,-2,-5,-9,-13,-17,-21,-26,-32,-26,-21,-17,-13,-9,-5,-2,0,2,5,9,13,17,21,26,32 };
static const short hp_inv[15] = { -4096,-1638,-910,-630,-482,-390,-315,-256,-315,-390,-482,-630,-910,-1638,-4096 };
static const hp_u8 hp_tc[54] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,5,5,6,6,7,8,9,10,11,13,14,16,18,20,22,24 };
static const hp_u8 hp_beta[52] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,7,8,9,10,11,12,13,14,15,16,17,18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,58,60,62,64 };

static inline int hp_abs(int v) { return v < 0 ? -v : v; }
static inline int hp_min(int a, int b) { return a < b ? a : b; }
static inline int hp_lim(int lo, int hi, int v) { return v < lo ? lo : v > hi ? hi : v; }
static inline hp_u8 hp_8(int v) { return (unsigned)v > 255u ? (v < 0 ? 0 : 255) : (hp_u8)v; }

/* ---- bits of the headers */
typedef struct { const hp_u8 *p; unsigned n, at; int err; } hp_bits;    /* n and at count bits */
static unsigned hp_u(hp_bits *b, unsigned k)
{
    unsigned v = 0;
    while (k--) {
        if (b->at >= b->n) { b->err = 1; return 0; }
        v = v << 1 | (b->p[b->at >> 3] >> (7u - (b->at & 7u)) & 1u);
        b->at++;
    }
    return v;
}
static unsigned hp_ue(hp_bits *b)
{
    unsigned z = 0;
    while (!hp_u(b, 1))
        if (b->err || ++z > 24u) { b->err = 1; return 0; }
    return (1u << z) - 1u + hp_u(b, z);
}
static int hp_se(hp_bits *b) { unsigned v = hp_ue(b); return v & 1u ? (int)((v + 1u) >> 1) : -(int)(v >> 1); }
/* takes out the 3 of 0 0 3; gives the new length.  to may be from */
static unsigned hp_plain(hp_u8 *to, const hp_u8 *from, unsigned n)
{
    unsigned i, k = 0, z = 0;
    for (i = 0; i < n; i++) {
        if (z >= 2u && from[i] == 3u) { z = 0; continue; }
        z = from[i] ? 0 : z + 1u;
        to[k++] = from[i];
    }
    return k;
}

/* ---- arithmetic decoder */
static inline void hp_fill(hp_dec *d)
{
    while (d->n < 16) {
        d->value = d->value << 8 | (d->p < d->end ? *d->p : 0u);
        d->p++;
        d->n += 8;
    }
}
static void hp_start(hp_dec *d, const hp_u8 *p, const hp_u8 *end)
{
    d->p = p; d->end = end;
    d->range = 510;
    d->value = 0; d->n = -9;
    while (d->n < 16) {
        d->value = d->value << 8 | (d->p < d->end ? *d->p : 0u);
        d->p++;
        d->n += 8;
    }
}
static inline int hp_bin(hp_dec *d, int c)
{
    unsigned s = d->ctx[c], lps = hp_lps[s >> 1][d->range >> 6 & 3u], top;
    int v = (int)(s & 1u);
    if (d->n < 8) hp_fill(d);
    d->range -= lps;
    top = d->range << d->n;
    if (d->value < top) {
        if (s < 124u) d->ctx[c] = (hp_u8)(s + 2u);
        if (d->range < 256u) { d->range <<= 1; d->n--; }
    } else {
        int k = __builtin_clz(lps) - 23;
        d->value -= top;
        d->range = lps << k; d->n -= k;
        if (s < 2u) d->ctx[c] = (hp_u8)(s ^ 1u);
        else d->ctx[c] = (hp_u8)(hp_next[s >> 1] << 1 | (s & 1u));
        v ^= 1;
    }
    return v;
}
static inline int hp_pass(hp_dec *d)
{
    unsigned top;
    if (d->n < 8) hp_fill(d);
    top = d->range << --d->n;
    if (d->value < top) return 0;
    d->value -= top;
    return 1;
}
static int hp_passes(hp_dec *d, int k) { int v = 0; while (k-- > 0) v = v << 1 | hp_pass(d); return v; }
static int hp_last(hp_dec *d)
{
    if (d->n < 8) hp_fill(d);
    d->range -= 2u;
    if (d->value >= d->range << d->n) return 1;
    if (d->range < 256u) { d->range <<= 1; d->n--; }
    return 0;
}
static void hp_ctx_start(hp_dec *d)
{
    int i;
    for (i = 0; i < HP_NCTX; i++) {
        int m = (hp_init[i] >> 4) * 5 - 45, n = ((hp_init[i] & 15) << 3) - 16, s = hp_lim(1, 126, ((m * hp_lim(0, 51, d->qp)) >> 4) + n);
        d->ctx[i] = (hp_u8)(s > 63 ? (s - 64) << 1 | 1 : (63 - s) << 1);
    }
}

/* ---- back from frequencies */
static int hp_cf(int k, int n, int log2) /* row k, column n of the matrix of 1 << log2 points */
{
    int a = ((2 * n + 1) * k << (5 - log2)) & 127;
    if (a > 64) a = 128 - a;
    return a > 32 ? -hp_dct[64 - a] : hp_dct[a];
}
/* one line: s has 1 << log2 values, step apart, of which the first `used` may differ from 0 */
static void hp_line(const short *s, int step, int used, int *o, int log2)
{
    static signed char odd[4][16][16];  /* for 4, 8, 16, 32 points: the odd rows */
    static int ready;
    int i, k, n = 1 << log2, half = n >> 1, e[16];
    if (!__sync_fetch_and_add(&ready, 0)) {     /* the same values whoever writes them */
        int l;
        for (l = 2; l <= 5; l++)
            for (k = 0; k < 1 << (l - 1); k++)
                for (i = 0; i < 1 << (l - 1); i++)
                    odd[l - 2][k][i] = (signed char)hp_cf(2 * k + 1, i, l);
        __sync_lock_test_and_set(&ready, 1);
    }
    if (log2 == 1) {
        int a = 64 * s[0], b = used > 1 ? 64 * s[step] : 0;
        o[0] = a + b; o[1] = a - b;
        return;
    }
    hp_line(s, step * 2, (used + 1) >> 1, e, log2 - 1);
    {
        int t[16];
        for (i = 0; i < half; i++) t[i] = 0;
        for (k = 0; 2 * k + 1 < used; k++) {
            int v = s[step * (2 * k + 1)];
            const signed char *m = odd[log2 - 2][k];
            if (v)
                for (i = 0; i < half; i++) t[i] += v * m[i];
        }
        for (i = 0; i < half; i++) { o[i] = e[i] + t[i]; o[n - 1 - i] = e[i] - t[i]; }
    }
}
static void hp_dst(const short *s, int step, int *o)
{
    int c0 = s[0] + s[2 * step], c1 = s[2 * step] + s[3 * step], c2 = s[0] - s[3 * step], c3 = 74 * s[step];
    o[0] = 29 * c0 + 55 * c1 + c3;
    o[1] = 55 * c2 - 29 * c1 + c3;
    o[2] = 74 * (s[0] - s[2 * step] + s[3 * step]);
    o[3] = 55 * c0 + 29 * c2 - c3;
}
static void hp_add(hp_dec *d, hp_u8 *q, int st, int log2, int dst, int xm, int ym)
{
    int n = 1 << log2, x, y, o[32];
    short *c = d->coef;
    if (!dst && !xm && !ym) {
        int v = (64 * c[0] + 64) >> 7;
        v = (64 * v + 2048) >> 12;
        for (y = 0; y < n; y++, q += st)
            for (x = 0; x < n; x++) q[x] = hp_8(q[x] + v);
        return;
    }
    for (x = 0; x <= xm; x++) {
        if (dst) hp_dst(c + x, n, o); else hp_line(c + x, n, ym + 1, o, log2);
        for (y = 0; y < n; y++) c[y * n + x] = (short)hp_lim(-32768, 32767, (o[y] + 64) >> 7);
    }
    for (y = 0; y < n; y++, q += st) {
        if (dst) hp_dst(c + y * n, 1, o); else hp_line(c + y * n, 1, xm + 1, o, log2);
        for (x = 0; x < n; x++) q[x] = hp_8(q[x] + ((o[x] + 2048) >> 12));
    }
}

/* ---- the numbers of one block */
static void hp_order(int scan, int log2, int i, int *x, int *y) /* place i in a square of 2 (log2 1), 4 or 8 points */
{
    int n = 1 << log2, s;
    if (scan == 1) { *x = i & (n - 1); *y = i >> log2; return; }
    if (scan == 2) { *y = i & (n - 1); *x = i >> log2; return; }
    for (s = 0; ; s++) {                /* diagonals, from bottom left to top right */
        int lo = s < n ? 0 : s - n + 1, hi = s < n ? s : n - 1, k = hi - lo + 1;
        if (i < k) { *x = lo + i; *y = s - *x; return; }
        i -= k;
    }
}
static void hp_block(hp_dec *d, hp_u8 *q, int st, int log2, int c, int mode)
{
    static const hp_u8 map4[16] = { 0, 1, 4, 5, 2, 3, 4, 5, 6, 6, 8, 8, 7, 7, 8, 8 };
    static const hp_u8 scale[6] = { 40, 45, 51, 57, 64, 72 };
    hp_u8 sub[8][8], px[16], py[16], sx[64], sy[64];
    int n = 1 << log2, scan = 0, lx = 0, ly = 0, off, sh, i, k, last, lastsub, g1 = 1, xm = 0, ym = 0, qp = c ? d->qpc[c - 1] : d->qp, per = 0, fact, round, nsub;
    if (log2 == 2 || (log2 == 3 && !c))
        scan = mode >= 6 && mode <= 14 ? 2 : mode >= 22 && mode <= 30 ? 1 : 0;
    off = c ? 15 : 3 * (log2 - 2) + ((log2 - 1) >> 2);
    sh = c ? log2 - 2 : (log2 + 1) >> 2;
    while (lx < 2 * log2 - 1 && hp_bin(d, HP_LASTX + off + (lx >> sh))) lx++;
    while (ly < 2 * log2 - 1 && hp_bin(d, HP_LASTY + off + (ly >> sh))) ly++;
    if (lx > 3) { k = (lx >> 1) - 1; lx = ((2 + (lx & 1)) << k) + hp_passes(d, k); }
    if (ly > 3) { k = (ly >> 1) - 1; ly = ((2 + (ly & 1)) << k) + hp_passes(d, k); }
    if (scan == 2) { k = lx; lx = ly; ly = k; }
    for (i = 0; i < n * n; i++) d->coef[i] = 0;
    for (i = 0; i < 8; i++) for (k = 0; k < 8; k++) sub[i][k] = 0;
    nsub = 1 << (2 * (log2 - 2));
    for (i = 0; i < 16; i++) { int x, y; hp_order(scan, 2, i, &x, &y); px[i] = (hp_u8)x; py[i] = (hp_u8)y; }
    for (lastsub = -1, i = 0; i < nsub; i++) {
        int x = 0, y = 0;
        if (log2 > 2) hp_order(scan, log2 - 2, i, &x, &y);
        sx[i] = (hp_u8)x; sy[i] = (hp_u8)y;
        if (x == lx >> 2 && y == ly >> 2) { lastsub = i; break; }
    }
    for (last = 0; last < 16 && (px[last] != (lx & 3) || py[last] != (ly & 3)); last++) ;
    if (lastsub < 0 || last > 15) { d->err = 40; return; }
    while (qp >= 6) { qp -= 6; per++; }
    fact = scale[qp] << per;
    round = 1 << (log2 - 2);
    for (i = lastsub; i >= 0; i--) {
        int xs = sx[i], ys = sy[i], near = 0, coded = 1, infer = 0, cnt = 0, m, set, first = -1, rice = 0, signs, g[16];
        hp_u8 pos[16];
        if (xs + 1 < n >> 2) near = sub[ys][xs + 1];
        if (ys + 1 < n >> 2) near |= sub[ys + 1][xs] << 1;
        if (i < lastsub && i > 0) { coded = hp_bin(d, HP_CSB + (near ? 1 : 0) + (c ? 2 : 0)); infer = 1; }
        if (!coded) continue;
        sub[ys][xs] = 1;
        k = 15;
        if (i == lastsub) { pos[cnt++] = (hp_u8)last; k = last - 1; }
        for (; k >= 0; k--) {
            int xp = px[k], yp = py[k], s;
            if (!k && infer) { pos[cnt++] = 0; break; }
            if (log2 == 2) s = map4[yp * 4 + xp];
            else if (!i && !k) s = 0;
            else {
                s = near == 0 ? (xp + yp == 0 ? 2 : xp + yp < 3 ? 1 : 0) : near == 1 ? (yp == 0 ? 2 : yp == 1 ? 1 : 0) : near == 2 ? (xp == 0 ? 2 : xp == 1 ? 1 : 0) : 2;
                if (!c) s += (i ? 3 : 0) + (log2 == 3 ? (scan ? 15 : 9) : 21);
                else s += log2 == 3 ? 9 : 12;
            }
            if (hp_bin(d, HP_SIG + s + (c ? 27 : 0))) { pos[cnt++] = (hp_u8)k; infer = 0; }
        }
        if (!cnt) continue;
        set = !i || c ? 0 : 2;
        if (i != lastsub && !g1) set++;
        g1 = 1;
        for (m = 0; m < cnt; m++) {
            g[m] = 1;
            if (m < 8) {
                int f = hp_bin(d, HP_G1 + (c ? 16 : 0) + set * 4 + g1);
                if (f) { g1 = 0; g[m] = 2; if (first < 0) first = m; }
                else if (g1 > 0 && g1 < 3) g1++;
            }
        }
        if (first >= 0) g[first] += hp_bin(d, HP_G2 + (c ? 4 : 0) + set);
        signs = hp_passes(d, cnt);
        for (m = 0; m < cnt; m++) {
            int v = g[m], x = xs * 4 + px[pos[m]], y = ys * 4 + py[pos[m]];
            if (v == (m < 8 ? (m == first ? 3 : 2) : 1)) {
                int pre = 0;
                while (hp_pass(d)) if (++pre > 20) { d->err = 41; return; }
                if (pre <= 3) v += (pre << rice) + hp_passes(d, rice);
                else v += (((1 << (pre - 3)) + 2) << rice) + hp_passes(d, pre - 3 + rice);
                if (v > 3 << rice && rice < 4) rice++;
            }
            if (signs >> (cnt - 1 - m) & 1) v = -v;
            v = hp_lim(-32768, 32767, v);
            d->coef[y * n + x] = (short)hp_lim(-32768, 32767, (v * fact + round) >> (log2 - 1));
            if (x > xm) xm = x;
            if (y > ym) ym = y;
        }
    }
    hp_add(d, q, st, log2, log2 == 2 && !c, xm, ym);
}

/* ---- guess of a block from its neighbours */
static void hp_guess(hp_dec *d, int c, int x0, int y0, int log2, int mode)      /* x0, y0 in points of this plane */
{
    int n = 1 << log2, st = d->st[c], u = c ? 2 : 4, us = c ? 1 : 2, i, k, x, y, any = -1;
    hp_u8 *q = d->pl[c] + y0 * st + x0, buf[129], flt[129], *r = buf;
    int bx = x0 >> us, by = y0 >> us, bw = d->u4, bh = d->h >> 2;       /* in 4x4 blocks of brightness */
    /* buf: from the lowest on the left, up to the corner (2n), then to the right */
    for (i = 0; i < 2 * n; i += u) {
        int yy = by + ((2 * n - u - i) >> us), ok = bx > 0 && yy < bh && d->done[yy * bw + bx - 1];
        if (ok) {
            for (k = 0; k < u; k++) buf[i + k] = q[(2 * n - 1 - i - k) * st - 1];
            if (any < 0) { for (k = 0; k < i; k++) buf[k] = buf[i]; any = i; }
        } else if (any >= 0) for (k = 0; k < u; k++) buf[i + k] = buf[i - 1];
    }
    if (bx > 0 && by > 0 && d->done[(by - 1) * bw + bx - 1]) {
        buf[2 * n] = q[-st - 1];
        if (any < 0) { for (k = 0; k < 2 * n; k++) buf[k] = buf[2 * n]; any = 2 * n; }
    } else if (any >= 0) buf[2 * n] = buf[2 * n - 1];
    for (i = 0; i < 2 * n; i += u) {
        int xx = bx + (i >> us), ok = by > 0 && xx < bw && d->done[(by - 1) * bw + xx], at = 2 * n + 1 + i;
        if (ok) {
            for (k = 0; k < u; k++) buf[at + k] = q[i + k - st];
            if (any < 0) { for (k = 0; k < at; k++) buf[k] = buf[at]; any = at; }
        } else if (any >= 0) for (k = 0; k < u; k++) buf[at + k] = buf[at - 1];
    }
    if (any < 0) for (i = 0; i <= 4 * n; i++) buf[i] = 128;
    if (!c && mode != 1 && n != 4) {
        int far = hp_min(hp_abs(mode - 26), hp_abs(mode - 10));
        if (far > (n == 8 ? 7 : n == 16 ? 1 : 0)) {
            int a = buf[0], b = buf[2 * n], e = buf[4 * n];
            if (d->strong && n == 32 && hp_abs(b + e - 2 * buf[3 * n]) < 8 && hp_abs(b + a - 2 * buf[n]) < 8)
                for (i = 0; i <= 64; i++) {
                    flt[i] = (hp_u8)(((64 - i) * a + i * b + 32) >> 6);
                    flt[64 + i] = (hp_u8)(((64 - i) * b + i * e + 32) >> 6);
                }
            else {
                flt[0] = buf[0]; flt[4 * n] = buf[4 * n];
                for (i = 1; i < 4 * n; i++) flt[i] = (hp_u8)((buf[i - 1] + 2 * buf[i] + buf[i + 1] + 2) >> 2);
            }
            r = flt;
        }
    }
    {
        const hp_u8 *top = r + 2 * n + 1, *mid = r + 2 * n;     /* top[x]; left(y) is mid[-1 - y] */
        if (mode == 0) {
            for (y = 0; y < n; y++)
                for (x = 0; x < n; x++)
                    q[y * st + x] = (hp_u8)(((n - 1 - x) * mid[-1 - y] + (x + 1) * top[n] + (n - 1 - y) * top[x] + (y + 1) * mid[-1 - n] + n) >> (log2 + 1));
        } else if (mode == 1) {
            int v = n;
            for (i = 0; i < n; i++) v += top[i] + mid[-1 - i];
            v >>= log2 + 1;
            for (y = 0; y < n; y++) for (x = 0; x < n; x++) q[y * st + x] = (hp_u8)v;
            if (!c && n < 32) {
                q[0] = (hp_u8)((mid[-1] + 2 * v + top[0] + 2) >> 2);
                for (i = 1; i < n; i++) { q[i] = (hp_u8)((top[i] + 3 * v + 2) >> 2); q[i * st] = (hp_u8)((mid[-1 - i] + 3 * v + 2) >> 2); }
            }
        } else {
            int down = mode >= 18, a = hp_angle[mode], sa = down ? st : 1, sb = down ? 1 : st;
            hp_u8 line[32 + 65], *l = line + 32;
            for (i = 0; i <= n; i++) l[i] = down ? mid[i] : mid[-i];
            if (a < 0) {
                int inv = hp_inv[mode - 11], far = (n * a) >> 5;
                if (far < -1) for (i = -1; i >= far; i--) { k = (i * inv + 128) >> 8; l[i] = down ? mid[-k] : mid[k]; }
            } else for (i = n + 1; i <= 2 * n; i++) l[i] = down ? mid[i] : mid[-i];
            for (y = 0; y < n; y++) {
                int at = ((y + 1) * a) >> 5, f = ((y + 1) * a) & 31;
                const hp_u8 *s = l + at + 1;
                hp_u8 *o = q + y * sa;
                if (f) for (x = 0; x < n; x++) o[x * sb] = (hp_u8)(((32 - f) * s[x] + f * s[x + 1] + 16) >> 5);
                else for (x = 0; x < n; x++) o[x * sb] = s[x];
            }
            if (!a && !c && n < 32)
                for (y = 0; y < n; y++) q[y * sa] = hp_8(l[1] + (((down ? mid[-1 - y] : mid[1 + y]) - mid[0]) >> 1));
        }
    }
}

/* ---- the tree of blocks */
static void hp_mark(hp_dec *d, int x, int y, int log2)
{
    int n = 1 << (log2 - 2), i, k, bx = x >> 2, by = y >> 2;
    for (i = 0; i < n; i++)
        for (k = 0; k < n; k++) d->done[(by + i) * d->u4 + bx + k] = 1;
    for (i = 0; i < n; i++) { d->edge[(by + i) * d->u4 + bx] |= 1; d->edge[by * d->u4 + bx + i] |= 2; }
}
static void hp_tree(hp_dec *d, int x, int y, int xb, int yb, int log2, int depth, int blk, int cb, int cr)
{
    int split, luma, m, c;
    if (d->err) return;
    if (log2 <= d->maxtb && log2 > d->mintb && depth < d->depth_max + d->split_nn && !(d->split_nn && !depth)) split = hp_bin(d, HP_TSPLIT + 5 - log2);
    else split = log2 > d->maxtb || (d->split_nn && !depth);
    if (log2 > 2) {
        if (cb) cb = hp_bin(d, HP_CBFC + depth);
        if (cr) cr = hp_bin(d, HP_CBFC + depth);
    }
    if (split) {
        int s = log2 - 1, h = 1 << s, i;
        if (s < 2) { d->err = 42; return; }
        for (i = 0; i < 4; i++) hp_tree(d, x + (i & 1) * h, y + (i >> 1) * h, x, y, s, depth + 1, i, cb, cr);
        return;
    }
    luma = hp_bin(d, HP_CBFL + (depth ? 0 : 1));
    m = d->mode[(y >> 2) * d->u4 + (x >> 2)];
    hp_guess(d, 0, x, y, log2, m);
    if (luma) hp_block(d, d->pl[0] + y * d->st[0] + x, d->st[0], log2, 0, m);
    hp_mark(d, x, y, log2);
    if (log2 == 2) {
        if (blk != 3) return;
        x = xb; y = yb;
    } else log2--;
    for (c = 1; c < 3; c++) {
        hp_guess(d, c, x >> 1, y >> 1, log2, d->chroma);
        if (c == 1 ? cb : cr) hp_block(d, d->pl[c] + (y >> 1) * d->st[c] + (x >> 1), d->st[c], log2, c, d->chroma);
        if (d->err) return;
    }
}
static void hp_unit(hp_dec *d, int x, int y, int log2, int depth)
{
    int n = 1 << log2, i, k, prev[4], parts, ps;
    d->split_nn = log2 == d->mincb && log2 > d->mintb && !hp_bin(d, HP_PART);
    parts = d->split_nn ? 4 : 1;
    ps = d->split_nn ? n >> 1 : n;
    for (i = 0; i < parts; i++) prev[i] = hp_bin(d, HP_PREV);
    for (i = 0; i < parts; i++) {
        int xp = x + (i & 1) * ps, yp = y + (i >> 1) * ps, a = 1, b = 1, m, cand[3], bx = xp >> 2, by = yp >> 2;
        if (xp > 0) a = d->mode[by * d->u4 + bx - 1];
        if (yp & ((1 << d->ctb) - 1)) b = d->mode[(by - 1) * d->u4 + bx];
        if (a == b) {
            if (a < 2) { cand[0] = 0; cand[1] = 1; cand[2] = 26; }
            else { cand[0] = a; cand[1] = 2 + ((a + 29) & 31); cand[2] = 2 + ((a - 1) & 31); }
        } else { cand[0] = a; cand[1] = b; cand[2] = a && b ? 0 : a != 1 && b != 1 ? 1 : 26; }
        if (prev[i]) { m = hp_pass(d); if (m) m += hp_pass(d); m = cand[m]; }
        else {
            m = hp_passes(d, 5);
            if (cand[0] > cand[1]) { k = cand[0]; cand[0] = cand[1]; cand[1] = k; }
            if (cand[0] > cand[2]) { k = cand[0]; cand[0] = cand[2]; cand[2] = k; }
            if (cand[1] > cand[2]) { k = cand[1]; cand[1] = cand[2]; cand[2] = k; }
            for (k = 0; k < 3; k++) if (m >= cand[k]) m++;
        }
        d->luma[i] = m;
        for (k = 0; k < (ps >> 2) * (ps >> 2); k++)
            d->mode[(by + (k >> (__builtin_ctz((unsigned)ps) - 2))) * d->u4 + bx + (k & ((ps >> 2) - 1))] = (hp_u8)m;
    }
    d->chroma = d->luma[0];
    if (hp_bin(d, HP_CHR)) {
        static const hp_u8 t[4] = { 0, 26, 10, 1 };
        k = t[hp_passes(d, 2)];
        d->chroma = k == d->luma[0] ? 34 : k;
    }
    for (i = 0; i < n >> 2; i++) for (k = 0; k < n >> 2; k++) d->depth[((y >> 2) + i) * d->u4 + (x >> 2) + k] = (hp_u8)depth;
    hp_tree(d, x, y, x, y, log2, 0, 0, 1, 1);
}
static void hp_quad(hp_dec *d, int x, int y, int log2, int depth)
{
    int n = 1 << log2, split = log2 > d->mincb, i;
    if (d->err) return;
    if (split && x + n <= d->w && y + n <= d->h) {
        int bx = x >> 2, by = y >> 2;
        i = (x > 0 && d->depth[by * d->u4 + bx - 1] > depth) + (y > 0 && d->depth[(by - 1) * d->u4 + bx] > depth);
        split = hp_bin(d, HP_SPLIT + i);
    }
    if (!split) { hp_unit(d, x, y, log2, depth); return; }
    n >>= 1;
    for (i = 0; i < 4; i++) {
        int xx = x + (i & 1) * n, yy = y + (i >> 1) * n;
        if (xx < d->w && yy < d->h) hp_quad(d, xx, yy, log2 - 1, depth + 1);
    }
}
static void hp_sao_read(hp_dec *d, int cx, int cy, int wide)
{
    hp_sao *s = d->sao + cy * wide + cx;
    int c, i;
    if (!d->sao_y && !d->sao_c) return;
    if (cx && hp_bin(d, HP_SAOM)) { *s = s[-1]; return; }
    if (cy && hp_bin(d, HP_SAOM)) { *s = s[-wide]; return; }
    for (c = 0; c < 3; c++) {
        if (!(c ? d->sao_c : d->sao_y)) continue;
        if (c == 2) { s->type[2] = s->type[1]; s->cls[2] = s->cls[1]; }
        else s->type[c] = hp_bin(d, HP_SAOT) ? 1 + hp_pass(d) : 0;
        if (!s->type[c]) continue;
        for (i = 0; i < 4; i++) { int v = 0; while (v < 7 && hp_pass(d)) v++; s->off[c][i] = v; }
        if (s->type[c] == 1) {
            for (i = 0; i < 4; i++) if (s->off[c][i] && hp_pass(d)) s->off[c][i] = -s->off[c][i];
            s->pos[c] = hp_passes(d, 5);
        } else {
            if (c < 2) s->cls[c] = hp_passes(d, 2);
            s->off[c][2] = -s->off[c][2]; s->off[c][3] = -s->off[c][3];
        }
    }
}

/* ---- the filters over the whole picture */
static void hp_edge_y(hp_u8 *q, int a, int b, int beta, int tc)         /* a: across the edge, b: along it; 4 lines */
{
    int i, dp0, dp3, dq0, dq3, de = 1, k;
    hp_u8 *t = q + 3 * b;
#define P(o, i) ((int)(o)[-((i) + 1) * a])
#define Q(o, i) ((int)(o)[(i) * a])
    dp0 = hp_abs(P(q, 2) - 2 * P(q, 1) + P(q, 0)); dp3 = hp_abs(P(t, 2) - 2 * P(t, 1) + P(t, 0));
    dq0 = hp_abs(Q(q, 2) - 2 * Q(q, 1) + Q(q, 0)); dq3 = hp_abs(Q(t, 2) - 2 * Q(t, 1) + Q(t, 0));
    if (dp0 + dq0 + dp3 + dq3 >= beta) return;
    if (2 * (dp0 + dq0) < beta >> 2 && 2 * (dp3 + dq3) < beta >> 2 && hp_abs(P(q, 3) - P(q, 0)) + hp_abs(Q(q, 0) - Q(q, 3)) < beta >> 3 &&
        hp_abs(P(t, 3) - P(t, 0)) + hp_abs(Q(t, 0) - Q(t, 3)) < beta >> 3 && hp_abs(P(q, 0) - Q(q, 0)) < (5 * tc + 1) >> 1 &&
        hp_abs(P(t, 0) - Q(t, 0)) < (5 * tc + 1) >> 1) de = 2;
    k = (beta + (beta >> 1)) >> 3;
    for (i = 0; i < 4; i++, q += b) {
        int p0 = P(q, 0), p1 = P(q, 1), p2 = P(q, 2), p3 = P(q, 3), q0 = Q(q, 0), q1 = Q(q, 1), q2 = Q(q, 2), q3 = Q(q, 3), v;
        if (de == 2) {
            q[-a] = (hp_u8)hp_lim(p0 - 2 * tc, p0 + 2 * tc, (p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4) >> 3);
            q[-2 * a] = (hp_u8)hp_lim(p1 - 2 * tc, p1 + 2 * tc, (p2 + p1 + p0 + q0 + 2) >> 2);
            q[-3 * a] = (hp_u8)hp_lim(p2 - 2 * tc, p2 + 2 * tc, (2 * p3 + 3 * p2 + p1 + p0 + q0 + 4) >> 3);
            q[0] = (hp_u8)hp_lim(q0 - 2 * tc, q0 + 2 * tc, (p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4) >> 3);
            q[a] = (hp_u8)hp_lim(q1 - 2 * tc, q1 + 2 * tc, (p0 + q0 + q1 + q2 + 2) >> 2);
            q[2 * a] = (hp_u8)hp_lim(q2 - 2 * tc, q2 + 2 * tc, (p0 + q0 + q1 + 3 * q2 + 2 * q3 + 4) >> 3);
            continue;
        }
        v = (9 * (q0 - p0) - 3 * (q1 - p1) + 8) >> 4;
        if (hp_abs(v) >= tc * 10) continue;
        v = hp_lim(-tc, tc, v);
        q[-a] = hp_8(p0 + v); q[0] = hp_8(q0 - v);
        if (dp0 + dp3 < k) q[-2 * a] = hp_8(p1 + hp_lim(-(tc >> 1), tc >> 1, (((p2 + p0 + 1) >> 1) - p1 + v) >> 1));
        if (dq0 + dq3 < k) q[a] = hp_8(q1 + hp_lim(-(tc >> 1), tc >> 1, (((q2 + q0 + 1) >> 1) - q1 - v) >> 1));
    }
}
static void hp_edge_c(hp_u8 *q, int a, int b, int tc)                   /* 2 lines */
{
    int i;
    for (i = 0; i < 2; i++, q += b) {
        int p0 = P(q, 0), q0 = Q(q, 0), v = hp_lim(-tc, tc, ((q0 - p0) * 4 + P(q, 1) - Q(q, 1) + 4) >> 3);
        q[-a] = hp_8(p0 + v); q[0] = hp_8(q0 - v);
    }
}
#undef P
#undef Q
static void hp_smooth(hp_dec *d)
{
    int dir, x, y, c, bw = d->u4, bh = d->h >> 2, beta = hp_beta[hp_lim(0, 51, d->qp + d->beta_off)], tc = hp_tc[hp_lim(0, 53, d->qp + 2 + d->tc_off)];
    for (dir = 0; dir < 2; dir++)
        for (y = 0; y < bh; y++)
            for (x = 0; x < bw; x++) {
                int at = dir ? y : x;
                if (!at || at & 1 || !(d->edge[y * bw + x] & (dir ? 2 : 1))) continue;
                hp_edge_y(d->pl[0] + y * 4 * d->st[0] + x * 4, dir ? d->st[0] : 1, dir ? 1 : d->st[0], beta, tc);
                if (at & 3) continue;
                for (c = 1; c < 3; c++)
                    hp_edge_c(d->pl[c] + y * 2 * d->st[c] + x * 2, dir ? d->st[c] : 1, dir ? 1 : d->st[c], hp_tc[hp_lim(0, 53, d->qpc[c - 1] + 2 + d->tc_off)]);
            }
}
static void hp_sao_do(hp_dec *d, int cx, int cy, int wide)
{
    static const signed char dx[4] = { 1, 0, 1, -1 }, dy[4] = { 0, 1, 1, 1 };
    const hp_sao *s = d->sao + cy * wide + cx;
    int c, x, y;
    for (c = 0; c < 3; c++) {
        int l = d->ctb - (c ? 1 : 0), w = c ? d->cw : d->w, h = c ? d->ch : d->h, x0 = cx << l, y0 = cy << l, x1 = hp_min(w, x0 + (1 << l)), y1 = hp_min(h, y0 + (1 << l)), st = d->st[c];
        const int *o = s->off[c];
        if (s->type[c] == 1) {
            int t[32], i;
            for (i = 0; i < 32; i++) t[i] = 0;
            for (i = 0; i < 4; i++) t[(s->pos[c] + i) & 31] = o[i];
            for (y = y0; y < y1; y++) for (x = x0; x < x1; x++) { int v = d->pl[c][y * st + x]; d->out[c][y * st + x] = hp_8(v + t[v >> 3]); }
        } else if (s->type[c] == 2) {
            int ax = dx[s->cls[c]], ay = dy[s->cls[c]], step = ay * st + ax, t[5];
            t[0] = o[0]; t[1] = o[1]; t[2] = 0; t[3] = o[2]; t[4] = o[3];
            if (ax && !x0) x0 = 1;
            if (ax && x1 == w) x1--;
            if (ay && !y0) y0 = 1;
            if (ay && y1 == h) y1--;
            for (y = y0; y < y1; y++)
                for (x = x0; x < x1; x++) {
                    const hp_u8 *p = d->pl[c] + y * st + x;
                    int v = *p, a = p[-step], b = p[step];
                    d->out[c][y * st + x] = hp_8(v + t[2 + (v > a) - (v < a) + (v > b) - (v < b)]);
                }
        }
    }
}

/* ---- headers */
static unsigned hp_be(const hp_u8 *p, int n) { unsigned v = 0; while (n--) v = v << 8 | *p++; return v; }
static int hp_sps(hp_dec *d, hp_bits *b)
{
    unsigned i, n;
    hp_u(b, 16); hp_u(b, 4);
    if (hp_u(b, 3)) return 10;
    hp_u(b, 1);
    hp_u(b, 32); hp_u(b, 32); hp_u(b, 32);      /* profile and level */
    hp_ue(b);
    if (hp_ue(b) != 1) return 11;               /* 4:2:0 */
    d->w = (int)hp_ue(b); d->h = (int)hp_ue(b);
    if (d->w < 32 || d->h < 32 || d->w > HP_MAX || d->h > HP_MAX) return 12;
    if (hp_u(b, 1)) return 13;                  /* cut edges */
    if (hp_ue(b) || hp_ue(b)) return 14;        /* 8 bits */
    n = hp_ue(b);                               /* length of the picture counter: only for other kinds of slices */
    if (n > 12) return 15;
    hp_u(b, 1); hp_ue(b); hp_ue(b); hp_ue(b);
    i = hp_ue(b); if (i > 2) return 16;
    d->mincb = (int)i + 3;
    i = hp_ue(b); if (i > 3 || d->mincb + (int)i > 6 || d->mincb + (int)i < 4) return 16;
    d->ctb = d->mincb + (int)i;
    i = hp_ue(b); if (i > 3) return 17;
    d->mintb = (int)i + 2;
    i = hp_ue(b); if (i > 3 || d->mintb + (int)i > 5 || d->mintb >= d->mincb) return 17;
    d->maxtb = d->mintb + (int)i;
    if (d->maxtb > d->ctb) return 17;
    hp_ue(b);
    d->depth_max = (int)hp_ue(b);
    if (d->depth_max > 4) return 17;
    if ((d->w | d->h) & ((1 << d->mincb) - 1)) return 12;
    if (hp_u(b, 1)) return 18;                  /* own quantiser tables */
    hp_u(b, 1);
    d->sao_on = (int)hp_u(b, 1);
    if (hp_u(b, 1)) return 19;                  /* raw blocks */
    if (hp_ue(b)) return 20;                    /* sets of other pictures */
    if (hp_u(b, 1)) return 20;
    hp_u(b, 1);
    d->strong = (int)hp_u(b, 1);
    if (hp_u(b, 1)) {                           /* colours */
        if (hp_u(b, 1) && hp_u(b, 8) == 255) hp_u(b, 32);
        if (hp_u(b, 1)) hp_u(b, 1);
        if (hp_u(b, 1)) {
            hp_u(b, 3); d->full = (int)hp_u(b, 1);
            if (hp_u(b, 1)) { hp_u(b, 16); d->matrix = (int)hp_u(b, 8); }
        }
    }
    return b->err ? 21 : 0;
}
static int hp_pps(hp_dec *d, hp_bits *b)
{
    int dep, out;
    hp_u(b, 16); hp_ue(b); hp_ue(b);
    dep = (int)hp_u(b, 1); out = (int)hp_u(b, 1);
    if (dep || out || hp_u(b, 3)) return 22;
    if (hp_u(b, 1)) return 23;                  /* hidden signs */
    hp_u(b, 1); hp_ue(b); hp_ue(b);
    d->qp = 26 + hp_se(b);
    hp_u(b, 1);
    if (hp_u(b, 1)) return 24;                  /* blocks without transform */
    if (hp_u(b, 1)) return 25;                  /* quantiser changes inside the picture */
    d->cqo[0] = hp_se(b); d->cqo[1] = hp_se(b);
    if (hp_u(b, 1)) return 26;
    hp_u(b, 2);
    if (hp_u(b, 1) || hp_u(b, 1)) return 27;    /* blocks without loss, tiles */
    d->wpp = (int)hp_u(b, 1);
    d->across = (int)hp_u(b, 1);                /* filter over slice borders: once more in the slice */
    d->deblock = 1;
    if (hp_u(b, 1)) {
        if (hp_u(b, 1)) return 28;
        if (hp_u(b, 1)) d->deblock = 0;
        else { d->beta_off = 2 * hp_se(b); d->tc_off = 2 * hp_se(b); }
    }
    if (hp_u(b, 1)) return 29;
    hp_u(b, 1); hp_ue(b);
    if (hp_u(b, 1) || hp_u(b, 1)) return 30;    /* more in the slice's header */
    if (hp_abs(d->cqo[0]) > 12 || hp_abs(d->cqo[1]) > 12 || hp_abs(d->beta_off) > 12 || hp_abs(d->tc_off) > 12) return 30;
    return b->err ? 21 : 0;
}

/* f: the whole file.  Finds the settings (hvcC) and the picture (mdat).  0, or an error number; then gives the picture's size. */
static int hp_open(hp_dec *d, const hp_u8 *f, unsigned n, const hp_u8 **pic, unsigned *len)
{
    unsigned i, at = 0, end, k, got = 0;
    hp_u8 tmp[512];
    int e;
    for (i = 0; i + 4 <= n && i < 4096u; i++)
        if (f[i] == 'h' && f[i + 1] == 'v' && f[i + 2] == 'c' && f[i + 3] == 'C') { at = i; break; }
    if (at < 4 || (end = hp_be(f + at - 4, 4)) < 31u || end > n - (at - 4)) return 1;
    end += at - 4;
    if ((f[at + 4 + 21] & 3) != 3) return 2;    /* lengths of 4 bytes */
    k = f[at + 4 + 22];
    for (at += 27; k; k--) {
        unsigned kind, cnt;
        if (at + 3 > end) return 3;
        kind = f[at] & 63u; cnt = hp_be(f + at + 1, 2); at += 3;
        while (cnt--) {
            unsigned l;
            hp_bits b = { tmp, 0, 0, 0 };
            if (at + 2 > end || (l = hp_be(f + at, 2)) > end - at - 2) return 3;
            at += 2;
            if (kind == 33u || kind == 34u) {
                if (l > sizeof(tmp)) return 4;
                b.n = 8u * hp_plain(tmp, f + at, l);
                if ((e = kind == 33u ? hp_sps(d, &b) : hp_pps(d, &b))) return e;
                got |= kind == 33u ? 1u : 2u;
            }
            at += l;
        }
    }
    if (got != 3u) return 5;
    for (i = 0; i + 8 <= n; ) {                 /* boxes of the file */
        unsigned l = hp_be(f + i, 4);
        if (f[i + 4] == 'm' && f[i + 5] == 'd' && f[i + 6] == 'a' && f[i + 7] == 't') {
            unsigned stop = l && l <= n - i ? i + l : n, m;
            for (i += 8; i + 6 < stop; i += m) {
                m = hp_be(f + i, 4); i += 4;
                if (m < 4 || m > stop - i) return 6;
                if ((f[i] >> 1 & 63) >= 16 && (f[i] >> 1 & 63) <= 21) { *pic = f + i; *len = m; return 0; }
            }
            return 6;
        }
        if (l < 8 || l > n - i) return 7;
        i += l;
    }
    return 7;
}

/* Memory for the working copy, after hp_open. */
static unsigned hp_need(const hp_dec *d)
{
    unsigned y = (unsigned)((d->w + 63) & ~63) * (unsigned)((d->h + 63) & ~63), c = 1u << d->ctb;
    return y * 3u + y / 16u * 4u + (((unsigned)d->w + c - 1u) >> d->ctb) * (((unsigned)d->h + c - 1u) >> d->ctb) * (unsigned)sizeof(hp_sao) + 64u;
}

/* pic: the slice from hp_open; mem: hp_need bytes; slice: len bytes of own memory for the bits.  0, or an error number.
 * The picture is in d->out[0..2] with d->st[] bytes a line. */
static int hp_decode(hp_dec *d, const hp_u8 *pic, unsigned len, hp_u8 *mem, hp_u8 *slice)
{
    unsigned need = hp_need(d), i, head, ends[HP_ROWS + 1], rows = 0, y;
    int c, cx, cy, wide = (d->w + (1 << d->ctb) - 1) >> d->ctb, high = (d->h + (1 << d->ctb) - 1) >> d->ctb, idr, q, aw = (d->w + 63) & ~63, ah = (d->h + 63) & ~63;
    const hp_u8 *row, *stop;
    hp_u8 tmp[400];
    hp_bits b = { tmp, 0, 0, 0 };
    unsigned m = hp_plain(tmp, pic, len < 300u ? len : 300u);
    for (i = 0; i < need; i++) mem[i] = 0;
    y = (unsigned)aw * (unsigned)ah;
    d->pl[0] = mem; d->pl[1] = mem + y; d->pl[2] = d->pl[1] + y / 4;
    d->out[0] = d->pl[2] + y / 4; d->out[1] = d->out[0] + y; d->out[2] = d->out[1] + y / 4;
    d->mode = d->out[2] + y / 4; d->done = d->mode + y / 16; d->depth = d->done + y / 16; d->edge = d->depth + y / 16;
    d->sao = (hp_sao *)(((__UINTPTR_TYPE__)(d->edge + y / 16) + 15u) & ~(__UINTPTR_TYPE__)15u);
    d->st[0] = aw; d->st[1] = d->st[2] = aw / 2;
    d->u4 = aw / 4;
    d->cw = d->w / 2; d->ch = d->h / 2;
    d->err = 0;
    /* the slice's header */
    b.n = m * 8u;
    idr = (int)(hp_u(&b, 16) >> 9 & 63u);
    if (!hp_u(&b, 1)) return 31;
    hp_u(&b, 1); hp_ue(&b);
    if (hp_ue(&b) != 2) return 32;
    if (idr != 19 && idr != 20) return 33;
    d->sao_y = d->sao_c = 0;
    if (d->sao_on) { d->sao_y = (int)hp_u(&b, 1); d->sao_c = (int)hp_u(&b, 1); }
    d->qp += hp_se(&b);
    if (d->qp < 0 || d->qp > 51) return 34;
    for (c = 0; c < 2; c++) {
        static const hp_u8 t[14] = { 29, 30, 31, 32, 33, 33, 34, 34, 35, 35, 36, 36, 37, 37 };
        q = hp_lim(0, 57, d->qp + d->cqo[c]);
        d->qpc[c] = q < 30 ? q : q >= 43 ? q - 6 : t[q - 30];
    }
    if (d->across && (d->sao_y || d->sao_c || d->deblock)) hp_u(&b, 1);
    if (d->wpp) {
        unsigned bits = 0;
        rows = hp_ue(&b);
        if (rows != (unsigned)high - 1u || wide < 2 || rows >= HP_ROWS) return 35;
        if (rows) bits = hp_ue(&b) + 1u;
        if (bits > 32u) return 35;
        for (i = 0; i < rows; i++) ends[i] = hp_u(&b, bits) + 1u;
    }
    if (!hp_u(&b, 1) || b.err) return 36;
    /* where the header ends in the file, with its extra bytes */
    head = (b.at + 7u) >> 3;
    for (i = 0, m = 0, y = 0; m < head && i < len; i++) {
        if (y >= 2u && pic[i] == 3) { y = 0; continue; }
        y = pic[i] ? 0 : y + 1u;
        m++;
    }
    row = pic + i;
    stop = pic + len;
    for (i = 0; i < rows; i++) {
        if (ends[i] > (unsigned)(stop - row)) return 37;
        row += ends[i];
    }
    ends[rows] = (unsigned)(stop - row);
    if (!ends[rows]) return 37;
    for (i = 0; i < rows; i++) row -= ends[i];
    hp_ctx_start(d);
    for (cy = 0; cy < high; cy++) {
        if (!cy || d->wpp) {
            unsigned n = hp_plain(slice, row, ends[cy]);
            hp_start(d, slice, slice + n);
            row += ends[cy];
            if (cy) for (c = 0; c < HP_NCTX; c++) d->ctx[c] = d->row_ctx[c];
        }
        for (cx = 0; cx < wide; cx++) {
            hp_sao_read(d, cx, cy, wide);
            hp_quad(d, cx << d->ctb, cy << d->ctb, d->ctb, 0);
            if (d->err) return d->err;
            if (d->p > d->end + 8) return 38;           /* ran out of bits */
            c = hp_last(d);
            if (c != (cx == wide - 1 && cy == high - 1)) return 39;
            if (d->wpp && cx == 1) for (c = 0; c < HP_NCTX; c++) d->row_ctx[c] = d->ctx[c];
            if (d->wpp && cx == wide - 1 && cy < high - 1 && !hp_last(d)) return 39;
        }
    }
    if (d->deblock) hp_smooth(d);
    if (!d->sao_y && !d->sao_c) { for (c = 0; c < 3; c++) d->out[c] = d->pl[c]; return 0; }
    for (y = (unsigned)aw * (unsigned)ah * 3u / 2u, i = 0; i < y; i++) d->out[0][i] = d->pl[0][i];
    for (cy = 0; cy < high; cy++) for (cx = 0; cx < wide; cx++) hp_sao_do(d, cx, cy, wide);
    return 0;
}

/* A 3D tile (C3M, version 3): its table names each photo's format; iOS 9 knows 0 to 8, today's HEIC is 13 (VectorKit extractMaterialsV3,
 * "Unknown material type").  Such a photo gets the number of a JPEG, and its first box (24 bytes, always the same) becomes the start of a
 * JPEG with the right size, which is all that VectorKit reads itself.  The photo behind it stays as it is.  Gives the number of photos;
 * with b = 0 changes nothing and only counts. */
#define HP_BOX 24u
static unsigned hp_le(const hp_u8 *p) { return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned hp_tile(const hp_u8 *f, unsigned n, hp_u8 *b)
{
    unsigned at = 6, i, k, cnt, l, done = 0;
    if (n < 64u || f[0] != 'C' || f[1] != '3' || f[2] != 'M' || f[3] != 3) return 0;
    for (i = 0; i < 8u; i++) {                  /* parts: kind, length with these 5 bytes */
        if (n - at < 9u || (l = hp_le(f + at + 1)) < 9u || l > n - at) return 0;
        if (f[at] == 1) break;
        at += l;
    }
    if (i == 8u || (cnt = hp_le(f + at + 5)) > 64u || l != 9u + 16u * cnt) return 0;
    for (k = 0; k < cnt; k++) {
        const hp_u8 *e = f + at + 9 + 16u * k, *p;
        unsigned off = hp_le(e + 4), len = hp_le(e + 8), w = 0, h = 0;
        if (e[3] != 13 || off < at + l || off > n || len > n - off || len < 200u) continue;
        p = f + off;
        if (hp_be(p, 4) != HP_BOX || p[4] != 'f' || p[5] != 't' || p[6] != 'y' || p[7] != 'p' || p[8] != 'h' || p[9] != 'e' || p[10] != 'i' || p[11] != 'c') continue;
        for (i = HP_BOX; i + 16u <= len && i < 1024u; i++)
            if (p[i] == 'i' && p[i + 1] == 's' && p[i + 2] == 'p' && p[i + 3] == 'e') { w = hp_be(p + i + 8, 4); h = hp_be(p + i + 12, 4); break; }
        if (!w || !h || w > HP_MAX || h > HP_MAX) continue;
        done++;
        if (b) {
            const hp_u8 j[HP_BOX] = { 0xff, 0xd8, 0xff, 0xc0, 0, 17, 8, (hp_u8)(h >> 8), (hp_u8)h, (hp_u8)(w >> 8), (hp_u8)w, 3, 1, 0x22, 0, 2, 0x11, 1, 3, 0x11, 1, 'J', '3', 'H' };
            for (i = 0; i < HP_BOX; i++) b[off + i] = j[i];
            b[at + 9 + 16u * k + 3] = 0;
        }
    }
    return done;
}
static int hp_ours(const hp_u8 *f, unsigned n) { return n > 200u && f[0] == 0xff && f[1] == 0xd8 && f[21] == 'J' && f[22] == '3' && f[23] == 'H'; }
#endif
