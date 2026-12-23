#include "interface.h"

static void ringWave(float x, float z, float radius, Color color) {
    for (int i = 0; i < 18; i++) {
        float a = i * PI / 9, b = a + PI * .103f;
        float u = sinf(a), v = cosf(a), s = sinf(b), t = cosf(b);
        quad((V){x + u * radius, -.308, z + v * radius}, (V){x + s * radius, -.308, z + t * radius},
             (V){x + s * (radius + .023f), -.308, z + t * (radius + .023f)},
             (V){x + u * (radius + .023f), -.308, z + v * (radius + .023f)}, color);
    }
}

static void trout(float x, float y, float z, float t, float length) {
    float s = length;
#define P(u, v, w)                                                                                 \
    (V) {                                                                                          \
        x + s *(u), y + s *(v), z + s *(w)                                                         \
    }
    float wag = .15f * sinf(t * 5);
    limb(P(-.75, 0, 0), P(-.09, .004, 0), s * .069f, s * .231f, 8, 0x5c9ea2);
    limb(P(-.09, .004, 0), P(.44, 0, 0), s * .231f, s * .191f, 8, 0x86d1c2);
    limb(P(.44, 0, 0), P(.727, -.033, 0), s * .191f, s * .066f, 8, 0x5299a6);
    limb(P(.489, -.015, 0), P(.759, -.054, 0), s * .118f, s * .044f, 6, 0xffdda6);
    tri(P(-.66, 0, 0), P(-1.034, .298, wag), P(-.95, -.028, wag), 0xf47648);
    tri(P(-.66, 0, 0), P(-.95, -.028, wag), P(-1.068, -.281, wag), 0xffab4f);
    tri(P(-.39, .12, 0), P(-.317, .38, 0), P(.038, .19, 0), 0x266475);
    for (int j = -1; j <= 1; j += 2) {
        tri(P(.31, -.018, .18 * j), P(-.044, -.311, .304 * j), P(.045, -.087, .21 * j), 0xf29049);
        limb(P(.519, .036, .124 * j), P(.519, .036, .183 * j), .063 * s, .06 * s, 7, 0xf6d783);
        limb(P(.519, .036, .183 * j), P(.519, .036, .192 * j), .043 * s, .043 * s, 7, 0x152e40);
        for (int i = 0; i < 6; i++) {
            float u = .304f - .127f * i;
            float v = i % 2 == 0 ? .091f : .033f;
            float depth = .213f - .084f * fabsf(u);
            limb(P(u, v, (depth - .033) * j), P(u, v, (depth + .014) * j), s * .029, s * .028, 5,
                 0xf7e5ac);
        }
    }
#undef P
}

// Small and round shouldered, with its eyes politely shut.
static void hushfin(V o, float s, float t) {
    float wag = .12f * sinf(t * 5);
#define P(u, v, w) (V){o.x + s *(u), o.y + s *(v), o.z + s *(w)}
    limb(P(-.62f, 0, 0), P(-.05f, .02f, 0), .06f * s, .25f * s, 8, 0x8aa3b4);
    limb(P(-.05f, .02f, 0), P(.36f, .01f, 0), .25f * s, .2f * s, 8, 0xb9ccd2);
    limb(P(.36f, .01f, 0), P(.62f, -.02f, 0), .2f * s, .09f * s, 8, 0xdbe8e4);
    tri(P(-.56f, 0, 0), P(-.95f, .27f, wag), P(-.84f, 0, wag), 0x7d93a8);
    tri(P(-.56f, 0, 0), P(-.84f, 0, wag), P(-.95f, -.27f, wag), 0x6c8299);
    tri(P(-.3f, .16f, 0), P(-.2f, .42f, 0), P(.12f, .23f, 0), 0x6c8299);
    for (int j = -1; j <= 1; j += 2) {
        tri(P(.2f, -.04f, .2f * j), P(-.12f, -.24f, .33f * j), P(-.04f, -.05f, .22f * j), 0xd5e4e6);
        limb(P(.36f, .05f, .185f * j), P(.42f, .035f, .185f * j), .016f * s, .016f * s, 4, 0x283147);
        limb(P(.42f, .035f, .185f * j), P(.48f, .05f, .17f * j), .016f * s, .016f * s, 4, 0x283147);
    }
#undef P
}
// Long enough to be on two stairs at once.
static void stairEel(V o, float s, float t) {
    V last = o;
    for (int i = 0; i <= 14; i++) {
        float u = i / 14.f, r = .13f * (1 - .75f * u * u);
        V at = {o.x + s * (.95f - 1.9f * u), o.y + s * .13f * sinf(u * 7.5f - t * 3), o.z + s * .1f * cosf(u * 6 - t * 2)};
        if (i)
            limb(last, at, s * (.13f * (1 - .75f * (u - .0714f) * (u - .0714f))), s * r, 8, i % 3 == 1 ? 0xe0b154 : 0x5d6b3f);
        else
            for (int j = -1; j <= 1; j += 2)
                limb((V){at.x - .04f * s, at.y + .05f * s, at.z + .1f * s * j}, (V){at.x - .02f * s, at.y + .055f * s, at.z + .15f * s * j}, .04f * s, .035f * s, 7, 0xf4e7b4);
        last = at;
    }
}
static void castView(const Game *g, float raise) {
    const Rod *r = &g->rod;
    float t = g->poseTime * DT;
    float center = sites[FISH].x;
    yaw = 0;
    pitch = raise ? .61f + .1f * raise : .611f;
    eye = (V){center, 2.953f + raise, 23.49f};
    float travel = r->mode == CASTING ? r->time / 32.f : 1;
    float x = center + r->cursor * 1.78f, z = 25 + 3.27f * travel;
    float y = -.115f + 2.4f * sinf(PI * travel) + .035f * sinf(t * 4);
    if (r->mode == LANDED) {
        ringWave(center, 28, .73f + .108f * sinf(t * 3), 0x9ee9ec);
        float rise = .38f + .091f * sinf(t * 2.6f) + .42f * raise;
        if (r->water == QUAY_WATER)
            hushfin((V){center, rise, 28}, .82f + r->size * .012f, t);
        else if (r->water == STEP_WATER)
            stairEel((V){center, rise, 28}, 1 + r->size * .009f, t);
        else
            trout(center + .051f, rise, 28.14f, t, 1.27f + r->size * .009f);
        return;
    }
    if (r->mode == SLIPPED) {
        ringWave(center, 28, .65f + fmodf(t, 1), 0x9ee9ec);
        return;
    }
    if (r->mode >= WAITING) {
        float f = r->mode == REEL ? r->trout * 1.78f
                                  : -2.71f * (1 - clamp((r->time + 33.f) / r->delay, 0, 1));
        if (r->mode == BITE)
            f = .036f * sinf(t * 9);
        float w = center + f;
        // A moving silhouette, kept just above the flat river material.
        tri((V){w - .479f, -.314f, z + .078f}, (V){w + .085f, -.314f, z + .215f},
            (V){w + .373f, -.314f, z + .035f}, 0x227a86);
        tri((V){w - .479f, -.314f, z + .078f}, (V){w + .106f, -.314f, z - .098f},
            (V){w + .373f, -.314f, z + .035f}, 0x287e87);
        tri((V){w - .288f, -.312f, z + .052f}, (V){w - .546f, -.312f, z + .216f},
            (V){w - .548f, -.312f, z - .099f}, 0x227684);
        float factor = fmodf(t * 1.16f, 1);
        ringWave(w, z, .29f + factor * .545f, 0x83d5d8);
        ringWave(x, z, .22f + .054f * sinf(t * 3), 0xb6f5e5);
        if (r->mode == BITE || r->mode == REEL) {
            y -= .154f;
            for (int k = 0; k < 9; k++) {
                float a = k * .698f, q = fmodf(t * 2.48f + k * .618f, 1);
                taper(w + .544f * q * sinf(a), -.27f + .39f * sinf(q * PI), z + .544f * q * cosf(a),
                      .051f, 0, .139f, 4, 0xe0ffff);
            }
        }
    }
    V grip = {center + 1.188f, 1.06f + raise, 24.1f}, mid = {center + 1.37f, 1.331f + raise, 25.37f};
    V tip = {center + .847f + .44f * r->cursor, 1.67f + .8f * raise + .828f * (1 - travel) + .033f * sinf(t * 5),
             26.82f};
    limb(grip, mid, .078, .043, 6, 0x794025);
    limb(mid, tip, .044, .018, 6, 0xebac52);
    limb(tip, (V){x, y, z}, .009, .006, 3, 0xe9efde);
    taper(x, y - .213f, z, .126, .127, .14, 7, 0xf7f0cd);
    taper(x, y - .073f, z, .136, .062, .133, 7, 0xff6438);
    taper(x, y + .06f, z, .025, .025, .123, 5, 0xffcb4c);
}

void fishingScene(const Game *g) {
    int start = nv;
    bool march = g->p.area == MARCH, steps = march && g->rod.water == STEP_WATER;
    castView(g, steps ? 2.2f : march ? .5f : 0);
    if (march) {
        // Turn the bank to face out from the quay. West off the cup house, east
        // off the red steps. The water under the float is the town's own tide.
        float s = steps ? 1 : -1, x0 = steps ? 34.6f : -21.3f, z0 = steps ? sites[STEP_LINE].z : sites[QUAY_LINE].z + 1.5f;
        float rise = marchTide(g->tick) + .37f, c = sites[FISH].x;
        yaw = s * PI * .5f;
#define TURN(v) (v) = (V){x0 + s * ((v).z - 23.49f), (v).y + rise, z0 - s * ((v).x - c)}
        TURN(eye);
        for (int i = start; i < nv; i++) {
            V v = {verts[i].x, verts[i].y, verts[i].z};
            TURN(v);
            verts[i].x = v.x;
            verts[i].y = v.y;
            verts[i].z = v.z;
        }
#undef TURN
        return;
    }
    // The rod, line, ripples and trout share a local frame on the bank.
    if (g->p.area == FIELD && g->p.x < -120 && (g->p.works&OSIER_FLOW)) {
        // Look south from Osier's north landing over the actual backwater.
        yaw=PI;
        float dx=waymarks[OSIER].x+sites[FISH].x;
        float dz=59.5f;
        eye.x=dx-eye.x;
        eye.z=dz-eye.z;
        for(int i=start;i<nv;i++) {
            verts[i].x=dx-verts[i].x;
            verts[i].z=dz-verts[i].z;
        }
    } else if (g->p.area == WINDMERE) {
        V shift = {sites[WISH_POOL].x - sites[FISH].x, .28f, -42.01f};
        eye.x += shift.x;
        eye.y += shift.y;
        eye.z += shift.z;
        for (int i = start; i < nv; i++) {
            verts[i].x += shift.x;
            verts[i].y += shift.y;
            verts[i].z += shift.z;
        }
    }
}
void fishingHud(Game *g) {
    const Rod *r = &g->rod;
    const Water *bank = waters + r->water;
    bool river = r->water == RIVER;
    int best = catchBest(&g->p, r->water);
    panel(19, 14, 602, 55);
    icon(31, 25, 32, I_FISH, TEAL);
    label(77, 30, 0, GOLD, "%s", !river ? bank->place : g->p.area == WINDMERE ? "Wishing pool" : g->p.x < -120 ? "Osier School" : "Minnow bend");
    label(257, 30, 0, CREAM, "%s   %d", bank->plural, catchCount(&g->p, r->water));
    if (best)
        label(417, 30, 0, CREAM, "Best   %d cm", best);
    else
        label(417, 30, 0, CREAM, "Best   --");

    if (r->mode == REEL) {
        panel(19, 328, 602, 139);
        label(-320, 338, 0, CREAM, "Hold A or E   /   Keep the fish in the gold band");
        rect(48, 379, 544, 21, 0x38576e, 255);
        int w = hookWidth(g->opt.mode) * 188;
        int x = 320 + 188 * r->cursor;
        rect(x - w, 376, w * 2, 27, GOLD, 233);
        icon(303 + 188 * r->trout, 373, 34, I_FISH, r->aligned ? INK : TEAL);
        rect(49, 414, 542, 11, 0x3f4458, 255);
        rect(49, 414, 542 * r->progress / 260, 11, TEAL, 255);
        label(-320, 433, 0, MUTED, "Stick or arrows    Steer                  B    Release");
        if (g->opt.mode > 0) {
            int limit = g->opt.mode == 1 ? 1440 : 900;
            rect(20, 326, (limit - r->time) * 600 / limit, 4, RUST, 255);
        }
    } else if (r->mode == LANDED) {
        panel(46, 315, 548, 149);
        label(-320, 332, 1, GOLD, "%s     %d cm", river ? "River trout" : bank->name, r->size);
        label(-320, 375, 0, CREAM, "%s",
              !river      ? catchCount(&g->p, QUAY_WATER) && catchCount(&g->p, STEP_WATER)
                                ? "Pollard makes Bell Soup from one of each."
                            : r->record ? "A new record! What would Pollard make of it?"
                                        : "Ask Pollard what goes in the pot."
              : r->record ? "A new record! Vico buys trout at the market."
                        : "Try cooking with honey at the inn.");
        label(-320, 420, 0, TEAL, "Packed and saved       A   Return");
    } else if (r->mode == SLIPPED) {
        panel(55, 353, 530, 97);
        label(-320, 366, 0, GOLD, "%s", river ? "The trout slipped away." : bank->miss);
        label(-320, 403, 0, CREAM, "A    Try again          B    Leave");
    } else {
        bool strike = r->mode == BITE;
        panel(55, 353, 530, 97);
        label(-320, 362, 1, strike ? GOLD : CREAM, "%s",
              strike ? "A  /  E    Hook the fish!" : river ? "Wait for the splash..." : r->water == QUAY_WATER ? "Quiet now..." : "Something long down there...");
        label(-320,408,0,MUTED,"%s",river && !strike && weatherAt(&g->p).rain>.4f ?
              "Trout bite sooner in rain      B   Put rod away" : "B   Put rod away");
        if (strike) {
            int duration = biteTime(g->opt.mode);
            rect(65, 399, 510 * (duration - r->time) / duration, 5, TEAL, 255);
        }
    }
}
