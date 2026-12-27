#include "tallrain.h"
#include <stdlib.h>
#include "petlook.h"

// The bell floor floats just above the falls. Bright pennants on
// the wet boards carry the current's direction as well as its speed.
static void bellDeck(const Tambour *d) {
    float t = d->phase * DT;
    box3(0, -.78f, 0, 25, .3f, 28, RIVERBED);
    for (int i = -6; i <= 6; i++) {
        float x = 1.94f * i;
        for (int n = 0; n < 3; n++) {
            float z = fmodf(41.4f + 16.8f * n + i * .871f - t * 1.42f, 18.f) - 9;
            box3(x, -.461f, z, .044f, .018f, .61f, GREEN_FOAM);
        }
    }
    box3(0, -.395f, 0, 6.49f, .296f, 4.793f, DARK_BARK);
    for (int i = -8; i <= 8; i++) {
        float z = i * .543f;
        box3(0, -.117f, z, 6.38f, .117f, .263f, i % 2 ? 0x975538 : 0xa66444);
        for (int s = -1; s <= 1; s += 2)
            box3(6.106f * s, .005f, z, .069f, .016f, .062f, OLD_BRASS);
    }
    for (int s = -1; s <= 1; s += 2) {
        box3(6.51f * s, -.292f, 0, .127f, .371f, 4.727f, OLD_BRASS);
        box3(0, -.292f, 4.724f * s, 6.644f, .363f, .105f, DRY_BRASS);
        for (int j = -2; j <= 2; j++) {
            float x = s * (7.45f + .472f * (1 + j % 2)), z = 2.71f * j;
            float y = 1.02f + .39f * cosf(j * 2.2f);
            taper(x, -.61f, z, .232f, .126f, y + .61f, 6, MANGROVE);
            palmCrown((V){x, y, z}, 1.43f, 6, FROND);
        }
        for (int i = -3; i <= 3; i += 2) {
            float x = s * 6.58f, z = i * 1.51f;
            taper(x, -.542f, z, .216f, .19f, .916f, 7, MANGROVE);
            taper(x, .343f, z, .209f, .173f, .116f, 7, PENCIL);
        }
    }
    taper(0, -.656f, 5.13f, 2.81f, 2.28f, .622f, 18, DARK_BARK);
    dais(0, .021f, 5.13f, 2.232f, .131f, 24, OLD_BRASS);
    if (d->round && d->step <= DRUM_REACH) {
        float f = drumFlow(d);
        for (int s = -1; s <= 1; s += 2) {
            float z = s * 3.41f;
            box3(0, .011f, z, 5.971f, .011f, .298f, d->frost ? 0xa4dfed : RIVERBED);
            for (int i = 0; i < 9; i++) {
                float x = fmodf(.58f + i * 1.29f + f * t * 51 + 120.f, 11.61f) - 5.81f;
                if (f) {
                    float dir = f > 0 ? .358f : -.358f;
                    tri((V){x - dir, .027f, z - .228f}, (V){x + dir, .027f, z},
                        (V){x - dir, .027f, z + .228f}, GREEN_FOAM);
                } else {
                    box3(x, .025f, z, .132f, .011f, .071f, d->frost ? 0xffffff : 0x51aa9f);
                }
            }
        }
    }
}

// A curved warning follows the *future* swing, including the closing
// jaws of the third pattern. The solid ring is the actual strike radius.
static void shadows(const Tambour *d) {
    if (d->step > DRUM_SWEEP)
        return;
    for (int h = 0; h < 1 + (d->round > 0); h++) {
        float x = bellX(d, h), z = bellLane(d, h);
        float dir = (h ? -1 : 1) * drumSide(d);
        for (int i = -8; i <= 8; i++) {
            float xx = i * .704f;
            if ((x - xx) * dir > 0)
                continue;
            float zz = d->round == 2 ? (h ? 1 : -1) * (.8f + 1.24f * fabsf(xx) / 7.f) : z;
            float y = .035f + h * .005f;
            Color ink = d->step == DRUM_LOOK ? PENCIL : 0xff7953;
            tri((V){xx + .242f * dir, y, zz}, (V){xx - .228f * dir, y, zz - .163f},
                (V){xx - .228f * dir, y, zz + .163f}, ink);
        }
        if (d->step == DRUM_SWEEP) {
            float y = .049f + h * .006f;
            dais(x, y, z, 1.17f, 1.17f, 18, 0x45243d);
            dais(x, y + .014f, z, 1.17f, .109f, 18, 0xff7642);
        }
    }
}
static V between(V a, V b, float f) {
    return (V){a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f};
}

// Two spring arms. Shoulder, pivot, paired linkages and the spindle
// at the lip. The heavy head trails the counterweight on the return.
static void hinge(V from, V elbow, V to) {
    limb(from, elbow, .176f, .118f, 6, OLD_BRASS);
    ball(elbow, .182f, DRY_BRASS);
    for (int s = -1; s <= 1; s += 2) {
        V a = elbow, b = to;
        a.x += s * .082f;
        b.x += s * .09f;
        limb(a, b, .062f, .042f, 5, s == 1 ? PENCIL : OLD_BRASS);
    }
    ball(to, .129f, 0x9e673e);
}
static void striker(const Tambour *d, int hand, V root) {
    float s = hand ? 1 : -1;
    float f = (float)d->beat / d->length;
    float t = d->phase * DT;
    float x = bellX(d, hand), z = bellLane(d, hand);
    V perch = {s * 2.71f, 1.097f, 4.931f};
    float show = d->step == DRUM_LOOK    ? clamp((f - .63f) * 2.71f, 0, 1)
                 : d->step == DRUM_SWEEP ? 1
                 : d->step == DRUM_REACH ? clamp(1 - 10 * f, 0, 1)
                                         : 0;
    if (hand && !d->round)
        show = 0;
    V lip = between(perch, (V){x, .634f + .34f * (x * x / 49.f), z}, show);
    V elbow = between(root, lip, .51f);
    elbow.x += s * (1.096f + .193f * sinf(t * 4));
    elbow.y += .416f + .854f * show;
    elbow.z += .623f;
    float tilt = show * .366f * sinf(f * PI) * drumSide(d) * s + .083f * cosf(t * 3);
    hinge(root, elbow, (V){lip.x + .86f * sinf(tilt), lip.y + .86f * cosf(tilt), lip.z});
    rainBell(lip, .719f, tilt, false);
}

static void face(V p, float t, float nod, bool awake) {
    V crown = add(p, (V){0, .79f, -.52f}, 1);
    crown.y += .231f * nod;
    limb(p, crown, .372f, .628f, 8, 0x217468);
    V beak = add(crown, (V){0, -.076f, -.716f}, 1);
    limb(crown, beak, .682f, .223f, 7, DRY_BRASS);
    limb(beak, add(beak, (V){0, -.18f, -.186f}, 1), .124f, .04f, 5, DARK_BARK);
    for (int s = -1; s <= 1; s += 2) {
        V socket = add(crown, (V){.502f * s, .114f, -.362f}, 1);
        V end = add(socket, (V){.33f * s, .54f + .147f * sinf(t * 3 + s), .49f}, 1);
        limb(socket, end, .073f, .035f, 5, OLD_BRASS);
        ball(end, .108f, WAKE_RED);
        ball(socket, .342f, 0x116461);
        V jewel = add(socket, (V){.017f * s, .111f, -.172f}, 1);
        ball(jewel, .235f, awake ? 0xffefab : GREEN_FOAM);
        ball(add(jewel, (V){-.085f * s, .067f, -.143f}, 1), .117f, LEDGER_INK);
    }
}
static void keeper(const Tambour *d) {
    float t = d->phase * DT, side = drumSide(d), progress = (float)d->beat / d->length;
    float nod = d->step == DRUM_ECHO ? progress : d->step == DRUM_LAND ? cosf(progress * PI) : 0;
    V hip = {.177f * sinf(t * 2.7f), 1.048f + .066f * cosf(t * 3.5f), 5.542f};
    V body = {side * .233f, hip.y + .644f + .18f * nod, 4.821f};
    limb(hip, body, .587f, .631f, 8, FROND);
    for (int j = 0; j < 4; j++) {
        V a = hip;
        a.z += .279f * j;
        a.y += .113f * j;
        limb(a, add(a, (V){0, .132f, .316f}, 1), .601f - .092f * j, .49f - .103f * j, 8,
             j % 2 ? OLD_BRASS : 0x247a73);
    }
    for (int s = -1; s <= 1; s += 2) {
        // Rear pair planted outside the playing surface.
        V foot = {s * 1.649f, .037f, 5.237f};
        V knee = {s * 1.063f, 1.33f + .125f * sinf(t * 2.2f + s), 5.781f};
        hinge(hip, knee, foot);
        limb(foot, add(foot, (V){s * .183f, 0, -.221f}, 1), .178f, .034f, 6, 0x316459);
        V shoulder = add(body, (V){s * .473f, .167f, .157f}, 1);
        striker(d, s == 1, shoulder);
        // The third pair carries the brass pad and sends the echo.
        bool chosen = s == side;
        float open = !chosen                 ? 0
                     : d->step == DRUM_REACH ? clamp(12 * progress, 0, 1)
                     : d->step == DRUM_LIFT  ? clamp(1 - 3 * progress, 0, 1)
                                             : 0;
        V plate = {s * 3.18f, .497f, drumPlateZ(d)};
        V perch = {s * 1.719f, 1.363f + .088f * sinf(t * 3 + s), 4.311f};
        V tip = between(perch, plate, open);
        V elbow = between(shoulder, tip, .46f);
        elbow.x += 1.121f * s;
        elbow.y += .227f + .33f * nod;
        elbow.z -= .311f;
        hinge(shoulder, elbow, tip);
        taper(tip.x, tip.y - .186f, tip.z, .49f, .558f, .239f, 9, OLD_BRASS);
        taper(tip.x, tip.y + .053f, tip.z, .548f, .358f, .11f, 9, open ? PENCIL : 0x3f9084);
        dais(tip.x, tip.y + .178f, tip.z, .313f, .107f, 12, open ? WAKE_RED : LEDGER_INK);
        if (open) {
            dais(plate.x, .048f, plate.z, .828f + .081f * sinf(t * 9), .071f, 18, DRY_BRASS);
            if (d->glow)
                dais(plate.x, .063f, plate.z, 1.231f, .09f, 20, GREEN_FOAM);
        }
    }
    face(body, t, nod, d->step == DRUM_ECHO);
}
static void handsAndFeet(const Game *g) {
    const Tambour *d = &g->drum;
    float x = d->x, z = d->z, t = d->phase * DT;
    V foot = {x, .076f, z};
    dais(x, .067f, z, .411f, .411f, 12, 0x402934);
    if (g->p.tallrain & SHOES_ON)
        dais(x, .069f, z, .46f, .089f, 12, 0xc8ac59);
    traveler(g, foot, d->face);
    if (g->p.sundrift & LENS_FITTED) {
        V a = handsNow[1];
        V b = {a.x - .18f * sinf(d->face), a.y + .099f, a.z - .18f * cosf(d->face)};
        limb(a,b,.105f,.12f,7,OLD_BRASS);
        ball(b, .122f, d->guard ? 0xb2fff4 : 0x40b3d7);
    }
    float tx = 3.18f * drumSide(d), tz = drumPlateZ(d);
    V end = {tx, .619f, tz};
    if (!g->p.weapon && !d->guard && !d->cast && !d->dodge) {
        // The keeper will lend a padded drumstick on a first crossing.
        V hand = handsNow[1];
        float a = .54f + (d->swung ? .99f * sinf(PI * (16 - d->swung) / 16) : 0);
        V pad = {hand.x + sinf(d->face) * sinf(a) * .722f, hand.y + .722f * cosf(a),
                 hand.z + cosf(d->face) * sinf(a) * .722f};
        limb(hand, pad, .051f, .034f, 6, PENCIL);
        ball(pad, .139f, 0xee7156);
    }
    if (d->bolt) {
        float f = (13 - d->bolt) / 13.f;
        V from = handsNow[0];
        V head = between(from, end, f);
        limb(between(from, end, f - .183f), head, .038f, .027f, 5, PENCIL);
        ball(head, .057f, DRY_BRASS);
    }
    if (d->step == DRUM_REACH && dist(x - tx, z - tz) <= drumReach(&g->p, d))
        dais(tx, .079f, tz, 1.024f, .096f, 20, GREEN_FOAM);
    if (d->roots)
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3 + .331f * t;
            V root = {x + .554f * cosf(a), .074f, z + .554f * sinf(a)};
            V stem = {x + .59f * cosf(a - .4f), .32f + .118f * sinf(t * 4 + i),
                      z + .59f * sinf(a - .4f)};
            limb(root, stem, .07f, .035f, 5, FROND);
            tri(stem, add(stem, (V){.133f, .264f, .12f}, 1), add(stem, (V){-.13f, .12f, .042f}, 1),
                VINE_PAINT);
        }
    if (d->lash)
        dais(end.x, end.y + .107f, end.z, .71f + (18 - d->lash) * .074f, .104f, 18, DRY_BRASS);
    if (d->step == DRUM_LIFT || d->step == DRUM_ECHO) {
        // The two circles touch at the catch. Hold the warning ring
        // on the boards even if the traveler moves or magic changes.
        float wait = d->step == DRUM_LIFT ? 1 : 1 - d->beat / (float)d->length;
        float r = d->step == DRUM_LIFT ? 2.1f : .62f + 1.48f * wait;
        bool catchNow = d->step == DRUM_ECHO && d->length - d->beat <= echoWindow(g);
        dais(x, .094f, z, r, .095f, 32, catchNow ? GREEN_FOAM : PENCIL);
        dais(x, .089f, z, .62f, .067f, 16, catchNow ? 0xffffff : DRY_BRASS);
        if (catchNow)
            dais(x, .111f, z, .81f, .064f, 18, 0xffffff);
    }
    if (d->parry || d->stun) {
        bool success = d->parry > 0;
        float w = 1 - (success ? d->parry / 23.f : d->stun / 21.f);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4 + t;
            V start = {x, 1.3f + .4f * sinf(PI * w), z}, slide = {sinf(a), .19f, cosf(a)};
            limb(add(start, slide, .36f + w * .87f), add(start, slide, .65f + w * .87f), .071f,
                 .008f, 4, success ? PENCIL : WAKE_RED);
        }
    }
}
// A dry place outside the swing. When she notices the lifting arm
// she points to its landing well before the keeper lowers the pad.
static void lookout(const Tambour *d) {
    bool warn = (d->step == DRUM_LOOK && d->beat > d->length / 2) || d->step == DRUM_SWEEP;
    V at = {-7.478f, .174f, -1.01f};
    box3(at.x, -.521f, at.z, .928f, .692f, .893f, DARK_BARK);
    box3(at.x, .128f, at.z, .893f, .036f, .877f, 0xc28f5e);
    float aim = 3.18f * drumSide(d);
    float z = drumPlateZ(d);
    stats.actors++;
    bigDog(&(Sitter){.at = at,
                     .t = d->phase * DT,
                     .turn = atan2f(aim - at.x, z - at.z),
                     .size = .82f,
                     .mood = warn ? AT_HEEL : SIT_DOG,
                     .look = NOWHERE,
                     .who = OUT_WITH_YOU});
    if (!warn)
        return;
    // Four toes and a pad. Keep it flat to avoid hiding a swing.
    for (int i = -2; i <= 2; i++) {
        bool heel = i == 0;
        float x = aim + i * .226f, h = heel ? z - .143f : z + .478f - .141f * (abs(i) - 1);
        taper(x, .072f, h, heel ? .302f : .118f, heel ? .272f : .092f, .032f, 7, PENCIL);
    }
}
void bellFloor(const Game *g) {
    eye = (V){0, 14.4f, -8.5f};
    pitch = 1.016f;
    yaw = 0;
    day = .861f;
    lensScale = 1.046f;
    setSightline();
    const Tambour *d = &g->drum;
    bellDeck(d);
    shadows(d);
    keeper(d);
    if (g->p.pets & WALKIES)
        lookout(d);
    handsAndFeet(g);
}
