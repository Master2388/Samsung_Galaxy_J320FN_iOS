/* Host test of tools/motion/motion_list.h: who gets readings of the motion sensor, and how often. */
#include <assert.h>
#include <stdio.h>
#include "../tools/motion/motion_list.h"
int main(void)
{
    int a[MANAGERS + 1], i, n;
    double last = 0, t;
    struct manager *m;
    assert(!list_any() && !list_get(&a[0], 0) && !list_active(&a[0]));
    for (i = 0; i < MANAGERS; i++) {
        assert((m = list_get(&a[i], 1)) && !list_active(&a[i]));
        m->on = 1;
        assert(list_active(&a[i]) && list_get(&a[i], 1) == m && list_get(&a[i], 0) == m);
    }
    assert(!list_get(&a[MANAGERS], 1));                 /* full: refused, nobody loses his place */
    list_drop(list_get(&a[3], 0));
    assert(!list_active(&a[3]) && list_any() && list_get(&a[MANAGERS], 1) && !list_get(&a[3], 0));
    for (i = 0; i <= MANAGERS; i++)
        if ((m = list_get(&a[i], 0))) list_drop(m);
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
