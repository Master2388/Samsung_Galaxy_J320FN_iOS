/* Both games as PNG pictures on a Mac, with the same drawing and places as on the phone:
 * cc -w -o p tools/cards/preview.c -framework AppKit -framework CoreGraphics -lobjc && ./p OUT_DIR */
#include <stdint.h>
#include <stdio.h>
#include "solitaire.h"
#include "blackjack.h"
#include "layout.h"
#include "draw.h"
typedef void *id, *SEL;
extern id objc_getClass(const char *); extern void objc_msgSend(void); extern SEL sel_registerName(const char *);
extern void *CGColorSpaceCreateDeviceRGB(void), *CGBitmapContextCreate(void *, size_type, size_type, size_type, size_type, void *, uint32_t), *CGBitmapContextCreateImage(void *);
extern void CGContextTranslateCTM(void *, F, F), CGContextScaleCTM(void *, F, F), CGContextSaveGState(void *), CGContextRestoreGState(void *);
#define S(n) sel_registerName(n)
#define M(r, ...) ((r (*)(id, SEL, ##__VA_ARGS__))objc_msgSend)
static id str(const char *s) { return M(id, const char *)(objc_getClass("NSString"), S("stringWithUTF8String:"), s); }
static void text(const char *t, F size, F r, F g, F b, F x, F y)
{
    id v[2] = { M(id, F)(objc_getClass("NSFont"), S("boldSystemFontOfSize:"), size), M(id, F, F, F, F)(objc_getClass("NSColor"), S("colorWithDeviceRed:green:blue:alpha:"), r, g, b, 1.) }, k[2] = { str("NSFont"), str("NSColor") };
    M(void, Point, id)(str(t), S("drawAtPoint:withAttributes:"), (Point){ x, y }, M(id, id *, id *, unsigned long)(objc_getClass("NSDictionary"), S("dictionaryWithObjects:forKeys:count:"), v, k, 2ul));
}
static void letters(const char *t, F size, int red, F x, F y) { text(t, size, red ? .82 : .1, .1, .12, x, y); }
int main(int argc, char **argv)
{
    static struct game g; static struct moves m; static struct bj b = { .chips = 100, .bet = 10 };
    struct lay l; int k; uint32_t p, i, n; float x, y; char name[500];
    if (argc < 2) return 1;
    M(id)(objc_getClass("NSApplication"), S("sharedApplication"));
    M(id)(M(id)(objc_getClass("NSAutoreleasePool"), S("alloc")), S("init"));
    lay_make(&l, 320, 568); game_deal(&g, 4);
    for (k = 0; k < 90; k++) {
        for (p = 0; p < PILES; p++) if (p < HOME0 || p >= COL0) { for (i = 0; i < g.n[p] && !can_take(&g, p, i); i++) { } if (i < g.n[p] && best_place(&g, p, i) < PILES && !(p >= COL0 && !i)) break; }
        if (p < PILES) move_cards(&m, &g, p, i, best_place(&g, p, i)); else next_card(&m, &g);
    }
    bj_deal(&b, 9); bj_hit(&b);
    for (k = 0; k < 2; k++) {
        void *c = CGBitmapContextCreate(0, 640, 1136, 8, 0, CGColorSpaceCreateDeviceRGB(), 1);
        F bw = (int)(l.cw * 1.8f), bh = (int)(bw * 1.42f);
        CGContextTranslateCTM(c, 0, 1136); CGContextScaleCTM(c, 2, -2);
        M(void, id)(objc_getClass("NSGraphicsContext"), S("setCurrentContext:"), M(id, void *, signed char)(objc_getClass("NSGraphicsContext"), S("graphicsContextWithCGContext:flipped:"), c, 1));
        CGContextSetRGBFillColor(c, .05, .36, .2, 1); CGContextFillRect(c, (Rect){ 0, 0, 320, 568 });
#define CARD(v, w, h, X, Y) do { CGContextSaveGState(c); CGContextTranslateCTM(c, X, Y); card_draw(c, v, w, h, letters); CGContextRestoreGState(c); } while (0)
        if (!k) for (p = 0; p < PILES; p++) {
            place(&l, &g, p, 0, &x, &y); CARD(53, l.cw, l.ch, x, y);
            for (i = 0; i < g.n[p]; i++) { place(&l, &g, p, i, &x, &y); CARD(g.c[p][i] & UP ? g.c[p][i] & 63u : 52u, l.cw, l.ch, x, y); }
        } else for (p = 0; p < 2; p++) for (n = p ? b.nm : b.nd, i = 0; i < n; i++)
            CARD(!p && !i && b.state != BJ_END ? 52u : p ? b.me[i] : b.dl[i], bw, bh, (320 - bw - bw * .62 * (n - 1)) / 2 + bw * .62 * i, p ? 568 - BAR - bh - 46 : 40);
        for (i = 0; i < 4; i++) {
            static const char *const t[2][4] = { { "Blackjack", "", "Undo", "New" }, { "Solitaire", "Hit", "Stand", "Double" } };
            CGContextSetRGBFillColor(c, 0, 0, 0, .3); CGContextFillRect(c, (Rect){ i * 80 + 3, 568 - BAR + 5, 74, BAR - 10 }); text(t[k][i], 14, 1, 1, 1, i * 80 + 8, 568 - BAR + 16);
        }
        snprintf(name, sizeof(name), "%s/%s.png", argv[1], k ? "blackjack" : "solitaire");
        id rep = M(id, void *)(M(id)(objc_getClass("NSBitmapImageRep"), S("alloc")), S("initWithCGImage:"), CGBitmapContextCreateImage(c));
        M(signed char, id, signed char)(M(id, unsigned long, id)(rep, S("representationUsingType:properties:"), 4ul, M(id)(objc_getClass("NSDictionary"), S("dictionary"))), S("writeToFile:atomically:"), str(name), 1);
    }
    return 0;
}
