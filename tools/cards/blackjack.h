/* Blackjack for play chips, one deck, shuffled for every hand: only the rules.  The dealer stands on every 17, a blackjack pays 3 to 2,
 * doubling on the first two cards; no splitting, no insurance.  Needs solitaire.h (shuffle, rank_of). */
enum { BJ_WAIT, BJ_PLAY, BJ_END };
struct bj { uint8_t deck[52], me[12], dl[12], at, nm, nd, state; int chips, bet, stake, gain; };

static int bj_value(const uint8_t *c, uint32_t n)
{
    int v = 0, ace = 0;
    for (; n; n--, c++) { int r = (int)rank_of(*c) + 1; v += r > 10 ? 10 : r; ace |= r == 1; }
    return ace && v <= 11 ? v + 10 : v;
}
static void bj_finish(struct bj *b)
{
    int me = bj_value(b->me, b->nm), dl, natural = me == 21 && b->nm == 2;
    if (me <= 21 && !natural)
        while (bj_value(b->dl, b->nd) < 17) b->dl[b->nd++] = b->deck[b->at++];
    dl = bj_value(b->dl, b->nd);
    if (natural) b->gain = dl == 21 ? 0 : b->stake + (b->stake >> 1);
    else if (me > 21 || (dl == 21 && b->nd == 2)) b->gain = -b->stake;
    else b->gain = dl > 21 || me > dl ? b->stake : me == dl ? 0 : -b->stake;
    b->chips += b->stake + b->gain;     /* the stake was taken when it was set */
    b->state = BJ_END;
}
static void bj_deal(struct bj *b, uint32_t seed)
{
    if (b->chips < 10) b->chips = 100;                      /* broke: a new purse */
    if (b->bet > b->chips) b->bet = b->chips;
    shuffle(b->deck, seed);
    b->stake = b->bet; b->chips -= b->stake; b->gain = 0;
    b->me[0] = b->deck[0]; b->dl[0] = b->deck[1]; b->me[1] = b->deck[2]; b->dl[1] = b->deck[3];
    b->at = 4; b->nm = b->nd = 2; b->state = BJ_PLAY;
    if (bj_value(b->me, 2) == 21 || bj_value(b->dl, 2) == 21) bj_finish(b);
}
static void bj_hit(struct bj *b)
{
    if (b->state != BJ_PLAY) return;
    b->me[b->nm++] = b->deck[b->at++];
    if (bj_value(b->me, b->nm) >= 21) bj_finish(b);
}
static void bj_stand(struct bj *b) { if (b->state == BJ_PLAY) bj_finish(b); }
static int bj_double(struct bj *b)
{
    if (b->state != BJ_PLAY || b->nm != 2 || b->chips < b->stake) return 0;
    b->chips -= b->stake; b->stake += b->stake;
    b->me[b->nm++] = b->deck[b->at++];
    bj_finish(b);
    return 1;
}
