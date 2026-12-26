#include "game.h"

// The night run starts at the map. The saved position is always a safe
// one at the table, or at the book. Never resume halfway into a dive.
static void phase(NightRun *n, enum NightStage next) {
    n->stage = next;
    n->age = n->message = n->page = 0;
    n->help = false;
}
static void backToPost(Game *g) {
    g->winds.night = (NightRun){0};
    g->page = PLAY;
    g->sound = LAND;
    g->notice = 0;
}
static void prepare(Game *g, int stop) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    n->stop = stop;
    n->lamp = n->span = 0;
    if (w->pick == mailLegs[stop].dragon)
        w->pick = flyerAsks(&g->p, ON_CINDER) ? ON_CINDER : KIND_FIZZ;
    if (w->pick == mailLegs[stop].dragon)
        w->pick = KIND_PARCEL;
    phase(n, NIGHT_PLAN);
}
void nightMap(Game *g, bool book) {
    WindTrip *w = &g->winds;
    *w = (WindTrip){.pick = lastFlyer(&g->p), .again = w->again, .hello = w->hello,
                    .y = 18, .z = -75};
    const bool arrived = mailCount(&g->p) == MAIL_STOPS;
    NightRun *n = &w->night;
    n->replay = arrived;
    n->found = (g->p.night & MAIL_FOUND) != 0;
    g->page = ROUND_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
    if (book)
        phase(n, NIGHT_LOG);
    else if (arrived && !(g->p.night & MAIL_WROTE))
        n->stop = n->seen = MAIL_STOPS - 1, phase(n, NIGHT_READ);
    else
        prepare(g, arrived ? 0 : mailCount(&g->p));
}

// Each stone marks a place the rider can turn back to. Pull back on the
// stick to hover. Steering by the lamps, speed and height are independent.
WindSpot nightMark(int stop, int span) {
    if (span < 0)
        return (WindSpot){0,18,-75};
    const MailLeg *l = mailLegs + stop;
    return (WindSpot){l->x[span],l->y[span],-45.f + 30 * span};
}
float nightWind(const NightRun *n) {
    const int i = n->span;
    switch (n->stop) {
    case 0: return 0;
    case 1: return 1.5f;
    case 2: return i < 2 ? -2 : .8f;
    case 3: return i == 2 ? 0 : i < 2 ? 2.6f : -2.6f;
    case 4: return i % 2 ? 2.7f : -2.7f;
    default: return 2.9f * sinf(n->age * .029f);
    }
}
float nightWidth(const NightRun *n) {
    return 4.6f - .28f * n->stop;
}
static void retryFromLight(Game *g) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    WindSpot a = nightMark(n->stop, n->span - 1);
    w->x = a.x, w->y = a.y, w->z = a.z;
    w->yaw = w->bank = w->dive = w->turn = w->climb = w->speed = 0;
    phase(n, NIGHT_FLY);
    g->sound = DOWNSTROKE;
}
static void fail(Game *g, int why) {
    NightRun *n = &g->winds.night;
    n->chain = 0;
    n->fault = why;
    phase(n, NIGHT_RETRY);
    g->sound = TONE_LOW;
}
static void handOff(Game *g) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    Save *p = &g->p;
    if (!n->defend || n->flame != 3 || n->chain != n->stop)
        n->chain = 0;
    else
        ++n->chain;
    if (!n->replay && n->stop == mailCount(p)) {
        p->night += MAIL_COUNT;
        if (!n->relay)
            p->night |= MAIL_FLOWN << n->stop;
        if (n->defend)
            p->night |= MAIL_ESCORT << n->stop;
        gainExperience(p, 35);
        g->save = 1;
    }
    if (n->chain == MAIL_STOPS && !(p->night & MAIL_CLEAR)) {
        p->night |= MAIL_CLEAR;
        g->save = 1;
    }
    g->sound = BELL;
    phase(n, NIGHT_LETTER);
}
static void escort(Game *g) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    phase(n, NIGHT_FIGHT);
    w->x = w->yaw = w->turn = w->bank = w->dive = w->climb = 0;
    w->y = 18;
    w->z = 36;
    w->speed = 0;
    n->flame = 3;
    n->guard = n->fire = n->move = n->passed = n->hurt = n->strike = 0;
    n->hit = n->braced = false;
    g->sound = WHIRL;
}
static void toPerch(Game *g) {
    phase(&g->winds.night, NIGHT_PERCH);
    if (g->winds.night.relay)
        g->sound = CHIME;
}
static void lean(WindTrip *w, Cmd c, bool circling) {
    const Flyer *f = flyers + w->pick;
    // At a perch, the dragon circles back to the lantern when released.
    float turn = clamp(c.x, -1, 1);
    if (fabsf(turn) < .12f)
        turn = circling ? clamp(-w->x * .42f, -1, 1) : 0;
    float rise = !!(c.held & Y) - !!(c.held & B);
    if (circling && !rise)
        rise = clamp((18 - w->y) * .42f, -1, 1);
    w->climb += clamp((rise * f->climb - w->climb) * .16f, -.72f, .72f);
    w->turn += clamp((turn * (.79f + 8 * f->turn) - w->turn) * .2f, -.085f, .085f);
    w->yaw = w->turn * .59f;
    w->bank += clamp((-w->turn * .55f - w->bank) * .19f, -.045f, .045f);
    w->dive += clamp((-w->climb * .043f - w->dive) * .12f, -.032f, .032f);
    w->x += (w->turn * 11 + (circling ? 0 : nightWind(&w->night))) * DT;
    w->x = clamp(w->x, circling ? -7 : -22, circling ? 7 : 22);
    w->y = clamp(w->y + w->climb * DT, circling ? 11 : MAIL_BOTTOM, circling ? 25 : MAIL_TOP);
}
static void fly(Game *g, Cmd c) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    lean(w, c, false);
    float throttle = clamp(.84f + c.z * 1.08f, 0, 1.2f);
    if (c.held & SPRINT)
        throttle = 1.42f;
    w->speed += clamp((throttle * flyers[w->pick].fast - w->speed) * .12f, -.6f, .48f);
    w->z += w->speed * DT;
    WindSpot target = nightMark(n->stop, n->span);
    if (w->z < target.z)
        return;
    if (dist(w->x-target.x, w->y-target.y) > nightWidth(n)) {
        fail(g, DARK_ARCH);
        return;
    }
    ++n->span;
    if (n->span == MAIL_SPANS)
        toPerch(g);
    else
        g->sound = CHIME;
}

// Each hood shelters one lamp. Some are on the same rod. A tied pair
// turns together in the direction shown on the brass plate.
bool litForMail(const NightRun *n, int lamp) {
    return n->hood[lamp] == mailLegs[n->stop].hood[lamp];
}
int signalLamp(const NightRun *n, int step) {
    const int orders[MAIL_STOPS][MAIL_LAMPS] = {{0,1,2},{1,0,2},{1,2,0},{2,1,0},{0,2,1},{2,0,1}};
    return orders[n->stop][step];
}
int nightSignal(const NightRun *n, int step) {
    return mailLegs[n->stop].hood[signalLamp(n,step)];
}
static void relay(Game *g, unsigned hit) {
    NightRun *n = &g->winds.night;
    if (n->stage == NIGHT_RELAY) {
        int d = !!(hit & RIGHT) - !!(hit & LEFT);
        if (d) {
            n->lamp = (n->lamp + d + MAIL_LAMPS) % MAIL_LAMPS;
            g->sound = UI;
        }
        if (hit & A) {
            const int turn = mailLegs[n->stop].link[n->lamp];
            for (int i = 0; i < MAIL_LAMPS; ++i)
                if (turn & (1 << i))
                    n->hood[i] = (n->hood[i] + 1) % 3;
            g->sound = litForMail(n, n->lamp) ? CHIME : WOOD_LOW;
            for (int i = 0; i < MAIL_LAMPS; ++i)
                if (!litForMail(n, i))
                    return;
            phase(n, NIGHT_SIGNAL);
            n->seen = 0;
            g->sound = TRUE_NOTE;
        }
        return;
    }
    int key = hit & (A|Y|B);
    if (key) {
        if (key == (int[]){B,A,Y}[nightSignal(n, n->seen)]) {
            g->sound = CHIME;
            ++n->seen;
            n->message = 22;
            if (n->seen == MAIL_LAMPS)
                toPerch(g);
        } else {
            n->message = 54;
            g->sound = TONE_LOW;
        }
    }
}

// Snaplock is a test the riders built. At the first cut he sweeps
// across the flight. At the second he goes after the lantern itself.
// His counterweight pulls him straight up after each committed attack.
int nightMoves(const NightRun *n) {
    return 2 + n->stop / 2;
}
int nightAttack(const NightRun *n) {
    static const int attacks[MAIL_STOPS][4] = {
        {LOW_SWEEP,LANTERN_DIVE},
        {HOOK_LEFT,HOOK_RIGHT},
        {LANTERN_DIVE,HOOK_RIGHT,LOW_SWEEP},
        {HOOK_LEFT,BRASS_FEINT,LANTERN_DIVE},
        {LOW_SWEEP,HOOK_RIGHT,BRASS_FEINT,HOOK_LEFT},
        {BRASS_FEINT,HOOK_LEFT,LOW_SWEEP,LANTERN_DIVE}
    };
    return attacks[n->stop][n->move];
}
int nightWarning(const NightRun *n) {
    int feint = nightAttack(n) == BRASS_FEINT;
    return 115 - 7 * n->stop + 33 * feint;
}
int counterFor(const NightRun *n) {
    return 58 - 4 * n->stop;
}
static bool parry(const WindTrip *w) {
    const NightRun *n = &w->night;
    switch (nightAttack(n)) {
    case LOW_SWEEP: return w->y < 14;
    case HOOK_LEFT: return w->x > 3.8f;
    case HOOK_RIGHT: return w->x < -3.8f;
    case BRASS_FEINT: return w->y > 21 && n->guard > DEFLECT_REST;
    default: return n->guard > DEFLECT_REST;
    }
}
static void fight(Game *g, Cmd c) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    lean(w, c, true);
    const int age = n->age - nightWarning(n);
    const int lift = age - HAWK_LIFT;
    n->guard -= n->guard > 0;
    n->fire -= n->fire > 0;
    n->hurt -= n->hurt > 0;
    // The player answered the prompt on the preceding frame. Count
    // the very last displayed tick, including the one before impact.
    if (age <= 0 && (c.hit & A) && !n->guard) {
        n->guard = DEFLECT_TICKS + DEFLECT_REST;
        g->sound = TRUE_NOTE;
    }
    if (age == -DEFLECT_TICKS)
        g->sound = WOOD_LOW;
    if (!age) {
        n->braced = parry(w);
        if (!n->braced) {
            --n->flame;
            n->hurt = 36;
            g->sound = FAR_THUNDER;
        } else
            g->sound = CHIME;
    }
    if (c.hit & X && !n->fire && !n->hit) {
        n->fire = BOLT_TICKS;
        if (n->braced && lift > 0 && lift <= counterFor(n)) {
            n->hit = true;
            ++n->passed;
            g->sound = BELL;
        } else
            g->sound = DOWNSTROKE;
    }
    if (n->flame == 0 && !n->hurt)
        fail(g, LIGHT_OUT);
    else if (lift >= counterFor(n) + 36) {
        if (n->passed == nightMoves(n)) {
            handOff(g);
            return;
        }
        // If the strike missed, there is time to reposition before
        // Snaplock repeats that pass. The other catches stay undone.
        if (n->hit)
            ++n->move;
        n->hit = n->braced = false;
        n->age = 0;
        g->sound = WHIRL;
    }
}

static void begin(Game *g) {
    NightRun *n = &g->winds.night;
    n->span = n->lamp = 0;
    if (n->relay) {
        for (int i = 0; i < MAIL_LAMPS; ++i)
            n->hood[i] = 1;
        phase(n, NIGHT_RELAY);
        g->sound = WOOD_LOW;
    } else
        retryFromLight(g);
}
static void plan(Game *g, unsigned hit) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    if (hit & B) {
        backToPost(g);
        return;
    }
    if (hit & A) {
        begin(g);
        return;
    }
    if (hit & X && mailCount(&g->p)) {
        n->seen = mailCount(&g->p) - 1;
        phase(n, NIGHT_READ);
        g->sound = RUSTLE;
        return;
    }
    int pick = !!(hit & R) - !!(hit & L);
    if (pick) {
        do
            w->pick = (w->pick + pick + WIND_FLYERS) % WIND_FLYERS;
        while (w->pick == mailLegs[n->stop].dragon || !flyerAsks(&g->p, w->pick));
        g->sound = GUEST_CALL;
    }
    if (hit & (LEFT | RIGHT))
        n->relay = !n->relay, g->sound = UI;
    if (hit & Y)
        n->defend = !n->defend, g->sound = WHIRL;
}
static void signBook(Game *g) {
    NightRun *n = &g->winds.night;
    if (!(g->p.night & MAIL_WROTE) && mailCount(&g->p) == MAIL_STOPS) {
        g->p.night |= MAIL_WROTE | (n->found ? MAIL_FOUND : 0);
        gainExperience(&g->p, 180);
        g->save = 1;
        g->sound = TRUE_NOTE;
    }
    phase(n, NIGHT_MORNING);
}
static void byTheBook(Game *g, unsigned hit) {
    NightRun *n = &g->winds.night;
    if (hit & B) {
        backToPost(g);
        return;
    }
    if (n->stage == NIGHT_LOG) {
        if (hit & LEFT && n->page)
            --n->page, n->age = 0, g->sound = RUSTLE;
        else if (hit & (A|RIGHT)) {
            g->sound = RUSTLE;
            n->age = 0;
            if (++n->page >= 4)
                phase(n, g->p.night & MAIL_WROTE ? NIGHT_MORNING : NIGHT_SIGN);
        }
    } else if (n->stage == NIGHT_SIGN) {
        if (hit & (LEFT|RIGHT))
            n->found = !n->found, g->sound = UI;
        else if (hit & A)
            signBook(g);
    } else if (hit & A) {
        backToPost(g);
        note(g, "All the Post Delivered   /   A light in every window");
    }
}
void nightInput(Game *g, Cmd c) {
    WindTrip *w = &g->winds;
    NightRun *n = &w->night;
    unsigned hit = c.hit;
    if (hit & START) {
        backToPost(g);
        return;
    }
    if (hit & (SELECT|WONDER)) {
        n->help = !n->help;
        g->sound = UI;
        return;
    }
    if (n->help) {
        if (hit & (A|B))
            n->help = false;
        return;
    }
    if (n->age < 36000)
        ++n->age;
    n->message -= n->message > 0;
    switch (n->stage) {
    case NIGHT_PLAN: plan(g,hit); break;
    case NIGHT_FLY:
        if (hit & L)
            prepare(g,n->stop);
        else
            fly(g,c);
        break;
    case NIGHT_RELAY:
    case NIGHT_SIGNAL:
        if (hit & (X|L))
            prepare(g,n->stop);
        else
            relay(g,hit);
        break;
    case NIGHT_PERCH:
        // Settle the rider before the next dragon takes the bag.
        w->bank *= .88f;
        w->dive *= .88f;
        w->yaw *= .88f;
        if (!n->relay) {
            const WindSpot mark = nightMark(n->stop, MAIL_SPANS-1);
            // Approach the ledge slowly at first when a wing is low.
            // The last nine ticks take the weight on four feet.
            float f = clamp((float)n->age/41,0,1);
            w->z = mark.z + 14*f*(1+f-f*f);
            float step = 2.f/fmaxf(42-n->age,2);
            w->x += (mark.x - w->x) * step;
            w->y += (mark.y - 1.88f - w->y) * step;
            w->speed *= .934f;
            w->climb *= .79f;
            if (n->age == 41)
                g->sound = LAND;
        }
        if (n->age == 50) {
            if (n->defend)
                escort(g);
            else
                handOff(g);
        }
        break;
    case NIGHT_FIGHT:
        if (hit & L) {
            n->chain = 0;
            prepare(g,n->stop);
        } else
            fight(g,c);
        break;
    case NIGHT_RETRY:
        if (hit & (B|L))
            prepare(g,n->stop);
        else if (hit & A) {
            if (n->fault == LIGHT_OUT)
                escort(g);
            else
                retryFromLight(g);
        }
        break;
    case NIGHT_LETTER:
        if (hit & B)
            backToPost(g);
        else if (hit & LEFT && n->page)
            n->page = 0, g->sound = RUSTLE;
        else if (hit & (A|RIGHT)) {
            if (!n->page)
                n->page = 1, g->sound = RUSTLE;
            else if (n->stop + 1 < MAIL_STOPS)
                prepare(g,n->stop+1);
            else
                backToPost(g);
        }
        break;
    case NIGHT_READ: {
        int count = mailCount(&g->p);
        if (hit & B) {
            if (count == MAIL_STOPS && !(g->p.night & MAIL_WROTE))
                backToPost(g);
            else
                phase(n,NIGHT_PLAN);
        } else if (hit & A)
            n->page ^= 1, g->sound = RUSTLE;
        else if (hit & (LEFT | RIGHT)) {
            n->seen = (n->seen + (hit & RIGHT ? 1 : -1) + count) % count;
            n->page = 0;
            g->sound = RUSTLE;
        }
        break;
    }
    case NIGHT_LOG:
    case NIGHT_SIGN:
    case NIGHT_MORNING: byTheBook(g,hit); break;
    case NIGHT_OFF: break;
    }
}
