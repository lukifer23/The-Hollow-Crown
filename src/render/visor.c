#include "humanoid.h"

#if defined(DF_IOS_PORT)
#include "DFHands.h"
#else
enum { FIST, SLEEVE, RIM, FINGER, CURL = FINGER + 4 };
enum { SKIN, SHADE, NAIL, CORD, CLOTH, TRIM, METAL, LINING, PIPING, EMBER, WRIST };
#include "gloves.h"
#endif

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
        a.left = (V){-.427f + .55f * (a.left.x + .36f), -.522f + .441f * (a.left.y - .72f) + dy,
                     .86f + .348f * (a.left.z - .104f)};
        // Keep the crown in frame as the elbow pulls back. Let the
        // crystal swing across the shoulder on the way out again.
        if (p->attacking && (p->form == STARWEAVE || p->form == KINDLE || p->form == FROST_FAN || p->form == GLOW_RING || p->form == LULL_SONG)) {
            float t = p->age, peak = p->form == STARWEAVE ? 11 : 7;
            float lift = clamp((t - 1) / (peak - 1), 0, 1) * clamp((peak + 5 - t) / 5, 0, 1);
            a.bend += .418f * lift;
            a.roll += .173f * lift;
            a.right.x -= .094f * lift;
            if (p->form != STARWEAVE) {
                float release = clamp((t - 9) / 4, 0, 1) * clamp((23 - t) / 6, 0, 1);
                a.right.x += .143f * release;
                a.yaw += .053f * release;
            }
        }
        if (p->attacking && p->form == STARWEAVE) {
            float w = clamp((p->age - 9) / 8.f, 0, 1) * clamp((46 - p->age) / 10.f, 0, 1);
            a.bend += w * (1.386f - a.bend);
            a.yaw += w * (.227f - a.yaw);
            a.right.x += w * .141f;
            a.right.y += w * .045f;
            a.left.x += w * .187f;
            a.left.z += w * .225f;
        }
    } else {
        a.right = (V){.302f + .717f * (a.right.x - .414f) + dx,
                      -.27f + .34f * (a.right.y - .822f) + dy, .76f + .337f * (a.right.z - .24f)};
        a.bend = a.bend * .47f - .095f - .732f * (1 - set);
        a.yaw = .68f * a.yaw + .16f * (1 - set);
        a.roll += .39f * (1 - set);
        if (p->attacking && p->form == KESTREL) {
            // Keep the crossguard and the lower blade in frame. The
            // world-space wind-up otherwise points out past the lens.
            float lift = clamp(p->age / 6.f, 0, 1) * clamp((19 - p->age) / 6.f, 0, 1);
            a.right.x += lift * (.263f - a.right.x);
            a.right.y += lift * (-.119f - a.right.y);
            a.right.z += lift * (.921f - a.right.z);
            a.bend += lift * (-1.079f - a.bend);
            a.yaw += lift * (.548f - a.yaw);
            float cut = clamp((p->age - 11) * .2f, 0, 1) * clamp((29 - p->age) * .17f, 0, 1);
            a.right.y += cut * (.132f - .014f * fmaxf(0, p->age - 18));
            a.right.x += cut * (a.yaw * .21f - .129f);
            a.bend -= .07f * cut;
        }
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
#if defined(DF_IOS_PORT)
        // Cover the center with the rim in close quarters. Keep the
        // original sightline against an archer at range.
        float cover=p->closeGuard*p->brace;
        float tucked=1-p->brace;
        a.left=addV(a.left,(V){.137f*cover,.058f*cover-.083f*tucked*tucked*tucked,.054f*cover});
#endif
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
#if defined(DF_IOS_PORT)
    dfStringHand(r, release);
#else
    drawModel(r, &archer);
#endif
}
static void forearm(Rig *r, V at, int s);
static void castHand(Rig *r, const Pose *p) {
    V hand = p->arms.left;
    float open = clamp(p->arms.charge * 1.276f, .16f, 1);
    hand.y -= .44f * (1 - p->plant);
    hand.x += .026f * open;
    Joint *wrist = r->pose + FIST;
    rootJoint(wrist, hand, .365f, 1);
    rotateJoint(wrist, wrist, (V){0}, .413f + .31f * (1 - open), 0, -.232f - .15f * p->arms.charge);
    static const float fingers[][2] = {
        {.055f, .104f}, {.017f, .119f}, {-.022f, .108f}, {-.057f, .085f}};
    for (int i = 0; i < 4; ++i) {
        float x = fingers[i][0], length = fingers[i][1];
        float flex = 1 - clamp(open * 1.21f - i * .113f, 0, 1);
        Joint *base = r->pose + FINGER + i;
        rotateJoint(base, wrist, (V){x, .092f, 0}, .925f * flex - .04f, 0,
                    (i - 1.33f) * .211f * open);
        rotateJoint(r->pose + CURL + i, base, (V){x, .092f + length * .54f, .003f},
                    1.138f * flex + .164f, 0, 0);
    }
#if defined(DF_IOS_PORT)
    dfSpellHand(r, open);
#else
    drawModel(r, &casterPalm);
#endif
    forearm(r, hand, -1);
}
static void hand(Rig *r, const Joint *tool, bool right, const Pose *held, float release) {
    bool sword = held && (held->weapon == SWORD || held->weapon == MAUL);
    int s = right ? 1 : -1;
    Joint *f = r->pose + FIST;
    rotateJoint(f, tool, (V){0}, sword ? PI * .5f : 0, 0, 0);
    f->x = scaleV(f->x, s);
    // Connect wrist and elbow even through the backhand.
    V at = transform(f, (V){.04f, -.012f, -.084f});
    if (release < 0) {
#if defined(DF_IOS_PORT)
        at = dfClosedHand(r, held ? held->weapon : 0, held && held->other);
#else
        drawModel(r, &knuckles);
#endif
    } else {
        loose(r, release);
    }
    forearm(r, at, s);
}
static void forearm(Rig *r, V at, int s) {
    // Follow the wrist across the body without letting the sleeve
    // grow to fill the picture on the far side of a cut.
    V elbow = {.369f * s + .164f * at.x, -.594f, .393f};
    V v = addV(at, scaleV(elbow, -1));
    float hz = dist(v.x, v.z);
    Joint *u = r->pose + SLEEVE;
    rootJoint(u, at, atan2f(v.x, v.z), 1);
    rotateJoint(u, u, (V){0}, -atan2f(v.y, hz), 0, 0);
    u->z = scaleV(v, 1 / .48f);
#if defined(DF_IOS_PORT)
    dfBracer(r);
#else
    drawModel(r, &bracer);
#endif
}

#if defined(DF_IOS_PORT)
// The view model has its own lens. Bring the two hands around together
// as aim assist turns the traveler. Keep the arrow on the string and
// let the outgoing point appear on the actual unobstructed launch ray.
static void aimBow(const Game *g, const Pose *p, GuardPose *a) {
    if (!p->attacking || p->weapon!=BOW || (p->form!=DRAW_BOW && p->form!=SUNSTRING))
        return;
    int contact=forms[p->form].contact;
    float load=clamp((p->age-5)/7.f,0,1);
    float relax=clamp((contact+9-p->age)/8.f,0,1);
    float w=load*load*(3-2*load)*relax*relax*(3-2*relax);
    if (!w) return;

    const Weapon *bow=weapon(BOW);
    float x=g->p.x+bow->release*sinf(g->face), z=g->p.z+bow->release*cosf(g->face);
    float y=surface(g->p.area,x,z)+bow->height+g->y-eye.y;
    float side=(x-eye.x)*cosf(yaw)-(z-eye.z)*sinf(yaw);
    float ahead=(x-eye.x)*sinf(yaw)+(z-eye.z)*cosf(yaw);
    float up=ahead*sinf(pitch)+y*cosf(pitch);
    float depth=ahead*cosf(pitch)-y*sinf(pitch);
    if (depth<=.24f) return;
    w*=clamp((depth-.24f)/.32f,0,1);

    // Cant the upper limb away from the sight as the bow comes across.
    a->roll+=w*(p->form==SUNSTRING ? .29f : .54f);
    Joint shelf;
    rootJoint(&shelf,a->left,a->yaw,1);
    rotateJoint(&shelf,&shelf,(V){0},a->bend,0,a->roll);
    V tip=bowArrowTip(bowLine(&shelf,a->right),a->right);
    if (tip.z<=.1f) return;
    // Leave the brass sight clear when drawing Sunstring. Bound the
    // correction on high ground and near the edges of the camera.
    float dx=w*clamp(side*lensScale/depth-tip.x/tip.z,-.34f,
                     p->form==SUNSTRING ? .151f : .34f);
    float dy=w*clamp(up*lensScale/depth-tip.y/tip.z,-.19f,.105f);
    a->left.x+=dx*a->left.z;
    a->left.y+=dy*a->left.z;
    a->right.x+=dx*a->right.z;
    a->right.y+=dy*a->right.z;
}
#endif

static Pose visorPose(const Game *g) {
    Pose p = {.role = -1,
              .firstPerson = true,
              .elapsed = renderPose(g) * DT,
              .phase = g->walk,
              .stride = g->stride,
              .breath = sinf(renderPose(g) * .039f),
              .vertical = clamp(g->vy, -8, 10.3f),
              .land = sinf(PI * g->gait.landing / 12)};
#if defined(__APPLE__)
    p.land=sinf(PI*(g->gait.landing+appleDisplay.landBack)/12);
#endif
    carryWeapon(&p, g);
    if (!p.guard && !p.weapon)
        return p;
#if defined(__APPLE__)
    if (g->dodge || appleDisplay.dodgeBack>0)
        evadePose(&p,EVADE_TICKS-g->dodge-appleDisplay.dodgeBack,atan2f(g->dashX,g->dashZ)-g->p.yaw);
#else
    if (g->dodge)
        evadePose(&p, EVADE_TICKS - g->dodge, atan2f(g->dashX, g->dashZ) - g->p.yaw);
#endif
    wield(&p);
#if defined(DF_IOS_PORT)
    // The left hand stays free for a sword counter. Keep lowering
    // its disk with the world pose until the blade takes over.
    if (p.weapon==SWORD && p.guardTransfer>0) p.guard=true;
#endif
    p.arms = closeGrip(&p, p.arms);
#if defined(DF_IOS_PORT)
    aimBow(g,&p,&p.arms);
#endif
    return p;
}

V visorGlass(const Game *g) {
    // The hand pass uses a wider near plane and a separate zoom.
    // Project the crystal to the same screen position in the world pass
    // to retain normal depth testing against every intervening surface.
    Pose p = visorPose(g);
    Joint j;
    rootJoint(&j, p.arms.right, p.arms.yaw, 1);
    rotateJoint(&j, &j, (V){0}, p.arms.bend, 0, p.arms.roll);
    V pt = glassPoint(&j, &p);
    pt.x /= lensScale;
    pt.y /= lensScale;
    rootJoint(&j, eye, yaw, 1);
    rotateJoint(&j, &j, (V){0}, pitch, 0, 0);
    return transform(&j, pt);
}
static void wingGrip(const Game *g, Rig *sleeves) {
    const Locomotion *m = &g->gait;
    float u = m->spread;
    float k = u * u * (3 - 2 * u);
    for (int i = 0; i < 2; i++) {
        float sign = i ? 1 : -1;
        float wave = .029f * sinf(renderPose(g) * .122f + i * .73f);
        float rise = -m->bank * .125f * sign;
        V at = {sign * (.421f + .169f * (1 - k)), -.343f - .33f * (1 - k) + rise + wave, .884f};
        Joint stick;
        rootJoint(&stick, at, -.139f * sign, 1);
        rotateJoint(&stick, &stick, (V){0}, -.088f, 0, -.308f * sign - .162f * m->bank);
        V tip = transform(&stick, (V){0, .183f, 0});
        limb(transform(&stick, (V){0, -.134f, 0}), tip, .033f, .031f, 6, 0xe5b24d);
        V peak = transform(&stick, (V){0, .272f, 0});
        V band = transform(&stick, (V){0, .13f, 0});
        limb(band, tip, .029f, .074f, 6, 0xdc843a);
        limb(tip, peak, .072f, .015f, 6, 0xf3ce44);
        limb(tip, addV(tip, (V){sign * .49f, .187f, -.043f}), .024f, .052f, 5, 0xffd24c);
        V bright = addV(tip, (V){0, .02f, -.059f});
        limb(bright, addV(bright, (V){0, 0, -.022f}), .038f, .028f, 6,
             g->p.lanterns == EVERY_DOOR ? 0xffec9a : 0x89ffe5);
        V outside = addV(tip, (V){sign * .47f, .127f, -.044f});
        V back = addV(tip, (V){sign * .231f, -.207f, .216f});
        int ink = wingInk(&g->p);
        tri(tip, outside, back, ink == 1 ? 0xcd4977 : ink == 2 ? 0x48b453 : 0x199385);
        tri(tip, back, addV(tip, (V){sign * .411f, -.266f, .166f}), ink == 1 ? 0xffafab : 0x9ed944);
        hand(sleeves, &stick, i, NULL, -1);
    }
}
void firstArms(const Game *g) {
    if (g->p.riding || g->stag.glass || g->wild.glass || g->wild.road || neighborInView(g) || (g->wild.progress && g->wild.subject >= 0))
        return;
    Pose p = visorPose(g);
    bool sailing = p.wing > 0 && (!p.weapon || p.fold >= .764f);
    bool cargo = g->p.area == UNDERFAIR && g->caravan.carrying;
    bool lantern = g->p.area == UNDERFAIR && (g->p.amber & (MET_IRIS | LED_ACROSS)) == MET_IRIS &&
                   !p.guard && !g->attack && !p.evading && !p.airborne;
    if (!p.guard && !p.weapon && !sailing && !cargo && !lantern)
        return;
    Rig body;
    rootJoint(body.pose + WAIST, (V){0}, 0, 1);
    for (int i = 0; i < 2; i++) {
        V pt = i ? p.arms.right : p.arms.left;
        V origin = addV(pt, (V){i ? -.285f : .285f, -.677f, -.094f});
        rootJoint(body.pose + PALM_L + i, origin, 0, 1);
    }
    if (!sailing && !cargo && !lantern)
        dressHands(&body, &p, improved(&g->p, p.weapon));

    Rig sleeves;
    const Pattern *s = design(g->p.outfit);
    Color skin = complexions[g->p.skin];
    const Color palette[] = {skin,
                             shade(skin, .71f),
                             shade(skin, 1.19f),
                             0x492937,
                             coats[g->p.coat],
                             0xe9a13b,
                             s ? s->metal : 0x803f29,
                             s ? s->lining : 0x512831,
                             s ? s->piping : 0xffd37c,
                             s ? s->fire : 0x87fff3,
                             0xb55430};
    paintRig(&sleeves, palette, COUNT(palette));
    if (cargo || lantern) {
        float lift = p.stride * .023f * sinf(p.phase) + p.breath * .006f;
        if (cargo)
            freight((V){0, -.612f + lift, 1.034f}, g->caravan.carrying, .483f, .109f);
        else
            beetleLamp((V){.475f, -.117f + lift, .833f});
        for (int i = lantern ? 1 : 0; i < 2; i++) {
            Joint tool;
            V palm = cargo ? (V){i ? .244f : -.244f, -.408f + lift, .97f}
                           : (V){.475f, -.117f + lift, .833f};
            rootJoint(&tool, palm, 0, 1);
            hand(&sleeves, &tool, i, NULL, -1);
        }
        return;
    }
    if (sailing) {
        wingGrip(g, &sleeves);
        return;
    }
    Color sun = gemTint(g->p.sunMark), moon = gemTint(g->p.moonMark);
    if (p.guard) {
        pigment(&sleeves, EMBER, moon);
        Joint *disk = sleeves.pose + RIM;
        sunDisk(disk, &body, &p);
        hand(&sleeves, disk, false, NULL, -1);
    }
    if (p.weapon && !(p.weapon == BOW && p.guard)) {
        Joint tool;
        rotateJoint(&tool, body.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
        tool.pos = p.weapon == BOW ? p.arms.left : p.arms.right;
        pigment(&sleeves, EMBER, p.weapon == BOW ? moon : sun);
        hand(&sleeves, &tool, p.weapon != BOW, &p, -1);
        if (p.weapon == STAFF && p.attacking && !p.guard && !p.fold) {
            // Spread the free fingers along the bright thread. Never
            // bring the drawing arm across the center of the sight.
            pigment(&sleeves, EMBER,
                    p.form == STARWEAVE ? 0xd689ff
                    : p.form == MEND    ? 0x85ffb5
                    : p.form == FROST_FAN   ? 0xbdf3ff
                    : p.form == GLOW_RING   ? 0xffe6a0
                    : p.form == LULL_SONG   ? 0xffd9f0
                                        : moon);
            castHand(&sleeves, &p);
        }
        if (p.weapon == MAUL && !p.guard) {
            tool.pos = p.arms.left;
            pigment(&sleeves, EMBER, moon);
            hand(&sleeves, &tool, false, &p, -1);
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
                GuardPose held=closeGrip(&anchor, anchor.arms);
#if defined(DF_IOS_PORT)
                aimBow(g,&anchor,&held);
#endif
                fingers = held.right;
                reach = (p.age - contact) / 8.f;
                open = clamp((p.age - contact + 1) * .302f, 0, 1);
            }
            fingers.x += reach * .368f + reach * reach * .209f;
            fingers.y -= reach * reach * .361f;
            fingers.z -= reach * .169f;
            rootJoint(&tool, fingers, -.458f - .39f * open, .92f);
            pigment(&sleeves, EMBER, sun);
            hand(&sleeves, &tool, true, NULL, open);
        }
    }
}
