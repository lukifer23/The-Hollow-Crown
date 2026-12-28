#include "ironhouse.h"

static void lamp(V v) {
    taper(v.x, v.y, v.z, .163f, .133f, .082f, 6, FIRE_IRON);
    taper(v.x, v.y + .081f, v.z, .119f, .123f, .296f, 6, HONEYED);
    taper(v.x, v.y + .376f, v.z, .188f, .037f, .107f, 6, FIRE_IRON);
    wheel(add(v, (V){0, 1, 0}, .538f), .083f, .024f, 8, BRONZE_CAST);
}

static void wrappedBrick(V v) {
    box3(v.x, v.y + .116f, v.z, .204f, .108f, .134f, FAIR_COAL);
    box3(v.x, v.y + .167f, v.z, .217f, .034f, .142f, LINEN);
    box3(v.x, v.y + .118f, v.z, .047f, .116f, .159f, BURNT_EDGE);
}

// The old seat becomes the loading point. A gap stays open in the
// middle for the person waiting for the six o'clock bell.
static void twoLamps(bool street) {
    float x = sites[ASH_WATCH].x, z = sites[ASH_WATCH].z + .36f;
    for (int i = -1; i <= 1; i += 2) {
        float u = x + i * .736f;
        if (!street) {
            lamp((V){u, .589f, z});
            continue;
        }
        wrappedBrick((V){u, .593f, z});
        wrappedBrick((V){u, .833f, z});
        V c = {u, .341f, z - .361f};
        wheel(c, .343f, .058f, 10, BRONZE_CAST);
        for (int j = 0; j < 3; j++) {
            V d = {sinf(j * PI / 3), cosf(j * PI / 3), 0};
            linkBeam(add(c, d, -.315f), add(c, d, .315f), .028f, .028f, 4, FIRE_IRON);
        }
        plaque(u, .341f, z - .408f, .056f, HONEYED);
    }
}

static void plateOfToast(V m, int dish, float time) {
    float x = m.x, z = m.z, y = m.y;
    taper(x, y, z, .234f, .287f, .043f, 10, WHITE_GLASS);
    winterHoop((V){x, y + .044f, z}, .272f, .018f, 16, 0, BOTTLE_BLUE);
    y += .053f;
    if (dish == 1) {
        taper(x, y, z, .186f, .166f, .084f, 8, OAK);
        taper(x, y + .083f, z, .167f, .147f, .025f, 8, HONEYED);
        box3(x + .03f, y + .131f, z, .058f, .024f, .043f, LINEN);
    } else if (dish == 2) {
        box3(x, y + .035f, z, .156f, .033f, .159f, INLAY);
        box3(x, y + .069f, z, .139f, .007f, .142f, HONEYED);
        linkBeam((V){x + .116f, y + .03f, z - .112f}, (V){x + .189f, y + .197f, z - .135f}, .058f,
                 .049f, 5, INLAY);
        // The little corner has two ears.
        for (int j = -1; j <= 1; j += 2)
            taper(x + .19f + j * .036f, y + .207f, z - .134f, .033f, .012f, .069f, 5, OAK);
    } else {
        taper(x, y, z, .146f, .182f, .083f, 8, BURNT_EDGE);
        for (int i = 0; i < 2; i++)
            taper(x, y + .089f + i * .051f, z, .197f, .172f, .053f, 9, i ? HONEYED : BRONZE_CAST);
        float u = x + .343f;
        box3(u, y, z, .031f, .017f, .283f, COLD_PANE);
        ball((V){u, y, z - .223f}, .067f, COLD_PANE);
        float a = z + .046f + .018f * sinf(time * 4.18f);
        V face = {u - .074f, y + .144f, a};
        ball((V){u + .021f, y + .081f, a}, .076f, HALL_IRON);
        ball(face, .066f, HALL_IRON);
        for (int j = -1; j <= 1; j += 2)
            ball(add(face, (V){.027f, .056f, j * .048f}, 1), .038f, EGGPLANT);
        ball(add(face, (V){-.061f, .004f, -.027f}, 1), .018f, GILT_WIRE);
        linkBeam((V){u + .054f, y + .084f, a}, (V){u + .109f, y + .064f, a + .132f}, .016f, .009f,
                 4, EGGPLANT);
    }
}

void firstMorning(const Game *g) {
    const Save *p = &g->p;
    bool street = p->palace & STREET_FIRES;
    if (p->area == EMBERFALL) {
        if (!inView(sites[NUB].x - .614f, sites[NUB].z, 1))
            return;
        // Nub still carries his own light.
        for (int i = 0; i < 2; i++) {
            V v = {sites[NUB].x - .556f, 0, sites[NUB].z + .48f * i};
            if (street)
                wrappedBrick(v);
            else
                lamp(v);
        }
        return;
    }
    if (inView(sites[ASH_WATCH].x, sites[ASH_WATCH].z, 2))
        twoLamps(street);
    float x = sites[BREAD_STOOL].x, z = sites[BREAD_STOOL].z;
    bool eating = g->page == PALACE_PAGE;
    if (!eating && !inView(x, z, 2))
        return;
    // The legs fold underneath. Keep the old main road walkable,
    // including for travelers who saved on the cobbles.
    winterHoop((V){x, .032f, z}, .789f, .742f, 20, 0, EGGPLANT);
    winterHoop((V){x, .042f, z}, .676f, .057f, 20, 0, HONEYED);
    if (!eating) {
        taper(x, .04f, z, .274f, .339f, .124f, 10, BRONZE_CAST);
        taper(x, .163f, z, .334f, .279f, .047f, 10, LINEN);
        for (int i = -1; i <= 1; i += 2)
            box3(x + i * .12f, .213f, z, .027f, .007f, .192f, VESKA_RED);
        return;
    }
    stool(x, z, .642f, VESKA_RED);
    traveler(g, (V){x, 0, z}, PI + .358f);
    int dish = (p->palace & DAWN_PLATE) / PLATE_STEP;
    if (!dish)
        dish = g->palace.row + 1;
    V center = {x - .227f, .79f, z - .691f};
    legs(center.x, center.z, .589f, .232f, .772f, OAK);
    box3(center.x, .741f, center.z, .794f, .047f, .309f, HONEYPINE);
    box3(center.x, .79f, center.z, .739f, .011f, .289f, LINEN);
    float t = g->poseTime * DT;
    plateOfToast(add(center, (V){.021f, .012f, 0}, 1), dish, t);
    float u = x - .698f;
    taper(u, .813f, center.z, .13f, .154f, .218f, 8, BOTTLE_BLUE);
    taper(u, 1.026f, center.z, .131f, .132f, .009f, 8, OAKDARK);
    wheel((V){u - .129f, .93f, center.z}, .073f, .027f, 8, BOTTLE_BLUE);
    steam(u, 1.046f, center.z, t, .082f);
}
