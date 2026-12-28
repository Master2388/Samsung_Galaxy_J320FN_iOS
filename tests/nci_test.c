/* Host test of tools/nfc/nci.h */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/nfc/nci.h"
int main(void)
{
    struct nci_reset_rsp r;
    struct nci_init_rsp d;
    const nci_u8 rst[] = { 0x40, 0, 3, 0, 0x10, 1 };
    const nci_u8 ini[] = { 0x40, 1, 19, 0, 3, 0x0e, 2, 0, 2, 1, 2, 3, 0, 1, 0xff, 0, 2, 4, 0x51, 0x12, 1, 7 };
    nci_u8 b[300];
    int i, n;
    assert(nci_reset_ok(rst, 6, &r) && !r.status && r.version == 0x10 && r.config == 1);
    assert(sizeof(ini) == 22 && nci_init_ok(ini, 22, &d) && !d.status && d.interfaces == 2 && d.connections == 3 && d.control_max == 0xff);
    assert(d.maker == 4 && !memcmp(d.maker_info, ini + 18, 4));
    for (i = 0; i < 6; i++) assert(!nci_reset_ok(rst, i, &r));
    for (i = 0; i < 22; i++) assert(!nci_init_ok(ini, i, &d) && nci_len(ini, i) == (i < 3 ? 0 : 22));
    { const nci_u8 no[] = { 0x40, 1, 1, 3 }; assert(nci_init_ok(no, 4, &d) && d.status == 3); }
    for (i = 0; i < 2000000; i++) {     /* rubbish: never read past the end (address sanitizer) */
        nci_u8 *p;
        n = rand() % 40;
        p = malloc((size_t)n + !n);
        for (int k = 0; k < n; k++) p[k] = (nci_u8)rand();
        if (n > 2 && i & 1) { p[0] = 0x40; p[1] = 1; p[2] = (nci_u8)(n - 3); if (n > 3) p[3] = 0; }
        nci_reset_ok(p, n, &r); nci_init_ok(p, n, &d); nci_len(p, n);
        free(p);
    }
    (void)b; puts("nci OK");
    return 0;
}
