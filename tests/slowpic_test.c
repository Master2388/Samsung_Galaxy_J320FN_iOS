#include <assert.h>
#include <string.h>
#include "../gpu/ios-gl/slowpic.h"
int main(void)
{
    static struct slowpic s; char b[420]; uint32_t t = 5000, i, k, r, lines = 0, now;
    s.last_ms = t;
    sp_add(&s, 720, 1280, 0xa1234000u, 0, 100, 'f' | 'v' << 8, t + 3); sp_add(&s, 128, 64, 0xa2000000u, 1, 7, 0, t + 9);
    s.wait_us = 6100; s.sub_us = 1999;
    k = sp_end(&s, t += 31, 13 * 3600 + 5 * 60 + 7, ", draw 5", b, sizeof b);
    assert(k == strlen(b) && !strcmp(b, "[SLOW] 13:05:07 31 ms, submit 1 wait 6, draw 5 | 2 jobs 720x1280@a1234+3,100fv 128x64L@a2000+9,7-\n"));
    assert(!sp_end(&s, t += 16, 0, "", b, sizeof b) && !s.n);           /* quick */
    assert(!sp_end(&s, t += 4000, 0, "", b, sizeof b));                 /* idle */
    for (i = 0; i < 100; i++) sp_add(&s, 65535, 65535, ~0u, 1, ~0u, 200, t + 99999);
    for (r = 1; r < sizeof b; r++) { struct slowpic c = s; char *p = b + sizeof b - r; memset(b, 0x55, sizeof b); k = sp_end(&c, t + 30, ~0u, ", more", p, r); assert(k < r && p[k < r ? k : 0] == 0 && b[sizeof b - r ? sizeof b - r - 1 : 0] == 0x55); }
    for (now = t, i = 0; i < 4000; i++) lines += sp_end(&s, now += 30, 0, "", b, sizeof b) != 0;     /* two minutes of slow pictures */
    assert(lines >= 150 && lines <= 200);
    for (i = 0; i < 60000; i++) sp_end(&s, now += 30, 0, "", b, sizeof b);
    assert(s.lines == 1500);
    puts("slowpic OK");
    return 0;
}
