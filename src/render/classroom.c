#include "render.h"

// South is the blue school door. The north wall carries the working
// window. A pair of long tables on either side leaves a clear aisle.
enum {
    BOARD_WOOD = 0x844440,
    CHESTNUT = 0x523042,
    PLANK = 0xbe7452,
    BRASS = 0xf8ba63,
    SKY = 0x6cded6
};
static void brassLamp(float x, float z, float y) {
    limb((V){x, y + .2f, z}, (V){x, 5.84f, z}, .027f, .027f, 4, CHESTNUT);
    taper(x, y - .36f, z, .061f, .251f, .21f, 6, 0xbe5733);
    taper(x, y - .158f, z, .248f, .175f, .432f, 6, 0xffe680);
    taper(x, y + .267f, z, .27f, .046f, .164f, 6, 0xd47637);
    for (int i = -1; i <= 1; i += 2)
        limb((V){x + i * .22f, y - .16f, z - .11f}, (V){x + i * .149f, y + .266f, z - .08f}, .021f,
             .017f, 4, 0xce752f);
}

static void arch(float x, float z, int sign) {
    Color c = sign < 0 ? 0x37939d : 0x315578;
    // Narrow casements with a hand cut diamond.
    box3(x, .97f, z, .101f, 2.64f, .89f, CHESTNUT);
    x -= sign * .048f;
    box3(x, 1.13f, z, .096f, 2.34f, .72f, c);
    x -= sign * .128f;
    V top = {x, 3.412f, z}, bottom = {x, 1.188f, z};
    for (int k = -1; k <= 1; k += 2) {
        V wing = {x, 2.32f, z + k * .637f};
        tri(top, bottom, wing, k < 0 ? 0x65d6cf : 0xa0f3d9);
        limb(top, wing, .038f, .038f, 3, CHESTNUT);
        limb(bottom, wing, .038f, .038f, 3, CHESTNUT);
    }
    box3(x, 2.23f, z, .036f, .117f, .777f, BRASS);
    box3(x, .91f, z, .18f, .168f, 1.01f, PLANK);
}

static void desk(int side, int row, int seats) {
    float x = side * 2.51f, z = row ? .13f : -2.65f;
    // Keep the south-west corner free for the rolled charts.
    for (int sign = -1; sign <= 1; sign += 2) {
        box3(x + sign * 1.296f, 0, z + .179f, .107f, .738f, .287f, BOARD_WOOD);
        box3(x + sign * 1.024f, 0, z - .553f, .104f, .481f, .129f, BOARD_WOOD);
    }
    box3(x, .355f, z + .19f, 1.31f, .218f, .098f, CHESTNUT);
    box3(x, .649f, z + .202f, 1.576f, .113f, .438f, PLANK);
    box3(x, .702f, z + .202f, 1.579f, .052f, .451f, 0xf0ae61);
    box3(x, .414f, z - .526f, 1.32f, .126f, .194f, 0x914943);
    for (int i = 0; i < seats; i++) {
        int pupil = seats == 1 ? 6 : (row ? side > 0 ? 2 : 0 : 4) + i;
        Color cover =
            (Color[]){0xb63251, 0x174d78, 0x348c79, 0xc37838, 0x584e89, 0x954f5b, 0x38a6a3}[pupil];
        float u = x + (seats > 1 ? i * 1.48f - .74f : 0);
        box3(u, .54f, z - .51f, .43f, .061f, .16f, cover);
        box3(u, .768f, z + .14f, .369f, .052f, .253f, cover);
        box3(u, .822f, z + .14f, .335f, .037f, .211f, 0xffdc95);
        box3(u, .856f, z + .14f, .014f, .007f, .218f, 0xb97256);
        for (int line = 0; line < 3; line++)
            box3(u + .168f, .863f, z + .03f + line * .091f, .102f, .004f, .011f, 0x7b5045);
        taper(u - .42f, .762f, z + .396f, .091f, .07f, .142f, 6, 0x344069);
        limb((V){u - .42f, .904f, z + .396f}, (V){u - .48f, 1.256f, z + .441f}, .011f, .012f, 3,
             BRASS);
        tri((V){u - .44f, .98f, z + .396f}, (V){u - .473f, 1.121f, z + .524f},
            (V){u - .5f, 1.37f, z + .453f}, 0xfff2bc);
    }
    if (seats == 1)
        for (int k = 0; k < 3; k++) {
            float w = x - .991f + k * .203f;
            limb((V){w, .85f, z}, (V){w, .85f, z + .64f}, .09f, .09f, 6, 0xe8ca79);
            limb((V){w, .85f, z + .26f}, (V){w, .85f, z + .34f}, .093f, .093f, 6, SKY);
        }
}

static void chalk(void) {
    float x = -5.74f, z = 2.8f;
    box3(x, .676f, z, .205f, 2.418f, 1.868f, PLANK);
    box3(x + .162f, .804f, z, .089f, 2.141f, 1.758f, 0x174148);
    box3(x + .177f, .676f, z, .167f, .115f, 1.92f, CHESTNUT);
    // The teacher's bird in blue chalk. Mirror it on the brass keel.
    x += .28f;
    static const float contour[][2] = {
        {-1.39f, .1f},   {-.59f, .035f},  {.12f, .41f},    {.32f, .3f},     {.97f, .71f},
        {.64f, .12f},    {1.27f, -.07f},  {.681f, -.123f}, {.311f, -.341f}, {-.404f, -.335f},
        {-1.29f, -.57f}, {-.71f, -.154f}, {-1.39f, .1f}};
    for (int i = 1; i < COUNT(contour); ++i)
        limb((V){x, 2.054f + contour[i - 1][1], z + contour[i - 1][0]},
             (V){x, 2.054f + contour[i][1], z + contour[i][0]}, .038f, .037f, 3, SKY);
    box3(x, 2.138f, z + .53f, .037f, .112f, .054f, BRASS);
    for (int i = 0; i < 7; i++)
        box3(x, 1.047f, z + .958f - .316f * i, .03f, .141f, .062f, 0xffdea1);
    box3(x, .794f, z - .45f, .049f, .064f, .167f, SKY);
}

void schoolRoom(void) {
    int start = nv;
    box3(0, -.283f, 0, 6.1f, .261f, 7.1f, CHESTNUT);
    for (int i = 0; i < 28; i++)
        box3(0, -.042f, -6.75f + .5f * i, 6, .042f, .244f,
             shade(PLANK, .76f + .07f * ((i * 17) % 4)));
    box3(0, 5.97f, 0, 6.2f, .122f, 7.2f, 0x58334b);
    box3(0, .006f, -.58f, .866f, .012f, 5.66f, 0x26505c);
    for (int k = -1; k <= 1; k += 2) {
        box3(k * .726f, .019f, -.58f, .04f, .008f, 5.66f, 0xe69e51);
        box3(0, 0, k * 7.162f, 6.127f, 6.1f, .15f, k > 0 ? 0x274a5d : 0xd48357);
        box3(k * 6.16f, 0, 0, .15f, 5.97f, 7.11f, 0xb86f50);
        box3(0, .04f, k * 7, 6, 1.021f, .033f, BOARD_WOOD);
        box3(k * 6, .04f, 0, .058f, 1.021f, 7, BOARD_WOOD);
        for (int j = -1; j <= 1; j += 2) {
            arch(k * 5.991f, j * 5.33f, k);
            box3(k * 4.58f, 0, j * 6.916f, .122f, 5.955f, .158f, CHESTNUT);
            box3(k * 2.816f, 0, j * 6.918f, .183f, 5.955f, .166f, BOARD_WOOD);
            brassLamp(k * 3.341f, j * 3.783f, 3.176f);
        }
        for (int j = -2; j <= 2; j++) {
            float z = j * 3.36f;
            box3(k * 5.966f, 0, z, .146f, 5.73f, .151f, BOARD_WOOD);
            limb((V){k * 5.94f, 3.824f, z}, (V){k * 4.21f, 5.627f, z}, .164f, .16f, 5, BOARD_WOOD);
            if (k == 1)
                box3(0, j == 2 ? 5.846f : 5.528f, z, 6, .334f, .152f, BOARD_WOOD);
        }
        for (int j = 0; j <= 1; j++)
            desk(k, j, k == -1 && !j ? 1 : 2);
    }
    // Seven little boats point up the aisle.
    for (int j = 0; j < 7; j++) {
        float z = j * 1.31f - 4.61f;
        tri((V){-.33f, .026f, z - .04f}, (V){-.032f, .026f, z + .396f},
            (V){-.032f, .026f, z - .04f}, SKY);
        tri((V){.384f, .026f, z - .093f}, (V){-.384f, .026f, z - .093f}, (V){0, .026f, z - .342f},
            BRASS);
    }
    box3(0, 0, -6.916f, 1.317f, 3.137f, .069f, CHESTNUT);
    for (int j = -3; j <= 3; j++)
        box3(j * .312f, 0, -6.826f, .147f, 2.91f, .096f, j % 2 ? 0x9c3442 : 0xbe4237);
    box3(0, 1.23f, -6.71f, 1.272f, .141f, .042f, BRASS);
    taper(.764f, 1.03f, -6.56f, .113f, .099f, .177f, 6, BRASS);
    chalk();
    box3(5.43f, 0, 2.8f, .542f, 2.55f, 1.218f, CHESTNUT);
    box3(5.42f, 2.54f, 2.8f, .647f, .162f, 1.342f, PLANK);
    for (int j = 0; j < 3; j++)
        for (int k = -1; k <= 1; k++) {
            float z = 2.8f + k * .754f;
            float y = .18f + j * .763f;
            box3(4.881f, y, z, .101f, .71f, .342f, (j + k) % 2 ? 0x237a81 : 0x1f565f);
            box3(4.756f, y + .29f, z, .036f, .155f, .137f, BRASS);
        }
    box3(0, .02f, 6.415f, 2.29f, .398f, .525f, BOARD_WOOD);
    box3(0, .416f, 6.415f, 2.311f, .143f, .525f, PLANK);
    for (int n = start; n < nv; n++) {
        Vertex *v = verts + n;
        float edge = clamp((6 - fabsf(v->x)) * .36f, 0, 1);
        float lamp = clamp((v->z - 1) * .2f, 0, 1);
        float up = clamp((v->y - 2) * .23f, 0, 1);
        float f = .676f + .238f * edge + .145f * lamp - .293f * up;
        v->r = (int)clamp(v->r * (f + .061f), 0, 255);
        v->g = (int)clamp(v->g * (f + .033f * lamp), 0, 255);
        v->b = (int)clamp(v->b * f + 15 * (1 - edge) + 8 * up, 0, 255);
    }
}
