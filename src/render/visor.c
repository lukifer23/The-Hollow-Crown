#include "humanoid.h"

enum { FIST, SLEEVE, RIM, FINGER, CURL = FINGER + 4 };
enum { SKIN, SHADE, NAIL, CORD, CLOTH, TRIM, METAL, LINING, PIPING, EMBER, WRIST };
#include "gloves.h"

// Project the actor's palm goals into the small space between the lens
// and the opponent. Strike timing, charge and arc stay in simulation ticks.
GuardPose closeGrip(const Pose *p, GuardPose a) {
    float phase = p->phase, step = p->stride * (1 - p->plant);
    float dx = .032f * step * sinf(phase);
    float dy =
        -.022f * step * cosf(2 * phase) + .009f * p->breath - .072f * p->land + .013f * p->vertical;
    float set = p->plant;
    if (p->weapon == BOW) {
        float draw = a.charge;
        a.left = (V){-.307f + .374f * (a.left.x + .391f) + .009f * draw + dx,
                     -.331f + .313f * (a.left.y - .904f) + .032f * draw + dy,
                     .92f + .563f * (a.left.z - .236f)};
        a.right =
            (V){a.left.x + .111f + .138f * draw, a.left.y - .036f, a.left.z - .196f - .423f * draw};
        a.bend = .414f * (1 - set) + a.bend;
        a.roll -= .157f * draw;
        if (p->form == SUNSTRING && p->attacking) {
            float w = p->plant;
            a.left.x -= .113f * w;
            a.left.y -= .137f * w;
            a.roll += .17f * w;
            a.right.x += .119f * w;
            a.right.y -= .009f * w;
            a.right.z -= .029f * p->tension;
        }
    } else if (p->weapon == MAUL) {
        float lift = clamp((a.right.y - 1.086f) * 1.77f, 0, 1);
        a.right = (V){.207f + .653f * (a.right.x - .25f) + dx + .276f * lift,
                      -.288f + .352f * (a.right.y - 1.064f) + dy - .087f * lift,
                      1.145f + .273f * (a.right.z - .395f)};
        a.bend = .454f * a.bend - .076f * (1 - set) + .126f * lift;
        a.yaw = .368f * a.yaw + .058f * (1 - set) + .287f * lift;
        a.left = addV(a.right, scaleV(shaft(a), -MAUL_SPACING));
    } else if (p->weapon == STAFF) {
        a.right = (V){.356f + .625f * (a.right.x - .432f) + dx,
                      -.36f + .326f * (a.right.y - .96f) + dy, 1.027f + .38f * (a.right.z - .217f)};
        a.bend = .661f + .49f * a.bend;
        a.yaw = .46f * a.yaw + .087f * (1 - set);
        a.roll -= .082f * (1 - set);
    } else {
        a.right = (V){.302f + .717f * (a.right.x - .414f) + dx,
                      -.27f + .34f * (a.right.y - .822f) + dy, .76f + .337f * (a.right.z - .24f)};
        a.bend = a.bend * .47f - .095f - .732f * (1 - set);
        a.yaw = .68f * a.yaw + .16f * (1 - set);
        a.roll += .39f * (1 - set);
        if (p->attacking && p->form == SUNWHEEL) {
            // Carry the leading edge across the lens. Keep the horizon
            // level while the character completes the spin.
            float angle = WHEEL_EDGE + wheelSpin(p->age);
            float side = sinf(angle), front = cosf(angle);
            float arc = set * clamp((32.f - p->age) * .2f, 0, 1);
            float low = clamp(.59f - front, 0, 1);
            a.right.x += arc * (.546f * side - a.right.x);
            a.right.y -= arc * (.048f + .416f * low);
            a.right.z += arc * (.811f + .117f * front - a.right.z);
            a.yaw += arc * (1.36f * side - a.yaw);
            a.bend += arc * (.721f * low - .076f);
        }
    }
    if (p->fold) {
        V tucked = {.332f, -.422f, .72f};
        a.right = addV(scaleV(a.right, 1 - p->fold), scaleV(tucked, p->fold));
        tucked.x = -tucked.x;
        a.left = addV(scaleV(a.left, 1 - p->fold), scaleV(tucked, p->fold));
    }
    if (p->guard) {
        a.left = (V){-.831f + .371f * p->brace + dx, -.869f + .555f * p->brace + dy, .871f};
        a.right.x -= .051f * p->brace;
    }
    return a;
}

static void loose(Rig *r, float release) {
    static const V hinge[] = {
        {0, .046f, 0}, {0, -.009f, 0}, {.013f, -.044f, 0}, {.027f, -.074f, 0}};
    for (int i = 0; i < 4; i++) {
        // The tab slips first, the two short fingers follow the recoil.
        float t = clamp(release * 1.35f - i * .116f, 0, 1);
        V base = {.057f, hinge[i].y, .025f};
        rotateJoint(r->pose + FINGER + i, r->pose + FIST, base, (i - 1.3f) * t * .094f,
                    (.863f - .079f * i) * t, 0);
        V curl = addV(hinge[i], (V){-.019f, 0, .037f});
        rotateJoint(r->pose + CURL + i, r->pose + FINGER + i, curl, 0, (1.124f - .134f * i) * t, 0);
    }
    drawModel(r, &archer);
}
static void hand(Rig *r, const Joint *tool, bool right, bool sword, float release) {
    int s = right ? 1 : -1;
    Joint *f = r->pose + FIST;
    rotateJoint(f, tool, (V){0}, sword ? PI * .5f : 0, 0, 0);
    f->x = scaleV(f->x, s);
    if (release < 0)
        drawModel(r, &knuckles);
    else
        loose(r, release);

    // Connect wrist and elbow. Keep the broad end of the sleeve below
    // the screen through the overhead swing and the backhand.
    V at = transform(f, (V){.032f, -.006f, -.071f});
    V elbow = {.415f * s, -.593f, .397f};
    V v = addV(at, scaleV(elbow, -1));
    float hz = dist(v.x, v.z);
    Joint *u = r->pose + SLEEVE;
    rootJoint(u, at, atan2f(v.x, v.z), 1);
    rotateJoint(u, u, (V){0}, -atan2f(v.y, hz), 0, 0);
    u->z = scaleV(v, 1 / .48f);
    drawModel(r, &bracer);
}

void firstArms(const Game *g) {
    if (g->p.riding || (g->wild.progress && g->wild.subject >= 0))
        return;
    Pose p = {.role = -1,
              .firstPerson = true,
              .elapsed = g->poseTime * DT,
              .phase = g->walk,
              .stride = g->stride,
              .breath = sinf(g->poseTime * .039f),
              .vertical = g->vy,
              .land = sinf(PI * g->gait.landing / 12)};
    carryWeapon(&p, g);
    if (!p.guard && !p.weapon)
        return;
    if (g->dodge)
        evadePose(&p, EVADE_TICKS - g->dodge, atan2f(g->dashX, g->dashZ) - g->p.yaw);
    wield(&p);
    p.arms = closeGrip(&p, p.arms);

    Rig body;
    rootJoint(body.pose + WAIST, (V){0}, 0, 1);
    for (int i = 0; i < 2; i++) {
        V pt = i ? p.arms.right : p.arms.left;
        V origin = addV(pt, (V){i ? -.285f : .285f, -.677f, -.094f});
        rootJoint(body.pose + PALM_L + i, origin, 0, 1);
    }
    dressHands(&body, &p, improved(&g->p, p.weapon));

    Rig sleeves;
    const Pattern *s = design(g->p.outfit);
    Color skin = complexions[g->p.skin];
    const Color palette[] = {skin,
                             shade(skin, .71f),
                             shade(skin, 1.19f),
                             0x54303a,
                             coats[g->p.coat],
                             0xe9a13b,
                             s ? s->metal : 0x803f29,
                             s ? s->lining : 0x512831,
                             s ? s->piping : 0xffd37c,
                             s ? s->fire : 0x87fff3,
                             0xb55430};
    paintRig(&sleeves, palette, COUNT(palette));
    Color sun = gemTint(g->p.sunMark), moon = gemTint(g->p.moonMark);
    if (p.guard) {
        pigment(&sleeves, EMBER, moon);
        Joint *disk = sleeves.pose + RIM;
        sunDisk(disk, &body, &p);
        hand(&sleeves, disk, false, false, -1);
    }
    if (p.weapon && !(p.weapon == BOW && p.guard)) {
        Joint tool;
        rotateJoint(&tool, body.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
        tool.pos = p.weapon == BOW ? p.arms.left : p.arms.right;
        pigment(&sleeves, EMBER, p.weapon == BOW ? moon : sun);
        hand(&sleeves, &tool, p.weapon != BOW, p.weapon == SWORD || p.weapon == MAUL, -1);
        if (p.weapon == MAUL && !p.guard) {
            tool.pos = p.arms.left;
            pigment(&sleeves, EMBER, moon);
            hand(&sleeves, &tool, false, true, -1);
        }
        int contact = forms[p.form].contact;
        if (p.weapon == BOW && p.attacking && p.age >= 2 && p.age < contact + 8) {
            V fingers = p.arms.right;
            float reach = clamp((7 - p.age) / 5.f, 0, 1);
            float open = reach;
            if (p.age >= contact) {
                // Hold the last draw position as the string jumps clear.
                // Reconstruct the exact tension at release, including a tap.
                Pose anchor = p;
                anchor.age = contact - 1;
                anchor.tension = g->fight.action.tension / (float)STRING_POWER;
                wield(&anchor);
                fingers = closeGrip(&anchor, anchor.arms).right;
                reach = (p.age - contact) / 8.f;
                open = clamp((p.age - contact + 1) * .302f, 0, 1);
            }
            fingers.x += reach * .368f + reach * reach * .209f;
            fingers.y -= reach * reach * .361f;
            fingers.z -= reach * .169f;
            rootJoint(&tool, fingers, -.458f - .39f * open, .92f);
            pigment(&sleeves, EMBER, sun);
            hand(&sleeves, &tool, true, false, open);
        }
    }
}
