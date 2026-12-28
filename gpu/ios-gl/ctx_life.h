/*
 * Which drawing context a thread used last, and whether it still exists (Run 273).
 *
 * Mesa keeps the last context of each thread and looks at it again when the thread changes to another one.  An app may delete a context
 * from a different thread in between; its address may even belong to a new one by then.  So each context has a number of its own, a thread
 * remembers the number, and a context that a thread is just leaving is not deleted until the thread is done.
 *
 * "locked": the caller holds the lock of the context list.
 */
#ifndef CTX_LIFE_H
#define CTX_LIFE_H
#include <stdint.h>

struct ctx_life { uint32_t number, leaving; };          /* in the list's entry, which stays; number 0: no context */

static uint32_t life_last, life_deaths;
static __thread struct ctx_life *life_cur;              /* this thread's context */
static __thread uint32_t life_cur_number, life_cur_deaths;

static void life_born_locked(struct ctx_life *l)
{
    if (!++life_last)
        ++life_last;
    l->number = life_last;
    l->leaving = 0;
}

/* Nothing was deleted since this thread looked last: no lock needed. */
static inline int life_quiet(void) { return __atomic_load_n(&life_deaths, __ATOMIC_ACQUIRE) == life_cur_deaths; }

/* 1: this thread's context is gone.  Forget it without looking at it. */
static int life_gone_locked(void)
{
    life_cur_deaths = life_deaths;
    if (!life_cur || life_cur->number == life_cur_number)
        return 0;
    life_cur = 0;
    return 1;
}

/* After life_gone_locked: the old context stays until life_arrived_locked. */
static struct ctx_life *life_leave_locked(void)
{
    if (life_cur)
        life_cur->leaving++;
    return life_cur;
}

static void life_arrived_locked(struct ctx_life *old, struct ctx_life *now, uint32_t number)
{
    if (old)
        old->leaving--;
    life_cur = now;
    life_cur_number = number;
}

/* Only when nobody is leaving it. */
static void life_dead_locked(struct ctx_life *l)
{
    l->number = 0;
    __atomic_store_n(&life_deaths, life_deaths + 1u, __ATOMIC_RELEASE);
}
#endif
