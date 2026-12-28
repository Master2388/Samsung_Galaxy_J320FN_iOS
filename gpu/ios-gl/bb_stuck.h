/* Run 289: in Run 288 Maps waited for backboardd for half a minute and the whole phone stood still; nothing said what backboardd waited for.
 * Every 1.5 s this looks at all threads of backboardd.  A thread that has not moved for three looks goes to the log once ("[STUCK]":
 * time, program counter, callers).  Threads that only wait for work appear once each soon after the start; what comes later is of interest.
 * Run 290: in Run 289 no thread was stuck while Maps waited, so it now also looks at what waits for the server.  "[PORT]": messages that nobody
 * collects, or a port taken out of its set (the server does that to one program whose message is to start later) for three looks, and when
 * that is over.  "[LATER]": the server's list of things to do later, if one is due in more than a second or overdue.  It only reads.
 * Run 291: when a port is set aside, a close look of 3 s ("[CLOSE]"): how far ahead the put-off messages are due, how late they are
 * started, and whether two threads on the two cores ever see the time run backwards. */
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
/* Ports: what one look says about a port.  Returns 0, or 1: messages lie there, 2: out of its set, 3: over again */
#define PORTS 256
struct ports { uint32_t name[PORTS], set[PORTS], seq[PORTS]; uint8_t bad[PORTS], told[PORTS]; uint32_t n, lines; };
static uint32_t port_at(const struct ports *p, uint32_t name)
{
    uint32_t i;
    for (i = 0; i < p->n && p->name[i] != name; i++) ;
    return i;
}
static int port_seen(struct ports *p, uint32_t name, uint32_t set, uint32_t seq, uint32_t waiting)
{
    uint32_t i = port_at(p, name), what;
    if (i == PORTS)
        return 0;
    if (i == p->n) {
        p->n++;
        p->name[i] = name;
        p->set[i] = 0;
        p->seq[i] = seq;
        p->bad[i] = p->told[i] = 0;
    }
    if (set)
        p->set[i] = set;
    what = waiting && p->seq[i] == seq ? 1u : !set && p->set[i] ? 2u : 0u;     /* seq counts the messages taken out */
    p->seq[i] = seq;
    if (!what) {
        what = p->told[i];
        p->bad[i] = p->told[i] = 0;
        return what ? 3 : 0;
    }
    if (p->bad[i] < 200)
        p->bad[i]++;
    if (p->bad[i] < 3 || p->told[i] == what || p->lines >= 100u)
        return 0;
    p->told[i] = (uint8_t)what;
    p->lines++;
    return (int)what;
}
static uint32_t stuck_mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

#ifndef STUCK_TEST
#include <time.h>
#include "mach_threads.h"
extern int mach_port_names(uint32_t, uint32_t **, uint32_t *, uint32_t **, uint32_t *);
extern int mach_port_get_attributes(uint32_t, uint32_t, int, void *, uint32_t *);
static uint32_t bb_ports(char *b, size_t len)      /* the number of lines written */
{
    static struct ports p;
    uint32_t *names = 0, *types = 0, n = 0, m = 0, i, lines = 0;
    if (mach_port_names(mach_task_self_, &names, &n, &types, &m))
        return 0;
    for (i = 0; i < n && i < m; i++) {
        uint32_t st[10], c = 10;                    /* set, sequence number, send-right count, limit, messages, ... */
        int w;
        if (!(types[i] & 0x20000u) || mach_port_get_attributes(mach_task_self_, names[i], 2, st, &c) || c < 5u)
            continue;
        if ((w = port_seen(&p, names[i], st[0], st[1], st[4]))) {
            int k = snprintf(b, len, "[PORT] t=%lu port %x %s: set %x before %x, messages %u, taken %u\n", (unsigned long)time(NULL), names[i],
                             w == 1 ? "not served" : w == 2 ? "set aside" : "goes on", st[0], p.set[port_at(&p, names[i])], st[4], st[1]);
            (void)write(2, b, (size_t)k);
            lines++;
        }
    }
    vm_deallocate(mach_task_self_, (uint32_t)(uintptr_t)names, n * 4u);
    vm_deallocate(mach_task_self_, (uint32_t)(uintptr_t)types, m * 4u);
    return lines;
}
/* QuartzCore of iOS 9.3.5 (13G36) for iPhone4,1: each entry is next, due (seconds, 8 bytes), function, argument */
#define QC_TIME 0x22f0a9fdu
#define QC_LATER 0x3643d27cu
static void bb_later(char *b, size_t len, int always)
{
    static double (*now)(void);
    static uint32_t lines, looks;
    uint32_t at, e[5], got, k;
    if (!now)
        *(void **)&now = dlsym(RTLD_DEFAULT, "CACurrentMediaTime");
    if (!now || lines >= 150u || (((uint32_t)(uintptr_t)now - QC_TIME) & 0xfffu))
        return;
    at = QC_LATER + ((uint32_t)(uintptr_t)now - QC_TIME);
    for (k = 0; k < 16; k++) {
        double due, d;
        if (vm_read_overwrite(mach_task_self_, at, k ? 20 : 4, (uint32_t)(uintptr_t)e, &got) || !(at = e[0]) ||
            vm_read_overwrite(mach_task_self_, at, 20, (uint32_t)(uintptr_t)e, &got))
            break;
        memcpy(&due, &e[1], 8);
        d = due - now();
        if (always || ((d > 1.0 || d < -1.0) && (looks++ < 40u || looks % 64u == 0))) {
            int n = snprintf(b, len, "[LATER] t=%lu entry %u due in %.3f s, function %x\n", (unsigned long)time(NULL), k, d, e[3] - ((uint32_t)(uintptr_t)now - QC_TIME));
            (void)write(2, b, (size_t)n);
            lines++;
        }
    }
}
#define QC_DELAYED 0x22fb0bf9u          /* the function that starts a put-off message */
extern uint64_t mach_absolute_time(void);
static uint64_t cl_last;
static uint32_t cl_back, cl_backs, cl_run;
/* time as every thread sees it: remembers the latest and how far anybody was behind it (ticks) */
static void cl_tick(void)
{
    uint64_t was = __atomic_load_n(&cl_last, __ATOMIC_SEQ_CST), t = mach_absolute_time();
    if (t < was) {
        uint32_t d = was - t > 0xffffffffu ? 0xffffffffu : (uint32_t)(was - t);
        if (d > cl_back)
            cl_back = d;
        cl_backs++;
    }
    while (t > was && !__atomic_compare_exchange_n(&cl_last, &was, t, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) ;
}
static void *cl_other(void *arg)
{
    (void)arg;
    while (__atomic_load_n(&cl_run, __ATOMIC_ACQUIRE)) {
        for (int i = 0; i < 200; i++)
            cl_tick();
        usleep(1000);
    }
    return 0;
}
static void bb_close(char *b, size_t len)
{
    static uint32_t times;
    double (*now)(void);
    uint32_t looks, with = 0, seen = 0, slide, hist[6] = { 0 }, ticks0 = cl_backs;
    double last = 0, ahead = 0, late = 0, end;
    pthread_t t;
    *(void **)&now = dlsym(RTLD_DEFAULT, "CACurrentMediaTime");
    if (!now || times >= 12u || ((slide = (uint32_t)(uintptr_t)now - QC_TIME) & 0xfffu))
        return;
    times++;
    __atomic_store_n(&cl_run, 1u, __ATOMIC_RELEASE);
    int other = !pthread_create(&t, NULL, cl_other, NULL);
    for (looks = 0, end = now() + 3.0; now() < end; looks++) {
        uint32_t at = QC_LATER + slide, e[5], got, k;
        for (k = 0; k < 16; k++) {
            double due, d;
            if (vm_read_overwrite(mach_task_self_, at, k ? 20 : 4, (uint32_t)(uintptr_t)e, &got) || !(at = e[0]) ||
                vm_read_overwrite(mach_task_self_, at, 20, (uint32_t)(uintptr_t)e, &got))
                break;
            if (e[3] != QC_DELAYED + slide)
                continue;
            memcpy(&due, &e[1], 8);
            d = due - now();
            with++;
            if (due != last) {                      /* a new one: how far ahead it is at first sight */
                seen++;
                hist[d < .002 ? 0 : d < .008 ? 1 : d < .017 ? 2 : d < .05 ? 3 : d < .15 ? 4 : 5]++;
                last = due;
            }
            if (d > ahead) ahead = d;
            if (-d > late) late = -d;
        }
        for (k = 0; k < 50; k++)
            cl_tick();
        usleep(2000);
    }
    __atomic_store_n(&cl_run, 0u, __ATOMIC_RELEASE);
    if (other)
        pthread_join(t, NULL);
    int n = snprintf(b, len, "[CLOSE] t=%lu looks %u with %u, messages %u, most ahead %.4f s, most late %.4f s, ahead <2 <8 <17 <50 <150 more: %u %u %u %u %u %u, "
                     "time back %u times, most %u ticks\n", (unsigned long)time(NULL), looks, with, seen, ahead, late,
                     hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], cl_backs - ticks0, cl_back);
    (void)write(2, b, (size_t)n);
}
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
        {
            uint32_t ports = bb_ports(b, sizeof(b));
            static uint32_t rounds;
            bb_later(b, sizeof(b), ports != 0);
            if (ports || rounds == 20u || rounds == 60u)       /* twice in quiet times, to compare */
                bb_close(b, sizeof(b));
            rounds++;
        }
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
