/* The watcher in gpu/ios-gl/bb_stuck.h: a thread is told once, at its third look without moving, and never while it moves. */
#include <assert.h>
#include <stdio.h>
#define STUCK_TEST
#include "../gpu/ios-gl/bb_stuck.h"
int main(void)
{
    static struct stuck s;
    static uint8_t h[STUCK_OLD];
    int told[3] = { 0, 0, 0 };
    for (unsigned look = 0; look < 1000; look++) {
        told[0] += stuck_seen(&s, h, 100, 1);                          /* never moves */
        told[1] += stuck_seen(&s, h, 1000 + look, 2);                  /* moves every time */
        told[2] += stuck_seen(&s, h, look < 500 ? 5000 + look : 9, 3); /* gets stuck at look 500 */
        assert(told[0] == (look >= 2) && !told[1] && told[2] == (look >= 502));
        stuck_next(&s, h);
    }
    for (unsigned look = 0; look < 5; look++) {                         /* more threads and places than there is room for */
        for (unsigned i = 0; i < 500; i++) (void)stuck_seen(&s, h, i + 1, look * 500 + i);
        assert(s.n == STUCK_OLD && s.nt <= 128);
        stuck_next(&s, h);
    }
    static struct ports p;
    for (unsigned look = 0; look < 20; look++) {
        assert(!port_seen(&p, 1, 7, look * 5, look % 3));               /* busy, but served */
        assert(!port_seen(&p, 2, 0, 0, 0));                             /* never in a set */
        assert(port_seen(&p, 3, look < 5 || look >= 12 ? 7 : 0, 1, 0) == (look == 7 ? 2 : look == 12 ? 3 : 0));    /* set aside, then back */
        assert(port_seen(&p, 4, 7, look < 15 ? 9 : look, look >= 4) == (look == 6 ? 1 : look == 15 ? 3 : 0));      /* not served for a while */
        assert(!port_seen(&p, 5, look % 4 == 1 ? 0 : 7, 2, 0));         /* set aside for a moment, as is normal */
    }
    assert(p.n == 5 && p.set[2] == 7);
    for (unsigned i = 0; i < 1000; i++) (void)port_seen(&p, 100 + i, 0, 0, 1);
    assert(p.n == PORTS);
    puts("stuck ok");
    return 0;
}
