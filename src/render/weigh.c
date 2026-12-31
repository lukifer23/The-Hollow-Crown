#include "dungeon.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"
#include "conversations.h"

// Saltwake put the balances below the drying pans, out of the wind.
// All the framing stays put. The ropes, cargo, family and birthday marks
// can change in a single visit, with no rebuild of the shell.
enum {
    PATINA = 0x307470,
    OXIDE = 0x204452,
    WALNUT = 0x603139,
    ROPE = 0xe6b875,
    EGG = 0xfff1ca,
    GOLDLEAF = 0xfdbf4e,
    WATERGLASS = 0x86e9e0,
    PIPE = 0xcb7142,
    CLOTH = 0xc54446,
    CORAL = 0xff8153,
    WAKEBLUE = 0x24639b,
    TRAY = 0x5f86a3
};
static const Guest weigher = {4, 3, 2, 3, 4, SMITH_APRON};
static const Color thread[] = {CORAL, WATERGLASS};
static void brass(V a, V b, float r) {
    limb(a, b, r, r, 7, PIPE);
}
static void porcelain(float x, float y, float z, Color c) {
    taper(x, y, z, .164f, .173f, .025f, 9, EGG);
    taper(x, y + .026f, z, .082f, .116f, .153f, 9, c);
    taper(x, y + .18f, z, .123f, .125f, .018f, 9, EGG);
    taper(x, y + .199f, z, .101f, .1f, .005f, 9, 0x7b4129);
    limb((V){x + .102f, y + .063f, z}, (V){x + .173f, y + .113f, z}, .021f, .025f, 5, EGG);
    limb((V){x + .169f, y + .113f, z}, (V){x + .109f, y + .159f, z}, .026f, .018f, 5, EGG);
}
static void bunting(float z, float y) {
    for (int i = -6; i <= 6; i++) {
        float x = i * .85f, a = y + .01f * x * x, b = y + .01f * (x + .85f) * (x + .85f);
        linkBeam((V){x - .425f, a, z}, (V){x + .425f, b, z}, .022f, .022f, 4, ROPE);
        Color c = (Color[]){CLOTH, WATERGLASS, GOLDLEAF, EGG}[(i + 6) % 4];
        quad((V){x - .345f, a, z}, (V){x + .342f, b, z}, (V){x + .047f, a - .46f, z + .06f},
             (V){x - .055f, a - .46f, z + .06f}, c);
    }
}
static void crankPost(int side) {
    float x = side * 7.76f, z = .38f;
    box3(x, 0, z, .813f, .216f, 1.23f, OXIDE);
    for (int i = -1; i <= 1; i += 2) {
        box3(x, .215f, z + i * .901f, .22f, 3.32f, .149f, WALNUT);
        box3(x, .244f, z + i * .905f, .249f, .23f, .168f, PIPE);
        box3(x, 2.931f, z + i * .907f, .24f, .17f, .166f, GOLDLEAF);
    }
    box3(x, 3.29f, z, .304f, .28f, 1.214f, PATINA);
    brass((V){x, .98f, z - 1.14f}, (V){x, .98f, z + 1.14f}, .093f);
    for (int i = -3; i <= 3; i++) {
        float v = z + i * .202f;
        limb((V){x, .98f, v - .099f}, (V){x, .98f, v + .099f}, .505f, .537f, 10,
             i % 2 ? ROPE : HONEYPINE);
    }
    // A little bell on the double block.
    if (side > 0) {
        taper(x, 2.44f, z, .276f, .137f, .29f, 9, BRASSY);
        taper(x, 2.73f, z, .023f, .024f, .562f, 6, ROPE);
        ball((V){x, 2.409f, z}, .079f, GOLDLEAF);
    }
}
static void liftFrame(void) {
    box3(0, 0, 7, 2.317f, .22f, 1.616f, OXIDE);
    box3(0, .225f, 7, 2.118f, .082f, 1.5f, INKY);
    box3(0, .26f, 8.521f, 2.158f, 3.78f, .16f, PATINA);
    for (int i = -1; i <= 1; i += 2) {
        for (int j = 0; j < 2; j++) {
            float z = 5.58f + j * 2.71f;
            box3(i * 2.086f, .21f, z, .173f, 4.33f, .179f, WALNUT);
            box3(i * 2.089f, .23f, z, .21f, .49f, .21f, PIPE);
            box3(i * 2.09f, 3.441f, z, .207f, .22f, .21f, GOLDLEAF);
        }
        box3(i * 2.083f, 3.96f, 6.922f, .21f, .33f, 1.59f, OAK);
        // The two rails. A coloured line through each iron peg is
        // readable from the entrance, even with both weights at zero.
        box3(i * 1.426f, .47f, 6.08f, .11f, 3.441f, .129f, OXIDE);
        for (int j = 0; j < 4; j++)
            box3(i * 1.67f, .795f + .793f * j, 5.938f, .251f, .061f, .034f, EGG);
        linkBeam((V){i * 2.01f, 4.14f, 6.136f}, (V){i * 7.76f, 4.32f, .38f}, .058f, .059f, 6, ROPE);
        taper(i * 7.76f, 3.57f, .38f, .059f, .058f, .76f, 7, ROPE);
        for (int j = 0; j < 2; j++) {
            V mid = {i * (1.43f - .912f * j), 4.008f, 5.63f};
            wheel(mid, .427f, .178f, 14, PIPE);
            mid.z -= .164f;
            wheel(mid, .145f, .096f, 8, GOLDLEAF);
        }
    }
    box3(0, 4.12f, 5.99f, 2.34f, .284f, .174f, WALNUT);
    // Iron hand wheel at the near rail.
    box3(0, .02f, 5.484f, .255f, .857f, .158f, PATINA);
    cogwheel((V){0, .87f, 5.31f}, .406f, 9, 0, GOLDLEAF);
}
void weighRoom(void) {
    const Decor room = {0xe1bc92, PATINA, ROPE, 0x98664c};
    roomShell(&room, 9, 9);
    doorway2(9, 9, WEIGH_HOUSE);
    // Clerestory and thick green glass looking up into the pans.
    const Glazing tiles = {0xd79256, OXIDE, WATERGLASS, PATINA, true};
    for (int s = 0; s < 4; s++) {
        Face wall = inside(s, 9, 9);
        for (int j = -1; j <= 1; j += 2) {
            window(&wall, 4.82f * j, 1.458f, 1.437f, 2.084f, false, &tiles);
            wallLantern(&wall, 2.53f * j, 2.419f, GOLDLEAF);
        }
        for (int j = -5; j <= 5; j++) {
            if (s == SOUTH_WALL && !j)
                continue;
            float u = j * 1.579f;
            facing(&wall, u, .427f, .114f, .197f, .361f, OXIDE);
            facing(&wall, u, .508f, .14f, .089f, .167f, ROPE);
        }
    }
    for (int i = -1; i <= 1; i += 2) {
        crankPost(i);
        // Brass piping from the tide court runs along the ceiling.
        brass((V){6.61f * i, 4.31f, -8.95f}, (V){6.61f * i, 4.31f, 8.519f}, .126f);
        brass((V){6.61f * i, 4.31f, 8.52f}, (V){2.195f * i, 4.31f, 8.52f}, .135f);
        for (int j = -3; j <= 3; j++)
            limb((V){6.61f * i, 4.31f, j * 2.48f}, (V){6.61f * i, 4.31f, j * 2.48f + .135f}, .154f,
                 .155f, 7, GOLDLEAF);
    }
    liftFrame();
    rug(0, -.34f, 2.29f, OXIDE, ROPE);
    legs(0, -4.55f, 1.63f, .676f, .879f, WALNUT);
    box3(0, .871f, -4.55f, 1.824f, .136f, .845f, OAK);
    box3(0, 1.011f, -4.55f, 1.87f, .052f, .877f, EGG);
    box3(0, 1.069f, -4.55f, .51f, .015f, .896f, PATINA);
    for (int i = -1; i <= 1; i += 2) {
        box3(.45f * i, 1.085f, -4.55f, .027f, .005f, .898f, BRASSY);
        box3(0, .654f, -4.55f + i * .863f, .509f, .419f, .019f, PATINA);
        box3(0, .696f, -4.55f + i * .884f, .507f, .049f, .01f, GOLDLEAF);
    }
    bunting(-6.75f, 3.614f);
    bunting(3.03f, 3.766f);
}

static void blockHandle(int side, unsigned k) {
    int n = side > 0;
    float x = side * 7.24f, z = .38f;
    bool hit = k & (n ? RIGHT_THREAD : LEFT_THREAD);
    float h = hit ? 2.02f : 1.43f;
    Color c = thread[n];
    taper(x, h, z, .043f, .044f, 3.348f - h, 7, ROPE);
    if (n) {
        for (int j = -1; j <= 1; j += 2) {
            box3(x, h - .668f, z + j * .314f, .056f, .68f, .055f, c);
            box3(x, h - .319f + j * .29f, z, .058f, .095f, .36f, c);
        }
    } else {
        for (int j = 0; j < 12; j++) {
            float a = j * PI / 6, b = (j + 1) * PI / 6;
            limb((V){x, h - .297f + .324f * cosf(a), z + .324f * sinf(a)},
                 (V){x, h - .297f + .324f * cosf(b), z + .324f * sinf(b)}, .066f, .066f, 5, c);
        }
    }
    if (hit)
        brass((V){x + .144f * side, h - .294f, z}, (V){x - .346f * side, h - .294f, z}, .089f);
}
static void workingLift(const Game *g, int page) {
    unsigned k = g->p.thirdCup;
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1, x = s * 1.419f, h = .83f + .793f * panLoad(k, i),
              peg = .829f + .793f * panMark(k, i);
        float depth = h + .293f;
        taper(x, depth, 5.732f, .025f, .025f, 3.89f - depth, 6, ROPE);
        box3(x, h - .282f, 5.759f, .217f, .573f, .181f, thread[i]);
        box3(x, h - .041f, 5.546f, .216f, .082f, .053f, EGG);
        wheel((V){s * 1.856f, peg, 5.681f}, .139f, .095f, 8, GOLDLEAF);
        if (k & (i ? RIGHT_THREAD : LEFT_THREAD))
            taper(s * .518f, .408f, 5.655f, .021f, .021f, 3.485f, 6, HONEYPINE);
        blockHandle(i ? 1 : -1, k);
    }
    bool coming = page == FILE_RETURN;
    float h = coming          ? clamp((g->file.age - 4) / 75.f, 0, 1)
              : k & MAUD_SAFE ? 1
              : k & LOWER_PIN ? .27f
                              : .015f;
    if (coming)
        h = .27f + .73f * h * h * (3 - 2 * h);
    float floor = 1.99f * h - 1.56f;
    box3(0, floor - .128f, 6.942f, 1.037f, .136f, 1.169f, HONEYPINE);
    box3(0, floor - .092f, 5.711f, 1.054f, .081f, .048f, BRASSY);
    for (int s = -1; s <= 1; s += 2) {
        taper(s * .937f, floor, 6.96f, .057f, .057f, 2.252f, 6, PIPE);
        limb((V){s * .94f, floor + 2.248f, 6.959f}, (V){s * .94f, 4.113f, 6.962f}, .031f, .031f, 6,
             ROPE);
    }
    box3(0, floor + 2.219f, 6.96f, 1.024f, .143f, .076f, PIPE);
    if (coming)
        figure(g, weigher, (V){.012f, floor + .008f, 6.36f}, PI, 0, 129);
}

static void ribbon(V top, float size, int c) {
    V a = {top.x - size * .31f, top.y + .12f * size, top.z},
      b = {top.x + size * .26f, top.y + .19f * size, top.z};
    limb(a, top, size * .117f, .022f, 6, c);
    limb(b, top, size * .13f, .024f, 6, c);
    for (int j = -1; j <= 1; j += 2)
        limb(top, (V){top.x + .179f * size * j, top.y - .348f * size, top.z + .045f * j}, .042f,
             .025f, 4, c);
    ball(top, .064f * size, GOLDLEAF);
}
static void oldOak(const Game *g, int page) {
    unsigned k = g->p.thirdCup;
    float x = -5.12f, z = 7.71f;
    bool preview = page == FILE_MEASURE, hung = k & DOOR_HUNG;
    bool cross = preview ? g->file.row != 0 : (k & OLD_ABOVE) != 0;
    bool measuring = page == FILE_HELP && !g->file.point;
    // The whole door is kept. Neither choice erases the tall mark.
    if (cross) {
        box3(x, 1.917f, z, 1.418f, 1.245f, .132f, OAKDARK);
        for (int j = 0; j < 4; j++)
            box3(x, 1.949f + .299f * j, z - .146f, 1.36f, .28f, .032f, j % 2 ? COPPER : OAK);
    } else {
        box3(x, 0, z, .616f, 2.924f, .127f, OAKDARK);
        for (int j = -1; j <= 1; j++)
            box3(x + j * .378f, .045f, z - .147f, .18f, 2.82f, .037f, j ? OAK : HONEYPINE);
        if (hung || preview) {
            box3(x, 2.922f, z, .786f, .139f, .189f, ROPE);
            for (int j = -1; j <= 1; j++)
                box3(x + .704f * j, 0, z, .078f, 2.923f, .183f, ROPE);
        }
        ball((V){x + .346f, 1.179f, z - .252f}, .112f, BRASSY);
    }
    for (int i = 0; i < 7; i++) {
        float u = i == 6 ? 2.391f : .687f + .134f * i;
        if (cross) {
            box3(x + u - 1.395f, 2.08f, z - .191f, .019f, .4f, .018f, EGG);
            brass((V){x + u - 1.395f, 2.131f, z - .207f}, (V){x + u - 1.395f, 2.08f, z - .37f},
                  .031f);
        } else {
            box3(x - .24f, u, z - .197f, .272f, .032f, .017f, EGG);
            if (hung)
                box3(x + .2f, .76f + .092f * i, z - .201f, .112f, .026f, .017f, CORAL);
        }
    }
    if (cross && hung) {
        ribbon((V){x + .733f, 2.839f, z - .415f}, .895f, CLOTH);
        ribbon((V){x + 1.003f, 2.992f, z - .462f}, .793f, WATERGLASS);
        for (int i = 0; i < 3; i++)
            if (k & (BESS_DAY << i))
                ribbon((V){x - .684f + i * .262f, 2.09f, z - .392f}, .53f,
                       i == 1 ? GOLDLEAF : thread[i / 2]);
    }
    if (k & BESS_DAY || measuring) {
        box3(x - .286f, 0, z - .396f, .45f, .643f, .394f, OXIDE);
        for (int i = 0; i < 3; i++)
            box3(x - .286f, .044f + i * .185f, z - .802f, .394f, .164f, .039f, OAK);
        box3(x - .286f, .646f, z - .395f, .478f, .076f, .429f, ROPE);
    }
    if (measuring) {
        float mark = 1.357f + .349f * g->file.row;
        if (cross)
            mark = 2.223f;
        float left = cross ? x - .184f + .371f * g->file.row : x - .243f;
        float tip = z - .559f;
        limb((V){left, mark, tip}, (V){left + .134f, mark, tip}, .008f, .05f, 6, INKY);
        limb((V){left + .134f, mark, tip}, (V){left + .826f, mark, tip}, .051f, .051f, 6, GOLDLEAF);
        limb((V){left + .829f, mark, tip}, (V){left + .957f, mark, tip}, .06f, .061f, 6, CLOTH);
    }
}

static void paperFish(V fish, float t, float lean) {
    float x = fish.x, y = fish.y, z = fish.z;
    limb((V){x - .529f, y, z}, (V){x + .33f, y + .057f, z}, .112f, .305f, 9, CLOTH);
    limb((V){x + .316f, y + .057f, z}, (V){x + .483f, y + .067f, z}, .31f, .251f, 9, EGG);
    limb((V){x + .462f, y + .067f, z}, (V){x + .558f, y + .064f, z}, .253f, .18f, 9, CORAL);
    for (int i = -1; i <= 1; i += 2) {
        float bend = lean * .21f + .134f * sinf(t * 2.82f + .58f * i);
        limb((V){x - .49f, y, z}, (V){x - .82f, y + .267f * i + bend, z + .103f * i}, .076f, .138f,
             5, PIPE);
        limb((V){x - .812f, y + .267f * i + bend, z + .103f * i},
             (V){x - 1.21f, y + .37f * i + bend, z + .076f * i}, .135f, .012f, 5, GOLDLEAF);
        ball((V){x + .265f, y + .139f, z + i * .264f}, .112f, EGG);
        ball((V){x + .308f, y + .136f, z + i * .352f}, .049f, INKY);
        limb((V){x + .081f, y, z + i * .218f}, (V){x - .27f, y - .14f, z + i * .45f}, .144f, .016f,
             5, WATERGLASS);
    }
    for (int i = 0; i < 3; i++)
        limb((V){x - .35f + i * .124f, y + .014f, z}, (V){x - .31f + i * .124f, y + .031f, z},
             .17f + i * .031f, .181f + i * .031f, 9, i == 1 ? PATINA : EGG);
}
static void party(const Game *g, int page) {
    const FileView *f = &g->file;
    unsigned k = g->p.thirdCup;
    bool guests = page == FILE_TABLE || page == FILE_DAY || page == FILE_HELP || page == FILE_GIFT;
    bool kit = guests && page != FILE_TABLE && f->point == 1;
    bool bess = guests && page != FILE_TABLE && f->point == 0;
    float z = -4.55f, t = g->poseTime * DT + (guests ? f->age * DT : 0);
    if (!(k & DOOR_HUNG)) {
        // A parcel of salt. The cake is still in the tin.
        box3(0, 1.09f, z, .357f, .209f, .294f, HONEYPINE);
        box3(0, 1.29f, z, .392f, .051f, .331f, PATINA);
        return;
    }
    for (int i = -1; i <= 1; i += 2) {
        porcelain(1.392f * i, 1.067f, z + .279f, i < 0 ? CLOTH : PATINA);
        porcelain(1.179f * i, 1.067f, z - .276f, i < 0 ? WAKEBLUE : BRASSY);
    }
    taper(0, 1.089f, z, .43f, .475f, .064f, 12, WAKEBLUE);
    for (int i = 0; i < 3; i++)
        taper(0, 1.155f + .097f * i, z, .375f, .38f, .092f, 12, i == 1 ? CLOTH : ROPE);
    taper(0, 1.446f, z, .385f, .362f, .066f, 12, EGG);
    for (int i = 0; i < 3; i++) {
        float x = (i - 1) * .178f;
        taper(x, 1.51f, z, .028f, .027f, .222f, 6, i == 1 ? PIPE : thread[i / 2]);
        if (k & (BESS_DAY << i)) {
            int first = nv;
            taper(x, 1.741f, z, .049f, .004f, .126f + .014f * sinf(t * 6 + i), 5, GOLDLEAF);
            aglow(first);
        }
    }
    if (kit || k & KIT_DAY) {
        float step = page == FILE_HELP && kit ? f->step : 3;
        float lean = step == 1 ? -1 : step < 3 ? 1 : 0;
        float string = kit ? .194f * step : 1.11f;
        V fish = {lean * .54f + (kit && step == 3 ? -.91f : .22f) + .096f * sinf(1.96f * t),
                  2.057f + string + .071f * cosf(2.181f * t), -4.69f};
        limb((V){0, 4.81f, z}, fish, .012f, .018f, 4, ROPE);
        paperFish(fish, t, lean);
        if (step == 3)
            ribbon((V){fish.x - .794f, fish.y, fish.z + .171f}, .793f, WATERGLASS);
    }
    if (guests && !(bess && page != FILE_DAY)) {
        for (int i = -1; i <= 1; i += 2)
            visitor(g, i < 0 ? KIT : BESS, (V){i * 1.035f, 0, z - 1.451f}, -i * .539f, 0, false);
        Guest mum = weigher;
        if (page == FILE_GIFT && f->point == 2) {
            mum.outfit |= SITTING_DOWN;
            stool(-2.246f, z + .04f, .503f, OAK);
        }
        figure(g, mum, (V){-2.246f, 0, z + .04f}, 1.208f, 0, 129);
    }
    if ((k & MAUD_DAY) || (guests && page == FILE_HELP && f->point == 2)) {
        float h = guests && page == FILE_HELP && f->point == 2 ? .019f * f->row : .172f;
        taper(-.769f, 1.072f, z, .154f, .078f, .331f, 6, BRASSY);
        limb((V){-.769f, 1.26f, z}, (V){-.769f, 1.407f + h, z}, .082f, .064f, 6, OXIDE);
        taper(-.769f, 1.401f + h, z, .095f, .258f, .126f, 8, BRASSY);
        taper(-.769f, 1.544f + h, z, .201f, .029f, h + .019f, 8, EGG);
    }
}
void weighScene(const Game *g) {
    int page = g->page == CASE_PAGE && g->file.kind == SALT_FILE ? (int)g->file.mode : -1;
    guestOilskin = true;
    workingLift(g, page);
    if (g->p.thirdCup & MAUD_SAFE) {
        oldOak(g, page);
        if (page != FILE_RETURN && page != FILE_DAY && page != FILE_TABLE && page != FILE_MEASURE &&
            page != FILE_END && page != FILE_HELP && page != FILE_GIFT) {
            const Neighbor *m = &g->maud;
            keepingUp(g, weigher, (V){m->at.x, 0, m->at.z}, m->facing, m->walk, m->stride, 129);
        }
        bool pose = page == FILE_HELP || page == FILE_GIFT;
        if (page == FILE_MEASURE || page == FILE_END || (pose && !g->file.point)) {
            bool up = page == FILE_GIFT;
            visitor(g, BESS, (V){up ? -5.396f : -6.23f, up ? .719f : 0, up ? 7.208f : 6.757f},
                    up ? PI - .472f : 1.315f, 0, false);
            visitor(g, KIT, (V){-4.051f, 0, 6.682f}, -1.279f, 0, false);
        }
    }
    party(g, page);
    guestOilskin = false;
}

static void caseObject(int id) {
    float x = sites[id].x, z = sites[id].z, y = ground(x, z);
    switch (id) {
    case COLD_CUP:
        taper(x, y - .16f, z, .139f, .072f, .661f, 7, WALNUT);
        taper(x, y + .458f, z, .395f, .431f, .097f, 9, HONEYPINE);
        box3(x, y + .563f, z, .234f, .014f, .13f, EGG);
        limb((V){x - .202f, y + .605f, z - .089f}, (V){x + .226f, y + .605f, z - .272f}, .021f,
             .021f, 6, GOLDLEAF);
        porcelain(x, y + .583f, z + .044f, WAKEBLUE);
        break;
    case WEIGHT_BOOK:
        x = 49.377f;
        box3(x, y - .28f, z, .061f, 1.251f, .097f, OXIDE);
        box3(x, y + .959f, z, .396f, .087f, .377f, PIPE);
        box3(x, y + 1.052f, z, .279f, .044f, .31f, PATINA);
        box3(x, y + 1.101f, z, .26f, .045f, .248f, EGG);
        box3(x, y + 1.148f, z, .243f, .008f, .011f, WALNUT);
        for (int j = 0; j < 2; j++)
            for (int i = 0; i < 3; i++)
                box3(x - .149f + i * .126f, y + 1.149f, z + (j ? .124f : -.146f), .012f, .008f,
                     .059f, OXIDE);
        break;
    case KITE_CRUMB:
        taper(x, y - .089f, z, .312f, .336f, .22f, 9, WAKEBLUE);
        taper(x, y + .133f, z, .341f, .341f, .028f, 9, EGG);
        taper(x, y + .164f, z, .29f, .29f, .018f, 9, HONEYPINE);
        box3(x, y + .182f, z, .017f, .041f, .288f, WAKEBLUE);
        for (int i = 0; i < 7; i++)
            taper(x + cosf(i * 2.f) * .17f, y + .181f, z + .18f * sinf(i * 2.f), .035f, .024f,
                  .041f, 5, EGG);
        taper(x + .253f, y + .108f, z + .049f, .023f, .022f, .794f, 5, WALNUT);
        quad((V){x + .25f, y + .88f, z + .05f}, (V){x + .25f, y + .639f, z + .05f},
             (V){x + .667f, y + .628f, z + .11f}, (V){x + .667f, y + .854f, z + .11f}, CLOTH);
        break;
    case SALT_HATCH:
        y = ground(69, -603);
        z = -606.292f;
        box3(x, y - .33f, z, .911f, 2.81f, .086f, OXIDE);
        for (int i = -2; i <= 2; i++)
            box3(x + .299f * i, y - .27f, z - .084f, .14f, 2.554f, .038f, WAKEBLUE);
        box3(x, y + 2.292f, z - .066f, .932f, .168f, .116f, WATERGLASS);
        wheel((V){x, y + 1.517f, z - .171f}, .415f, .068f, 12, WATERGLASS);
        ball((V){x + .442f, y + .885f, z - .167f}, .116f, BRASSY);
        float u = x - 1.125f;
        taper(u, y + .94f, z, .118f, .118f, 2.516f, 7, PIPE);
        limb((V){u, y + 1.051f, z}, (V){u, y + 1.11f, z - .41f}, .097f, .237f, 8, GOLDLEAF);
        limb((V){u, y + 1.102f, z - .415f}, (V){u, y + 1.108f, z - .433f}, .195f, .197f, 8, OXIDE);
        break;
    }
}
void cupScene(const Game *g) {
    // These are little things. No reason to submit them across the bay.
    if (eye.z > -552 || eye.z < -652 || eye.x < 8 || eye.x > 108)
        return;
    for (int i = COLD_CUP; i <= SALT_HATCH; i++) {
        const Site *s = sites + i;
        if (inView(s->x, s->z, 2) && dist(s->x - eye.x, s->z - eye.z) < (i == SALT_HATCH ? 35 : 17))
            caseObject(i);
    }
    if (g->p.thirdCup & KIT_DAY && inView(75.7f, -575.6f, 3) &&
        dist(75.7f - eye.x, -575.6f - eye.z) < 17)
        ribbon((V){75.97f, ground(75.7f, -575.6f) + .61f, -575.555f}, .76f, WATERGLASS);
}

static void aim(V from, V focus) {
    eye = from;
    yaw = atan2f(focus.x - eye.x, focus.z - eye.z);
    pitch = atan2f(eye.y - focus.y, dist(focus.x - eye.x, focus.z - eye.z));
    setSightline();
}
static void teaTime(const Game *g) {
    if (g->file.mode == FILE_MEET && !coastalTea(g)) {
        float y = ground(55.12f, -604.95f);
        aim((V){55.7f, y + 1.545f, -606.678f}, (V){55.12f, y + .387f, -604.95f});
        caseObject(COLD_CUP);
        return;
    }
    float y = ground(52, -608);
    aim((V){52.12f, y + 1.772f, -611.77f}, (V){52.12f, y + .552f, -608});
    float turn = clamp((g->file.age - 4) / 47.f, 0, 1);
    float face = g->file.mode == FILE_MEET ? 0 : turn * turn * (3 - 2 * turn);
    for (int i = 0; i < 2; i++) {
        float x = 51 + i * 2.2f, z = -608;
        visitor(g, i ? KIT : BESS, (V){x, ground(x, z), z},
                PI + (i ? 1 : -1) * (2.057f * face - 1.035f), 0, true);
        stool(x, z, .533f, ROPE);
    }
    if (g->file.mode == FILE_END) {
        taper(52.1f, y - .088f, -608, .28f, .162f, .627f, 8, PATINA);
        taper(52.1f, y + .552f, -608, .38f, .416f, .093f, 8, HONEYPINE);
        porcelain(52.1f, y + .648f, -608, WAKEBLUE);
    }
}
bool cupCamera(const Game *g) {
    const FileView *f = &g->file;
    if (g->page == TALK && g->dialog == MAUD && g->p.area == WEIGH_HOUSE) {
        Point at = g->maud.at;
        // At the hook the table is to her right. At the table keep
        // the eye on the open side, clear of the birthday candles.
        V from = {at.x - 1.967f, 1.631f, at.z + (at.z < 0 ? 1.49f : -.993f)};
        aim(from, (V){at.x, 1.033f, at.z});
        float face = atan2f(from.x - at.x, from.z - at.z) + .094f;
        guestOilskin = true;
        figure(g, weigher, (V){at.x, 0, at.z}, face, 0, 129);
        guestOilskin = false;
        return true;
    }
    if (g->page == TALK && g->dialog >= COLD_CUP && g->dialog <= SALT_HATCH) {
        int id = g->dialog;
        float x = sites[id].x, z = sites[id].z, y = ground(x, z);
        if (id == WEIGHT_BOOK)
            aim((V){x + .22f, y + 2.346f, z + .092f}, (V){x - .808f, y + .763f, z});
        else if (id == SALT_HATCH)
            aim((V){x - .417f, y + 1.642f, z - 2.751f}, (V){x - .311f, y + .398f, z + 1});
        else
            aim((V){x - .286f, y + 1.691f, z - 1.291f},
                (V){x, y + (id == KITE_CRUMB ? -.187f : .213f), z});
        cupScene(g);
        return true;
    }
    if (g->page != CASE_PAGE || f->kind != SALT_FILE || f->fromBook)
        return false;
    if (g->p.area == FIELD && (f->mode == FILE_MEET || f->mode == FILE_END)) {
        teaTime(g);
        return true;
    }
    if (g->p.area != WEIGH_HOUSE)
        return false;
    switch (f->mode) {
    case FILE_THREAD: {
        int side = f->row ? 1 : -1;
        aim((V){side * 4.211f, 2.152f, .16f}, (V){side * 7.332f, .897f, .42f});
        break;
    }
    case FILE_START:
    case FILE_RETURN:
    case FILE_PANS:
        aim((V){0, 2.377f, f->mode == FILE_RETURN ? 2.104f : -.44f}, (V){0, 1.112f, 6.212f});
        break;
    case FILE_HELP:
    case FILE_GIFT:
        if (f->point)
            aim((V){-.271f, 2.46f, 1.61f}, (V){-.217f, f->point == 1 ? 1.209f : .697f, -4.51f});
        else
            aim((V){-5.216f, 2.203f, 1.201f}, (V){-5.12f, .956f, 7.561f});
        break;
    case FILE_MEASURE:
    case FILE_END:
        aim((V){-5.271f, 2.168f, 1.16f}, (V){-5.12f, .692f, 7.54f});
        break;
    case FILE_TABLE:
    case FILE_DAY:
        aim((V){-.361f, 2.712f, 1.07f}, (V){-.246f, .338f, -4.499f});
        break;
    default:
        return false;
    }
    weighScene(g);
    return true;
}
