/* Host test for tools/iosbin/memoprox.h: the sensor is asked for only while playing through the earpiece, and Apple's own steps still run. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
typedef void *Class, *Method; typedef void (*IMP)(void);
typedef unsigned long (*ms_fn)(void *, void *, unsigned long, unsigned long, unsigned long, unsigned long);
static const char *port = "Receiver"; static unsigned long monitor; static int apple;
static void put(const char *s) { (void)s; } static void hex(unsigned v) { (void)v; }
static Class objc_getClass(const char *n) { return (void *)n; }
static void *sel_registerName(const char *n) { return (void *)n; }
static unsigned long o_begin(void *s, void *c, unsigned long a, unsigned long b, unsigned long x, unsigned long d) { (void)s; (void)c; (void)x; (void)d; assert(a == 5 && b == 6); apple++; return 9; }
static struct m { IMP f; } m[2] = { { (IMP)o_begin }, { (IMP)o_begin } };
static Method class_getInstanceMethod(Class c, void *s) { assert(!strcmp(c, "RCRecordingsTableViewController")); return &m[!!strstr(s, "Stop")]; }
static IMP method_getImplementation(Method x) { return ((struct m *)x)->f; }
static void method_setImplementation(Method x, IMP f) { ((struct m *)x)->f = f; }
static unsigned long send(void *o, void *s, ...)
{
    unsigned long k; va_list l; va_start(l, s); k = va_arg(l, unsigned long); va_end(l);
    if (!strcmp(s, "stringWithUTF8String:")) return k;
    if (!strcmp(s, "isEqualToString:")) return 0xab00ul | !strcmp(o, (char *)k);
    if (!strcmp(s, "portType")) return (unsigned long)port;
    if (!strcmp(s, "setProximityMonitoringEnabled:")) { monitor = k; return 0; }
    return !strcmp(s, "isProximityMonitoringEnabled") ? monitor : (unsigned long)o;
}
static unsigned long (*ms_send)(void *, void *, ...) = send;
static unsigned long ms_ask(unsigned long o, const char *w) { return o ? ms_send((void *)o, sel_registerName(w), 0ul) : 0; }
#include "../tools/iosbin/memoprox.h"
int main(void)
{
    int i;
    mp_hook(); mp_hook();                       /* twice must not hook itself */
    for (i = 0; i < 2; i++) {
        assert(((ms_fn)m[0].f)(0, 0, 5, 6, 0, 0) == 9 && monitor == 1);
        assert(((ms_fn)m[1].f)(0, 0, 5, 6, 0, 0) == 9 && monitor == 0);
    }
    port = "Speaker"; ((ms_fn)m[0].f)(0, 0, 5, 6, 0, 0); assert(monitor == 0 && apple == 5);
    puts("memoprox OK"); return 0;
}
