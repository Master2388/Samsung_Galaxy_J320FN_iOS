/* TWRP only: starts GPS through the phone's own Android library (gps.default.so), as Android would, and says how many satellites are heard.
 * A position is never printed or saved here: only that there is one, after how long, and how exact it says it is.
 * No C library headers: the few functions come from the phone's own libc (Android 5.1). */
typedef unsigned int u32; typedef long long s64;
extern int printf(const char *, ...); extern int fflush(void *); extern unsigned sleep(unsigned); extern int atoi(const char *);
extern s64 time(void *); extern void *dlopen(const char *, int); extern void *dlsym(void *, const char *); extern const char *dlerror(void);
extern int pthread_create(void *, void *, void *(*)(void *), void *); extern void _exit(int);
extern void __libc_init(void *, void (*)(void), int (*)(int, char **), const void *);

static u32 t0, fixes; static volatile u32 seen, best;
static u32 since(void) { return (u32)time(0) - t0; }
static void location(char *l)
{
    if (!fixes++) { printf("[%3u s] POSITION FOUND, exact to about %d m (not shown)\n", since(), (int)*(float *)(l + 40)); fflush(0); }
}
static void status(int *s) { static const char *n[] = { "none", "session begins", "session ends", "chip on", "chip off" }; printf("[%3u s] %s\n", since(), (u32)s[1] < 5 ? n[s[1]] : "?"); fflush(0); }
static void sats(int *s)
{
    int i, n = s[1], strong = 0, top = 0;
    if (n < 0 || n > 32) n = 0;
    for (i = 0; i < n; i++) { int snr = (int)*(float *)((char *)s + 8 + 20 * i + 8); if (snr > 0) strong++; if (snr > top) top = snr; }
    if (strong != (int)seen || top > (int)best) { printf("[%3u s] satellites heard %d of %d looked for, strongest %d dB\n", since(), strong, n, top); fflush(0); }
    seen = (u32)strong; if (top > (int)best) best = (u32)top;
}
static void nothing(void) { }
static u32 thread(const char *name, void (*f)(void *), void *a) { u32 t = 0; (void)name; pthread_create(&t, 0, (void *(*)(void *))(void *)f, a); return t; }
static struct { u32 size; void *f[9]; } cb = { 40, { location, status, sats, nothing, nothing, nothing, nothing, thread, nothing } };

static int main_(int n, char **v)
{
    int secs = n > 1 ? atoi(v[1]) : 60, i;
    void *h = dlopen("/system/lib/hw/gps.default.so", 2), *dev = 0; char *m; void **g;
    t0 = (u32)time(0);
    if (!h || !(m = dlsym(h, "HMI"))) { printf("library: %s\n", dlerror()); return 1; }
    if (((int (**)(void *, const char *, void **))*(void **)(m + 20))[0](m, "gps", &dev) || !dev) { printf("library does not open\n"); return 1; }
    g = (*(void **(**)(void *))((char *)dev + 64))(dev);
    if (!g) { printf("no GPS in the library\n"); return 1; }
    printf("[%3u s] library ready\n", since()); fflush(0);
    i = ((int (*)(void *))g[1])(&cb); printf("[%3u s] init %d\n", since(), i); fflush(0);
    i = ((int (*)(s64, s64, int))g[5])((s64)time(0) * 1000, 0, 0); (void)i;
    i = ((int (*)(u32, u32, u32, u32, u32))g[8])(0, 0, 1000, 0, 0); printf("[%3u s] on its own, without a network: %d\n", since(), i);
    i = ((int (*)(void))g[2])(); printf("[%3u s] start %d\n", since(), i); fflush(0);
    while ((int)since() < secs) sleep(1);
    ((int (*)(void))g[3])(); sleep(2);
    printf("end: strongest %u dB, positions %u\n", best, fixes); fflush(0);
    _exit(0);
    return 0;
}
static void *const none[2] = { (void *)-1, 0 };
static const struct { const void *a, *b, *c; } structors = { none, none, none };
__attribute__((used)) static void go(void *sp) { __libc_init(sp, 0, main_, &structors); }
__attribute__((naked, noreturn)) void _start(void) { __asm__("mov r0, sp\n b go"); }
