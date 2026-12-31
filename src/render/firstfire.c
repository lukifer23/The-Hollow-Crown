#include "fireworks.h"

// The three small roofs have the same slopes as the drying room above.
// Only the east pipe ever glows. The other two still run to the tower.
static V spoke(V c, float r, float a) {
    return add(c, (V){sinf(a), cosf(a), 0}, r);
}
void furnaceRing(V at, float radius, float t, Color c, int sides) {
    V hub = at;
    for (int i = 0; i < sides; i++) {
        float a = t + 2 * PI * i / sides;
        V e = spoke(at, radius, a);
        linkBeam(e, spoke(at, radius, a + 2 * PI / sides), .075f * radius, .075f * radius, 5, c);
        if (i % 2 == 0)
            linkBeam(hub, e, .096f * radius, .055f * radius, 5, c);
    }
    limb(add(at, (V){0, 0, -1}, .13f * radius), add(at, (V){0, 0, 1}, .05f * radius),
         .241f * radius, .197f * radius, 7, PIPE_DARK);
}
static void portal(Face f, Color trim) {
    lancet(&f, 0, 0, .251f, .979f, 1.85f, true, 0x1b1829);
    archBand(&f, 0, 1.847f, .293f, 1, .19f, true, trim);
    for (int s = -1; s <= 1; s += 2) {
        slab(&f, 1.096f * s, 0, .251f, .103f, 1.88f, .151f, trim);
        slab(&f, 1.096f * s, 1.62f, .334f, .146f, .254f, .205f, HONEYED);
    }
    for (int i = 0; i < 3; i++)
        slab(&f, 0, .006f + .064f * i, .542f - .084f * i, .95f, .06f, .438f - .132f * i,
             i == 2 ? trim : CUT_STONE);
}
static void shell(int a) {
    bool hall = a == FIRST_FURNACE, green = a == CROCUS_RUN;
    float w = places[a].width, d = places[a].depth;
    // Room for the crane and its overhead sight above the whole basin.
    float h = hall ? 7.43f : green ? 5.119f : 8.743f;
    Color ground = hall ? 0x785453 : green ? 0x54645d : 0x465778;
    box3(0, -.48f, 0, w, .45f, d, ground);
    flagstones(w, d, hall ? 1.911f : 1.712f, ground, 259, 99, 99);
    const Lining surface = {hall    ? 0x75424a
                            : green ? 0x51455b
                                    : 0x3d4c63,
                            hall ? 0x57394a : 0x38334b, green ? 0x96a78d : 0xb98c6e, BRONZE_CAST};
    barrelVault(w, d, h - .061f, 2.76f, 5, 0x34263d, 0x86565c, false);
    for (int j = 0; j < 4; j++) {
        Face f = inside(j, w, d);
        linedWall(&f, j < 2 ? d : w, h, 5, 0, &surface);
        if (j < 2) {
            for (int i = -2; i <= 2; i++) {
                float x = d * i * .393f;
                slab(&f, x, 0, .26f, .336f, h, .28f, PIPE_DARK);
                slab(&f, x, 0, .468f, .177f, h, .164f, j ? BRONZE_CAST : BOTTLE_BLUE);
                for (int k = 0; k < 3; k++)
                    slab(&f, x, .69f + (h - 1.19f) * .5f * k, .40f, .394f, .172f, .333f,
                         k == 1 ? GILT_WIRE : BURNT_EDGE);
                if (i < 2) {
                    float u = x + d * .1965f;
                    lancet(&f, u, 2.39f, .222f, .886f, 1.09f, true,
                           green  ? 0xb0d4b1
                           : hall ? 0xf29558
                                  : 0x80c4d1);
#if defined(__APPLE__)
                    V at=upon(&f,u,2.39f,.231f);
                    dfInteriorWindow(at.x,at.y,at.z,f.nx,f.nz,.886f,1.09f,DFPointed,
                                     green ? 0xb0d4b1 : hall ? 0xf29558 : 0x80c4d1);
#endif
                    plate(&f, u, 2.378f, .257f, .084f, 1.973f, PIPE_DARK);
                    plate(&f, u, 3.191f, .263f, .904f, .087f, PIPE_DARK);
                }
            }
        }
    }
    portal((Face){0, -d, 0, 1}, GILT_WIRE);
}
static void stoveHouse(float x, float y, float z, float r, bool on, bool stocking, float drop) {
    Color c = on ? HONEYED : BOTTLE_BLUE;
#if defined(__APPLE__)
    if (on) {
        dfFXLight(x,y+.37f*r,z-.405f*r,r*2.83f,HONEYED,1.09f);
        dfFXFlare(x,y+.37f*r,z-.405f*r,r*.44f,HONEYED,.33f);
    }
#endif
    box3(x, y, z, .393f * r, .705f * r, .314f * r, stocking ? 0xde8e61 : 0xd5b497);
    box3(x, y + .071f * r, z - .318f * r, .211f * r, .556f * r, .024f * r, PIPE_DARK);
    box3(x, y + .15f * r, z - .348f * r, .163f * r, .414f * r, .025f * r, c);

    // The town gable adds a full-size eave, wider than the gap between these toys.
    // Cut both ends and the bargeboards to the same scale as the little stove.
    float sill = y + .678f * r, ridge = y + 1.04f * r;
    for (int s = -1; s <= 1; s += 2) {
        float end = z + s * .332f * r, edge = x + s * .489f * r;
        tri((V){x - .41f * r, sill, end}, (V){x + .41f * r, sill, end},
            (V){x, ridge, end}, BURNT_EDGE);
        V eave = {edge, sill, z - .423f * r}, peak = {x, ridge, eave.z};
        quad(eave, (V){edge, sill, z + .41f * r}, (V){x, ridge, z + .41f * r}, peak,
             s > 0 ? 0x67415a : 0x482e45);
        quad(eave, peak, add(peak, (V){0, -1, 0}, .077f * r),
             add(eave, (V){0, -1, 0}, .077f * r), PIPE_DARK);
    }
    box3(x + .221f * r, y + .795f * r, z, .083f * r, .432f * r, .11f * r,
         on ? HOT_EDGE : FIRE_IRON);
    if (stocking)
        for (int i = 0; i < 2; i++) {
            float u = x + (-.33f + i * .122f) * r;
            float fall = i ? drop : 0;
            u -= .176f * fall * r;
            float v = y + (.732f - .618f * fall * fall) * r;
            box3(u, v, z - .492f * r, .041f * r, .113f * r, .021f * r, CHALK_ASH);
            box3(u + .029f * r, v - .057f * r, z - .496f * r, .07f * r, .066f * r, .024f * r,
                 PUNCH);
        }
}
static void plinth(float x, float z, Color c) {
    for (int s = -1; s <= 1; s += 2)
        box3(x + s * .97f, 0, z, .145f, .84f, .45f, SOOT_BRICK);
    box3(x, .839f, z, 1.266f, .113f, .61f, c);
    box3(x, .95f, z, 1.249f, .057f, .586f, PIPE_DARK);
}
static void governor(void) {
    for (int i = -3; i <= 3; i++) {
        float x = 2.5f * i, h = 5.99f - 1.09f * fabsf((float)i);
        box3(x, h * .5f, 15.44f, 1.23f, h * .5f, .327f, FIRE_IRON);
        for (int j = -1; j <= 1; j++) {
            taper(x + j * .626f, 0, 14.87f, .264f, .228f, h + (j ? 0 : .72f), 8,
                  i % 2 ? BOTTLE_BLUE : BRONZE_CAST);
            taper(x + j * .626f, h * .57f, 14.87f, .303f, .303f, .279f, 8, GILT_WIRE);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 1.418f;
        box3(x, 0, 12.44f, .429f, 4, .617f, PIPE_DARK);
        for (int j = 0; j < 8; j++)
            box3(x, .35f + j * .47f, 11.792f, .212f, .13f, .071f, j % 3 ? HOT_EDGE : HONEYED);
        linkBeam((V){x, 3.98f, 12.44f}, (V){x * 1.8f, 5.36f, 14.87f}, .449f, .43f, 8, WARM_COPPER);
    }
    limb((V){0, 2.383f, 13}, (V){0, 2.383f, 11.708f}, 2.05f, 1.92f, 16, BURNT_EDGE);
    limb((V){0, 2.383f, 11.689f}, (V){0, 2.383f, 11.558f}, 1.872f, 1.814f, 16, GILT_WIRE);
    limb((V){0, 2.383f, 11.54f}, (V){0, 2.383f, 11.441f}, 1.622f, 1.621f, 16, PIPE_DARK);
    for (int n = 0; n < 12; n++) {
        V u = spoke((V){0, 2.383f, 11.541f}, 1.739f, n * PI / 6);
        linkBeam(u, add(u, (V){0, 0, -1}, .095f), .077f, .07f, 5, BURNT_EDGE);
    }
    plinth(4.51f, -10.11f, BRONZE_CAST);
    plinth(-6.21f, -3.2f, BOTTLE_BLUE);
    plinth(6.21f, -3.2f, PUNCH);
    for (int s = -1; s <= 1; s += 2) {
        float x = 6.21f + s * .938f;
        box3(x, 1.003f, -3.2f, .086f, .949f, .096f, PUNCH);
        box3(x, 1.95f, -3.2f, .157f, .13f, .155f, CHALK_ASH);
        float u = -6.21f + .611f * s;
        limb((V){u, 1.44f, -3.024f}, (V){u, 1.44f, -3.31f}, .489f, .453f, 10, BRONZE_CAST);
        limb((V){u, 1.44f, -3.32f}, (V){u, 1.44f, -3.352f}, .378f, .371f, 10, CHALK_ASH);
    }
    box3(6.21f, 1.82f, -3.2f, .937f, .096f, .094f, PUNCH);
    for (int j = -2; j <= 2; j++)
        box3(6.21f + .333f * j, 1.003f, -3.2f, .073f, .821f, .076f, j == 0 ? CHALK_ASH : PUNCH);
    box3(-5.72f, 0, 12.309f, 1.086f, 2.436f, .165f, PIPE_DARK);
    for (int i = 0; i < 3; i++) {
        box3(-5.72f, .928f + .539f * i, 12.121f, .926f, .229f, .032f, CHALK_ASH);
        for (int j = 0; j < i + 1; j++)
            box3(-6.33f + .517f * j, .928f + .539f * i, 12.076f, .176f, .054f, .026f, BURNT_EDGE);
    }
    taper(0, .018f, 2.26f, 1.08f, .898f, .537f, 9, SOOT_BRICK);
    taper(0, .501f, 2.26f, .917f, .876f, .093f, 10, HONEYED);
    box3(0, .579f, 2.26f, .558f, .497f, .427f, PIPE_DARK);
    box3(0, 1.073f, 2.26f, 1.172f, .124f, .389f, FIRE_IRON);
    for (int s = -1; s <= 1; s += 2)
        box3(.73f * s, 1.193f, 2.26f, .391f, .085f, .161f, HOT_EDGE);
    portal((Face){5.78f, 15.29f, 0, -1}, WARM_COPPER);
    portal((Face){-10.17f, 5.7f, 1, 0}, FROTH);
    portal((Face){10.17f, 5.7f, -1, 0}, DAWN_CROCUS);
    for (int i = -4; i <= 3; i++) {
        for (int s = -1; s <= 1; s += 2) {
            float x = s * 2.36f, z = i * 3.08f;
            box3(x, .018f, z, .066f, .015f, 1.52f, s > 0 ? BRONZE_CAST : BOTTLE_BLUE);
            box3(x, .035f, z, .156f, .017f, .098f, FLAX);
        }
    }
}
void furnaceRoom(int a) {
    shell(a);
    if (a == FIRST_FURNACE)
        governor();
    else if (a == SUNK_STORE)
        sunkenShell();
    else
        seamShell();
}
void dryingWall(void) {
    portal((Face){-10.752f, -.39f, 1, 0}, WARM_COPPER);
    Face f = {10.691f, -.39f, -1, 0};
    slab(&f, 0, 0, .212f, 2.127f, 3.341f, .197f, BURNT_EDGE);
    gable(&f, 0, 3.221f, 2.32f, 1.116f, 1.16f, 0xb46246, BANK_BLUE, PEAT);
    for (int i = -1; i <= 1; i++) {
        plate(&f, i * 1.33f, .88f, .437f, .551f, 1.38f, PIPE_DARK);
        for (int j = 0; j < 4; j++)
            slab(&f, i * 1.33f, .99f + j * .319f, .474f, .562f, .056f, .097f, BRONZE_CAST);
    }
    for (int s = -1; s <= 1; s += 2)
        slab(&f, s * 2.07f, 0, .515f, .136f, 3.25f, .128f, FIRE_IRON);
    slab(&f, 0, 2.751f, .679f, 2.31f, .054f, .054f, FIRE_IRON);
}
static void wash(float x, float y, float z, float a, float w, float h, Color c) {
    V l = {x, y, z - w}, r = {x, y, z + w};
    V b = {x - .048f - .08f * sinf(a), y - h * .5f, z - w};
    V d = add(b, (V){0, 0, 1}, 2 * w);
    V u = {x - .174f - .15f * sinf(a - .42f), y - h, z - w}, v = add(u, (V){0, .04f, 1}, 2 * w);
    quad(l, b, d, r, c);
    quad(b, u, v, d, c);
    linkBeam(u, v, .036f, .036f, 4, BRONZE_CAST);
    for (int s = -1; s <= 1; s += 2)
        box3(x - .02f, y, z + w * s * .79f, .042f, .087f, .032f, GILT_WIRE);
}
void dryingHour(const Game *g) {
    const Save *p = &g->p;
    int n = chosenRepair(p);
    float t = g->poseTime * DT;
    bool warm = tenderHours(p);
    float z = -.39f;
    if (!n) {
        for (int j = 0; j < 2; j++) {
            box3(9.93f, 2.137f, z + j * .421f, .067f, .612f, .103f, 0xc6d7dc);
            box3(9.926f, 2.089f, z + .089f + j * .421f, .072f, .088f, .17f, FROTH);
        }
        return;
    }
    if (warm) {
        int count = n == NEW_JAWS ? 5 : n == OLD_FLOAT ? 2 : 3;
        for (int j = 0; j < count; j++) {
            float a = (j + .5f) * 4 / count - 2;
            wash(9.95f, 2.731f, z + a, t * 2.38f + j, 1.51f / count,
                 n == NEW_JAWS    ? .741f
                 : n == OPEN_SEAM ? 1.448f
                                  : 1.985f,
                 n == OPEN_SEAM ? CHALK_ASH
                 : j % 2        ? FROTH
                                : 0xf7ba71);
            box3(10.089f, 1.487f, z + a, .038f, .666f, 1.46f / count, HONEYED);
        }
    }
    if (n == OPEN_SEAM) {
        for (int s = -1; s <= 1; s += 2) {
            box3(9.917f, 2.773f, z + s * .443f, .281f, .126f, .186f, PIPE_DARK);
            box3(9.791f, 2.895f, z + s * .443f, .136f, .154f, .155f, BRONZE_CAST);
            crocusBud((V){9.783f, 3.03f, z + s * .443f}, s + 2, true);
        }
        for (int i = 0; i < 5; i++)
            crocusBud((V){9.83f, .042f, z - 1.46f + i * .73f}, i, warm);
    } else if (n == NEW_JAWS) {
        for (int j = -1; j <= 1; j += 2) {
            V arm = {9.803f, 3.015f, z + .27f * j};
            V end =
                add(arm, (V){0, .636f, j * (warm ? .474f + .247f * sinf(t * 3.12f) : .423f)}, 1);
            linkBeam(arm, end, .082f, .093f, 7, GILT_WIRE);
            box3(end.x, end.y, end.z, .101f, .143f, .262f, COPPER_JAW);
        }
    } else {
        float h = 3.363f + (warm ? .326f * sinf(t * 2.03f) : -.26f);
        taper(9.78f, 2.67f, z, .068f, .068f, 1.33f, 6, PIPE_DARK);
        ball((V){9.78f, h, z}, .317f, GILT_WIRE);
    }
}
static void onShift(const Game *g) {
    float t = g->poseTime * DT;
    const Save *p = &g->p;
    if (audienceOpen(p)) {
        // A red letter outside the mouth of the steps.
        box3(5.78f, 1.086f, 12.197f, .388f, .52f, .037f, 0xffe6b5);
        box3(5.78f, 1.084f, 12.151f, .079f, .52f, .016f, 0xb73336);
        linkBeam((V){5.78f, 1.605f, 12.2f}, (V){5.78f, 5.082f, 12.2f}, .015f, .034f, 5, GILT_WIRE);
        ball((V){5.78f, 1.338f, 12.13f}, .11f, 0xc33336);
    }
    bool atStove = g->page == FURNACE_PAGE && g->furnace.site == THREE_HOUSES;
    bool running = tenderHours(p);
    int choice = chosenRepair(p);
    if (g->page != FURNACE_PAGE)
        figure(g, (Guest){1, 3, 2, 4, 1, SMITH_APRON}, (V){-4.45f, 0, -10.2f}, PI - .156f,
               g->page == AUDIENCE_PAGE || (g->page == TALK && g->dialog == MALKA) ? 0 : 4.1f,
               MALKA);
    if (atStove || inView(4.51f, -10.11f, 2)) {
        const Furnace *w = &g->furnace;
        bool failing = atStove && w->mode == STOVE_COLD;
        float drop = failing ? fminf(1, fmaxf(0, (w->age - 29) / 21.f)) : 0;
        for (int i = 0; i < 3; i++) {
            float x = 4.51f + .771f * (i - 1);
            bool open = atStove ? (g->furnace.value & (1 << i)) != 0 : i == 0;
            // An overloaded stove lights, then loses one house at a time.
            bool on = open && (!atStove || w->value != 7 ||
                               (failing ? w->age < 9 + i * 10 : !(p->furnace & THREE_COLD)));
            stoveHouse(x, 1.014f, -10.11f, .692f, on, i == 2, drop);
            if (open)
                taper(x + .154f, 1.846f, -10.11f, .049f, .096f, .147f + .053f * sinf(4 * t + i), 5,
                      on ? HONEYED : FROTH);
        }
    }
    if (inView(-6.21f, -3.2f, 2))
        for (int i = 0; i < 2; i++) {
            int n = g->page == FURNACE_PAGE && g->furnace.mode == DIVIDE_TRY
                        ? furnaceLoad(g->furnace.value)
                    : p->furnace & LOAD_CLEAR ? 5
                                              : 0;
            V u = {-6.21f + (i ? .611f : -.611f), 1.44f, -3.386f};
            linkBeam(u, spoke(u, .337f, (i ? n - 5 : 5 - n) * .26f), .056f, .038f, 5, PUNCH);
        }
    if (!inView(0, 11.23f, 3.4f))
        return;
    float a = running ? t * .547f : 0;
    furnaceRing((V){0, 2.383f, 11.312f}, 1.413f, a, choice ? GILT_WIRE : 0x9c756e, 12);
    if (choice == NEW_JAWS) {
        for (int j = -1; j <= 1; j += 2) {
            float x = j * (running ? .518f + .269f * sinf(t * 2.81f) : .687f);
            box3(x, 1.701f, 10.941f, .154f, 1.387f, .123f, HOT_EDGE);
            for (int s = -1; s <= 1; s += 2)
                box3(x - j * .114f, 2.253f + s * .693f, 10.926f, .253f, .282f, .146f, HONEYED);
        }
    } else if (choice == OLD_FLOAT) {
        taper(0, 1.25f, 10.876f, .061f, .061f, 2.23f, 7, BOTTLE_BLUE);
        ball((V){0, running ? 2.371f + .544f * sinf(t * 2.03f) : 1.764f, 10.876f}, .464f, HONEYED);
    } else if (choice == OPEN_SEAM) {
        for (int j = 0; j < 6; j++)
            crocusBud((V){1.684f - .686f * j, .071f, 10.598f}, j, running);
        // A shelf on two pipes catches the overflow below the hub.
        for (int s = -1; s <= 1; s += 2)
            taper(s * .406f, 0, 10.625f, .071f, .068f, 1.537f, 7, BRONZE_CAST);
        box3(0, 1.516f, 10.625f, .545f, .096f, .167f, GILT_WIRE);
        for (int j = -1; j <= 1; j++) {
            float x = j * .342f;
            taper(x, 1.606f, 10.625f, .113f, .16f, .243f, 7, BANK_TEAL);
            crocusBud((V){x, 1.832f, 10.625f}, j + 2, true);
        }
    }
}
void furnaceLife(const Game *g) {
    if (g->p.area == SUNK_STORE)
        furnaceStore(g);
    else if (g->p.area == CROCUS_RUN)
        furnaceGarden(g);
    else {
        onShift(g);
        if (palaceOpen(&g->p))
            palaceLife(g);
    }
}

static void sight(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(at.x - eye.x, at.z - eye.z));
    setSightline();
}
bool furnaceCamera(const Game *g) {
    if (g->page != FURNACE_PAGE && g->page != TALK)
        return false;
    int site = g->page == FURNACE_PAGE ? g->furnace.site : g->dialog;
    if (site == HAMMER_RAIL && g->page == FURNACE_PAGE &&
        (g->furnace.mode == RAM_RUN || g->furnace.mode == RAM_PAUSE ||
         g->furnace.mode == RAM_LOST)) {
        sight((V){0, 25.236f, -5.46f}, (V){0, 14, .018f});
        hammerFloor(g);
        return true;
    }
    switch (site) {
    case MALKA:
        sight((V){-3.89f, 1.54f, -12.42f}, (V){-4.45f, 1.137f, -10.2f});
        break;
    case RUSK_PORTER:
        sight((V){-5.21f, 1.526f, -5.87f}, (V){-4.64f, 1.087f, -3.68f});
        break;
    case THREE_HOUSES:
        sight((V){4.51f, 2.236f, -12.63f}, (V){4.51f, 1.074f, -10.12f});
        break;
    case LOAD_TABLE:
        sight((V){-6.213f, 1.857f, -5.991f}, (V){-6.21f, 1.04f, -3.201f});
        break;
    case FIRE_JIG:
        sight((V){1.196f, 2.941f, -.804f}, (V){0, .646f, 2.236f});
        break;
    case TENDER_WHEEL:
    case SHIFT_ROTA:
        sight((V){.198f, 2.374f, 6.18f}, (V){0, 1.384f, 11.526f});
        break;
    case HAMMER_RAIL:
        sight((V){7.71f, 2.235f, -6.1f}, (V){6.212f, 1.093f, -3.212f});
        break;
    case FLOAT_CRANE: {
        // Keep the last slide visible. Follow the float down to the hook
        // above the result panel, even if the player stays to read it.
        float t = g->furnace.mode == DRIFT_DONE ? fminf(1, g->furnace.age / 23.f) : 0;
        float ease = t * t * (3 - 2 * t);
        V to = {-3.784f * ease, .447f, 6.214f - 3.485f * ease};
        sight(add(to, (V){0, 9.573f - 5.219f * ease, -.232f}, 1), to);
        break;
    }
    case WEST_PETAL:
    case EAST_PETAL: {
        float x = site == WEST_PETAL ? -5.31f : 5.31f;
        sight((V){x, 3.558f, .81f}, (V){x, .626f, 1.862f});
        break;
    }
    case COOL_ROOT:
        sight((V){4.634f, 2.566f, 4.446f}, (V){1.435f, -.378f, 6.412f});
        break;
    default:
        return false;
    }
    furnaceLife(g);
    return true;
}
