#include "palace_work.h"

bool palaceOpen(const Save *p) {
    return (p->audience & OATH_MADE) && firstEmber(p);
}

static int firstRoom(const Save *p) {
    int first = firstEmber(p);
    return first == LINEN_COAL ? 2 : first == BREAD_COAL;
}

int palaceFire(const Save *p, int room) {
    int state = (p->palace & FLUE_STATE) / FLUE_STEP;
    int next = state % 4, last = state / 4;
    int rel = (room + 3 - firstRoom(p)) % 3;
    return rel == 2 ? 1 + last : rel ? 1 + next : 4 - next - last;
}

bool validPalace(const Save *p) {
    unsigned k = p->palace;
    if (!k)
        return !inPalace(p->area);
    if ((k & ~PALACE_BITS) || !(k & INTO_COURT) || !palaceOpen(p))
        return false;
    if (!(k & DOWN_PLUMB) && ((k & PLUMMET) || p->area == PLUMB_CELLAR))
        return false;
    if (palaceFire(p, firstRoom(p)) < 1)
        return false;
    int low = palaceMethod(k, false), high = palaceMethod(k, true);
    if (low > BY_GLOVE || high > BY_GLOVE)
        return false;
    if (!(k & FIRST_GEAR) && (low || p->area == LOWER_GEAR))
        return false;
    if ((k & FIRST_GEAR) && (k & FLUE_STATE) != FIRES_EVEN)
        return false;
    if ((k & LAST_GEAR) && !low)
        return false;
    if (!(k & LAST_GEAR) && (high || p->area == UPPER_GEAR))
        return false;

    // The one unwon gear owns the score. A won gear has already
    // released those seven bits for the floor above it.
    unsigned score = (k & SCORE_STATE) / SCORE_STEP;
    if (score && (high || !(k & (low ? LAST_GEAR : FIRST_GEAR)) || score >= (low ? 125u : 64u)))
        return false;
    if ((k & SEEN_TABLE) && !high)
        return false;
    if (!(k & SEEN_TABLE) && ((k & FAMILY_FIRE) || p->area == WINTER_TABLE))
        return false;
    if ((k & FAMILY_FIRE) == FAMILY_FIRE)
        return false;
    return !(k & DAWN_PLATE) || (k & FAMILY_FIRE);
}

void markPalace(Game *g, unsigned change, unsigned value, int xp) {
    unsigned next = (g->p.palace & ~change) | value;
    if (next == g->p.palace)
        return;
    g->p.palace = next;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
}

void palaceShow(Game *g, int site, int mode) {
    g->palace = (Palace){.mode = mode, .site = site};
    g->notice = 0;
    g->page = PALACE_PAGE;
    g->sound = RUSTLE;
}

void palaceLeave(Game *g) {
    g->page = PLAY;
    g->sound = UI;
}

static void land(Game *g, int area, float x, float z, unsigned flag, const char *text) {
    markPalace(g, 0, flag, 0);
    enter(g, area, x, z);
    if (z > 0)
        g->face = g->p.yaw = PI;
    note(g, text);
}

const char *palaceVisit(Game *g, int i) {
    Save *p = &g->p;
    unsigned k = p->palace;
    if (i < WEST_FLUE || i > BREAD_STOOL || sites[i].area != p->area || !palaceOpen(p))
        return NULL;
    switch (i) {
    case WEST_FLUE:
    case BRASS_CRADLE:
        land(g, WINTER_COURT, i == WEST_FLUE ? -2.87f : 2.87f, -10.21f, INTO_COURT,
             k ? "The Inverted Court" : "At the brass ring   /   A to look up");
        if (!k)
            leadQuest(g, Q_WINTER);
        break;
    case FLUE_OUT:
        land(g, FIRST_FURNACE, -5.183f, 6.719f, 0, "The First Furnace");
        break;
    case CRADLE_OUT:
        land(g, RELAY_ROOM, 4.64f, 3.32f, 0, "The relay room");
        break;
    case GLASS_RING:
        palaceShow(g, i, UNDER_GLASS);
        break;
    case LOFT_PIPE:
    case BREAD_PIPE:
    case LINEN_PIPE:
        if ((k & FLUE_STATE) == FIRES_EVEN)
            return "Two fires in each room. Nothing to spare. The stair is down beyond the bakery.";
        palaceShow(g, i, MOVE_FIRE);
        break;
    case PLUMB_CHAIN:
        land(g, PLUMB_CELLAR, 0, -4.36f, DOWN_PLUMB, "The first engineer's vault");
        break;
    case BACK_CHAIN:
        land(g, WINTER_COURT, 8.18f, -8.2f, 0, "The Inverted Court");
        break;
    case HANG_WEIGHT:
        if ((k & PLUMMET) && (p->watchfire & LOWER_STAMP)) {
            palaceShow(g,i,BELL_FOUNDRY);
            break;
        }
        if (k & PLUMMET)
            return "The empty hook turns gently. The plummet hangs on my belt. At each regulator "
                   "it will point to the next bell or warn me where the glove will strike.";
        palaceShow(g, i, TAKE_PLUMB);
        break;
    case COURT_RISE:
        if ((k & FLUE_STATE) != FIRES_EVEN)
            return "Look at the three tall pipes. Stand by one with three or four fires. Send "
                   "one to a room with only one. Two in each will lower the stair.";
        land(g, LOWER_GEAR, 0, -7.86f, FIRST_GEAR,
             practiceOpen(p) ? "Practice   /   Sled left   /   Armor right"
             : palaceMethod(k, false) ? "The lower regulator"
                                    : "Crews on the left   /   Red rail on the right");
        break;
    case LOWER_OUT:
        land(g, WINTER_COURT, 0, 10.86f, 0, "The Inverted Court");
        break;
    case LOWER_CREW:
    case LOWER_RAIL:
    case UPPER_CREW:
    case UPPER_RAIL: {
        bool high = p->area == UPPER_GEAR;
        int route = palaceMethod(k, high);
        if (route && practiceOpen(p)) {
            if (high && !(p->watchfire & LOWER_STAMP))
                return "Up here we work in the dark. Take the stair down one floor. Try either "
                       "the little sled or the empty armor there first.";
            if (!p->watchfire && !p->whiteTrip)
                leadQuest(g, Q_WATCHFIRE);
            if (i == LOWER_CREW || i == UPPER_CREW)
                startRescue(g,i);
            else
                palaceShow(g,i,SIGNED_RAIL);
            break;
        }
        if (route)
            return route == BY_CREWS
                       ? "The crews have the beat. You can feel it in the floor. The stair is open."
                       : "The Queen's glove lies open, palm up. A wren has taken a little wool "
                         "from the lining. The stair is open.";
        palaceShow(g, i, i == LOWER_CREW || i == UPPER_CREW ? CREW_TABLE : SIGNED_RAIL);
        break;
    }
    case LOWER_RISE:
        if (!palaceMethod(k, false))
            return "The gear is stuck. Work with the crews at the blue bench. Or try to defend "
                   "the valves at the red rail.";
        land(g, UPPER_GEAR, 0, -7.86f, LAST_GEAR,
             p->watchfire & LOWER_STAMP ? "The last watch   /   Sled left   /   Armor right"
             : palaceMethod(k, true) ? "The upper regulator"
                                   : "A longer turn   /   Choose either side");
        break;
    case UPPER_OUT:
        land(g, LOWER_GEAR, 0, 7.86f, 0, "The lower regulator");
        break;
    case UPPER_RISE:
        if (!palaceMethod(k, true))
            return "This gear has a fifth tooth. Work with the crews by the blue bench. Or take "
                   "your turn at the red rail.";
        land(g, WINTER_TABLE, 0, -10.86f, SEEN_TABLE,
             k & SEEN_TABLE ? "The speaking table" : "The lift on the left drops to the court");
        break;
    case RING_DESCENT:
        land(g, UPPER_GEAR, 0, 7.86f, 0, "The upper regulator");
        break;
    case PALACE_LIFT:
        if (!(k & SEEN_TABLE))
            return "The other end of the cable is still wound round the speaking table. I'll have "
                   "to reach it by the stairs first.";
        land(g, WINTER_TABLE, -8.18f, -8.2f, 0, "The speaking table");
        break;
    case PALACE_DOWN:
        land(g, WINTER_COURT, -8.18f, -8.2f, 0, "Down the chimney to the works");
        g->face = p->yaw = PI - .36f;
        break;
    case SPEAKING_TABLE:
        palaceShow(g, i, k & FAMILY_FIRE ? CARRY_KEYS : LAST_ORDER);
        break;
    case BREAD_STOOL:
        if (k & FAMILY_FIRE)
            palaceShow(g, i, k & DAWN_PLATE ? DAY_SERVICE : FIRST_SEAT);
        break;
    }
    return NULL;
}

static void byThePipe(Game *g, unsigned h) {
    Palace *w = &g->palace;
    const Save *p = &g->p;
    unsigned k = p->palace;
    if (h & B) {
        palaceLeave(g);
        return;
    }
    if (h & Y) {
        w->advice = !w->advice;
        g->sound = UI;
        return;
    }
    if (w->mode == UNDER_GLASS) {
        if (h & A)
            palaceLeave(g);
        return;
    }
    int step = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (step) {
        int n = w->mode == TAKE_PLUMB ? 3 : 2;
        w->row = (w->row + step + n) % n;
        w->result = 0;
        g->sound = WOOD_HIGH;
        return;
    }
    if (w->mode == TAKE_PLUMB) {
        if (!(h & A))
            return;
        if (w->row != firstRoom(p)) {
            w->result = 1;
            g->sound = WOOD_LOW;
            return;
        }
        markPalace(g, 0, PLUMMET, 0);
        palaceLeave(g);
        note(g, "Plummet   /   Early warning at both gears");
        g->sound = TRUE_NOTE;
        return;
    }
    if ((k & FLUE_STATE) == FIRES_EVEN)
        return;
    if (h & L) {
        markPalace(g, FLUE_STATE, 0, 0);
        w->result = 0;
        g->sound = WOOD_LOW;
        return;
    }
    if (!(h & A))
        return;
    int from = w->site - LOFT_PIPE;
    if (palaceFire(p, from) <= 1) {
        w->result = 1;
        g->sound = WOOD_LOW;
        return;
    }
    int to = (from + w->row + 1) % 3;
    int next = (firstRoom(p) + 1) % 3, last = (next + 1) % 3;
    int b = palaceFire(p, next) - 1 + (to == next) - (from == next);
    int c = palaceFire(p, last) - 1 + (to == last) - (from == last);
    unsigned state = (unsigned)(b + 4 * c) * FLUE_STEP;
    markPalace(g, FLUE_STATE, state, 0);
    w->emberTicks = 59;
    palaceLeave(g);
    if (state == FIRES_EVEN) {
        note(g, "Two each   /   Stair beyond the bakery");
        g->sound = TRUE_NOTE;
    } else {
        note(g, to == 0   ? "One fire to the rope loft"
                : to == 1 ? "One fire to the bakery"
                          : "One fire to the linen room");
        g->sound = CHIME;
    }
}

void palaceInput(Game *g, Cmd c) {
    Palace *w = &g->palace;
    if (w->age < 180)
        w->age++;
    if ((w->mode == WHITE_RULES || w->mode == SIGNED_RAIL) && practiceOpen(&g->p) &&
        !w->advice && (c.hit & X) && !(c.hit & B)) {
        w->row = w->mode;
        w->mode = WATCH_MARKS;
        g->sound = RUSTLE;
        return;
    }
    if (w->mode <= TAKE_PLUMB)
        byThePipe(g, c.hit);
    else if (w->mode == CREW_TABLE || w->mode == CREW_RESULT)
        workTheLine(g, c.hit);
    else if (w->mode >= SIGNED_RAIL && w->mode <= GLOVE_LOST)
        royalGuard(g, c);
    else if (w->mode == GEAR_TURNS) {
        if (c.hit & (A | B))
            palaceLeave(g);
    } else if (w->mode >= WHITE_RULES)
        practiceInput(g, c.hit);
    else
        lastFire(g, c.hit);
}
