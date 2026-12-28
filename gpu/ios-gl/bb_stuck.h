/* Run 289: in Run 288 Maps waited for backboardd for half a minute and the whole phone stood still; nothing said what backboardd waited for.
 * Every 1.5 s this looks at all threads of backboardd.  A thread that has not moved for three looks goes to the log once ("[STUCK]":
 * time, program counter, callers).  Threads that only wait for work appear once each soon after the start; what comes later is of interest. */
#ifndef BB_STUCK_H
#define BB_STUCK_H
#include <stdint.h>
#define STUCK_OLD 64
struct stuck { uint32_t cur[STUCK_OLD], n, prev[STUCK_OLD], hits[STUCK_OLD], np, told[128], nt; };
/* one thread in this look: v = what identifies it, its place and its processor time; place = its place alone.  1: to be written down */
static int stuck_seen(struct stuck *s, uint8_t *hits_now, uint32_t v, uint32_t place)
{
    uint32_t i, h = 1;
    if (s->n >= STUCK_OLD)
        return 0;
    for (i = 0; i < s->np; i++)
        if (s->prev[i] == v)
            h = s->hits[i] + 1u;
    s->cur[s->n] = v;
    hits_now[s->n++] = (uint8_t)(h > 200u ? 200u : h);
    if (h < 3u || s->nt >= 128u)
        return 0;
    for (i = 0; i < s->nt; i++)
        if (s->told[i] == place)
            return 0;
    s->told[s->nt++] = place;
    return 1;
}
static void stuck_next(struct stuck *s, const uint8_t *hits_now)
{
    for (uint32_t i = 0; i < s->n; i++) {
        s->prev[i] = s->cur[i];
        s->hits[i] = hits_now[i];
    }
    s->np = s->n;
    s->n = 0;
}
static uint32_t stuck_mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

#ifndef STUCK_TEST
#include <time.h>
#include "mach_threads.h"
static void *bb_stuck(void *arg)
{
    static struct stuck s;
    static uint8_t hits[STUCK_OLD];
    static char b[400];
    uint32_t self = mach_thread_self(), *list, count, i, j;
    int n = snprintf(b, sizeof(b), "[STUCK] task_threads=0x%lx driver=0x%lx\n", (unsigned long)(uintptr_t)task_threads, (unsigned long)(uintptr_t)bb_stuck);
    (void)arg;
    (void)write(2, b, (size_t)n);
    for (;;) {
        usleep(1500000);
        list = 0; count = 0;
        if (task_threads(mach_task_self_, &list, &count))
            continue;
        for (i = 0; i < count; i++) {
            uint32_t st[17], fr[16], info[10], ic = 10, cnt = 17, k = 0, fp, place = 2166136261u, v;
            if (list[i] != self && !thread_info(list[i], 3, info, &ic) && !thread_suspend(list[i])) {
                int kr = thread_get_state(list[i], 1, st, &cnt);
                for (fp = kr ? 0 : st[7]; k < 16 && fp && !(fp & 3u);) {
                    uint32_t rec[2], got = 0;
                    if (vm_read_overwrite(mach_task_self_, fp, 8, (uint32_t)(uintptr_t)rec, &got) || got != 8)
                        break;
                    fr[k++] = rec[1];
                    if (rec[0] <= fp)
                        break;
                    fp = rec[0];
                }
                thread_resume(list[i]);     /* before anything that could need a lock this thread holds */
                if (!kr) {
                    place = stuck_mix(stuck_mix(place, st[15]), st[14]);
                    for (j = 0; j < k; j++)
                        place = stuck_mix(place, fr[j]);
                    for (v = stuck_mix(place, list[i]), j = 0; j < 4; j++)     /* user and system time */
                        v = stuck_mix(v, info[j]);
                    if (stuck_seen(&s, hits, v, place)) {
                        time_t t = time(NULL);
                        n = snprintf(b, sizeof(b), "[STUCK] t=%lu thread %u pc=%x lr=%x fr", (unsigned long)t, i, st[15], st[14]);
                        for (j = 0; j < k; j++)
                            n += snprintf(b + n, sizeof(b) - (size_t)n, " %x", fr[j]);
                        b[n++] = '\n';
                        (void)write(2, b, (size_t)n);
                    }
                }
            }
            mach_port_deallocate(mach_task_self_, list[i]);
        }
        stuck_next(&s, hits);
        vm_deallocate(mach_task_self_, (uint32_t)(uintptr_t)list, count * 4u);
    }
    return 0;
}
static void bb_stuck_start(void)
{
    static int started;
    pthread_t t;
    if (started)
        return;
    started = 1;
    if (!pthread_create(&t, NULL, bb_stuck, NULL))
        pthread_detach(t);
}
#endif
#endif
