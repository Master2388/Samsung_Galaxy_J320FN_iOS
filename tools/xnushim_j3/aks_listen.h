/*
 * Listening to the key store (Run 280): which requests do iOS's programs make, above all while a passcode is set?
 * Kept for each: the number of the request, who made it, the answer, and the first two plain numbers (handles and flags).
 * NEVER kept, not even as a length: the blocks of data.  The passcode is in them (checked for requests 5, 9, 12, 15 and 42).
 */
#ifndef AKS_LISTEN_H
#define AKS_LISTEN_H
#include <stdint.h>
#define AL_N 64u
struct al_event { uint32_t sel, pid, ret, a[2], again; char who[8]; };
struct al_ring { uint32_t total, lost, record /* what passrec.h found */; struct al_event e[AL_N]; };

/* Asked all the time: one entry for the same question with the same answer, with a count */
static int al_common(uint32_t sel)
{
    return sel == 7u || sel == 10u || sel == 11u || sel == 14u || sel == 16u || sel == 17u || sel == 31u || sel == 35u || sel == 40u;
}

/* One caller at a time (aks.c) */
static void al_put(struct al_ring *r, const struct al_event *n)
{
    uint32_t i, k;
    if (al_common(n->sel))
        for (i = 0; i < 24u && i < r->total; i++) {
            struct al_event *o = &r->e[(r->total - 1u - i) % AL_N];
            if (o->sel == n->sel && o->pid == n->pid && o->ret == n->ret && o->a[0] == n->a[0] && o->a[1] == n->a[1]) {
                o->again++;
                return;
            }
        }
    r->e[r->total % AL_N] = *n;
    k = r->total + 1u;
    __atomic_store_n(&r->total, k, __ATOMIC_RELEASE);
}
#endif
