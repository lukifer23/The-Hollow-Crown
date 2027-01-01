#include "manners.h"
#include "dungeon.h"
#include "news.h"
#include "lodge.h"
#include "table.h"
#include <stdlib.h>
#include <string.h>

// Everybody drawn lately. Somebody who hasn't been seen for a while starts
// again, already facing the right way.
typedef struct {
    V at;
    int area, key, seen, waved;
    float face, spin, foot, step, still;
    bool known, near;
    int posed, handed; // When the last ones below were from
#ifdef DF_IOS_PORT
    Guest guest;
    int observed, habit;
    bool firstHand;
    float home, reach;
#endif
#if defined(__APPLE__)
    float bodyBack, handsBack;
#endif
    float raw[6], rest[6], speed[6];
    V hand[2], over[2], pace[2];
} Memory;
#if defined(DF_IOS_PORT)
// Reserve the traveler's slot. Their settling history also advances on
// simulation ticks without a draw, even in a square full of residents.
static Memory memories[41];
#else
static Memory memories[40];
#endif
// Carry is a one-based slot. A scripted pose (rowing, playing in
// the band or waving from a post) has no live history to update.
static Memory *poseMemory(int carry) {
    return carry>0 && carry<=COUNT(memories) ? &memories[carry-1] : NULL;
}
enum { FORGET = 40, WAVE_TICKS = 100, WAVE_AGAIN = 3600 };

static float ease(float t) {
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}
static int lately(const Game *g, const Memory *m) { // Another game's clock doesn't count
    return !m->known || m->seen > g->poseTime || m->area != g->p.area ? -1 : m->seen;
}
static Memory *remember(const Game *g, int key, V at) {
    int first = 0, end = COUNT(memories);
#if defined(DF_IOS_PORT)
    if (key == -1)
        end = 1;
    else
        first = 1;
#endif
    Memory *old = memories + first;
    for (int i = first; i < end; i++) {
        Memory *m = memories + i;
        if (m->known && m->key == key && m->area == g->p.area && dist(m->at.x - at.x, m->at.z - at.z) < .8f)
            return m;
        if (lately(g, m) < lately(g, old))
            old = m;
    }
    *old = (Memory){.key = key, .area = g->p.area, .seen = -FORGET - 1, .waved = -WAVE_AGAIN};
    return old;
}
static Memory *moment(const Game *g, int key, V at, float goal, bool turns) {
    Memory *m = remember(g, key, at);
    int ticks = g->poseTime - m->seen;
    if (g->poseTime < m->waved)
        m->waved = -WAVE_AGAIN;
    if (!m->known || ticks < 0 || ticks > FORGET) {
        m->face = goal;
        m->spin = m->foot = m->step = m->still = 0;
        m->near = false;
        m->posed = m->handed = -FORGET - 1;
    } else
        for (int i = 0; i < ticks; i++) {
            float left = remainderf(goal - m->face, 2 * PI), was = m->spin;
            if (turns) {
                m->spin = clamp(m->spin + (46 * left - 13.6f * m->spin) * DT, -4.1f, 4.1f);
                m->face = remainderf(m->face + m->spin * DT, 2 * PI);
            } else {
                m->spin = clamp(left / (ticks * DT), -9, 9);
                if (i == ticks - 1)
                    m->face = goal;
            }
            // One step for every third of a radian or so. Finish it before standing still.
            float busy = clamp((fabsf(m->spin) - .12f) * 2.4f, 0, 1);
            m->step += clamp(busy - m->step, -.055f, .16f);
            m->foot += fmaxf(fabsf(was) * 5.4f, 3.1f * (m->step > .02f)) * DT;
            m->still += 1;
        }
    m->foot = fmodf(m->foot, 2 * PI);
    m->known = true;
    m->at = at;
    m->seen = g->poseTime;
    return m;
}
static bool talksBack(int site) { // Rather than a notice, or a bench
    if (site == MALKA || site == QUILL_STAND || site == BETTANY_STAND ||
        (site >= PLACE_SEAT && site < PLACE_SEAT + FIRES))
        return true;
    if ((site >= DAY_OUT && site < DAY_OUT + OUTING) || (site >= JUNIPER && site <= PERRIN) || site == BURDOCK || site == GARDEN_MATE || site == INDOOR_MATE || site == WALK_MATE || site == SHOW_JUDGE ||
        (site >= SQUARE_GUEST && site < SQUARE_GUEST + FIRES) || (site >= FIRST_GUEST && site < FIRST_GUEST + INN_GUESTS))
        return true;
    for (int i = 0; i < NEWS_FOLK; i++)
        if (newsSite(i) == site)
            return true;
    return false;
}
// Whoever is nearest to where the talking comes from. Some of them stand well
// back, behind a counter or a stove.
bool speakingFrom(const Game *g, V at) {
    if (g->page != TALK || g->dialog < 0 || g->dialog >= SITES || !talksBack(g->dialog))
        return false;
    // After the vote the same marks belong to the empty chairs.
    if (g->dialog >= PLACE_SEAT && g->dialog < PLACE_SEAT + FIRES &&
        (!(g->p.table & TABLE_SET) || (g->p.table & DAWN_CAME)))
        return false;
    const Site s = liveSite(g, g->dialog);
    float z = behindCounter(g->dialog, s.z), d = dist(s.x - at.x, z - at.z);
    if (s.area != g->p.area || d > 2.7f)
        return false;
    for (int i = 0; i < COUNT(memories); i++) {
        const Memory *m = memories + i;
        if (m->known && m->key != -1 && m->area == g->p.area && abs(g->poseTime - m->seen) < 4 && dist(s.x - m->at.x, z - m->at.z) < d - .05f)
            return false;
    }
    return true;
}
typedef struct {
    int key, area, seen;
    float value;
} Settling;
static Settling settling[160];
#if defined(__APPLE__)
// A display may ask for more than one pose within a simulation tick.
// Each sample must start from the same history. Keep the latest result
// when the clock advances without an endpoint sample, e.g. at 80/90 Hz.
static struct {
    Memory people[COUNT(memories)];
    Settling turns[COUNT(settling)];
    int area, slot, pose, page;
    bool pending;
} history;

void appleResetManners(void) {
    memset(memories,0,sizeof memories);
    memset(settling,0,sizeof settling);
    history.pending = false;
}

#if defined(DF_IOS_PORT)
void dfKeepGuest(int carry, Guest who, float home, float reach, int habit) {
    Memory *m = poseMemory(carry);
    if (!m) return;
    m->guest = who;
    m->observed = m->seen;
    m->home = home;
    m->reach = reach;
    m->habit = habit;
}

void dfFinishGuestPoses(const Game *g) {
    // A stationary guest looks up, pivots and waves as we pass. Finish
    // short gaps with the actual visitor position at each missing tick.
    // Expire off-camera work and leave moving actors on their own paths.
    for (int i = 1; i < COUNT(memories); i++) {
        const Memory *m = memories + i;
        if (m->known && m->area == g->p.area && m->seen == g->poseTime - 1 &&
            m->reach > 0 && g->poseTime - m->observed <= 8)
            dfGuestPose(g, m->guest, m->at, m->home, m->reach, m->key, m->habit, false);
    }
}

bool dfResidentDue(const Game *g, int key, float x, float z) {
    for (int i = 1; i < COUNT(memories); i++) {
        const Memory *m = memories + i;
        if (m->known && m->key == key && m->area == g->p.area && m->seen == g->poseTime &&
            dist(m->at.x - x, m->at.z - z) < .8f)
            return false;
    }
    return true;
}

void dfFinishManners(const Game *g) {
    // After a final fractional preview (e.g. 90 Hz) complete the
    // people from the start of this tick. Other animals keep their
    // latest sample until they are visible again.
    if (history.pending && history.area == g->p.area && history.slot == g->slot &&
        history.pose == g->poseTime && history.page == g->page)
        memcpy(memories, history.people, sizeof memories);
    history.pending = false;
}

bool dfTravelerDue(const Game *g) {
    return !memories[0].known || memories[0].area != g->p.area || memories[0].seen != g->poseTime;
}
#endif

void appleMannersSample(const Game *g) {
    bool same = history.pending && history.area == g->p.area && history.slot == g->slot &&
                history.pose == g->poseTime && history.page == g->page;
    if (same) {
        memcpy(memories,history.people,sizeof memories);
        memcpy(settling,history.turns,sizeof settling);
    }
    history.pending = appleDisplay.poseBack>0;
    if (history.pending && !same) {
        memcpy(history.people,memories,sizeof memories);
        memcpy(history.turns,settling,sizeof settling);
        history.area = g->p.area;
        history.slot = g->slot;
        history.pose = g->poseTime;
        history.page = g->page;
    }
}
#endif
static Settling *settler(const Game *g, int key, float goal, int *ticks) {
    Settling *old = settling;
    for (int i = 0; i < COUNT(settling); i++) {
        Settling *s = settling + i;
        bool stale = s->seen > g->poseTime || s->area != g->p.area;
        if (s->key == key && !stale && s->seen) {
            *ticks = g->poseTime - s->seen;
            if (*ticks > FORGET)
                s->value = goal, *ticks = 0;
            s->seen = g->poseTime;
            return s;
        }
        if (stale)
            s->seen = 0;
        if (s->seen < old->seen)
            old = s;
    }
    *old = (Settling){key, g->p.area, g->poseTime, goal};
    *ticks = 0;
    return old;
}
float turnTo(const Game *g, int key, float goal) {
    int ticks;
    Settling *s = settler(g, key, goal, &ticks);
    for (int i = 0; i < ticks; i++)
        s->value += clamp(remainderf(goal - s->value, 2 * PI) * .3f, -.15f, .15f);
    return s->value = remainderf(s->value, 2 * PI);
}
float easeTo(const Game *g, int key, float goal, float rate) {
    int ticks;
    Settling *s = settler(g, key, goal, &ticks);
    return s->value += clamp(goal - s->value, -rate * ticks, rate * ticks);
}
V beholder = {1e6f, 0, 1e6f};
float noticing(V at, float angle, float t) {
    float dx = beholder.x - at.x, dz = beholder.z - at.z, far = dx * dx + dz * dz;
    if (far > 90 || far < .2f)
        return 0;
    // They look, and look away again, and look. Nobody wrings their own neck.
    float off = remainderf(atan2f(dx, dz) - angle, 2 * PI), care = clamp(.6f + 1.6f * sinf(t * .53f), 0, 1);
    return clamp(off, -.85f, .85f) * care * clamp((9.5f - sqrtf(far)) * .4f, 0, 1) * clamp((2.6f - fabsf(off)) * 1.6f, 0, 1);
}
// Each person has three of these, and they don't come round in the same order.
static void habit(Manners *o, int key, int now) {
    static const uint8_t ways[][3] = {
        {ON_HIPS, HEAD_SCRATCH, FAR_LOOK},       {HANDS_TOGETHER, CHIN_REST, BIG_STRETCH},
        {ON_HIPS, FAR_LOOK, BIG_STRETCH},        {HANDS_TOGETHER, HEAD_SCRATCH, ON_HIPS},
        {CHIN_REST, ON_HIPS, HEAD_SCRATCH},      {FAR_LOOK, HANDS_TOGETHER, CHIN_REST},
        {BIG_STRETCH, HANDS_TOGETHER, ON_HIPS}};
    static const short lasts[] = {0, 0, 300, 340, 130, 170, 150, 230};
    int round = 560 + 47 * (key % 6), t = now + key * 137, turn = t / round;
    int kind = ways[key % COUNT(ways)][(turn * 2 + key) % 3], age = t % round - 120;
    if (age <= 0 || age >= lasts[kind])
        return;
    o->habit = kind;
    o->age = age * DT;
    o->weight = ease(age / 26.f) * ease((lasts[kind] - age) / 30.f);
}
static void settle(Manners *o, int key, float t) {
    // Weight goes onto one leg, stays there, and thinks better of it.
    float shift = sinf(t * .37f + key * 1.9f);
    o->sway = clamp(shift * 2.6f, -1, 1);
}
Manners mannersOf(const Game *g, int key, V at, float goal, bool turns, bool near) {
    Memory *m = moment(g, key, at, goal, turns);
    float left = remainderf(goal - m->face, 2 * PI);
    // Round first, and then hello
    if (near && !m->near && fabsf(left) < .5f) {
        if (g->poseTime - m->waved > WAVE_AGAIN)
            m->waved = g->poseTime;
        m->near = true;
    } else if (!near)
        m->near = false;
    Manners o = {.face = m->face, .who = key, .foot = m->foot, .talking = speakingFrom(g, at)};
    o.carry = m - memories + 1;
    o.pivot = m->spin < 0 ? -m->step : m->step;
    o.look = turns ? clamp(left, -.75f, .75f) : 0; // Eyes first
    settle(&o, key, g->poseTime * DT);
    if (key == CLERK_POSE && g->page == TALK && g->dialog == PLACE_SEAT + LAMP_SEAT &&
        g->roomVoice == 1 && !(g->p.table & (ANSWERED << 1))) {
        // Quill takes the hint. No cheery wave for the forty-one letters.
        o.habit = CHIN_REST;
        o.weight = ease((g->speaking - 48.f) / 41);
        o.nod += .18f * o.weight;
        return o;
    }
    // The five at the table and the two standing. Nod volunteers first.
    if (g->p.area == ROUND_ROOM && (g->p.table & ALL_ANSWERED) == ALL_ANSWERED &&
        (!(g->p.table & KING_UP) || g->kingRising) && !(g->p.table & DAWN_CAME) &&
        (key == VISITOR_POSE + YARA || key == VISITOR_POSE + SEDGE || key == CLERK_POSE || key == BAKER_POSE ||
         (key >= GUEST_POSE + GLASS_SEAT && key <= GUEST_POSE + HAMMER_SEAT))) {
        int delay = key == GUEST_POSE + LAMP_SEAT ? 0 : 30 + key % 19;
        float weight = ease((OFFER_TICKS - g->offerLeft - delay) / 38.f);
        if (g->kingRising)
            weight *= 1 - ease(g->speaking / 43.f);
        if (weight > 0) {
            o.habit = OFFER_HELP;
            o.weight = weight;
        }
        return o;
    }
    int age = g->poseTime - m->waved;
    if (!o.talking && age >= 0 && age < WAVE_TICKS) {
        o.habit = WAVING;
        o.age = age * DT;
        o.weight = ease((age - 8) / 18.f) * ease((WAVE_TICKS - age) / 22.f);
        o.nod = .12f * o.weight;
    } else if (!o.talking)
        habit(&o, key, g->poseTime);
    return o;
}
Manners idleManners(const Game *g, V at, float face) {
    Memory *m = moment(g, -1, at, face, false);
    bool busy = g->stride > .02f || g->attack || g->shield || g->dodge || g->y > 0 || g->fight.hurtTime || g->page != PLAY;
    if (busy)
        m->still = 0;
    Manners o = {.face = face, .carry = m - memories + 1};
    float rested = ease((m->still - 150) / 90);
    if (rested <= 0)
        return o;
    settle(&o, 3, m->still * DT);
    o.sway *= rested;
    o.look = rested * .3f * sinf(m->still * DT * .7f);
    if (m->still > 420)
        habit(&o, 2, (int)m->still);
    return o;
}
void withManners(Pose *p, const Manners *m) {
    float calm = 1 - fabsf(m->pivot);
    p->pivot = m->pivot;
    p->foot = m->foot;
    p->sway = m->sway * calm;
    p->look += m->look;
    p->nod += m->nod;
    p->habit = m->habit;
    p->carry = poseMemory(m->carry) ? m->carry : 0;
    p->habitAge = m->age;
    p->habitWeight = m->weight;
    float w = m->weight, t = m->age;
    switch (m->habit) {
    case OFFER_HELP:
        p->talking = false; // The arm takes over from the conversational gestures.
        break;
    case HEAD_SCRATCH:
        p->tilt += .16f * w;
        p->nod += .07f * w;
        break;
    case FAR_LOOK:
        p->look += w * .34f * sinf(t * 1.7f);
        p->nod -= .06f * w;
        break;
    case BIG_STRETCH:
        p->nod -= .26f * w;
        p->lean -= .1f * w;
        p->push += .3f * w;
        break;
    case CHIN_REST:
        p->tilt -= .1f * w;
        p->nod += .09f * w;
        break;
    case ON_HIPS:
        p->lean -= .035f * w;
        break;
    }
}
// A wave or change of mind should settle gradually. A keyed attack
// already has its own acceleration and follow-through. Filtering it again
// can leave a bow still drawing when the arrow has reached its target.
// Keep sampling the hands so the next idle frame starts where they ended.
static bool timedPose(const Memory *m, const Pose *p) {
    return m->key == -1 && (p->attacking || p->guard || p->fold || p->recover);
}
void softenPose(Pose *p) {
    Memory *m = poseMemory(p->carry);
    if (!m)
        return;
    float *now[] = {&p->turn, &p->look, &p->nod, &p->tilt, &p->lean, &p->roll};
#if defined(__APPLE__)
    float ticks = timedPose(m,p) ? -1 : (m->seen-m->posed)+m->bodyBack-appleDisplay.poseBack;
    m->bodyBack = appleDisplay.poseBack;
#else
    int ticks = timedPose(m, p) ? -1 : m->seen - m->posed;
#endif
    for (int i = 0; i < COUNT(now); i++) {
        float v = *now[i];
        if (ticks < 0 || ticks > FORGET)
            m->rest[i] = m->speed[i] = 0;
        else if (ticks) {
            float step = v - m->raw[i], usual = m->speed[i] * ticks;
            if (fabsf(step - usual) > .024f * ticks) { // Whatever that was, it wasn't moving there
                m->rest[i] -= step - usual;
#if defined(__APPLE__)
                // Retire the old velocity once. Otherwise stopping a fast
                // stride keeps injecting the same offset on every idle tick.
                m->speed[i] = 0;
#endif
            } else
                m->speed[i] = step / ticks;
            m->rest[i] *= powf(.9f, ticks);
        }
        m->raw[i] = v;
        *now[i] = v + m->rest[i];
    }
    m->posed = m->seen;
}
void softenHands(Joint *j, const Pose *p) {
    Memory *m = poseMemory(p->carry);
    if (!m)
        return;
#if defined(__APPLE__)
    bool timed = timedPose(m,p);
#ifdef DF_IOS_PORT
    // A running arm can change speed by more than the threshold
    // for a sudden gesture. Its drive is already continuous in phase.
    timed |= p->walk && p->stride > .02f;
#endif
    float ticks = timed ? -1 : (m->seen-m->handed)+m->handsBack-appleDisplay.poseBack;
    m->handsBack = appleDisplay.poseBack;
#ifdef DF_IOS_PORT
    // A guest entering the frustum may already be mid-gesture.
    // Estimate the initial speed from two samples before judging
    // acceleration. A true discontinuity still needs the filter.
    bool initial=m->firstHand;
    if (ticks!=0) m->firstHand=!timed && (ticks<0 || ticks>FORGET);
#endif
#else
    int ticks = timedPose(m, p) ? -1 : m->seen - m->handed;
#endif
    for (int k = 0; k < 2; k++) {
        float s = k ? 1 : -1;
        V now = transform(j + ELBOW_L + k, (V){s * .285f, .677f, .094f});
        V at = localVector(j + RIBS, addV(now, scaleV(j[RIBS].pos, -1)));
        if (ticks < 0 || ticks > FORGET)
            m->over[k] = m->pace[k] = (V){0};
        else if (ticks) {
            V step = addV(at, scaleV(m->hand[k], -1)), odd = addV(step, scaleV(m->pace[k], -ticks));
            float change=.045f;
#ifdef DF_IOS_PORT
            if (initial) change=.085f;
#endif
            if (hypotf(hypotf(odd.x, odd.y), odd.z) > change * ticks) {
                m->over[k] = addV(m->over[k], scaleV(odd, -1));
#if defined(__APPLE__)
                m->pace[k] = (V){0};
#endif
            } else
                m->pace[k] = scaleV(step, 1.f / ticks);
            m->over[k] = scaleV(m->over[k], powf(.9f, ticks));
        }
        m->hand[k] = at;
        V o = m->over[k];
        if (hypotf(hypotf(o.x, o.y), o.z) < .003f || (p->role == SHEPHERD && k))
            continue;
        reachHand(j, k, addV(at, o), (V){s * .8f, -.8f, -.6f}, 0);
        if (p->talking ? k == p->hand : k == helloHand(p)) {
            V then = transform(j + ELBOW_L + k, (V){s * .285f, .677f, .094f});
            j[SIGNING].pos = addV(j[SIGNING].pos, addV(then, scaleV(now, -1)));
        }
    }
    m->handed = m->seen;
}
// Len keeps his right hand on the crook even in a chair. Pose the
// same palm that body() opens and softenHands() carries along.
static int wavingHand(const Pose *p) {
    return p->role != SHEPHERD && !p->weapon && !p->guard;
}
int helloHand(const Pose *p) {
    if (p->talking)
        return -1;
    if (p->habit == WAVING || p->habit == OFFER_HELP)
        return p->habitWeight > .25f ? wavingHand(p) : -1;
    if (p->role < 0 || p->offDuty || p->activity || p->welcome < .25f)
        return -1;
    switch (p->role) { // Everybody else has their hands full
    case SHEPHERD:
        return 0;
    case KEEPER:
    case STRANGER:
    case PIP:
    case TRADER:
    case AMA:
    case ORLA:
    case HOBB:
    case IRIS_WAIN:
        return 1;
    }
    return -1;
}
void helloPalm(Joint *j, int k, float swing) {
    float s = k ? 1 : -1;
    Joint *open = j + SIGNING;
    rotateJoint(open, j + RIBS, (V){0}, .093f, .081f * s, s * (.05f + .4f * swing));
    open->x = scaleV(open->x, s);
    V at = transform(j + PALM_L + k, (V){s * .285f, .677f, .094f});
    open->pos = addV(at, scaleV(open->y, -.051f));
}
// Carry the hand from wherever the arm has already been put, so that nothing
// jumps when somebody thinks of something to do with it.
void mannerHand(Joint *j, const Pose *p, int k) {
    float w = p->habitWeight, t = p->habitAge, s = k ? 1 : -1;
    if (w <= .001f || p->talking)
        return;
    bool right = p->weapon == 0 && !p->guard; // The one you'd do things with
    bool lead = right ? k == 1 : k == 0;
    V to, pole = {s, -.7f, -.6f};
    float wrist = 0;
    switch (p->habit) {
    case OFFER_HELP:
        if (k != wavingHand(p))
            return;
        to = (V){s * .46f, 1.79f, .18f};
        wrist = s * .15f;
        break;
    case WAVING:
        if (k != wavingHand(p))
            return;
        to = (V){s * (.5f + .13f * sinf(t * 11)), 1.56f, .2f};
        wrist = s * .2f;
        break;
    case ON_HIPS:
        to = (V){s * .262f, .872f, .13f};
        pole = (V){1.1f * s, -.36f, -.62f};
        wrist = -.24f * s;
        break;
    case AT_LIPS: // A whistle, or the end of a horn
        to = (V){s * .045f, 1.17f - .035f * s, .33f - .03f * s};
        pole = (V){s * .9f, -.8f, -.3f};
        wrist = -.3f * s;
        break;
    case HANDS_TOGETHER:
        to = (V){s * .07f, .93f + .02f * s, .3f};
        pole = (V){s * .6f, -1, -.6f};
        wrist = -.5f * s;
        break;
    case HEAD_SCRATCH:
        if (!lead)
            return;
        to = (V){s * (.25f + .018f * sinf(t * 15)), 1.61f, .0f};
        pole = (V){s, -.2f, .35f};
        break;
    case FAR_LOOK:
        if (!lead)
            return;
        to = (V){s * .17f, 1.61f, .27f};
        pole = (V){s, -.25f, .1f};
        wrist = s * .9f;
        break;
    case BIG_STRETCH:
        to = (V){s * (.36f + .05f * sinf(t * 2)), 1.71f, .03f};
        pole = (V){s, .1f, .2f};
        break;
    case CHIN_REST:
        if (lead) {
            to = (V){s * .075f, 1.36f, .27f};
            pole = (V){s * .5f, -1, .1f};
        } else {
            to = (V){s * .02f, 1.02f, .27f};
            pole = (V){s * .8f, -.8f, -.2f};
        }
        break;
    default:
        return;
    }
    if (!right && (k || p->weapon == BOW || p->habit == BIG_STRETCH || p->habit == HANDS_TOGETHER || p->habit == CHIN_REST))
        return; // Holding something
    V now = transform(j + ELBOW_L + k, (V){s * .285f, .677f, .094f});
    V from = localVector(j + RIBS, addV(now, scaleV(j[RIBS].pos, -1)));
    reachHand(j, k, addV(scaleV(from, 1 - w), scaleV(to, w)), pole, wrist * w);
    if (p->habit == WAVING || p->habit == OFFER_HELP)
        helloPalm(j, k, p->habit == WAVING ? sinf(t * 11) : 0);
}
