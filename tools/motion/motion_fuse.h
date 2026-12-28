/* CoreMotion's combined reading ("device motion") from the motion sensor alone (Run 269; tests/motion_test.c).
 * An iPhone mixes in a gyroscope; this phone has none.  Which way is down is known, turning on the spot is not: yaw stays 0 and the rotation rate 0.
 * The quaternion is turned as Apple's is: read from CoreMotion's own sums, gravity x = 2(wy - xz), y = -2(wx + yz), z = 2(xx + yy) - 1. */
struct fuse { double gx, gy, gz, cr, sr; int known; };
struct fused { double w, x, y, z; float ux, uy, uz; };
static double fuse_abs(double v) { return v < 0 ? -v : v; }
static double fuse_root(double v) { return v > 0 ? __builtin_sqrt(v) : 0; }
/* a reading in g, about 30 a second */
static int fuse_step(struct fuse *f, double ax, double ay, double az, struct fused *o)
{
    double len = fuse_root(ax * ax + ay * ay + az * az), k, cp, cp2, sp2, cr, cr2, sr2, gx, gy, gz, least = 0.05;
    if (len < 0.2 && !f->known)
        return 0;
    if (!f->known) {
        f->gx = ax / len; f->gy = ay / len; f->gz = az / len;
        len = 1;
        f->cr = 1; f->sr = 0;
        f->known = 1;
        least = 1e-6;                   /* no earlier roll to keep */
    } else {                            /* shaking and falling say little about which way is down */
        k = fuse_abs(len - 1.0) < 0.15 ? 0.35 : fuse_abs(len - 1.0) < 0.6 ? 0.1 : 0;
        f->gx += (ax - f->gx) * k; f->gy += (ay - f->gy) * k; f->gz += (az - f->gz) * k;
        len = fuse_root(f->gx * f->gx + f->gy * f->gy + f->gz * f->gz);
        if (len < 0.05)                 /* half way through turning over: the next reading says more */
            return 0;
    }
    gx = f->gx / len; gy = f->gy / len; gz = f->gz / len;       /* the smoothed value itself is not scaled, or it could stick when turned over */
    cp = fuse_root(1.0 - gy * gy);                /* pitch: -90 to 90 degrees */
    if (cp > least) {                    /* upright, roll means nothing: keep the last one */
        f->cr = -gz / cp;
        f->sr = gx / cp;
    }
    cp2 = fuse_root((1.0 + cp) / 2.0);  /* half angles */
    sp2 = -gy / (2.0 * cp2);
    cr = f->cr > 1 ? 1 : f->cr < -1 ? -1 : f->cr;
    cr2 = fuse_root((1.0 + cr) / 2.0);
    sr2 = fuse_root((1.0 - cr) / 2.0);
    if (f->sr < 0)
        sr2 = -sr2;
    o->w = cp2 * cr2; o->x = sp2 * cr2; o->y = cp2 * sr2; o->z = sp2 * sr2;
    o->ux = (float)(ax - gx); o->uy = (float)(ay - gy); o->uz = (float)(az - gz);
    return 1;
}
