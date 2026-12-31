#include "interface.h"
#include "earnings.h"
#include "shoal.h"

static void ringWave(float x, float z, float radius, Color color) {
    for (int i = 0; i < 18; i++) {
        float a = i * PI / 9, b = a + PI * .103f;
        float u = sinf(a), v = cosf(a), s = sinf(b), t = cosf(b);
        quad((V){x + u * radius, -.308, z + v * radius}, (V){x + s * radius, -.308, z + t * radius},
             (V){x + s * (radius + .023f), -.308, z + t * (radius + .023f)},
             (V){x + u * (radius + .023f), -.308, z + v * (radius + .023f)}, color);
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
        bool eel = r->kind == AN_EEL || r->kind == SLIPPER_EEL, flat = r->kind == PANCAKE || r->kind == FLYING_PLAICE;
        const Fish *k = fishes + r->kind;
        float grown = (r->size - k->low) / (float)(k->high - k->low + 1), size = (eel ? 1.45f : r->kind == GOT_AWAY ? 1.85f : 1.35f) * (.85f + .3f * grown);
        Frame f = stood((V){center, rise + (r->fresh ? .1f : 0), 28}, -PI / 2 - .25f + .5f * sinf(t * .9f), size);
        if (flat)
            f = joint(&f, (V){0, 0, 0}, 0, .15f, .8f);
        detail = 1;
        int first = nv;
        drawFish(r->kind, &f, t, .3f * sinf(t * 6));
        for (int i = first; i < nv; i++) { // Held up to the light, so everybody can see
            verts[i].r = fminf(255, verts[i].r * 1.24f);
            verts[i].g = fminf(255, verts[i].g * 1.24f);
            verts[i].b = fminf(255, verts[i].b * 1.24f);
        }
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

// The rod, the line and the ripples are all drawn at Minnow bend, and then
// picked up and put down wherever you are.
static bool atPond(const Game *g) {
    return g->p.area == FIELD && built(&g->p, WORK_POND) && dist(g->p.x - POND_X, g->p.z - POND_Z) < 7;
}
static void carry(const Game *g, int start) {
    // Its line lands in the middle, 4.7 in front of the lens. It's a small
    // pond, so the fish take a shorter run at it. One held up is full size.
    static const FishingSpot garden = {POND_LINE, FIELD, POND_X, POND_Z + 4.7f, PI, POND_LEVEL + .01f};
    bool small = g->rod.water == RIVER;
    const FishingSpot *k = small ? &garden : fishingSpots + g->rod.water - BELL_WATER;
    float narrow = small && g->rod.mode != LANDED ? .72f : 1;
    float s = sinf(k->yaw), c = cosf(k->yaw), mid = sites[FISH].x, z0 = k->z, up = k->level + .314f;
    if (g->rod.water == GLASS_WATER) // You go down to wherever the sea's got to
        z0 = g->p.coast & SEA_OUT ? CHANNEL_Z - .8f : SHORE_Z - .5f;
#define PUT(v) (v) = (V){k->x + c * narrow * ((v).x - mid) + s * ((v).z - 23.49f), (v).y + up, z0 - s * narrow * ((v).x - mid) + c * ((v).z - 23.49f)}
    PUT(eye);
    yaw = k->yaw;
    for (int i = start; i < nv; i++) {
        V v = {verts[i].x, verts[i].y, verts[i].z};
        PUT(v);
        verts[i].x = v.x;
        verts[i].y = v.y;
        verts[i].z = v.z;
    }
#undef PUT
}
void fishingScene(const Game *g) {
    int start = nv;
    if (g->rod.water >= BELL_WATER || atPond(g)) {
        castView(g, 0);
        carry(g, start);
        if (g->rod.water == ICE_WATER)
            holeInTheIce(g->poseTime * DT);
        return;
    }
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
    bool river = r->water == RIVER, far = r->water >= BELL_WATER;
    int best = catchBest(&g->p, r->water);
    panel(19, 14, 602, 55);
    icon(31, 25, 32, I_FISH, TEAL);
    label(77, 30, 0, GOLD, "%s", !river ? bank->place : atPond(g) ? "Garden pond" : g->p.area == WINDMERE ? "Wishing pool" : g->p.x < -120 ? "Osier School" : "Minnow bend");
    if (!far)
        label(257, 30, 0, CREAM, "%s   %d", bank->plural, catchCount(&g->p, r->water));
    if (far)
        label(417, 30, 0, CREAM, "Kinds   %d of %d", fishKnown(&g->p), FISH_KINDS);
    else if (best)
        label(417, 30, 0, CREAM, "Best   %d cm", best);
    else
        label(417, 30, 0, CREAM, "Best   --");

    if (r->mode == REEL) {
        panel(19, 328, 602, 139);
        label(-320, 338, 0, CREAM, TOUCH_UI ? "Hold Reel while the fish is in the gold band" : "Hold A   /   Keep the fish in the gold band");
        rect(48, 379, 544, 21, 0x38576e, 255);
        int w = reelWidth(g) * 188;
        int x = 320 + 188 * r->cursor;
        rect(x - w, 376, w * 2, 27, GOLD, 233);
        icon(303 + 188 * r->trout, 373, 34, I_FISH, r->aligned ? INK : TEAL);
        rect(49, 414, 542, 11, 0x3f4458, 255);
        rect(49, 414, 542 * r->progress / 260, 11, TEAL, 255);
        label(-320, 433, 0, MUTED, TOUCH_UI ? "Drag on the left to steer      B    Release" :
                                             "Stick or arrows    Steer                  B    Release");
        if (g->opt.mode > 0) {
            int limit = g->opt.mode == 1 ? 1440 : 900;
            rect(20, 326, (limit - r->time) * 600 / limit, 4, RUST, 255);
        }
    } else if (r->mode == LANDED && r->kind >= OLD_FISH) {
        const Fish *f = fishes + r->kind;
        panel(46, 315, 548, 149);
        label(-320, 328, 1, GOLD, "%s     %d cm", f->name, r->size);
        label(-320, 368, 0, CREAM, "%s", f->landed);
        label(-320, 396, 0, r->fresh ? GOLD : MUTED, "%s", r->fresh ? "A new one! It's gone to live in your tank." : r->record ? "The longest yet! Back it goes." : "You've met. Back it goes.");
        if (g->p.fishPay)
            label(-320, 428, 0, TEAL, "Fathom holds %u coin%s    /    A  Return", g->p.fishPay, g->p.fishPay == 1 ? "" : "s");
        else if (r->fresh)
            label(-320, 428, 0, TEAL, "%d of %d in the book    /    +%d coins    /    A  Return",
                  fishKnown(&g->p), FISH_KINDS, fishPrize(r->kind));
        else
            label(-320, 428, 0, TEAL, "A  Return");
    } else if (r->mode == LANDED) {
        panel(46, 315, 548, 149);
        label(-320, 332, 1, GOLD, "%s     %d cm", river ? "River trout" : bank->name, r->size);
        label(-320, 375, 0, CREAM, "%s",
              !river      ? catchCount(&g->p, QUAY_WATER) && catchCount(&g->p, STEP_WATER)
                                ? "Pollard makes Bell Soup from one of each."
                            : r->record ? "A new record! What would Pollard make of it?"
                                        : "Ask Pollard what goes in the pot."
              : r->record ? "A new record! Vico buys trout. Try People."
                        : "Try cooking with honey at the inn.");
        label(-320, 420, 0, TEAL, "Packed and saved       A   Return");
    } else if (r->mode == SLIPPED) {
        panel(55, 353, 530, 97);
        label(-320, 366, 0, GOLD, "%s", river && r->kind == A_TROUT ? "The trout slipped away." : river ? "Off it went. What WAS that?" : bank->miss);
        label(-320, 403, 0, CREAM, "A    Try again          B    Leave");
    } else {
        bool strike = r->mode == BITE;
        panel(55, 353, 530, 97);
        label(-320, 362, 1, strike ? GOLD : CREAM, "%s",
              strike ? (TOUCH_UI ? "Tap Reel to hook the fish!" : "A  /  E    Hook the fish!") : river || far ? "Wait for the splash..." : r->water == QUAY_WATER ? "Quiet now..." : "Something long down there...");
        label(-320,408,0,MUTED,"%s",river && !strike && weatherAt(&g->p).rain>.4f ?
              "Trout bite sooner in rain      B   Put rod away" : "B   Put rod away");
        if (strike) {
            int duration = biteTime(g->opt.mode);
            rect(65, 399, 510 * (duration - r->time) / duration, 5, TEAL, 255);
        }
    }
}
