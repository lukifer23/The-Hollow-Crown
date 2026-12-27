#include "desert.h"
#include "manners.h"

static const Guest tavi = {2, 4, 2, 0, 1, SMITH_APRON};
static void mender(const Game *g, bool chat) {
    figure(g, tavi, (V){6.22f, 0, -24}, -2.754f, chat ? 0 : 3.2f, TAVI);
}
static void cups(V p, Color c) {
    taper(p.x, p.y, p.z, .083f, .106f, .154f, 8, c);
    taper(p.x, p.y + .152f, p.z, .093f, .093f, .016f, 8, DATEWOOD);
    ball((V){p.x + .116f, p.y + .082f, p.z}, .04f, c);
}
static void bloom(V root, float h, float t, bool lamp) {
    V neck = {root.x + .057f * sinf(t + root.x * 2), root.y + h, root.z};
    limb(root, neck, .018f, .014f, 4, FROND);
    for (int i = -1; i <= 1; i += 2) {
        V fork = between3(root, neck, .386f + .128f * i);
        V leaf = {fork.x + .23f * i, fork.y + .17f, fork.z + .06f};
        V mid = between3(fork, leaf, .52f);
        quad(fork, (V){mid.x, mid.y + .074f, mid.z}, leaf, (V){mid.x, mid.y - .078f, mid.z},
             YOUNG_FERN);
    }
    for (int i = 0; i < 7; i++) {
        float a = i * 2 * PI / 7, u = .214f * sinf(a), v = .214f * cosf(a);
        V end = {neck.x + u, neck.y + v * .754f + .046f, neck.z + v * .661f};
        V side = {v * .302f, -u * .212f, -u * .142f};
        V mid = between3(end, neck, .443f);
        V l = add(mid, side, 1), r = add(mid, side, -1);
        quad3(neck, l, end, r, lamp ? 0xc03a9f : OLD_RED, lamp ? NIGHT_PETAL : BRIGHT_PETAL, MILK,
              lamp ? NIGHT_PETAL : BRIGHT_PETAL);
    }
    ball((V){neck.x, neck.y + .031f, neck.z - .025f}, .064f, GOLD_LEAF);
}
void flowerMinute(const Game *g, bool lower) {
    float x = lower ? -8 : -9, z = lower ? 14 : -18, h = lower ? 1.5f : 0;
    unsigned k = g->p.sundrift;
    bool alive = k & (lower ? LAMP_GARDEN : SUN_GARDEN);
    float t = g->poseTime * DT;
    taper(x, h - .03f, z, 1.6f, 1.532f, .339f, 14, lower ? 0x865588 : OCHRE);
    taper(x, h + .288f, z, 1.573f, 1.587f, .129f, 14, MILK);
    taper(x, h + .392f, z, 1.386f, 1.395f, .069f, 14, alive ? FROND : 0xb47339);
    for (int i = -1; i <= 1; i += 2) {
        float u = x + i * .72f;
        // Shift tokens are paired even when the garden has dried up.
        box3(u, h + .453f, z - .942f, .204f, .278f, .054f, DATEWOOD);
        if (i < 0)
            petalRosette((V){u, h + .6f, z - 1.01f}, .116f, 7, GOLD_LEAF);
        else
            box3(u, h + .51f, z - 1.017f, .061f, .165f, .023f, TOPAZ);
        if (!alive)
            continue;
        // The low seat fits into the back rim. Mugs stand forward of
        // the sitters, out of the reach of the big gloves.
        box3(u, h + .147f, z + 1.018f, .325f, .538f, .353f, DATEWOOD);
        box3(u, h + .649f, z + 1.016f, .351f, .095f, .397f, TILE);
        box3(u, h + .711f, z + 1.348f, .328f, .561f, .075f, TILE);
        box3(u, h + 1.245f, z + 1.348f, .356f, .081f, .088f, GOLD_LEAF);
        box3(u, h + .511f, z + .20f, .231f, .455f, .207f, DATEWOOD);
        box3(u, h + .922f, z + .20f, .266f, .095f, .247f, OCHRE);
        cups((V){u, h + 1.017f, z + .19f}, i < 0 ? GOLD_LEAF : TOPAZ);
    }
    if (!alive)
        return;
    for (int j = 0; j < 11; j++) {
        float u = j < 8 ? ((j % 4) - 1.5f) * .551f : (j - 9) * .26f;
        V foot = {x + u + .063f * sinf(j * 2), h + .446f, z + (j / 4) * .436f - .643f};
        bloom(foot, .258f + j / 4 * .137f + .062f * sinf(j * 4), t + j, lower);
    }
    if (k & GARDEN_SHOOT)
        bloom((V){x + 1.192f, h + .45f, z + .017f}, .963f, t * .63f, !lower);
    if (g->page != SAND_PAGE || (g->sand.mode != SAND_REST && g->sand.mode != SAND_CUPS))
        return;
    Guest off = tavi;
    off.outfit |= SITTING_DOWN;
    Guest keeper = {4, 4, 1, 3, 3, NIGHTCOAT | SITTING_DOWN};
    figure(g, off, (V){x - .73f, h + .035f, z + 1.062f}, PI - .518f, 0, TAVI);
    figure(g, keeper, (V){x + .73f, h + .035f, z + 1.062f}, -PI + .518f, 0, LAMP_BED);
    float u = x + .068f, y = h + 1.022f;
    box3(u, h + .46f, z + .54f, .192f, .545f, .185f, DATEWOOD);
    box3(u, y - .03f, z + .54f, .248f, .045f, .237f, TILE);
    float k0 = g->sand.mode == SAND_CUPS ? clamp(g->sand.age / 38.f, 0, 1) : 0;
    float move = k0 * k0 * (3 - 2 * k0);
    float ax = u + .447f * move, az = z + .54f - .213f * move, ay = y + .26f * sinf(PI * move);
    taper(ax, ay, az, .073f, .114f, .11f, 8, TILE);
    taper(ax, ay + .1f, az, .098f, .023f, .071f, 8, MILK);
    for (int i = 0; i < 6; i++) {
        float f = fmodf(t * .37f + i / 3.f, 1);
        V vapor = {x + (i % 2 ? .72f : -.72f) + .043f * sinf(f * 6), h + 1.186f + f * .315f,
                   z + .19f};
        limb(vapor, (V){vapor.x + .023f, vapor.y + .044f, vapor.z}, .016f, .014f * (1 - f), 4,
             MILK);
    }
}
void desertLife(const Game *g) {
    if (g->p.area == UNDERGLASS) {
        cisternLife(g);
        return;
    }
    movingClocks(g);
    flowerMinute(g, false);
    if (g->p.sundrift & LATCH_ONE) {
        box3(13, .314f, -22, .701f, .057f, .721f, CLOCK_BLUE);
        for (int i = 0; i < 4; i++)
            box3(13, .358f, -22.556f + i * .282f, .532f, .024f, .069f, GOLD_LEAF);
    } else
        box3(13, .305f, -22, .661f, .058f, .113f, OLD_BRASS);
    mender(g, false);
}
static void minuteView(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - from.x, at.z - from.z);
    pitch = atan2f(from.y - at.y, dist(at.x - from.x, at.z - from.z));
    setSightline();
}
bool sandCamera(const Game *g) {
    bool talk = g->page == TALK && g->dialog == TAVI;
    if (!talk && (g->page != SAND_PAGE || g->sand.book))
        return false;
    int m = g->sand.mode;
    if (talk || m == SAND_INTRO || m == SAND_TELL || m == SAND_FIT) {
        minuteView((V){5.259f, 1.379f, -26.284f}, (V){6.22f, 1.142f, -24});
        mender(g, true);
    } else if (m == SAND_REST || m == SAND_CUPS) {
        bool lower = g->p.area == UNDERGLASS;
        float x = lower ? -8 : -9, z = lower ? 14 : -18, h = lower ? 1.5f : 0;
        minuteView((V){x, h + 1.98f, z - 2.952f}, (V){x, h + 1.326f, z + .687f});
        flowerMinute(g, lower);
    } else if (m == SAND_BED) {
        bool lower = g->p.area == UNDERGLASS;
        if (lower)
            minuteView((V){-9.471f, 3.47f, 10.893f}, (V){-7.977f, 1.971f, 14});
        else
            minuteView((V){-10.219f, 1.92f, -21.44f}, (V){-8.942f, .508f, -18});
        flowerMinute(g, lower);
    } else if (m == SAND_MINUTE || m == SAND_CHOOSE || m == SAND_CHECK || m == SAND_WOKEN) {
        minuteView((V){1.17f, 4.39f, 9.331f}, (V){0, 3.527f, 15.6f});
        cisternLife(g);
    } else if (m == SAND_BELOW) {
        minuteView((V){2.09f, 6.989f, 22.29f}, (V){0, 3.02f, 28});
        movingClocks(g);
    } else if (m == SAND_LENS) {
        minuteView((V){10.385f, 1.298f, .118f}, (V){11, .503f, 2.33f});
        cisternLife(g);
    } else
        return false;
    return true;
}
