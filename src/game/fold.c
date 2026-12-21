#include "game.h"
#include "hoofbeat.h"

// Gannet keeps the grown sheep over the hill. Len's three cloud lambs by
// the bridge belong to the village. These two flocks never exchange IDs.
const Yearling gannetEwes[EWES] = {
    {"Bran", {46, -97}, {65, -84.6f}, {58, -110}, 1.36f, 3.8f, 0xfeba3c},
    {"Flax", {63, -116}, {68, -85.1f}, {65, -113}, 1.23f, 4.5f, 0x35ccb0},
    {"Midge", {86, -108}, {71, -84.6f}, {71, -109}, 1.16f, 5.1f, 0x669bff},
};

const Point foldGate = {68, -87};
static float distance(Point a, Point b) {
    return dist(b.x - a.x, b.z - a.z);
}
static bool inMeadow(Point q) {
    return q.x >= 40 && q.x <= 92 && q.z >= -121 && q.z <= -82.75f;
}

// 6 fractional bits in each axis, relative to the southwest corner.
// Zero means untouched clover or a sheep already settled in the yard.
// Keep sub-centimetre motion in the simulation. Quantize only for saves
// and the journal. A 0.02 m collision margin covers the round trip.
static int location(const Save *p, int i) {
    return i == 0 ? p->bran : i == 1 ? p->flax : p->midge;
}
static void remember(Save *p, int i, Point q) {
    int *v = i == 0 ? &p->bran : i == 1 ? &p->flax : &p->midge;
    *v = 0;
    if (!(inFold(p) & (1 << i))) {
        int x = (int)((q.x - 40) * 64 + .5f), z = (int)((q.z + 121) * 64 + .5f);
        *v = 1 + x + (z << 12);
    }
}
Point pastureAt(const Save *p, int i) {
    if (inFold(p) & (1 << i)) {
        Point a = gannetEwes[i].stall, b = gannetEwes[i].grazing;
        if (!(p->fold & TURNOUT))
            return a;
        float minute = p->clock / (float)MINUTE_TICKS;
        // Stagger the morning climb and the walk home before dark.
        float u = fminf((minute - 60 - 3 * i) / 40, (728 - minute - 3 * i) / 40);
        u = clamp(u, 0, 1);
        return (Point){a.x + (b.x - a.x) * u, a.z + (b.z - a.z) * u};
    }
    int v = location(p, i);
    if (!v)
        return gannetEwes[i].clover;
    --v;
    return (Point){40 + (v & 4095) / 64.f, -121 + (v >> 12) / 64.f};
}

bool flockKnown(const Save *p) {
    return p->fold || p->bran || p->flax || p->midge || (p->placesRead & (1 << BARLEY)) ||
           (p->dawnTales & 128);
}

bool flockValid(const Save *p) {
    if (p->tracked == Q_SHEEP && !hasLead(p, Q_SHEEP) && !flockKnown(p))
        return false;
    int home = inFold(p);
    if ((home & p->fold) || ((p->fold & WOOL_GIFT) && home != ALL_EWES) ||
        ((p->fold & TURNOUT) && !(p->fold & WOOL_GIFT)))
        return false;
    for (int i = 0; i < EWES; i++) {
        if (!location(p, i))
            continue;
        if (home & (1 << i))
            return false;
        Point q = pastureAt(p, i);
        if (!inMeadow(q) || solid(FIELD, q.x, q.z, .4f))
            return false;
    }
    return true;
}

static int walkingBehind(const Save *p) {
    if (p->area != FIELD || !(p->fold & ALL_EWES))
        return 0;
    int n = 0;
    for (int i = 0; i < EWES; i++)
        if ((p->fold & (1 << i)) && distance(pastureAt(p, i), (Point){p->x, p->z}) < 14)
            n |= 1 << i;
    return n;
}
Point flockGoal(const Save *p) {
    if (walkingBehind(p))
        return foldGate;
    Point which = foldGate;
    float nearest = 1e6f;
    for (int i = 0; i < EWES; i++) {
        if (inFold(p) & (1 << i))
            continue;
        Point at = pastureAt(p, i);
        float d = distance((Point){p->x, p->z}, at);
        if (d < nearest) {
            which = at;
            nearest = d;
        }
    }
    return which;
}

const Chapter *flockPage(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, FOLD_TARGET, "Find the pink sheep"},
         "Three cloud ewes rolled in rose clover high behind the barley barn. Gannet wants them "
         "back for brushing.",
         "Take the east fork south of town. Walk uphill behind the red barn. Press A near a pink "
         "sheep. You can ride Rowan."},
        {1,
         {0, FOLD_TARGET, "Lead them to the flags"},
         "Three bells, three colors. Each sheep that hears your whistle will follow. The flags fly "
         "behind the barn.",
         "Go slowly. Walk up to the flags. If you run too far ahead, go back. Or stand behind a "
         "sheep and walk it in."},
        {1,
         {0, SHEPHERD, "Tell Len about the hill"},
         "The clover dust came out on the brush. Pink wool, white sheep! This time there's proof.",
         "Look for Len near the village lambs or the west pasture. Select, then A, then Y opens "
         "People."},
        {0,
         {0, -1, "A blanket for the road"},
         "Len stitched rose wool into a blanket for a sunhart. Now everyone can see what the "
         "shepherd saw.",
         "Visit the barn at dawn. Watch the flock head up the hill before breakfast. Look under "
         "Rowan's saddle."}};
    if (inFold(p) == ALL_EWES)
        return pages + ((p->fold & WOOL_GIFT) ? 3 : 2);
    return pages + (walkingBehind(p) != 0);
}

const char *barnWords(const Save *p) {
    if (inFold(p) == ALL_EWES)
        return p->fold & WOOL_GIFT ? "A pink thread runs from the brush to a little bell on the "
                                     "door. 'First climb at seven. Bring your own breakfast.'"
                                   : "A brush full of pink wool! A note under it reads 'Take a "
                                     "strand back to Len. I owe the shepherd an apology.'";
    if (inFold(p))
        return inFold(p) & (inFold(p) - 1)
                   ? "Two bells on the line. One empty stall. Listen for the last little voice up "
                     "on the clover hill."
                   : "One bell on the line. Two empty stalls. Try whistling near both sheep and "
                     "bringing them in together.";
    return "Bran, Flax and Midge. Three empty stalls. 'Lost in the rose clover again. Whistle near "
           "them and walk back to the flags behind the barn.'";
}

const char *pinkWool(Game *g) {
    Save *p = &g->p;
    if (p->tracked == Q_LAMP && !(p->flags & FAVOR) && p->herbs)
        return NULL;
    if (inFold(p) == ALL_EWES && !(p->fold & WOOL_GIFT)) {
        p->fold |= WOOL_GIFT;
        gainExperience(p, 35);
        g->save = 1;
        g->sound = CHIME;
        if (p->sunhart & COURIER)
            return "Pink wool! I knew it. Let me stitch the three bells on a blanket for Rowan. "
                   "There! You two can ride home in style.";
        return "Pink wool! I knew it. Here, a blanket for Rowan. If you haven't met that sunhart "
               "yet, try the Windmere orchards.";
    }
    if ((p->flags & BEACON) || (p->tracked == Q_SHEEP && !(p->flags & FAVOR) && !p->herbs)) {
        if (p->fold & WOOL_GIFT)
            return "Look for the three bells in the gold thread on Rowan's blanket. The smallest "
                   "is Midge's.";
        if (flockKnown(p))
            return "So you heard about the pink sheep? Try the clover uphill behind the barley "
                   "barn. Whistle with A. Bring them downhill to the flags.";
    }
    return NULL;
}

// Pressure from behind works without a whistle. A whistle changes the
// direction of the pressure and lets a young player lead a group instead.
// No invisible recall if a rider outpaces the flock. They stop and graze.
int callRange(const Game *g) {
    const Save *p = &g->p;
    if (!g->flock.near || p->area != FIELD || g->gait.gliding || g->gait.over || g->y > .3f)
        return 0;
    int mask = 0;
    for (int i = 0; i < EWES; i++)
        if (!(inFold(p) & (1 << i)) && distance(g->flock.ewes[i].at, (Point){p->x, p->z}) <= 11)
            mask |= 1 << i;
    return mask;
}

void whistleFlock(Game *g) {
    int mask = callRange(g);
    Flock *f = &g->flock;
    if (!mask || f->ringing > 46)
        return;
    if (mask & ~g->p.fold)
        g->save = 1;
    g->p.fold |= mask;
    f->ringing = 70;
    leadQuest(g, Q_SHEEP);
    note(g, "Follow me!    /    Back to the barn flags");
    g->sound = SHEPHERD_CALL;
}

static void guideEwe(Game *g, int i, Point herder) {
    Flock *f = &g->flock;
    Save *p = &g->p;
    Ewe *e = f->ewes + i;
    Point q = e->at, v = {0};
    float gap = distance(q, herder);
    bool called = p->fold & (1 << i);
    bool grounded = !g->gait.gliding && g->y < 1.85f;
    float push = p->riding ? 3.8f : 2.94f;
    bool leading = called && gap < 14 && grounded;
    bool pressure = !called && gap < push && grounded && g->gait.speed > .35f;
    if (leading && gap > 1.65f) {
        if (e->cooldown <= 0 || distance(e->steer, q) < .24f) {
            Point dest = {clamp(herder.x, 40, 92), clamp(herder.z, -121, -82.75f)};
            if (!nextStep(FIELD, q, dest, .49f, &e->steer))
                e->steer = q;
            e->cooldown = 10;
        }
        e->cooldown--;
        float rate =
            clamp((gap - 1.52f) * 2.8f, 0, gannetEwes[i].speed + (p->riding ? 4.3f : 1.85f));
        float gain = rate / fmaxf(.22f, distance(e->steer, q));
        v = (Point){(e->steer.x - q.x) * gain, (e->steer.z - q.z) * gain};
    } else if (pressure && gap > .001f) {
        // Pressure pointed exactly away is unstable. A centimetre of
        // lateral error compounds until the walker passes the ewe. When
        // approached from behind, match the direction of the footsteps.
        // A side approach still turns her away from the traveler.
        float x = (q.x - herder.x) / gap, z = (q.z - herder.z) / gap;
        float u = sinf(g->gait.heading), w = cosf(g->gait.heading);
        float align = clamp((x * u + z * w - .48f) * 2.31f, 0, 1);
        float rate = clamp((push - gap) * 4.24f, 0, p->riding ? 9.55f : 7.3f);
        v = (Point){(x + (u - x) * align) * rate, (z + (w - z) * align) * rate};
    } else
        e->cooldown = 0;
    // Keep a soft gap between the sheep and around Rowan's larger body.
    if (leading || pressure) {
        for (int k = 0; k <= EWES; k++) {
            if (k == i)
                continue;
            Point other = k == EWES ? herder : f->ewes[k].at;
            float r = distance(q, other);
            float limit = k == EWES ? (p->riding ? 1.74f : 1.28f) : 1.62f;
            if (r >= limit || r <= .0001f)
                continue;
            float rate = (limit - r) * (k == EWES ? 6 : 3.8f) / r;
            v.x += (q.x - other.x) * rate;
            v.z += (q.z - other.z) * rate;
        }
    }
    Point next = q;
    if (dist(v.x, v.z) > .09f) {
        slide(FIELD, &next.x, &next.z, clamp(q.x + v.x * DT, 40, 92) - q.x,
              clamp(q.z + v.z * DT, -121, -82.75f) - q.z, .43f);
        if (distance(q, next) > 0) {
            bool first = !flockKnown(p);
            e->at = next;
            int old = location(p, i);
            remember(p, i, next);
            if (old != location(p, i))
                f->checkpoint = 66;
            if (first) {
                leadQuest(g, Q_SHEEP);
                note(g, "A pink sheep!    /    A to whistle");
                g->save = 1;
            }
        }
    }
    if (distance(foldGate, next) <= 4.1f) {
        p->fold = (p->fold & ~(1 << i)) | (1 << (i + EWES));
        remember(p, i, next);
        int n = __builtin_popcount((unsigned)inFold(p));
        note(g, n == 3   ? "All three! Take the pink wool to Len"
                : n == 2 ? "Two home! One more"
                         : "One home! Two to go");
        g->sound = n == 3 ? TRUE_NOTE : THREAD_ONE + i;
        g->save = 1;
        f->checkpoint = 0;
    }
}

void tendFlock(Game *g, bool place) {
    Save *p = &g->p;
    Flock *f = &g->flock;
    if (p->area != FIELD || fabsf(p->x - 66) > 65 || fabsf(p->z + 102) > 61) {
        if (f->checkpoint)
            g->save = 1;
        f->near = false;
        f->ringing = f->checkpoint = 0;
        return;
    }
    if (place || !f->near) {
        *f = (Flock){.near = true};
        for (int i = 0; i < EWES; i++)
            f->ewes[i] = (Ewe){.at = pastureAt(p, i), .yaw = 1.21f * i - .85f};
        return;
    }
    if (f->ringing > 0)
        --f->ringing;
    if (f->checkpoint > 0 && --f->checkpoint == 0)
        g->save = 1;
    Point player = {p->x, p->z};
    for (int i = 0; i < EWES; i++) {
        Ewe *e = f->ewes + i;
        Point before = e->at;
        if (inFold(p) & (1 << i)) {
            Point home = pastureAt(p, i);
            float gain = fminf(1, 3.52f * DT / fmaxf(.005f, distance(home, before)));
            e->at.x += (home.x - before.x) * gain;
            e->at.z += (home.z - before.z) * gain;
        } else if (distance(before, player) < 16)
            guideEwe(g, i, player);
        float step = distance(before, e->at);
        float target = e->yaw;
        if (step > .00001f) {
            target = atan2f(e->at.x - before.x, e->at.z - before.z);
        } else if (distance(before, player) < 3 && (p->fold & (1 << i)))
            target = atan2f(player.x - before.x, player.z - before.z);
        e->yaw += clamp(remainderf(target - e->yaw, 2 * PI), -.127f, .127f);
        e->yaw = remainderf(e->yaw, 2 * PI);
        e->pace += clamp(step / (5 * DT) - e->pace, -.11f, .11f);
        e->pace = clamp(e->pace, 0, 1);
        if (step > .00001f)
            e->phase = nextStride(e->phase, step, gannetEwes[i].size * legScale(EWE_STEP),
                                  animalEffort(EWE_STEP, e->pace));
        if (f->ringing == 43 - 8 * i && (p->fold & (1 << i)) && distance(e->at, player) < 14)
            g->sound = THREAD_ONE + i;
    }
}
