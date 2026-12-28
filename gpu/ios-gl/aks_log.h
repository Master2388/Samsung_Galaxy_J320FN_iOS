/* backboardd only (Run 280): twice a second the kernel's list of key store requests (tools/xnushim_j3/aks_listen.h) goes to the log:
 *   [AKS] n: request, program and its number, answer, two plain numbers, how often again.  No data blocks, so no passcode. */
struct aks_event { uint32_t sel, pid, ret, a[2], again; char who[8]; };
static void *aks_log(void *arg)
{
    static struct { uint32_t total, lost, record; struct aks_event e[64]; } r;
    uint32_t seen = 0, left = 3000, lost = 0, record = ~0u;
    (void)arg;
    while (left) {
        size_t sz = sizeof(r);
        usleep(500000);
        if (!mali_iokit_conn || IOConnectCallStructMethod(mali_iokit_conn, 56u, NULL, 0, &r, &sz) || sz != sizeof(r))
            continue;
        if (r.record != record)
            kperf_log("[AKS] passcode record: %u (0 none, 1 stand-in, 2 real, 3 damaged, 4 not read)\n", record = r.record);
        if (r.lost != lost)
            kperf_log("[AKS] %u lost, both cores at once\n", lost = r.lost);
        if (r.total - seen > 64u) {
            kperf_log("[AKS] %u not seen\n", r.total - seen - 64u);
            seen = r.total - 64u;
        }
        for (; seen != r.total && left; seen++, left--) {
            struct aks_event *e = &r.e[seen % 64u];
            time_t t = time(NULL);
            kperf_log("[AKS] %02u:%02u:%02u %u: %u %.8s %u = %x (%x %x) +%u\n", (uint32_t)(t / 3600 % 24), (uint32_t)(t / 60 % 60), (uint32_t)(t % 60),
                      seen, e->sel, e->who, e->pid, e->ret, e->a[0], e->a[1], e->again);
        }
    }
    return NULL;
}
static void aks_log_start(void)
{
    static int started;
    pthread_t t;
    if (started)
        return;
    started = 1;
    if (!pthread_create(&t, NULL, aks_log, NULL))
        pthread_detach(t);
}
