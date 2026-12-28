/* Who wants readings (j3motion.c; tests/motion_test.c).  Called with the lock held. */
#define MANAGERS 8
struct manager { void *self, *fn, *info; double interval, last; int on, dm; };       /* accelerometer; device motion */
static struct manager list[MANAGERS];
static struct manager *list_get(void *self, int make)
{
    int i, empty = -1;
    for (i = 0; i < MANAGERS; i++) {
        if (list[i].self == self)
            return &list[i];
        if (!list[i].self && empty < 0)
            empty = i;
    }
    if (!make || empty < 0)
        return 0;
    list[empty] = (struct manager){ self, 0, 0, 0, 0, 0, 0 };
    return &list[empty];
}
static void list_drop(struct manager *m) { if (!m->on && !m->fn && !m->dm) *m = (struct manager){ 0, 0, 0, 0, 0, 0, 0 }; }     /* only if nothing is left */
static int list_active(void *self) { struct manager *m = list_get(self, 0); return m && (m->on || m->fn); }
static int list_any(void)
{
    int i;
    for (i = 0; i < MANAGERS; i++)
        if (list[i].self && (list[i].on || list[i].fn || list[i].dm))
            return 1;
    return 0;
}
/* is it time again?  A reading that comes a little early counts, or 30 a second would become 15 */
static int due(double *last, double interval, double now)
{
    if (*last > 0 && now - *last < interval * 0.9)
        return 0;
    *last = now;
    return 1;
}
