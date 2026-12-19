#include "humanoid.h"

// All targets are local to the pelvis. Straight limbs point down in the
// author's bind pose. The bend plane follows a chosen direction (the pole).
static float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static V cross(V a, V b) {
    return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static V minus(V a, V b) {
    return (V){a.x - b.x, a.y - b.y, a.z - b.z};
}
static V unit(V v) {
    return scaleV(v, 1.f / sqrtf(fmaxf(dot(v, v), .0000001f)));
}

static void segment(Joint *j, const Joint *base, V hinge, V at, V end, V x) {
    V y = unit(minus(at, end));
    j->x = vector(base, x);
    j->y = vector(base, y);
    j->z = vector(base, cross(x, y));
    j->pos = minus(transform(base, at), vector(j, hinge));
}

void twoBones(Joint *upper, Joint *lower, const Joint *base, V hinge, V mid, V target, V pole,
              float length) {
    V line = minus(target, hinge);
    float a = hinge.y - mid.y, b = length;
    float d = clamp(sqrtf(dot(line, line)), fabsf(a - b) + .0001f, a + b - .0001f);
    V axis = dot(line, line) < 1e-7f ? (V){0, -1, 0} : unit(line);
    // Use a stable bend plane even when the goal passes through the
    // shoulder, or the pole and the forearm point in the same direction.
    V normal = cross(pole, axis);
    if (dot(normal, normal) < 1e-6f)
        normal = cross(fabsf(axis.z) < .8f ? (V){0, 0, 1} : (V){1, 0, 0}, axis);
    normal = unit(normal);
    V perp = cross(axis, normal);
    target = addV(hinge, scaleV(axis, d));
    float v = (d * d + a * a - b * b) / (2 * d);
    V knee = addV(hinge, addV(scaleV(axis, v), scaleV(perp, sqrtf(fmaxf(0, a * a - v * v)))));
    segment(upper, base, hinge, hinge, knee, normal);
    segment(lower, base, mid, knee, target, normal);
}

typedef struct {
    V at;
    float tilt, pivot, roll;
} Foot;

static Foot placement(const Pose *p, int sign) {
    float strength = clamp(p->stride * 2.76f, 0, 1);
    float speed = p->speed > .1f ? p->speed : p->stride * 5.67f;
    float run = clamp((speed - 1.6f) / 5.7f, 0, 1);
    float cycle = p->phase / (2 * PI) + (sign < 0 ? .5f : 0);
    float phase = cycle - floorf(cycle);
    float support = .575f - .316f * run;
    float extent = strideDistance(speed) * support * .5f;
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
    float x = sign * (.163f - .046f * strength),
          z = sign * (p->display ? .11f : -.049f) * (1 - strength);
    float facing = sign * .138f * (1 - strength);
    if (p->guard) {
        x += sign * .055f;
        z -= sign * .159f;
        facing += sign * .17f;
    }
    if (p->attacking && !p->airborne) {
        float opening = clamp(p->arms.sink * 7, 0, 1) * (1 - strength);
        float lead = p->weapon == BOW ? -1.f : 1.f;
        x += sign * .09f * opening;
        z += sign * .226f * lead * opening;
        facing += sign * .226f * opening;
    }
    x += sinf(p->direction) * sweep * strength;
    z += cosf(p->direction) * sweep * strength;
    height *= strength;
    if (p->evading) {
        x = sign * (.213f + .11f * fabsf(sinf(p->direction)));
        z = sign * .183f;
        height = heel = 0;
    } else if (p->airborne) {
        float k = clamp(.5f + .0833f * p->vertical, 0, 1), lead = sign * k;
        x = sign * .17f;
        z = lead * .24f - .109f * k;
        height = (sign > 0 ? .285f : .162f) * k;
        heel = (.28f + (sign < 0 ? .54f : .11f)) * k;
    } else if (p->skating) {
        x = sign * (.15f + .1f * strength);
        z = sign * .208f * strength;
        height = heel = 0;
    }
    float slope = clamp(p->grade.x * x + p->grade.z * z, -.14f, .14f);
    return (Foot){{x, .105f + slope + height + fmaxf(0, heel * .14f), z},
                  heel - atanf(p->grade.z),
                  facing,
                  atanf(p->grade.x)};
}

// Lower the pelvis to reach the lowest planted foot. On a slope the
// uphill knee flexes, while the downhill leg extends.
static float supportHeight(Foot f, int sign) {
    float dx = f.at.x - .12f * sign, dz = f.at.z;
    return f.at.y + sqrtf(fmaxf(.0064f, .694f * .694f - dx * dx - dz * dz)) - .806f;
}

static void leg(Joint *j, const Pose *p, int k, Foot f, float drop) {
    int s = k ? 1 : -1;
    float x = s * .12f;
    Joint *upper = j + THIGH_L + k, *lower = j + SHIN_L + k, *boot = j + BOOT_L + k;
    V hip = {x, .806f, 0}, knee = {x, .437f, 0}, ankle = {x, .111f, 0};
    if (p->seated) {
        rotateJoint(upper, j + WAIST, hip, -.947f, 0, .787f * s);
        rotateJoint(lower, upper, knee, 1.261f, 0, -.335f * s);
        rotateJoint(boot, lower, ankle, -.267f, 0, 0);
        return;
    }
    f.at.y -= drop;
    twoBones(upper, lower, j + WAIST, hip, knee, f.at, (V){.189f * s, 0, 1}, .326f);
    rotateJoint(boot, j + WAIST, ankle, f.tilt, f.pivot, f.roll);
    boot->pos = minus(transform(j + WAIST, f.at), vector(boot, ankle));
}

static void cloth(Joint *j, const Pose *p, float step) {
    float wind = .047f + .047f * sinf(2.96f * p->elapsed) + .253f * p->stride;
    float trail = wind + .108f * fabsf(step) + .316f * p->airborne + p->land * .21f;
    if (p->seated)
        trail += .62f;
    rotateJoint(j + CAPE, j + RIBS, (V){0, 1.31f, -.16f}, trail, -.109f * p->turnSpeed,
                .047f * step);
    float sway = .053f * p->breath - .252f * step + .29f * p->turnSpeed;
    rotateJoint(j + PLUME, j + NECK, (V){.043, 1.88, -.298}, wind + .073f * step * step, sway,
                -sway);
    rotateJoint(j + MANE, j + NECK, (V){0, 1.76, 0}, .32f * wind, .37f * sway, -.08f * sway);
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        rotateJoint(j + BRAID_L + k, j + NECK, (V){.237f * s, 1.647f, 0}, step * .13f * s,
                    -sway * .46f, .067f * s * p->stride);
        rotateJoint(j + HEM_L + k, j + CAPE, (V){0, .748f, -.361f}, wind * .41f + step * .226f * s,
                    -.092f * s * p->stride, .067f * s * wind + .116f * step);
    }
}

void skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    Joint *j = r->pose;
    float step = cosf(p.phase - .372f * PI) * p.stride;
    float bounce = -.016f - .028f * p.stride * cosf(2 * p.phase) + p.push * .012f;
    float drop = p.lift + bounce - .13f * p.land;
    Foot left = placement(&p, -1), right = placement(&p, 1);
    if (!p.seated) {
        float low = fminf(supportHeight(left, -1), supportHeight(right, 1));
        drop = fminf(drop, low);
    } else
        drop = p.lift;
    feet.y += drop * a->height;
    rootJoint(j + WAIST, feet, angle, a->height);
    j[WAIST].x = scaleV(j[WAIST].x, a->breadth);
    rotateJoint(j + RIBS, j + WAIST, (V){0, .883f, 0},
                p.lean + .019f * p.breath + .103f * p.push + .265f * p.land,
                p.turn - .149f * step - .132f * p.turnSpeed,
                p.roll - .05f * step - .163f * p.turnSpeed);
    rotateJoint(j + NECK, j + RIBS, (V){0, 1.39f, 0}, -.49f * p.lean - .032f * p.breath + p.nod,
                p.look - .63f * p.turn + .132f * step + .197f * p.turnSpeed,
                -p.roll * .46f + p.tilt);
    cloth(j, &p, step);
    leg(j, &p, 0, left, drop);
    leg(j, &p, 1, right, drop);
    poseArms(j, &p, step);
}
