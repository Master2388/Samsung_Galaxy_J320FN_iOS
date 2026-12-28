/* Bluetooth HCI over a serial line ("H4"): commands out, events in.  Used by tools/wifi/wcnload.c; tests/hci_test.c
 * Command: 01, number low, high, length, data.  Event: 04, code, length, data. */
#ifndef J3_HCI_H
#define J3_HCI_H
typedef unsigned char hci_u8;
#define HCI_RESET   0x0c03u
#define HCI_VERSION 0x1001u     /* Read Local Version: no address in the answer */

static int hci_cmd(hci_u8 *out, unsigned op)
{
    out[0] = 1; out[1] = (hci_u8)op; out[2] = (hci_u8)(op >> 8); out[3] = 0;
    return 4;
}

struct hci_rx { int n, skipped; hci_u8 b[3 + 255]; };
/* One byte from the line.  Returns the event's length (from b[0] = 04) when it is complete, otherwise 0. */
static int hci_feed(struct hci_rx *r, hci_u8 c)
{
    int whole;
    if (!r->n && c != 4) {              /* between events: noise, or another kind of packet, which nobody asked for */
        r->skipped++;
        return 0;
    }
    r->b[r->n++] = c;
    if (r->n < 3 || r->n < 3 + r->b[2])
        return 0;
    whole = r->n;
    r->n = 0;
    return whole;
}

/* "Command complete" for op: returns the number of answer bytes from b[6] on (the first is the status), or -1. */
static int hci_done(const hci_u8 *b, int len, unsigned op)
{
    if (len < 7 || b[1] != 0x0e || b[4] != (hci_u8)op || b[5] != (hci_u8)(op >> 8))
        return -1;
    return len - 6;
}
#endif
