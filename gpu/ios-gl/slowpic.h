/*
 * Notes about single slow pictures (Run 274): what was drawn for them and where the time went.
 * Each drawing job leaves its size and target; the end of a picture turns them into a line if the picture was slow, and now and then for a
 * quick one to compare with.  Several threads may add jobs at once: a job may then be lost, nothing else.  Numbers only.
 */
#ifndef SLOWPIC_H
#define SLOWPIC_H
#include <stdint.h>
#include <stdio.h>

#define SP_JOBS 32u
#define SP_SLOW 20u                     /* ms: a picture later than this missed its turn */
#define SP_IDLE 250u                    /* ms: nothing was moving */
struct sp_job { uint32_t target; uint16_t w, h, ms, loads, part, why; };   /* loads: started with the old content of the target; part: percent of it touched; why it ended: a letter, and why it was not cut down to the part drawn: another */
struct slowpic {
    uint32_t n, wait_us, sub_us, last_ms, quick, window, in_window, lines;
    struct sp_job job[SP_JOBS];
};

static inline void sp_add(struct slowpic *s, uint32_t w, uint32_t h, uint32_t target, uint32_t loads, uint32_t part, uint32_t why, uint32_t now)
{
    uint32_t i = __atomic_fetch_add(&s->n, 1u, __ATOMIC_RELAXED), t = now - __atomic_load_n(&s->last_ms, __ATOMIC_RELAXED);
    if (i >= SP_JOBS)
        return;
    s->job[i].target = target;
    s->job[i].w = (uint16_t)w;
    s->job[i].h = (uint16_t)h;
    s->job[i].ms = (uint16_t)(t > 9999u ? 9999u : t);
    s->job[i].loads = (uint16_t)loads;
    s->job[i].part = (uint16_t)part;
    if ((why & 255u) <= 32u || (why & 255u) >= 127u)
        why = '-';
    if (why >> 8 && (why >> 8 <= 32u || why >> 8 >= 127u))
        why &= 255u;
    s->job[i].why = (uint16_t)why;
}

/* The end of a picture.  Returns the length of the line in b, or 0.  more: what the caller knows (may be empty). */
__attribute__((unused)) static uint32_t sp_end(struct slowpic *s, uint32_t now, uint32_t clock_s, const char *more, char *b, uint32_t len)
{
    uint32_t n = __atomic_load_n(&s->n, __ATOMIC_RELAXED), gap = now - s->last_ms, i, k = 0, slow = gap >= SP_SLOW && gap < SP_IDLE, say;
    int r;
    say = slow || (gap < SP_SLOW && ++s->quick % 120u == 0);
    if (now - s->window > 10000u) {     /* at most 15 lines in 10 s and 1500 in all, so that the last test still has room */
        s->window = now;
        s->in_window = 0;
    }
    if (say && (s->in_window >= 15u || s->lines >= 1500u))
        say = 0;
    if (say) {
        s->in_window++;
        s->lines++;
        r = snprintf(b, len, "[%s] %02u:%02u:%02u %u ms, submit %u wait %u%s | %u jobs", slow ? "SLOW" : "QUICK", clock_s / 3600u % 24u, clock_s / 60u % 60u,
                     clock_s % 60u, gap, s->sub_us / 1000u, s->wait_us / 1000u, more, n);
        k = r < 0 ? 0 : (uint32_t)r < len ? (uint32_t)r : len - 1u;
        for (i = 0; i < n && i < SP_JOBS && k && k + 56u < len; i++) {
            const struct sp_job *j = &s->job[i];
            r = snprintf(b + k, len - k, " %ux%u%s@%x+%u,%u%c%.1s", j->w, j->h, j->loads ? "L" : "", (unsigned)(j->target >> 12), j->ms, j->part, j->why & 255, (const char[]){ (char)(j->why >> 8), 0 });
            k += r < 0 ? 0 : (uint32_t)r < len - k ? (uint32_t)r : len - k - 1u;
        }
        if (k && k + 1u < len) {
            b[k++] = '\n';
            b[k] = 0;
        }
    }
    s->wait_us = s->sub_us = 0;
    __atomic_store_n(&s->last_ms, now, __ATOMIC_RELAXED);
    __atomic_store_n(&s->n, 0u, __ATOMIC_RELAXED);
    return k;
}
#endif
