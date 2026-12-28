/* NCI, the language of NFC chips (NFC Forum, NCI 1.0): only what the first test needs.  tests/nci_test.c
 * A message: kind << 5 | group, command, length, data. */
#ifndef J3_NCI_H
#define J3_NCI_H
typedef unsigned char nci_u8;
static const nci_u8 nci_reset[4] = { 0x20, 0x00, 0x01, 0x01 };  /* CORE_RESET, forget the settings */
static const nci_u8 nci_init[3] = { 0x20, 0x01, 0x00 };         /* CORE_INIT */

struct nci_reset_rsp { nci_u8 status, version, config; };
struct nci_init_rsp { nci_u8 status, interfaces, connections, control_max, maker, maker_info[4]; };

/* Length of the whole message once its head is there; 0 = not yet. */
static int nci_len(const nci_u8 *b, int n) { return n < 3 ? 0 : 3 + b[2]; }

/* 1 = a whole, right answer. */
static int nci_reset_ok(const nci_u8 *b, int n, struct nci_reset_rsp *r)
{
    if (n < 6 || b[0] != 0x40 || b[1] != 0x00 || b[2] != 3 || n != 6)
        return 0;
    r->status = b[3];
    r->version = b[4];
    r->config = b[5];
    return 1;
}

static int nci_init_ok(const nci_u8 *b, int n, struct nci_init_rsp *r)
{
    int i, k;
    if (n < 4 || b[0] != 0x40 || b[1] != 0x01 || n != 3 + b[2])
        return 0;
    r->status = b[3];
    if (r->status)
        return n == 4 || n >= 20;       /* refused: nothing more to read */
    if (n < 9)
        return 0;
    r->interfaces = b[8];               /* after four bytes of features */
    k = 9 + r->interfaces;
    if (n != k + 11)                    /* connections, routing table (2), control size, large size (2), maker, its own 4 */
        return 0;
    r->connections = b[k];
    r->control_max = b[k + 3];
    r->maker = b[k + 6];                /* 4 = NXP */
    for (i = 0; i < 4; i++)
        r->maker_info[i] = b[k + 7 + i];
    return 1;
}
#endif
