/* libj3motion.dylib (Run 268): the motion sensor for apps.
 *
 * UIAccelerometer (old apps) and CoreMotion's accelerometer both end in CMMotionManager, which looks for Apple's sensor and finds none here.  This
 * library, loaded by the app, says that there is one, keeps the list of managers that want readings, asks our kernel for them (selector 55 of the
 * service in tools/xnushim_j3/mali.c) and gives them to Apple's own -onAccelerometer:, which does the rest: handler, queue, interval, accelerometerData.
 * Not served: gyroscope and compass (this phone has none) and deviceMotion, which needs them. */
#include <stdint.h>
typedef void *id;
typedef struct { double t; float x, y, z; } sample;     /* CLAccelerometer::Sample, 20 bytes used */
typedef void (*data_fn)(const sample *, void *);
extern void *dlopen(const char *, int), *dlsym(void *, const char *);
extern id objc_getClass(const char *);
extern void *sel_registerName(const char *), *class_getInstanceMethod(id, void *), *method_setImplementation(void *, void *), *class_getInstanceVariable(id, const char *);
extern long ivar_getOffset(void *);
extern void objc_msgSend(void);
#define SEND(r, ...) ((r (*)(id, void *, ##__VA_ARGS__))objc_msgSend)
#define S(n) sel_registerName(n)

#include "motion_list.h"

static long o_int, o_handler, o_queue, o_last;
static void (*dealloc_was)(id, void *), (*interval_was)(id, void *, double);
static int (*p_usleep)(unsigned);
static uint64_t (*p_mach)(void);
static double tick;                     /* seconds */
static int log_fd = -1;
static int (*p_write)(int, const void *, unsigned long);
static volatile unsigned lock_word;
static void lock(void) { while (__sync_lock_test_and_set(&lock_word, 1)) p_usleep(200); }
static void unlock(void) { __sync_lock_release(&lock_word); }

static void put(const char *s) { unsigned long n = 0; while (s[n]) n++; if (log_fd >= 0 && p_write) p_write(log_fd, s, n); }
static void num(int v)
{
    char b[14];
    unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
    int i = 13;
    b[i--] = 0;
    do { b[i--] = (char)('0' + u % 10u); u /= 10u; } while (u && i > 1);
    if (v < 0) b[i--] = '-';
    b[i] = ' ';
    put(b + i);
}

static uint32_t conn;
static int (*p_call)(uint32_t, uint32_t, const uint64_t *, uint32_t, const void *, unsigned long, uint64_t *, uint32_t *, void *, unsigned long *);
static int connect_kernel(void)
{
    void *d = (void *)-2, *k = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", 2);
    void *(*matching)(const char *);
    uint32_t (*find)(uint32_t, void *), svc;
    int (*open)(uint32_t, uint32_t, uint32_t, uint32_t *), (*release)(uint32_t);
    const uint32_t *task = dlsym(d, "mach_task_self_");
    int kr;
    if (!k || !task)
        return -1;
    *(void **)&matching = dlsym(k, "IOServiceMatching");
    *(void **)&find = dlsym(k, "IOServiceGetMatchingService");
    *(void **)&open = dlsym(k, "IOServiceOpen");
    *(void **)&release = dlsym(k, "IOObjectRelease");
    *(void **)&p_call = dlsym(k, "IOConnectCallMethod");
    if (!matching || !find || !open || !release || !p_call || !(svc = find(0, matching("SGXDriver543"))))
        return -2;
    kr = open(svc, *task, 0, &conn);
    release(svc);
    if (kr)
        conn = 0;
    return kr;
}

static double seconds(void)
{
    uint64_t t = p_mach();
    return ((double)(uint32_t)(t >> 32) * 4294967296.0 + (double)(uint32_t)t) * tick;
}

static void *feed(void *arg)
{
    unsigned count = ~0u, given = 0, tries = 0;
    int kr = -1, i;
    for (;;) {
        uint64_t o[4] = { 0 };
        uint32_t n = 4;
        sample s;
        if (!list_any()) { p_usleep(100000); continue; }
        if (!conn && (kr = connect_kernel())) {
            if (tries++ < 5u) { put("no kernel"); num(kr); put("\n"); }
            p_usleep(1000000);
            continue;
        }
        kr = p_call(conn, 55, 0, 0, 0, 0, o, &n, 0, 0);
        if (kr) {                       /* the service starts a few minutes after the phone */
            if (tries++ < 5u) { put("no reading"); num(kr); put("\n"); }
            p_usleep(500000);
            continue;
        }
        if ((unsigned)o[3] != count) {
            count = (unsigned)o[3];
            if (!count)
                continue;
            s.t = seconds();
            s.x = (float)(int16_t)o[0] / 1024.0f;
            s.y = (float)(int16_t)o[1] / 1024.0f;
            s.z = (float)(int16_t)o[2] / 1024.0f;
            if (given < 5u || (given % 60u == 0 && given < 12000u)) { put("reading"); num((int)given); num((int16_t)o[0]); num((int16_t)o[1]); num((int16_t)o[2]); put("\n"); }
            given++;
            lock();                     /* nobody is taken away while being told; neither way of telling runs the app's code here */
            for (i = 0; i < MANAGERS; i++) {
                struct manager *m = &list[i];
                if (!m->self)
                    continue;
                if (m->fn && due(&m->last, m->interval, s.t))
                    ((data_fn)m->fn)(&s, m->info);
                if (m->on)
                    SEND(void, const sample *)(m->self, S("onAccelerometer:"), &s);
            }
            unlock();
        }
        p_usleep(12000);
    }
    return arg;
}
static void need_thread(void)
{
    static unsigned started;
    int (*make)(void **, const void *, void *(*)(void *), void *);
    void *t;
    if (__sync_lock_test_and_set(&started, 1))
        return;
    *(void **)&make = dlsym((void *)-2, "pthread_create");
    if (make)
        make(&t, 0, feed, 0);
}

static char *inner(id self) { return *(char **)((char *)self + o_int); }
static void swap(char *in, long off, id now)            /* now comes with its own reference */
{
    id was = *(id *)(in + off);
    *(id *)(in + off) = now;
    if (was)
        SEND(void)(was, S("release"));
}

static signed char is_there(id self, void *cmd) { (void)self; (void)cmd; return 1; }
static signed char is_active(id self, void *cmd) { signed char r; (void)cmd; lock(); r = list_active(self); unlock(); return r; }
static void begin(id self, void *cmd, id queue, id handler)
{
    struct manager *m;
    (void)cmd;
    queue = queue ? SEND(id)(queue, S("retain")) : 0;
    handler = handler ? SEND(id)(handler, S("copy")) : 0;
    lock();
    m = list_get(self, 1);
    if (m) {
        char *in = inner(self);
        *(double *)(in + o_last) = 0;
        swap(in, o_queue, queue);
        swap(in, o_handler, handler);
        m->on = 1;
    }
    unlock();
    put(m ? "app starts\n" : "too many managers\n");
    need_thread();
}
static void begin_plain(id self, void *cmd) { begin(self, cmd, 0, 0); }
static void end(id self, void *cmd)
{
    struct manager *m;
    (void)cmd;
    lock();
    m = list_get(self, 0);
    if (m && m->on) {
        char *in = inner(self);
        swap(in, o_queue, 0);
        swap(in, o_handler, 0);
    }
    if (m)
        list_drop(m);
    unlock();
    if (m)
        put("app stops\n");
}
static void set_callback(id self, void *cmd, void *fn, void *info, double interval)     /* UIAccelerometer */
{
    struct manager *m;
    (void)cmd;
    lock();
    m = list_get(self, fn && interval > 0);
    if (m) {
        m->fn = fn && interval > 0 ? fn : 0;
        m->info = info;
        m->interval = interval;
        m->last = 0;
        if (!m->fn && !m->on)
            list_drop(m);
    }
    unlock();
    put(fn ? "UIAccelerometer starts, ms" : "UIAccelerometer stops"); num((int)(interval * 1000.0)); put("\n");
    if (fn)
        need_thread();
}
static void set_interval(id self, void *cmd, double interval)    /* UIAccelerometer changes it this way while it runs */
{
    struct manager *m;
    interval_was(self, cmd, interval);
    lock();
    if ((m = list_get(self, 0)) && m->fn && interval > 0)
        m->interval = interval;
    unlock();
}
static void gone(id self, void *cmd)
{
    end(self, 0);
    dealloc_was(self, cmd);
}

static void open_log(void)
{
    void *d = (void *)-2;
    const char *(*env)(const char *), *h;
    int (*mk)(const char *, unsigned), (*open)(const char *, int, ...);
    char p[300];
    unsigned k = 0, i;
    *(void **)&env = dlsym(d, "getenv");
    *(void **)&mk = dlsym(d, "mkdir");
    *(void **)&open = dlsym(d, "open");
    *(void **)&p_write = dlsym(d, "write");
    if (!env || !mk || !open || !(h = env("HOME")))
        return;
    while (h[k] && k < 260u) { p[k] = h[k]; k++; }
    for (i = 0; i < 13u; i++) p[k++] = "/Library/Logs"[i];
    p[k] = 0;
    mk(p, 0755);
    for (i = 0; i < 14u; i++) p[k++] = "/j3motion.log"[i];
    log_fd = open(p, 0x0209, 0644);     /* write, append, create */
}

__attribute__((constructor)) static void start(void)
{
    static const struct { const char *name; void *fn; } hook[] = {
        { "isAccelerometerAvailable", is_there }, { "isAccelerometerActive", is_active }, { "startAccelerometerUpdates", begin_plain },
        { "startAccelerometerUpdatesToQueue:withHandler:", begin }, { "stopAccelerometerUpdates", end }, { "setAccelerometerDataCallback:info:interval:", set_callback } };
    static const struct { const char *name; long *off; } var[] = {
        { "fAccelerometerHandler", &o_handler }, { "fAccelerometerQueue", &o_queue }, { "fLastAccelerometerNotificationTimestamp", &o_last } };
    void *d = (void *)-2, *m[8], *v;
    int (*base)(uint32_t *);
    uint32_t tb[2] = { 0, 0 };
    unsigned i;
    id c, in;
    open_log();
    *(void **)&p_usleep = dlsym(d, "usleep");
    *(void **)&p_mach = dlsym(d, "mach_absolute_time");
    *(void **)&base = dlsym(d, "mach_timebase_info");
    if (!dlopen("/System/Library/Frameworks/CoreMotion.framework/CoreMotion", 2) || !p_usleep || !p_mach || !base || base(tb) || !tb[1]) { put("not ready\n"); return; }
    tick = (double)tb[0] / (double)tb[1] / 1e9;
    c = objc_getClass("CMMotionManager");
    in = objc_getClass("CMMotionManagerInternal");
    v = c ? class_getInstanceVariable(c, "_internal") : 0;
    if (!v || !in || !class_getInstanceMethod(c, S("onAccelerometer:"))) { put("CoreMotion looks different\n"); return; }
    o_int = ivar_getOffset(v);
    for (i = 0; i < sizeof(var) / sizeof(var[0]); i++) {
        if (!(v = class_getInstanceVariable(in, var[i].name))) { put("missing: "); put(var[i].name); put("\n"); return; }
        *var[i].off = ivar_getOffset(v);
    }
    for (i = 0; i < sizeof(hook) / sizeof(hook[0]); i++)
        if (!(m[i] = class_getInstanceMethod(c, S(hook[i].name)))) { put("missing: "); put(hook[i].name); put("\n"); return; }
    if (!(m[6] = class_getInstanceMethod(c, S("dealloc"))) || !(m[7] = class_getInstanceMethod(c, S("setAccelerometerUpdateInterval:")))) { put("missing: last two\n"); return; }
    *(void **)&interval_was = method_setImplementation(m[7], set_interval);
    *(void **)&dealloc_was = method_setImplementation(m[6], gone);
    for (i = 0; i < sizeof(hook) / sizeof(hook[0]); i++)    /* all or nothing */
        method_setImplementation(m[i], hook[i].fn);
    put("motion sensor for this app: ready\n");
}
