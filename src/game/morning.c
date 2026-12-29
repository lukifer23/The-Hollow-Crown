#include "roadtime.h"
#include "palace_work.h"

// Leave the introduction to Nub, Ondra's fitting, the first pie and
// Winnow's free meal with their original owners.
const char *palaceAsk(Game *g, int site) {
    const Save *p = &g->p;
    unsigned k = p->palace;
    if (!(k & FAMILY_FIRE))
        return NULL;
    bool street = k & STREET_FIRES;
    if (site == WINNOW && p->hp >= 100)
        return !(k & DAWN_PLATE) ? "You left your stool here. Just in front of the awning. If you "
                                   "don't sit on it soon the dragon will put the washing on it."
               : street ? "Malka sent the first cart straight to the loft. I sent it back with a "
                          "loaf on every brick. Now she wants to know if I can do that every day."
                        : "Malka put my name down for four in the morning. We had words. She came "
                          "at four with her sleeves rolled up and did the dough.";
    if (site == ASH_WATCH)
        return street ? "Six o'clock. I count the windows. One, two, three. They stay bright. "
                        "A cart rattles under the rope loft."
                      : "Six o'clock. A second lamp goes up beside the first at the tower. "
                        "I wait for the streets to go dark. They don't.";
    if (site == NUB && (p->ember & MET_NUB) && p->tracked == Q_WINTER && !hasNews(p, NUB))
        return street ? "A cart brought us hot bricks. There was a note on the bottom one. I had "
                        "to wait till Tuesday to read it. It said 'HOT.'"
                      : "They ordered two lamps. One for each watcher. I made a third, in case "
                        "they both need to look for something.";
    return NULL;
}

static void ready(Game *g, int mode) {
    g->palace.mode = mode;
    g->palace.age = 0;
    g->sound = UI;
}

static void bread(Game *g) {
    Save *p = &g->p;
    if (!(p->palace & FAMILY_FIRE) || (p->palace & DAWN_PLATE))
        return;
    // The first breakfast uses the same clock as the inns. Sitting
    // during breakfast never skips forward to the following day.
    if (!breakfastHour(p))
        passTime(p, ticksToMinute(p, 7 * 60));
    p->hp = 100;
    int old = p->xp;
    markPalace(g, 0, (g->palace.row + 1) * PLATE_STEP, 180);
    g->palace.result = p->xp - old;
    ready(g, AFTER_BREAD);
    g->sound = TRUE_NOTE;
}

bool breakfastHour(const Save *p) {
    return onShift(localMinute(p), (ShiftHours){6 * 60, 11 * 60});
}

static void rideOut(Game *g) {
    Save *p = &g->p;
    if (!(p->palace & DAWN_PLATE))
        return;
    palaceLeave(g);
    if (p->palace & WATCHED_FIRE) {
        enter(g, WINTER_TABLE, -8.18f, -8.2f);
        note(g, "With the watch   /   The speaking table");
    } else {
        ShiftHours hours = dryingShift(p);
        if (!onShift(localMinute(p), hours))
            passTime(p, ticksToMinute(p, hours.start));
        enter(g, KILN_YARD, 7.24f, -.39f);
        g->face = p->yaw = PI / 2;
        note(g, "With the cart   /   The drying room is warm");
    }
}

void lastFire(Game *g, unsigned h) {
    Palace *w = &g->palace;
    if (h & B) {
        switch (w->mode) {
        case QUEENS_ACCOUNT:
            ready(g, LAST_ORDER);
            break;
        case HEAR_STREET:
            ready(g, QUEENS_ACCOUNT);
            break;
        case HEAR_WATCH:
            ready(g, HEAR_STREET);
            break;
        case HEAR_BOTH:
            ready(g, HEAR_WATCH);
            break;
        case SIGN_SETTLEMENT:
            ready(g, HEAR_BOTH);
            break;
        case PASS_BREAD:
            ready(g, FIRST_SEAT);
            break;
        default:
            palaceLeave(g);
            break;
        }
        return;
    }
    // Closing the old footbath with A must never board a cart, advance
    // the clock or leave Emberfall. The Ashbank stool keeps its own keys.
    if (w->mode == DAY_SERVICE && w->site == HOT_SPRING) {
        if (h & A)
            palaceLeave(g);
        else if (h & X)
            rideOut(g);
        return;
    }
    int n = w->mode == HEAR_BOTH ? 2 : w->mode == PASS_BREAD ? 3 : 0;
    int step = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (n && step) {
        w->row = (w->row + n + step) % n;
        g->sound = WOOD_HIGH;
        return;
    }
    if (!(h & A))
        return;
    switch (w->mode) {
    case LAST_ORDER:
        ready(g, QUEENS_ACCOUNT);
        break;
    case QUEENS_ACCOUNT:
        ready(g, HEAR_STREET);
        break;
    case HEAR_STREET:
        ready(g, HEAR_WATCH);
        break;
    case HEAR_WATCH:
        ready(g, HEAR_BOTH);
        break;
    case HEAR_BOTH:
        ready(g, SIGN_SETTLEMENT);
        break;
    case SIGN_SETTLEMENT:
        if (!(g->p.palace & FAMILY_FIRE) && (g->p.palace & SEEN_TABLE)) {
            markPalace(g, 0, w->row ? WATCHED_FIRE : STREET_FIRES, 0);
            ready(g, CARRY_KEYS);
            g->sound = BELL;
        }
        break;
    case FIRST_SEAT:
        ready(g, PASS_BREAD);
        break;
    case PASS_BREAD:
        bread(g);
        break;
    case DAY_SERVICE:
        rideOut(g);
        break;
    default:
        palaceLeave(g);
        break;
    }
}
