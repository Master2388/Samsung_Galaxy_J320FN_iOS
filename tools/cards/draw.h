/* One card as a picture, with CoreGraphics only (the letters with NSString), so that preview.c shows the same on a Mac.
 * c: 0 to 51 a card, 52 its back, 53 an empty place.  y points down. */
typedef __typeof__(sizeof(int)) size_type;
#if __LP64__
typedef double F;
#else
typedef float F;
#endif
typedef struct { F x, y; } Point;
typedef struct { F w, h; } Size;
typedef struct { F x, y, w, h; } Rect;
extern void CGContextSetRGBFillColor(void *, F, F, F, F), CGContextSetRGBStrokeColor(void *, F, F, F, F), CGContextSetLineWidth(void *, F),
    CGContextMoveToPoint(void *, F, F), CGContextAddLineToPoint(void *, F, F), CGContextAddCurveToPoint(void *, F, F, F, F, F, F),
    CGContextAddArcToPoint(void *, F, F, F, F, F), CGContextClosePath(void *), CGContextFillPath(void *), CGContextStrokePath(void *),
    CGContextFillEllipseInRect(void *, Rect), CGContextFillRect(void *, Rect);

static void rounded(void *g, F x, F y, F w, F h, F r)
{
    CGContextMoveToPoint(g, x + r, y);
    CGContextAddArcToPoint(g, x + w, y, x + w, y + h, r); CGContextAddArcToPoint(g, x + w, y + h, x, y + h, r);
    CGContextAddArcToPoint(g, x, y + h, x, y, r); CGContextAddArcToPoint(g, x, y, x + w, y, r);
    CGContextClosePath(g);
}
static void heart(void *g, F x, F y, F s, F v)          /* v = -1: upside down, for the spade */
{
    CGContextMoveToPoint(g, x, y + v * s * .5f);
    CGContextAddCurveToPoint(g, x - s * .15f, y + v * s * .28f, x - s * .5f, y + v * s * .1f, x - s * .5f, y - v * s * .18f);
    CGContextAddCurveToPoint(g, x - s * .5f, y - v * s * .54f, x - s * .07f, y - v * s * .54f, x, y - v * s * .22f);
    CGContextAddCurveToPoint(g, x + s * .07f, y - v * s * .54f, x + s * .5f, y - v * s * .54f, x + s * .5f, y - v * s * .18f);
    CGContextAddCurveToPoint(g, x + s * .5f, y + v * s * .1f, x + s * .15f, y + v * s * .28f, x, y + v * s * .5f);
    CGContextClosePath(g); CGContextFillPath(g);
}
static void suit_draw(void *g, uint32_t suit, F x, F y, F s)
{
    if (suit == 1u) { heart(g, x, y, s, 1); return; }
    if (suit == 3u) {
        CGContextMoveToPoint(g, x, y - s * .55f); CGContextAddLineToPoint(g, x + s * .42f, y); CGContextAddLineToPoint(g, x, y + s * .55f);
        CGContextAddLineToPoint(g, x - s * .42f, y); CGContextClosePath(g); CGContextFillPath(g); return;
    }
    if (suit == 0) heart(g, x, y - s * .06f, s * .94f, -1);
    else {
        F r = s * .25f;
        CGContextFillEllipseInRect(g, (Rect){ x - r, y - s * .5f, 2 * r, 2 * r });
        CGContextFillEllipseInRect(g, (Rect){ x - s * .5f, y - s * .1f, 2 * r, 2 * r }); CGContextFillEllipseInRect(g, (Rect){ x, y - s * .1f, 2 * r, 2 * r });
        CGContextFillEllipseInRect(g, (Rect){ x - r * .6f, y - s * .15f, 1.2f * r, 1.2f * r });
    }
    CGContextMoveToPoint(g, x, y); CGContextAddLineToPoint(g, x + s * .2f, y + s * .5f); CGContextAddLineToPoint(g, x - s * .2f, y + s * .5f);
    CGContextClosePath(g); CGContextFillPath(g);
}
/* letters: draws text with its upper left corner at (x, y) */
static void card_draw(void *g, uint32_t c, F w, F h, void (*letters)(const char *, F size, int red, F x, F y))
{
    static const char *const name[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
    F r = w * .1f, k;
    if (c == 53u) {
        CGContextSetRGBStrokeColor(g, 1, 1, 1, .35f); CGContextSetLineWidth(g, 1);
        rounded(g, 1, 1, w - 2, h - 2, r); CGContextStrokePath(g); return;
    }
    CGContextSetRGBFillColor(g, 1, 1, 1, 1); rounded(g, .5f, .5f, w - 1, h - 1, r); CGContextFillPath(g);
    CGContextSetRGBStrokeColor(g, .45f, .45f, .5f, 1); CGContextSetLineWidth(g, .75f); rounded(g, .5f, .5f, w - 1, h - 1, r); CGContextStrokePath(g);
    if (c == 52u) {
        CGContextSetRGBFillColor(g, .16f, .3f, .62f, 1); rounded(g, w * .08f, w * .08f, w * .84f, h - w * .16f, r * .6f); CGContextFillPath(g);
        CGContextSetRGBStrokeColor(g, 1, 1, 1, .45f); CGContextSetLineWidth(g, 1);
        for (k = .2f; k < .45f; k += .1f) { rounded(g, w * k, w * k, w * (1 - 2 * k), h - 2 * w * k, r * .4f); CGContextStrokePath(g); }
        return;
    }
    letters(name[rank_of(c)], w * .4f, (int)(suit_of(c) & 1u), w * .07f, -w * .02f);
    if (suit_of(c) & 1u) CGContextSetRGBFillColor(g, .82f, .1f, .12f, 1); else CGContextSetRGBFillColor(g, .1f, .1f, .12f, 1);
    suit_draw(g, suit_of(c), w * .78f, w * .24f, w * .27f);
    suit_draw(g, suit_of(c), w * .5f, h * .66f, w * .56f);
}
