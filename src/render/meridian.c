#include "dungeon.h"

// The black disc is seen from the court through a brass sighting ring.
// Three sets of hands below mark the night the Watch refused to sell.
static V rim(float a, float r, float z) {
    return (V){r * sinf(a), 10.9f + r * cosf(a), z};
}
static void eclipse(void) {
    float z = 17.5f;
    wheel((V){0, 10.9f, z}, 5.92f, .45f, 50, 0xa94538);
    wheel((V){0, 10.9f, z - .04f}, 5.44f, .62f, 50, 0xff762e);
    wheel((V){0, 10.9f, z - .11f}, 4.79f, .58f, 50, 0xffcf59);
    wheel((V){0, 10.9f, z - .13f}, 4.24f, .19f, 50, PEARL);
    for (int i = 0; i < 50; i++) {
        float a = 2 * PI * i / 50;
        tri(rim(a - .057f, 5.58f, z + .02f), rim(a, .38f * (i % 5) + 6.21f, z),
            rim(a + .057f, 5.58f, z + .02f), i % 5 ? 0xf27843 : SUNLIT);
        tri(rim(a, 0, z - .19f), rim(a, 4.12f, z - .17f), rim(a + 2 * PI / 50, 4.12f, z - .17f),
            i % 2 ? 0x16182f : 0x191931);
    }
    wheel((V){0, 10.9f, z - .25f}, 7.92f, .116f, 50, COPPER);
    wheel((V){0, 10.9f, z - .25f}, 8.1f, .031f, 50, SUNLIT);
    for (int i = -1; i <= 1; i += 2) {
        // Bronze star tables. Their plumb lines descend past the windows.
        for (int k = 0; k < 3; k++) {
            float x = i * (9.37f + 1.15f * k), h = 12.64f + sin(k * 1.32f) * 1.7f;
            box3(x, h - 3.7f, z, .36f, 8, .096f, 0x773050);
            box3(x, h - 4.11f, z - .148f, .032f, 10, .026f, SUNLIT);
            plaque(x, h - 3.7f, z - .4f, .35f, BRONZE);
            rune(k, (V){x, h - 3.7f, z - .42f}, .30f, true, PEARL);
            tri((V){x - .36f, h - 3.7f, z}, (V){x + .36f, h - 3.7f, z}, (V){x, h - 4.8f, z},
                0xd5744f);
        }
    }
}
static void survey(float r, int teeth, float thick, Color c) {
    float z = encounters[VESPER].z;
    dais(0, .031f, z, r, .077f, teeth, c);
    for (int i = 0; i < teeth; i++) {
        float a = 2 * PI * i / teeth, dx = sinf(a), dz = cosf(a);
        float start = r - .1f, end = r - (i % 5 ? .23f : .57f);
        quad((V){dx * start - dz * thick, .029f, z + dz * start + dx * thick},
             (V){dx * start + dz * thick, .029f, z + dz * start - dx * thick},
             (V){dx * end + dz * thick, .029f, z + dz * end - dx * thick},
             (V){dx * end - dz * thick, .029f, z + dz * end + dx * thick}, i % 5 ? BRONZE : SUNLIT);
    }
}
void meridianRoom(void) {
    skyDoor(DIAL_RETURN, false);
    skyDoor(WELL_GATE, true);
    skyDesk(WING_TRACT);
    eclipse();
    float z = encounters[VESPER].z;
    survey(11.58f, 80, .047f, COPPER);
    survey(5.12f, 40, .081f, 0xd88a57);
    dais(0, .032f, z, 2.4f, 2.4f, 28, 0x232441);
    dais(0, .044f, z, 2.04f, .14f, 30, COPPER);
    dais(0, .051f, z, 1.65f, .05f, 30, PEARL);
    for (int m = 0; m < 3; m++) {
        const Site *s = sites + MOON_SOCKET + m;
        float x = s->x, u = s->z;
        limb((V){0, -.049f, z}, (V){x, -.049f, u}, .078f, .122f, 5, 0xfa9b5d);
        dais(x, .089f, u, 1.96f, 1.96f, 20, 0x191c39);
        dais(x, .099f, u, 1.95f, .16f, 20, 0xb5825b);
        dais(x, .11f, u, 1.52f, .039f, 20, 0xe6b776);
    }
    skyStrip(MERIDIAN, 0, 15, STILL_LINE - .24f, STILL_LINE + .24f, .053f, BASALT);
    skyStrip(MERIDIAN, 0, 15, STILL_LINE - .113f, STILL_LINE + .113f, .064f, 0xffffdc);
    for (int i = -9; i <= 9; i++) {
        float x = 1.52f * i;
        tri((V){x - .18f, .076f, STILL_LINE - .19f}, (V){x + .18f, .076f, STILL_LINE - .19f},
            (V){x, .076f, STILL_LINE + .39f}, i % 2 ? 0xffbe62 : PEARL);
    }
    for (int j = -1; j <= 1; j += 2) {
        for (int k = 0; k < 6; k++) {
            float a = PI * .2f * k + .071f;
            V p = {j * 14.65f, 14 + 1.9f * cosf(a), -12 + 4.71f * k};
            limb(p, (V){p.x, 19.2f, p.z}, .043f, .058f, 4, BRONZE);
            taper(p.x, p.y - .85f, p.z, .001f, .47f, .85f, 6, 0x9ceae4);
            taper(p.x, p.y, p.z, .47f, 0, .65f, 6, PEARL);
            taper(p.x, p.y - .129f, p.z, .533f, .54f, .26f, 6, SUNLIT);
        }
        float u = j * 11.47f;
        for (int k = -1; k <= 1; k += 2) {
            // Inlaid feathers point into the ring and back to safety.
            float x = u + j * k * 1.86f;
            for (int i = -3; i <= 3; i++) {
                float t = 3.7f * i - .15f;
                tri((V){x, .023f, t}, (V){x - .44f * j, .023f, t - 1.5f},
                    (V){x + .43f * j, .023f, t - 1}, 0x787081);
            }
        }
    }
}

static void ray(float a, float width, bool fixed, bool fired, bool turned) {
    float dx = sinf(a), dz = cosf(a), z = encounters[VESPER].z;
    float r = fminf(14.84f / fmaxf(.001f, fabsf(dx)),
                    (dz > 0 ? 17.85f - z : z - STILL_LINE) / fmaxf(.001f, fabsf(dz)));
    Color light = turned ? MOONLIT : fired ? 0xfff4b2 : fixed ? 0xff6541 : 0xffaa44;
    for (int j = -1; j <= 1; j += 2) {
        float k = width * j, d = (width - .116f) * j;
        quad((V){dz * k, .184f, z - dx * k}, (V){dx * r + dz * k, .184f, z + dz * r - dx * k},
             (V){dx * r + dz * d, .184f, z + dz * r - dx * d}, (V){dz * d, .184f, z - dx * d},
             light);
    }
    for (float u = 1.3f; u < r - .13f; u += 1.44f) {
        V v = {dx * u, .174f, z + dz * u};
        tri((V){v.x - dz * .29f, .174f, v.z + dx * .29f},
            (V){v.x + dz * .29f, .174f, v.z - dx * .29f},
            (V){v.x + dx * .77f, .189f, v.z + dz * .77f}, fixed ? PEARL : light);
    }
    if (fired) {
        V u = {0, 2.46f, z}, v = {r * dx, 1.02f, z + r * dz};
        limb(u, v, .154f, .219f, 6, turned ? 0x46ffde : 0xff863d);
        limb((V){0, 2.61f, z}, (V){v.x, 1.28f, v.z}, .055f, .063f, 5, light);
    }
}
void vesperRoom(const Game *g) {
    const Enemy *e = g->enemy + VESPER;
    const Sunbird *v = &g->heron;
    int n = unbound(&g->p);
    float t = g->poseTime * DT;
    if (n < FREE_WINGS) {
        // The grille visibly retracts when all three clasps come away.
        for (int i = -2; i <= 2; i++)
            box3(i * .455f, 0, 17.46f, .065f, 3.31f, .072f, COPPER);
        for (int i = 0; i < 3; i++) {
            plaque((i - 1) * .81f, 1.67f, 17.28f, .39f, BASALT);
            rune(i, (V){(i - 1) * .81f, 1.67f, 17.261f}, .29f, true, i < n ? MOONLIT : 0xff8c58);
        }
    }
    for (int i = 0; i < 3; i++) {
        const Site *s = sites + MOON_SOCKET + i;
        float x = s->x, z = s->z;
        Color c = i < n ? MOONLIT : i == n ? PEARL : 0xa39db6;
        rune(i, (V){x, .126f, z}, 1.062f, false, c);
        if (i == n) {
            dais(x, .145f, z, 1.77f, .138f, 24, PEARL);
            dais(x, .176f, z, 1.44f + .2f * sinf(t * 4.4f), .057f, 22, 0xffb854);
            if (dist(x - g->p.x, z - g->p.z) > 2.32f) {
                V charm = {x, 1.58f + .16f * sinf(t * 3), z};
                plaque(x, charm.y, z, .59f, 0x40274c);
                wheel((V){x, charm.y, z - .062f}, .58f, .079f, 18, SUNLIT);
                rune(i, (V){x, charm.y, z - .087f}, .41f, true, PEARL);
                rune(i, (V){x, charm.y, z + .18f}, .41f, true, PEARL);
            }
        } else if (i < n)
            dais(x, .144f, z, 1.77f, .071f, 21, MOONLIT);
    }
    if (v->awake && (e->wind || v->ray) && e->move != TIDE_ATTACK) {
        int sides = e->move == FAN_ATTACK;
        for (int j = -sides; j <= sides; j++)
            ray((v->ray ? v->bearing : e->aim) + j * SUN_FAN, 1.02f, v->aimed, v->ray, v->answered);
    }
    if (e->move == TIDE_ATTACK) {
        if (e->wind) {
            float q = 1 - e->wind / (float)e->windLength;
            dais(e->x, .24f, e->z, 2.3f + q * 1.4f, .134f, 32, 0xff7856);
            dais(e->x, .34f, e->z, 2.14f + q * 1.4f, .056f, 32, PEARL);
        } else if (e->wave) {
            float r = meridianRadius(e);
            dais(e->x, .13f, e->z, r + .33f, .324f, 60, 0xff7557);
            dais(e->x, .33f, e->z, r + .24f, .157f, 60, PEARL);
            for (int i = 0; i < 18; i++) {
                float x = r * sinf(2 * PI * i / 18), z = e->z + r * cosf(2 * PI * i / 18);
                if (z > STILL_LINE && fabsf(x) < 15 && z < 18)
                    taper(x, .06f, z, .14f, 0, .47f, 4, 0xff9c43);
            }
        }
    }
    if (inView(e->x, e->z, 9.61f)) {
        vesperModel(g);
        stats.actors++;
    }
}
