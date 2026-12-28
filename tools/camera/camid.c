/* TWRP only: switches each camera sensor on through Samsung's own kernel driver, reads its ID number and switches it off again.
 * No picture is taken, and nothing is written to the sensors.
 * No C library headers: the few functions come from the phone's own libc (Android 5.1). */
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
extern int printf(const char *, ...); extern int fflush(void *); extern int open(const char *, int, ...); extern int close(int);
extern int ioctl(int, int, ...); extern int usleep(u32);
extern void __libc_init(void *, void (*)(void), int (*)(int, char **), const void *);

struct i2c { u8 *data; u16 count, addr; };                  /* sensor_i2c_tag */
struct power { u32 on, id, unused[21]; };                   /* sensor_power_info_tag: this model's driver has fixed voltages */
#define IOW(n, size)  (int)(0x40000000u | (u32)(size) << 16 | 'R' << 8 | (n))
#define IOWR(n, size) (int)(0xc0000000u | (u32)(size) << 16 | 'R' << 8 | (n))
#define SET_ID   IOW(8, 4)
#define READ_EXT IOWR(20, sizeof(struct i2c))
#define POWER    IOWR(21, sizeof(struct power))
_Static_assert(sizeof(struct i2c) == 8 && sizeof(struct power) == 92, "layout of the kernel's structures");

static const struct { const char *name; u32 id, want; u8 at[2]; } cam[2] = {
    { "main  (S5K4H5YC)", 0, 0x485b, { 0x37, 0x10 } }, { "front (S5K5E3YX)", 1, 0x5e30, { 0x10, 0 } } };

static int main_(int n, char **v)
{
    int fd = open("/dev/sprd_sensor", 2), i, k, good = 0;
    (void)n; (void)v;
    if (fd < 0) { printf("no /dev/sprd_sensor\n"); return 1; }
    for (i = 0; i < 2; i++) {
        struct power p = { 1, cam[i].id, { 0 } }; u32 id = cam[i].id, got = 0; int r, found = 0;
        r = ioctl(fd, SET_ID, &id);
        if (!r) r = ioctl(fd, POWER, &p);
        printf("%s: on %d\n", cam[i].name, r);
        usleep(20000);
        for (k = 0; !r && k < 2 && cam[i].at[k] && !found; k++) {
            u8 b[2] = { 0, 0 }; struct i2c c = { b, 2, cam[i].at[k] };    /* sends register number 0, reads two bytes */
            int e = ioctl(fd, READ_EXT, &c);
            got = (u32)b[0] << 8 | b[1]; found = !e && got == cam[i].want;
            printf("  address %02x: answer %d, ID %04x%s\n", cam[i].at[k], e, got, found ? " = as expected" : "");
        }
        p.on = 0; r = ioctl(fd, SET_ID, &id) | ioctl(fd, POWER, &p);
        printf("  off %d\n", r); fflush(0); good += found; usleep(50000);
    }
    close(fd); printf("sensors recognised: %d of 2\n", good); fflush(0);
    return good == 2 ? 0 : 2;
}
static void *const none[2] = { (void *)-1, 0 };
static const struct { const void *a, *b, *c; } structors = { none, none, none };
__attribute__((used)) static void go(void *sp) { __libc_init(sp, 0, main_, &structors); }
__attribute__((naked, noreturn)) void _start(void) { __asm__("mov r0, sp\n b go"); }
