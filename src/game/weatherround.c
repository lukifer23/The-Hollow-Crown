#include "game.h"
#include <stdio.h>
#include <string.h>

// Flying the Weather Round. Going down gives you speed, and going up spends
// it. Point yourself with the stick, or tap the D-pad and they'll take you.
static float far(const WindTrip *t, WindSpot s) {
    const float d = dist(s.x - t->x, s.z - t->z);
    return dist(d, s.y - t->y);
}
float roundFloor(float x, float z) { // Every heap's got a round top
    float y = 2.5f;
    for (int i = 0; i < CLOUD_HEAPS; i++) {
        const float *h = cloudHeaps[i], d = dist(x - h[0], z - h[2]) / (h[3] + 2);
        if (d < 1)
            y = fmaxf(y, 2.5f + (h[1] - 1) * sqrtf(1 - d * d));
    }
    return y;
}
bool goalOpen(const Save *p, int goal) { // Anything the D-pad can take you to
    if ((unsigned)goal >= WIND_GOALS)
        return false;
    if (goal == GO_SHUTTLE)
        return p->winds & LABEL_GOT;
    if (goal == GO_KITE)
        return (p->loft & (FURL_ASKED | FURL_FOUND)) == FURL_ASKED;
    if (goal == GO_LOFT)
        return p->loft & FURL_ASKED;
    if (goal == GO_ROOST)
        return roostBuilt(p);
    if (goal == GO_PEAK)
        return p->peak & PEAK_ASKED;
    return goal == GO_RACE || goal == GO_HOME || (goal == GO_CUPBOARD ? p->winds & LABEL_GOT << HANKY_LABEL : !(p->winds & (unsigned)LABEL_GOT << goal));
}
int nextGoal(const Save *p) {
    for (int i = 0; i < WIND_LABELS; i++)
        if (!(p->winds & (unsigned)LABEL_GOT << i))
            return i;
    if (carryingFurl(p))
        return GO_LOFT;
    if (p->tracked == Q_CROSS && goalOpen(p, GO_KITE))
        return GO_KITE;
    if (p->tracked == Q_CROSS && p->loft & FURL_HOME && !(p->loft & REEDS_SING))
        return GO_LOFT;
    if (p->peak & PEAK_ASKED && !(p->peak & BOOM_CALM))
        return GO_PEAK;
    return p->winds & SKY_PICKED && !(p->winds & WINDS_TOLD) ? GO_HOME : GO_CUPBOARD;
}
// Once round, from the balloon and back to it.
static WindSpot corner(int k) {
    return k <= 0 || k > RACE_RINGS ? windGate : windRings[k - 1];
}
int courseGates(int course) {
    return course == SHUTTLE_RUN ? SHUTTLES : RACE_RINGS;
}
WindSpot coursePost(int course, int post) {
    if (course == SHUTTLE_RUN)
        return shuttle[post > 0 && post <= SHUTTLES ? post : 0];
    return corner(post);
}
int targetTime(int course) {
    return course == SHUTTLE_RUN ? 14 * 60 : 13 * 60;
}
void raceTime(char *s, size_t size, int ticks) {
    if (ticks <= 0 || ticks > BEST_LIMIT)
        snprintf(s, size, "--");
    else
        snprintf(s, size, "%d:%02d.%02d", ticks / 3600, ticks / 60 % 60, ticks % 60 * 100 / 60);
}
float raceLength(void) {
    float sum = 0;
    for (int k = 0; k <= RACE_RINGS; k++) {
        const WindSpot a = corner(k), b = corner(k + 1);
        sum += dist(dist(b.x - a.x, b.z - a.z), b.y - a.y);
    }
    return sum;
}
WindSpot geeseAt(float flown, float *yaw) {
    for (int k = 0; k <= RACE_RINGS; k++) {
        const WindSpot a = corner(k), b = corner(k + 1);
        const float leg = dist(dist(b.x - a.x, b.z - a.z), b.y - a.y);
        if (flown <= leg || k == RACE_RINGS) {
            const float u = clamp(flown / leg, 0, 1), lift = 2.2f * sinf(PI * u); // Round the outside of the rings, politely
            if (yaw)
                *yaw = atan2f(b.x - a.x, b.z - a.z);
            return (WindSpot){a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u + lift, a.z + (b.z - a.z) * u};
        }
        flown -= leg;
    }
    return windGate;
}
WindSpot goalSpot(const Game *g) { // What the arrow's pointing at
    const WindTrip *t = &g->winds;
    if (t->peak.here)
        return peakSpot(g);
    if (t->racing)
        return coursePost(t->racing, t->ring + 1);
    if (t->goal == GO_LOFT && carryingFurl(&g->p) && !t->direct && t->lee < 2)
        return leePosts[t->lee];
    return windGoals[t->goal];
}
void leaveHill(Game *g) {
    WindTrip *t = &g->winds;
    const int hello = t->hello, again = t->again;
    *t = (WindTrip){.pick = lastFlyer(&g->p), .x = windStart.x, .y = windStart.y, .z = windStart.z, .speed = 8, .climb = 3, .goal = nextGoal(&g->p), .hello = hello, .again = again};
    g->page = ROUND_PAGE;
    g->notice = 0;
    g->sound = DOWNSTROKE;
    if (!completed(&g->p, Q_WINDS))
        leadQuest(g, Q_WINDS);
}
void landHome(Game *g) {
    enter(g, HOP_HILL, 4.4f, 3.4f);
    g->p.yaw = g->face = PI;
    g->page = PLAY;
    g->winds.aboard = 0;
    g->winds.racing = 0;
    g->winds.peak.here = false;
    g->sound = LAND;
    g->save = 1;
}
static void found(Game *g, int who) { // And there's a label on it
    static const char *const said[] = {"One of the geese was wearing it   /   SUN", "Two hedgehogs, and it's been pinning the blanket   /   RAIN", "Wobble was holding on to it, very tightly   /   SNOW", "Hanky's been blowing on it   /   FOG"};
    Save *p = &g->p;
    p->winds |= (unsigned)LABEL_GOT << who;
    gainExperience(p, 20);
    train(g, EXPLORING, 1);
    leadQuest(g, Q_WINDS);
    g->winds.aboard |= 1u << who;
    g->save = 1;
    g->sound = BELL;
    note(g, said[who]);
}
// The two races have the same controls. A trip back to a post turns
// this lap into practice. Starting over at the line starts a fresh clock.
static void startRun(Game *g, int course) {
    WindTrip *t = &g->winds;
    t->racing = t->course = course;
    t->ring = t->clock = t->rest = t->missed = t->done = 0;
    t->flown = 0;
    t->closest = 1000;
    t->practice = t->won = t->best = false;
    g->sound = CHIME;
    note(g, course == GEESE_RUN ? "Nobody's told the geese it's a race   /   GO!"
                                : "Through the twin flags, high and low   /   GO!");
}
static void retry(Game *g, bool fromStart) {
    WindTrip *t = &g->winds;
    if (fromStart)
        startRun(g, t->course);
    else {
        t->practice = true;
        note(g, "Practice now. R starts a fresh clock.");
    }
    t->goal = t->course == GEESE_RUN ? GO_RACE : GO_SHUTTLE;
    WindSpot a = coursePost(t->course, t->ring), b = coursePost(t->course, t->ring + 1);
    t->x = a.x, t->y = a.y, t->z = a.z;
    t->yaw = atan2f(b.x - a.x, b.z - a.z);
    t->turn = t->climb = t->swoop = t->orbit = t->bank = t->dive = 0;
    t->loop = t->flap = t->boing = t->missed = 0;
    t->drift = t->gust = t->near = t->hold = t->rushed = 0;
    t->closest = 1000;
    t->speed = 8;
    g->sound = CHIME;
}
static void race(Game *g) {
    WindTrip *t = &g->winds;
    t->done -= t->done > 0;
    if (!t->racing) {
        if ((t->goal == GO_RACE || t->goal == GO_SHUTTLE) && !t->done &&
            far(t, windGoals[t->goal]) < 5.5f)
            startRun(g, t->goal == GO_RACE ? GEESE_RUN : SHUTTLE_RUN);
        return;
    }
    if (t->clock <= BEST_LIMIT)
        t->clock++;
    int course = t->racing;
    if (course == GEESE_RUN) {
        // Half way round there's a view, and they always stop for it.
        const float length = raceLength();
        if (t->flown >= .5f * length && t->rest < GEESE_REST)
            t->rest++;
        else
            t->flown = fminf(length, t->flown + 10.6f * DT);
    }
    const WindSpot q = coursePost(course, t->ring + 1);
    const float d = far(t, q);
    const bool through = course == GEESE_RUN ? d <= 5.5f
                         : dist(q.x - t->x, q.z - t->z) <= 4.9f && fabsf(q.y - t->y) <= 3.8f;
    if (!through) {
        // Getting further from a close approach is a miss. The gate stays
        // live, so riders can bank back without using the practice button.
        t->missed -= t->missed > 0;
        if (t->closest < 13 && d > t->closest + 1.1f && !t->missed) {
            t->missed = 180;
            t->closest = 1000;
            g->sound = TONE_LOW;
        }
        t->closest = fminf(d, t->closest);
        return;
    }
    t->closest = 1000;
    t->missed = 0;
    if (t->ring < courseGates(course)) {
        t->ring++;
        t->swoop = fminf(t->swoop + 2.5f, 12);
        g->sound = t->ring % 2 ? TONE_HIGH : TONE_TOP;
        return;
    }
    t->won = !t->practice && (course == GEESE_RUN ? t->flown < raceLength() : t->clock <= targetTime(course));
    t->racing = 0;
    t->done = 420;
    unsigned *best = course == GEESE_RUN ? &g->p.gooseTime : &g->p.shuttleTime;
    if (!t->practice && t->clock <= BEST_LIMIT && (!*best || (unsigned)t->clock < *best)) {
        *best = t->clock;
        t->best = true;
        g->save = 1;
    }
    if (course == GEESE_RUN && t->won && !(g->p.winds & GEESE_BEATEN)) {
        g->p.winds |= GEESE_BEATEN;
        g->save = 1;
    }
    if (course == GEESE_RUN && !(g->p.winds & LABEL_GOT << RACE_LABEL))
        found(g, RACE_LABEL); // Everyone finishing, even with a retry, gets the story.
    else {
        g->sound = BELL;
        note(g, t->practice ? "All the way round   /   Practice"
                : course == SHUTTLE_RUN ? (t->won ? "Faster than the shuttle!" : "You wove the wind into a ribbon.")
                : t->won ? "And the geese are still coming!" : "The geese say it's lovely, isn't it?");
    }
    t->goal = nextGoal(&g->p);
}
static void help(Game *g) { // Come up slowly, and hold steady
    WindTrip *t = &g->winds;
    t->near = 0;
    t->rushed -= t->rushed > 0;
    for (int i = BLANKET_LABEL; i <= HANKY_LABEL; i++) {
        if (g->p.winds & (unsigned)LABEL_GOT << i || far(t, windGoals[i]) > 8)
            continue;
        t->near = i + 1;
        if (far(t, windGoals[i]) > 5.5f)
            continue;
        if (fabsf(t->speed) > 6.5f) {
            t->rushed = 60;
            t->hold = 0;
        } else if (++t->hold >= STEADY_FOR) {
            t->hold = 0;
            found(g, i);
            t->goal = nextGoal(&g->p);
            t->steer = false;
        }
        return;
    }
    t->hold = 0;
}
static void steer(Game *g, Cmd c) {
    WindTrip *t = &g->winds;
    const Flyer *f = flyers + lastFlyer(&g->p);
    const bool there = t->peak.here;
    if (there)
        peakSteer(g, c);
    const int d = there ? 0 : !!(c.hit & RIGHT) - !!(c.hit & LEFT);
    if (d) {
        t->done = 0;
        if (t->racing) {
            t->racing = t->missed = t->course = 0;
            note(g, "Off the clock   /   Back to either start to race");
        }
        do
            t->goal = (t->goal + d + WIND_GOALS) % WIND_GOALS;
        while (!goalOpen(&g->p, t->goal));
        t->steer = true;
        g->sound = UI;
    }
    if (!there && !t->racing && t->goal == GO_LOFT && carryingFurl(&g->p) &&
        t->lee < 2 && c.hit & R) {
        t->direct = !t->direct;
        g->sound = UI;
        note(g, t->direct ? "Straight across   /   Watch the streamers" : "The white flags   /   Out of the wind");
    }
    if (c.hit & UP)
        t->steer = true;
    if (fabsf(c.x) > .2f || fabsf(c.z) > .5f || c.held & (Y | B))
        t->steer = false;
    if (c.hit & A && !t->flap && !there && t->near != GO_KITE + 1) {
        t->flap = FLAP_TICKS;
        t->swoop = fminf(t->swoop + 4, 12);
        g->sound = DOWNSTROKE;
    }
    if (c.hit & X && !t->loop) {
        t->loop = LOOP_TICKS;
        g->sound = WHIRL;
    }
    float turn = clamp(c.x, -1, 1) * f->turn, climb = (!!(c.held & Y) - !!(c.held & B)) * f->climb;
    float speed = f->fast * (c.z < -.1f ? fmaxf(0, .55f + .75f * c.z) : .55f + .45f * clamp(c.z, 0, 1));
    if (c.held & SPRINT)
        speed = f->fast * 1.25f;
    if (t->steer) {
        const WindSpot s = goalSpot(g);
        const float dx = s.x - t->x, dz = s.z - t->z, d2 = dist(dx, dz), angle = remainderf(atan2f(dx, dz) - t->yaw, 2 * PI);
        const bool through = there ? t->peak.goal == AT_PEAK_HOME : t->racing || t->goal == GO_SHUTTLE || t->goal == GO_LOFT || t->goal == GO_CUPBOARD || t->goal == GO_HOME || t->goal == GO_ROOST || t->goal == GO_RACE;
        turn = d2 > 1.5f ? clamp(angle * .2f, -f->turn, f->turn) : 0;
        speed = f->fast * (t->racing ? 1 : .82f) * clamp(1.3f - fabsf(angle), .2f, 1); // No hurry, unless there are geese
        if (!through)
            speed = fminf(speed, fmaxf(0, d2 - 3.5f) * 1.6f), t->swoop *= d2 < 16 ? .9f : 1;
        climb = clamp((s.y - t->y) * 1.6f, -f->climb, f->climb);
    }
    t->turn += clamp((turn - t->turn) * .2f, -.006f, .006f);
    t->yaw = remainderf(t->yaw + t->turn, 2 * PI);
    t->climb += clamp((climb + (t->flap ? 2.5f : 0) - t->climb) * .13f, -.7f, .7f);
    // The swoop. Down fills it up, and it runs out by itself.
    t->swoop = clamp(t->swoop - t->climb * (t->climb < 0 ? .95f : .5f) * DT, 0, 12);
    t->swoop *= .991f;
    t->speed += clamp((speed + (t->steer && !t->racing ? .15f : 1) * t->swoop - t->speed) * .1f, -.5f, .6f);
    const WindSpot before = {t->x, t->y, t->z};
    t->x += DT * t->speed * sinf(t->yaw), t->z += DT * t->speed * cosf(t->yaw), t->y += DT * t->climb;
    {
        // Wind on the east bank. At low speed and sheltered behind the
        // western ridge a rider can hover out of the stream.
        float drift = there ? peakGust(g) : g->p.winds & LABEL_GOT ? gustAt(t->x, t->z, t->y) : 0;
        const int gust = drift > .8f ? 1 : drift < -.8f ? -1 : 0;
        if (gust && gust != t->gust && !g->sound)
            g->sound = RUSTLE;
        t->gust = gust;
        t->drift += (drift - t->drift) * .13f;
        t->x += t->drift * DT;
    }
    const float r = dist(t->x, t->z);
    const float wide = there ? PEAK_WIDE : ROUND_WIDE;
    if (r > wide) { // The wind turns you round. It's very good about it
        t->x *= wide / r, t->z *= wide / r;
        t->yaw += clamp(remainderf(atan2f(-t->x, -t->z) - t->yaw, 2 * PI), -.03f, .03f);
    }
    float (*height)(float, float) = there ? peakFloor : roundFloor;
    const float ground = height(t->x, t->z);
    if (t->y < ground) {
        // A steep side can rise much faster than the dragon can climb.
        // Ease the horizontal advance until the whole step clears the
        // cloud. Pulling down mustn't dig in or teleport to its summit.
        const float reach = before.y + 14 * DT;
        if ((t->climb < -2.5f || ground > reach) && !t->boing)
            t->boing = BOING_TICKS, g->sound = LAND;
        if (ground > reach) {
            float lo = 0, hi = 1;
            const float dx = t->x-before.x, dz = t->z-before.z;
            for (int i = 0; i < 7; i++) {
                const float u = .5f*(lo+hi);
                if (height(before.x+u*dx, before.z+u*dz) <= reach)
                    lo = u;
                else
                    hi = u;
            }
            t->x = before.x+lo*dx, t->z = before.z+lo*dz;
            t->y = reach;
        } else
            t->y = ground;
        t->climb = fmaxf(t->climb, t->boing ? 6 : 0);
    }
    if (t->y > ROUND_TOP)
        t->y = ROUND_TOP, t->climb = fminf(t->climb, 0);
    t->bank += clamp((-t->turn * (12 + .5f * fabsf(t->speed)) - t->bank) * .12f, -.03f, .03f);
    t->dive += clamp((-t->climb * .055f - t->dive) * .12f, -.03f, .03f);
    t->orbit += clamp(((t->hold && fabsf(c.turn) < .2f ? .8f : clamp(c.turn, -1, 1) * 1.5f) - t->orbit) * .08f, -.06f, .06f);
}
void roundInput(Game *g, Cmd c) {
    if (g->winds.night.stage) {
        nightInput(g, c);
        return;
    }
    WindTrip *t = &g->winds;
    t->taken++;
    t->flap -= t->flap > 0;
    t->loop -= t->loop > 0;
    t->boing -= t->boing > 0;
    if (c.hit & (START | SELECT)) {
        landHome(g);
        return;
    }
    t->home = c.held & DOWN ? t->home + 1 : 0;
    if (t->home >= HOME_HOLD || (t->goal == GO_HOME && !t->peak.here && t->taken > 120 && far(t, windGoals[GO_HOME]) < 8)) {
        landHome(g);
        return;
    }
    if (!t->peak.here && ((t->racing && c.hit & L) || ((t->racing || t->done) && c.hit & R))) {
        retry(g, c.hit & R);
        return;
    }
    steer(g, c);
    if (t->peak.here) {
        peakTick(g);
        return;
    }
    race(g);
    if (t->racing)
        return;
    if (!goalOpen(&g->p, GO_KITE) || far(t, windGoals[GO_KITE]) >= 8)
        help(g);
    if (t->goal == GO_ROOST && roostBuilt(&g->p) && far(t, windGoals[GO_ROOST]) < 6.5f) {
        landRoost(g);
        return;
    }
    if (crossFlight(g, c))
        return;
    if (g->p.peak & PEAK_ASKED && far(t, windGoals[GO_PEAK]) < 7) {
        enterPeak(g);
        return;
    }
    if (far(t, windGoals[GO_CUPBOARD]) < 5.5f) {
        if (g->p.winds & LABEL_GOT << HANKY_LABEL) {
            enter(g, AIRING, 0, -3.2f);
            g->p.yaw = g->face = 0;
            g->page = PLAY;
            t->aboard = 0;
            t->racing = 0;
            g->sound = LAND;
            g->save = 1;
        } else if (!t->foggy) {
            t->foggy = 1;
            note(g, "It's all fog in there   /   Somebody little is crying, over to the east");
        }
    }
}
