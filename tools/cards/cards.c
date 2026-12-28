/* Solitaire and Blackjack, an ordinary app without OpenGL: every card is an image view that iOS moves, so dragging costs almost nothing.
 * In C against the Objective-C runtime like tools/cube; it is installed in place of Tips.app's program, which iOS already lists.
 * The rules are in solitaire.h and blackjack.h, the places in layout.h, the pictures in draw.h; tests/cards_test.c checks the first three.
 * No network, no money: the chips are only points. */
#include <stdint.h>
#include "solitaire.h"
#include "blackjack.h"
#include "layout.h"
#include "draw.h"
typedef void *id, *SEL;
extern id objc_getClass(const char *), objc_allocateClassPair(id, const char *, size_type);
extern void objc_registerClassPair(id), objc_msgSend(void), objc_msgSend_stret(void);
extern SEL sel_registerName(const char *);
extern signed char class_addMethod(id, SEL, void *, const char *);
extern int UIApplicationMain(int, char **, id, id);
extern void UIGraphicsBeginImageContextWithOptions(Size, signed char, F), UIGraphicsEndImageContext(void);
extern id UIGraphicsGetImageFromCurrentImageContext(void);
extern void *UIGraphicsGetCurrentContext(void);
extern int snprintf(char *, size_type, const char *, ...), open(const char *, int, ...), close(int), mkdir(const char *, unsigned short);
extern long write(int, const void *, size_type), read(int, void *, size_type);
extern char *getenv(const char *);
extern uint32_t arc4random(void);
#define S(n) sel_registerName(n)
#define M(r, ...) ((r (*)(id, SEL, ##__VA_ARGS__))objc_msgSend)         /* M(result, argument types...)(object, S("selector"), arguments...) */
static id cls(const char *s) { return objc_getClass(s); }
static id str(const char *s) { return M(id, const char *)(cls("NSString"), S("stringWithUTF8String:"), s); }
static id color(F r, F g, F b, F a) { return M(id, F, F, F, F)(cls("UIColor"), S("colorWithRed:green:blue:alpha:"), r, g, b, a); }
static id framed(const char *c, Rect r) { return M(id, Rect)(M(id)(cls(c), S("alloc")), S("initWithFrame:"), r); }

static int fd = -1;
#define SAY(...) do { char b_[200]; int n_ = snprintf(b_, sizeof(b_), __VA_ARGS__); if (fd >= 0 && n_ > 0) (void)write(fd, b_, (size_type)n_); } while (0)

static struct lay L;
static struct game g;
static struct moves undo;
static struct bj bj;
static uint32_t mode, count;                            /* 0 solitaire, 1 blackjack; moves made */
static id window, table, info, button[4], view[2][52], slot[PILES], picture[2][54];
static uint8_t shown[2][52];                            /* the picture a view has, + 1 */
static struct { uint32_t on, p, i, moved; Point from; } drag;
static F bw, bh;                                        /* size of a blackjack card */

static void letters(const char *t, F size, int red, F x, F y)
{
    id v[2] = { M(id, F)(cls("UIFont"), S("boldSystemFontOfSize:"), size), red ? color(.82f, .1f, .12f, 1) : color(.1f, .1f, .12f, 1) }, k[2] = { str("NSFont"), str("NSColor") };
    M(void, Point, id)(str(t), S("drawAtPoint:withAttributes:"), (Point){ x, y },
        M(id, id *, id *, unsigned long)(cls("NSDictionary"), S("dictionaryWithObjects:forKeys:count:"), v, k, 2ul));
}
static id card_picture(uint32_t big, uint32_t c)        /* drawn when first needed */
{
    if (!picture[big][c]) {
        Size s = big ? (Size){ bw, bh } : (Size){ L.cw, L.ch };
        UIGraphicsBeginImageContextWithOptions(s, 0, 0);
        card_draw(UIGraphicsGetCurrentContext(), c, s.w, s.h, letters);
        picture[big][c] = M(id)(UIGraphicsGetImageFromCurrentImageContext(), S("retain"));
        UIGraphicsEndImageContext();
    }
    return picture[big][c];
}
static void set_card(uint32_t big, uint32_t c, uint32_t up, F x, F y)
{
    id v = view[big][c];
    uint32_t want = up ? c : 52u;
    if (shown[big][c] != want + 1u) { M(void, id)(v, S("setImage:"), card_picture(big, want)); shown[big][c] = (uint8_t)(want + 1u); }
    M(void, Point)(v, S("setCenter:"), (Point){ x + (big ? bw : L.cw) * .5f, y + (big ? bh : L.ch) * .5f });
    M(void, signed char)(v, S("setHidden:"), 0);
    M(void, id)(table, S("bringSubviewToFront:"), v);
}
static void say(const char *t) { M(void, id)(info, S("setText:"), str(t)); M(void, id)(table, S("bringSubviewToFront:"), info); }
static void name_buttons(const char *a, const char *b, const char *c, const char *d)
{
    const char *t[4] = { a, b, c, d };
    int i;
    for (i = 0; i < 4; i++) { M(void, id)(button[i], S("setText:"), str(t[i])); M(void, F)(button[i], S("setAlpha:"), t[i][0] ? 1.f : .25f); }
}
/* Puts everything where it belongs; the cards of pile `last` (PILES: none) end up on top of the others while they move. */
static void show(uint32_t last, int slowly)
{
    uint32_t k, p, i, c;
    char t[120];
    float x, y;
    if (slowly) { M(void, id, void *)(cls("UIView"), S("beginAnimations:context:"), 0, 0); M(void, double)(cls("UIView"), S("setAnimationDuration:"), .18); }
    if (!mode) {
        for (k = 0; k <= PILES; k++) {
            p = k == PILES ? last : k;
            if (p >= PILES || (k < PILES && p == last)) continue;
            for (i = 0; i < g.n[p]; i++) { c = g.c[p][i]; place(&L, &g, p, i, &x, &y); set_card(0, c & 63u, c & UP, x, y); }
        }
        name_buttons("Blackjack", "", undo.count ? "Undo" : "", "New");
        say(game_won(&g) ? "You won!" : "");
    } else {
        for (c = 0; c < 52u; c++) M(void, signed char)(view[1][c], S("setHidden:"), 1);
        for (k = 0; k < 2u && bj.state != BJ_WAIT; k++) {
            uint32_t n = k ? bj.nm : bj.nd;
            F step = n > 1u ? (L.W - 20.f - bw) / (F)(n - 1u) : 0, left;
            if (step > bw * .62f) step = bw * .62f;
            left = (L.W - bw - step * (F)(n ? n - 1u : 0)) * .5f;
            for (i = 0; i < n; i++) set_card(1, k ? bj.me[i] : bj.dl[i], k || i || bj.state == BJ_END, left + step * (F)i, k ? L.H - BAR - bh - 46.f : 40.f);
        }
        if (bj.state == BJ_PLAY) {
            snprintf(t, sizeof(t), "You have %d\nBet %d, chips left %d", bj_value(bj.me, bj.nm), bj.stake, bj.chips);
            name_buttons("Solitaire", "Hit", "Stand", bj.nm == 2 && bj.chips >= bj.stake ? "Double" : "");
        } else {
            if (bj.state == BJ_END)
                snprintf(t, sizeof(t), "%s\nDealer %d, you %d.  Chips %d, next bet %d", bj.gain > 0 ? "You win" : bj.gain ? "Dealer wins" : "Even",
                         bj_value(bj.dl, bj.nd), bj_value(bj.me, bj.nm), bj.chips, bj.bet);
            else snprintf(t, sizeof(t), "Blackjack\nChips %d, bet %d", bj.chips, bj.bet);
            name_buttons("Solitaire", "Bet -", "Bet +", "Deal");
        }
        say(t);
    }
    if (slowly) M(void)(cls("UIView"), S("commitAnimations"));
}
static void switch_to(uint32_t m)
{
    uint32_t k;
    mode = m;
    for (k = 0; k < 52u; k++) M(void, signed char)(view[!m][k], S("setHidden:"), 1);
    for (k = 0; k < PILES; k++) M(void, signed char)(slot[k], S("setHidden:"), (signed char)(m != 0));
    M(void, Rect)(info, S("setFrame:"), m ? (Rect){ 0, 40.f + bh + 6.f, L.W, 56.f } : (Rect){ 0, L.H * .5f, L.W, 56.f });
    show(PILES, 0);
}

/* The state of both games, kept while the app is away. */
#define MAGIC 0x4a334331u
static struct { uint32_t magic, mode, count; struct game g; int chips, bet; } saved;
static char saved_at[400];
static void save(void)
{
    int f;
    if (!saved_at[0] || (f = open(saved_at, 0x601, 0644)) < 0) return;
    saved.magic = MAGIC; saved.mode = mode; saved.count = count; saved.g = g;
    saved.chips = bj.chips + (bj.state == BJ_PLAY ? bj.stake : 0); saved.bet = bj.bet;          /* an open hand is given back */
    (void)write(f, &saved, sizeof(saved));
    (void)close(f);
}
static int load(void)
{
    int f = saved_at[0] ? open(saved_at, 0) : -1;
    long n;
    if (f < 0) return 0;
    n = read(f, &saved, sizeof(saved));
    (void)close(f);
    if (n != (long)sizeof(saved) || saved.magic != MAGIC || !game_good(&saved.g) || saved.chips < 0 || saved.chips > 100000000 || saved.bet < 10 || saved.bet > 1000) return 0;
    g = saved.g; count = saved.count; bj.chips = saved.chips; bj.bet = saved.bet; mode = saved.mode & 1u;
    return 1;
}

static void press(uint32_t b)
{
    if (!b) { switch_to(!mode); return; }
    if (!mode) {
        if (b == 2u && move_back(&undo, &g)) show(PILES, 1);
        if (b == 3u) { remember(&undo, &g); game_deal(&g, arc4random()); count = 0; SAY("new game\n"); show(PILES, 1); }       /* Undo brings the old one back */
        return;
    }
    if (bj.state == BJ_PLAY) {
        if (b == 1u) bj_hit(&bj); else if (b == 2u) bj_stand(&bj); else (void)bj_double(&bj);
    } else if (b == 3u) bj_deal(&bj, arc4random());
    else { bj.bet += b == 1u ? -10 : 10; if (bj.bet > 1000) bj.bet = 1000; if (bj.bet > bj.chips) bj.bet = bj.chips; if (bj.bet < 10) bj.bet = 10; }
    show(PILES, 0);
}
static Point where(id touches)
{
    return ((Point (*)(id, SEL, id))objc_msgSend_stret)(M(id)(touches, S("anyObject")), S("locationInView:"), table);
}
static void began(id self, SEL s, id touches, id e)
{
    Point p = where(touches);
    uint32_t q, i;
    (void)self; (void)s; (void)e;
    drag.on = 0;
    if (p.y >= L.H - BAR) { press(p.x < L.W * .25f ? 0 : p.x < L.W * .5f ? 1u : p.x < L.W * .75f ? 2u : 3u); return; }
    if (mode || !find(&L, &g, p.x, p.y, &q, &i)) return;
    if (q == STOCK) { if (next_card(&undo, &g)) show(WASTE, 1); return; }
    if (!can_take(&g, q, i)) return;
    drag.on = 1; drag.p = q; drag.i = i; drag.moved = 0; drag.from = p;
    for (; i < g.n[q]; i++) M(void, id)(table, S("bringSubviewToFront:"), view[0][g.c[q][i] & 63u]);
}
static void moved(id self, SEL s, id touches, id e)
{
    Point p;
    uint32_t i;
    float x, y;
    F dx, dy;
    (void)self; (void)s; (void)e;
    if (!drag.on) return;
    p = where(touches); dx = p.x - drag.from.x; dy = p.y - drag.from.y;
    if (!drag.moved && dx * dx + dy * dy < 64.f) return;
    drag.moved = 1;
    for (i = drag.i; i < g.n[drag.p]; i++) {
        place(&L, &g, drag.p, i, &x, &y);
        M(void, Point)(view[0][g.c[drag.p][i] & 63u], S("setCenter:"), (Point){ x + L.cw * .5f + dx, y + L.ch * .5f + dy });
    }
}
static void ended(id self, SEL s, id touches, id e)
{
    uint32_t to;
    float x, y;
    Point p;
    (void)self; (void)s; (void)e;
    if (!drag.on) return;
    drag.on = 0;
    p = where(touches);
    if (drag.moved) { place(&L, &g, drag.p, drag.i, &x, &y); to = drop_place(&L, &g, drag.p, drag.i, x + L.cw * .5f + p.x - drag.from.x, y + L.ch * .5f + p.y - drag.from.y); }
    else to = best_place(&g, drag.p, drag.i);
    if (to < PILES && move_cards(&undo, &g, drag.p, drag.i, to)) { count++; if (game_won(&g)) SAY("won after %u moves\n", count); show(to, 1); }
    else show(drag.p, 1);
}
static void cancelled(id self, SEL s, id touches, id e) { (void)self; (void)s; (void)touches; (void)e; if (drag.on) { drag.on = 0; show(drag.p, 0); } }
static void resign(id self, SEL s, id a) { (void)self; (void)s; (void)a; save(); SAY("away after %u moves, chips %d\n", count, bj.chips); }

static id label(Rect r, F size)
{
    id l = framed("UILabel", r);
    M(void, id)(l, S("setTextColor:"), M(id)(cls("UIColor"), S("whiteColor"))); M(void, int)(l, S("setTextAlignment:"), 1); M(void, int)(l, S("setNumberOfLines:"), 2);
    M(void, id)(l, S("setFont:"), M(id, F)(cls("UIFont"), S("boldSystemFontOfSize:"), size));
    M(void, id)(l, S("setBackgroundColor:"), M(id)(cls("UIColor"), S("clearColor")));
    M(void, id)(table, S("addSubview:"), l);
    return l;
}
static signed char launched(id self, SEL s, id app, id opt)
{
    Rect r = ((Rect (*)(id, SEL))objc_msgSend_stret)(M(id)(cls("UIScreen"), S("mainScreen")), S("bounds"));
    const char *home = getenv("HOME");
    char p[400];
    uint32_t k, b;
    float x, y;
    id vc;
    (void)self; (void)s; (void)app; (void)opt;
    if (home && snprintf(p, sizeof(p), "%s/Library/Logs", home) < 360) {
        (void)mkdir(p, 0755);
        snprintf(p, sizeof(p), "%s/Library/Logs/j3cards.log", home); fd = open(p, 0x601, 0644);
        snprintf(saved_at, sizeof(saved_at), "%s/Library/j3cards.save", home);
    }
    SAY("cards: screen %dx%d\n", (int)r.w, (int)r.h);
    lay_make(&L, (float)r.w, (float)r.h);
    bw = (F)(int)(L.cw * 1.8f); bh = (F)(int)(bw * 1.42f);
    window = framed("UIWindow", r);
    vc = M(id)(M(id)(cls("UIViewController"), S("alloc")), S("init"));
    table = framed("J3CardTable", r);
    M(void, id)(table, S("setBackgroundColor:"), color(.05f, .36f, .2f, 1));
    M(void, id)(vc, S("setView:"), table);
    for (k = 0; k < PILES; k++) {
        slot[k] = M(id, id)(M(id)(cls("UIImageView"), S("alloc")), S("initWithImage:"), card_picture(0, 53));
        place(&L, &g, k, 0, &x, &y);
        M(void, Point)(slot[k], S("setCenter:"), (Point){ x + L.cw * .5f, y + L.ch * .5f });
        M(void, id)(table, S("addSubview:"), slot[k]);
    }
    for (b = 0; b < 2u; b++) for (k = 0; k < 52u; k++) {
        view[b][k] = framed("UIImageView", (Rect){ 0, 0, b ? bw : L.cw, b ? bh : L.ch });
        M(void, signed char)(view[b][k], S("setHidden:"), 1);
        M(void, id)(table, S("addSubview:"), view[b][k]);
    }
    info = label((Rect){ 0, 0, 10, 10 }, 16.f);
    for (k = 0; k < 4u; k++) {
        button[k] = label((Rect){ (F)k * L.W * .25f + 3.f, L.H - BAR + 5.f, L.W * .25f - 6.f, BAR - 10.f }, 14.f);
        M(void, id)(button[k], S("setBackgroundColor:"), color(0, 0, 0, .3f));
    }
    bj.chips = 100; bj.bet = 10;
    k = (uint32_t)load();
    if (!k) game_deal(&g, arc4random());
    SAY("saved game %u\n", k);
    switch_to(mode);
    M(void, id)(window, S("setRootViewController:"), vc);
    M(void)(window, S("makeKeyAndVisible"));
    SAY("ready\n");
    return 1;
}
int main(int argc, char **argv)
{
    id pool = M(id)(M(id)(cls("NSAutoreleasePool"), S("alloc")), S("init")), c = objc_allocateClassPair(cls("UIView"), "J3CardTable", 0);
    class_addMethod(c, S("touchesBegan:withEvent:"), (void *)began, "v@:@@"); class_addMethod(c, S("touchesMoved:withEvent:"), (void *)moved, "v@:@@");
    class_addMethod(c, S("touchesEnded:withEvent:"), (void *)ended, "v@:@@"); class_addMethod(c, S("touchesCancelled:withEvent:"), (void *)cancelled, "v@:@@");
    objc_registerClassPair(c);
    c = objc_allocateClassPair(cls("UIResponder"), "J3CardDelegate", 0);
    class_addMethod(c, S("application:didFinishLaunchingWithOptions:"), (void *)launched, "c@:@@");
    class_addMethod(c, S("applicationWillResignActive:"), (void *)resign, "v@:@");
    objc_registerClassPair(c);
    (void)pool;
    return UIApplicationMain(argc, argv, 0, str("J3CardDelegate"));
}
