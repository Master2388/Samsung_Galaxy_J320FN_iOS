#include "../tools/cell/modemlink.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned n_got, sum_got, last_len; static struct si_head last;
static void got(void *a, const struct si_head *h, const uint8_t *d, unsigned n)
{ (void)a; n_got++; last = *h; last_len = n; while (n--) sum_got += *d++; }
int main(void)
{
    static struct ml_shared s; struct ml_msg m = { ML_CH_PIPE, ML_OPEN, ML_OPEN_MAGIC, 0 }, r; unsigned i, k;
    /* full ring, and counters running over 2^32 */
    s.tx_wr = s.tx_rd = 0xfffffff0u;
    for (i = 0; i < ML_SLOTS; i++) { m.value = i; assert(ml_send(&s, &m) == 1); }
    assert(ml_send(&s, &m) == 0 && s.tx_wr == 0xfffffff0u + ML_SLOTS);
    assert(s.tx[0x70].value == 0 && s.tx[0x6f].value == 127);
    s.tx_rd = s.tx_wr + 1; assert(ml_send(&s, &m) == -1);
    assert(ml_recv(&s, &r) == 0);
    s.rx_rd = s.rx_wr = 0xffffffffu; s.rx[127] = m; s.rx[0] = (struct ml_msg){ 77, 3, 0, 0 }; s.rx_wr += 2;
    assert(ml_recv(&s, &r) == 1 && r.flag == ML_OPEN_MAGIC && ml_recv(&s, &r) == -2 && ml_recv(&s, &r) == 0);
    s.rx_wr = s.rx_rd + 129; assert(ml_recv(&s, &r) == -1);
    /* the one packet whose bytes are known from the stock library: SMS "device ready" = 07 00 xx 00 04 07 03 */
    uint8_t b[64]; static const uint8_t ready[7] = { 7, 0, 0, 0, 4, 7, 3 };
    assert(si_put(b, 64, 0, 4, 7, SI_SET, 0, 0) == 7 && !memcmp(b, ready, 7));
    assert(!si_put(b, 6, 0, 4, 7, SI_SET, 0, 0) && !si_put(b, 64, 0, 4, 7, SI_SET, b, SI_MAX));
    /* packets cut at every possible place */
    static struct si_stream st; static uint8_t all[40000]; unsigned len = 0, count = 0, sum = 0;
    srand(1);
    while (len < 30000) { uint8_t d[300]; unsigned n = (unsigned)rand() % 300; for (i = 0; i < n; i++) sum += d[i] = (uint8_t)rand(); len += si_put(all + len, sizeof all - len, (uint8_t)count++, 8, 5, SI_GET, d, n); }
    for (k = 1; k < 700; k++) {
        n_got = sum_got = 0;
        for (i = 0; i < len; i += k) assert(si_feed(&st, all + i, len - i < k ? len - i : k, got, 0) >= 0);
        assert(n_got == count && sum_got == sum && !st.have && last.group == 8 && last.index == 5 && last.mseq == (uint8_t)(count - 1));
    }
    /* the largest packet, and lengths that cannot be */
    static uint8_t big[SI_MAX], zero[SI_MAX]; assert(si_put(big, SI_MAX, 1, 1, 1, 1, zero, SI_MAX - SI_HEAD) == SI_MAX);
    n_got = 0; assert(si_feed(&st, big, SI_MAX, got, 0) == 1 && last_len == SI_MAX - SI_HEAD);
    assert(si_feed(&st, (const uint8_t *)"\6\0", 2, got, 0) == -1 && si_feed(&st, (const uint8_t *)"\1\40", 2, got, 0) == -1 && st.lost == 2 && !st.have);
    /* rubbish never leaves the buffer */
    for (k = 0; k < 200000; k++) { uint8_t x[64]; unsigned n = (unsigned)rand() % 64; for (i = 0; i < n; i++) x[i] = (uint8_t)rand(); si_feed(&st, x, n, got, 0); assert(st.have < SI_MAX); }
    puts("modemlink ok"); return 0;
}
