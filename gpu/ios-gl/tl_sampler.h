/* The helper thread of timeline.h: looks at the drawing thread every 4 ms while pictures follow each other, and writes the lines. */
#include "mach_threads.h"
#include "timeline.h"
#define TL_LINES 1000u                  /* in all, about 400 bytes each; an app's log ends at 256 KB anyway */
static struct tl g_tl;
static volatile uint32_t tl_thread;
#ifndef J3_TIMELINE
#define J3_TIMELINE 0                   /* 1 to measure again: it stops the drawing thread for a moment 250 times a second */
#endif
static uint32_t tl_done = !J3_TIMELINE; /* enough lines: no more events */

static void tl_write(const char *b, uint32_t n)
{
    if (is_backboardd_proc())
        (void)write(2, b, n);
    else
        app_log(b, n);
}

static uint32_t tl_look(uint32_t lo, uint32_t size)
{
    static uint32_t places[TL_PLACES];
    uint32_t st[17], fr[12], info[10], ic = 10, cnt = 17, k = 0, fp, th = tl_thread, in, busy, i, v;
    int kr, fresh;
    char b[200];
    if (!th || thread_info(th, 3, info, &ic) || thread_suspend(th))
        return 9;
    kr = thread_get_state(th, 1, st, &cnt);
    for (fp = kr ? 0 : st[7]; k < 12 && fp && !(fp & 3u);) {
        uint32_t rec[2], got = 0;
        if (vm_read_overwrite(mach_task_self_, fp, 8, (uint32_t)(uintptr_t)rec, &got) || got != 8)
            break;
        fr[k++] = rec[1];
        if (rec[0] <= fp)
            break;
        fp = rec[0];
    }
    thread_resume(th);                  /* before anything that could need a lock this thread holds */
    if (kr)
        return 9;
    busy = info[6] == 1;
    in = st[15] - lo < size || st[14] - lo < size;
    for (i = 0; i < k; i++)
        in |= fr[i] - lo < size;
    if (busy)
        return in ? 1 : 0;
    v = tl_place(places, fr, k < 5u ? k : 5u, &fresh);
    if (fresh) {
        int n = snprintf(b, sizeof(b), "[TLP] %x %s pc=%x lr=%x fr", v, in ? "driver" : "other", st[15], st[14]);
        for (i = 0; i < k; i++)
            n += snprintf(b + n, sizeof(b) - (size_t)n, " %x", fr[i]);
        b[n++] = '\n';
        tl_write(b, (uint32_t)n);
    }
    return v;
}

static void *tl_sampler(void *arg)
{
    const volatile uint32_t *perf = (const volatile uint32_t *)0xffff4d80u;     /* tools/xnushim_j3/disp.c, perf_publish */
    uint32_t lines = 0, state = ~0u, shown = 0, seen = 0, idle = 0, n, s;
    const uint32_t *h;
    static char b[420];
    Dl_info di;
    (void)arg;
    if (!dladdr((void *)(uintptr_t)tl_sampler, &di) || !(h = (const uint32_t *)di.dli_fbase) || h[0] != 0xfeedfaceu || h[7] != 1u)
        return 0;                       /* the first load command is __TEXT: h[14] its size in memory */
    while (lines < TL_LINES) {
        usleep(idle > 60u ? 30000 : 4000);
        n = __atomic_load_n(&g_tl.w, __ATOMIC_RELAXED);
        idle = n == seen ? idle + 1u : 0u;
        if (idle <= 60u) {              /* a quarter of a second without an event: nothing moves */
            s = tl_look((uint32_t)(uintptr_t)h, h[14]);
            if (s != state)
                tl_put(&g_tl, 's', state = s, now_ms());
            if (is_backboardd_proc() && perf[0] == 0x4a335046u && perf[10] >> 16 != shown) {
                shown = perf[10] >> 16;
                tl_put(&g_tl, 'V', shown & 0xffu, now_ms());
            }
        }
        seen = __atomic_load_n(&g_tl.w, __ATOMIC_RELAXED);
        while ((n = tl_line(&g_tl, idle > 60u ? 1u : 50u, b, sizeof(b)))) {
            tl_write(b, n);
            lines++;
        }
    }
    __atomic_store_n(&tl_done, 1u, __ATOMIC_RELAXED);
    return 0;
}

static void tl_event(char c, uint32_t v)
{
    if (!__atomic_load_n(&tl_done, __ATOMIC_RELAXED))
        tl_put(&g_tl, c, v, now_ms());
}

/* Called by the drawing thread once a picture. */
static void tl_picture(void)
{
    static uint32_t started;
    static __thread uint32_t me;
    pthread_t t;
    if (!J3_TIMELINE)
        return;
    if (!me)
        me = mach_thread_self();        /* kept: a thread that has ended only makes the questions fail */
    tl_thread = me;
    if (!__atomic_exchange_n(&started, 1u, __ATOMIC_RELAXED) && !pthread_create(&t, NULL, tl_sampler, NULL))
        pthread_detach(t);
}
