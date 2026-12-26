/*
 * Vibration motor.  Works from this kernel since Run 230 (felt).  Since Run 244 iOS plays its patterns with it: CoreMedia in
 * mediaserverd -> tools/iosbin/j3media.c -> selector 53 of the graphics service (mali.c), operations 3 and 4.
 */
#include <stdint.h>
extern int j3_pmic_read(uint32_t off, uint32_t *out);
extern int j3_pmic_write(uint32_t off, uint32_t v);
#define MOT_READ  j3_pmic_read
#define MOT_WRITE j3_pmic_write
#include "motor.h"
#define PIECE_MS 10u

#define iosleep       ((void (*)(uint32_t))0x80328fd1)
#define thread_start  ((int (*)(void (*)(void *, int), void *, void **))0x80042c15)
#define iolock_alloc  ((void *(*)(void))0x8032969d)
#define iolock_mach   ((void *(*)(void *))0x80329749)
#define mtx_lock      ((void (*)(void *))0x800c2ae9)
#define mtx_unlock    ((void (*)(void *))0x800c2b79)
#define mtx_sleep     ((int (*)(void *, uint32_t, void *, uint32_t))0x80026db9)
#define wakeup        ((int (*)(void *, int, int))0x8002ca11)
extern void j3_motor_log(uint32_t v);           /* battery.c: err in [J3D] torch, bits 8-15 motor: 0-4 patterns, 5-7 errors */
extern void j3_sound_stop(void);

static void *lock;
static struct motor_pat asked;
static volatile uint32_t motor_on, turn, dead;  /* turn: goes up with every start and stop */

static int motor_off(void)
{
    if (motor_on && !motor_set(0))
        motor_on = 0;
    return motor_on ? -1 : 0;
}

/* also before the phone restarts or switches off */
void j3_motor_stop(void)
{
    j3_sound_stop();
    dead = 1;
    (void)motor_off();
}

static void motor_thread(void *arg, int r)
{
    static struct motor_pat now;
    uint32_t mine = 0, ms, count = 0, err;
    int on;
    (void)arg; (void)r;
    mtx_lock(lock);
    for (;;) {
        while (mine == turn)
            mtx_sleep(lock, 0, (void *)&turn, 0);
        mine = turn;
        now = asked;
        mtx_unlock(lock);
        err = 0;
        while (now.n && mine == turn && !dead && !err && (ms = pat_next(&now, PIECE_MS, &on))) {
            if (on && !motor_on) {
                motor_on = 1;           /* first, so that it is switched off again whatever happens */
                err = (uint32_t)motor_set(1);
            } else if (!on && motor_on) {
                err = motor_off() ? 4u : 0;
            }
            iosleep(ms);
        }
        while (motor_off())             /* it must not stay on */
            iosleep(100);
        if (now.n)
            j3_motor_log((++count & 0x1fu) | err << 5);
        mtx_lock(lock);
    }
}

/* w: repeat, then steps; words = 0 stops */
int j3_motor_call(const uint32_t *w, uint32_t words)
{
    int e = 0;
    if (!lock || dead)
        return -1;
    mtx_lock(lock);
    if (!words)
        asked.n = 0;
    else
        e = pat_set(&asked, w, words);
    if (!e) {
        turn++;
        wakeup((void *)&turn, 0, 0);
    }
    mtx_unlock(lock);
    return e;
}

void j3_motor_start(void)
{
    static void *th;
    void *l = lock ? 0 : iolock_alloc();
    if (!l)
        return;
    lock = iolock_mach(l);
    if (thread_start(motor_thread, 0, &th))
        lock = 0;
}
