#include "fireworks.h"

// Four posts are part of the stone basin, rather than obstacles placed
// on an illustration. Look down from the crane to see the same stops.
static V cell(int n) {
    return (V){(n % 5 - 2) * 1.892f, .271f, 3.267f + (n / 5) * 1.894f};
}
void sunkenShell(void) {
    box3(0, 0, 6.06f, 8.929f, .235f, 4.081f, 0x28536e);
    for (int s = -1; s <= 1; s += 2) {
        box3(4.795f * s, .233f, 6.109f, .08f, .226f, 3.914f, BRONZE_CAST);
        box3(0, .233f, 6.109f + 3.789f * s, 4.716f, .226f, .089f, BRONZE_CAST);
        for (int i = 0; i < 4; i++) {
            float x = s * (6.13f + .419f * (i % 2)), z = 3.18f + i * 1.956f;
            taper(x, .235f, z, .872f, .736f, 1.04f, 9, 0x835557);
            taper(x, 1.085f, z, .851f, .82f, .144f, 9, GILT_WIRE);
            box3(x - .127f * s, 1.227f, z, .517f, .664f, .548f, 0xb58358);
            if (i % 2)
                jar((V){x, 1.891f, z}, .219f, .576f, BOTTLE_BLUE);
        }
        for (int j = 0; j < 3; j++) {
            float u = 7.656f * s, v = .677f - 2.883f * j;
            box3(u, 0, v, .614f, 1.329f, 1.063f, 0x8f5c46);
            box3(u, 1.326f, v, .627f, .051f, 1.082f, 0xe5aa71);
            for (int l = -1; l <= 1; l++)
                jar((V){u, 1.371f, v + l * .601f}, .208f, .514f, l ? BANK_TEAL : BURNT_EDGE);
        }
    }
    for (int i = 0; i < 20; i++) {
        V a = cell(i);
        if (driftPost(i)) {
            taper(a.x, .235f, a.z, .581f, .463f, .872f, 8, PIPE_DARK);
            taper(a.x, .823f, a.z, .53f, .498f, .072f, 8, BURNT_EDGE);
            taper(a.x, 1.083f, a.z, .527f, .512f, .138f, 8, PUNCH);
            for (int s = -1; s <= 1; s += 2)
                linkBeam((V){a.x - .275f, 1.242f, a.z - .275f * s},
                         (V){a.x + .275f, 1.242f, a.z + .275f * s}, .062f, .062f, 5, CHALK_ASH);
        } else {
            box3(a.x, .248f, a.z, .861f, .008f, .863f,
                 i == 0 ? BANK_TEAL : (i % 2 == (i / 5) % 2 ? 0x427998 : 0x386e87));
            if (!i)
                for (int s = -1; s <= 1; s += 2) {
                    box3(a.x + .591f * s, .365f, a.z, .076f, .081f, .658f, HONEYED);
                    box3(a.x, .365f, a.z + .591f * s, .527f, .081f, .072f, HONEYED);
                }
        }
    }
    box3(0, 0, .84f, 1, .926f, .559f, FIRE_IRON);
    box3(0, .924f, .84f, 1.048f, .078f, .63f, GILT_WIRE);
    for (int i = -1; i <= 1; i++) {
        taper(.519f * i, .979f, .84f, .101f, .08f, .383f, 6, BURNT_EDGE);
        ball((V){.519f * i, 1.367f, .84f}, .148f, FROTH);
    }
    box3(4.69f, 0, -3.61f, .96f, .919f, .63f, BURNT_EDGE);
    box3(4.69f, .914f, -3.61f, .652f, .064f, .428f, CHALK_ASH);
    for (int j = 0; j < 5; j++)
        box3(4.581f, .988f, -3.894f + j * .147f, .471f, .01f, .019f, PIPE_DARK);
    jar((V){5.446f, .873f, -3.23f}, .151f, .462f, BANK_TEAL);
}
void furnaceStore(const Game *g) {
    int n = driftAt(g->p.furnace);
    float t = g->poseTime * DT;
    if (g->page != FURNACE_PAGE)
        figure(g, (Guest){4, 2, 3, 4, 4, FERRY_COAT}, (V){-4.64f, 0, -3.68f}, PI + .163f,
               g->page == TALK && g->dialog == RUSK_PORTER ? 0 : 3.44f, RUSK_PORTER);
    if (chosenRepair(&g->p) == OLD_FLOAT)
        return;
    V a = cell(n);
    if (g->page == FURNACE_PAGE && g->furnace.tick) {
        V prev = cell(g->furnace.prev);
        float v = g->furnace.tick / 16.f;
        a.x += (prev.x - a.x) * v;
        a.z += (prev.z - a.z) * v;
    }
    a.y += .253f + .055f * sinf(3.17f * t);
    taper(a.x, a.y - .211f, a.z, .358f, .516f, .164f, 9, BURNT_EDGE);
    taper(a.x, a.y - .053f, a.z, .521f, .408f, .319f, 9, GILT_WIRE);
    taper(a.x, a.y + .243f, a.z, .406f, .247f, .157f, 9, HONEYED);
    taper(a.x, a.y + .404f, a.z, .176f, .134f, .149f, 7, FIRE_IRON);
    for (int j = 0; j < 4; j++) {
        float u = t * 2.26f + j * 1.57f;
        box3(a.x + .689f * sinf(u), .271f, a.z + .607f * cosf(u), .101f, .007f, .043f, FROTH);
    }
}
void crocusBud(V at, int id, bool open) {
    V tip = add(at, (V){.052f * sinf(id), .224f + .047f * cosf(id), .045f}, 1);
    Color c = id & 1 ? DAWN_CROCUS : 0xffefcb;
    linkBeam(at, tip, .032f, .027f, 4, 0x76bc70);
    if (!open) {
        linkBeam(tip, add(tip, (V){0, .169f, 0}, 1), .067f, .03f, 5, c);
        return;
    }
    for (int i = 0; i < 4; i++) {
        float a = i * PI / 2 + id;
        V v = add(tip, (V){sinf(a), .581f, cosf(a)}, .185f);
        linkBeam(tip, v, .032f, .084f, 4, c);
    }
    linkBeam(tip, add(tip, (V){0, .156f, 0}, 1), .045f, .033f, 5, HONEYED);
}
void seamShell(void) {
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 5.31f, z = 1.94f;
        taper(x, .014f, z, 1.02f, .781f, .681f, 8, 0x47465c);
        taper(x, .662f, z, .846f, .832f, .097f, 10, GILT_WIRE);
        taper(x, .749f, z, .753f, .712f, .218f, 10, 0x3e5062);
        for (int j = 0; j < 8; j++) {
            float u = s * (8.824f - .69f * sinf(j * 1.53f)), v = -8.296f + 2.287f * j;
            V crown = {u, 4.198f + .428f * cosf(j), v};
            linkBeam((V){u, 0, v}, crown, .588f, .239f, 7, 0x704958);
            for (int k = 0; k < 3; k++) {
                V toe = {u - s * (.71f + .418f * k), .014f, v - 1.024f + k};
                V knee = add(toe, (V){s * .385f, .627f, .074f}, 1);
                linkBeam(toe, knee, .05f, .173f, 5, 0xb38663);
                linkBeam(knee, (V){u, 1.229f, v}, .172f, .296f, 5, 0x805049);
                linkBeam(crown, (V){toe.x - 1.439f * s, 5.58f, toe.z * 1.068f}, .233f, .116f, 6,
                         0xa57267);
            }
        }
    }
    taper(0, 0, -5.08f, 1.03f, .921f, .527f, 9, 0x705353);
    taper(0, .522f, -5.08f, .765f, .735f, .055f, 10, HOT_EDGE);
    for (int j = -1; j <= 1; j++) {
        float x = j * .85f;
        V toe = {x * 1.329f, .084f, 6.99f};
        V b = {x * .74f, 1.43f, 7.94f};
        linkBeam(toe, b, .181f, .248f, 7, 0x694558);
        linkBeam(b, (V){x * 2.817f, 4.388f, 10.65f}, .247f, .321f, 6, 0x95715d);
    }
    V joints[] = {
        {0, .037f, -5.08f}, {-5.31f, .037f, 1.94f}, {5.31f, .037f, 1.94f}, {0, .037f, 7.91f}};
    for (int i = 0; i < 3; i++)
        linkBeam(joints[i], joints[i + 1], .148f, .148f, 6, i == 2 ? 0x966b9a : 0xbaa68a);
}
void furnaceGarden(const Game *g) {
    unsigned k = g->p.furnace;
    const Furnace *w = &g->furnace;
    if (g->page == FURNACE_PAGE && w->mode == PETAL_DIAL) {
        unsigned factor = w->site == WEST_PETAL ? WEST_CUT : EAST_CUT;
        k = (k & ~(3u * factor)) | (unsigned)w->row * factor;
    }
    int stage = petalFlow(k);
    float t = g->poseTime * DT;
    for (int s = -1; s <= 1; s += 2) {
        int n = (k / (s > 0 ? EAST_CUT : WEST_CUT)) & 3;
        V c = {s * 5.31f, .988f, 1.94f};
        if (n) {
            V goal = s < 0 ? (n == 2 ? (V){5.31f, 1, 1.94f} : (V){-7, 1, -3})
                           : (n == 1 ? (V){0, 1, 7.91f} : (V){6, 1, -6});
            float a = atan2f(goal.x - c.x, goal.z - c.z);
            V delta = {sinf(a), 0, cosf(a)};
            linkBeam(c, add(c, delta, n == 1 ? .379f : .71f), .076f, .084f, 6, HONEYED);
        } else
            box3(c.x, c.y, c.z, .577f, .031f, .112f, 0x9ea0ad);
    }
    V nodes[] = {
        {0, .115f, -5.08f}, {-5.31f, .115f, 1.94f}, {5.31f, .115f, 1.94f}, {0, .115f, 7.91f}};
    for (int i = 0; i < 3; i++) {
        V a = nodes[i], b = nodes[i + 1];
        V d = {b.x - a.x, .016f, b.z - a.z};
        for (int j = 1; j <= 6; j++) {
            V q = add(a, d, j / 7.f);
            q.z += .41f * (j % 2 ? -1 : 1);
            q.y = .048f;
            crocusBud(q, 2 * j + (i == 2), stage > i);
        }
        if (stage > i) {
            for (int j = 0; j < 5; j++) {
                V p = add(a, d, fmodf(j * .2f + t * .183f, 1));
                p.y = .191f;
                box3(p.x, p.y, p.z, .081f, .061f, .091f, j % 2 ? HOT_EDGE : HONEYED);
            }
        }
    }
    for (int j = 0; j < 6; j++) {
        float u = fmodf(t * .43f + j / 6.f, 1);
        float z = (k & CHANNEL_CUT) && j % 2 ? 7.61f : -5.08f;
        float x = .446f * sinf(4.982f * u + j);
        taper(x, .577f + u * 1.218f, z, .095f * (1 - u), .112f * (1 - u), .241f, 5,
              j % 2 ? HONEYED : 0xe4c4af);
    }
}
