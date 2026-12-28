/* Threads change between contexts, look at the one they leave (as Mesa does), and delete each other's.  Run with the address and the thread checker. */
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../gpu/ios-gl/ctx_life.h"
#define SLOTS 6
#define THREADS 6
struct ctx { uint32_t magic, uses; };
static struct slot { struct ctx *ctx; struct ctx_life life; } slot[SLOTS];
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static __thread struct ctx *mesa;               /* what Mesa remembers */
static uint32_t forgot, deaths, waits;

static void forget(void) { if (life_gone_locked()) { mesa = 0; forgot++; } }
static void use(int i)
{
    static __thread int cur = -1;
    struct ctx *c; struct ctx_life *old; uint32_t n;
    if (cur == i && mesa && life_quiet()) return;
    pthread_mutex_lock(&m);
    forget();
    if (!(c = slot[i].ctx) || (mesa == c)) { pthread_mutex_unlock(&m); return; }
    n = slot[i].life.number; old = life_leave_locked();
    slot[i].life.leaving++;                     /* the test's stand-in for the app keeping the new one while it changes to it */
    pthread_mutex_unlock(&m);
    if (mesa) { assert(mesa->magic == 0x1234567u); __atomic_add_fetch(&mesa->uses, 1, __ATOMIC_RELAXED); }
    assert(c->magic == 0x1234567u);
    mesa = c;
    pthread_mutex_lock(&m); slot[i].life.leaving--; life_arrived_locked(old, &slot[i].life, n); pthread_mutex_unlock(&m);
    cur = i;
}
static void replace(int i)
{
    struct ctx *dead = 0, *c;
    pthread_mutex_lock(&m);
    forget();
    while (slot[i].ctx && slot[i].life.leaving) { waits++; pthread_mutex_unlock(&m); usleep(1); pthread_mutex_lock(&m); }
    if ((dead = slot[i].ctx)) {
        if (mesa == dead) { mesa = 0; life_cur = 0; }
        life_dead_locked(&slot[i].life); slot[i].ctx = 0; deaths++;
    }
    pthread_mutex_unlock(&m);
    if (dead) { dead->magic = 0; free(dead); }
    c = malloc(sizeof *c); c->magic = 0x1234567u; c->uses = 0;
    pthread_mutex_lock(&m);
    if (!slot[i].ctx) { slot[i].ctx = c; life_born_locked(&slot[i].life); c = 0; }
    pthread_mutex_unlock(&m);
    free(c);
}
static void *run(void *p)
{
    unsigned r = (unsigned)(uintptr_t)p * 7919u + 1u; int k;
    for (k = 0; k < 60000; k++) { r = r * 1103515245u + 12345u; if ((r >> 16) % 5u) use((int)((r >> 20) % SLOTS)); else replace((int)((r >> 20) % SLOTS)); }
    return 0;
}
int main(void)
{
    pthread_t t[THREADS]; uintptr_t i;
    for (i = 0; i < SLOTS; i++) replace((int)i);
    for (i = 0; i < THREADS; i++) assert(!pthread_create(&t[i], 0, run, (void *)i));
    for (i = 0; i < THREADS; i++) pthread_join(t[i], 0);
    assert(forgot > 100u && deaths > 1000u);
    for (i = 0; i < SLOTS; i++) assert(!slot[i].life.leaving);
    printf("ctx_life OK (%u deleted, %u forgotten in time, %u waits)\n", deaths, forgot, waits);
    return 0;
}
