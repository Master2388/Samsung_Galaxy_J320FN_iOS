/* Host test of tools/bt/hci.h */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/bt/hci.h"
int main(void)
{
    static struct hci_rx r;
    hci_u8 out[4];
    const hci_u8 rst[] = { 4, 0x0e, 4, 1, 3, 0x0c, 0 };
    const hci_u8 ver[] = { 4, 0x0e, 12, 1, 1, 0x10, 0, 6, 0, 0, 6, 0xec, 1, 0x34, 0x12 };
    int i, k, got, all = 0;
    assert(hci_cmd(out, HCI_RESET) == 4 && !memcmp(out, "\1\3\14\0", 4));
    assert(hci_cmd(out, HCI_VERSION) == 4 && !memcmp(out, "\1\1\20\0", 4));
    for (i = 0; i < 200000; i++) {      /* noise between events is skipped, events come whole */
        const hci_u8 *e = i & 1 ? rst : ver;
        int n = i & 1 ? (int)sizeof(rst) : (int)sizeof(ver), noise = rand() % 5;
        for (k = 0; k < noise; k++) { hci_u8 c = (hci_u8)rand(); assert(!hci_feed(&r, c == 4 ? 0 : c)); }
        for (got = k = 0; k < n; k++) { assert(!got); got = hci_feed(&r, e[k]); }
        assert(got == n && !memcmp(r.b, e, (size_t)n)); all++;
        assert(hci_done(r.b, got, HCI_RESET) == (i & 1 ? 1 : -1) && hci_done(r.b, got, HCI_VERSION) == (i & 1 ? -1 : 9));
    }
    for (i = 0; i < 3000000; i++) {     /* rubbish: stays inside the buffer (address sanitizer) */
        got = hci_feed(&r, rand() % 3 ? (hci_u8)rand() : 4);
        assert(got >= 0 && got <= 258);
        if (got) hci_done(r.b, got, HCI_RESET);
    }
    assert(all == 200000); puts("hci OK");
    return 0;
}
