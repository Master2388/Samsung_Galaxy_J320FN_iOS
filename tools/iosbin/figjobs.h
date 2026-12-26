/* Pictures that are being unpacked for VectorKit, and which of them it no longer wants.  Used by j3wifid.c and tests/figjobs_test.c.
 * VectorKit throws the job behind a picture away right after cancelling it (TextureMapLoadJob); only the answer "cancelled" does not touch that
 * job.  Until Run 256 this was looked at before unpacking only, which takes up to 0.5 s: Maps ended when the map was moved in that time. */
enum { FJ_WORK, FJ_GIVE, FJ_OFF };
struct fj { struct fj *next; unsigned seq; int state; };
static struct fj *fj_first;
static int fj_lock;
static unsigned fj_cancelled, fj_late;          /* cancelled in time; not waited for any longer */

static void fj_in(void) { while (__sync_lock_test_and_set(&fj_lock, 1)) usleep(20); }
static void fj_out(void) { __sync_lock_release(&fj_lock); }
static void fj_add(struct fj *j, unsigned seq)
{
    j->seq = seq;
    j->state = FJ_WORK;
    fj_in();
    j->next = fj_first;
    fj_first = j;
    fj_out();
}
static int fj_off(struct fj *j)
{
    int off;
    fj_in();
    off = j->state == FJ_OFF;
    fj_out();
    return off;
}
/* Before the answer: 1 = the picture may be given, and a cancel now waits for fj_done; 0 = it was cancelled. */
static int fj_give(struct fj *j)
{
    int ok;
    fj_in();
    if ((ok = j->state == FJ_WORK))
        j->state = FJ_GIVE;
    fj_out();
    return ok;
}
static void fj_done(struct fj *j)
{
    struct fj **p;
    fj_in();
    for (p = &fj_first; *p; p = &(*p)->next)
        if (*p == j) {
            *p = j->next;
            break;
        }
    fj_out();
}
/* After this the picture's job is not touched any more.  VectorKit forgets the number as soon as it has the picture, so a wait is a matter of
 * microseconds; it has an end in case the answer itself waits for the one who cancels. */
static void fj_cancel(unsigned seq)
{
    unsigned n;
    for (n = 0; seq; n++) {
        struct fj *j;
        int state = -1;
        fj_in();
        for (j = fj_first; j; j = j->next)
            if (j->seq == seq) {
                if (j->state == FJ_WORK) {
                    j->state = FJ_OFF;
                    fj_cancelled++;
                }
                state = j->state;
                break;
            }
        if (state == FJ_GIVE && n == 200u)
            fj_late++;
        fj_out();
        if (state != FJ_GIVE || n == 200u)
            return;
        usleep(50);
    }
}
