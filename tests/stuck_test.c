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
    puts("stuck ok");
    return 0;
}
