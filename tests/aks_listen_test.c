#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/xnushim_j3/aks_listen.h"
int main(void)
{
    static struct al_ring r; struct al_event q = { 17, 30, 0, { 0, 0 }, 0, "securit" }, c = { 15, 11, 0xe00002c2u, { ~0u, 1 }, 0, "keybagd" }; uint32_t i;
    for (i = 0; i < 1000; i++) al_put(&r, &q);
    assert(r.total == 1 && r.e[0].again == 999);
    al_put(&r, &c); al_put(&r, &c);                                     /* setting a passcode: each one, in order */
    assert(r.total == 3 && r.e[1].sel == 15 && r.e[2].sel == 15 && !r.e[1].again);
    q.ret = 5; al_put(&r, &q); assert(r.total == 4);                    /* another answer: another entry */
    for (i = 0; i < 500; i++) { c.a[1] = i; al_put(&r, &c); }
    assert(r.total == 504 && r.e[503 % AL_N].a[1] == 499 && r.e[(504 - AL_N) % AL_N].a[1] == 500 - AL_N);
    q.ret = 0; al_put(&r, &q); assert(r.total == 505);                  /* the old one is long gone */
    assert(sizeof(struct al_event) == 32 && sizeof r == 2060);
    puts("aks_listen OK");
    return 0;
}
