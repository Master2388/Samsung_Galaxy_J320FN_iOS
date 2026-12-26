/* cc -O1 -g -fsanitize=address tests/figjobs_test.c && ./a.out ; again with -fsanitize=thread */
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../tools/iosbin/figjobs.h"
struct owner { int got; char pad[60]; };        /* VectorKit's job: freed right after a cancel */
struct work { struct fj j; struct owner *o; int us; };
static unsigned given, dropped;
static void *run(void *a)
{
    struct work *w = a;
    if (!fj_off(&w->j)) usleep((useconds_t)w->us);
    if (fj_give(&w->j)) { __sync_add_and_fetch(&w->o->got, 1); __sync_add_and_fetch(&given, 1); }
    else __sync_add_and_fetch(&dropped, 1);
    fj_done(&w->j);
    free(w);
    return 0;
}
static void *user(void *a)
{
    unsigned seed = (unsigned)(size_t)a, i;
    static unsigned seq;
    for (i = 0; i < 1500; i++) {
        struct owner *o = calloc(1, sizeof *o);
        struct work *w = calloc(1, sizeof *w);
        unsigned s = __sync_add_and_fetch(&seq, 1);
        pthread_t t;
        w->o = o; w->us = rand_r(&seed) % 300;
        fj_add(&w->j, s);
        assert(!pthread_create(&t, 0, run, w));
        usleep((useconds_t)(rand_r(&seed) % 400));
        fj_cancel(s);
        free(o);                                /* a picture given after this is an error the sanitizer sees */
        fj_cancel(s);
        pthread_join(t, 0);
    }
    return 0;
}
int main(void)
{
    pthread_t t[6];
    struct fj a, b;
    fj_add(&a, 7); fj_add(&b, 8); fj_cancel(0); fj_cancel(9); fj_cancel(7);
    assert(fj_off(&a) && !fj_off(&b) && !fj_give(&a) && fj_give(&b) && fj_cancelled == 1);
    fj_cancel(8); assert(fj_late == 1);         /* waits, but not forever */
    fj_done(&a); fj_done(&b); assert(!fj_first); fj_late = 0;
    for (size_t i = 0; i < 6; i++) pthread_create(&t[i], 0, user, (void *)(i + 1));
    for (int i = 0; i < 6; i++) pthread_join(t[i], 0);
    assert(!fj_first && given && dropped && given + dropped == 9000 && dropped == fj_cancelled - 1 && !fj_late);
    printf("figjobs ok (%u given, %u cancelled)\n", given, dropped);
    return 0;
}
