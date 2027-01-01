#include "humanoid.h"
#include "manners.h"
#ifdef DF_IOS_PORT
#include "DFStride.h"
#endif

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
    if (p->talking && k == 1 && p->activity == SERVE_TEA && workHand(j, p, k))
        return true;
    if (p->talking && speakingHand(j, p, k))
        return true;
    if (p->leading && k) {
        reachHand(j, k, (V){.553f, 1.18f + .054f * sinf(p->phase) * p->stride, .313f},
                  (V){.96f, -.73f, -.52f}, .33f);
        return true;
    }
    if (p->laden) {
        reachHand(j, k, (V){sign * .228f, 1.036f + .009f * p->breath, .439f},
                  (V){sign * .76f, -.81f, -.61f}, -.82f * sign);
        return true;
    }
    if (p->reading) {
        // Keep the spine level. The right hand lifts to turn a leaf.
        float turn = k ? p->gesture : 0;
        reachHand(
            j, k,
            (V){sign * .217f - .066f * turn, 1.035f + .014f * p->breath + .075f * turn, .332f},
            (V){sign * .782f, -.82f, -.613f}, -.704f * sign);
        return true;
    }
    if (p->atTable) {
        float fidget = .027f * sinf(p->elapsed * 3.f + sign);
        reachHand(j, k, (V){sign * (.167f + fidget), .948f + fidget, .307f},
                  (V){.71f * sign, -.74f, -.72f}, -.42f * sign);
        return true;
    }
    if (p->role >= 0 && !p->offDuty && !p->talking && workHand(j, p, k))
        return true;
    if ((p->display && !k) || (p->role == SMITH && k) || (p->role == INNKEEPER && !k)) {
        reachHand(j, k, (V){sign * .247f, .875f, .183f}, (V){1.01f * sign, -.48f, -.73f},
                  -.24f * sign);
        return true;
    }
    if (p->talking && p->cue == PROMISE) {
        reachHand(j, k, (V){sign * .174f, .943f, .23f}, (V){sign * .43f, -1, -.6f}, -.5f * sign);
        return true;
    }
    if (p->role == SAGE || p->role == HEALER || p->role == STRANGER) {
        reachHand(j, k, (V){.083f * sign, .954f + .041f * sign + v * .116f, .299f},
                  (V){sign * .572f, -1, -.6f}, -.5f * sign);
        return true;
    }
    if (p->role == GUARD && !k) {
        reachHand(j, k, (V){.052f, 1.048f, .253f}, (V){-.48f, -.79f, -.3f}, .371f);
        return true;
    }
    return false;
}

static float along(V axis, V delta) {
    return axis.x * delta.x + axis.y * delta.y + axis.z * delta.z;
}
#ifdef DF_IOS_PORT
// A shield travels in an arc about the elbow. Start from the current
// free arm, including its walking swing. Interpolate reach separately
// from direction so the wrist never cuts a chord through the ribs.
static void liftShield(Joint *j,const Pose *p,float high,float low,float out,float twist) {
    const Joint *chest=j+RIBS;
    Joint upper,lower;
    V shoulder={-.285f,1.216f,0}, elbow={-.285f,.963f,0};
    rotateJoint(&upper,chest,shoulder,high,twist,out);
    rotateJoint(&lower,&upper,elbow,low,0,0);
    V origin=transform(chest,shoulder);
    V from=localVector(chest,addV(transform(&lower,(V){-.285f,.677f,.094f}),scaleV(origin,-1)));
    V to=localVector(chest,addV(transform(j+WAIST,p->arms.left),scaleV(origin,-1)));
    V bone=localVector(chest,addV(transform(&upper,elbow),scaleV(origin,-1)));
    // Ease the middle of a five-tick raise. The arm changes reach
    // fastest there as the shield comes level with the shoulder.
    float t=p->brace;
    t+=.61f*t*(1-t)*(.5f-t);
    float span=sqrtf(along(from,from))*(1-t)+sqrtf(along(to,to))*t;
    V line=addV(scaleV(from,1-t),scaleV(to,t));
    V goal=addV(shoulder,scaleV(line,span/sqrtf(fmaxf(.00001f,along(line,line)))));
    V pole=addV(scaleV(bone,4*(1-t)),scaleV((V){-.69f,-.94f,-.56f},t));
    reachHand(j,0,goal,pole,-.07f);
}
#endif

static void weaponArm(Joint *j, const Pose *p, int k) {
    const Joint *chest = j + RIBS;
    V to = transform(j + WAIST, k ? p->arms.right : p->arms.left);
    V delta = addV(to, scaleV(chest->pos, -1));
    V target = {along(chest->x, delta), along(chest->y, delta), along(chest->z, delta)};
    float s = k ? 1 : -1, draw = p->weapon == BOW && k ? p->arms.charge : 0;
    V pole = {s * (.69f + draw * .63f), -.94f + draw * .82f, -.56f};
    reachHand(j, k, target, pole, s * (.07f + .27f * draw));
}

static float norm2(V v) {
    return along(v, v);
}
static V within(V from, V goal) {
    V v = addV(goal, scaleV(from, -1));
    float n = norm2(v);
    return n > .55f * .55f ? addV(from, scaleV(v, .55f / sqrtf(n))) : goal;
}
// Translate the grip, never rotate the shaft to compensate for a short
// reach. The lead hand must be inside both arm spheres when the rear
// shoulder is shifted up the handle. The overlap is always nonempty.
static void twoHands(Joint *j, const Pose *p) {
    const Joint *chest = j + RIBS;
    V to = transform(j + WAIST, p->arms.right);
    V delta = addV(to, scaleV(chest->pos, -1));
    V shaftGap = vector(j + WAIST, scaleV(shaft(p->arms), MAUL_SPACING));
    V grip = {along(chest->x, delta), along(chest->y, delta), along(chest->z, delta)};
    V offset = {along(chest->x, shaftGap), along(chest->y, shaftGap), along(chest->z, shaftGap)};
    V right = {.285f, 1.216f, 0}, left = addV((V){-.285f, 1.216f, 0}, offset);
    V tip = within(right, grip);
    if (norm2(addV(tip, scaleV(left, -1))) > .55f * .55f) {
        tip = within(left, grip);
        if (norm2(addV(tip, scaleV(right, -1))) > .55f * .55f) {
            V half = scaleV(addV(right, scaleV(left, -1)), .5f);
            V mid = addV(left, half);
            V v = addV(grip, scaleV(mid, -1));
            V plane = addV(v, scaleV(half, -along(half, v) / norm2(half)));
            float r2 = .55f * .55f - norm2(half);
            tip = addV(mid, scaleV(plane, sqrtf(r2 / fmaxf(norm2(plane), 1e-7f))));
        }
    }
    reachHand(j, 1, tip, (V){.683f, -.811f, -.653f}, .117f);
    reachHand(j, 0, addV(tip, scaleV(offset, -1)), (V){-.647f, -.708f, -.845f}, -.177f);
}

void poseArms(Joint *j, const Pose *p, float step) {
    if (p->weapon == MAUL && !p->fold && !p->brace) {
        twoHands(j, p);
        return;
    }
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        if (p->role == SHEPHERD && k) {
            // The crook stands planted while Len talks. Lift and tip the
            // whole length in one frame while walking to the fold.
            Joint *staff = j + CROOK;
            V at = staff->pos;
            reachHand(j, k, localVector(j + RIBS, addV(at, scaleV(j[RIBS].pos, -1))),
                      (V){.87f, -.92f, -.51f}, .08f);
            continue;
        }
        float x = .285f * s;
        float swing = step * s;
        // Each elbow opens on the backstroke and folds on the drive.
        // Spread both arms for balance as the knees absorb a landing.
        float high = .07f + .069f * p->breath + .656f * swing + .425f * p->stride - .265f * p->land;
        float low = -.212f - .698f * p->stride + .164f * swing - .137f * p->land;
        float out = s * (.12f + .071f * p->stride + .019f * p->breath + .358f * p->land);
        float twist = -s * .09f;
        if (p->weapon || p->guard) {
            bool right = k != 0;
#ifdef DF_IOS_PORT
            if (!right && p->walk && p->guard && p->brace<1 && p->weapon==SWORD &&
                !p->fold && !p->recover && !p->attacking && !p->firstPerson) {
                liftShield(j,p,high,low,out,twist);
                continue;
            }
#endif
            if (p->guard || p->attacking || p->fold || p->recover ||
                (right ? p->weapon != BOW : p->weapon == BOW)) {
                weaponArm(j, p, k);
                continue;
            }
        }
#ifdef DF_IOS_PORT
        if (p->rime) {
            // One hand takes up slack while her outside wing loads.
            float pulse=(1-.56f*p->speed)*sinf(p->phase-.755f+.139f*s);
            float take=.037f*pulse-.066f*s*p->roll;
            reachHand(j,k,(V){s*.23f,.903f+.46f*take,.372f+take},
                      (V){s*.75f,-.674f,-.56f},-.16f*s);
            continue;
        }
#endif
        if (p->brakes) {
            float draw = p->brakes->lever[k];
            reachHand(j, k, (V){s * .346f, 1.036f + .051f * draw, .37f - .23f * draw},
                      (V){s * .87f, -.49f, -.7f}, s * .071f);
            continue;
        }
        if (p->handrail) {
            reachHand(j, k, (V){s * .245f, 1.056f, .423f}, (V){s * .56f, -.92f, -.43f}, s * .19f);
            continue;
        }
        if (gesture(j, p, k)) {
            mannerHand(j, p, k);
            continue;
        }
        if (p->surfing) {
            high = s * (.404f - .55f * p->turnSpeed) + .091f * p->breath;
            low = -.384f - .541f * p->soar;
            out = s * (1.13f + .237f * p->soar) + p->roll * .61f;
            twist = .321f * s;
        } else if (p->skating) {
            high = .26f * p->stride;
            low = -.316f;
            out = s * (.64f + .67f * p->stride);
        } else if (p->seated) {
            high = -.481f;
            low = -.701f;
            twist = -s * .254f;
#ifdef DF_IOS_PORT
            if (p->riding) {
                float ease=p->speed*sinf(p->phase-.39f);
                float inside=s*p->turnSpeed;
                high+=.082f*ease-.094f*p->spring+.091f*inside;
                low-=.158f*ease+.12f*p->land-.061f*p->vertical+.106f*inside;
                twist+=s*(.112f+.045f*ease);
                out+=s*(.048f+.041f*p->spring);
            }
#endif
        } else if (p->evading) {
            float t = p->evadeAge / EVADE_TICKS;
            float arc = sinf(PI * t);
            float lead = s * sinf(p->direction);
            high += arc * (.644f * cosf(p->direction) + .578f * lead) - .382f * sinf(2 * PI * t);
            low -= .58f * arc;
            out += s * (.792f - .281f * lead) * arc;
        } else if (p->airborne) {
            float t = clamp(p->vertical * .161f, -1, 1);
#ifdef DF_IOS_PORT
            float fill=p->walk ? p->walk->flight : 1;
            high+=fill*(s*.53f*t-high);
            low+=fill*(-.31f-low);
            out+=fill*(s*(.662f-.483f*t+p->soar*.74f)-out);
#else
            high = s * .53f * t;
            low = -.31f;
            out = s * (.662f - .483f * t + p->soar * .74f);
#endif
            high += p->wing * (-.411f - high);
            low += p->wing * (-.348f - low);
            out += p->wing * (s * (1.658f + p->breath * .043f) - out);
            twist += s * p->wing * .251f;

        } else if (p->role == PIP) {
            high = .156f;
            low = -.967f;
        }
        rotateJoint(j + ARM_L + k, j + RIBS, (V){x, 1.216f, 0}, high, twist, out);
        rotateJoint(j + ELBOW_L + k, j + ARM_L + k, (V){x, .963f, 0}, low, 0, 0);
        rotateJoint(j + PALM_L + k, j + ELBOW_L + k, (V){x, .742f, .066f}, .131f, s * .081f,
                    -.032f * s);
        mannerHand(j, p, k);
    }
}
