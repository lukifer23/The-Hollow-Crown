#include "petlook.h"
#include "dungeon.h"
#include "interface.h"
#include "manners.h"
#include "rig.h"
#include "joinery.h"
#include "expression.h"

// Two hats, six good places for two, three tins and a very small circus. The
// rules are in src/game/together.c.
enum { HAT_STRAW = 0xe8c878, WILLOW = 0xb98a52, STONE_GRAY = 0x9aa0ae, FISHBOX = 0xb0885e, BENCH = 0x9a6c48, SNOWY = 0xf4f8ff, HANDLE = 0x7a4a34 };
static const Color stripes[] = {0xe8584a, 0xffd25a, 0x4fa8d8, 0x8fce78, 0xb08ad8, 0xf6f0e2};
static const Color tinned[HOUSE_PETS] = {0x3a86c8, 0xf0a868, 0xc9b094};

static V off2(V at, float yaw, float right, float up, float ahead) {
    float s = sinf(yaw), c = cosf(yaw);
    return (V){at.x + right * c + ahead * s, at.y + up, at.z - right * s + ahead * c};
}
// Which way you'd both be looking, sitting down
float twoFace(int k) {
    static const float face[TWO_PLACES] = {0, -PI / 2, PI / 2, PI / 2, -PI / 2, 0};
    return face[k];
}
static V seat(int k, int side) {
    const Site *s = sites + TWO_PLACE + k;
    V at = {s->x, surface(s->area, s->x, s->z), s->z};
    V m = off2(at, twoFace(k), side ? .5f : -.5f, 0, .95f);
    m.y = surface(s->area, m.x, m.z);
    return m;
}
static void placeForTwo(int k) {
    float yaw = twoFace(k);
    for (int side = 0; side < 2; side++) {
        V m = seat(k, side);
        switch (k) {
        case 0: // Two flat stones
            taper(m.x, m.y - .1f, m.z, .42f, .36f, .42f, 9, STONE_GRAY);
            taper(m.x, m.y + .31f, m.z, .36f, .3f, .05f, 9, shade(STONE_GRAY, 1.14f));
            break;
        case 1: // A blanket, over a bank of grass
            taper(m.x, m.y - .1f, m.z, .48f, .4f, .4f, 9, 0x7cb45a);
            quad(off2(m, yaw, -.34f, .33f, -.3f), off2(m, yaw, .34f, .33f, -.3f), off2(m, yaw, .34f, .33f, .3f), off2(m, yaw, -.34f, .33f, .3f), side ? 0xe8584a : 0xf6f0e2);
            for (int i = 0; i < 2; i++)
                quad(off2(m, yaw, -.2f + .26f * i, .338f, -.3f), off2(m, yaw, -.1f + .26f * i, .338f, -.3f), off2(m, yaw, -.1f + .26f * i, .338f, .3f), off2(m, yaw, -.2f + .26f * i, .338f, .3f), side ? 0xf6f0e2 : 0xe8584a);
            break;
        case 2: // A log each, cut from the same tree
            limb(off2(m, yaw, -.4f, .16f, 0), off2(m, yaw, .4f, .16f, 0), .2f, .19f, 9, 0x8a5e44);
            limb(off2(m, yaw, .4f, .16f, 0), off2(m, yaw, .42f, .16f, 0), .17f, .17f, 9, 0xe2bd88);
            break;
        case 3: // Roots
            limb(off2(m, yaw, -.45f, -.1f, .1f), off2(m, yaw, 0, .22f, 0), .16f, .2f, 7, 0x6a4a58);
            limb(off2(m, yaw, 0, .22f, 0), off2(m, yaw, .45f, -.1f, .1f), .2f, .16f, 7, 0x6a4a58);
            taper(m.x + .3f, m.y, m.z - .3f, .05f, .16f, .12f, 7, 0x7fe0d0);
            break;
        case 4: // Fish boxes
            box3(m.x, m.y, m.z, .34f, .34f, .3f, FISHBOX);
            box3(m.x, m.y + .1f, m.z, .355f, .05f, .315f, shade(FISHBOX, .8f));
            box3(m.x, m.y + .34f, m.z, .37f, .03f, .33f, shade(FISHBOX, 1.12f));
            break;
        default: // A bench, and it has been brushed
            box3(m.x, m.y + .3f, m.z, .5f, .06f, .24f, BENCH);
            box3(m.x + (side ? .36f : -.36f) * cosf(yaw), m.y, m.z, .07f, .3f, .2f, shade(BENCH, .8f));
            taper(m.x, m.y - .02f, m.z + .4f, .3f, .1f, .12f, 7, SNOWY);
        }
    }
    // A stick with two small flags, so you can see it from the path
    V p = off2(seat(k, 1), yaw, .85f, 0, .1f);
    p.y = surface(sites[TWO_PLACE + k].area, p.x, p.z);
    limb(p, (V){p.x, p.y + 1.5f, p.z}, .028f, .022f, 5, WILLOW);
    for (int i = 0; i < 2; i++) {
        V a = {p.x, p.y + 1.44f - .26f * i, p.z}, b = {p.x, a.y - .2f, p.z}, c = {p.x + .32f, a.y - .1f, p.z + .02f};
        tri(a, b, c, stripes[i]);
        tri(c, b, a, stripes[i]);
    }
}
static void straw(V m, Color band, float tilt) { // On a hook, from the side
    limb(m, (V){m.x + .02f, m.y - .02f, m.z - .05f}, .23f, .22f, 11, HAT_STRAW);
    limb((V){m.x, m.y - .01f, m.z - .05f}, (V){m.x + tilt, m.y + .02f, m.z - .1f}, .125f, .125f, 9, band);
    limb((V){m.x + tilt, m.y + .02f, m.z - .1f}, (V){m.x + tilt, m.y + .03f, m.z - .2f}, .12f, .09f, 9, HAT_STRAW);
}
static void porchThings(const Game *g, float t) {
    const Save *p = &g->p;
    float y = ground(sites[WALK_HATS].x, sites[WALK_HATS].z);
    if (dist(sites[WALK_HATS].x - eye.x, sites[WALK_HATS].z - eye.z) > 26) // Hats, and something the size of a hat
        return;
    if (inView(sites[WALK_HATS].x, sites[WALK_HATS].z, 3)) {
        const float x = 11.62f, z = -15.36f;
        box3(x, y + 1.62f, z, .5f, .07f, .03f, HANDLE);
        for (int k = -1; k <= 1; k += 2) {
            limb((V){x + .26f * k, y + 1.66f, z}, (V){x + .26f * k, y + 1.7f, z - .1f}, .02f, .02f, 4, 0xe2ae4c);
            if (!outWalking(p) && (k < 0 || livesWithYou(p)))
                straw((V){x + .26f * k, y + 1.55f, z - .06f}, k < 0 ? 0xc24f5c : 0x4f9ab8, .01f * k);
        }
    }
    const Site *s = sites + SIX_CHIME;
    if (!inView(s->x, s->z, 2))
        return;
    // A ring of willow, and whatever you've brought back for it
    float h = y + 2.02f, sway = .05f * sinf(t * 1.1f);
    V m = {s->x + sway, h, -18.05f};
    limb((V){s->x, h + .42f, -18.05f}, m, .009f, .009f, 3, 0xf0e4c8);
    for (int i = 0; i < 9; i++) {
        float a = i * 2 * PI / 9, b = a + 2 * PI / 9;
        limb((V){m.x + .2f * sinf(a), h, m.z + .2f * cosf(a)}, (V){m.x + .2f * sinf(b), h, m.z + .2f * cosf(b)}, .016f, .016f, 4, WILLOW);
    }
    for (int k = 0; k < TWO_PLACES; k++) {
        float a = k * PI / 3 + .3f, swing = .035f * sinf(t * (1.5f + .13f * k) + k);
        V top = {m.x + .2f * sinf(a), h, m.z + .2f * cosf(a)}, end = {top.x + swing, h - .26f - .05f * (k % 3), top.z + .6f * swing};
        limb(top, end, .006f, .006f, 3, 0xf0e4c8);
        if (!satAt(p, k))
            continue;
        if (k == 0) // Feather
            limb(end, (V){end.x + .02f, end.y - .2f, end.z}, .035f, .006f, 5, SNOWY);
        else if (k == 1) // Button
            limb((V){end.x, end.y - .06f, end.z - .012f}, (V){end.x, end.y - .06f, end.z + .012f}, .062f, .062f, 9, 0xe8584a);
        else if (k == 2) // A stone with a hole in it
            for (int i = 0; i < 6; i++)
                limb((V){end.x + .05f * sinf(i * PI / 3), end.y - .07f + .05f * cosf(i * PI / 3), end.z}, (V){end.x + .05f * sinf((i + 1) * PI / 3), end.y - .07f + .05f * cosf((i + 1) * PI / 3), end.z}, .026f, .026f, 5, STONE_GRAY);
        else if (k == 3) { // Acorn
            int first = nv;
            ball((V){end.x, end.y - .07f, end.z}, .042f, 0xa8f0d0);
            aglow(first);
            taper(end.x, end.y - .05f, end.z, .05f, .03f, .035f, 7, 0x7a4a34);
        } else if (k == 4) // Shell
            for (int i = -2; i <= 2; i++)
                limb((V){end.x, end.y, end.z}, (V){end.x + .035f * i, end.y - .11f + .008f * i * i, end.z}, .008f, .02f, 5, i % 2 ? 0xffb8b0 : 0xffd8d0);
        else // Icicle
            limb(end, (V){end.x, end.y - .22f, end.z}, .03f, .004f, 5, 0xc8f0ff);
    }
}
static void trickTin(int pet) {
    const Site *s = sites + TRICK_TIN + pet;
    float y = 0;
    if (!inView(s->x, s->z, 1.5f))
        return;
    // Its own stool, and the lid's never quite on
    for (int i = 0; i < 3; i++) {
        float a = i * 2 * PI / 3 + .4f;
        limb((V){s->x + .12f * sinf(a), y + .42f, s->z + .12f * cosf(a)}, (V){s->x + .2f * sinf(a), y, s->z + .2f * cosf(a)}, .03f, .025f, 5, HANDLE);
    }
    taper(s->x, y + .42f, s->z, .23f, .23f, .05f, 11, 0xc9955c);
    contact(s->area, s->x, s->z, .28f, .28f, 110);
    taper(s->x, y + .47f, s->z, .145f, .145f, .23f, 12, tinned[pet]);
    taper(s->x, y + .53f, s->z, .149f, .149f, .09f, 12, 0xfff0d2);
    taper(s->x + .015f, y + .7f, s->z, .16f, .155f, .045f, 12, shade(tinned[pet], .82f));
    ball((V){s->x + .015f, y + .77f, s->z}, .032f, 0xffd25a);
    for (int i = 0; i < 3; i++) // Three stars on the label, one for each
        ball((V){s->x - .06f + .06f * i, y + .575f, s->z - .148f + .01f * (i % 2)}, .017f, tinned[pet]);
}
static void bigHoop(const Game *g, float t) {
    const float x = sites[BIG_HOOP].x, z = sites[BIG_HOOP].z + 1.1f, r = 1.02f, mid = 1.42f;
    bool done = g->p.together & CIRCUS_DONE;
    int known = tricksKnown(&g->p);
    contact(BACK_YARD, x, z, 1.1f, .3f, 110);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x + .5f * k, 0, z - .22f}, (V){x + .34f * k, mid - .94f, z}, .045f, .04f, 6, 0xc24f5c);
        limb((V){x + .5f * k, 0, z + .22f}, (V){x + .34f * k, mid - .94f, z}, .045f, .04f, 6, 0xc24f5c);
    }
    for (int i = 0; i < 18; i++) { // Nine stripes, and one more is gold for every trick you've got
        float a = i * PI / 9, b = a + PI / 9;
        limb((V){x + r * sinf(a), mid + r * cosf(a), z}, (V){x + r * sinf(b), mid + r * cosf(b), z}, .062f, .062f, 6, i % 2 ? 0xf6f0e2 : i / 2 < known ? 0xffc93c : 0xa9b4c4);
    }
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 3; i++) {
            float w = .05f * sinf(t * 2 + i + k);
            limb((V){x + (r - .02f) * k, mid + .2f - .16f * i, z}, (V){x + (r + .24f + w) * k, mid - .18f - .2f * i, z + .05f * i}, .035f, .012f, 4, stripes[i]);
        }
    // The board says how many are needed
    limb((V){x - 1.75f, 0, z}, (V){x - 1.75f, 1.05f, z}, .04f, .035f, 5, HANDLE);
    box3(x - 1.75f, .78f, z - .05f, .42f, .46f, .03f, 0x2f4a6a);
    for (int i = 0; i < 9; i++)
        ball((V){x - 1.75f + .22f * (i % 3 - 1), .92f + .14f * (i / 3), z - .09f}, .042f, i < known ? 0xffd25a : 0x51708f);
    if (!done && !circusOn(g))
        return;
    for (int i = 0; i < 14; i++) { // Bunting along the fence, once there's been a show
        float a = -6.6f + .95f * i, dip = .16f * sinf(PI * (i % 7 + .5f) / 7), w = .03f * sinf(t * 2.2f + i);
        V p = {a, 2.35f - dip, 9.4f}, q = {a + .5f, 2.35f - dip, 9.4f}, m = {a + .25f, 1.96f - dip, 9.36f + w};
        tri(p, m, q, stripes[i % 6]);
        tri(q, m, p, stripes[i % 6]);
        limb((V){a, 2.36f - dip, 9.41f}, (V){a + .95f, 2.36f - .16f * sinf(PI * (((i + 1) % 7) + .5f) / 7), 9.41f}, .01f, .01f, 3, 0xf0e4c8);
    }
}
// Whoever's come, from the fence to the front row
static const Point crowdAt[] = {{-3.2f, 1.1f}, {-2, .7f}, {1.1f, .8f}, {2.3f, 1.2f}};
static void circusShow(const Game *g, float t) {
    int act = g->together.act, now = g->together.acting;
    const float hx = sites[BIG_HOOP].x, hz = sites[BIG_HOOP].z + 1.1f;
    static const int faces[] = {KEEPER, SHEPHERD, INNKEEPER, SMITH};
    for (int i = 0; i < COUNT(faces); i++) {
        float hop = act == CIRCUS_ACTS || act == 3 ? .13f * fabsf(sinf(t * 4.2f + i * 1.7f)) : 0;
        V at = {crowdAt[i].x, hop, crowdAt[i].z};
        visitor(g, faces[i], at, atan2f(hx - at.x, hz - at.z), 0, false);
    }
    frontRow(g, -.5f, 2, 0);
    if (livesWithYou(&g->p))
        figure(g, mateLooks[partnerOf(&g->p)], (V){3.3f, act == CIRCUS_ACTS ? .13f * fabsf(sinf(t * 4.6f)) : 0, 1.9f}, atan2f(hx - 3.3f, hz - 1.9f), 0, 83);
    // The three of them each have a tub to stand on
    static const Point tub[HOUSE_PETS] = {{-3.6f, 5.8f}, {1.25f, 5.9f}, {-1.2f, 5.1f}};
    for (int k = 0; k < 2; k++) {
        taper(tub[k].x, 0, tub[k].z, .5f, .4f, .5f, 12, stripes[2 * k]);
        taper(tub[k].x, .18f, tub[k].z, .465f, .44f, .1f, 12, 0xf6f0e2);
        taper(tub[k].x, .5f, tub[k].z, .43f, .43f, .04f, 12, 0xffd25a);
        contact(BACK_YARD, tub[k].x, tub[k].z, .55f, .55f, 130);
    }
    limb((V){tub[0].x, .5f, tub[0].z}, (V){tub[0].x, 1.05f, tub[0].z}, .04f, .035f, 6, 0xb98a60);
    limb((V){tub[0].x - .4f, 1.07f, tub[0].z}, (V){tub[0].x + .4f, 1.07f, tub[0].z}, .042f, .042f, 6, 0xb98a60);
    int beat = now / 90 % 3;
    int bird = act == 2 ? (beat == 0 ? BOWING : beat == 1 ? DANCE : UPSIDE_DOWN) : act == CIRCUS_ACTS ? BOWING : SIT;
    macaw(&(Sitter){.at = {tub[0].x, 1.12f, tub[0].z}, .turn = PI, .t = t, .size = 1.35f, .mood = bird, .look = NOWHERE});
    int cat = act == 3 ? (beat == 2 ? SLOW_BLINK : LOAF) : act == CIRCUS_ACTS ? NAP : LOAF;
    flatCat(&(Sitter){.at = {tub[1].x, .54f, tub[1].z}, .turn = PI, .t = t, .size = 1.15f, .mood = cat, .look = NOWHERE});
    // She goes round behind the hoop and comes at it from the far side. Every
    // jump is over the same bit of grass, so you can watch it until you've had enough.
    V dog = {tub[2].x, 0, tub[2].z};
    float turn = PI, pace = 0, step = 0;
    int mood = act == 4 ? (beat == 0 ? GIVE_PAW : beat == 1 ? TUMMY : SIT_DOG) : SIT_DOG;
    if (act == 5) {
        float u = now % 170 / 170.f, along = clamp((u - .18f) / .64f, 0, 1), jump = clamp((along - .3f) / .4f, 0, 1);
        dog = (V){hx, 1.05f * 4 * jump * (1 - jump) * (jump > 0 && jump < 1), hz + 3.1f - 6.4f * along};
        pace = along > 0 && along < 1 ? 1.2f : .1f;
        step = dogPhase(1.2f, 6.4f * along);
        mood = pace > 1 ? AT_HEEL : PLAY_BOW;
    }
    contact(BACK_YARD, dog.x, dog.z, .6f, .85f, 135);
    bigDog(&(Sitter){.at = dog, .turn = turn, .t = t, .size = 1.35f, .mood = mood, .look = NOWHERE, .pace = pace, .step = step, .happy = 200});
    if (act == CIRCUS_ACTS)
        for (int i = 0; i < 40; i++) {
            float q = fmodf(t * .24f + i * .137f, 1), a = i * 2.4f + t * .4f, r = .5f + 4 * fmodf(i * .381f, 1);
            V m = {hx + r * sinf(a), 4 - 4 * q, 4.6f + .6f * r * cosf(a)};
            float w = .06f + .03f * (i % 3), f = sinf(t * 5 + i);
            quad((V){m.x - w, m.y, m.z}, (V){m.x, m.y - w * f, m.z - w}, (V){m.x + w, m.y, m.z}, (V){m.x, m.y + w * f, m.z + w}, stripes[i % 6]);
        }
}
bool sittingTogether(const Game *g) {
    return g->page == TALK && g->dialog >= TWO_PLACE && g->dialog < TWO_PLACE + TWO_PLACES && outWalking(&g->p) && livesWithYou(&g->p);
}
static void bothSitting(const Game *g) {
    int k = g->dialog - TWO_PLACE;
    const Save *p = &g->p;
    static const float high[TWO_PLACES] = {0, -.02f, 0, -.1f, .02f, .02f};
    V left = seat(k, 0), right = seat(k, 1);
    left.y += high[k], right.y += high[k];
    Guest you = {p->hair, p->skin, p->style, p->coat, p->features, p->outfit | SITTING_DOWN}, mate = mateLooks[partnerOf(p)];
    mate.outfit |= SITTING_DOWN;
    figure(g, you, left, twoFace(k) + .22f, 0, 81);
    figure(g, mate, right, twoFace(k) - .3f, 0, 83);
}
static bool takingHats(const Game *g) {
    return g->page == TALK && g->dialog == WALK_HATS && walkingWithYou(&g->p) && g->together.area == g->p.area;
}
void togetherScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (p->area == FIELD)
        porchThings(g, t);
    for (int k = 0; k < TWO_PLACES; k++)
        if (sites[TWO_PLACE + k].area == p->area && inView(sites[TWO_PLACE + k].x, sites[TWO_PLACE + k].z, 3))
            placeForTwo(k);
    if (p->area == BIG_ROOM)
        for (int k = 0; k < 2; k++)
            trickTin(k);
    if (p->area == BACK_YARD) {
        trickTin(SASHA_PET);
        bigHoop(g, t);
        if (circusOn(g))
            circusShow(g, t);
    }
    if (sittingTogether(g)) {
        bothSitting(g);
        return;
    }
    if (!walkingWithYou(p) || g->together.area != p->area || partnerOf(p) < 0)
        return;
    const Together *n = &g->together;
    V at = {n->x, surface(p->area, n->x, n->z), n->z};
    if (takingHats(g))
        figure(g, mateLooks[partnerOf(p)], at, yaw + PI - .16f, 6, 83);
    else if (g->page == TALK && g->dialog == WALK_MATE)
        figure(g, mateLooks[partnerOf(p)], at, n->yaw, 6, 83);
    else if (g->page != TALK || dist(n->x - eye.x, n->z - eye.z) > 1.1f)
        keepingUp(g, mateLooks[partnerOf(p)], at, n->yaw, n->gone, n->pace, 83);
}
bool togetherCamera(const Game *g) {
    if (takingHats(g)) {
        // The first step can put a friend right behind you. Turn round
        // to hear the invitation, without changing anyone's position.
        const Together *n = &g->together;
        float toward = atan2f(n->x - g->p.x, n->z - g->p.z);
        for (int i = 0; i < 4; ++i) {
            float turn = toward + (i % 2 ? 1 : -1) * (i < 2 ? .7f : 1.9f);
            float x = n->x - 2.5f * sinf(turn), z = n->z - 2.5f * cosf(turn);
            if (cameraBlocked(g->p.area, x, z, 1.6f))
                continue;
            eye = (V){x, surface(g->p.area, n->x, n->z) + 1.62f, z};
            yaw = turn;
            pitch = .16f;
            return true;
        }
    }
    if (sittingTogether(g)) {
        int k = g->dialog - TWO_PLACE;
        const Site *s = sites + g->dialog;
        // Over their shoulders. It's the view that they've come for.
        V at = off2((V){s->x, seat(k, 0).y, s->z}, twoFace(k), 0, 0, 1.4f);
        // On the first bank a tall fir stands square in the view from
        // the right. Look past the other shoulder to see the bend.
        eye = off2((V){s->x, seat(k, 0).y, s->z}, twoFace(k), k ? 1.5f : -1.7f, k ? 1.75f : 2.24f, -2.5f);
        eye.y = fmaxf(eye.y, surface(s->area, eye.x, eye.z) + .7f); // Not in a snowdrift
        yaw = atan2f(at.x - eye.x, at.z - eye.z);
        pitch = .26f + .2f * fmaxf(0, eye.y - seat(k, 0).y - 1.75f);
        return true;
    }
    if (circusOn(g)) {
        static const float shot[CIRCUS_ACTS][5] = {{4.4f, 2.5f, -3.6f, -.5f, 3}, {-3.1f, 1.75f, 3.5f, -3.6f, 5.8f}, {1, 1.25f, 3.9f, 1.25f, 5.9f}, {-.3f, 1.5f, 2.2f, -1.2f, 5.1f}, {2.7f, 1.9f, 1.8f, -1, 5.4f}, {-.9f, 2.3f, -.9f, -1, 5.4f}};
        const float *s = shot[g->together.act - 1];
        eye = (V){s[0], s[1], s[2]};
        yaw = atan2f(s[3] - eye.x, s[4] - eye.z);
        pitch = g->together.act == 1 ? .26f : g->together.act == 5 ? .22f : .32f;
        return true;
    }
    return false;
}
static void arrow(int x, int y, unsigned way, Color c) {
    int vx = (way == RIGHT) - (way == LEFT), vy = (way == DOWN) - (way == UP);
    for (int k = -9; k <= 9; ++k)
        rect(x + vx * k - 2, y + vy * k - 2, 5, 5, c, 255);
    for (int k = 0; k <= 8; ++k)
        for (int sign = -1; sign <= 1; sign += 2)
            rect(x + vx * (9 - k) + vy * k * sign - 1, y + vy * (9 - k) + vx * k * sign - 1, 4, 4, c, 255);
}
void tricksPanel(const Game *g) {
    static const char *const whose[HOUSE_PETS] = {"Stellum", "Claude", "Sasha"};
    const Together *n = &g->together;
    int pet = trickPet(g), k = pet * TRICKS_EACH + n->row;
    if (pet < 0)
        return;
    panel(16, 16, 248, 150);
    label(32, 24, 1, GOLD, "%s", whose[pet]);
    for (int i = 0; i < TRICKS_EACH; i++) {
        int y = 62 + 32 * i;
        if (i == n->row)
            rect(26, y - 3, 228, 29, SELECTED, 255);
        icon(32, y, 22, knowsTrick(&g->p, pet * TRICKS_EACH + i) ? I_CHECK : I_PAW, knowsTrick(&g->p, pet * TRICKS_EACH + i) ? TEAL : MUTED);
        label(64, y, 0, i == n->row ? GOLD : CREAM, "%s", petTricks[pet * TRICKS_EACH + i].name);
        // Three tricks, so every other page is exactly one step away.
        touchCell(26,y-4,228,32,TOUCH_ACTION,0,
                  i == n->row ? 0 : i == (n->row+1)%TRICKS_EACH ? R : L);
        touchName(petTricks[pet * TRICKS_EACH + i].name);
    }
    for (int i = 0; i < HAND_SIGNS; i++) { // What your hands do
        int x = 456 + 58 * i;
        rect(x - 23, 27, 46, 46, i < n->at ? SELECTED : 0x21314c, 255);
        if (i == n->at)
            for (int e = 0; e < 4; e++)
                rect(e & 1 ? (e & 2 ? x + 21 : x - 23) : x - 23, e & 1 ? 27 : (e & 2 ? 71 : 27), e & 1 ? 2 : 46, e & 1 ? 46 : 2, GOLD, 255);
        unsigned direction = petTricks[k].signal[i];
        arrow(x, 50, direction, i < n->at ? TEAL : CREAM);
        touchCell(x-23,27,46,46,TOUCH_ACTION,0,direction);
        touchName(direction == LEFT ? "Point left" : direction == RIGHT ? "Point right" :
                  direction == UP ? "Point up" : "Point down");
    }
    panel(16, 330, 608, 134);
    paragraph(g->msg, 36, 344, 568, CREAM);
    if (TOUCH_UI) {
        label(36,418,0,TEAL,"Pick a trick. Tap the signs in order.");
        touchButton(477,409,124,44,"Finish",B);
    } else label(-320, 434, 0, MUTED, "L1 / R1  Trick     Arrows  Show them     B  Finish");
}
