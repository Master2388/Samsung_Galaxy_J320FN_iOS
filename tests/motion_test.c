/* Host test of tools/motion/motion_list.h: who gets readings of the motion sensor, and how often. */
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "../tools/motion/motion_list.h"
#include "../tools/motion/motion_fuse.h"
static void drop(struct manager *m) { m->on = m->dm = 0; m->fn = 0; list_drop(m); }
/* Apple's own sum, from the code of CoreMotion */
static void down(const struct fused *o, double *g)
{
    g[0] = 2 * (o->w * o->y - o->x * o->z); g[1] = -2 * (o->w * o->x + o->y * o->z); g[2] = 2 * (o->x * o->x + o->y * o->y) - 1;
}
static void fuse_test(void)
{
    struct fuse f;
    struct fused o = { 0 };
    double g[3], a[3], n, p, r;
    int i, k;
    for (i = 0; i < 20000; i++) {       /* any position: the way down comes back out, and it is a proper rotation */
        for (n = k = 0; k < 3; k++) { a[k] = ((long long)i * (k * 7919 + 104729) % 2001) / 1000.0 - 1; n += a[k] * a[k]; }
        n = sqrt(n); if (n < .3) continue;
        f = (struct fuse){ 0 };
        assert(fuse_step(&f, a[0] / n, a[1] / n, a[2] / n, &o));
        down(&o, g);
        assert(fabs(o.w * o.w + o.x * o.x + o.y * o.y + o.z * o.z - 1) < 1e-9);
        for (k = 0; k < 3; k++) assert(fabs(g[k] - a[k] / n) < 1e-6);
        assert(fabsf(o.ux) < 1e-6 && fabsf(o.uz) < 1e-6);
    }
    for (p = -80; p <= 80; p += 10) for (r = -170; r <= 170; r += 10) {        /* roll and pitch as Apple names them, no yaw */
        double P = p * M_PI / 180, R = r * M_PI / 180;
        f = (struct fuse){ 0 };
        fuse_step(&f, sin(R) * cos(P), -sin(P), -cos(R) * cos(P), &o);
        assert(fabs(o.w - cos(P / 2) * cos(R / 2)) < 1e-6 && fabs(o.x - sin(P / 2) * cos(R / 2)) < 1e-6 && fabs(o.y - cos(P / 2) * sin(R / 2)) < 1e-6);
    }
    f = (struct fuse){ 0 };             /* steering: from flat to 45 degrees; after a quarter of a second it is nearly there */
    fuse_step(&f, 0, 0, -1, &o);
    for (i = 0; i < 8; i++) fuse_step(&f, .7071, 0, -.7071, &o);
    down(&o, g); assert(g[0] > .66 && g[0] < .7072);
    for (i = 0; i < 30; i++) fuse_step(&f, .7071 + (i & 1 ? .5 : -.5), 0, -.7071, &o);         /* shaken by half a g: still about there (1.2 g is too much for it) */
    down(&o, g); assert(g[0] > .45 && g[0] < .9);
    for (i = 0; i < 30; i++) assert(fuse_step(&f, 0, 0, 0, &o));       /* falling: keeps the last one */
    f = (struct fuse){ 0 }; assert(!fuse_step(&f, 0, 0, 0, &o));
    fuse_step(&f, 0, 0, -1, &o);
    for (i = k = 0; i < 100; i++) k += fuse_step(&f, 0, 0, 1, &o);     /* turned over at once */
    down(&o, g); assert(k > 95 && g[2] > .99);
}
int main(void)
{
    int a[MANAGERS + 1], i, n;
    double last = 0, t;
    struct manager *m;
    fuse_test();
    assert(!list_any() && !list_get(&a[0], 0) && !list_active(&a[0]));
    for (i = 0; i < MANAGERS; i++) {
        assert((m = list_get(&a[i], 1)) && !list_active(&a[i]));
        m->on = 1;
        assert(list_active(&a[i]) && list_get(&a[i], 1) == m && list_get(&a[i], 0) == m);
    }
    assert(!list_get(&a[MANAGERS], 1));                 /* full: refused, nobody loses his place */
    m = list_get(&a[3], 0); m->dm = 1; m->on = 0; list_drop(m); assert(list_get(&a[3], 0));        /* still wants the other one */
    drop(list_get(&a[3], 0));
    assert(!list_active(&a[3]) && list_any() && list_get(&a[MANAGERS], 1) && !list_get(&a[3], 0));
    for (i = 0; i <= MANAGERS; i++)
        if ((m = list_get(&a[i], 0))) drop(m);
    assert(!list_any());
    m = list_get(&a[1], 1); m->fn = &a; assert(list_any() && list_active(&a[1]));
    for (n = 0, t = 1; t < 11; t += 0.031) n += due(&last, 1.0 / 30, t);        /* all of them */
    assert(n > 315);
    for (n = 0, last = 0, t = 1; t < 11; t += 0.031) n += due(&last, 0.1, t);
    assert(n > 75 && n < 112);
    for (n = 0, last = 0, t = 1; t < 11; t += 0.031) n += due(&last, 1.0, t);
    assert(n >= 10 && n <= 12);
    puts("motion OK");
    return 0;
}
