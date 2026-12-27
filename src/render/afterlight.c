#include "dungeon.h"

// The center of every pressure ring is also used by physics and the map.
// A dotted edge becomes solid under a body and double under a shadow.
static void seals(const Game *g, int start, int end) {
    int ghost = shadowSeat(g), person = footSeal(g->p.area, g->p.x, g->p.z);
    float time = g->poseTime * DT;
    for (int n = start; n <= end; n++) {
        Point q = sealCenter(n);
        float y = .071f + surface(g->p.area, q.x, q.z);
        bool holding = n == ghost;
        Color light = holding ? MOONLIT : n == person ? PEARL : SUNLIT;
        if (n == CROWN_PAD && !(g->p.watch & ORDER_STAYED))
            light = 0xff9e5b;
        taper(q.x, y - .038f, q.z, 1.32f, 1.26f, .043f, 24, 0x2b2141);
        dais(q.x, y + .011f, q.z, 1.23f, .099f, 24, light);
        if (holding || n == person)
            dais(q.x, y + .018f, q.z, 1.028f, .046f, 24, light);
        for (int j = 0; j < 8; j++) {
            float a = j * PI / 4 + (holding ? time : .13f);
            float r = holding ? 1.16f : 1.31f;
            taper(q.x + r * cosf(a), y + .016f, q.z + r * sinf(a), .073f, 0,
                  holding ? .21f + .11f * sinf(time * 6 + j) : .061f, 4, light);
        }
        V v = {q.x, y + .017f, q.z};
        if (n == QUILL_PAD || n == WAX_PAD) {
            if (n == QUILL_PAD) {
                quad((V){q.x - .45f, v.y, -.54f}, (V){q.x - .07f, v.y, .38f},
                     (V){q.x + .47f, v.y, .69f}, (V){q.x + .39f, v.y, .025f}, PEARL);
                limb((V){q.x - .56f, v.y + .03f, -.73f}, (V){q.x + .21f, v.y + .03f, .37f}, .024f,
                     .05f, 4, COPPER);
            } else {
                rune(RUNE_SUN, v, .88f, false, 0xf06a3f);
                dais(q.x, v.y + .01f, 0, .423f, .118f, 12, PEARL);
            }
        } else if (n == GUEST_PAD) {
            for (int i = -1; i <= 1; i += 2) {
                float x = q.x + .347f * i;
                taper(x, v.y, .08f, .139f, .129f, .021f, 7, PEARL);
                taper(x, v.y, .36f, .18f, .169f, .021f, 7, PEARL);
            }
        } else {
            int kind = n == STAR_DIE ? RUNE_STAR : n == MOON_DIE ? RUNE_MOON : RUNE_SUN;
            rune(kind, v, .918f, false, light);
            if (n == SUN_DIE) {
                taper(q.x + .41f, v.y + .003f, q.z + .02f, .349f, .35f, .006f, 12, 0x2b2141);
                if (g->p.watch & MOULD_FREE)
                    dais(q.x + .41f, v.y + .023f, q.z + .02f, .321f, .09f, 12, MOONLIT);
            }
        }
    }
}
static void letterPress(const Game *g) {
    float tight = (g->p.watch & PRESS_OPEN) ? 1 : g->shade.press / (float)PRESS_TICKS;
    box3(0, 2.98f - .85f * tight, 3.53f, 1.37f, .29f, .39f, 0x805149);
    for (int k = 0; k < 5; k++) {
        float x = .53f * (k - 2);
        taper(x, 2.74f - .85f * tight, 3.5f, .188f, .124f, .28f, 9, BRONZE);
        taper(x, 2.67f - .85f * tight, 3.5f, .185f, .188f, .1f, 9, SUNLIT);
        // Royal Y with a turned tail, repeated in all five answers.
        box3(x, 1.28f, 3.36f, .245f, .06f, .36f, 0xe0b572);
        for (int j = -1; j <= 1; j += 2)
            limb((V){x + .16f * j, 1.36f, 3.57f}, (V){x, 1.36f, 3.36f}, .031f, .028f, 4, BASALT);
        limb((V){x, 1.36f, 3.36f}, (V){x, 1.36f, 3.17f}, .028f, .031f, 4, BASALT);
        limb((V){x, 1.36f, 3.17f}, (V){x + .085f, 1.36f, 3.22f}, .028f, .028f, 4, BASALT);
    }
    if (tight > .01f) {
        float z = 3.01f - .67f * tight;
        box3(0, 1.287f, z + .34f * tight, 1.42f, .036f, .344f * tight, 0xc9956a);
        for (int i = 0; i < 3; i++)
            box3(-.32f, 1.329f, z + tight * (.164f + i * .17f), .69f + .059f * i, .022f, .028f,
                 BRONZE);
        taper(.924f, 1.33f, z + .33f, .214f, .216f, .04f, 9, 0xab2d30);
        rune(RUNE_SUN, (V){.924f, 1.377f, z + .33f}, .172f, false, PEARL);
    }
}

static void tripHammer(const Game *g) {
    float t = DT * g->poseTime;
    for (int i = STAR_DIE; i <= SUN_DIE; i++) {
        Point at = sealCenter(i);
        float raised = 2.93f;
        if (i == g->shade.die && g->shade.blow > 0) {
            float height =
                g->shade.blow > 35 ? 1 - (48 - g->shade.blow) / 13.f : 1 - g->shade.blow / 35.f;
            raised = .27f + 2.66f * height;
        }
        Color c = shadowSeat(g) == i ? MOONLIT : 0xc67839;
        taper(at.x, raised + .31f, at.z, .14f, .135f, 5.49f - raised, 7, 0x59354a);
        taper(at.x, raised + .14f, at.z, .74f, .37f, .78f, 7, 0x354568);
        taper(at.x, raised, at.z, .74f, .75f, .16f, 7, c);
        for (int j = 0; j < 2; j++)
            taper(at.x, raised + .36f + j * .31f, at.z, .68f - j * .15f, .64f - j * .15f, .06f, 7,
                  c);
        limb((V){at.x, raised + .07f, at.z}, (V){at.x, raised - .031f, at.z}, .463f, .45f, 7,
             0x85504a);
    }
    for (int k = 0; k < 14; k++) {
        float u = t * (1.82f + .066f * k) + k * 4.419f;
        float h = (.95f + .24f * cosf(k * 2.1f)) * (1 + .23f * sinf(u));
        float x = .99f * cosf(k * 1.6f);
        tri((V){x - .146f, .84f, -3.89f}, (V){x + .146f, .84f, -3.89f},
            (V){x + .17f * sinf(u), .79f + h, -3.77f}, k % 2 ? 0xffbd50 : 0xffef93);
    }
    if (g->p.watch & MOULD_FREE) {
        for (int j = 0; j < 4; j++) {
            float angle = .43f + j * .46f;
            V a = {.38f * cosf(angle), 1.36f + .38f * sinf(angle), -3.42f};
            V b = {.38f * cosf(angle + .46f), 1.36f + .38f * sinf(angle + .46f), -3.42f};
            limb(a, b, .042f, .066f, 6, PEARL);
        }
    }
}
static void officialSeal(const Game *g) {
    const Afterlight *shadeState = &g->shade;
    float opened = (g->p.watch & ORDER_STAYED) ? clamp((210 - shadeState->ray) / 132.f, 0, 1) : 0;
    opened *= opened * (3 - 2 * opened);
    Color c = opened > .94f ? 0x8cf7e8 : SUNLIT;
    for (int j = 0; j < 5; j++) {
        float a = j * PI * .4f + .47f * opened;
        bool chip = j == 4;
        V q = {7.86f, 6.81f + .97f * cosf(a), .97f * sinf(a)};
        Color face = !chip || (g->p.watch & MOULD_FREE) ? c : 0xaf6051;
        limb(q, (V){7.64f, q.y, q.z}, .449f, .436f, 16, face);
        if (chip)
            limb((V){7.608f, q.y, q.z + .316f}, (V){7.51f, q.y, q.z + .316f}, .206f, .217f, 12,
                 0x182443);
    }
    // The doors cover the first turn of a spiral staircase. Success
    // exposes its brass nosings below the five windows.
    for (int j = 0; j < 8; j++) {
        float x = 7.86f + .079f * j;
        box3(x, 1.38f, .013f, .042f, .141f + j * .131f, 1.226f, 0x424968);
        box3(x, 1.496f + j * .131f, .013f, .055f, .041f, 1.226f, 0xe9b568);
    }
    if (opened > .65f) {
        // N and a crooked O, in a child's hand. The name is left blank.
        float h = 1.513f + .42f * clamp((opened - .65f) / .35f, 0, 1);
        box3(7.739f, h, 0, .049f, .656f, .767f, 0xffcd86);
        V corners[] = {{7.677f, h + .138f, .606f},
                       {7.677f, h + .572f, .567f},
                       {7.677f, h + .123f, .231f},
                       {7.677f, h + .514f, .186f}};
        for (int n = 0; n < 3; n++)
            limb(corners[n], corners[n + 1], .042f, .031f, 4, 0x712239);
        for (int n = 0; n < 8; n++) {
            float t = PI * .25f * n;
            V start = {7.676f, h + .327f + .229f * sinf(t), -.241f + .195f * cosf(t)};
            t += PI * .25f;
            V stop = {7.676f, h + .327f + .229f * sinf(t), -.241f + .195f * cosf(t)};
            limb(start, stop, .039f, .033f, 4, 0x712239);
        }
        limb((V){7.678f, h + .127f, -.545f}, (V){7.611f, h + .127f, -.545f}, .046f, .035f, 6,
             0x712239);
    }
    for (int j = -1; j <= 1; j += 2) {
        float z = (.82f + opened * 1.28f) * j;
        box3(7.777f, 1.38f, z, .128f, 3.44f, .82f, 0x4a2c4c);
        box3(7.64f, 1.49f, z, .033f, 3.19f, .684f, 0x953741);
        // Leave the dark joint visible between the two brass edges,
        // even with the Hall camera centered exactly on the closed doors.
        box3(7.56f, 1.38f, z - .73f * j, .066f, 3.44f, .05f, 0xffc34c);
        for (int k = 0; k < 3; k++)
            box3(7.56f, 1.75f + k * 1.26f, z, .07f, .12f, .83f, 0xc68c50);
        limb((V){7.51f, 2.63f, z - .48f * j}, (V){7.37f, 2.63f, z - .48f * j}, .23f, .19f, 7,
             0xffc34c);
        if (g->p.watch & SAW_DAIS) {
            for (int k = 0; k < 36; k++) {
                float x = 6.48f - k * .307f;
                float u = .73f + .23f * sinf(.232f * g->poseTime + k * .52f);
                V spot = {x, .072f + surface(GREAT_HALL, x, 0), 1.101f * j};
                float next = x - .194f;
                limb(spot, (V){next, .072f + surface(GREAT_HALL, next, 0), 1.101f * j}, .022f,
                     .048f, 4, shade(c, u));
            }
        }
    }
}
static void preservedStep(const Game *g) {
    const Afterlight *s = &g->shade;
    int area = g->p.area;
    if (s->set) {
        Point p = s->foot;
        float ground = surface(area, p.x, p.z);
        float apart = dist(g->p.x - p.x, g->p.z - p.z);
        // The reflection scatters before the press lands. A descending
        // hammer must never pass through a figure, even in the wrong die.
        bool struck = area == SHIELD_FORGE && shadowSeat(g) == s->die &&
                      (s->blow > 9 || (g->page == TALK && g->dialog == TRIP_HAMMER));
        if (!struck && apart > .68f && dist(eye.x - p.x, eye.z - p.z) > .64f) {
            imprint(g, (V){p.x, ground + .073f, p.z}, s->facing, -1, 0, 0, 0);
        }
        float ring = clamp(s->age / 21.f, 0, 1);
        dais(p.x, ground + .111f, p.z, ring * .584f, .046f, 16, MOONLIT);
        for (int i = 0; i < 14; i++) {
            float h = (g->poseTime + 23 * i) % 109 / 109.f;
            float a = i * 1.2f + h;
            float x = p.x + .52f * cosf(a), z = p.z + .52f * sinf(a);
            taper(x, ground + h * 2.03f, z, .028f, .005f, .063f, 4, MOONLIT);
        }
    }
    if (inSkyworks(area) || !s->set || s->age > IMPRINT_TICKS - 45)
        return;
    // The last person to use each device plays back in warm light.
    // The child came in by the public door. The smith crossed to the chipped die.
    Point a, b;
    int role;
    float face;
    switch (area) {
    case GREAT_HALL:
        a = (Point){-7.38f, -1.18f};
        b = (Point){-3.38f, -.91f};
        role = PIP;
        face = PI / 2;
        break;
    case SHIELD_FORGE:
        a = (Point){.28f, 3.98f};
        b = (Point){3.45f, 1.97f};
        role = SMITH;
        face = PI;
        break;
    case WATCH_MESS:
        a = (Point){5.82f, -.73f};
        b = (Point){3.37f, 1.2f};
        role = GUARD;
        face = 0;
        break;
    default:
        a = (Point){-6.26f, -1.52f};
        b = (Point){-1.79f, .88f};
        role = SAGE;
        face = .608f;
        break;
    }
    float d = dist(a.x - b.x, a.z - b.z), time = clamp((s->age - 9) / 60.f, 0, 8),
          u = clamp(time * 1.66f / d, 0, 1);
    float angle = atan2f(b.x - a.x, b.z - a.z), walk = clamp((1 - u) * 10, 0, 1),
          gesture = clamp((time - d / 1.66f) * 2.8f, 0, 1);
    V foot = {a.x + (b.x - a.x) * u, 0, a.z + (b.z - a.z) * u};
    foot.y = surface(area, foot.x, foot.z) + .064f;
    float emerge = clamp(fminf(s->age, IMPRINT_TICKS - 45 - s->age) * .055f, 0, 1);
    if (dist(eye.x - foot.x, eye.z - foot.z) < .68f ||
        dist(g->p.x - foot.x, g->p.z - foot.z) < .62f)
        return;
    int base = nv;
    imprint(g, foot, angle + remainderf(face - angle, 2 * PI) * (1 - walk), role, u * d * 4.289f,
            walk, gesture);
    if (emerge < 1)
        for (int i = base; i < nv; i++)
            verts[i].y = foot.y + (verts[i].y - foot.y) * emerge;
    dais(foot.x, foot.y + .017f, foot.z, .37f, .052f, 13, SUNLIT);
}
void glassRoom(const Game *g) {
    switch (g->p.area) {
    case GREAT_HALL:
        seals(g, GUEST_PAD, CROWN_PAD);
        officialSeal(g);
        break;
    case SCRIPTORIUM:
        seals(g, QUILL_PAD, WAX_PAD);
        letterPress(g);
        break;
    case SHIELD_FORGE:
        seals(g, STAR_DIE, SUN_DIE);
        tripHammer(g);
        break;
    }
    preservedStep(g);
}
bool glassView(const Game *g) {
    switch (g->dialog) {
    case STAMP_BLOCK:
        eye = (V){-.015f, 2.477f, 1.6f};
        yaw = 0;
        pitch = .807f;
        break;
    case SUN_DAIS:
        yaw = PI * .5f;
        if ((g->p.watch & ORDER_STAYED) && !g->shade.ray) {
            eye = (V){4.53f, 3.17f, 0};
            pitch = .433f;
        } else {
            eye = (V){-1.77f, 2.13f, 0};
            pitch = -.226f;
        }
        break;
    case WEST_MAT:
        eye = (V){-1.36f, 1.64f, -.5f};
        yaw = -1.34f;
        pitch = .49f;
        break;
    case TINY_BOOTS:
        eye = (V){3.07f, .61f, 1.21f};
        yaw = .405f;
        pitch = .395f;
        break;
    case LAST_BOWL:
        eye = (V){-2.45f, 2.49f, -.22f};
        yaw = -2.443f;
        pitch = .802f;
        break;
    case TRIP_HAMMER:
        if (g->p.watch & MOULD_FREE) {
            eye = (V){1.35f, 2.38f, -3.45f};
            yaw = .541f;
            pitch = .511f;
        } else {
            eye = (V){0, 5.57f, 4.74f};
            yaw = PI;
            pitch = 1.055f;
        }
        break;
    case WAX_PLATE:
    case PEN_PLATE:
        eye = (V){.15f, 4.11f, -4};
        yaw = 0;
        pitch = .836f;
        break;
    default:
        return false;
    }
    return true;
}
