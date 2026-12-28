#include "ironhouse.h"

// Cuff to the north. Each knuckle hinges independently as the arm
// bears down. The same piece lies on the speaking table at glove scale.
void brassHand(V c, int side, float s, float curl, Color metal, Color trim) {
    V palm = add(c, (V){0, 0, 1}, s * .354f);
    linkBeam(palm, add(c, (V){0, 0, 1}, s * 1.078f), s * .413f, s * .64f, 8, metal);
    for (int j = 0; j < 2; j++) {
        V band = add(palm, (V){0, 0, 1}, s * (.119f + j * .511f));
        linkBeam(band, add(band, (V){0, 0, 1}, s * .091f), s * (.487f + j * .157f),
                 s * (.516f + j * .157f), 8, trim);
    }
    box3(c.x, c.y, c.z, .583f * s, .244f * s, .424f * s, metal);
    taper(c.x, c.y + .218f * s, c.z, .371f * s, .216f * s, .122f * s, 6, trim);
    taper(c.x, c.y + .338f * s, c.z, .167f * s, .096f * s, .093f * s, 6, metal);
    for (int j = 0; j < 4; j++) {
        float dx = (j - 1.5f) * side;
        float l = s * (j == 0 ? .208f : j == 2 ? .39f : .307f);
        V fist = add(c, (V){dx * .287f, .022f, -.346f}, s);
        V knuckle = add(fist, (V){dx * .081f, .032f + curl * .14f, -1}, l);
        V tip = add(knuckle, (V){dx * .06f, -.24f - .79f * curl, -.93f + curl * .865f}, l);
        linkBeam(fist, knuckle, .155f * s, .135f * s, 6, trim);
        linkBeam(knuckle, tip, .144f * s, .104f * s, 6, metal);
    }
    V thumb = add(c, (V){side * .548f, -.03f, .26f}, s);
    V bend = add(c, (V){side * .844f, -.137f, -.142f}, s);
    linkBeam(thumb, bend, .237f * s, .172f * s, 6, trim);
    linkBeam(bend, add(bend, (V){-side * (.07f + .231f * curl), -.187f, -.392f}, s), .179f * s,
             .076f * s, 6, metal);
}

static void grate(bool upper) {
    box3(0, 13.69f, 0, 16, .19f, 14, HALL_DARK);
    box3(0, 13.924f, 0, 5.72f, .062f, 4.21f, upper ? 0x32395a : 0x613146);
    for (int i = -3; i <= 3; i++) {
        float x = 1.59f * i;
        box3(x, 13.993f, 0, .776f, .012f, 4.12f,
             upper ? ((i & 1) ? 0x47426a : 0x4d5472) : ((i & 1) ? 0x74394c : 0x813e4b));
        for (int j = -1; j <= 1; j += 2)
            box3(x, 14.01f, j * 3.86f, .09f, .028f, .096f, INLAY);
    }
    for (int i = -1; i <= 1; i += 2) {
        box3(i * 5.632f, 14.056f, 0, .094f, .138f, 4.23f, BRONZE_CAST);
        box3(0, 14.056f, i * 4.211f, 5.72f, .138f, .094f, BRONZE_CAST);
        box3(i * 6.31f, 13.954f, 0, .454f, .037f, 4.18f, upper ? COLD_PANE : FAIR_COAL);
        for (int j = -4; j <= 4; j++)
            box3(i * 6.31f, 14.002f, j * .934f, .549f, .065f, .142f, HALL_IRON);
    }
}

// The line on the floor is the actual guard boundary. On the upper
// gear the reflection keeps its broken outline after the chain sounds.
static void valveDisc(const Game *g, int lane) {
    const Palace *w = &g->palace;
    const RailFight *r = &w->rail;
    float x = valveX(lane);
    bool show = gloveKnown(g);
    bool real = w->target == lane;
    bool other = w->mirror && 2 - w->target == lane;
    bool reset = r->stage == RESET_GLOVE;
    bool target = real && show && !reset;
    bool ghost = !reset && ((!show && real) || (other && !r->flare));
    bool drop = target && r->stage == DROP_GLOVE;
    bool raised = practiceOpen(&g->p) && g->p.area == UPPER_GEAR;
    float radius = raised ? 1.06f : 1.28f;
    V c = {x, 14.03f, railDepth(g, lane)};
    Color light = reset && real ? BURNT_EDGE
                  : target      ? (drop ? WHITE_GLASS : WARM_PANE)
                  : ghost       ? COLD_PANE
                                : INLAY;
    winterHoop(c, radius + .1f, radius + .097f, 20, 0, reset && real ? 0x621927 : HALL_DARK);
    c.y += .018f;
    winterHoop(c, radius, target ? .179f : .093f, 24, ghost ? 2 : 0, light);
    winterHoop(c, .55f, .153f, 12, 0, light);
    for (int i = 0; i < 4; i++) {
        float a = i * PI * .5f + .785f;
        V u = {sinf(a), 0, cosf(a)};
        linkBeam(add(c, u, .533f), add(c, u, radius - .169f), .054f, .08f, 4, light);
        if (target) {
            float n = drop ? .055f : .155f + .081f * sinf(r->age * .138f);
            V f = add(c, u, radius + .018f + n);
            V left = {u.z, 0, -u.x};
            V h = add(c, u, radius - .177f + n);
            h.y += .071f;
            quad(add(f, left, .212f), h, add(f, left, -.212f), add(f, u, -.044f), WHITE_GLASS);
        }
    }
    if (drop) {
        c.y += .051f;
        winterHoop(c, .23f + (radius - .355f) * r->tick / r->length, .103f, 24, 0, FAIR_COAL);
    }
    if (r->vine && w->root == lane) {
        c.y += .115f;
        for (int i = 0; i < 7; i++) {
            float a = i * 2 * PI / 7;
            V u = {sinf(a), 0, cosf(a)}, b = add(c, u, 1.026f);
            V leaf = add(b, (V){u.z, .6f + .157f * sinf(r->age * .09f + i), -u.x}, .54f);
            linkBeam(b, leaf, .104f, .041f, 5, 0x88d282);
            linkBeam(leaf, add(leaf, u, -.35f), .116f, .005f, 4, 0xd8eb8e);
        }
    }
}

static void reach(const Game *g, bool reflection) {
    const Palace *w = &g->palace;
    const RailFight *r = &w->rail;
    float t = 1.f - (float)r->tick / r->length;
    bool down = r->stage == DROP_GLOVE;
    float z = down ? t * t : r->stage == RESET_GLOVE ? 1 - clamp(t * 3, 0, 1) : 0;
    bool split = w->mirror && !r->flare;
    bool known = gloveKnown(g);
    float x = valveX(reflection ? 2 - w->target : w->target);
    int side = x > 0 ? 1 : x < 0 ? -1 : r->beat & 1 ? 1 : -1;
    // The hand slides out of the housing, hesitates and falls all the
    // way to the floor. Frost stretches this motion with the warning.
    float slide = r->stage == AIM_GLOVE ? clamp(t * 3.72f, 0, 1) : 1;
    slide *= slide * (3 - 2 * slide);
    if (reflection && known) {
        slide *= .62f;
        z = 0;
    }
    bool turn = !split && w->mirror && down;
    float hand = turn ? x + side * 2.49f * z : x;
    V palm = {hand, 15.811f - 1.285f * z + .069f * sinf(r->age * .137f) * (1 - z),
              3.52f - slide * 2.14f - z * 2.145f};
    if (practiceOpen(&g->p) && g->p.area == UPPER_GEAR)
        palm.z += z * (railDepth(g, w->target) + .82f);
    V bolt = {side * 4.778f, 14.344f, 3.511f};
    V elbow = {(bolt.x + hand) * .5f, 16.1f + .581f * slide, 3.013f - .916f * z};
    Color trim = r->chill ? FROTH : split && (!known || reflection) ? COLD_PANE : GILT_WIRE;
    Color plate = reflection && known ? BOTTLE_BLUE : r->chill ? HOUSE_BLUE : HALL_IRON;
    linkBeam(bolt, elbow, .421f, .29f, 7, plate);
    linkBeam(elbow, add(palm, (V){0, 0, 1}, .867f), .331f, .273f, 7, trim);
    taper(elbow.x, elbow.y - .258f, elbow.z, .506f, .386f, .533f, 8, plate);
    taper(elbow.x, elbow.y + .274f, elbow.z, .314f, .206f, .076f, 8, trim);
    brassHand(palm, side, .913f, .221f + .769f * z, plate, trim);
    if (r->flare) {
        V top = {palm.x, palm.y + .508f, palm.z};
        winterHoop(top, .857f, .082f, 16, 4, WHITE_GLASS);
    }
}

static void catchRing(const Palace *w) {
    const RailFight *r = &w->rail;
    V c = {r->tx, 14.452f, r->tz};
    Color light = w->opening < 13 ? FAIR_COAL : HONEYED;
    taper(c.x, 14.027f, c.z, .614f, .51f, .413f, 10, BRONZE_CAST);
    winterHoop(c, .495f, .473f, 16, 0, HALL_DARK);
    winterHoop(c, .731f, .127f, 16, 0, light);
    for (int s = -1; s <= 1; s += 2) {
        linkBeam(add(c, (V){s, .29f, 1}, -.273f), add(c, (V){s, .29f, 1}, .273f), .079f, .079f, 6,
                 WHITE_GLASS);
        V point = add(c, (V){s, 0, 0}, .644f);
        linkBeam(point, add(point, (V){s, 1, 0}, .397f), .136f, .086f, 6, light);
    }
}

void gloveFloor(const Game *g) {
    const Palace *w = &g->palace;
    const RailFight *r = &w->rail;
    grate(g->p.area == UPPER_GEAR);
    if (practiceOpen(&g->p) && g->p.area == UPPER_GEAR) {
        // Thin diagonal planks join the three solid plates. Ice is
        // speckled with crossbars, also readable with the sound off.
        // The planks share a height. Leave a narrow seam even between
        // the brightest two or the depth buffer picks a different face.
        const float span = valveX(2), step = .093f, plank = span * step * .46f;
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j <= 5; j++) {
                float f = .268f + j * step;
                float z = railDepth(g, 1) * (1 - f) + railDepth(g, 0) * f;
                float x = span * s * f;
                box3(x, 14.017f, z, plank, .009f, .36f,
                     r->chill ? FROTH
                     : j % 2  ? BRONZE_CAST
                              : HONEYED);
                if (r->chill)
                    box3(x, 14.031f, z, plank * .83f, .007f, .042f, WHITE_GLASS);
            }
        }
    }
    for (int i = 0; i < 3; i++)
        valveDisc(g, i);
    if (w->mirror && !r->flare)
        reach(g, true);
    reach(g, false);
    if (w->opening)
        catchRing(w);
    V pos = {r->x, 14.119f, r->z};
    winterHoop(pos, .433f, .421f, 16, 0, HALL_DARK);
    if (r->guard || r->chill || r->evade || r->steam)
        winterHoop(add(pos, (V){0, 1, 0}, .031f), .78f, .113f, 16, r->guard ? 0 : 4,
                   r->steam   ? FAIR_COAL
                   : r->guard ? HONEYED
                              : FROTH);
    if (w->lesson.bell)
        winterHoop(add(pos, (V){0, 1, 0}, .091f), .874f, .057f, 12, 3, HONEYED);
    if (r->spark) {
        float u = 1 - r->spark / 18.f;
        for (int i = 0; i < 9; i++) {
            V dir = {sinf(i * 2.399f), .24f, cosf(i * 2.399f)};
            V p = add((V){r->tx, 14.672f + u * (1 - u) * 2.91f, r->tz}, dir, u + .407f);
            linkBeam(p, add(p, dir, .251f), .068f, .024f, 4, i % 2 ? WHITE_GLASS : FAIR_COAL);
        }
    }
    traveler(g, pos, r->heading);
}
