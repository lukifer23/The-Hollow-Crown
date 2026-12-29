#include "roadtime.h"

bool turnOpen(const Save *p) {
    return p->roadLamps & NIGHT_RUN;
}

bool validTurn(const Save *p) {
    unsigned k = p->turn;
    if (p->tracked == Q_TURN && (!turnOpen(p) || (!k && !hasLead(p, Q_TURN))))
        return false;
    if (!k)
        return p->area != HARES_TURN;
    if (!turnOpen(p) || (k & ~TURN_BITS) || !(k & TURN_HERE) ||
        (k & TURN_WITNESS) == TURN_WITNESS || (k & PUBLIC_WAY) == PUBLIC_WAY)
        return false;
    if ((k & (SAW_GLASS | WOUND_HARES)) && !(k & TURN_WITNESS))
        return false;
    if (((k & SET_GLASS) && !(k & SAW_GLASS)) || ((k & STOPPED_HARES) && !(k & WOUND_HARES)))
        return false;
    if (!turnSurveyed(k) && (k & PAIR_PRINT))
        return false;
    if (((k & GOOSE_PRINT) && !(k & TRIED_WEST)) || ((k & POST_BELL_PRINT) && !(k & TRIED_EAST)))
        return false;
    return !(k & PUBLIC_WAY) || turnSigned(k);
}

const char *turnHelper(const Save *p) {
    return p->turn & WITH_OLWEN ? "Olwen" : "Corin";
}

bool turnStops(const Save *p, int site) {
    return turnOpen(p) && (site != TURN_BARROW || (p->turn & PUBLIC_WAY));
}

static const Task toward[] = {
    {0, TURN_WAYSIDE, "Post east of the bowls"},
    {0, TURN_RIVERSIDE, "Post west of the bridge"}
};
const Task *postRoadBack(const Save *p) {
    return roadTo(HARES_TURN, p->turn & TURN_EAST ? BELLWATER : FIELD);
}
const Chapter *turnChapter(const Save *p) {
    static const Chapter sheet[] = {
        {1, {0, TURN_WAYSIDE, "Find the old post road"},
         "Rufus found a map in the lining of his coat. It shows a road the mail no longer takes.",
         "By the three bowls south of Brindlewick, walk east to the post with a hare. Press A."},
        {1, {0, TURN_RIVERSIDE, "Find the old post road"},
         "Rufus found a map in the lining of his coat. It shows a road the mail no longer takes.",
         "In Bellwater, go west across the bridge. Press A at the post with a hare on it."}
    };
    static const Chapter witness = {1, {0, TURN_TABLE, "Choose a witness"},
        "A road is only as long as the person who measures it says it is. The post requires a witness.",
        "Go to the table south of the path. Press A. Either worker can walk with you."};
    static const Chapter sight = {1, {0, TURN_GLASS, "Line up the skyline"},
        "Match the three mirrors to the hills. Or try the two sentinels at the challenge bell.",
        "Use the mirrors west of the table. Y gives a turn to try. The bell east of the table offers combat."};
    static const Chapter duel = {1, {0, TURN_CHALLENGE, "Lights north of the bell"},
        "The sentinels are awake. You can still leave them and set the mirrors instead.",
        "North of gold, stand on a light and hold L1. Strike the other hare after its lunge. Go south to leave."};
    static const Chapter stamp[] = {
        {1, {0, TURN_GOOSE, "Walk west to the goose"},
         "A line of light runs under the goose. Walk it with your witness to mark the map.",
         "Stay south of gold. At the west end of the road, press A by the stone under the goose."},
        {1, {0, TURN_BELL, "Walk east to the bell"},
         "A line of light runs to the hanging bell. Make a print of the road beneath it.",
         "Stay south of gold. At the east end of the road, press A by the stone under the bell."}
    };
    static const Chapter decide = {1, {0, TURN_TABLE, "Take the map to the table"},
        "Two prints fit the map. Only one road fits between them. Who should keep it?",
        "Read both offers at the table south of the path. You can come back to decide."};
    static const Chapter done[] = {
        {0, {0, -1, "The mail coach"},
         "The public coach has the road. Both gates are open. Olwen still puts a blanket in the box.",
         "At either post, ride by day or walk at any hour. Try the glass cart inside."},
        {0, {0, -1, "The covered walk"},
         "The neighbors keep a roof over the road. Both gates are open. Corin brings the supper pot.",
         "You can walk at any hour. Bring trout to the pot near the table at Hares' Turn."}
    };
    unsigned k = p->turn;
    if (k & PUBLIC_WAY)
        return done + !!(k & DRY_WALK);
    if (!(k & TURN_HERE))
        return sheet + (p->area == BELLWATER);
    if (!(k & TURN_WITNESS))
        return &witness;
    if (!turnSurveyed(k))
        return k & WOUND_HARES ? &duel : &sight;
    if (turnSigned(k))
        return &decide;
    return stamp + ((k & PAIR_PRINT) ? !!(k & GOOSE_PRINT) : !!(k & TURN_EAST));
}

const Task *turnTask(const Save *p, int quest) {
    if (quest != Q_TURN || !turnOpen(p) || (p->turn & PUBLIC_WAY))
        return NULL;
    if (p->area == HARES_TURN)
        return &turnChapter(p)->task;
    if (p->area == FIELD || p->area == BELLWATER)
        return toward + (p->area == BELLWATER);
    return roadTo(p->area, HARES_TURN);
}

const char *turnHint(const Save *p, int quest) {
    if (quest != Q_TURN || !turnOpen(p))
        return NULL;
    if ((p->turn & PUBLIC_WAY) || p->area == HARES_TURN || !(p->turn & TURN_HERE))
        return turnChapter(p)->hint;
    return p->area == BELLWATER
        ? "Go west across the bridge. At the hare post, press A to return to Hares' Turn."
        : "Find the three bowls south of Brindlewick. Press A at the post just east of them.";
}

const char *turnAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (p->tracked != Q_TURN || !turnOpen(p))
        return NULL;
    if (site == THREE_BOWLS && !dinahVisiting(p))
        return p->turn & PUBLIC_WAY ? lightAtTable(p)
                    : "Avis points east. 'See the hare on a post? Rufus used to measure his height against it.'";
    return NULL;
}

// West vane points left. The highest peak is on the right. The
// clapper hangs in the middle. Each crank also pulls the next strap.
int trueSky(int which) {
    static const int slot[GLASSES] = {0, 2, 1};
    return slot[which];
}

void turnDisk(Haul *w, int which, int step) {
    int next = (which + 1) % GLASSES;
    w->turn[which] = (w->turn[which] + step + TURN_STEPS) % TURN_STEPS;
    w->turn[next] = (w->turn[next] + step + TURN_STEPS) % TURN_STEPS;
}

// If a+b, b+c, c+a are known then 2b = (a+b)+(b+c)-(c+a).
// With three settings, doubling twice gets us back where we started.
// Return the shortest single step on this crank, even after a mistake.
int turnMoves(const Haul *w, int which) {
    int next = (which + 1) % GLASSES, last = (which + 2) % GLASSES;
    int twice = trueSky(which) - w->turn[which] + trueSky(next) - w->turn[next] -
                trueSky(last) + w->turn[last];
    int steps = (twice * 2 + 15) % 3;
    return steps == 2 ? -1 : steps;
}

static void surveyPage(Game *g, int mode) {
    g->haul = (Haul){.mode = mode};
    g->page = HAUL_PAGE;
    g->notice = 0;
    g->sound = UI;
}

static void stepOutside(Game *g, int east) {
    const Site *s = &sites[east ? TURN_RIVERSIDE : TURN_WAYSIDE];
    dismount(g);
    enter(g, s->area, s->x + (east ? 1.6f : -1.6f), s->z);
    g->p.yaw = g->face = east ? -.5f * PI : .5f * PI;
    g->pitch = .08f;
}

// The post takes the far lane. Rebuild the current trip on entry.
// A driver already on the road can finish at dusk. Slow for people
// in the way instead of forcing them aside or blocking either gate.
static void passing(Game *g, bool place) {
    const Save *p = &g->p;
    StreetTraffic *m = &g->traffic;
    if (!(p->turn & PUBLIC_WAY)) {
        *m = (StreetTraffic){0};
        return;
    }
    bool coach = p->turn & MAIL_COACH;
    int span = coach ? MAIL_PASS : WALK_PASS;
    int tick = place ? p->clock % (2 * MAIL_CYCLE) : (m->tick + 1) % (2 * MAIL_CYCLE);
    int since = tick % MAIL_CYCLE;
    // Never pop into the middle of a daylight run when the sun rises.
    if (since > span || (!place && !m->here && since) ||
        (coach && roadNight(localMinute(p)) && (place || !m->here))) {
        *m = (StreetTraffic){.tick = tick};
        return;
    }
    float x = (tick < MAIL_CYCLE ? 1 : -1) * (39.f * since / span - 19.5f);
    float z = TURN_ROAD_Z - 2.57f * clamp((16.8f - fabsf(x)) * .235f, 0, 1);
    if (place || !m->here || fabsf(p->x - x) > (coach ? 2.14f : .89f) ||
        fabsf(p->z - z) > (coach ? 1.38f : .78f) ||
        dist(m->x - p->x, m->z - p->z) <= dist(x - p->x, z - p->z))
        *m = (StreetTraffic){tick, x, z, true};
}

// The witnesses can both get to their end of the table without
// passing through it. On a survey one carries the other end of
// the map along the clear verge. The map stays south of the fight.
void walkTheLine(Game *g, bool place) {
    passing(g, place);
    const Save *p = &g->p;
    unsigned k = p->turn;
    for (int i = 0; i < 2; ++i) {
        MapWalker *w = g->surveyors + i;
        bool tend = k & (i ? DRY_WALK : MAIL_COACH);
        bool along = !(k & PUBLIC_WAY) && (k & (i ? WITH_CORIN : WITH_OLWEN)) &&
                     p->z < HARE_LINE && p->z > -10.02f;
        float x = tend ? 4.39f : i ? 2.12f : -2.12f;
        float z = -11.5f;
        if (along) {
            // Leave the desk along its short edge. Follow continuously
            // on the verge, even as the traveler crosses the centre.
            x = !place && w->z < -9.85f ? x : clamp(p->x * .83f, -10.1f, 10.1f);
            z = -7.51f;
        } else if (!place && fabsf(x - w->x) > .3f && w->z > -10.f) {
            z = -9.64f;
        }
        if (place) {
            *w = (MapWalker){.x = x, .z = z};
        } else {
            float dx = x - w->x, dz = z - w->z, d = dist(dx, dz);
            float step = fminf(d, DT * (d > 3 ? 5.9f : 3.45f));
            if (d > .05f) {
                w->x += dx * step / d;
                w->z += dz * step / d;
            }
            w->pace += ((d > .05f ? step / DT : 0) - w->pace) * .31f;
            w->distance = fmodf(w->distance + (d > .05f ? step : 0), 480);
        }
        float dx = x - w->x, dz = z - w->z;
        float face = dist(dx, dz) > .12f ? atan2f(dx, dz) :
                     dist(p->x - w->x, p->z - w->z) < 5 ? atan2f(p->x - w->x, p->z - w->z) : 0;
        w->yaw = place ? face : remainderf(w->yaw + clamp(remainderf(face - w->yaw, 2 * PI), -.21f, .21f), 2 * PI);
    }
}

static const char *takePrint(Game *g, bool east) {
    Save *p = &g->p;
    unsigned k = p->turn;
    unsigned tried = east ? TRIED_EAST : TRIED_WEST, print = east ? POST_BELL_PRINT : GOOSE_PRINT;
    if (k & print) {
        if (k & PUBLIC_WAY)
            return east ? "A round dent in the stone. A perfect fit for the end of a walking stick."
                        : "Below the names of the surveyors, one large webbed foot.";
        return turnSigned(k) ? "Two prints. Take the map to the table to the south." :
               east ? "The bell is on the map. Walk west to the goose." :
                      "The goose is on the map. Walk east to the bell.";
    }
    p->turn |= tried;
    g->save |= !(k & tried);
    if (!(k & TURN_WITNESS))
        return east ? "The clapper hangs in the middle. A copper plate reads 'Two people to a map.' Try the table to the south."
                    : "The goose looks left. Something is written under her feet. Ask at the table to the south.";
    if (!turnSurveyed(k))
        return east ? "The clapper hangs in the middle. Set the mirrors by the table to read the stone."
                    : "The goose looks left. The right peak is tallest. Set the mirrors by the table.";
    const MapWalker *w = g->surveyors + !!(k & WITH_CORIN);
    if (fabsf(w->x - (east ? TURN_FOOT_X : -TURN_FOOT_X)) > 4.5f)
        return k & WITH_OLWEN ? "Olwen is coming with the paper. Press A again when she gets here."
                              : "Corin is coming with the paper. Press A again when he gets here.";
    p->turn |= print;
    g->save = 1;
    g->sound = CHIME;
    if (turnSigned(p->turn))
        return k & WITH_OLWEN ?
            "Olwen lifts the paper. 'There. A road goes to a door, not a town.' Two prints. Back to the table." :
            "Corin wipes his hands. 'I used to think the last mile was mine. Look at all those doors.' Back to the table.";
    if (east)
        return k & WITH_OLWEN ?
            "The bell prints a row of tiny doors. 'I knew those families by the way they knocked.' Walk west to the goose." :
            "Corin finds a roof in the print. 'My first stop. The dog always signed for the post.' Walk west to the goose.";
    return k & WITH_OLWEN ?
        "One print. Olwen counts seven chimneys. 'Six on the old map. We must have missed one.' Walk east to the bell." :
        "Corin runs a thumb over the print. 'A chimney and a chimney and a chimney. This was a STREET.' Walk east to the bell.";
}

const char *turnVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->turn;
    if (site < TURN_WAYSIDE || site > TURN_BARROW || !turnStops(p, site) || p->area != sites[site].area)
        return NULL;
    if (g->timed || runningCourse(p->riding))
        return "Finish the ride first. The old post road will wait.";
    switch (site) {
    case TURN_WAYSIDE:
    case TURN_RIVERSIDE:
        surveyPage(g, TURN_ENTRY);
        break;
    case TURN_HOME:
    case TURN_FALLS: {
        bool east = site == TURN_FALLS;
        if (!(k & PUBLIC_WAY) && east != !!(k & TURN_EAST))
            return east ? "The east gate stays shut until the survey is signed. The west gate is open."
                        : "The west gate stays shut until the survey is signed. The east gate is open.";
        stepOutside(g, east);
        break;
    }
    case TURN_TABLE:
        if (k & PUBLIC_WAY)
            surveyPage(g, TURN_OPEN);
        else if (turnSigned(k))
            surveyPage(g, TURN_OFFER);
        else if (!(k & TURN_WITNESS))
            surveyPage(g, TURN_HELP);
        else
            return turnChapter(p)->hint;
        break;
    case TURN_GOOSE:
    case TURN_BELL:
        return takePrint(g, site == TURN_BELL);
    case TURN_GLASS:
        if (!(k & TURN_WITNESS))
            return "The map takes four hands. Pick a witness at the table to the south.";
        if (k & SET_GLASS)
            return "The goose looks left. The highest peak is on the right. The bell hangs still.";
        p->turn |= SAW_GLASS;
        g->save |= !(k & SAW_GLASS);
        surveyPage(g, TURN_DISKS);
        break;
    case TURN_CHALLENGE:
        if (k & STOPPED_HARES)
            return "The two brass hares have put their feet up. Each on the other's stool.";
        if (!(k & TURN_WITNESS))
            return "An optional fight for two surveyors. Find a witness at the table to the south.";
        surveyPage(g, TURN_FIGHT);
        break;
    case TURN_BARROW:
        surveyPage(g, TURN_FOOD);
        break;
    }
    return NULL;
}

static void postRoad(Game *g, bool coach) {
    Save *p = &g->p;
    bool east = p->area == BELLWATER;
    if (coach) {
        if (!(p->turn & MAIL_COACH))
            return;
        if (roadNight(localMinute(p)))
            passTime(p, ticksToMinute(p, 6 * 60));
        passTime(p, CARRIAGE_MINS * MINUTE_TICKS);
        stepOutside(g, !east);
        note(g, east ? "Brindlewick   /   Five minutes by coach" :
                       "Bellwater   /   Five minutes by coach");
        return;
    }
    p->turn = (p->turn & ~TURN_EAST) | TURN_HERE | (east ? TURN_EAST : 0);
    leadQuest(g, Q_TURN);
    dismount(g);
    enter(g, HARES_TURN, east ? 14.6f : -14.6f, TURN_ROAD_Z);
    windHares(g);
    p->yaw = g->face = east ? -.5f * PI : .5f * PI;
    g->pitch = .085f;
    if (!(p->turn & PUBLIC_WAY))
        note(g, turnSigned(p->turn) ? "Two prints   /   Return to the table" :
                !(p->turn & TURN_WITNESS) ? "Ask at the table south of the road" :
                turnChapter(p)->task.goal);
    else
        note(g, p->turn & MAIL_COACH ? "Glass today   /   At the handcart" :
                                        "Bring a trout to the supper pot");
}

static void atBarrow(Game *g) {
    Save next = g->p;
    bool coach = next.turn & MAIL_COACH;
    int cost = coach ? TURN_GLASS_COST : TURN_TROUT_COST;
    const char *trouble = NULL;
    if (!coach && !changeStock(&next, TROUT, -1))
        trouble = "Bring one river trout from a fishing spot.";
    else if (next.gold < cost)
        trouble = coach ? "You need eight coins." : "You need four coins.";
    else if (!changeStock(&next, coach ? SKY_GLASS : SUPPER, 1))
        trouble = coach ? "No room for more sky glass." : "No room for more trout suppers.";
    if (trouble) {
        note(g, trouble);
        g->sound = TONE_LOW;
        return;
    }
    next.gold -= cost;
    g->p = next;
    g->save = 1;
    g->sound = CHIME;
    note(g, coach ? "Sky glass   /   8 coins spent" : "Trout supper   /   4 coins spent");
}

static void surveyCranks(Game *g, unsigned h) {
    Haul *w = &g->haul;
    if (h & (UP | DOWN)) {
        w->row = (w->row + (h & UP ? GLASSES - 1 : 1)) % GLASSES;
        w->score = 0;
        g->sound = UI;
    } else if (h & (LEFT | RIGHT)) {
        turnDisk(w, w->row, h & LEFT ? -1 : 1);
        w->score = 0;
        g->sound = TONE_MIDDLE;
    } else if (h == Y || h == A) {
        for (int i = 0; i < GLASSES; ++i) {
            int step = turnMoves(w, i);
            if (step) {
                if (h == Y) {
                    w->row = i;
                    w->score = step < 0 ? 2 : 3;
                } else
                    w->score = 1;
                g->sound = TONE_LOW;
                return;
            }
        }
        if (h == Y) {
            w->score = 4;
            return;
        }
        g->page = PLAY;
        g->p.turn |= SET_GLASS;
        g->sound = CHIME;
        g->save = 1;
        note(g, turnSigned(g->p.turn) ? "The map fits the sky" : turnChapter(&g->p)->task.goal);
    }
}

void harePostInput(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    unsigned k = p->turn;
    if (!h)
        return;
    if (h & (B | SELECT | START)) {
        if (w->mode == TURN_SEAL && h == B)
            w->mode = TURN_OFFER;
        else
            g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (w->mode == TURN_DISKS) {
        surveyCranks(g, h);
        return;
    }
    if (h == X && (w->mode == TURN_ENTRY || w->mode == TURN_HELP) && !(k & PUBLIC_WAY)) {
        if (!k)
            copyLead(g, Q_TURN);
        if (k || hasLead(p, Q_TURN)) {
            trackQuest(g, Q_TURN);
            g->page = PLAY;
            note(g, "Following   /   The Long Way Home");
            g->save = 1;
            g->sound = CHIME;
        }
        return;
    }
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        if (w->mode == TURN_HELP || w->mode == TURN_OFFER ||
            (w->mode == TURN_ENTRY && (k & MAIL_COACH))) {
            w->row = !!(h & (RIGHT | DOWN));
            g->sound = UI;
        }
        return;
    }
    if (h != A)
        return;
    if (w->mode == TURN_OFFER) {
        w->mode = TURN_SEAL;
        g->sound = RUSTLE;
        return;
    }
    g->page = PLAY;
    g->sound = UI;
    switch (w->mode) {
    case TURN_ENTRY:
        postRoad(g, w->row);
        break;
    case TURN_HELP:
        p->turn |= w->row ? WITH_CORIN : WITH_OLWEN;
        leadQuest(g, Q_TURN);
        g->save = 1;
        note(g, w->row ? "Corin takes the map   /   Try the mirrors" :
                         "Olwen joins you   /   Try the mirrors");
        break;
    case TURN_FIGHT:
        if (!p->weapon) {
            note(g, turnSurveyed(k) ? "Ask Talla for a weapon in Brindlewick" : "Use the mirrors west of the table");
            break;
        }
        p->turn |= WOUND_HARES;
        windHares(g);
        g->save |= !(k & WOUND_HARES);
        g->sound = BELL;
        note(g, "North of gold   /   L1 on a light");
        break;
    case TURN_SEAL:
        if (turnSigned(k) && !(k & PUBLIC_WAY)) {
            p->turn |= w->row ? DRY_WALK : MAIL_COACH;
            int before = p->xp;
            gainExperience(p, 80);
            walkTheLine(g, true);
            surveyPage(g, TURN_OPEN);
            g->haul.xp = p->xp - before;
            g->haul.score = 1;
            g->save = 1;
            g->sound = CHIME;
        }
        break;
    case TURN_FOOD:
        if (k & PUBLIC_WAY)
            atBarrow(g);
        break;
    }
}
