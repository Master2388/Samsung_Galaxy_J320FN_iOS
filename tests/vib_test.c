/* Host test (macOS) of the vibration part of tools/iosbin/j3media.c, with real CoreFoundation objects and a pretend IOKit. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <CoreFoundation/CoreFoundation.h>
void *real_dlsym(void *, const char *) __asm__("_dlsym");
static void *fake_dlsym(void *h, const char *n);
#define dlsym fake_dlsym
#include "../tools/iosbin/j3media.c"
#undef dlsym
static unsigned got[65], got_n, got_op, opens, passed, finds;
static const char *asked;
static int f_open(unsigned s, unsigned t, unsigned k, unsigned *c) { (void)t; (void)k; assert(s == 77); opens++; *c = 5; return 0; }
static int f_call(unsigned c, unsigned sel, const unsigned long long *in, unsigned n, const void *w, unsigned size, unsigned long long *o, unsigned *on, void *x, unsigned *y)
{
    (void)o; (void)x; (void)y;
    assert(c == 5 && sel == 53 && n == 1 && *on == 4 && size <= 260 && !(size & 3) && (*in == 3 ? size >= 8 : !size && !w));
    got_op = (unsigned)*in; got_n = size / 4; if (w) memcpy(got, w, size);
    return 0;
}
static const void *f_matching(const char *n) { asked = n; return CFStringCreateWithCString(0, n, 0x600); }
static unsigned f_find(unsigned p, const void *d) { (void)p; finds++; CFRelease(d); return !strcmp(asked, "SGXDriver543") ? 77 : 0; }
static int f_set(unsigned e, const void *p) { (void)e; (void)p; passed++; return 9; }
static void *fake_dlsym(void *h, const char *n)
{
    if (!strcmp(n, "IOServiceOpen")) return (void *)f_open;
    if (!strcmp(n, "IOConnectCallMethod")) return (void *)f_call;
    if (!strcmp(n, "IOServiceMatching")) return (void *)f_matching;
    if (!strcmp(n, "sigaction")) return 0;      /* so that the library's own start ends at once */
    return real_dlsym(h, n);
}
static const void *make(int again, int pairs, const int *ms)   /* on, off, on, ... */
{
    CFMutableArrayRef a = CFArrayCreateMutable(0, 0, &kCFTypeArrayCallBacks);
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(0, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks), how = CFDictionaryCreateMutable(0, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (int i = 0; i < pairs; i++) {
        CFNumberRef n = CFNumberCreate(0, kCFNumberSInt32Type, &ms[i]);
        CFArrayAppendValue(a, i & 1 ? (const void *)kCFBooleanFalse : how); CFArrayAppendValue(a, n); CFRelease(n);
    }
    CFDictionarySetValue(d, CFSTR("hertz_millisecs"), a); CFDictionarySetValue(d, CFSTR("repeat"), again ? kCFBooleanTrue : kCFBooleanFalse);
    CFRelease(a); CFRelease(how);
    return d;
}
static unsigned prefs_asked;
static const void *f_prefs(const void *k, const void *a, const void *u, const void *h) { (void)k; (void)a; (void)u; (void)h; prefs_asked++; return 0; }
static unsigned long step_a[6];
static unsigned long f_step(void *s, void *m, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{
    step_a[0] = (unsigned long)s; step_a[1] = (unsigned long)m; step_a[2] = a; step_a[3] = b; step_a[4] = c; step_a[5] = d;
    if (a > 100) *(unsigned long *)a = 9;
    return 0xab00;
}
static unsigned long f_send(void *e, void *m) { assert(e == (void *)9 && m == (void *)8); return 5; }
static void *f_sel(const char *n) { assert(!strcmp(n, "code")); return (void *)8; }
static int f_unit(void *u) { assert(u == (void *)7); return -50; }
int main(void)
{
    int ms[80], i, zero = 0;
    const void *d;
    for (i = 0; i < 80; i++) ms[i] = 100 + i;
    io_was[IO_FIND] = (void *)f_find; io_was[IO_NAMED] = (void *)f_matching; io_was[IO_SET] = (void *)f_set;
    d = make(0, 2, ms);
    assert(my_set(77, d) == 9 && passed == 1);                          /* nobody asked for the vibrator yet: not ours */
    d = my_named("vibrators"); assert(!vib_dict && !my_find(0, d));     /* another device goes to IOKit */
    d = my_named("vibrator"); assert(vib_dict == d && my_find(0, d) == 77 && vib == 77 && !vib_dict);
    d = my_named("vibrator"); i = (int)finds; assert(my_find(0, d) == 77 && finds == (unsigned)i + 1);
    d = make(1, 2, ms); assert(!my_set(77, d) && got_op == 3 && got_n == 3 && got[0] == 1 && got[1] == (0x80000000u | 100) && got[2] == 101);
    d = CFNumberCreate(0, kCFNumberSInt32Type, &zero); assert(!my_set(77, d) && got_op == 4 && !got_n);
    d = make(0, 80, ms); assert(!my_set(77, d) && got_op == 3 && got_n == 65 && !got[0] && got[64] == 163);     /* no more than fits */
    d = make(0, 0, ms); assert(!my_set(77, d) && got_op == 4);
    assert(!my_set(77, 0) && got_op == 4 && my_set(78, d) == 9 && opens == 1 && passed == 2);
    {   /* the steps: what they are given and what they return stays the same (Run 249) */
        unsigned long e = 0;
        o_send = (unsigned long (*)(void *, void *))f_send; o_sel = (void *(*)(const char *))f_sel;
        for (i = 0; i < (int)STEPS; i++) step_was[i] = (step_fn)f_step;
        assert(step_6((void *)1, (void *)2, (unsigned long)&e, 4, 5, 6) == 0xab00 && e == 9 && step_a[0] == 1 && step_a[3] == 4 && step_a[5] == 6 && step_look == 0);
        step_4((void *)1, (void *)2, 0, 4, 5, 6); assert(step_look == 4);
        assert(step_5((void *)1, (void *)2, 3, 4, 5, 6) == 0xab00 && step_a[2] == 3);
        unit_was = f_unit; assert(my_unit_start((void *)7) == -50);
    }
    {   /* the list with the microphone, as iOS reads it (Run 248) */
        CFDictionaryRef info, s, a, m; CFArrayRef list; int v = 0;
        prefs_was = f_prefs;
        assert(!mic_make());
        info = my_prefs(CFSTR("CaptureSourceInfo"), CFSTR("com.apple.celestial"), 0, 0);
        assert(info && CFNumberGetValue(CFDictionaryGetValue(info, CFSTR("Version")), kCFNumberIntType, &v) && v == 37 && !CFDictionaryGetValue(info, CFSTR("DependentUserDefaults")));
        list = CFDictionaryGetValue(info, CFSTR("Sources")); assert(CFArrayGetCount(list) == 1);
        s = CFArrayGetValueAtIndex(list, 0); assert(CFEqual(CFDictionaryGetValue(s, CFSTR("MediaType")), CFSTR("soun")));
        a = CFDictionaryGetValue(s, CFSTR("Attributes")); assert(CFDictionaryGetCount(a) == 6);
        assert(CFNumberGetValue(CFDictionaryGetValue(a, CFSTR("SourceType")), kCFNumberIntType, &v) && v == 2);
        m = CFDictionaryGetValue(a, CFSTR("AudioSettingsForPresetsMap")); assert(CFDictionaryGetCount(m) == 13);
        assert(CFDictionaryGetCount(CFDictionaryGetValue(m, CFSTR("AVCaptureSessionPresetLow"))) == 5 && CFDictionaryGetCount(CFDictionaryGetValue(m, CFSTR("AVCaptureSessionPresetHigh"))) == 2);
        for (i = 0; i < 50; i++) CFRelease(my_prefs(CFSTR("CaptureSourceInfo"), 0, 0, 0));   /* ours stays */
        assert(CFGetRetainCount(info) >= 2 && !my_prefs(CFSTR("VideoCaptureSourceInfo"), 0, 0, 0) && !my_prefs(0, 0, 0, 0) && prefs_asked == 2);
    }
    puts("vib ok");
    return 0;
}
