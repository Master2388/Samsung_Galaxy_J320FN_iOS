/* libj3motion.dylib (Run 268): the motion sensor for apps.
 *
 * UIAccelerometer (old apps) and CoreMotion's accelerometer both end in CMMotionManager, which looks for Apple's sensor and finds none here.  This
 * library, loaded by the app, says that there is one, keeps the list of managers that want readings, asks our kernel for them (selector 55 of the
 * service in tools/xnushim_j3/mali.c) and gives them to Apple's own -onAccelerometer:, which does the rest: handler, queue, interval, accelerometerData.
 * Device motion is made from the same readings (motion_fuse.h).  Not served: gyroscope and compass, which this phone does not have.
 * Loaded by the app itself, or by our graphics driver into every app that uses OpenGL (Run 269, gpu/ios-gl/mali_gld.c). */
#include <stdint.h>
typedef void *id;
typedef struct { double t; float x, y, z; } sample;     /* CLAccelerometer::Sample, 20 bytes used */
typedef void (*data_fn)(const sample *, void *);
extern void *dlopen(const char *, int), *dlsym(void *, const char *);
extern id objc_getClass(const char *);
extern void *sel_registerName(const char *), *class_getInstanceMethod(id, void *), *class_getClassMethod(id, void *), *method_setImplementation(void *, void *), *class_getInstanceVariable(id, const char *);
extern long ivar_getOffset(void *);
extern void objc_msgSend(void);
#define SEND(r, ...) ((r (*)(id, void *, ##__VA_ARGS__))objc_msgSend)
#define S(n) sel_registerName(n)

#include "motion_list.h"
#include "motion_fuse.h"
/* CLDeviceMotion::Sample as CoreMotion lays it out, 88 bytes */
typedef struct { double t, w, x, y, z; float user[3], rate[3], field[3]; int level; signed char yaw, bias, ready, pad, fsync, pad2[3]; } motion;
_Static_assert(sizeof(sample) >= 20 && sizeof(motion) == 88 && __builtin_offsetof(motion, user) == 40 && __builtin_offsetof(motion, yaw) == 80 &&
               __builtin_offsetof(motion, fsync) == 84, "CoreMotion's layout");

static long o_int, o_handler, o_queue, o_last, o_dhandler, o_dqueue, o_dlast, o_frame;
static struct fuse fuse;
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
        motion d = { 0 };
        struct fused f;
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
            if (fuse_step(&fuse, s.x, s.y, s.z, &f)) {
                d.t = s.t;
                d.w = f.w; d.x = f.x; d.y = f.y; d.z = f.z;
                d.user[0] = f.ux; d.user[1] = f.uy; d.user[2] = f.uz;
                d.level = -1;           /* no compass */
                d.ready = 1;
            }
            lock();                     /* nobody is taken away while being told; neither way of telling runs the app's code here */
            for (i = 0; i < MANAGERS; i++) {
                struct manager *m = &list[i];
                if (!m->self)
                    continue;
                if (m->fn && due(&m->last, m->interval, s.t))
                    ((data_fn)m->fn)(&s, m->info);
                if (m->on)
                    SEND(void, const sample *)(m->self, S("onAccelerometer:"), &s);
                if (m->dm && d.ready)
                    SEND(void, const motion *)(m->self, S("onDeviceMotion:"), &d);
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
/* iOS believes in the gyroscope and compass of the iPhone 4s; a game that trusts it waits for them for ever */
static signed char is_missing(id self, void *cmd) { (void)self; (void)cmd; return 0; }
static signed char is_active(id self, void *cmd) { signed char r; (void)cmd; lock(); r = (signed char)list_active(self); unlock(); return r; }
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
    if (m) {
        m->on = 0;
        m->fn = 0;
        list_drop(m);
    }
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
/* device motion */
static signed char dm_active(id self, void *cmd) { struct manager *m; signed char r; (void)cmd; lock(); m = list_get(self, 0); r = m && m->dm; unlock(); return r; }
static void dm_begin(id self, void *cmd, unsigned frame, id queue, id handler)
{
    struct manager *m;
    (void)cmd; (void)frame;             /* north is not known here: every frame is "level, any direction" */
    queue = queue ? SEND(id)(queue, S("retain")) : 0;
    handler = handler ? SEND(id)(handler, S("copy")) : 0;
    lock();
    m = list_get(self, 1);
    if (m) {
        char *in = inner(self);
        *(double *)(in + o_dlast) = 0;
        *(unsigned *)(in + o_frame) = 1;
        swap(in, o_dqueue, queue);
        swap(in, o_dhandler, handler);
        m->dm = 1;
    }
    unlock();
    put(m ? "device motion starts\n" : "too many managers\n");
    need_thread();
}
static void dm_begin_queue(id self, void *cmd, id queue, id handler) { dm_begin(self, cmd, 1, queue, handler); }
static void dm_begin_frame(id self, void *cmd, unsigned frame) { dm_begin(self, cmd, frame, 0, 0); }
static void dm_begin_plain(id self, void *cmd) { dm_begin(self, cmd, 1, 0, 0); }
static void dm_end(id self, void *cmd)
{
    struct manager *m;
    (void)cmd;
    lock();
    m = list_get(self, 0);
    if (m && m->dm) {
        char *in = inner(self);
        swap(in, o_dqueue, 0);
        swap(in, o_dhandler, 0);
        m->dm = 0;
        list_drop(m);
    }
    unlock();
}
static unsigned dm_frames(id self, void *cmd) { (void)self; (void)cmd; return 1; }

static void gone(id self, void *cmd)
{
    end(self, 0);
    dm_end(self, 0);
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
        { "startAccelerometerUpdatesToQueue:withHandler:", begin }, { "stopAccelerometerUpdates", end }, { "setAccelerometerDataCallback:info:interval:", set_callback },
        { "isGyroAvailable", is_missing }, { "isMagnetometerAvailable", is_missing }, { "isDeviceMotionAvailable", is_there }, { "isDeviceMotionActive", dm_active }, { "startDeviceMotionUpdates", dm_begin_plain }, { "stopDeviceMotionUpdates", dm_end },
        { "startDeviceMotionUpdatesToQueue:withHandler:", dm_begin_queue }, { "startDeviceMotionUpdatesUsingReferenceFrame:", dm_begin_frame },
        { "startDeviceMotionUpdatesUsingReferenceFrame:toQueue:withHandler:", dm_begin } };
    static const struct { const char *name; long *off; } var[] = {
        { "fAccelerometerHandler", &o_handler }, { "fAccelerometerQueue", &o_queue }, { "fLastAccelerometerNotificationTimestamp", &o_last },
        { "fDeviceMotionHandler", &o_dhandler }, { "fDeviceMotionQueue", &o_dqueue }, { "fLastDeviceMotionNotificationTimestamp", &o_dlast }, { "fAttitudeReferenceFrame", &o_frame } };
    void *d = (void *)-2, *m[sizeof(hook) / sizeof(hook[0])], *gone_m, *step_m, *frames_m, *v;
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
    if (!v || !in || !class_getInstanceMethod(c, S("onAccelerometer:")) || !class_getInstanceMethod(c, S("onDeviceMotion:"))) { put("CoreMotion looks different\n"); return; }
    o_int = ivar_getOffset(v);
    for (i = 0; i < sizeof(var) / sizeof(var[0]); i++) {
        if (!(v = class_getInstanceVariable(in, var[i].name))) { put("missing: "); put(var[i].name); put("\n"); return; }
        *var[i].off = ivar_getOffset(v);
    }
    for (i = 0; i < sizeof(hook) / sizeof(hook[0]); i++)
        if (!(m[i] = class_getInstanceMethod(c, S(hook[i].name)))) { put("missing: "); put(hook[i].name); put("\n"); return; }
    gone_m = class_getInstanceMethod(c, S("dealloc"));
    step_m = class_getInstanceMethod(c, S("setAccelerometerUpdateInterval:"));
    frames_m = class_getClassMethod(c, S("availableAttitudeReferenceFrames"));
    if (!gone_m || !step_m || !frames_m) { put("missing: last three\n"); return; }
    method_setImplementation(frames_m, dm_frames);
    *(void **)&interval_was = method_setImplementation(step_m, set_interval);
    *(void **)&dealloc_was = method_setImplementation(gone_m, gone);
    for (i = 0; i < sizeof(hook) / sizeof(hook[0]); i++)    /* all or nothing */
        method_setImplementation(m[i], hook[i].fn);
    put("motion sensor for this app: ready\n");
}
