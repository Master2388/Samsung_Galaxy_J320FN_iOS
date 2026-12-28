#include <assert.h>
#include <string.h>
#include "../gpu/ios-gl/timeline.h"
int main(void)
{
    static struct tl t; char b[300]; uint32_t tab[TL_PLACES] = {0}, a[3] = {1, 2, 3}, i, k, seen = 0; int f;
    assert(!tl_line(&t, 1, b, sizeof b));
    tl_put(&t, 'P', 0, 1000); tl_put(&t, 'G', 0x46c00, 1052); tl_put(&t, 's', 10, 1053);
    assert(!tl_line(&t, 4, b, sizeof b));
    k = tl_line(&t, 3, b, sizeof b); b[k] = 0;
    assert(!strcmp(b, "[TL] 1000 P+0 G46c00+52 sa+53\n") && !tl_line(&t, 1, b, sizeof b));
    for (i = 0; i < 200; i++) tl_put(&t, 'E', 0, 5000 + i);             /* several lines, nothing lost, never too long */
    while ((k = tl_line(&t, 1, b, sizeof b))) { assert(k < sizeof b); b[k] = 0; for (char *p = b; (p = strstr(p, " E+")); p++) seen++; }
    assert(seen == 200);
    for (i = 0; i < 5000; i++) tl_put(&t, 'E', ~0u, i);                 /* far too late */
    for (seen = 0; (k = tl_line(&t, 1, b, sizeof b)); ) { assert(k < sizeof b && b[k - 1] == '\n'); b[k] = 0; for (char *p = b; (p = strstr(p, " Effffff+")); p++) seen++; }
    assert(seen == TL_N / 2);
    __atomic_fetch_add(&t.w, 1, __ATOMIC_RELAXED); assert(!tl_line(&t, 1, b, sizeof b));   /* taken but not written yet */
    assert(tl_place(tab, a, 3, &f) == 10 && f && tl_place(tab, a, 3, &f) == 10 && !f);
    for (i = 0; i < 100; i++) { a[0] = 100 + i; k = tl_place(tab, a, 3, &f); assert(k == (i < TL_PLACES - 1 ? 11 + i : 9)); }
    puts("timeline OK");
    return 0;
}
