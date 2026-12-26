/* cc tests/memostep_test.c && ./a.out   the steps of Voice Memos: arguments and results stay the same, errors are written, privacy: only the listed texts */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
static int gettimeofday(void *t, void *z) { (void)z; ((unsigned *)t)[0] = 1; return 0; }
typedef void *id, *SEL, *Class, *Method;
typedef void (*IMP)(void);
static char text[20000];
static void put(const char *s) { assert(strlen(text) + strlen(s) < sizeof text); strcat(text, s); }
static void hex(unsigned v) { char b[16]; snprintf(b, sizeof b, " 0x%08x", v); put(b); }
static struct meth { const char *n; IMP f; } meths[64];
static unsigned nm;
static int cls[2];
static Class objc_getClass(const char *n) { return strcmp(n, "AVAudioSession") ? &cls[0] : 0; }
static Class object_getClass(void *c) { assert(c == &cls[0]); return &cls[1]; }
static SEL sel_registerName(const char *n) { return (void *)n; }
static unsigned long seen[6];
static unsigned long orig(void *s, void *m, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{ seen[0] = (unsigned long)s; seen[1] = (unsigned long)m; seen[2] = a; seen[3] = b; seen[4] = c; seen[5] = d; if (b > 4096) *(unsigned long *)b = 100; return 0x1200; }
static Method class_getInstanceMethod(Class c, SEL s) { (void)c; meths[nm].n = s; meths[nm].f = (IMP)orig; return &meths[nm++]; }
static IMP method_getImplementation(Method m) { return ((struct meth *)m)->f; }
static IMP method_setImplementation(Method m, IMP f) { IMP o = ((struct meth *)m)->f; ((struct meth *)m)->f = f; return o; }
#include "../tools/iosbin/memostep.h"
/* 100 = an error with 200 below it; 300 = its dictionary; 400 = a name */
static unsigned long send(void *o, void *s, ...)
{
    unsigned long v = (unsigned long)o, k; va_list l; va_start(l, s); k = va_arg(l, unsigned long); va_end(l);
    if (!strcmp(s, "stringWithUTF8String:")) return k;
    if (!strcmp(s, "objectForKey:")) return v == 300 && !strcmp((char *)k, "NSUnderlyingError") ? 200 : v == 301 && !strcmp((char *)k, "ErrorStatus") ? 500 : 0;
    if (!strcmp(s, "domain") || !strcmp(s, "UTF8String")) return !strcmp(s, "domain") ? 400 : (unsigned long)"AVFoundationErrorDomain";
    if (!strcmp(s, "code")) return v == 100 ? 11 : 12;
    if (!strcmp(s, "userInfo")) return v == 100 ? 300 : 0;
    if (!strcmp(s, "intValue")) return 77;
    assert(!"asked for something that is not on the list");
}
static ms_fn hooked(const char *n) { unsigned i; for (i = 0; i < nm; i++) if (!strcmp(meths[i].n, n)) return (ms_fn)meths[i].f; assert(0); return 0; }
int main(void)
{
    unsigned long e = 0; unsigned i;
    memo_hook(); assert(!nm);                   /* nothing without objc_msgSend */
    ms_send = send; memo_hook(); assert(ms_ok == 0x87ffffff && nm == 28);
    memo_hook(); assert(nm == 28);              /* once only */
    text[0] = 0;
    assert(hooked("initWithDevice:error:")((void *)1, (void *)2, 3, (unsigned long)&e, 5, 6) == 0x1200 && e == 100 && seen[0] == 1 && seen[2] == 3 && seen[5] == 6 && !strstr(text, "error 0x"));
    ms_was[16] = 0; i = 0; (void)i;
    text[0] = 0; assert(hooked("startCaptureSession")((void *)1, 0, 0, 0, 0, 0) == 0x1200 && strstr(text, "startCaptureSession 0x00000000\n"));     /* only the low byte counts */
    text[0] = 0; hooked("_postRuntimeError:")((void *)1, 0, 100, 0, 0, 0); assert(strstr(text, " error 0x0000000b AVFoundationErrorDomain error 0x0000000c AVFoundationErrorDomain\n"));
    text[0] = 0; hooked("_handleNotification:payload:")((void *)1, 0, 400, 301, 0, 0); assert(strstr(text, " status 0x0000004d\n"));
    for (i = 0; i < 700; i++) { text[0] = 0; assert(hooked("isConnected")((void *)1, 0, 0, 0, 0, 0) == 0x1200); }
    assert(!text[0]);                           /* the number of lines has a limit */
    puts("memostep ok");
    return 0;
}
