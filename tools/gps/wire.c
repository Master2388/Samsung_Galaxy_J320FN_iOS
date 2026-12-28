/* TWRP only, loaded into gpsd first (LD_PRELOAD): writes down what gpsd and the GPS chip say to each other, /tmp/gps/wire.bin:
 * for each piece: milliseconds, direction (0 to the chip, 1 from it), length, bytes.  The file can contain a position: it stays on the Mac.
 * Also: "this phone has no motion sensors", because Android's sensor service does not run in TWRP and gpsd would wait for it for ever. */
typedef unsigned int u32; typedef long s32;
extern void *dlsym(void *, const char *); extern int strcmp(const char *, const char *); extern int clock_gettime(int, void *);
static int wire = -1, out = -1; static volatile int busy;
static s32 (*rd)(int, void *, u32), (*wr)(int, const void *, u32); static int (*op)(const char *, int, u32);
static void find(void)
{
    rd = (s32 (*)(int, void *, u32))dlsym((void *)-2, "read"); wr = (s32 (*)(int, const void *, u32))dlsym((void *)-2, "write");
    op = (int (*)(const char *, int, u32))dlsym((void *)-2, "open");
}
static void note(u32 dir, const void *p, s32 n)
{
    u32 t[2], h[3];
    if (n <= 0 || out < 0) return;
    clock_gettime(1, t);
    h[0] = t[0] * 1000u + t[1] / 1000000u; h[1] = dir; h[2] = (u32)n;
    while (__sync_lock_test_and_set(&busy, 1)) ;
    wr(out, h, 12); wr(out, p, (u32)n);
    __sync_lock_release(&busy);
}
int open(const char *p, int fl, u32 mode)
{
    int f;
    if (!op) find();
    f = op(p, fl, mode);
    if (f >= 0 && !strcmp(p, "/dev/ttyS3")) { wire = f; if (out < 0) out = op("/tmp/gps/wire.bin", 0x641, 0600); }
    return f;
}
int __open_2(const char *p, int fl) { return open(p, fl, 0); }
s32 read(int f, void *p, u32 n) { s32 r; if (!rd) find(); r = rd(f, p, n); if (f == wire) note(1, p, r); return r; }
s32 write(int f, const void *p, u32 n) { s32 r; if (!wr) find(); r = wr(f, p, n); if (f == wire) note(0, p, r); return r; }
void *_ZN7android13SensorManagerC1Ev(void *t) { return t; }
s32 _ZNK7android13SensorManager13getSensorListEPPKPKNS_6SensorE(void *t, void **l) { (void)t; if (l) *l = 0; return 0; }
void *_ZN7android13SensorManager16getDefaultSensorEi(void *t, int k) { (void)t; (void)k; return 0; }
void _ZN7android13SensorManager16createEventQueueEv(void **sp, void *t) { (void)t; *sp = 0; }
