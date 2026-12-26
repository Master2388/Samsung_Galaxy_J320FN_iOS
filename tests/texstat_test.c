/* Host test of gpu/ios-gl/texstat.h */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../gpu/ios-gl/texstat.h"
int main(void)
{
    static uint8_t img[300 * 200 * 2];
    uint32_t mean, i, x, y, sharp, soft;
    for (i = 0; i < sizeof(img); i++) img[i] = (uint8_t)rand();
    sharp = ts_sharp(img, 600, 300, 200, 2, &mean); assert(sharp > 1000 && mean > 120 && mean < 135);
    for (y = 0; y < 200; y++) for (x = 0; x < 300; x++) img[y * 600 + x * 2] = (uint8_t)(x / 4 + y / 4);
    soft = ts_sharp(img, 600, 300, 200, 2, &mean); assert(soft < 16 && soft > 0);
    assert(!ts_sharp(img, 1, 1, 1, 1, &mean) && !ts_sharp(0, 1, 9, 9, 1, &mean));
    {
        uint8_t *big = malloc(4096 * 3); memset(big, 7, 4096 * 3);     /* reads only inside the picture */
        assert(!ts_sharp(big, 4096, 4096, 3, 1, &mean) && mean == 7); free(big);
    }
    {
        const int16_t s[2] = { -32767, 16384 }; const uint16_t u[2] = { 65535, 0 }, h[4] = { 0x3c00, 0xc000, 0x3555, 0x0001 }; const float f[2] = { -2.5f, 8.0f };
        assert(ts_value((void *)s, 0x1402, 1, 0) == -1.0f && ts_value((void *)s, 0x1402, 0, 1) == 16384.0f && ts_value((void *)u, 0x1403, 1, 0) == 1.0f);
        assert(ts_value((void *)f, 0x1406, 0, 0) == -2.5f && ts_value((void *)f, 0x1234, 0, 0) == 0.0f);
        assert(ts_value((void *)h, 0x8d61, 0, 0) == 1.0f && ts_value((void *)h, 0x8d61, 0, 1) == -2.0f && fabsf(ts_value((void *)h, 0x140b, 0, 2) - 0.33325f) < 1e-4f);
        assert(ts_value((void *)h, 0x140b, 0, 3) > 0 && ts_value((void *)h, 0x140b, 0, 3) < 1e-7f);
        assert(ts_size(0x1401) == 1 && ts_size(0x8d61) == 2 && ts_size(0x1406) == 4 && !ts_size(5));
    }
    {
        const uint16_t v[3][3] = { { 10, 65535, 9 }, { 500, 0, 9 }, { 20, 30, 9 } }; float lo[2], hi[2];
        ts_range((void *)v, 0x1403, 0, 6, 3, lo, hi); assert(lo[0] == 10 && hi[0] == 500 && lo[1] == 0 && hi[1] == 65535);
    }
    {
        static struct ts_seen s;
        assert(ts_new(&s, 5, 2) && ts_new(&s, 5, 2) && !ts_new(&s, 5, 2) && ts_new(&s, 6, 2));
        for (i = 0; i < 500; i++) (void)ts_new(&s, 1000 + i, 1);
        assert(s.n == TS_KEYS && !ts_new(&s, 9999, 1) && ts_hash(1, 2) != ts_hash(2, 1));
    }
    puts("texstat ok");
    return 0;
}
