#include "tin.h"

// The front drops down into a puppet theatre. The same deep blue backing
// keeps the games legible at dusk, in rain and when the pot is steaming.
static void scenery(float t, bool board) {
    static const Color flags[] = {PIPING, HONEY, ENAMEL, COTTON};
    const float back = 2.55f;
    quad((V){-8, -5, back}, (V){8, -5, back}, (V){8, 8, back}, (V){-8, 8, back}, 0x17334d);
    for (int i = 0; i < 29; i++) {
        float x = i * .48f - 6.72f, y = 1.38f + 1.66f * sinf(i * 2.4f);
        float r = i % 3 == 0 ? .102f : .061f;
        for (int j = -1; j <= 1; j += 2)
            tri((V){x, y + 1.46f * r, 2.53f}, (V){x + j * r, y, 2.53f},
                (V){x, y - 1.46f * r, 2.53f}, 0x38657b);
    }
    // A line of little triangular washing flags sags between the posts.
    for (int i = -8; i <= 8; i++) {
        float x = i * .688f, y = 3.35f + .026f * x * x;
        float sway = .065f * sinf(t * 1.9f + i);
        linkBeam((V){x - .346f, y - .017f * x, 1.56}, (V){x + .346f, y + .017f * x, 1.56}, .021,
                 .021, 4, 0xc4874a);
        tri((V){x - .298f, y - .017f * x, 1.55}, (V){x + .298f, y + .017f * x, 1.55},
            (V){x + sway, y - .382f, 1.58f + sway}, flags[(i + 8) % 4]);
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 4.37f;
        for (int i = -2; i <= 2; i++) {
            float end = x + i * .32f;
            V cinch = {j * 4.64f + .196f * i, 1.44, .014f * i};
            limb((V){end, -2, -.17}, cinch, .358, .246, 7, i % 2 ? 0x882748 : 0xc03640);
            limb(cinch, (V){end - .71f * j, 5.69f, -.37}, .246, .592, 7,
                 i % 2 ? 0x822346 : 0xd94646);
        }
        taper(j * 4.64f, 1.38, 0, .68, .677, .177, 12, HONEY);
        limb((V){j * 3.69f, 4.35, .67}, (V){j * 3.69f, 2.62, .67}, .026, .02, 4, 0xd77732);
        taper(j * 3.69f, 2.323, .67, .154, .214, .394, 7, 0xffde84);
        taper(j * 3.69f, 2.717, .67, .291, .09, .18, 7, 0x964035);
        taper(j * 3.69f, 2.228, .67, .194, .215, .096, 7, HONEY);
    }
    // The board hangs below the usual floor line. Lower the boards,
    // including the apron, so the last row stays in front of the stage.
    float ground = board ? -.824f : 0;
    for (int i = 0; i < 8; i++) {
        float z = 2.1f - .78f * i;
        box3(0, ground - .16, z, 6.5, .159, .386, i % 2 ? 0xa05941 : 0x904b42);
    }
    box3(0, ground - 1.55, -1.82, 5.46, 1.534, .22, 0x732c39);
    box3(0, ground - .242, -1.86, 5.454, .108, .224, HONEY);
}

static void basket(const Thursday *t, float time) {
    const float step = 1.429f;
    int wind = sockWind(t);
    for (int i = 0; i < SOCK_WIDTH; i++) {
        float x = (i - 2) * step;
        bool ours = t->pos == i;
        box3(x, .028, .21, .633, .086, .56, ours ? HONEY : BELT);
        box3(x, .104, .21, .592, .071, .496, ours ? 0x169e93 : 0x5b5455);
        // Five tall pegs. The line of dashes keeps the lane apparent.
        for (int j = 0; j < 7; j++)
            taper(x, .317f + j * .351f, .59, .021, .021, .183, 4,
                  i == sockStart(t) ? 0xb7d9b2 : 0x4e7682);
        taper(x, 2.812, .59, .065, .051, .209, 6, COTTON);
    }
    float offset = (t->from - t->pos) * t->glide / 6.f;
    float x = step * (t->pos - 2 + offset);
    bool caught = t->hook && t->won;
    for (int j = -1; j <= 1; j += 2) {
        if (t->paw && (unsigned)(t->pos + j) < SOCK_WIDTH) {
            // Sasha can hold up the far end of a second net.
            V c = {x + j * step, .431, -.041};
            linkBeam((V){x, .48, .03}, c, .044, .049, 5, HONEY);
            taper(c.x, .234, c.z, .24, .444, .246, 8, 0xea8931);
            taper(c.x, .445, c.z, .469, .48, .091, 8, COTTON);
            taper(c.x, .521, c.z, .352, .365, .021, 8, BELT);
        }
    }
    taper(x, .208, -.03, .362, .529, .443, 10, ENAMEL);
    taper(x, .338, -.03, .433, .452, .075, 10, COTTON);
    taper(x, .588, -.03, .563, .579, .106, 10, caught ? MINT : HONEY);
    taper(x, .689, -.03, .461, .49, .022, 10, BELT);
    float sign = wind < 0 ? -1.f : 1.f;
    float start = (sockStart(t) - 2) * step;
    float flight = clamp((float)t->spin / SOCK_FLIGHT, 0, 1);
    float fish = start + step * wind * flight;
    float land = caught ? .607f : .161f;
    sockToy((V){fish, land + (2.406f - land) * (1 - flight * flight), -.162f}, .94f, time,
            -.224f * sign + .17f * sinf(6 * time));
}

static V seatOnTray(int i, float lean, float rise) {
    float reach = (i < 3 ? i - 3 : i - 2) * 1.033f;
    return (V){reach * cosf(lean) - rise * sinf(lean),
               .875f + reach * sinf(lean) + rise * cosf(lean), 0};
}
static void tray(const Thursday *t, float time) {
    // The balance is live even before placing the next plate.
    float lean = -.207f * tanhf(.241f * teaTip(t, true));
    taper(0, 0, 0, .676, .474, .21, 9, BELT);
    taper(0, .187, 0, .452, .119, .68, 9, HONEY);
    V a = seatOnTray(0, lean, 0), b = seatOnTray(5, lean, 0);
    limb(a, b, .14, .14, 8, ENAMEL);
    limb((V){0, .872, 0}, (V){0, .872, -.241}, .179, .187, 10, HONEY);
    for (int i = 0; i < GOOSE_SEATS; i++) {
        int plate = teaSeat(t, i);
        bool focus = t->pos == i && !t->won && t->count < TEA_PLATES;
        V seat = seatOnTray(i, lean, .12);
        limb(seatOnTray(i, lean, -.071), seat, .422, .483, 9, focus ? HONEY : 0x405176);
        if (plate < 0 && focus)
            plate = t->count + 1;
        if (plate >= 0)
            plateToy(seatOnTray(
                         i, lean,
                         .12f + (focus && teaSeat(t, i) < 0 ? .148f + .037f * sinf(time * 5) : 0)),
                     plate, .99f, time, lean);
        if (focus) {
            float height = seat.y + 1.316f + .054f * sinf(time * 4);
            tri((V){seat.x, height, -.27}, (V){seat.x - .209f, height + .255f, -.27},
                (V){seat.x + .209f, height + .255f, -.27}, HONEY);
        }
    }
}

static V squareAt(int pos) {
    return (V){.926f * (pos % JIG_SIDE - 1.5f), 1.31f - .926f * (pos / JIG_SIDE - 1.5f), 0};
}
static void jigBoard(const Thursday *t, float time) {
    box3(0, -.665, .314, 1.972, 3.951, .171, 0xc2945d);
    box3(0, -.572, .131, 1.874, 3.77, .062, BELT);
    for (int cell = 0; cell < JIG_SIDE * JIG_SIDE; cell++) {
        V at = squareAt(cell);
        float x = at.x, y = at.y;
        int bell = jigCell(cell);
        bool rang = bell > 0 && (t->struck & bell);
        Color paper = (cell + cell / JIG_SIDE) % 2 ? 0x366b80 : 0x2a5067;
        box3(x, y - .443f, .017, .444, .886, .059, rang ? 0x206258 : paper);
        if (bell < 0) {
            for (int i = -1; i <= 1; i += 2)
                taper(x, y + .259f * i - .062f, -.285, .347, .346, .126, 9, 0xaf6b47);
            taper(x, y - .223f, -.285, .28, .28, .448, 8, PIPING);
            for (int i = -1; i <= 1; i++)
                taper(x, y + i * .103f - .032f, -.285, .292, .292, .063, 8, JAM);
        } else if (rang) {
            V joint = {x - .079f, y - .192f, -.084};
            limb((V){x - .276f, y, -.084}, joint, .054, .054, 5, MINT);
            limb(joint, (V){x + .264f, y + .205f, -.084}, .054, .054, 5, MINT);
        } else if (bell > 0) {
            taper(x, y - .293f, -.188, .082, .081, .174, 7, COTTON);
            taper(x, y - .17f, -.222, .281, .13, .334, 8, HONEY);
            taper(x, y - .209f, -.222, .309, .316, .083, 9, 0xffdd86);
            taper(x, y + .164f, -.222, .129, .057, .095, 6, COTTON);
        } else if (cell == JIG_FLAG) {
            box3(x - .17f, y - .29f, -.133, .026, .599, .027, COTTON);
            tri((V){x - .17f, y + .296f, -.133}, (V){x + .31f, y + .158f, -.136},
                (V){x - .17f, y - .016f, -.133}, t->struck == 7 ? MINT : 0xff795c);
        }
    }
    V pos = between3(squareAt(t->pos), squareAt(t->pos + t->slide), t->glide / (float)JIG_STEP);
    pos.y -= .362f;
    pos.z = -.375f;
    slipperToys(pos, .982f, time, t->slide ? .813f : .06f);
    for (int i = 0; i < 3; i++) {
        float x = -2.666f, y = 2.284f - i * .94f;
        bool rang = t->struck & (1 << i);
        taper(x, y - .21f, .122, .352, .125, .492, 9, rang ? HONEY : 0x527082);
        taper(x, y - .271f, .122, .385, .392, .107, 9, rang ? COTTON : 0x677e86);
        if (rang) {
            taper(x, y - .385f, .122, .071, .072, .132, 8, HONEY);
            for (int j = -1; j <= 1; j += 2)
                linkBeam((V){x + j * .319f, y + .11f, .12}, (V){x + j * .495f, y + .25f, .12}, .038,
                         .021, 4, HONEY);
        }
    }
}

static void wagon(V at, int town, float size, float time) {
    Frame f = stood(at, 0, size);
    const Color paint[] = {0x268793, 0xdd7831, 0x994b8c};
    rod(&f, (V){0, .199, 0}, (V){0, .314, 0}, .65, .703, 11, paint[town]);
    rod(&f, (V){0, .296, 0}, (V){0, .37, 0}, .697, .687, 11, HONEY);
    for (int j = -1; j <= 1; j += 2) {
        float x = .361f * j;
        rod(&f, (V){x, .153, -.367}, (V){x, .153, -.599}, .161, .161, 10, BELT);
        rod(&f, (V){x, .153, -.593}, (V){x, .153, -.641}, .124, .124, 9, COTTON);
        rod(&f, (V){x, .153, -.64},
            (V){x + .053f * sinf(time * 9), .153f + .053f * cosf(time * 9), -.668}, .054, .049, 6,
            PIPING);
    }
    floatToy(to(&f, (V){0, .37, 0}), town, 1.063f * size, time);
}

// The inside of the miniature. Twin escapements run behind a row
// of tuned brass teeth. Their crowns match the towel's gold edges.
static void clockFace(float x, float h, float a, Color rim) {
    V hub = {x, h, 2.16};
    limb(hub, (V){x, h, 2.24}, .916, .927, 24, rim);
    limb(hub, (V){x, h, 2.116}, .752, .748, 24, 0x263451);
    for (int j = 0; j < 12; j++) {
        float theta = a + PI * j / 6, dx = sinf(theta), dy = cosf(theta);
        linkBeam((V){x + .85f * dx, h + .85f * dy, 2.202},
                 (V){x + 1.05f * dx, h + 1.05f * dy, 2.202}, .14, .108, 5, rim);
        if (j % 2 == 0)
            linkBeam((V){x, h, 2.068}, (V){x + .768f * dx, h + .768f * dy, 2.068}, .091, .054, 5,
                     rim);
    }
    limb(hub, (V){x, h, 2.004}, .223, .175, 10, HONEY);
}
static void cupboard(const Save *p, int mode, float time) {
    quad((V){-8, -5, 2.54}, (V){8, -5, 2.54}, (V){8, 8, 2.54}, (V){-8, 8, 2.54}, 0x1a354b);
    box3(0, -.185, 0, 7, .184, 3, 0x854736);
    box3(0, -.29, -1.91, 7, .29, .08, JAM);
    box3(0, -.082, -1.968, 7, .052, .056, HONEY);
    box3(0, 3.573, 2.237, 7, .319, .236, 0x803d36);
    box3(0, 3.51, 2.233, 7, .08, .226, HONEY);
    for (int i = -1; i <= 1; i += 2) {
        float x = 4.56f * i;
        taper(x, .034, .201, .56, .445, 4.603, 10, 0x99433a);
        for (int k = 0; k < 3; k++)
            taper(x, k * 1.42f + .18f, .201, .603, .58, .162, 10, HONEY);
        clockFace(3.44f * i, 2.049f, (mode == TIN_MARCH ? time * 1.25f : .4f) * i,
                  i > 0 ? 0xb45735 : 0xb1753e);
    }
    for (int j = -5; j <= 5; j++) {
        float x = j * .383f;
        float len = .378f + .086f * (j + 5);
        box3(x, 3.433f - len, 2.09, .079, len + .105f, .073, 0xd6a05e);
        box3(x, 3.434f - len, 2.09, .122, .065, .104, COTTON);
    }
    for (int j = 0; j < THURSDAY_STOPS; j++) {
        float x = (j - 1) * 1.08f;
        // A medal hangs from each star earned at the fair, in town order.
        if (p->thursday & midwayStar(j)) {
            float y = 3.086f + .068f * cosf(4 * time + j);
            linkBeam((V){x, 3.55, 1.743}, (V){x, y, 1.743}, .056, .06, 5, PIPING);
            limb((V){x, y, 1.745}, (V){x, y, 1.627}, .244, .23, 10, HONEY);
            limb((V){x, y, 1.628}, (V){x, y, 1.61}, .163, .156, 5, COTTON);
        }
    }
}

static void ticker(const Thursday *t, int mode, float time, int place, bool home) {
    bool show = mode == TIN_MARCH, reply = mode == TIN_REPLY;
    if (show || reply) {
        // The red carpet is on the stage behind his thimble. First
        // and last each get a moment to bow right beside Knot.
        box3(0, .013, .483, 5.844, .494, .596, JAM);
        box3(0, .45, .456, 5.844, .067, .596, HONEY);
        if (reply)
            knotOnHisSeat((V){-2.261, .522, .393}, 1.2, time, !home || (t->wave && t->age < 88));
        else
            knotOnHisSeat((V){-2.29, .009, -1.144}, 1.14, time, t->until > 0);
        for (int i = 0; i < 3; i++) {
            float u = (float)t->age / MARCH_LENGTH;
            float x = reply ? -.456f + 1.547f * i : -5.772f + u * 16.5f - i * 2.339f;
            if (x < -6 || x > 6)
                continue;
            float bounce = show && x < -1.75f && x > -2.75f ? .187f * sinf(PI * (x + 2.75f)) : 0;
            wagon((V){x, .522f + bounce, .207}, (i + t->choice) % 3, reply ? 1.035f : 1.509f,
                  time + .33f * i);
        }
        if ((show && t->until) || reply) {
            for (int i = 0; i < 30; i++) {
                float a = time + i * 1.7f, drop = fmodf(time * 1.31f + .379f * i, 2.92f);
                float x = -3.75f + i * .246f + .252f * sinf(a), y = 3.44f - drop;
                tri((V){x - .057f, y, .674}, (V){x + .07f, y + .039f * cosf(a), .704},
                    (V){x, y + .151f, .684}, i % 2 ? HONEY : MINT);
            }
        }
        return;
    }
    bool travel = mode == TIN_ROADS || mode == TIN_ORDER;
    if (travel)
        place = t->choice;
    // A turntable brings the chosen float up front.
    box3(0, .288, .07, 3.65, .377, 1.058, 0x563239);
    box3(0, .533, .065, 3.691, .156, 1.088, HONEY);
    for (int i = -4; i <= 4; i++)
        tri((V){i * .774f - .35f, .527f, -1.009f}, (V){i * .774f + .35f, .527f, -1.009f},
            (V){i * .774f, .135f, -1.013f}, i % 2 ? ENAMEL : PIPING);
    bool empty = mode == TIN_CORD || mode == TIN_GONE;
    if (travel) {
        for (int i = -1; i <= 1; i++) {
            Color top = i ? 0x31455a : 0xf69345;
            taper(i * 2.256f, .697, 0, .81, .84, .099, 10, top);
            if (mode == TIN_ROADS && (place + i + 3) % 3 == t->town)
                continue;
            wagon((V){i * 2.256f, .796, 0}, (place + i + 3) % 3, i ? .937f : 1.478f, time);
        }
    } else {
        if (!empty)
            knotOnHisSeat((V){-1.527, .691, 0}, 1.365, time, mode == TIN_TALK || mode == TIN_STAMP);
        if (mode == TIN_GONE) {
            // The old float rolls off, then the new one takes its bow.
            float u = clamp(time * 1.04f, 0, 1);
            u = u * u * (3 - 2 * u);
            if (u < .85f)
                wagon((V){6.26f * u, .69, 0}, t->town, 1.473f, time);
            if (u > .15f)
                wagon((V){6.26f * (u - 1), .69, 0}, place, 1.473f, time);
        } else if (mode == TIN_RULES && place == AT_BAKERS)
            plateToy((V){1.377, .69, 0}, 0, 2.167f, time, 0);
        else
            wagon((V){empty ? 0 : 1.429, .69, 0}, place, 1.473f, time);
    }
}
void ticketStage(const Game *g) {
    const Thursday *t = &g->midway;
    int mode = t->mode == TIN_BREAK ? t->prev : t->mode;
    float time = t->age * DT;
    bool home = hasMusicBox(&g->p);
    day = 1;
    yaw = 0;
    pitch = mode == TIN_SLIDE ? 0 : .179f;
    eye = mode == TIN_SLIDE ? (V){0, 1.172, -6.27f} : (V){0, 2.386f, -6.259f};
    setSightline();
    float old = detail;
    detail = 1;
    if (mode == TIN_CATCH)
        basket(t, time);
    else if (mode == TIN_BALANCE)
        tray(t, time);
    else if (mode == TIN_SLIDE)
        jigBoard(t, time);
    else
        ticker(t, mode, time, mode == TIN_GONE ? midwayTown(&g->p) : t->town, home);
    if (home)
        cupboard(&g->p, mode, time);
    else
        scenery(time, mode == TIN_SLIDE);
    detail = old;
}
