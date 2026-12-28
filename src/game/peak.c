#include "earnings.h"
#include "game.h"
#include <stdio.h>
#include <string.h>

// The Grumbling Peak: the story, five squalls, and the storm behind them.
const float boomHome[3] = {0, 30, 26};
const float peakHeaps[PEAK_HEAPS][4] = {{-52, 10, -20, 11}, {48, 12, -34, 12}, {58, 9, 18, 11}, {-60, 13, 24, 12}, {-34, 8, 58, 11}, {36, 11, 58, 12}, {-24, 6, -56, 10}, {22, 6, -60, 10}, {0, 24, 27, 17}}; // The last one's rock
const Mutter mutters[MUTTERS] = {
    {"Howl", "It's all wind, and it pulls to the left. Wings level. Stay with it.", "The wind drops to nothing. There's a bit of blue, and then it's all blue.", "Blown right through. It comes apart in rags."},
    {"Rake", "It takes anything loose. There are roof tiles going round in here.", "The tiles slide away into the cloud. It's only drizzle now.", "It scatters, and the tiles go with it. Two of them were from the mill."},
    {"Harrow", "This is where the hail's made. It's louder in here than outside.", "The last of the hail goes by underneath. You can hear your dragon breathing.", "Warm breath on ice. It turns to rain, all at once, and falls away."},
    {"Flint", "The air prickles. Something in there lights up slowly, and goes out.", "It lights up once more, a long way down. After that it stays dark.", "One crack that you can feel in your teeth, and it's gone."},
    {"Tatter", "The oldest of them. It's gone round so long, it's worn a groove in the rock.", "It lets go of the mountain, very slowly, and drifts away out to sea.", "It didn't have much left. It goes out like a candle."}};

bool peakOpen(const Save *p) {
    return completed(p, Q_WINDS);
}
int muttersDone(const Save *p) {
    return __builtin_popcount(p->peak & EVERY_MUTTER);
}
bool validPeak(const Save *p) {
    const unsigned w = p->peak;
    if (w & ~(unsigned)PEAK_BITS || (w && (!peakOpen(p) || !(w & PEAK_ASKED))))
        return false;
    for (int i = 0; i < MUTTERS; i++)
        if (w & (unsigned)MUTTER_KINDLY << i && !(w & (unsigned)MUTTER_DONE << i))
            return false;
    if (w & (EVERY_MUTTER | BOOM_CALM) && !(w & SAW_PEAK))
        return false;
    if (w & BOOM_CALM && (w & EVERY_MUTTER) != EVERY_MUTTER)
        return false;
    return (!(w & BOOM_KINDLY) || w & BOOM_CALM) && (!(w & PEAK_TOLD) || w & BOOM_CALM);
}

// clang-format off
static const Chapter ask = {1, {0, INNKEEPER, "The storm that won't move"},
    "It's been over the northern peak for six days, and it's bigger every morning. The wind's had tiles off the mill. Marn's looking for somebody with wings.",
    "Find Marn on the People map in Brindlewick. Look for a tall cook's hat."};
static const Chapter up = {1, {0, WIND_BOARD, "Fly to the Grumbling Peak"},
    "If nobody breaks it, it'll come down on Hearthvale. The post riders used to fly up and do it. Their storm post is still on Hop Hill, with everything they knew.",
    "Ring the bell on Hop Hill, and choose the Grumbling Peak. It's dangerous up there. If your dragon's had enough, you'll both come home."};
static const Chapter five = {1, {0, WIND_BOARD, "Break the five squalls"},
    "Five squalls go round the peak, and the storm feeds on them. Every one you stop makes it smaller, and makes it angrier.",
    "A is your dragon's breath. Keep on till it breaks, and mind what it throws back. Or fly up beside one, slow right down, and hold steady till it blows itself out."};
static const Chapter big = {1, {0, WIND_BOARD, "Face Dudgeon"},
    "That's the name on the riders' post. Dudgeon. Once in a lifetime. The squalls are gone, and it's still standing on the mountain.",
    "Breathe into the pale place when it opens. When it closes, get well above it, or below. Or hold steady beside it, and count the thunder."};
static const Chapter tell = {1, {0, INNKEEPER, "Tell Marn it's over"},
    "The storm's let go of the mountain. What's left of it is going out to sea, and there's a light on in every window in Hearthvale.",
    "Find Marn on the People map in Brindlewick. Look for a tall cook's hat."};
static const Chapter over = {0, {0, -1, "Your name's on the storm post"},
    "Dudgeon broke over the sea. Every roof in Hearthvale's still on, and there's a new name on the riders' post, three hundred years below the last.",
    "The post's on the west side of Hop Hill. Flannel has the last of the storm strapped in a hatbox, in the Airing Cupboard."};
// clang-format on
const Chapter *peakChapter(const Save *p) {
    const unsigned w = p->peak;
    return !(w & PEAK_ASKED) ? &ask : w & PEAK_TOLD ? &over : w & BOOM_CALM ? &tell : (w & EVERY_MUTTER) == EVERY_MUTTER ? &big : w & SAW_PEAK ? &five : &up;
}
const Task *peakTask(const Save *p, int quest) {
    if (quest != Q_PEAK || completed(p, Q_PEAK))
        return NULL;
    if (!peakOpen(p))
        return windTask(p, Q_WINDS);
    const Task *t = &peakChapter(p)->task;
    const int to = sites[t->site].area;
    return to == p->area ? t : roadTo(p->area, to);
}
const char *peakHint(const Save *p, int quest) {
    return quest == Q_PEAK && peakOpen(p) ? peakChapter(p)->hint : NULL;
}
static const char *learn(Game *g, unsigned fact, int xp, int sound, const char *said) {
    g->p.peak |= fact;
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_PEAK);
    return said;
}
const char *peakAsk(Game *g, int site) {
    Save *p = &g->p;
    if (site != INNKEEPER || !peakOpen(p))
        return NULL;
    if (!p->peak) {
        note(g, "A new story   /   The Grumbling Peak");
        return learn(g, PEAK_ASKED, 25, GUEST_CALL, "Six days it's sat on that peak, and it's bigger every night. Izzy says it'll come down on us. The old post riders flew up and broke them. Could you?");
    }
    if (p->peak & BOOM_CALM && !(p->peak & PEAK_TOLD)) {
        coinNotice(g, 100, "The Grumbling Peak, finished");
        return learn(g, PEAK_TOLD, 180, BELL, "I watched it from the step. It went out over the sea, and it never touched us. Everybody's come up from the cellar. Sit down. You're shaking. So am I.");
    }
    return NULL;
}
const char *boomBox(Game *g) { // The hatbox. It's all that's left
    Save *p = &g->p;
    if (skyPicked(p) == SKY_STORMY) {
        shutDrawers(p);
        g->save = 1;
        g->sound = LAND;
        return "You hold the lid down and do up the strap. It grumbles for a while, and then it settles. Hearthvale can have whatever's on top.";
    }
    shutDrawers(p);
    p->winds |= SKY_STORMY * SKY_TODAY;
    g->save = 1;
    g->sound = FAR_THUNDER;
    return "You undo the strap, and the lid lifts by itself. There'll be thunder over Hearthvale till morning. Nothing's loose down there. You checked.";
}

// ---- Up there
static float away(const WindTrip *w, float x, float y, float z) {
    return dist(dist(x - w->x, z - w->z), y - w->y);
}
float peakFloor(float x, float z) {
    float y = 2.5f;
    for (int i = 0; i < PEAK_HEAPS; i++) {
        const float *h = peakHeaps[i], d = dist(x - h[0], z - h[2]) / (h[3] + 2);
        if (d < 1)
            y = fmaxf(y, 2.5f + (h[1] - 1) * (i == PEAK_HEAPS - 1 ? 1 - d : sqrtf(1 - d * d)));
    }
    return y;
}
WindSpot mutterAt(const Game *g, int i, float *face) {
    const WindTrip *w = &g->winds;
    const float t = g->poseTime * DT;
    static const WindSpot home[MUTTERS] = {{-26, 13, -34}, {30, 16, -22}, {44, 14, 34}, {-46, 18, 4}, {-20, 15, 48}};
    const float r = 4, a = .22f * t + 1.3f * i;
    const WindSpot s = {home[i].x + r * sinf(a), home[i].y + 1.2f * sinf(.6f * t + i), home[i].z + r * cosf(a)};
    if (face)
        *face = atan2f(w->x - s.x, w->z - s.z);
    return s;
}
// Follow the still air, marked by the little feathers. At the far side
// the corridor for the last one bends round the rock with the old wind.
WindSpot quietAir(const Game *g, int i) {
    WindSpot s = mutterAt(g, i, NULL);
    const float turn = .32f * g->poseTime * DT;
    switch (i) {
    case HOWL_WIND:    s.x += 4; break;
    case RAKE_TILES:   s.y -= 5; break;
    case HARROW_ICE:   s.y += 5; break;
    case FLINT_SPARK:  s.z += 5; break;
    case TATTER_TWIST: s.x += 5*cosf(turn), s.z += 5*sinf(turn), s.y += 2*sinf(2*turn); break;
    }
    return s;
}
float peakGust(const Game *g) {
    const WindTrip *w = &g->winds;
    float drift = 0;
    const int crossings[] = {HOWL_WIND, TATTER_TWIST};
    for (int j = 0; j < COUNT(crossings); j++) {
        const int i = crossings[j];
        if (g->p.peak & (unsigned)MUTTER_DONE << i)
            continue;
        const WindSpot s = mutterAt(g, i, NULL);
        const float distance = away(w, s.x, s.y, s.z);
        // A funnel blows west at Howl and turns at Tatter.
        // The centre and the feather trail are sheltered.
        drift += (i == HOWL_WIND ? -3.4f : 4.2f*sinf(.81f*g->poseTime*DT)) *
                 clamp((31 - distance) * .125f, 0, 1) * clamp((distance - 8) * .17f, 0, 1);
    }
    return drift;
}
static int nextUpThere(const Save *p) {
    for (int i = 0; i < MUTTERS; i++)
        if (!(p->peak & (unsigned)MUTTER_DONE << i))
            return i;
    return p->peak & BOOM_CALM ? AT_PEAK_HOME : AT_BOOM;
}
bool peakGoalOpen(const Save *p, int goal) {
    if ((unsigned)goal >= PEAK_GOALS)
        return false;
    return goal == AT_PEAK_HOME || (goal == AT_BOOM ? (p->peak & (EVERY_MUTTER | BOOM_CALM)) == EVERY_MUTTER : !(p->peak & (unsigned)MUTTER_DONE << goal));
}
WindSpot peakSpot(const Game *g) {
    const int goal = g->winds.peak.goal;
    if (goal == AT_PEAK_HOME)
        return (WindSpot){0, 14, -PEAK_WIDE + 4};
    if (goal == AT_BOOM)
        return (WindSpot){boomHome[0], boomHome[1] + 4, boomHome[2] - 13};
    return quietAir(g, goal);
}
void enterPeak(Game *g) {
    WindTrip *w = &g->winds;
    w->peak = (PeakTrip){.here = true, .pips = PATIENCE, .goal = nextUpThere(&g->p), .light = peakLight(&g->p), .say = 1};
    for (int i = 0; i < MUTTERS; i++)
        w->peak.wait[i] = MUTTER_WAIT + 40 * i;
    w->x = 0, w->y = 15, w->z = -66, w->yaw = 0, w->turn = 0, w->climb = 0, w->swoop = 2, w->racing = 0, w->hold = 0, w->steer = false, w->taken = 60;
    w->aboard = 0;
    w->drift = w->gust = w->near = w->done = 0;
    g->sound = FAR_THUNDER;
    if (!(g->p.peak & SAW_PEAK)) {
        learn(g, SAW_PEAK, 20, FAR_THUNDER, NULL);
        note(g, "The Grumbling Peak   /   Five squalls, and something bigger behind them");
    }
}
float peakLight(const Save *p) { // It's darkest just before
    return p->peak & BOOM_CALM ? 1 : .15f - .03f * muttersDone(p);
}
static void settled(Game *g, int i, bool kindly) {
    PeakTrip *k = &g->winds.peak;
    k->pips = k->pips < PATIENCE ? k->pips + 1 : PATIENCE;
    k->hurt[i] = k->aim[i].ticks = 0;
    for (int n = 0; n < HAILSTONES; n++)
        if (k->source[n] == i)
            k->hail[n].left = 0;
    k->gone[i] = GONE_FOR;
    learn(g, (unsigned)MUTTER_DONE << i | (kindly ? (unsigned)MUTTER_KINDLY << i : 0), 20, CHIME, NULL);
    char said[120];
    snprintf(said, sizeof said, "%s   /   %s", mutters[i].name, kindly ? mutters[i].better : mutters[i].puffed);
    note(g, said);
    k->goal = nextUpThere(&g->p);
    g->winds.steer = false;
}
static void calm(Game *g, bool kindly) {
    PeakTrip *k = &g->winds.peak;
    memset(k->hail, 0, sizeof k->hail);
    k->act = BOOM_REST, k->clock = 0;
    if (g->p.peak & BOOM_CALM)
        return;
    learn(g, BOOM_CALM | (kindly ? BOOM_KINDLY : 0), 80, BELL, NULL);
    train(g, EXPLORING, 1);
    note(g, kindly ? "Dudgeon   /   The middle opens over your head. The storm lets go of the mountain" : "Dudgeon   /   It tears from top to bottom. The storm lets go of the mountain");
    k->goal = AT_PEAK_HOME;
    k->golden = 1;
}
static bool struck(Game *g, int by) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    if (w->loop || k->ouch || w->near) // It all goes round the outside of a loop
        return false;
    k->ouch = 70;
    k->by = by;
    w->boing = BOING_TICKS;
    w->swoop *= .5f;
    g->sound = LAND;
    if (--k->pips > 0)
        return true;
    note(g, "Your dragon's had enough   /   Down to the hill to rest. What you've broken stays broken");
    landHome(g);
    return true;
}
int breathsFor(const Game *g, int who) { // To break a squall, or to tear a bit off Dudgeon
    return (who < MUTTERS ? (const int[]){3, 4, 5} : (const int[]){2, 3, 4})[g->opt.mode];
}
static float hailFlies(const Game *g) {
    return (const float[]){9, 12, 14.5f}[g->opt.mode];
}
static void puffOut(Game *g) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    k->riled = RILED_FOR; // You can't shelter beside it and fight it as well
    if (k->breath) // They've got to breathe in
        return;
    for (int i = 0; i < PUFFS_OUT; i++) {
        Flying *q = k->puff + i;
        if (q->left)
            continue;
        *q = (Flying){w->x + 2 * sinf(w->yaw), w->y + .6f, w->z + 2 * cosf(w->yaw), sinf(w->yaw), -.5f * w->dive, cosf(w->yaw), PUFF_LASTS};
        g->sound = WHIRL;
        k->breath = BREATH_FOR;
        return;
    }
}
static void toward(Flying *q, float x, float y, float z, float how) { // They know where they're going
    const float d = fmaxf(.1f, dist(dist(x - q->x, z - q->z), y - q->y));
    q->u += ((x - q->x) / d - q->u) * how, q->v += ((y - q->y) / d - q->v) * how, q->w += ((z - q->z) / d - q->w) * how;
}
static void puffs(Game *g) {
    PeakTrip *k = &g->winds.peak;
    const Save *p = &g->p;
    const bool boomUp = (p->peak & (EVERY_MUTTER | BOOM_CALM)) == EVERY_MUTTER;
    for (int n = 0; n < PUFFS_OUT; n++) {
        Flying *q = k->puff + n;
        if (!q->left)
            continue;
        q->left--;
        int who = -1;
        float best = 26;
        for (int i = 0; i < MUTTERS; i++) {
            if (p->peak & (unsigned)MUTTER_DONE << i)
                continue;
            const WindSpot s = mutterAt(g, i, NULL);
            const float d = dist(dist(s.x - q->x, s.z - q->z), s.y - q->y), ahead = (s.x - q->x) * q->u + (s.z - q->z) * q->w;
            if (d < best && ahead > .3f * d)
                best = d, who = i;
        }
        const float b = dist(dist(boomHome[0] - q->x, boomHome[2] - q->z), boomHome[1] + 3 - q->y);
        if (who >= 0) {
            const WindSpot s = mutterAt(g, who, NULL);
            toward(q, s.x, s.y, s.z, .14f);
        } else if (boomUp && b < 40)
            toward(q, boomHome[0], boomHome[1] + 3, boomHome[2], .12f);
        q->x += 27 * DT * q->u, q->y += 27 * DT * q->v, q->z += 27 * DT * q->w;
        if (who >= 0 && best < 2) {
            q->left = 0;
            g->sound = SPLASH;
            if (++k->hurt[who] >= breathsFor(g, who))
                settled(g, who, false);
            else if (g->opt.mode && !k->aim[who].ticks) // A quicker reply, still fully signaled
                k->wait[who] = k->wait[who] < 14 ? k->wait[who] : 14;
        } else if (boomUp && b < 6) {
            q->left = 0;
            if (k->act != BOOM_REST) { // It's shut. It goes straight round
                g->sound = TONE_LOW;
                continue;
            }
            g->sound = SPLASH;
            if (++k->hits < breathsFor(g, AT_BOOM))
                continue;
            k->hits = 0;
            if (++k->round >= BOOM_ROUNDS)
                calm(g, false);
            else
                k->act = BOOM_GATHER, k->clock = 0, note(g, k->round == 1 ? "Dudgeon   /   It's torn down one side, and it's drawing itself in. Get clear" : g->opt.mode ? "Dudgeon   /   It's nearly through. There'll be two rings now, one over the other" : "Dudgeon   /   It's nearly through. Once more");
        }
    }
}
static const float LOB = .0034f;
int squallWarns(const Game *g) {
    return (const int[]){96, 75, 60}[g->opt.mode];
}
static void castHail(Game *g, int i, WindSpot s, float across, float up) {
    PeakTrip *k = &g->winds.peak;
    const float dx = k->aim[i].x - s.x, dz = k->aim[i].z - s.z;
    const float span = fmaxf(.01f, dist(dx, dz));
    const float x = dx + across * dz/span, y = k->aim[i].y + up - s.y, z = dz - across * dx/span;
    const float d = dist(dist(x, z), y);
    if (d < 2)
        return;
    for (int n = 0; n < HAILSTONES; n++) {
        if (k->hail[n].left)
            continue;
        k->source[n] = i;
        k->hail[n] = (Flying){s.x, s.y, s.z, x/d, y/d + .5f * LOB * d / (hailFlies(g) * DT), z/d, STONE_LASTS};
        return;
    }
}
static void hailing(Game *g) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    for (int i = 0; i < MUTTERS; i++) {
        if (g->p.peak & (unsigned)MUTTER_DONE << i)
            continue;
        const WindSpot s = mutterAt(g, i, NULL);
        const float d = away(w, s.x, s.y, s.z);
        if (d > 30 || w->near || d < 3) {
            k->aim[i].ticks = 0;
            continue;
        }
        if (!k->aim[i].ticks) {
            if (--k->wait[i] > 0)
                continue;
            k->aim[i].x = w->x, k->aim[i].y = w->y, k->aim[i].z = w->z;
            k->aim[i].ticks = squallWarns(g) + (i == TATTER_TWIST ? 30 : 0);
            if (!g->sound)
                g->sound = RUSTLE;
            continue;
        }
        const int left = --k->aim[i].ticks;
        if (i == TATTER_TWIST && left == 30)
            castHail(g, i, s, -3, 2);
        if (left)
            continue;
        k->wait[i] = (int)((MUTTER_WAIT + 11*i - 12*muttersDone(&g->p)) *
                           (const float[]){1.3f, 1, .75f}[g->opt.mode]);
        if (!g->sound)
            g->sound = WHIRL;
        switch (i) {
        case HOWL_WIND: // Fly across the single shot.
            castHail(g, i, s, 0, 0);
            break;
        case RAKE_TILES: // A pair of tiles. A gap between them, or duck low.
            castHail(g, i, s, -3.7f, 0);
            castHail(g, i, s,  3.7f, 0);
            break;
        case HARROW_ICE: // A low wall across the old flight line.
            for (int n = -1; n <= 1; n++)
                castHail(g, i, s, 2.8f*n, 0);
            break;
        case FLINT_SPARK: // A tall glowing column. Make a turn instead.
            for (int n = -1; n <= 1; n++)
                castHail(g, i, s, 0, 2.8f*n);
            break;
        case TATTER_TWIST: // The second rag twists down across your old course.
            castHail(g, i, s,  2, -1);
            castHail(g, i, s,  0,  1);
            break;
        }
    }
    for (int n = 0; n < HAILSTONES; n++) {
        Flying *q = k->hail + n;
        if (!q->left)
            continue;
        q->left--;
        q->v -= LOB;
        q->x += hailFlies(g) * DT * q->u, q->y += hailFlies(g) * DT * q->v, q->z += hailFlies(g) * DT * q->w;
        if (away(w, q->x, q->y, q->z) < 1.5f) {
            q->left = 0;
            if (struck(g, BY_HAIL) && g->page != ROUND_PAGE)
                return;
        }
    }
}
int boomRings(const Game *g) { // The last time, unless it's Story, there's one over the other
    return g->opt.mode && g->winds.peak.round >= BOOM_ROUNDS - 1 ? 2 : 1;
}
float boomRing(const PeakTrip *k, int n) { // How far out it's got
    const int c = k->clock - n * RING_GAP;
    return k->act == BOOM_RING && c > 0 && c < RING_FOR ? 6 + 48.f * c / RING_FOR : 0;
}
float boomRingHigh(int n) {
    return boomHome[1] + 3 + 7 * n;
}
static void boom(Game *g) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    if ((g->p.peak & (EVERY_MUTTER | BOOM_CALM)) != EVERY_MUTTER)
        return;
    const float d = away(w, boomHome[0], boomHome[1] + 3, boomHome[2]);
    if (d > 58 || w->near == AT_BOOM + 1) { // You're out of reach, or you're holding steady in the lee of it
        if (k->act == BOOM_GATHER)
            k->act = BOOM_REST, k->clock = 0;
        if (k->act == BOOM_REST)
            return;
    }
    k->clock++;
    if (k->act == BOOM_REST && k->clock >= REST_FOR)
        k->act = BOOM_GATHER, k->clock = 0;
    else if (k->act == BOOM_GATHER && k->clock >= GATHER_FOR)
        k->act = BOOM_RING, k->clock = 0, g->sound = FAR_THUNDER;
    else if (k->act == BOOM_RING) {
        const int rings = boomRings(g);
        if (k->clock >= RING_FOR + (rings - 1) * RING_GAP) {
            k->act = BOOM_REST, k->clock = 0;
            return;
        }
        for (int n = 0; n < rings; n++)
            if (boomRing(k, n) > 0 && fabsf(dist(w->x - boomHome[0], w->z - boomHome[2]) - boomRing(k, n)) < 1.2f && fabsf(w->y - boomRingHigh(n)) < 2.6f) { // Over it, under it, or upside down
                struck(g, BY_RING);
                return;
            }
    }
}
int boltWarns(const Game *g) { // How long the air glows first
    return (const int[]){120, 85, 65}[g->opt.mode];
}
static void lightning(Game *g) { // It always shows you where. It never comes down where somebody's holding steady
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    if (g->p.peak & BOOM_CALM || muttersDone(&g->p) < 2) {
        k->bolt = 0;
        return;
    }
    const int warn = boltWarns(g);
    if (!k->bolt) {
        if (w->near || w->taken < 240)
            return;
        if (++k->brew < (const int[]){520, 330, 230}[g->opt.mode])
            return;
        const float ahead = w->speed * warn * DT * (w->steer ? .4f : (const float[]){.4f, .5f, .8f}[g->opt.mode]);
        k->brew = 0;
        k->bolt = 1;
        k->boltX = w->x + ahead * sinf(w->yaw), k->boltZ = w->z + ahead * cosf(w->yaw);
        g->sound = TONE_LOW;
        return;
    }
    k->bolt++;
    if (k->bolt == warn)
        g->sound = FAR_THUNDER;
    if (k->bolt >= warn && k->bolt < warn + 8 && dist(w->x - k->boltX, w->z - k->boltZ) < BOLT_WIDE && !w->near)
        struck(g, BY_BOLT);
    if (k->bolt >= warn + BOLT_LASTS)
        k->bolt = 0;
}
static void listening(Game *g) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    const int was = w->near;
    w->near = 0;
    w->rushed -= w->rushed > 0;
    for (int i = 0; i <= AT_BOOM; i++) {
        if (i < MUTTERS ? !!(g->p.peak & (unsigned)MUTTER_DONE << i) : (g->p.peak & EVERY_MUTTER) != EVERY_MUTTER)
            continue;
        const WindSpot s = i < MUTTERS ? quietAir(g, i) : (WindSpot){boomHome[0], boomHome[1] + 4, boomHome[2] - 13};
        const float d = away(w, s.x, s.y, s.z);
        if (i == AT_BOOM && g->p.peak & BOOM_CALM) // There's nothing there now but sky
            continue;
        if (d > (i < MUTTERS ? 7.5f : 11))
            continue;
        if (fabsf(w->speed) > 6.5f || k->riled) {
            w->hold = 0;
            continue;
        }
        w->near = i + 1;
        if (d > 1) { // It'd sooner you weren't there. Lean into it
            const float shove = (const float[]){0, 1.5f, 2.4f}[g->opt.mode] * DT / d;
            w->x += (w->x - s.x) * shove, w->z += (w->z - s.z) * shove;
        }
        if (was != w->near)
            w->hold = 0;
        if (i < MUTTERS && w->hold == 8) {
            char said[120];
            snprintf(said, sizeof said, "%s   /   %s", mutters[i].name, mutters[i].cross);
            note(g, said);
            g->sound = FAR_THUNDER;
        }
        if (++w->hold < (i < MUTTERS ? 3 : 1) * STEADY_FOR)
            return;
        w->hold = 0;
        if (i < MUTTERS)
            settled(g, i, true);
        else {
            g->page = COUNT_PAGE;
            g->notice = 0;
            k->go = k->beat = k->nearly = k->right = 0;
            k->say = 1;
            memset(k->hail, 0, sizeof k->hail);
        }
        return;
    }
    w->hold = 0;
}
void peakSteer(Game *g, Cmd c) { // Before the wings, and in place of the round's own buttons
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    const int d = !!(c.hit & RIGHT) - !!(c.hit & LEFT);
    if (d) {
        do
            k->goal = (k->goal + d + PEAK_GOALS) % PEAK_GOALS;
        while (!peakGoalOpen(&g->p, k->goal));
        w->steer = true;
        g->sound = UI;
    }
    if (c.hit & A)
        puffOut(g), w->hold = 0;
}
float peakWall(float y) { // How wide the rock is, that high up, with the storm on top of it
    static const float turn[][2] = {{-4, 17}, {5, 12.4f}, {13, 9.2f}, {20, 6.6f}, {25, 6}, {29, 9.5f}, {38, 9.5f}, {43, 0}};
    for (int i = 0; i + 1 < COUNT(turn); i++)
        if (y < turn[i + 1][0])
            return turn[i][1] + (turn[i + 1][1] - turn[i][1]) * clamp((y - turn[i][0]) / (turn[i + 1][0] - turn[i][0]), 0, 1) + 1.6f * (y < 40);
    return 0;
}
static void roundIt(Game *g) { // You can't fly through a mountain, or into the thick of that. You slide round
    WindTrip *w = &g->winds;
    if (g->p.peak & BOOM_CALM && w->y > 28.5f)
        return;
    float dx = w->x - boomHome[0], dz = w->z - boomHome[2];
    if (dist(dx, dz) < .01f) // At the exact centre take the open south face.
        dx = 0, dz = -.01f;
    const float d = dist(dx, dz), out = peakWall(w->y);
    if (d >= out)
        return;
    const WindSpot q = peakSpot(g);
    const float side = dz * (q.x - boomHome[0]) - dx * (q.z - boomHome[2]) >= 0 ? 1 : -1, push = fminf(out - d, 40 * DT), slide = 5 * DT * side;
    w->x += push * dx / d + slide * dz / d, w->z += push * dz / d - slide * dx / d;
    if (w->speed > 8 && !w->boing)
        w->boing = BOING_TICKS, g->sound = LAND;
    w->speed *= .94f;
}
void peakTick(Game *g) {
    WindTrip *w = &g->winds;
    PeakTrip *k = &w->peak;
    k->ouch -= k->ouch > 0;
    k->breath -= k->breath > 0;
    k->riled -= k->riled > 0;
    for (int i = 0; i < MUTTERS; i++)
        k->gone[i] -= k->gone[i] > 0;
    k->golden += k->golden > 0 && k->golden < 900;
    k->light += (peakLight(&g->p) - k->light) * .012f;
    if (k->goal == AT_PEAK_HOME && w->z < -PEAK_WIDE + 10 && w->taken > 240) {
        landHome(g);
        return;
    }
    roundIt(g);
    listening(g);
    if (g->page != ROUND_PAGE)
        return;
    puffs(g);
    hailing(g);
    if (g->page == ROUND_PAGE)
        boom(g);
    if (g->page == ROUND_PAGE)
        lightning(g);
}

// ---- From the flash to the thunder
int countFor(int go) { // The middle of it comes closer every time
    static const int far[COUNTS] = {5, 3, 1};
    return far[go % COUNTS];
}
int countLasts(int go) {
    return COUNT_FLASH + COUNT_BEAT * countFor(go) + COUNT_BANG;
}
void countInput(Game *g, unsigned hit) {
    PeakTrip *k = &g->winds.peak;
    if (hit & (B | START | SELECT)) {
        g->page = ROUND_PAGE;
        g->winds.hold = 0;
        g->winds.speed = 0;
        g->winds.near = 0;
        g->sound = UI;
        return;
    }
    if (k->right) {
        if (--k->right)
            return;
        k->beat = 0;
        k->say = 1;
        if (++k->go < COUNTS)
            return;
        k->go = 0;
        g->page = ROUND_PAGE;
        g->winds.hold = 0;
        calm(g, true);
        return;
    }
    const int lasts = countLasts(k->go);
    if (k->beat < lasts) {
        k->beat++;
        if (k->beat == COUNT_FLASH + COUNT_BEAT * countFor(k->go))
            g->sound = FAR_THUNDER;
        else if (k->beat > COUNT_FLASH && (k->beat - COUNT_FLASH) % COUNT_BEAT == 0)
            g->sound = WOOD_LOW;
        return;
    }
    const int d = !!(hit & (RIGHT | UP)) - !!(hit & (LEFT | DOWN));
    if (d) {
        k->say = (k->say - 1 + d + COUNT_MOST) % COUNT_MOST + 1;
        g->sound = UI;
    }
    if (!(hit & A))
        return;
    if (k->say == countFor(k->go)) {
        k->right = 90;
        k->nearly = 0;
        g->sound = CHIME;
    } else { // It'll flash again. It always does
        k->nearly = 1;
        k->beat = 0;
        g->sound = TONE_LOW;
    }
}
