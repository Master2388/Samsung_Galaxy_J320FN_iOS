/*
 * Maps only (Run 274): is the thread that shows the pictures busy in our driver, busy in Maps' own code, or waiting?  While pictures follow each
 * other it is looked at every 9 ms: running or waiting, and whether any of its callers is in our driver.  Every eighth look at Maps' own work also
 * leaves the addresses of the code, 300 lines at most.  The names are shared with bb_sampler.h.
 */
static volatile uint32_t as_thread, as_pictures;
static volatile uint32_t as_n[4];       /* busy in the driver, waiting in it, busy elsewhere, waiting elsewhere */

static void *app_sampler(void *arg)
{
    uint32_t lo = 0, hi = 0, last = 0, idle = 0, left = 300, own = 0;
    const uint32_t *h;
    Dl_info di;
    (void)arg;
    if (!dladdr((void *)(uintptr_t)app_sampler, &di) || !(h = (const uint32_t *)di.dli_fbase) || h[0] != 0xfeedfaceu || h[7] != 1u)
        return 0;
    lo = (uint32_t)(uintptr_t)h;
    hi = lo + h[7 + 7];                 /* the first load command is __TEXT: its size in memory */
    for (;;) {
        uint32_t st[17], fr[12], info[10], ic = 10, cnt = 17, k = 0, fp, th = as_thread, in, busy;
        int kr;
        usleep(idle > 20u ? 100000 : 9000);
        if (as_pictures == last) {
            idle++;
            if (idle > 20u)
                continue;
        } else
            idle = 0;
        last = as_pictures;
        if (!th || thread_info(th, 3, info, &ic) || thread_suspend(th))
            continue;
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
        thread_resume(th);              /* before anything that could need a lock this thread holds */
        if (kr)
            continue;
        busy = info[6] == 1;
        in = st[15] - lo < hi - lo || st[14] - lo < hi - lo;
        for (uint32_t i = 0; i < k; i++)
            in |= fr[i] - lo < hi - lo;
        as_n[(in ? 0 : 2) + (busy ? 0 : 1)]++;
        if (busy && !in && left && !(own++ & 7u)) {
            char b[200];
            int n = snprintf(b, sizeof(b), "[OWN] pc=%x lr=%x fr", st[15], st[14]);
            for (uint32_t i = 0; i < k; i++)
                n += snprintf(b + n, sizeof(b) - (size_t)n, " %x", fr[i]);
            b[n++] = '\n';
            app_log(b, (size_t)n);
            left--;
        }
    }
    return 0;
}

/* A picture is shown by this thread. */
static void app_sampler_picture(void)
{
    static uint32_t started;
    static __thread uint32_t me;
    pthread_t t;
    if (!me)
        me = mach_thread_self();        /* kept: a thread that has ended only makes the questions fail */
    as_thread = me;
    as_pictures++;
    if (!__atomic_exchange_n(&started, 1u, __ATOMIC_RELAXED) && !pthread_create(&t, NULL, app_sampler, NULL))
        pthread_detach(t);
}
