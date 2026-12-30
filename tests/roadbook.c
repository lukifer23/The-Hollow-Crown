// Observe the existing button runs. No telemetry, no mixer on the release
// path and no second playthrough just to find out where to listen.
#include "roadbook.h"
#include "mixer.h"
#include <assert.h>

typedef struct {
    long long quoted, credited, wages, capped, full;
    long long collected, carried;
    int last, fresh, steps;
} Account;
static Account accounts[BUSINESSES];
static int pulses, entitled;
extern __typeof__(serveCustomers) __real_serveCustomers, __wrap_serveCustomers;

static int balance(Save *p, int i) {
    return i == WAGON_TRADE ? p->till : i == INN_TRADE ? p->innTill : *tradeTill(p, i - FIRST_SHOP);
}

// Quote and actual deposit share this exact tick. A final portion of a
// supper earns the old rate even when the larder becomes empty afterwards.
void __wrap_serveCustomers(Game *g, bool moving) {
    ++pulses;
    Save *p = &g->p;
    if (!inBusiness(p) || !(moving || g->deskBook.working)) {
        __real_serveCustomers(g, moving);
        return;
    }
    ++entitled;
    int before[BUSINESSES];
    Business terms[BUSINESSES];
    int wage = p->inn & INN_OPENED ? innWages(p) : 0;
    int gross = innGuests(p) * (BED_PRICE + suppers(p));
    for (int i = 0; i < BUSINESSES; i++) {
        before[i] = balance(p, i);
        terms[i] = business(p, i);
        assert(terms[i].waiting == before[i] / DAY_TICKS);
    }
    __real_serveCustomers(g, moving);
    for (int i = 0; i < BUSINESSES; i++) {
        Business b = terms[i];
        int space = b.most * DAY_TICKS - before[i], added = balance(p, i) - before[i];
        // Fresh starts. Legacy jar compensation has separate migration tests.
        assert(b.rate >= 0 && space >= 0 && added == (space < b.rate ? space : b.rate));
        Account *a = accounts + i;
        a->quoted += b.rate;
        a->credited += added;
        a->capped += b.rate - added;
        a->full += !space && b.rate > 0;
        a->fresh += added;
        if (i == INN_TRADE) {
            assert(b.rate == gross - wage);
            a->wages += wage;
        }
    }
}

// Save-sized units in every till, whole coins only at the counter. A
// trip can cross title, a slot change or a linked beginning. Never book
// the difference between travelers as a withdrawal or an investment.
static bool reconcile(Game *g, int tick, int page, int coins) {
    Save *p = &g->p;
    static unsigned inn;
    static int slot;
    // Keep the final balance when we leave for the title. If another
    // purse opens, its balance replaces this one outside trading time.
    if (g->page < PLAY) {
        for (int i = 0; i < BUSINESSES; ++i)
            assert(!accounts[i].fresh);
        return false;
    }
    bool same = page >= PLAY && g->slot == slot;
    int paid = 0;
    for (int i = 0; i < BUSINESSES; ++i) {
        Account *a = accounts + i;
        int now = balance(p, i);
        int stage = i == WAGON_TRADE ? p->partnership
                    : i == INN_TRADE ? !!(p->inn & OWN_INN) + mendedCount(p)
                                     : tradeShare(p, i - FIRST_SHOP);
        if (same) {
            int taken = a->last + a->fresh - now;
            assert(taken >= 0 && taken % DAY_TICKS == 0);
            if (taken && page == PANTRY) {
                // A bill settled by Iris never appears as cash. Preserve
                // that distinction even when there is no room for a coin.
                assert(i == WAGON_TRADE && p->gold == coins && g->page == PANTRY);
                assert(!g->hamper.count && g->hamper.wagon && g->save);
                printf("BILL %d %d %d %d\n", tick, i, taken / DAY_TICKS, now);
            } else if (taken) {
                paid += taken / DAY_TICKS;
                a->collected += taken / DAY_TICKS;
                printf("DRAW %d %d %d %d\n", tick, i, taken / DAY_TICKS, now);
            }
            if (stage > a->steps) {
                int substitute = 0;
                if (i == INN_TRADE && coins == p->gold) {
                    for (int j = 0; j < REPAIRS; ++j)
                        if (mended(p, j) && !(inn & ((unsigned)MENDED << j)))
                            substitute += repairs[j].coins;
                }
                Business b = business(p, i);
                assert(b.steps == stage && coins >= p->gold);
                printf("STAKE %d %d %d %d %d %d\n", tick, i, stage, coins - p->gold,
                       substitute, b.rate);
            }
        } else {
            a->carried += now - a->last - a->fresh;
        }
        a->last = now;
        a->fresh = 0;
        a->steps = stage;
    }
    assert(!paid || p->gold - coins == paid);
    inn = p->inn;
    slot = g->slot;
    return same;
}

static int last = -1, muted = -1;
static unsigned calls[BAND_NOTE + 1], quiet[BAND_NOTE + 1], first[BAND_NOTE + 1];
static int active, peak, atCap, nearCap, bought, sold;
static long long income, spent;

// Capture the requested cue after the same step as PCM recording. A room
// change can alter the tune independently of the volume. Callback timing,
// border holds, mixing and the human experience are separate questions.
void hearAndCount(Game *g, int tick, int page, int coins) {
    Soundscape s = listenTo(g);
    int off = s.music == 0 || s.volume == 0;
    assert(s.theme >= 0 && s.theme < THEMES);
    if (last != s.theme || muted != off) {
        printf("TUNE %d %d %d %d %d\n", tick, s.theme, off, g->p.area, g->page);
        last = s.theme;
        muted = off;
    }
    int id = g->sound;
    if (id < 0 || id > BAND_NOTE)
        fprintf(stderr, "Unexpected sound %d at tick %d, area %d, pages %d to %d\n",
                id, tick, g->p.area, page, g->page);
    assert(id >= 0 && id <= BAND_NOTE);
    if (id) {
        if (!calls[id]++)
            first[id] = tick;
        quiet[id] += s.effects == 0 || s.volume == 0;
    }

    // Entering a slot never counts as receiving the contents of its purse.
    bool same = reconcile(g, tick, page, coins);
    if (g->page < PLAY)
        return;
    int now = g->p.gold;
    assert(0 <= now && now <= MAX_COINS);
    ++active;
    if (now > peak)
        peak = now;
    atCap += now == MAX_COINS;
    nearCap += 10 * now >= 9 * MAX_COINS;
    if (!same || now == coins)
        return;
    if (now < coins) {
        spent += coins - now;
        ++bought;
    } else {
        income += now - coins;
        ++sold;
    }
    printf("PURSE %d %d %d %d %d\n", tick, page, g->p.area, coins, now);
}

void closeRoadbook(void) {
    for (int i = 1; i <= BAND_NOTE; ++i)
        if (calls[i])
            printf("EFFECT %d %u %u %u\n", i, first[i], calls[i], quiet[i]);
    for (int i = 0; i < BUSINESSES; i++) {
        Account a = accounts[i];
        if (a.quoted || a.wages || a.collected || a.last || a.carried)
            printf("TILL %d %lld %lld %lld %lld %lld %lld %d %lld\n", i, a.quoted, a.credited,
                   a.wages, a.capped, a.full, a.collected, a.last, a.carried);
    }
    printf("MONEY %d %d %d %d %lld %lld %d %d %d %d %d %d\n",
           active, peak, atCap, nearCap, income, spent, sold, bought, pulses, entitled, DAY_TICKS, MAX_COINS);
}
