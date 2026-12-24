#include "wall.h"
#include "dungeon.h"

// The village road, the river bend and the weighing arch share a mark.
// A player can follow the long antenna even with the needle turned off.
static void chalk(float x, float y, float z) {
    Color c = 0xfff5d2;
    dais(x, y, z, .188f, .188f, 8, c);
    for (int s = -1; s <= 1; s += 2) {
        V tip = {x + .303f * s, y, z + .27f};
        tri((V){x + .44f * s, y, z}, (V){x + .183f * s, y, z - .154f}, tip, c);
        limb((V){x + .061f * s, y, z + .13f}, (V){x + .28f * s, y, z + .41f}, .033f, .024f, 3, c);
        for (int j = 0; j < 3; j++) {
            float v = z - .24f + .11f * j;
            limb((V){x + s * .09f, y, v + .099f}, (V){x + .349f * s, y, v - .082f}, .026f, .021f, 3,
                 c);
        }
    }
    limb((V){x - .28f, y, z + .41f}, (V){x - .71f, y, z + .217f}, .043f, .028f, 3, c);
    dais(x - .735f, y, z + .21f, .053f, .053f, 6, c);
}

static V mud(float x, float z) {
    // Sample the river bank at each corner. A flat disk sank halfway
    // through the slope and made the tip of the boot look like a fin.
    return (V){x, ground(x, z) + .044f, z};
}
static void prints(float x, float z) {
    // Rounded toe, narrow instep, then the heel. The same hobnail is
    // missing from every left print. Penny leaves two alternating tripods.
    static const Point sole[] = {{-.269f, .047f}, {-.219f, .106f}, {-.103f, .123f}, {-.034f, .098f},
                                 {.062f, .063f},  {.074f, .092f},  {.196f, .092f},  {.239f, .054f}};
    for (int k = 0; k < 5; k++) {
        int side = k % 2 ? 1 : -1;
        float u = x + (k - 2) * .604f, v = z + side * .148f;
        for (int i = 1; i < COUNT(sole); i++) {
            Point a = sole[i - 1], b = sole[i];
            float at = u + a.x, bt = u + b.x;
            float av = v - side * a.x * .124f, bv = v - side * b.x * .124f;
            quad(mud(at, av + a.z), mud(bt, bv + b.z), mud(bt, bv - b.z), mud(at, av - a.z),
                 i == 4 ? 0x81513d : 0x4b3030);
        }
        for (int j = 0; j < (side < 0 ? 2 : 3); j++) {
            float hx = u + (j == 2 ? .188f : .124f);
            float hz = v - side * .021f + (j == 2 ? 0 : j ? .041f : -.041f);
            dais(hx, ground(hx, hz) + .057f, hz, .026f, .026f, 6, 0xffc16b);
        }
        for (int j = 0; j < 3; j++) {
            float a = u + (j - 1) * .166f, b = .731f + v + (j == 1 ? -side * .287f : 0);
            tri(mud(a - .093f, b), mud(a + .036f, b - .047f), mud(a + .036f, b + .047f), 0x513031);
            tri(mud(a + .034f, b - .047f), mud(a + .081f, b), mud(a + .034f, b + .047f), 0x513031);
        }
    }
}
static void balance(float x, float y, float z) {
    limb((V){x - 1.72f, y, z}, (V){x + 1.72f, y, z}, .069f, .065f, 5, 0xffae39);
    limb((V){x, y + 1.06f, z}, (V){x, y - .26f, z}, .07f, .07f, 4, 0x633d34);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + s * 1.46f;
        for (int i = -1; i <= 1; i += 2)
            limb((V){u, y, z}, (V){u + .479f * i, y - .8f, z}, .033f, .025f, 3, 0xe8b76d);
        taper(u, y - .991f, z, .263f, .536f, .22f, 6, 0xe07834);
    }
    wheel((V){x, y, z + .111f}, .316f, .128f, 10, 0xffce62);
}

static void weighhouse(float x, float y, float z, bool small) {
    // The forked tower was a hoist. A pair of massive, unused blocks
    // survives above the scales after the roof has rotted away.
    float v = z - 2.49f, u = x - 3.85f;
    box3(x, y - 1.35f, v, 3.42f, 5.43f, 2.3f, 0x896b69);
    box3(x, y + 3.75f, v, 3.59f, .54f, 2.48f, 0x3b5f68);
    box3(u, y - 1.62f, z - 2.88f, 1.37f, 7.91f, 1.77f, 0x6d6571);
    box3(u, y + 5.836f, z - 2.88f, 1.53f, .69f, 1.93f, 0x42676d);
    for (int s = -1; s <= 1; s += 2) {
        box3(u + s * 1.09f, y + 6.51f, z - 2.92f, .32f, 1.05f, .36f, 0x84615c);
        box3(x + s * 1.79f, y + 4.27f, v, .19f, 1.26f, .26f, 0x683e3d);
    }
    box3(x, y + 5.21f, v, 2.28f, .32f, .49f, 0x56333b);
    box3(x, y - .54f, z - .149f, 1.31f, 3.16f, .067f, 0x201b34);
    if (small)
        return;
    for (int i = 0; i < 4; i++) {
        float z0 = z - 4.86f;
        box3(x + 1.34f * i - 1.27f, y + 1.1f, z0, .228f, 1.26f, .089f, 0x251e36);
        box3(x + 1.34f * i - 1.27f, y + 1.01f, z0, .35f, .2f, .16f, 0xc1876b);
    }
    for (int s = -1; s <= 1; s += 2) {
        box3(x + 2.947f * s, y - .76f, z - .26f, .32f, 4.82f, .29f, 0x685569);
        box3(x + 1.451f * s, y - .34f, z - .09f, .216f, 2.38f, .2f, 0xab7b62);
        float k = s > 0 ? 1 : -1;
        box3(x + 3.41f * k, y - .76f, z - 2.45f, .047f, 3.6f, .571f, 0x3a3144);
        box3(x + 3.48f * k, y + 2.73f, z - 2.45f, .065f, .18f, .76f, 0xc08c65);
        taper(x + 1.978f * s, y + .99f, z - .063f, .119f, .266f, .42f, 6, 0x8e4a3d);
        taper(x + 1.978f * s, y + 1.41f, z - .063f, .164f, .125f, .38f, 6, 0xffe07c);
        taper(x + 1.978f * s, y + 1.79f, z - .063f, .274f, 0, .245f, 6, 0xad5931);
        for (int j = 0; j < 2; j++) {
            float q = u + .58f * s;
            box3(q, y + 1.16f + 2.6f * j, z - 1.08f, .189f, 1.41f, .044f, 0x2b2338);
            box3(q, y + 2.4f + 2.6f * j, z - 1.035f, .247f, .143f, .06f, 0xcf9065);
        }
        box3(u + s * 1.39f, y + 3.36f, z - 2.83f, .05f, 1.51f, .353f, 0x2b293e);
    }
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 10, b = (i + 1) * PI / 10;
        quad((V){x + 1.281f * cosf(a), y + 1.85f + 1.09f * sinf(a), z - .023f},
             (V){x + 1.69f * cosf(a), y + 1.85f + 1.47f * sinf(a), z - .023f},
             (V){x + 1.69f * cosf(b), y + 1.85f + 1.47f * sinf(b), z - .023f},
             (V){x + 1.281f * cosf(b), y + 1.85f + 1.09f * sinf(b), z - .023f},
             i % 2 ? 0xa36c5c : 0xd09c78);
        float q = x + 3.1f - i * .632f;
        tri((V){q, y + 4.3f, z + .063f}, (V){q + .36f, y + 4.3f, z + .063f},
            (V){q - .1f, y + 3.39f + .09f * (i % 4), z + .071f}, 0x386941);
    }
    box3(x, y + 4.485f, z - 1, .13f, .274f, 1.96f, 0x713b36);
    // Nobody's weighed anything here for years, except the ivy
    Wall east = {x + 3.42f, y, v, 1, 0, 2.3f}, rear = {x, y, v - 2.3f, 0, -1, 3.4f}, tower = {u - 1.37f, y, z - 2.88f, -1, 0, 1.7f};
    vine(east, -1.4f, 3.5f, .6f, 0xfff0d4, 101);
    vine(rear, 2.6f, 3.9f, -.9f, 0, 103);
    vine(rear, -.4f, 2.8f, .5f, 0xf2a0b8, 107);
    vine(tower, .5f, 5.4f, -.5f, 0, 109);
    for (int i = 0; i < 14; i++) // Bricks where the plaster's gone
        panelAt(i < 7 ? rear : east, (i < 7 ? -2.4f : 1) + .42f * (i % 3) + .2f * (i / 3 & 1), .62f + .23f * (i % 7 / 3), .18f, .16f, .03f + .002f * (i % 5),
                i & 1 ? 0xa9604c : 0xb87258);
    barrel(rear, 1.5f, 0x7a5a44);
    balance(x, y + 3.57f, z + .69f);
    for (int i = 0; i < 3; i++)
        box3(x, y + .029f - i * .027f, z + .127f + i * .242f, 1.206f, .034f, .104f, 0xbb7c5e);
}
static void hatch(float x, float y, float z, bool small) {
    box3(x, y - .83f, z + 1.15f, 1.49f, 2.47f, 1, 0x704445);
    for (int s = -1; s <= 1; s += 2) {
        quad((V){x + 1.58f * s, y + 1.63f, z - .07f}, (V){x + 1.58f * s, y + 1.63f, z + 2.25f},
             (V){x, y + 2.48f, z + 2.25f}, (V){x, y + 2.48f, z - .07f},
             s < 0 ? 0x3a695f : 0x348a7f);
        tri((V){x + 1.58f * s, y + 1.63f, z - .07f}, (V){x, y + 2.48f, z - .07f},
            (V){x, y + 1.63f, z - .07f}, 0xb97047);
        tri((V){x + 1.58f * s, y + 1.63f, z + 2.25f}, (V){x, y + 2.48f, z + 2.25f},
            (V){x, y + 1.63f, z + 2.25f}, 0xb97047);
    }
    if (small)
        return;
    box3(x, y - .21f, z + .103f, .96f, 1.87f, .069f, 0x1e2136);
    for (int j = -3; j <= 3; j++)
        box3(x + .248f * j, y - .056f, z + .036f, .112f, 1.64f, .044f, 0x925343);
    for (int s = -1; s <= 1; s += 2)
        box3(x, y + .807f + .56f * s, z - .027f, 1.054f, .15f, .06f, 0x392738);
    wheel((V){x, y + .752f, z - .067f}, .362f, .109f, 9, 0xffae49);
}

void amberPage(int i, int j, bool small) {
    for (int k = HOOF_CHALK; k <= BARGE_STAIR; k++) {
        float x = sites[k].x, z = sites[k].z;
        if (blockX(x) != i || blockZ(z) != j)
            continue;
        float y = ground(x, z);
        if (k == TOLL_STAIR)
            weighhouse(x, y, z, small);
        else if (k == BARGE_STAIR)
            hatch(x, y, z, small);
        else if (!small && k == HOOF_CHALK) {
            taper(x, y - .34f, z, 1.14f, 1.017f, .46f, 7, 0x655c63);
            chalk(x, y + .131f, z);
        } else if (!small)
            prints(x, z);
    }
}
