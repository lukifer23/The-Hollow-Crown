#include "ashcroft.h"
#include "manners.h"

static void foldBrick(V at, float fold) {
    float x = at.x, z = at.z, y = at.y;
    box3(x, y - .049f, z, .153f, .117f, .094f, 0xde5122);
    box3(x, y - .069f, z, .166f, .035f, .106f, LINEN);
    // Fold the striped end over first. A little of the red side stays
    // uncovered. Lint can tell which way up to put it on the sill.
    for (int j = -1; j <= 1; j += 2) {
        float w = clamp(1.7f * fold - (j == 1 ? .7f : 0), 0, 1);
        float edge = z + j * .113f;
        float high = y - .044f + .138f * w;
        quad((V){x - .172f, y - .046f, edge}, (V){x + .172f, y - .046f, edge},
             (V){x + .172f, high, edge + j * .137f * (1 - w)},
             (V){x - .172f, high, edge + j * .137f * (1 - w)}, LINEN);
        if (w > .16f) {
            // Double woven border running down the face of the towel.
            V l = {x - .171f, y - .04f, edge + j * .003f}, r = {x + .171f, l.y, l.z};
            V up = {0, high - l.y, j * .137f * (1 - w)};
            for (int i = 0; i < 2; i++) {
                float band = .184f + i * .486f;
                quad(add(l, up, band), add(r, up, band), add(r, up, band + .107f),
                     add(l, up, band + .107f), RUSK);
            }
        }
        V a = {x - .172f, high, edge + j * .137f * (1 - w)}, b = {x + .172f, high, a.z};
        V c = {a.x, high + w * .019f, a.z + .088f * j * cosf(PI * w)}, d = {b.x, c.y, c.z};
        quad(a, b, d, c, LINEN);
        a.y += .007f;
        b.y += .007f;
        c.y += .007f;
        d.y += .007f;
        quad(between3(a, c, .45f), between3(b, d, .45f), between3(b, d, .7f), between3(a, c, .7f),
             RUSK);
    }
}
static void bakers(const Game *g) {
    bool fixed = g->p.ashbank & BREAD_RISEN;
    float u = ashDraw(&g->p);
    bool passing = !fixed && u > .047f && u < .804f;
    bool speaking = g->page == TALK;
    // A conversation freezes the pass. Keep the brick with the hands,
    // but let each speaker look up when the camera comes in.
    float dx = passing && !speaking ? 1 : 0;
    // Zero reach fixes the face immediately for a conversation. During
    // the handoff keep the walking turn and its footwork, but only look
    // at the tray or each other. A visitor cannot stand inside their shoes.
    float greet = speaking ? 0 : passing ? .32f : 4;
    guestHabit = passing ? HANDS_TOGETHER : -1;
    figure(g, (Guest){4, 3, 5, 3, 4, SMITH_APRON}, (V){-5.31f, 0, .58f}, PI - .28f - dx * 1.44f,
           greet, WINNOW);
    V baker = between3(handsNow[0], handsNow[1], .5f);
    guestHabit = !fixed && u > .33f ? HANDS_TOGETHER : -1;
    figure(g, (Guest){1, 0, 3, 1, 3, STILL_SMALL | PATCHWORK}, (V){-2.79f, 0, .92f},
           PI + .36f + dx * 1.12f, greet, LINT);
    guestHabit = -1;
    if (fixed)
        return;
    V child = between3(handsNow[0], handsNow[1], .5f);
    // If a character is behind the eye, figure skips the body entirely.
    // Keep a cut-away glimpse of the brick on the right side of the tray.
    V start = {-4.218f, .907f, .78f};
    if (dist(baker.x + 5.31f, baker.z - .58f) > .79f || baker.y < .69f)
        baker = (V){-4.991f, .96f, .69f};
    if (dist(child.x + 2.79f, child.z - .92f) > .59f || child.y < .46f)
        child = (V){-2.993f, .69f, .89f};
    baker.y += .064f;
    child.y += .079f;
    float lift = clamp((u - .067f) * 7.5f, 0, 1), pass = clamp((u - .338f) * 2.71f, 0, 1);
    V point = between3(start, baker, lift);
    if (pass > 0 && pass < 1) {
        float slide = pass * pass * (3 - 2 * pass);
        point = between3(baker, child, slide);
        point.y = .883f + .173f * (1 - pass) * (1 - pass) + .03f * sinf(pass * PI);
        if (pass > .84f)
            point.y += (child.y - point.y) * (pass - .84f) * 6.25f;
    } else if (pass == 1)
        point = child;
    foldBrick(point, clamp((u - .125f) * 4.73f, 0, 1));
}

static void valves(const Game *g) {
    unsigned k = g->p.ashbank;
    if (g->page == ASH_PAGE && g->bake.mode == ASH_LEVER)
        k = (k & ~(unsigned)FEEDS) | g->bake.preview;
    for (int i = 0; i < 3; i++) {
        const Site *s = &sites[WEST_TAP + i];
        Face f = i < 2 ? (Face){s->x, s->z, 1, 0} : (Face){s->x, s->z, 0, -1};
        int n = i == 2 ? !!(k & LOW_BRIDGE) : (k / (i ? FEED_RIGHT : FEED_LEFT) & 3);
        V hub = upon(&f, 0, .839f, .194f);
        limb(upon(&f, 0, .839f, -.135f), hub, .12f, .115f, 7, DARK_FLUE);
        for (int j = 0; j < 12; j++) {
            float a = j * (PI / 6), b = (j + 1) * (PI / 6);
            V p = upon(&f, .374f * sinf(a), .839f + .374f * cosf(a), .188f);
            V q = upon(&f, .374f * sinf(b), .839f + .374f * cosf(b), .188f);
            if (j % 3 == 0) {
                bool active = j == 3 * n;
                linkBeam(hub, p, active ? .082f : .035f, active ? .07f : .026f, 5,
                         active ? ASH_FIRE : DARK_FLUE);
                if (active)
                    ball(p, .096f, PALE_CINDER);
            }
            linkBeam(p, q, .037f, .041f, 5, i == 2 ? 0x86dbbc : WARM_COPPER);
        }
        for (int j = 0; j < 4; j++)
            facing(&f, (j - 1.5f) * .197f, .159f, .083f, .07f, .112f, j < n ? ASH_FIRE : DARK_FLUE);
    }
    for (int i = 0; i < 6; i++) {
        float z = -5.14f + 2.591f * i;
        bool lit = k & WICK_LIT;
        taper(-7.482f, 2.987f, z, .178f, .143f, .469f, 5, lit ? ASH_FIRE : BLACK_GLASS);
        taper(-7.482f, 3.402f, z, .259f, .107f, .207f, 5, DARK_FLUE);
        taper(-7.482f, 2.877f, z, .062f, .216f, .143f, 5, DARK_FLUE);
    }
}

// The traveler never leaves the road to resolve the gallery route.
void ashLife(const Game *g) {
    if (g->p.area == ASHBANK) {
        ashWindows(g);
        bakers(g);
        if (g->p.palace & FAMILY_FIRE)
            firstMorning(g);
        return;
    }
    valves(g);
    birchThread(g);
    bool speaking = (g->page == TALK && g->dialog == SENNET) ||
                    (g->page == ASH_PAGE && g->bake.mode == ASH_POST);
    figure(g, (Guest){3, 4, 2, 4, 2, POST_RIDER}, (V){-.37f, 0, -6.49f}, PI - .11f,
           speaking ? 0 : 4, SENNET);
    ironHound(g);
}

static void overTheSill(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(at.x - eye.x, at.z - eye.z));
    setSightline();
}

bool ashCamera(const Game *g) {
    if (g->page != ASH_PAGE && g->page != TALK)
        return false;
    int site = g->page == TALK ? g->dialog : g->bake.site;
    if (g->page == ASH_PAGE) {
        int mode = g->bake.mode;
        if (mode == ASH_RUN || mode == ASH_HOLD || mode == ASH_LOST) {
            eye = (V){4.45f, 13.67f, -5.18f};
            yaw = 0;
            pitch = 1.083f;
            day = .86f;
            lensScale = 1.021f;
            setSightline();
            ironHound(g);
            ashWalk(g);
            return true;
        }
        if (mode == ASH_WON || mode == ASH_RETURN) {
            bool rests = mode == ASH_WON && (g->p.ashbank & COURAGE_COVER);
            overTheSill((V){1.97f, 1.273f, -1.517f}, (V){4.45f, rests ? .014f : .713f, 1.55f});
            ashLife(g);
            return true;
        }
    }
    switch (site) {
    case WINNOW:
        overTheSill((V){-4.763f, 1.391f, -1.699f}, (V){-5.339f, 1.099f, .557f});
        break;
    case LINT:
        overTheSill((V){-3.51f, 1.067f, -1.077f}, (V){-2.824f, .813f, .92f});
        break;
    case SENNET:
        overTheSill((V){-.013f, 1.386f, -8.947f}, (V){-.375f, 1.105f, -6.523f});
        break;
    case TOWER_PLATE:
        overTheSill((V){4.124f, 1.333f, 3.322f}, (V){4.75f, .846f, 5.814f});
        break;
    case SOOT_PIPE:
        overTheSill((V){3.971f, 1.373f, -4.98f}, (V){6.586f, .209f, -4.361f});
        break;
    case BREAD_OVEN:
        if (g->page == TALK && g->p.ashbank & BREAD_RISEN)
            overTheSill((V){-3.508f, 2.502f, 4.862f}, (V){-5.968f, .678f, 4.94f});
        else
            overTheSill((V){-2.656f, 1.366f, 4.513f}, (V){-6.074f, .638f, 4.94f});
        break;
    case ASH_WATCH:
        overTheSill((V){-.13f, 1.536f, -9.54f}, (V){0, 7, 15});
        break;
    case COPPER_JIG:
        overTheSill((V){-4.788f, 1.89f, -5.826f}, (V){-6.933f, .591f, -4.39f});
        break;
    case DOG_GATE:
        if (g->p.ashbank & MAIL_THROUGH)
            overTheSill((V){1.437f, 2.371f, -2.238f}, (V){4.45f, -.081f, 1.82f});
        else
            overTheSill((V){2.393f, 2.081f, -1.705f}, (V){4.45f, .128f, 2.661f});
        break;
    case WEST_TAP:
    case EAST_TAP:
    case STOVE_TAP: {
        const Site *s = &sites[site];
        int end = site == STOVE_TAP;
        V target = {s->x, .334f, s->z};
        overTheSill(add(target, (V){end ? -.323f : 2.977f, .884f, end ? -2.985f : -.449f}, 1),
                    target);
        break;
    }
    default:
        return false;
    }
    ashLife(g);
    return true;
}
