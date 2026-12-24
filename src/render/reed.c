#include "animal.h"
#include "humanoid.h"

// The front paws touch down first and carry the chest until the haunches
// can take the weight. A bound is symmetric in the left/right pair.
static void paw(Joint *p, const Joint *base, int i, Point grade, float u, float stride, float reach,
                float lift, float drive, float height, float look) {
    bool hind = i >= 2;
    int side = (i & 1) ? 1 : -1;
    float x = side * (hind ? .184f : .1f), z = hind ? -.191f : .08f;
    V start = {x, hind ? .276f : .239f, z}, ankle = {x, .075f, z};
    float window = reach / fmaxf(.001f, stride);
    u += hind ? -.061f : .061f;
    u -= floorf(u + .5f);
    float offset = -u * stride, clearance = 0, roll = 0;
    if (fabsf(u) > window) {
        float s = ((u < 0 ? u + 1 : u) - window) / (1 - 2 * window);
        float air = sinf(PI * s);
        offset =
            reach * (2 * gaitMix(s) - 1) - air * drive * (hind ? .064f : .036f) * sinf(2 * PI * s);
        clearance = height + air * lift;
        roll = air * (hind ? .722f : .386f) * drive * cosf(s * PI);
        // Keep a pitched toe above the ground without folding a
        // stretched hind leg back through its own haunch.
        clearance += .124f * fabsf(sinf(roll));
    }
    if (!hind) {
        offset += look * (.021f * side - .077f);
        clearance += look * (.211f + .012f * side);
        roll += look * .76f;
    }
    // Pivot around the point that actually touches the ground. The white
    // tip is offset forward in the bind mesh, especially on the long rear paw.
    V sole = {x, .015f, hind ? -.05f : .153f};
    V contact = {x, grade.x * x + grade.z * (sole.z + offset) + clearance, sole.z + offset};
    Joint *foot = p + FOOT0 + i, *leg = p + LEG0 + i;
    rotateJoint(foot, base, sole, roll - atanf(grade.z), 0, atanf(grade.x));
    foot->pos = addV(transform(base, contact), scaleV(vector(foot, sole), -1));
    V socket = transform(p + BODY, start);
    V bone = addV(socket, scaleV(transform(foot, ankle), -1));
    V local = localVector(base, bone);
    rotateJoint(leg, base, start, atan2f(local.z, local.y), 0, 0);
    leg->y = scaleV(bone, 1 / (start.y - ankle.y));
    leg->pos = addV(socket, scaleV(vector(leg, start), -1));
}

void harePose(Joint *p, V at, float angle, float size, float t, float phase, HareMotion motion) {
    float stride = boundLength(motion.speed), drive = gaitMix(motion.speed / 1.09f);
    float pace = gaitMix(motion.speed / 6.8f);
    float front = fminf(.090f, .104f * stride), rear = fminf(.122f, .128f * stride);
    float u = phase / (2 * PI);
    u -= floorf(u);
    float start = .061f + rear / fmaxf(.001f, stride),
          end = 1 - .061f - front / fmaxf(.001f, stride);
    float flight = clamp((u - start) / (end - start), 0, 1);
    float spring = sinf(PI * flight);
    float height = spring * spring * drive * (.138f + .138f * pace);
    float look = gaitMix(motion.alert) * (1 - drive);
    float nap = motion.nest ? clamp(.94f + 1.08f * sinf(t * .887f), 0, 1) : 0;
    float tilt = -.219f * drive * sinf(2 * PI * flight);
    float breath = .007f * sinf(t * 4.04f);
    float load = drive * .028f * (.5f + .5f * cosf(2 * PI * u));
    Point grade = motion.grade;
    Joint base;
    if (motion.nest)
        at.y -= size * .021f;
    rootJoint(&base, at, angle, size);
    rotateJoint(p + BODY, &base, (V){0, .215f, -.155f}, tilt - .821f * look - atanf(grade.z), 0,
                motion.bank * .194f + atanf(grade.x));
    p[BODY].pos.y += size * (height - load + breath + look * .039f - grade.z * .155f);
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .299f, -.314f},
                .239f * spring * drive + .084f * sinf(t * 7.2f), .32f * sinf(t * 3.82f), 0);
    rotateJoint(p + SKULL, p + BODY, (V){0, .31f, .187f},
                .31f * nap + .12f * sinf(t * 3.261f) + look * .55f - .56f * tilt,
                .097f * sinf(t * 4.17f) + .162f * look * sinf(t * 3.18f) + .75f * motion.watch * (1 - drive),
                .084f * sinf(t * 2.4f) - .261f * nap + .164f * look);
    float sniff = .078f * (1 - nap) * sinf(t * 17.633f) * clamp(1.21f * sinf(t * 3.04f), 0, 1);
    rotateJoint(p + JAW, p + SKULL, (V){0, .336f, .348f}, sniff, 0, 0);
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1;
        float listen = fmaxf(0, sinf(t * 3.412f + i * 2.174f) - .834f);
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.096f * s, .45f, .211f},
                    -.472f * drive - .146f * drive * sinf(phase - 1.03f + i * .264f) -
                        .113f * sinf(t * 4.77f + i) - 1.07f * nap + look * .279f,
                    s * 1.43f * listen,
                    -.095f * s * (sinf(t * 4.61f + i) + 1) - .476f * s * nap - .421f * motion.bank +
                        s * look * (i ? .123f : -.261f));
    }
    for (int i = 0; i < 4; i++)
        paw(p, &base, i, grade, u, stride, i >= 2 ? rear : front, drive * (i >= 2 ? .065f : .042f),
            drive, height, look);
}
