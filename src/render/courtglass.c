#include "ironhouse.h"

// Court and council use the same three flues, crown and round table,
// seen from opposite sides of the glass. Only the walkable height
// moves. Cut the panes out between lead strips instead of sorting
// several floors of transparency.
void winterHoop(V c, float radius, float width, int count, int gaps, Color color) {
    for (int i = 0; i < count; i++) {
        if (gaps && i % gaps == 0)
            continue;
        float a = 2 * PI * i / count, b = 2 * PI * (i + 1) / count;
        V u = {sinf(a), 0, cosf(a)}, v = {sinf(b), 0, cosf(b)};
        quad(add(c, u, radius), add(c, v, radius), add(c, v, radius - width),
             add(c, u, radius - width), color);
    }
}

static void spokes(float y) {
    V hub = {0, y, 0};
    winterHoop(hub, 5.51f, .6f, 24, 0, HALL_IRON);
    winterHoop(add(hub, (V){0, 1, 0}, .019f), 5.23f, .113f, 24, 0, GILT_WIRE);
    winterHoop(hub, 3.42f, .14f, 24, 0, COLD_PANE);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        V u = {sinf(a), 0, cosf(a)}, v = {sinf(b), 0, cosf(b)};
        V throat = add(hub, u, 5.24f);
        linkBeam(add(hub, u, 1.07f), throat, .048f, .061f, 4, BRONZE_CAST);
        linkBeam(throat, add(hub, v, 5.24f), .15f, .15f, 5, HALL_IRON);
        linkBeam(throat, add(throat, (V){0, -1, 0}, .59f), .061f, .014f, 5, INLAY);
        if (!(i % 3))
            continue;
        V line = add(hub, u, 3.71f);
        tri(line, add(hub, v, 4.421f), add(hub, v, 4.71f), i % 2 ? COLD_PANE : 0x476177);
    }
}

static void glassFloor(float y) {
    // A pale tiled walk surrounds the twelve panes.
    for (int i = 0; i < 24; i++) {
        float a = 2 * PI * i / 24, b = 2 * PI * (i + 1) / 24;
        V u = {sinf(a), 0, cosf(a)}, v = {sinf(b), 0, cosf(b)}, c = {0, y, 0};
        quad(add(c, u, 5.31f), add(c, v, 5.31f), add(c, v, 22), add(c, u, 22),
             i % 2 ? 0x485574 : 0x4f5f7f);
        quad(add(c, u, 5.52f), add(c, v, 5.52f), add(add(c, v, 5.52f), (V){0, -1, 0}, .23f),
             add(add(c, u, 5.52f), (V){0, -1, 0}, .23f), BRONZE_CAST);
    }
    spokes(y + .03f);
    winterHoop((V){0, y + .023f, 0}, 6.7f, .16f, 32, 0, COLD_PANE);
    winterHoop((V){0, y + .031f, 0}, 7.34f, .17f, 32, 3, GILT_WIRE);
}

static void speakingRing(float y) {
    taper(0, y, 0, 1.54f, 1.14f, .16f, 16, FIRE_IRON);
    taper(0, y + .15f, 0, .93f, .82f, .61f, 10, BRONZE_CAST);
    taper(0, y + .74f, 0, 1.52f, 1.81f, .183f, 20, BURNT_EDGE);
    taper(0, y + .921f, 0, 1.81f, 1.81f, .07f, 20, GILT_WIRE);
    taper(0, y + .99f, 0, 1.81f, 1.7f, .08f, 20, 0x763548);
    winterHoop((V){0, y + 1.082f, 0}, 1.53f, .057f, 20, 0, INLAY);
    for (int i = 0; i < 3; i++) {
        float a = (i - 1) * 1.3f;
        V at = {sinf(a) * 1.34f, y + 1.08f, cosf(a) * 1.34f};
        V tip = {at.x * 1.072f, y + 1.62f, at.z * .68f};
        linkBeam(at, tip, .069f, .1f, 6, BRONZE_CAST);
        V end = add(tip, (V){0, .37f, -1}, .31f);
        linkBeam(tip, end, .097f, .24f, 8, GILT_WIRE);
        linkBeam(end, add(end, (V){0, 0, -1}, .018f), .171f, .175f, 8, PIPE_DARK);
    }
    // The eight long teeth are the same silhouette visible from the
    // inscription on the floor and from the table above.
    for (int i = 0; i < 8; i++) {
        float a = i * PI * .25f;
        V u = {sinf(a), 0, cosf(a)}, c = {0, y, 0}, at = add(c, u, 1.3f);
        linkBeam(at, add(add(c, u, 1.79f), (V){0, -1, 0}, .88f), .218f, .058f, 5, GILT_WIRE);
    }
    taper(0, y - 1.28f, 0, .11f, .61f, 1.27f, 8, HONEYED);
    taper(0, y - .43f, 0, .53f, 1.56f, .418f, 8, FIRE_IRON);
}

// A block with its back in the wall. Seen from below as well as in front
static void shaft(const Face *f, float u, float y, float d, float half, float high, Color c) {
    plate(f, u, y, d, half, high, c);
    quad(upon(f, u - half, y, d), upon(f, u + half, y, d), upon(f, u + half, y, 0), upon(f, u - half, y, 0), shade(c, .55f));
}
// The arches toTheBell draws, so that no pillar stands in one
static bool inDoorway(int area, V at) {
    static const short out[] = {FLUE_OUT, CRADLE_OUT, COURT_RISE, RING_DESCENT, BACK_CHAIN, LOWER_OUT, LOWER_OUT + 3, UPPER_OUT, UPPER_OUT + 3};
    for (int i = 0; i < COUNT(out); i++) {
        const Site *s = sites + out[i];
        if (s->area == area && fabsf(s->x - at.x) < 1.95f && fabsf(s->z - at.z) < 2.4f)
            return true;
    }
    return false;
}
static void palaceWalls(int area, float width, float depth, float top) {
    bool vault = area == PLUMB_CELLAR, gear = area == UPPER_GEAR || area == LOWER_GEAR;
    for (int k = 0; k < 4; k++) {
        Face f = inside(k, width, depth);
        float span = k < 2 ? depth : width;
        int bays = vault ? 3 : gear ? 5 : 7;
        float step = 2 * span / bays;
        Color stone = vault ? 0x48384f : gear ? 0x5b3a50 : 0x384366;
#if defined(__APPLE__)
        unsigned doors = 0;
        for (int i = 1; i < bays; i++) {
            float u = (i + .5f) * step - span;
            if (inDoorway(area, upon(&f, u - step * .5f, 0, 0)))
                doors |= 1u << i;
        }
        dfWinterWall(area, f.x, f.z, f.nx, f.nz, span, top, bays, stone, doors);
#endif
        // Down to the floor. Box3 wants the bottom and the whole height, and
        // until 1.112 these had the middle and half of it.
        slab(&f, 0, -.1f, -.25f, span + .2f, top + .2f, .26f, stone);
        plate(&f, 0, .02f, .045f, span, 1.96f, shade(stone, .66f));
        plate(&f, 0, .02f, .09f, span, .2f, HALL_IRON);
        plate(&f, 0, 2.01f, .086f, span, .053f, INLAY);
        plate(&f, 0, top - .85f, .103f, span, .13f, BRONZE_CAST);
        for (int i = 0; i < bays; i++) {
            float u = (i + .5f) * step - span;
            float h = top - 3.74f;
            lancet(&f, u, 2.32f, .077f, .95f, h, true, HALL_DARK);
            lancet(&f, u, 2.57f, .104f, .738f, h - .4f, true,
                   vault  ? 0x97727a
                   : gear ? (area == UPPER_GEAR ? COLD_PANE : 0xc86949)
                          : 0x6f88a7);
#if defined(__APPLE__)
            V sill=upon(&f,u,2.57f,.113f);
            dfInteriorWindow(sill.x,sill.y,sill.z,f.nx,f.nz,.738f,h-.4f,DFPointed,
                             vault ? 0x97727a : gear ? (area==UPPER_GEAR ? COLD_PANE : 0xc86949) : 0x6f88a7);
#endif
            facing(&f, u, 2.48f, .125f, .052f, h, HALL_IRON);
            facing(&f, u, 3.85f, .14f, .823f, .084f, HALL_IRON);
            if (i && !inDoorway(area, upon(&f, u - step * .5f, 0, 0))) {
                plate(&f, u - step * .5f, 0, .444f, .213f, top, HALL_IRON);
                shaft(&f, u - step * .5f, 1.952f, .523f, .291f, .206f, GILT_WIRE);
            }
            if (!gear && !vault && !(i % 2))
                banner(&f, u, top - 1.26f, .55f, 2.15f, VESKA_RED, GILT_WIRE);
        }
    }
    box3(0, top + .19f, 0, width, .16f, depth, HALL_DARK);
}

static void flue(int room, float base) {
    const Site *s = sites + LOFT_PIPE + room;
    float x = s->x, z = s->z + .93f;
    Color c = room == 1 ? BURNT_EDGE : room == 2 ? 0x755578 : BOTTLE_BLUE;
    box3(x, base - .02f, z, 1.22f, 3.92f, .91f, c);
    Face face = {x, z - .915f, 0, -1};
    gable(&face, 0, base + 3.82f, 1.35f, 1.091f, 1.91f, c, HALL_DARK, GILT_WIRE);
    plate(&face, 0, base + 1.149f, .026f, 1.107f, 2.518f, HALL_IRON);
    for (int i = -1; i <= 1; i += 2) {
        slab(&face, i * 1.106f, base, .054f, .08f, 3.68f, .147f, INLAY);
        slab(&face, i * .846f, base + 3.83f, .042f, .235f, .117f, .168f, GILT_WIRE);
    }
    taper(x, base + 3.72f, z, .548f, .37f, 3.05f, 8, PIPE_DARK);
    for (int i = 0; i < 3; i++)
        taper(x, base + 4.97f + i * .86f, z, .593f, .576f, .123f, 8, INLAY);
    if (room == 0) {
        taper(x, base + 4.04f, z - 1.121f, .387f, .209f, .562f, 8, BRONZE_CAST);
        taper(x, base + 4.01f, z - 1.121f, .476f, .453f, .127f, 8, GILT_WIRE);
        linkBeam((V){x + .52f, base + .5f, z - 1.17f}, (V){x + .52f, base + 4.49f, z - 1.17f},
                 .048f, .041f, 4, FLAX);
    } else if (room == 1) {
        lancet(&face, 0, base + .23f, .102f, .77f, .91f, false, PIPE_DARK);
        for (int j = 0; j < 3; j++)
            box3(x + (j - 1) * .356f, base + .467f, z - 1.022f, .14f, .148f, .16f, HONEYED);
    } else {
        for (int i = 0; i < 2; i++) {
            float u = (i ? 1 : -1) * .58f;
            slab(&face, u, base + 3.746f, .153f, .48f, .88f, .026f, i ? WHITE_GLASS : 0xcc99cf);
            plate(&face, u, base + 3.913f, .193f, .47f, .062f, 0x985365);
        }
    }
}

void flueGlow(const Save *p, float y) {
    for (int j = 0; j < 3; j++) {
        int n = palaceFire(p, j);
        const Site *s = sites + LOFT_PIPE + j;
#if defined(__APPLE__)
        if (n) dfFXLight(s->x,y+2.04f+.13f*n,s->z-.21f,4.8f,WARM_PANE,.36f+.23f*n);
#endif
        for (int i = 0; i < 4; i++) {
            float x = s->x + (i % 2 ? .49f : -.49f), h = y + 1.867f + (i / 2) * 1.04f;
            Color light = i < n ? WARM_PANE : HOUSE_BLUE;
            box3(x, h - .423f, s->z - .034f, .354f, .846f, .05f, light);
            if (i < n)
                box3(x, h - .356f, s->z - .109f, .065f, .712f, .03f, WHITE_GLASS);
        }
    }
}

static void starFloor(float w, float d, float y, float sweep) {
    box3(0, y - .49f, 0, w, .461f, d, 0x484056);
    if (y == 0)
        flagstones(w, d, 2.1f, 0x715063, 307, 99, 99);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6;
        V dir = {sinf(a), 0, cosf(a)}, side = {dir.z, 0, -dir.x};
        V center = {0, y + .011f, 0};
        V line = add(center, dir, sweep * .28f);
        quad(add(center, dir, sweep * .09f), add(line, side, .248f),
             add(center, dir, sweep * (i % 2 ? .486f : 1)), add(line, side, -.248f),
             i % 2 ? INLAY : GILT_WIRE);
    }
    winterHoop((V){0, y + .026f, 0}, sweep * .511f, .113f, 36, 0, INLAY);
    winterHoop((V){0, y + .027f, 0}, sweep, .156f, 36, 0, INLAY);
    winterHoop((V){0, y + .028f, 0}, sweep + .435f, .12f, 36, 3, GILT_WIRE);
}

static void overhead(float y) {
    // Long triangular pendants above the speaker's seat.
    V hub = {0, y, 0};
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6;
        V u = {sinf(a), 0, cosf(a)};
        V high = add(hub, u, 5.21f);
        linkBeam(high, add(high, (V){0, -1, 0}, 2.37f), .038f, .045f, 4, INLAY);
        linkBeam(add(high, (V){0, -1, 0}, 2.36f), add(hub, (V){0, -1, 0}, .59f), .086f, .064f, 4,
                 HALL_IRON);
        float bottom = high.y - 3.7f + (i % 2 ? .56f : 0);
        taper(high.x, bottom, high.z, .054f, .281f, .828f, 5, i % 2 ? COLD_PANE : HONEYED);
        taper(high.x, bottom + .793f, high.z, .298f, .082f, .45f, 5, FIRE_IRON);
    }
    chandelier(0, y - 1.839f, 0, 1.507f, y - .03f, BRONZE_CAST, WARM_PANE);
}

static void toTheBell(int site) {
    const Site *s = sites + site;
    Face f = {s->x, s->z + (s->z < 0 ? -1.07f : 1.07f), 0, s->z < 0 ? 1 : -1};
    lancet(&f, 0, .03f, .085f, 1.521f, 3.03f, true, 0x100f21);
    archBand(&f, 0, 3.03f, .113f, 1.51f, .22f, true, INLAY);
    for (int i = -1; i <= 1; i += 2) {
        slab(&f, i * 1.53f, 0, .14f, .149f, 3, .24f, HALL_IRON);
        slab(&f, i * 1.53f, 2.787f, .14f, .263f, .246f, .226f, GILT_WIRE);
        slab(&f, i * 1.53f, 1.164f, .43f, .13f, .772f, .105f, WARM_PANE);
    }
}

void winterStair(int site, bool open) {
    const Site *s = sites + site;
    int sign = s->z > 0 ? 1 : -1;
    float y = open ? 0 : 1.828f;
    for (int i = 0; i < 5; i++)
        box3(s->x, y + i * .201f, s->z + sign * (i * .296f - .349f), 1.061f, .076f, .145f,
             i % 2 ? INLAY : GILT_WIRE);
    if (!open) {
        box3(s->x, 1.341f, s->z + sign * .594f, 1.43f, .18f, .191f, BURNT_EDGE);
        for (int i = -1; i <= 1; i++)
            box3(s->x + i * .775f, 1.342f, s->z + sign * .379f, .087f, .113f, .033f, HONEYED);
    }
}

static void railDesk(float x, bool red) {
    Color face = red ? VESKA_RED : BOTTLE_BLUE;
    // The foot of each bench is in the floor, inside its collision box.
    box3(x, 0, -.17f, 1.166f, .219f, .664f, HALL_IRON);
    box3(x, .208f, -.17f, 1.235f, .8f, .69f, face);
    box3(x, .998f, -.17f, 1.367f, .086f, .795f, BRONZE_CAST);
    box3(x, 1.081f, -.17f, 1.312f, .057f, .741f, HALL_DARK);
    box3(x, .472f, -.891f, 1.044f, .298f, .041f, INLAY);
    box3(x, .485f, -.942f, .984f, .248f, .022f, face);
    if (red) {
        for (int i = -1; i <= 1; i += 2) {
            taper(x + 1.126f * i, 1.07f, -.12f, .103f, .122f, .666f, 6, FIRE_IRON);
            ball((V){x + 1.126f * i, 1.746f, -.12f}, .178f, HONEYED);
        }
        linkBeam((V){x - 1.21f, 1.634f, -.12f}, (V){x + 1.21f, 1.634f, -.12f}, .132f, .132f, 6,
                 VESKA_RED);
        for (int i = -1; i <= 1; i += 2)
            linkBeam((V){x + i * .233f, .301f, -1}, (V){x - i * .233f, .673f, -1}, .051f, .051f, 4,
                     WHITE_GLASS);
    } else {
        for (int i = -1; i <= 1; i++) {
            float u = x + i * .78f;
            taper(u, 1.131f, -.136f, .312f, .153f, .428f, 8, GILT_WIRE);
            taper(u, 1.125f, -.136f, .351f, .348f, .057f, 8, INLAY);
            box3(u, .459f, -.982f, .093f, .154f, .026f, FROTH);
        }
    }
}

void palaceRoom(int area) {
    const Place *room = places + area;
    float w = room->width, d = room->depth;
    if (area == WINTER_COURT || area == WINTER_TABLE) {
        bool high = area == WINTER_TABLE;
        float floor = high ? -7.f : 0, glass = floor + 7;
        palaceWalls(area, w, d, glass + 7.12f);
        starFloor(w, d, floor, 5.14f);
        glassFloor(glass - .043f);
        speakingRing(glass);
        overhead(glass + 6.98f);
        for (int i = 0; i < 3; i++) {
            flue(i, floor);
            float x = sites[LOFT_PIPE + i].x, z = sites[LOFT_PIPE + i].z;
            linkBeam((V){0, floor + .012f, 0}, (V){x, floor + .012f, z}, .091f, .116f, 5,
                     BRONZE_CAST);
        }
        if (!high) {
            winterHoop((V){0, .031f, -6.6f}, 1.273f, .167f, 24, 0, HONEYED);
            winterHoop((V){0, .03f, -6.6f}, .908f, .121f, 24, 4, COLD_PANE);
            toTheBell(FLUE_OUT);
            toTheBell(CRADLE_OUT);
            toTheBell(COURT_RISE);
        } else
            toTheBell(RING_DESCENT);
        return;
    }
    palaceWalls(area, w, d, 9.43f);
    if (area == PLUMB_CELLAR) {
        starFloor(w, d, 0, 4.16f);
        toTheBell(BACK_CHAIN);
        // The first engineer's three scales share a single suspension.
        box3(0, 0, 5, 1.191f, .172f, .646f, HALL_IRON);
        box3(0, .166f, 5, 1.157f, .944f, .617f, BRONZE_CAST);
        box3(0, 6.328f, 6, .161f, .219f, 1.16f, HALL_IRON);
        linkBeam((V){0, 6.36f, 5.2f}, (V){0, 5.58f, 6.85f}, .1f, .111f, 4, INLAY);
        for (int s = -1; s <= 1; s += 2)
            box3(s * .993f, .137f, 4.375f, .079f, .847f, .046f, GILT_WIRE);
        box3(0, .963f, 5, 1.238f, .307f, .739f, HALL_IRON);
        for (int i = -1; i <= 1; i++) {
            float x = 1.874f * i;
            taper(x, 0, 7, .624f, .413f, 6.72f, 8, HALL_IRON);
            for (int j = 0; j < 6; j++)
                box3(x, 1.1f + j * .786f, 6.44f, .368f, .099f, .111f, INLAY);
            taper(i * .764f, 1.271f, 5, .27f, .204f, .066f, 8,
                  i < 0 ? FROTH
                  : i   ? DAWN_CROCUS
                        : WARM_PANE);
        }
        return;
    }
    starFloor(w, d, 0, 4.28f);
    int bottom = area == LOWER_GEAR ? LOWER_OUT : UPPER_OUT;
    toTheBell(bottom);
    toTheBell(bottom + 3);
    railDesk(-5.9f, false);
    railDesk(5.9f, true);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 5.87f;
        for (int j = -1; j <= 1; j++) {
            float u = x + j * 1.62f;
            taper(u, 0, 6, .611f, .448f, 9.11f, 8, HALL_DARK);
            for (int a = 0; a < 6; a++)
                taper(u, 1.53f * a + .45f, 6, .681f, .633f, .122f, 8, INLAY);
        }
        // Bolted to the two outside columns, with the bell ropes
        // passing between. The rail on the right supports the glove.
        box3(x, .38f, 4.61f, 2.756f, .732f, .867f, HALL_IRON);
        for (int s = -1; s <= 1; s += 2) {
            float u = x + s * 1.67f;
            box3(u, 0, 4.22f, .287f, .479f, .431f, BRONZE_CAST);
            box3(u, 1.16f, 3.817f, .149f, 1.955f, .191f, HALL_IRON);
            box3(u, 1.22f, 3.817f, .231f, .163f, .227f, INLAY);
            linkBeam((V){u, 2.201f, 3.83f}, (V){u - s * .65f, 2.993f, 3.83f},
                     .069f, .089f, 4, BRONZE_CAST);
        }
        box3(x, 1.106f, 4.61f, 2.836f, .071f, .901f, BRONZE_CAST);
        box3(x, 2.93f, 3.773f, 1.78f, .128f, .181f, INLAY);
    }
    chandelier(0, 6.6f, 1, 1.07f, 9.4f, BRONZE_CAST, area == UPPER_GEAR ? FROTH : HONEYED);
}
