#include "game.h"
#include "hoofbeat.h"

// Distance travelled in one complete left-right cycle. At full speed
// lengthen the stride instead of playing a walk at twice its tempo.
float strideDistance(float speed) {
    return .69f + .297f * clamp(speed, 0, 7.3f);
}

// Keep phase in lockstep with actual travel at partial stick deflection.
// A guarded sidestep gathers the trailing leg before the next push. Shorten
// contact at speed so that neither shoe has to cross the body centreline.
WalkCycle walkCycle(float speed, float effort, float side, float forward) {
    float run = clamp((speed - 1.6f) / 5.7f, 0, 1);
    float strength = clamp(effort * 2.76f, 0, 1);
    float lateral = side * side;
    float reverse = fmaxf(0, -forward);
    float distance =
        strideDistance(speed) * sqrtf(strength) * (1 - .238f * lateral - .137f * reverse * reverse);
    float support = (.575f - .316f * run) * (1 - .237f * lateral);
    // The outside foot moves twice as far across the hips. Reserve a
    // little reach for the fore-aft stagger as it turns into a sidestep.
    float travel = distance * support * sqrtf(1 + 3 * lateral);
    float limit = .857f - .113f * fabsf(side);
    if (travel > limit)
        support *= limit / travel;
    return (WalkCycle){distance, support};
}

float strolling(float pace) {
    return clamp(pace * .176f, 0, 1.19f);
}
float strollOn(float phase, float step, float pace) {
    WalkCycle cycle = walkCycle(pace, strolling(pace), 0, 1);
    return fmodf(phase + step * 2 * PI / fmaxf(.04f, cycle.distance), 2 * PI);
}

GroundStep soleStep(float clock, float pace, float effort, float dir, int sign) {
    float strength = clamp(effort * 2.76f, 0, 1);
    float speed = pace > .1f ? pace : effort * 5.67f;
    float run = clamp((speed - 1.6f) / 5.7f, 0, 1);
    float cycle = clock / (2 * PI) + (sign < 0 ? .5f : 0);
    float phase = cycle - floorf(cycle);
    float side = sinf(dir), forward = cosf(dir);
    WalkCycle stride = walkCycle(speed, effort, side, forward);
    float support = stride.support;
    float extent = stride.distance * support * .5f;
    float sweep = 0, height = 0, heel = 0;
    if (phase <= support) {
        // The planted sole travels exactly the distance covered by the hips.
        sweep = extent * (1 - 2 * phase / support);
        heel = clamp(phase / support - .784f, 0, 1) * 1.1f * run;
    } else {
        float v = (phase - support) / (1 - support), arc = sinf(PI * v);
        sweep = extent * (2 * v * v * (3 - 2 * v) - 1);
        height = arc * (.114f + run * (.34f - .264f * v));
        heel = (.231f * run * (1 - v) + (.261f + .68f * run) * sinf(2 * PI * v) * arc) * strength;
    }
    float x = sign * (.163f - .046f * strength), z = sign * -.049f * (1 - strength);
    float facing = sign * .138f * (1 - strength);

    // A wider base on a shuffle makes room for the other shoe. A
    // stagger along the bow line and a turned-out toe carry the weight.
    float across = fabsf(side), open = extent * across;
    x += sign * open + side * sweep;
    z += forward * sweep - sign * across * .071f * strength;
    facing += side * .252f * strength + sign * .054f * across * strength;
    height *= sqrtf(strength) * (1 - .224f * across);
    heel *= .31f + .69f * forward;
    if (forward < 0)
        heel -= .177f * forward * height;
    return (GroundStep){x, z, height, heel, facing};
}

// A new direction is allowed to change travel immediately. On the first
// few ticks of a hard reversal the trailing ankle has to catch up with
// the new step, not teleport from one end of its arc to the other.
static GroundStep gather(GroundStep from, GroundStep goal, float speed) {
    float cap = .051f + .022f * speed;
    float dx = goal.x - from.x, dz = goal.z - from.z;
    float distance = dist(dx, dz);
    if (distance > cap) {
        goal.x = from.x + dx * cap / distance;
        goal.z = from.z + dz * cap / distance;
        goal.lift = fmaxf(goal.lift, clamp(.42f * (distance - cap), 0, .111f));
    }
    goal.lift = from.lift + clamp(goal.lift - from.lift, -cap * .68f, cap * .68f);
    goal.toe = from.toe + clamp(goal.toe - from.toe, -.12f, .12f);
    goal.heel = from.heel + clamp(goal.heel - from.heel, -.16f, .16f);
    return goal;
}

// A pair of damped springs keep the loose cloth moving for a moment as
// the traveler changes direction. Axes are in the traveler's local frame.
static void mantle(Game *g) {
    Locomotion *m = &g->gait;
    float side = sinf(m->heading - g->face) * clamp(.32f * m->speed, 0, 1);
    float lateral = clamp(-side * .837f + m->turn * .479f, -1, 1);
    float drive = clamp(.21f * m->speed + .133f * fabsf(g->vy) + .27f * fabsf(side), 0, 1);
    if (g->dodge)
        drive = 1;
    m->flutter.x = .762f * m->flutter.x + .066f * (lateral - m->swish.x);
    m->flutter.z = .719f * m->flutter.z + .048f * (drive - m->swish.z);
    m->swish.x = clamp(m->swish.x + m->flutter.x, -1.19f, 1.19f);
    m->swish.z = clamp(m->swish.z + m->flutter.z, -.1f, 1.12f);
}
void settleSteps(Game *g) {
    mantle(g);
    settleMount(g);
    Locomotion *m = &g->gait;
    if (g->p.riding || g->dodge || g->y || g->page != PLAY) {
        m->steps = false;
        return;
    }
    if (!m->steps && !g->stride)
        return;
    bool done = !g->stride;
    float direction = m->heading - g->face;
    for (int i = 0; i < 2; i++) {
        int s = i ? 1 : -1;
        GroundStep prev = m->steps ? m->shoe[i] : soleStep(0, 0, 0, 0, s);
        GroundStep to = soleStep(g->walk, m->speed, g->stride, direction, s);
        m->shoe[i] = gather(prev, to, m->speed);
        GroundStep *at = m->shoe + i;
        if (fabsf(at->x - to.x) + fabsf(at->z - to.z) + fabsf(at->toe - to.toe) +
                fabsf(at->heel - to.heel) + fabsf(at->lift - to.lift) >
            .001f)
            done = false;
    }
    m->steps = !done;
}
