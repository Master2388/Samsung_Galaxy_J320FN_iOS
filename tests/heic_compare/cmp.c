/* cmp in.heic reference.yuv ... : our decoder against Apple's, byte for byte */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../tools/iosbin/heicpic.h"
static unsigned char *rd(const char *p, unsigned *n)
{
    FILE *f = fopen(p, "rb");
    unsigned char *b;
    if (!f) return 0;
    fseek(f, 0, 2); *n = (unsigned)ftell(f); rewind(f);
    b = malloc(*n + 1u);
    if (fread(b, 1, *n, f) != *n) exit(1);
    fclose(f);
    return b;
}
int main(int c, char **v)
{
    int k, bad = 0, ok = 0;
    double used = 0;
    for (k = 1; k + 1 < c; k += 2) {
        unsigned n, r, len, x, y, wrong[2] = { 0, 0 }, fx = 0, fy = 0;
        static hp_dec d;
        const unsigned char *pic;
        unsigned char *f = rd(v[k], &n), *a = rd(v[k + 1], &r), *mem, *sl;
        int e;
        clock_t t;
        memset(&d, 0, sizeof(d));
        if ((e = hp_open(&d, f, n, &pic, &len))) { printf("%s open %d\n", v[k], e); bad++; continue; }
        if (k == 1) printf("full %d matrix %d strong %d %dx%d\n", d.full, d.matrix, d.strong, d.w, d.h);
        mem = malloc(hp_need(&d)); sl = malloc(len); t = clock();
        e = hp_decode(&d, pic, len, mem, sl);
        used += (double)(clock() - t) / CLOCKS_PER_SEC;
        if (a) {
            for (y = 0; y < (unsigned)d.h; y++)
                for (x = 0; x < (unsigned)d.w; x++)
                    if (d.out[0][y * d.st[0] + x] != a[y * d.w + x] && !wrong[0]++) { fx = x; fy = y; }
            for (y = 0; y < (unsigned)d.h / 2; y++)
                for (x = 0; x < (unsigned)d.w; x++)
                    if (d.out[1 + (x & 1)][y * d.st[1] + x / 2] != a[(d.h + y) * d.w + x]) wrong[1]++;
        }
        if (e || wrong[0] || wrong[1] || !a) { if (bad++ < 5) printf("%s error %d wrong %u %u first %u,%u\n", v[k], e, wrong[0], wrong[1], fx, fy); }
        else ok++;
        free(mem); free(sl); free(f); free(a);
    }
    printf("same %d, different %d, %.1f ms each\n", ok, bad, used * 1000 / (ok + bad ? ok + bad : 1));
    return bad != 0;
}
