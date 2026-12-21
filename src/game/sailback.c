#include "game.h"

bool sailKnown(const Save *p) {
    return p->sail || seenPlace(p, FIRST_HIDE);
}
bool validWind(const Save *p) {
    unsigned bits = p->sail;
    if ((bits & ~SKY_BITS) || (p->tracked == Q_WINGS && !hasLead(p, Q_WINGS) && !sailKnown(p)))
        return false;
    if (bits & WING_CALL)
        return bits == SKY_BITS;
    return !(bits & CUT_LOOSE) || bits == (HEARD_KID | FOUND_REEL | CUT_LOOSE);
}

const Chapter *herdChapter(const Save *p) {
    static const Chapter cry = {
        1,
        {0, GILT_KID, "Find the cry in the east"},
        "Someone on the cart road heard a kid crying among the birches and saw a huge shadow. "
        "Can I get close enough to see what frightened it?",
        "Take the east cart road past Gannet Farm. South of the Laurel Stair, look for a patch of "
        "gold. Follow the prints northwest to a little goat."};
    if (!sailKnown(p))
        return &cry;
    static const Chapter shed = {1,
                                 {0, GILT_KID, "Follow the tracks"},
                                 "A dragon has shed a skin bigger than a sail. The tracks lead "
                                 "downhill from the birches. Why do I hear a baby goat?",
                                 "Walk northwest from the golden skin under the Laurel Stair. "
                                 "Listen for a cry by the end of the three-toed tracks."};
    static const Chapter kid = {
        2,
        {0, GILT_KID, "Trace the kite line"},
        "Someone left a signal kite wound tight on a drum. A copper line pulls at the reel in "
        "little jerks. Something is still alive out there.",
        "Walk southeast along the copper rope from the drum. Find the little ibex at the far end. "
        "A to look at its foot."};
    static const Chapter reel = {3,
                                 {0, ROPE_DRUM, "Find the kite drum"},
                                 "An ibex kid has a snare round its ankle. A dragon keeps diving "
                                 "at the line. Pulling only makes the knot tighter.",
                                 "Follow the rope west and a little north. Press A at the drum. "
                                 "Take a loop of slack back to the kid to undo the knot."};
    static const Chapter carry = {
        4,
        {0, ROPE_DRUM, "Take a loop of slack"},
        "A sailback dragon guards the kid. I need to carry a loose loop all the way from the drum, "
        "even when the great wings beat down.",
        "A twice at the drum west of the kid. Head back along the rope. Hold L1 when the dragon "
        "dives, or gallop on Rowan. A by the kid."};
    static const Chapter visit = {5,
                                  {0, LOW_CALL, "Visit the low perch"},
                                  "The dragon tucked the kid into the hollow of its neck. It knew "
                                  "just where to sit! They went north to a nest of gold feathers.",
                                  "Walk northwest from the snare. Look for a ring of long golden "
                                  "quills below the Stair. Press A there to listen."};
    static const Chapter done = {
        0,
        {0, -1, "The sky road is open"},
        "The sailback tends a whole herd. It taught me the call it uses to bring the little ones "
        "up the pass. When I whistle it comes for me too.",
        "Whistle at either gold perch. Use X on the valley map and Up to mark one. Can Len whistle "
        "the same tune? Ask with R1."};
    if (p->sail & WING_CALL)
        return &done;
    if (p->sail & CUT_LOOSE)
        return &visit;
    if (p->sail & HEARD_KID)
        return p->sail & FOUND_REEL ? &carry : &reel;
    return p->sail & FOUND_REEL ? &kid : &shed;
}

const Task *herdTask(const Game *g) {
    static const Task loop = {0, GILT_KID, "A   Undo the snare"};
    return g->wind.carry ? &loop : &herdChapter(&g->p)->task;
}
const char *herdHint(const Game *g) {
    return g->wind.carry ? "Keep the rope in sight. Hold L1 through each gust. Press A at the kid. "
                           "The drum winds itself back if you leave or stop playing."
                         : herdChapter(&g->p)->hint;
}

const char *sailAction(const Game *g, int site) {
    if (site == GILT_KID)
        return g->wind.carry ? "Undo the snare" : "Look at the kid";
    if (site == ROPE_DRUM && (g->p.sail & HEARD_KID))
        return g->wind.carry ? "Wind it back" : "Take a loop";
    if (site >= LOW_CALL && (g->p.sail & WING_CALL))
        return site == HIGH_CALL ? "Call for a flight down" : "Call for a flight up";
    if (site == LOW_CALL && (g->p.sail & CUT_LOOSE))
        return "Listen to the shepherd";
    return sites[site].name;
}

static void learnWind(Game *g, int bit) {
    if (!(g->p.sail & bit)) {
        g->p.sail |= bit;
        g->wind.first = true;
        g->save = 1;
        g->sound = CHIME;
    }
}

static void rewindLine(Game *g, const char *msg) {
    g->wind.carry = false;
    g->sound = RUSTLE;
    note(g, msg);
}
void sailSite(Game *g, int id) {
    HighWind *w = &g->wind;
    g->inspected = id;
    g->sound = UI;
    w->first = false;
    if (id == GILT_KID && w->carry) {
        w->carry = false;
        learnWind(g, CUT_LOOSE);
        takeWing(g, SKY_RESCUE);
        return;
    }
    if (id == ROPE_DRUM && w->carry) {
        rewindLine(g, "Loop returned to the drum");
        return;
    }
    if (id == ROPE_DRUM)
        learnWind(g, FOUND_REEL);
    if (id == GILT_KID)
        learnWind(g, HEARD_KID);
    if (id == LOW_CALL && (g->p.sail & CUT_LOOSE) && !(g->p.sail & WING_CALL)) {
        learnWind(g, WING_CALL);
        gainExperience(&g->p, 40);
        train(g, EXPLORING, 25);
        g->sound = SAILBACK_CALL;
    }
    if (sailKnown(&g->p))
        leadQuest(g, Q_WINGS);
    g->page = WIND_TALE;
    w->tick = 0;
}
static void closeTale(Game *g) {
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
}
void windInput(Game *g, Cmd c) {
    if (g->page == SKY_LIFT) {
        flyPass(g, c);
        return;
    }
    g->wind.tick = (g->wind.tick + 1) % 36000;
    // Repeat the three-note call once in a smaller voice. No timing gate.
    if (g->wind.first && g->inspected == LOW_CALL && (g->p.sail & WING_CALL)) {
        int age = g->wind.tick;
        if (age == 28)
            g->sound = TONE_LOW;
        if (age == 58 || age == 75)
            g->sound = TONE_HIGH;
        if (age == 135)
            g->sound = TONE_MIDDLE;
        if (age == 162 || age == 179)
            g->sound = TONE_TOP;
    }
    int id = g->inspected;
    unsigned h = c.hit;
    if (!(h & (A | B | Y)))
        return;
    if ((h & Y) && !(h & B) && sailKnown(&g->p) && !completed(&g->p, Q_WINGS)) {
        trackQuest(g, Q_WINGS);
        note(g, questTitle(Q_WINGS));
        g->save = 1;
    }
    closeTale(g);
    g->sound = UI;
    if ((h & B) || !(h & A))
        return;
    if (id >= LOW_CALL && (g->p.sail & WING_CALL)) {
        takeWing(g, id == LOW_CALL ? SKY_UP : SKY_DOWN);
        return;
    }
    if (id == ROPE_DRUM && (g->p.sail & HEARD_KID)) {
        HighWind *w = &g->wind;
        w->carry = true;
        w->brace = w->pulse = w->race = 0;
        g->p.yaw = atan2f(sites[GILT_KID].x - g->p.x, sites[GILT_KID].z - g->p.z);
        g->pitch = .068f;
        updateCamera(g, true);
        g->notice = 0;
        g->sound = RUSTLE;
    }
}

void windWalk(Game *g, Cmd c) {
    Save *p = &g->p;
    HighWind *w = &g->wind;
    // If the rescue checkpoint failed, the storage dialog took over
    // the camera. Coming back to play must not leave a frozen dive.
    if (w->voyage == SKY_RESCUE)
        *w = (HighWind){0};
    if (!w->carry) {
        if (!(p->sail & CUT_LOOSE) && p->x > 278 && p->x < 348 && !(g->tick % 278) &&
            dist(p->x - sites[GILT_KID].x, p->z - sites[GILT_KID].z) < 29 && !g->sound)
            g->sound = IBEX_CALL;
        return;
    }
    if (p->area != FIELD || dist(p->x - sites[ROPE_DRUM].x, p->z - sites[ROPE_DRUM].z) > 44 ||
        dist(p->x - sites[GILT_KID].x, p->z - sites[GILT_KID].z) > 42) {
        rewindLine(g, "The loop wound back to the kite drum");
        return;
    }
    // L1 is a physical grip, independent of the equipped weapon or a spent
    // stamina bar. A 0.3 s grace window also accepts an early tap or roll.
    if ((c.held | c.hit) & L || g->dodge)
        w->brace = 18;
    else if (w->brace)
        --w->brace;
    if (w->pulse)
        --w->pulse;
    ++w->race;
    if (w->race == VEER_TICKS - SWEEP_TICKS)
        g->sound = SAILBACK_CALL;
    if (w->race == VEER_TICKS) {
        if (!w->brace && g->opt.mode && w->missed < 2) {
            ++w->missed;
            rewindLine(g, w->missed == 1 ? "Loop slipped! Try again. Hold L1 as the wings fall."
                                         : "Try again. The dragon will give you room.");
            return;
        }
        w->pulse = 47;
        g->sound = DOWNSTROKE;
    }
    if (w->race >= VEER_TICKS + 64)
        w->race = 0;
}
