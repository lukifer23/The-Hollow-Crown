#include "game.h"

// One physical set of six goods feeds both baskets. A load can always
// be called back from its empty stall. Lowering is final and opens the way.
int panTotal(unsigned mask) {
    int total = 0;
    for (int i = 0; i < 6; i++)
        if (mask & (1u << i))
            total += i + 1;
    return total;
}
bool correctLoad(unsigned w, int side) {
    unsigned goods = panGoods(w, side);
    return __builtin_popcount(goods) == panHooks(side) && panTotal(goods) == panNeed(side);
}

bool validAmber(const Save *p) {
    unsigned w = p->amber;
    if (w & ~AMBER_BITS)
        return false;
    if (p->tracked == Q_AMBER && !w && !hasLead(p, Q_AMBER))
        return false;
    if (!(w & SAW_FAIR))
        return p->area != UNDERFAIR && !(w & ~(MET_HOBB | HUB_MARK | SAW_CHALK | BOOT_MARK));
    unsigned west = panGoods(w, 0), east = panGoods(w, 1);
    if ((west & east) || __builtin_popcount(west) > panHooks(0) ||
        __builtin_popcount(east) > panHooks(1))
        return false;
    if (!!(w & FAIR_SPAN) != (correctLoad(w, 0) && correctLoad(w, 1)))
        return false;
    if (!(w & FAIR_SPAN) && ((w & READ_RULE) || (p->area == UNDERFAIR && p->z > -3.55f)))
        return false;
    // No rescue credit for a distant sighting. Every following event
    // requires its immediate predecessor, independent of the clues taken.
    unsigned chain = (w >> 6) & 63;
    if (chain & (chain + 1))
        return false;
    if ((w & LED_ACROSS) && !(w & IN_YARD) && p->area != UNDERFAIR)
        return false;
    return !(w & AMBER_RETURN) || (w & MET_HOBB);
}

const char *amberPrompt(const Game *g, int id) {
    unsigned w = g->p.amber;
    int carrying = g->caravan.carrying;
    if (id >= FREIGHT_1 && id <= FREIGHT_6) {
        if (carrying == goodAt(id))
            return "Return load";
        static const char *again[] = {"Call back 1", "Call back 2", "Call back 3",
                                      "Call back 4", "Call back 5", "Call back 6"};
        if (!goodsHere(w, goodAt(id)))
            return again[id - FREIGHT_1];
    }
    if (id == SHORT_PAN)
        return carrying ? "Load west basket" : "West   /   Lift back";
    if (id == LONG_PAN)
        return carrying ? "Load east basket" : "East   /   Lift back";
    if (id == AMBER_WAGON && (w & AMBER_RETURN))
        return g->p.till >= DAY_TICKS ? "Collect at the wagon" : "Trade with Iris";
    return sites[id].name;
}

void handleFreight(Game *g, int id) {
    Caravan *f = &g->caravan;
    unsigned *w = &g->p.amber;
    if (*w & FAIR_SPAN)
        return;
    if (id <= FREIGHT_6) {
        int n = goodAt(id);
        if (!goodsHere(*w, n)) {
            *w &= ~((1u << (WEST_LOAD + n - 1)) | (1u << (EAST_LOAD + n - 1)));
            g->save = 1;
        }
        f->carrying = f->carrying == n ? 0 : n;
        g->sound = f->carrying ? TONE_MIDDLE : FOOT;
        g->notice = 0;
        return;
    }
    int side = id == LONG_PAN;
    int shift = side ? EAST_LOAD : WEST_LOAD;
    unsigned on = panGoods(*w, side);
    if (!f->carrying) {
        if (!on) {
            note(g, side ? "Bring three goods that weigh ten" : "Bring two goods that weigh seven");
            return;
        }
        f->carrying = __builtin_ctz(on) + 1;
        *w &= ~(1u << (shift + f->carrying - 1));
        g->sound = TONE_MIDDLE;
    } else {
        if (__builtin_popcount(on) >= panHooks(side)) {
            note(g, "Basket full. Press B, then A to lift one out.");
            return;
        }
        *w |= 1u << (shift + f->carrying - 1);
        f->carrying = 0;
        g->sound = correctLoad(*w, side) ? TRUE_NOTE : WEIGHT;
    }
    g->notice = 0;
    g->save = 1;
    if (correctLoad(*w, 0) && correctLoad(*w, 1)) {
        *w |= FAIR_SPAN;
        f->lowering = SPAN_TICKS;
        g->sound = BELL_DROP;
        note(g, "Both locks rise. The bridge is coming down!");
        train(g, CRAFT, 5);
    }
}

void settleFair(Game *g) {
    g->caravan = (Caravan){.at = {sites[PENNY].x, sites[PENNY].z}, .bearing = PI};
    if (g->p.amber & LED_ACROSS)
        g->caravan.at = (Point){-.782f, -5.24f};
}

// Penny keeps to a strip of dry boards so a dart to a side stall never
// leaves her caught behind a post. Stop and wait if the lantern gets away.
static void tendPenny(Game *g) {
    Save *p = &g->p;
    Caravan *f = &g->caravan;
    Point a = f->at;
    float d = dist(p->x - a.x, p->z - a.z);
    // Resume a step closer than the stopping distance so waiting at
    // the edge of the lamplight won't keep ringing the alarm.
    bool far = d > (f->waiting ? 5.52f : 6.83f);
    if (far && !f->waiting) {
        note(g, "Penny has stopped. Walk back to her lamp.");
        g->sound = TONE_LOW;
    } else if (!far && f->waiting) {
        note(g, "Penny can see your lamp again.");
        g->sound = TONE_HIGH;
    }
    f->waiting = far;
    float x = clamp(p->x, -.58f, .58f), z = fmaxf(p->z, -7.64f);
    if (a.z > 5.f) {
        x = clamp(p->x, -4.23f, 3.95f);
        if (z < 5.25f) {
            x = -.782f;
            z = 5.25f;
        }
    }
    if (a.z <= 5.32f)
        x = -.782f;
    if (a.z <= 5.32f && p->z < 5.25f)
        z = fmaxf(p->z, -7.64f);
    float dx = x - a.x, dz = z - a.z;
    float gap = dist(dx, dz);
    bool go = !far && gap > .06f && (d > 1.42f || (a.z > 5.32f && p->z < 5.25f));
    float angle = atan2f(go ? dx : p->x - a.x, go ? dz : p->z - a.z);
    float turn = remainderf(angle - f->bearing, 2 * PI);
    f->bearing = remainderf(f->bearing + clamp(turn, -.135f, .135f), 2 * PI);
    f->speed += clamp((go && fabsf(turn) < .85f ? 3.86f : 0) - f->speed, -.32f, .23f);
    if (go && fabsf(turn) < .9f) {
        float step = fminf(f->speed * DT, gap);
        a.x += dx * (step / gap);
        a.z += dz * (step / gap);
        f->step = remainderf(f->step + step * 6.37f, 2 * PI);
        f->at = a;
    }
    f->moving = go;
    if (a.z < -5.2f) {
        f->speed = 0;
        p->amber |= LED_ACROSS;
        g->save = 1;
        g->sound = GUEST_CALL;
        note(g, "Penny is safe. Take either stair to the road.");
    }
}

void fairStep(Game *g, Cmd *c) {
    Caravan *f = &g->caravan;
    if (f->lowering)
        --f->lowering;
    if ((g->p.amber & (COAXED | LED_ACROSS)) == COAXED)
        tendPenny(g);
    if (f->carrying) {
        if (c->hit & B) {
            f->carrying = 0;
            g->sound = RUSTLE;
            note(g, "Back on its stall");
        }
        c->hit &= ~(B | X | R | SHOT | L);
        c->held &= ~(B | X | R | SHOT | L);
    }
}
