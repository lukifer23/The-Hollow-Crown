#include "humanoid.h"

// Counter-rotate the forearm's bind slope after solving toward the grip.
// The thumb closes around the same point used to attach carried objects.
void reachHand(Joint *j, int k, V target, V pole, float wrist) {
    Joint *arm = j + ARM_L + k, *forearm = j + ELBOW_L + k;
    float x = k ? .285f : -.285f;
    V elbow = {x, .963f, 0}, hand = {x, .677f, .094f};
    twoBones(arm, forearm, j + RIBS, (V){x, 1.216f, 0}, elbow, target, pole, .30106f);
    rotateJoint(forearm, forearm, elbow, .31754f, PI, 0);
    rotateJoint(j + PALM_L + k, forearm, hand, 0, wrist, 0);
}

static bool gesture(Joint *j, const Pose *p, int k) {
    int sign = k ? 1 : -1;
    float v = p->gesture;
    if ((p->display && !k) || (p->role == SMITH && k) || (p->role == INNKEEPER && !k)) {
        reachHand(j, k, (V){sign * .247f, .875f, .183f}, (V){1.01f * sign, -.48f, -.73f},
                  -.24f * sign);
        return true;
    }
    if (p->role == SHEPHERD && k)
        return false;
    if (p->role == SAGE || p->role == HEALER || p->role == STRANGER) {
        reachHand(j, k, (V){.083f * sign, .954f + .041f * sign + v * .116f, .299f},
                  (V){sign * .572f, -1, -.6f}, -.5f * sign);
        return true;
    }
    if (p->role == GUARD && !k) {
        reachHand(j, k, (V){.052f, 1.048f, .253f}, (V){-.48f, -.79f, -.3f}, .371f);
        return true;
    }
    if (p->talking && k == (p->role == SMITH || p->role == SHEPHERD ? 0 : 1)) {
        reachHand(j, k, (V){sign * (.311f + .171f * v), .768f + .501f * v, .214f + .102f * v},
                  (V){sign * .48f, -1, -.5f}, sign * .649f * v);
        return true;
    }
    return false;
}

void poseArms(Joint *j, const Pose *p, float step) {
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        float x = .285f * s;
        float swing = step * s;
        float high = .07f + .069f * p->breath + (.63f * swing + .41f * p->stride);
        float low = -.212f - .743f * p->stride - .18f * fabsf(swing);
        float out = s * (.12f + .08f * p->stride + .019f * p->breath);
        float twist = -s * .09f;
        if (gesture(j, p, k))
            continue;
        if (p->skating) {
            high = .26f * p->stride;
            low = -.316f;
            out = s * (.64f + .67f * p->stride);
        } else if (p->seated) {
            high = -.481f;
            low = -.701f;
            twist = -s * .254f;
        } else if (p->evading) {
            high = -.35f + .64f * s;
            low = -.51f;
            out = s * .742f;
        } else if (p->airborne) {
            float t = clamp(p->vertical * .161f, -1, 1);
            high = s * .53f * t;
            low = -.31f;
            out = s * (.662f - .483f * t);
        } else if (p->role == SHEPHERD && k) {
            high = 0;
            low = 0;
            twist = out = 0;
        } else if (p->role == PIP) {
            high = .156f;
            low = -.967f;
        }
        if (k && !p->attack && (p->weapon == BOW || p->weapon == STAFF)) {
            reachHand(j, k, (V){.434f, .984f + .056f * swing, .273f}, (V){.525f, -.636f, -1}, .09f);
            continue;
        }
        if (p->weapon == BOW && p->attack > 0) {
            high = -1.372f;
            twist = s * -.345f;
            out = .046f * s;
            low = k ? -1.11f * p->attack : -.079f;
        } else if (k && p->attack > 0) {
            high = -1.7f * p->attack;
            twist = p->weapon == SWORD ? -.86f * p->attack : -.19f * p->attack;
            low = -.23f * p->attack;
            out += .39f * p->attack;
        } else if (k && p->weapon) {
            high = .054f + .246f * swing;
            low = -.29f - .26f * p->stride;
            out = .22f;
        }
        if (!k && p->guard) {
            high = -.72f;
            low = -.718f;
            twist = .417f;
        }
        rotateJoint(j + ARM_L + k, j + RIBS, (V){x, 1.216f, 0}, high, twist, out);
        rotateJoint(j + ELBOW_L + k, j + ARM_L + k, (V){x, .963f, 0}, low, 0, 0);
        rotateJoint(j + PALM_L + k, j + ELBOW_L + k, (V){x, .742f, .066f}, .131f, s * .081f,
                    -.032f * s);
    }
}
