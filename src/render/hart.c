#include "animal.h"
#include "humanoid.h"
#if defined(DF_IOS_PORT)
#include "DFRowan.h"
#endif

HartSpring hartSpring(const Game *g) {
    float tuck = clamp(g->y * 1.85f, 0, 1);
    float direction = g->gait.heading - g->face;
    return (HartSpring){tuck,
                        tuck * clamp(g->vy / 6, -1, 1),
                        sinf(PI * g->gait.landing / 12),
                        g->gait.turn,
                        sinf(direction),
                        cosf(direction),
                        .tracks = &g->gait.tracks};
}

typedef struct {
    float side, along, shoulder, knee, ankle, shin;
} Leg;

// Each pair shares its bind landmarks with one model in the bestiary.
// Front and rear limbs have separate sockets and bend in opposite directions.
static const Leg joints[QUADRUPEDS][2] = {
    [HART_STEP] = {{.227f, .491f, 1.134f, .57f, .184f, .391f},
                   {.248f, -.559f, 1.134f, .57f, .184f, .409f}},
    [EWE_STEP] = {{.154f, .229f, .364f, .204f, .085f, .124f},
                  {.154f, -.244f, .364f, .204f, .085f, .131f}},
    [IBEX_STEP] = {{.163f, .342f, .784f, .407f, .137f, .273f},
                   {.163f, -.412f, .784f, .407f, .137f, .294f}},
    [HOUND_STEP] = {{.286f, .446f, .902f, .456f, .159f, .337f},
                    {.31f, -.523f, .844f, .436f, .159f, .331f}}};

// Rowan's kneecap (stifle) points under the belly. The joint that
// silhouettes against the tail is the hock, a bend in the other direction.
// Solve a virtual hip-to-hock link first. Share more of the fold with the
// hock as the foot gathers, then fit the two upper bones to that endpoint.
static const float stifleY = .807f;
static const float shankLength = .38f;
static void rear(Joint *j, const Joint *base, int i, V hip, V hock, V target, float cannon) {
    float side = i == 2 ? -1 : 1;
    V bend = {hip.x, stifleY, hip.z};
    float upper = hip.y - bend.y + shankLength;
    float span = dist(dist(hip.x - target.x, hip.z - target.z), hip.y - target.y);
    float share = .137f + .187f * gaitMix((.86f - span) * 2.5f);
    float link = clamp(span - cannon + share * (upper + cannon - span), .174f, upper - .0003f);
    V joint = {hip.x, hip.y - link, hip.z};
    Joint bridge;
    Joint *shin = j + FOOT0 + i;
    twoBones(&bridge, shin, base, hip, joint, target, (V){side * .024f, 0, -1}, cannon);
    V pivot = transform(shin, joint);
    shin->pos = addV(pivot, scaleV(vector(shin, hock), -1));
    V local = localVector(base, addV(pivot, scaleV(base->pos, -1)));
    Joint *calf = j + LEG0 + i;
    twoBones(j + THIGH0 + i - 2, calf, base, hip, bend, local, (V){side * .053f, 0, 1},
             shankLength);
    V knee = transform(calf, bend);
    calf->y = scaleV(addV(knee, scaleV(pivot, -1)), 1 / (bend.y - hock.y));
    calf->pos = addV(knee, scaleV(vector(calf, bend), -1));
}

HoofStep leapingStep(HoofStep step,int i,HartSpring s) {
    float side = i % 2 ? 1 : -1;
    bool hind = i >= 2;
    float gather = clamp(s.tuck + (hind ? -.44f : .51f) * s.arc, 0, 1);
    float reach = (hind ? -.318f : .297f) * (1 - gather);
    step.reach += s.tuck * (reach - .213f * s.arc + side * .052f - step.reach);
    step.height += s.tuck * (.085f + .357f * gather - step.height);
    step.tip += s.tuck * (.887f * gather + (hind ? .27f : -.11f) - step.tip);
    return step;
}

// Work relative to the road, with each shoulder carried along by the
// moving chest. A fetlock is distinct from its hoof. The latter keeps
// its whole sole on the grade while the knee flexes under load.
static void leg(Joint *j, const Joint *root, StepKind kind, int i, HoofStep step, Point grade,
                HartSpring s) {
    float side = i % 2 ? 1 : -1;
    bool hind = i >= 2;
    Leg leg = joints[kind][hind];
    V start = {side * leg.side, leg.shoulder, leg.along};
    float scale = legScale(kind);
    step.reach *= scale;
    step.height *= scale;
    step = leapingStep(step,i,s);

    V strike = {start.x, 0, start.z};
    float across = s.side * (1 - s.tuck);
    float along = (s.side == 0 && s.forward == 0) ? 1 : s.forward;
    strike.x += clamp(across * step.reach, -.13f, .13f);
    strike.z += (along + s.tuck * (1 - along)) * step.reach;
    strike.y = grade.x * strike.x + grade.z * strike.z + step.height;
#if defined(DF_IOS_PORT)
    if (s.ride) {
        Point at=s.tracks->spot[i];
        V anchor={at.x-root->pos.x,s.tracks->height[i]-root->pos.y,at.z-root->pos.z};
        strike=localVector(root,anchor);
    } else
#endif
    if (s.tracks && (s.tracks->held & (1u << i))) {
        Point at = s.tracks->spot[i];
        V anchor = {at.x - root->pos.x, s.tracks->height[i] - root->pos.y, at.z - root->pos.z};
        V fixed = localVector(root, anchor);
        if (dist(strike.x - fixed.x, strike.z - fixed.z) < .24f && fabsf(fixed.y - strike.y) < .17f)
            strike = fixed;
    }
    V ankle = {start.x, leg.ankle, start.z};
    V sole = {start.x, 0, start.z};
    Joint local;
    rootJoint(&local, (V){0}, 0, 1);
#if defined(DF_IOS_PORT)
    if (s.ride)
        rotateJoint(&local,&local,(V){0},s.ride->pitch[i],s.ride->yaw[i]-atan2f(root->z.x,root->z.z),
                    s.ride->roll[i]);
    else
#endif
        rotateJoint(&local, &local, (V){0}, step.tip - atanf(grade.z), 0, atanf(grade.x));
    V axis = scaleV(local.y, ankle.y);
    V target = addV(strike, axis);
    // The blade slides in the chest as the foreleg extends. Hinds
    // have less play. Never stretch a shin to reach down a bank.
    V delta = addV(transform(j + BODY, start), scaleV(transform(root, start), -1));
    V offset = localVector(root, delta);
    V socket = addV(start, offset);
    V line = addV(target, scaleV(socket, -1));
    float span = sqrtf(line.x * line.x + line.y * line.y + line.z * line.z);
    float tibia = leg.shin;
    V knee = {start.x, leg.knee, start.z};
    bool haunch = hind && kind == HART_STEP;
    float upper = haunch ? start.y - stifleY + shankLength : start.y - knee.y;
    float maximum = upper + tibia - (haunch ? .001f : .0002f);
#if defined(DF_IOS_PORT)
    // Ease the last part of the reach into shoulder / haunch travel.
    // A hard extension stop lets the hock lock in a straight line then
    // fold by nearly thirty degrees on a single half tick uphill.
    if (s.ride) {
        float radius=hind ? .127f : .114f;
        maximum-=hind ? .022f : .025f;
        float u=span-maximum+radius;
        if (u>0 && u<2*radius) maximum=span-u*u/(4*radius);
    }
#endif
    if (span > maximum) {
        float excess = span - maximum;
        float travel = fminf(excess, scale * (hind ? .132f : .168f));
        V direction = scaleV(line, 1 / span);
        offset = addV(offset, scaleV(direction, travel));
        // Over a sudden drop gather the unsupported foot instead of
        // reaching below a stair. Keep level contacts exact on grades.
        float remaining = excess - travel;
        if (remaining > 0) {
            float follow = fminf(.056f * scale, remaining);
            tibia += follow;
            V draw = scaleV(direction, follow - remaining);
            strike = addV(strike, draw);
            target = addV(target, draw);
        }
    }
    Joint base = *root;
    base.pos = addV(base.pos, vector(root, offset));
    Joint *shin = j + FOOT0 + i, *hoof = j + HOOF0 + i;
    V aim = addV(target, scaleV(offset, -1));
    if (haunch)
        rear(j, &base, i, start, knee, aim, tibia);
    else
        twoBones(j + LEG0 + i, shin, &base, start, knee, aim, (V){side * .063f, 0, hind ? -1 : 1},
                 tibia);
    hoof->x = vector(root, local.x);
    hoof->y = vector(root, local.y);
    hoof->z = vector(root, local.z);
    hoof->pos = addV(transform(root, strike), scaleV(vector(hoof, sole), -1));
    // Each fetlock stays in its socket as the cloven toe rolls over.
    V end = transform(hoof, ankle);
    V mid = transform(shin, knee);
    shin->y = scaleV(addV(mid, scaleV(end, -1)), 1 / (knee.y - ankle.y));
    shin->pos = addV(mid, scaleV(vector(shin, knee), -1));
}

void animalFeet(Joint *j, const Joint *root, StepKind kind, float phase, float effort, Point grade,
                HartSpring spring) {
    Hoofbeat gait = hoofbeat(effort);
    for (int i = 0; i < 4; i++)
        leg(j, root, kind, i, hoofprint(gait, phase, i), grade, spring);
}

void hartPose(Joint *j, V origin, float angle, float t, float phase, float speed, float size,
              float graze, Point grade, HartSpring s) {
    Hoofbeat gait = hoofbeat(speed);
    float tilt = sinf(phase);
    float travel = (1 - s.tuck) * gait.drive;
#if defined(DF_IOS_PORT)
    // The original drive reaches full weight at the first step from
    // rest. Ease the withers onto a grade while the forelegs take load.
    if (s.ride) travel*=gaitMix(speed/.572f);
#endif
    float load = -.011f - (.019f + .044f * gait.trot) * cosf(phase * 2);
    float stretch = -.014f - .094f * sinf(phase);
    float breath = .007f * sinf(t * 2.14f);
    float lift = breath + travel * (load + gait.gallop * (stretch - load)) - .112f * s.land;
    float nod = -.107f * gait.gallop * travel * cosf(phase + .36f);
    float rock = -.029f * travel * tilt - .16f * s.turn;
    float reach = s.rest ? s.rest->weight : 0;
    grade.x *= 1 - s.tuck;
    grade.z *= 1 - s.tuck;
    // The farther hoof needs extra reach to stay on a downhill
    // plant. Lower the withers on a bank before solving either leg.
    float descent=.313f * fabsf(grade.z) + .127f * fabsf(grade.x);
#if defined(DF_IOS_PORT)
    if (s.ride) {
        descent=fminf(descent,.076f);
        lift-=.024f*(1-travel)*(1-s.tuck);
    }
#endif
    lift -= travel * descent;
    Joint root, chest;
    rootJoint(&root, origin, angle, size);
    chest = root;
    chest.pos.y += lift * size;
    float bend = nod - atanf(grade.z) - .238f * s.arc;
#if defined(DF_IOS_PORT)
    if (s.ride) bend=nod+s.ride->incline;
#endif
    rotateJoint(j + BODY, &chest, (V){0, 1.08f, 0}, bend, 0, (rock + atanf(grade.x)) * (1 - reach));
    // Nibble by lowering the whole neck, keeping the ruff and ears attached.
    float browse = clamp(graze, 0, 1) * (1 - gait.drive);
    float rhythm = sinf(t * 1.76f);
    V shoulder = {0, 1.187f, .526f}, poll = {0, 1.732f, .81f};
    float care = noticing(origin, angle, t) * (1 - gait.drive) * (1 - .8f * browse) * (1 - reach);
    float neck = browse * 1.994f + rhythm * .043f - nod * .37f;
    float head = .067f * rhythm + .122f * speed * sinf(phase * 2) - .311f * browse - .37f * nod;
    if (reach > 0) {
        // Two links in the animal's vertical plane, ending between the
        // two short inner tines. Solve from the breathing shoulder each
        // frame so that the antlers stay seated while the chest moves.
        V delta = scaleV(addV(s.rest->at, scaleV(transform(j + BODY, shoulder), -1)), 1 / size);
        float z = delta.x * sinf(angle) + delta.z * cosf(angle);
        float y = delta.y;
        float a = sqrtf(.545f * .545f + .284f * .284f);
        float b = sqrtf(1.304f * 1.304f + .183f * .183f);
        float arc = acosf(clamp((y * y + z * z - a * a - b * b) / (2 * a * b), -1, 1));
        float slope = atan2f(z, y) - atan2f(b * sinf(arc), a + b * cosf(arc));
        float stem = slope - atan2f(.284f, .545f);
        neck += reach * (stem - bend - neck);
        head += reach * (slope + arc - atan2f(.183f, 1.304f) - stem - head);
    }
    rotateJoint(j + NECK_RUFF, j + BODY, shoulder, neck, .093f * s.turn * (1 - reach) + .4f * care, 0);
    rotateJoint(j + SKULL, j + NECK_RUFF, poll, head,
                (.153f * sinf(t * 2.573f) * (1 - speed) * (1 - fabsf(care)) + .337f * s.turn) * (1 - reach) + .55f * care,
                (.052f * sinf(t * 1.5f) - .45f * rock) * (1 - reach));
    for (int i = 0; i < 2; i++) {
        int side = i ? 1 : -1;
        float flick = fmaxf(0, sinf(t * 3.189f + 3.1f * i) - .82f);
        rotateJoint(j + EAR0 + i, j + SKULL, (V){side * .178f, 1.985f, .85f}, .244f * speed,
                    side * (1.97f * flick + .235f * speed),
                    side * (.092f * sinf(t * 2.78f) - 1.59f * flick));
        rotateJoint(j + FAN0 + i, j + SKULL, (V){side * .447f, 2.381f, .732f},
                    .371f * sinf(phase * 2 - .56f) * speed - 1.31f * browse, 0,
                    side * .18f * sinf(t * 3.16f));
    }
    for (int i = 0; i < 4; i++)
        leg(j, &root, HART_STEP, i, hoofprint(gait, phase, i), grade, s);
    rotateJoint(j + TENDRIL0, j + BODY, (V){0, 1.188f, -.762f},
                .123f * sinf(t * 5.1f) + .493f * speed, .29f * sinf(t * 2.77f) - .48f * s.turn, 0);
}
