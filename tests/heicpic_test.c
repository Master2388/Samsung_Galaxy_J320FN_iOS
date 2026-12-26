/* Host test of tools/iosbin/heicpic.h.
 * No arguments: headers that must be refused, and rubbish.
 * With HEIC files: each is unpacked, then damaged in many ways; nothing may read or write outside its memory (run with -fsanitize=address).
 * With files.heic and "sum" first: prints a sum of the picture, for comparing builds. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/iosbin/heicpic.h"
static unsigned seed = 1;
static unsigned rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }
static int go(const unsigned char *f, unsigned n, unsigned *sum)
{
    static hp_dec d;
    const unsigned char *pic;
    unsigned char *own = malloc(n ? n : 1), *mem, *sl;       /* own block: the checker sees every read past the end */
    unsigned len, i;
    int e;
    memcpy(own, f, n);
    memset(&d, 0, sizeof(d));
    e = hp_open(&d, own, n, &pic, &len);
    if (!e) {
        mem = malloc(hp_need(&d)); sl = malloc(len);
        e = hp_decode(&d, pic, len, mem, sl);
        if (!e && sum) for (*sum = 0, i = 0; i < (unsigned)(d.st[0] * d.h); i++) *sum = *sum * 31u + d.out[0][i];
        free(mem); free(sl);
    }
    free(own);
    return e;
}
/* a 3D tile: only the format bytes and the first boxes may change, each photo must then be recognised, have the right size where VectorKit's
 * p_info_mem_jpg looks (4 bytes after ff c0: 8 bits, height, width), and unpack */
static unsigned tile(const unsigned char *p, unsigned n)
{
    unsigned char *a = malloc(n), *b = malloc(n);
    unsigned k, i, at = 6, cnt, diff = 0, s;
    memcpy(a, p, n); memcpy(b, p, n);
    k = hp_tile(a, n, 0);
    assert(!memcmp(a, p, n) && k && hp_tile(a, n, b) == k && !hp_tile(b, n, 0));
    while (b[at] != 1) at += hp_le(b + at + 1);
    cnt = hp_le(b + at + 5);
    assert(cnt == k);
    for (i = 0; i < n; i++) diff += a[i] != b[i];
    assert(diff <= k * 25u);
    for (i = 0; i < cnt; i++) {
        const unsigned char *e = b + at + 9 + 16 * i, *f = b + hp_le(e + 4);
        assert(!e[3] && hp_ours(f, hp_le(e + 8)) && f[2] == 0xff && f[3] == 0xc0 && f[6] == 8 && f[7] == 2 && !f[8] && f[9] == 2 && !f[10]);
        assert(!go(f + HP_BOX, hp_le(e + 8) - HP_BOX, &s));
    }
    for (i = 0; i < 300; i++) {         /* damaged tables */
        unsigned m = i % 3u ? n : rnd() % n, h;
        unsigned char *t = malloc(m ? m : 1), *o = malloc(m ? m : 1);
        memcpy(t, p, m);
        for (h = 0; h < 3 && m > 200; h++) t[4 + rnd() % 190u] = (unsigned char)rnd();
        memcpy(o, t, m);
        (void)hp_tile(t, m, o);
        free(t); free(o);
    }
    free(a); free(b);
    return k;
}
int main(int c, char **v)
{
    unsigned char b[4096];
    unsigned i, k, s, fine = 0, refused = 0, tiles = 0;
    int a, only = c > 1 && !strcmp(v[1], "sum");
    assert(go(b, 0, 0));
    for (k = 0; k < 2000; k++) {
        for (i = 0; i < sizeof(b); i++) b[i] = (unsigned char)rnd();
        memcpy(b + 60, "hvcC", 4); b[56] = b[57] = b[58] = 0; b[59] = 200; b[64 + 21] |= 3; b[64 + 22] = 3;
        assert(go(b, rnd() % sizeof(b), 0));
    }
    for (a = only ? 2 : 1; a < c; a++) {
        FILE *f = fopen(v[a], "rb");
        unsigned char *p, *q;
        unsigned n;
        assert(f);
        fseek(f, 0, 2); n = (unsigned)ftell(f); rewind(f);
        p = malloc(n); q = malloc(n);
        assert(fread(p, 1, n, f) == n); fclose(f);
        if (n > 4 && !memcmp(p, "C3M\3", 4)) { tiles += tile(p, n); free(p); free(q); continue; }
        assert(!go(p, n, &s));
        if (only) { printf("%08x\n", s); free(p); free(q); continue; }
        for (k = 0; k < 40; k++) {
            unsigned hits = 1u + rnd() % 6u, m = k % 5u == 4u ? rnd() % n : n;
            memcpy(q, p, n);
            for (i = 0; i < hits; i++) q[k & 1u ? rnd() % 420u : rnd() % n] ^= (unsigned char)(1u << rnd() % 8u);
            if (go(q, m, 0)) refused++; else fine++;
        }
        free(p); free(q);
    }
    printf("heicpic ok\n");
    if (tiles) printf("photos in tiles: %u\n", tiles);
    if (fine + refused) printf("damaged: %u refused, %u drawn anyway\n", refused, fine);
    return 0;
}
