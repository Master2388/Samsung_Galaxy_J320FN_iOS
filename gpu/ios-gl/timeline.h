/*
 * Timeline (Run 277): what Maps and the screen's program (backboardd) do, in milliseconds of one common clock.
 * Events come from the drawing thread; a helper thread looks at the drawing thread every 4 ms and adds an event when that changes.
 * The helper alone writes the lines:   [TL] <ms of the first event> X[value]+<ms after the first> ...
 *   P present called, H handed over, F asks for a free picture, G has it (value: which)            Maps
 *   C first drawing for a picture, T takes an app's picture (value: which), E picture finished     backboardd
 *   V a picture is on the panel (value: count, low bits)                                           backboardd, from the kernel
 *   s the drawing thread now:  0 busy elsewhere, 1 busy in the driver, 2 waiting in the driver, 10.. waiting at a place ([TLP] names it)
 * Numbers only.
 */
#ifndef TIMELINE_H
#define TIMELINE_H
#include <stdint.h>
#include <stdio.h>
#define TL_N 512u                       /* a power of two */
struct tl { uint32_t w, r; struct { uint32_t ms, ev; } e[TL_N]; };

static inline void tl_put(struct tl *t, char c, uint32_t v, uint32_t ms)
{
    uint32_t i = __atomic_fetch_add(&t->w, 1u, __ATOMIC_ACQ_REL) & (TL_N - 1u);
    t->e[i].ms = ms;
    __atomic_store_n(&t->e[i].ev, (uint32_t)(uint8_t)c << 24 | (v & 0xffffffu), __ATOMIC_RELEASE);
}

/* The next line, or 0 if there are fewer than min events.  An event still being written ends the line before it. */
static inline uint32_t tl_line(struct tl *t, uint32_t min, char *b, uint32_t len)
{
    uint32_t w = __atomic_load_n(&t->w, __ATOMIC_ACQUIRE), n = w - t->r, t0 = 0, k = 0;
    int r;
    if (n > TL_N - 16u) {               /* too late: the oldest are gone */
        t->r = w - TL_N / 2u;
        n = TL_N / 2u;
        for (uint32_t i = 0; i < TL_N / 2u; i++)
            t->e[(w + i) & (TL_N - 1u)].ev = 0;
    }
    if (!n || n < min || len < 64u)
        return 0;
    for (; t->r != w && k + 40u < len; t->r++) {
        uint32_t i = t->r & (TL_N - 1u), ev = __atomic_load_n(&t->e[i].ev, __ATOMIC_ACQUIRE), v = ev & 0xffffffu;
        if (!ev)
            break;
        if (!k) {
            t0 = t->e[i].ms;
            k = (uint32_t)snprintf(b, len, "[TL] %u", (unsigned)t0);
        }
        r = v ? snprintf(b + k, len - k, " %c%x+%d", (char)(ev >> 24), (unsigned)v, (int)(t->e[i].ms - t0))
              : snprintf(b + k, len - k, " %c+%d", (char)(ev >> 24), (int)(t->e[i].ms - t0));
        k += r < 0 ? 0 : (uint32_t)r;
        t->e[i].ev = 0;
    }
    if (k)
        b[k++] = '\n';
    return k;
}

/* A waiting place gets a number from 10 on by its callers; 9 = the table is full.  *fresh: seen for the first time. */
#define TL_PLACES 40u
static inline uint32_t tl_place(uint32_t *tab, const uint32_t *a, uint32_t n, int *fresh)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; i++)
        h = (h ^ a[i]) * 16777619u;
    h |= 1u;
    *fresh = 0;
    for (i = 0; i < TL_PLACES; i++) {
        if (!tab[i]) {
            tab[i] = h;
            *fresh = 1;
        }
        if (tab[i] == h)
            return 10u + i;
    }
    return 9u;
}
#endif
