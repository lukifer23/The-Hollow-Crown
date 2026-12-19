#include "dungeon.h"
#include "rig.h"
static V base;
static float viewSin, viewCos;
bool inView(float x, float z, float radius) {
    float u = x - eye.x, v = z - eye.z;
    float d = u * viewSin + v * viewCos;
    return d > -radius && fabsf(u * viewCos - v * viewSin) < .85f * d + radius * 1.65f + 1.45f;
}
static float sn, cs;
static void pivot(float x, float y, float z, float a) {
    base = (V){x, y, z};
    sn = sinf(a);
    cs = cosf(a);
}
static V at(float x, float y, float z) {
    return (V){base.x + x * cs + z * sn, base.y + y, base.z + z * cs - x * sn};
}
static void part(float x, float y, float z, float X, float Y, float Z, float r, float t, Color c) {
    limb(at(x, y, z), at(X, Y, Z), r, t, 6, c);
}
static void beast(float t, int kind, Color c) {
    bool bird = kind == 2;
    float h = kind == 1 ? 1.4 : .65;
    part(0, h, -.6, 0, h + .13, .52, .39, .5, c);
    part(0, h + .04, .34, 0, h + .45, .67, .36, .41, c);
    part(0, h + .28, .61, 0, h + .26, 1.08, .31, .18, shade(c, .7));
    part(0, h, -.55, .3 * sinf(t), h + .3, -1.43, .21, .02, c);
    for (int j = -1; j <= 1; j += 2) {
        part(j * .26, h + .6, .48, j * .4, h + 1, -.02, .16, .02, 0xffbd58);
        part(j * .215, h + .41, .83, j * .21, h + .43, .98, .09, .06, 0x7bfffb);
        for (int i = -1; i <= 1; i += 2)
            part(j * .27, h, i * .38, j * .36, bird ? .24 : .08, i * .46 + j * i * .21 * sinf(t),
                 .2, .12, c);
        if (bird) {
            V tip = at(j * 1.45, h + .57 + .62 * sinf(t), -.55);
            tri(at(j * .24, h + .28, .24), tip, at(j * .32, h, -.68), 0xffa34e);
            tri(at(j * .24, h + .28, .24), at(j * 1, h + .62 + .38 * sinf(t), .06), tip, 0xffda87);
        }
        if (kind == 1)
            part(j * .38, h + .28, .14, j * .95, h - .6, .67, .39, .32, 0x86564e);
    }
    if (kind == 1)
        part(0, h + .44, 0, 0, h + 1.32, 0, .7, .19, c);
}
static void diamond(float x, float y, float z, Color c) {
    taper(x, y, z, .01, .2, .31, 4, c);
    taper(x, y + .31, z, .2, 0, .31, 4, c);
}
static void rabbit(float x, float y, float z, float a, float bounce) {
    if (!inView(x, z, 1) || dist(eye.x - x, eye.z - z) > 30)
        return;
    contact(FIELD, x, z, .3f, .34f, 146);
    pivot(x, y + bounce, z, a);
    part(0, .22, -.21, 0, .24, .19, .22, .16, 0xffdfb1);
    part(0, .28, .18, 0, .4, .22, .14, .12, 0xffd3b1);
    for (int j = -1; j <= 1; j += 2) {
        part(.06 * j, .43, .2, .1 * j, .76, .14, .05, .03, 0xffdab0);
        part(.093 * j, .37, .28, .093 * j, .405, .28, .022, .018, 0x31253c);
    }
    stats.actors++;
}
static void lantern(float x, float y, float z, bool lit) {
    taper(x, y, z, .21, .16, 1.55, 6, 0x603e41);
    taper(x, y + 1.55, z, .43, .44, .68, 6, lit ? 0xffda59 : 0x4d536c);
    taper(x, y + 2.23, z, .63, 0, .64, 6, 0x9c3632);
    if (lit)
        taper(x, y + 1.62, z, .45, .44, .42, 6, 0xfffac0);
}
static void sparkle(V pos, float t, float r, Color col) {
    for (int j = 0; j < 10; j++) {
        float a = j * 2.4f + t * .7f, k = fmodf(j * .48f + t, 1.6f);
        float x = pos.x + r * sinf(a), z = pos.z + r * cosf(a);
        taper(x, pos.y + k, z, .06, 0, .17, 4, col);
    }
}
static void cradle(const Game *g) {
    bool birth = g->page == CHOICE;
    float t = g->poseTime * DT;
    if (!(g->p.flags & HATCH) && (!birth || g->hatching > 57)) {
        float bob = .045f * sinf(t * 2), x = birth ? .117f * sinf(g->hatching * .741f) : 0;
        taper(x, .889f + bob, 11, .457f, .689f, .61f, 10, 0x1e9b9b);
        taper(x, 1.499f + bob, 11, .689f, .644f, .324f, 10, 0x62e2db);
        taper(x, 1.823f + bob, 11, .644f, .363f, .51f, 10, 0xffdc96);
        taper(x, 2.333f + bob, 11, .363f, .111f, .134f, 10, 0xffefbe);
        for (int i = 0; i < 10; i++) {
            float a = .6283f * i;
            float u = x + .665f * sinf(a), v = 11 + .665f * cosf(a);
            taper(u, 1.323f + bob, v, .015, .107, .239, 5, PEARL);
            taper(u, 1.562f + bob, v, .107, 0, .237, 5, PEARL);
        }
        sparkle((V){x, 1, 11}, t, .855f, 0x89fff2);
        return;
    }
    float lift = birth ? clamp((57.f - g->hatching) / 28.f, 0, 1) : 1;
    for (int j = 0; j < 10; j++) {
        float u = j * PI / 5, r = .399f + lift * .613f;
        float h = .867f + (j % 3) * .034f;
        if (birth)
            h += sinf(lift * PI) * .702f;
        float x = r * sinf(u), z = 11 + r * cosf(u);
        limb((V){x, h, z}, (V){x * 1.24f, h + .204f + .117f * (j % 3), z + .17f * cosf(u)}, .244,
             .018, 5, j % 2 ? 0x75fcee : 0xffd884);
    }
    if (birth || g->p.flags & COMPANION) {
        float y = .846f + lift * .393f + .081f * sinf(t * 2.18f);
        float angle = PI - .191f + .183f * sinf(t * 1.413f);
        drake((V){0, y, 11}, angle, t, .632f + .257f * lift, 1,
              birth ? .7f + .3f * sinf(t * 6) : .12f);
        stats.actors++;
        if (birth && g->hatching > 24)
            sparkle((V){0, 1.22f, 11}, t, 1.25f, PEARL);
    }
}

void scene(Game *g) {
    Save p = g->p;
    int a = p.area;
    float t = g->tick * DT, gy = surface(a, p.x, p.z);
    day = a ? 1 : clamp(.62 + .68 * sinf(p.clock * 2 * PI / 51840 + .54), 0, 1);
    yaw = p.yaw;
    pitch = g->pitch;
    eye = (V){g->view.x, g->view.y, g->view.z};
    if (visiting(g)) {
        portraitPet(g);
        return;
    }
    if (g->page == TITLE) {
        eye = (V){2.4, 5.6, -23};
        yaw = -.085;
        pitch = .17;
    }
    float facing = g->face;
    if (g->page == CREATE) {
        eye = (V){1.14, 1.74, -29.7};
        yaw = 0;
        pitch = .25;
        facing = (g->showBack ? 0 : PI) - .44f;
    }
    if (g->page == DRESSING) {
        eye = (V){1.14, 1.74, -2.68};
        p.x = p.z = gy = 0;
        yaw = 0;
        pitch = .25;
        facing = (g->showBack ? 0 : PI) - .44f;
    }
    bool portrait = portraitCamera(g);
    if (g->page == CHOICE) {
        portrait = true;
        float progress = 1 - g->hatching / 90.f;
        eye = (V){.581f, 1.861f, 7.041f - progress * .298f};
        yaw = -.139f;
        pitch = .056f + progress * .068f;
    }
    if (g->page == WEAVING) {
        portrait = true;
        if (g->row == 0) {
            eye = (V){0, 2.54, -4.336};
            yaw = 0;
            pitch = .253;
        } else if (g->row == 1) {
            eye = (V){0, 1.69, 1.01};
            yaw = 0;
            pitch = .167;
        } else {
            eye = (V){2.57, 1.736, 2.55};
            yaw = 0;
            pitch = .541;
        }
    }
    if (g->page == ANGLING) {
        portrait = true;
        fishingScene(g);
    }
    viewSin = sinf(yaw);
    viewCos = cosf(yaw);
    if (!portrait && dist(eye.x - p.x, eye.z - p.z) > 1.15) {
        contact(a, p.x, p.z, .57f, .426f, 176 - g->y * 77);
        traveler(g, (V){p.x, gy + g->y, p.z}, facing);
    }
    stats.actors = !portrait && dist(eye.x - p.x, eye.z - p.z) > 1.15;
    for (int i = 0; i < SITES; i++) {
        Site b = sites[i];
        if (a != b.area || dist(b.x - p.x, b.z - p.z) > 44 || !inView(b.x, b.z, 2.2f))
            continue;
        float x = b.x, z = b.z, y = surface(a, x, z);
        if (g->page == WEAVING || g->page == DRESSING || i == LOOM ||
            (g->page == ANGLING && i == FISH))
            continue;
        if (i < TRACK) {
            float d = dist(x - eye.x, z - eye.z);
            if (d > 33 || d < .43f)
                continue;
            float facing = portrait && g->dialog == i ? yaw + PI + .18f : atan2f(p.x - x, p.z - z);
            contact(a, x, z, .54f, .43f, 167);
            villager(g, i, (V){x, y, z}, facing, d);
            stats.actors++;
            if (!portrait && g->opt.guide && goal(g)->site == i)
                diamond(x, y + 2.4 + .14 * sinf(t * 3), z, 0xffce38);
        } else if (i == CHEST) {
            if (!(p.flags & FOUND)) {
                box3(x, y, z, .72, .77, .44, 0x893c20);
                box3(x, y + .48, z, .76, .15, .48, 0xffba48);
            }
        } else if (i >= HERB1 && i <= HERB4) {
            if (!(p.picked & (1 << (i - HERB1)))) {
                taper(x, y, z, .24, 0, .84, 5, 0x20645a);
                diamond(x, y + .39, z, b.color);
            }
        } else if (i >= SUN && i <= STAR) {
            taper(x, 0, z, .78, .55, 1.1, 7, 0x55476a);
            taper(x, .994, z, .665, .644, .148, 7, BRONZE);
        } else if (i == VALVE || i == LENS || (i >= MIRROR_A && i <= MIRROR_E) || i == WELL ||
                   i == TALLY || i == MEMORY) {
            if (i == TALLY || i == MEMORY)
                diamond(x, y + 1.48f, z, b.color);
        } else if (sourceAt(i)) {
            const Forage *f = sourceAt(i);
            if (f->item == COMB) {
                taper(x, y, z, .22, .26, .51, 6, 0x734734);
                for (int j = 0; j < 4; j++) {
                    float r = .32f + .06f * sinf(j * 1.63f);
                    taper(x, y + .51f + .154f * j, z, r, r * .93f, .145f, 7,
                          j % 2 ? 0xe29639 : 0xffb94f);
                }
                taper(x, y + 1.12f, z, .42, 0, .317f, 7, 0x794729);
                if (!(p.harvest & f->bit)) {
                    sparkle((V){x, y + .68f, z}, t, .64f, 0xffbd50);
                    diamond(x, y + 1.39f + .089f * sinf(t * 3), z, 0xffea92);
                }
            } else {
                taper(x, y - .11, z, .63, .36, .42, 7, 0x5f5769);
                if (!(p.harvest & f->bit))
                    for (int k = -1; k <= 1; k++)
                        limb((V){x, y + .02f, z},
                             (V){x + .391f * k, y + 1.32f - .383f * fabsf((float)k), z + .114f * k},
                             .228f, .016f, 5, k ? 0x3085b6 : 0x68faf6);
            }
        } else if (i == LANTERN) {
            lantern(x, y, z, p.flags & BEACON);
            if (p.flags & BEACON)
                sparkle((V){x, y + 1.5, z}, t, .6, 0xffea7e);
        } else if (i == BURROW) {
            if (!(p.flags & REED))
                hare((V){x, y + .025f, z}, PI, t, 1, 0, 0);
        } else if (i == GARDEN) {
            box3(x, y, z, 1, .13, 1, 0x774439);
            if (p.crop)
                for (int j = -1; j <= 1; j++)
                    taper(x + j * .6, y + .12, z, .2, 0, p.crop == 3601 ? 1 : .42, 5, 0x96e943);
        } else if (i != NEST && i != HEARTH && i != BED && i != STORE)
            diamond(x, y + .55 + .17 * sinf(t * 3), z, b.color);
    }
    if (a < 2) {
        Enemy e = g->enemy[a];
        if (e.hp > 0 && dist(p.x - e.x, p.z - e.z) < 42) {
            float y = surface(a, e.x, e.z);
            contact(a, e.x, e.z, a ? 1.16f : .85f, 1, 180);
            pivot(e.x, y, e.z, atan2f(p.x - e.x, p.z - e.z));
            beast(t * 8, a, e.flash ? 0xffffff : e.wind ? 0xff542d : a ? 0xe09c32 : 0x64607c);
            stats.actors++;
            if (e.flash)
                sparkle(base, t, .72, 0xffbe55);
            if (e.wind && e.pulse) {
                float r = 6.5f * (1 - e.wind / 72.f);
                for (int j = 0; j < 28; j++)
                    taper(e.x + r * sinf(j * PI / 14), .10, e.z + r * cosf(j * PI / 14), .13, 0,
                          .29, 4, 0xffc25e);
            }
            if (e.wind)
                for (int j = 0; j < 20; j++) {
                    float r = e.pulse ? 6.5 : a ? 3.6 : 2.5;
                    float x = e.x + r * sinf(j * PI / 10), z = e.z + r * cosf(j * PI / 10);
                    taper(x, surface(a, x, z) + .08, z, .15, 0, .26, 4, 0xff391b);
                }
        }
    }
    if (g->beam)
        limb((V){g->fromX, gy + 1.2, g->fromZ},
             (V){g->boltX, surface(a, g->boltX, g->boltZ) + 1, g->boltZ}, .08, .045, 5,
             g->attackId == BOW ? 0xffda72 : 0x74ffff);
    if (a == HOME || a == INN)
        furnishings(g);
    if (places[a].underground)
        devices(g);
    if (a == VAULT)
        cradle(g);
    if (!portrait && g->page > TITLE)
        partyMembers(g);
    if (!a) {
        if (p.flags & BEACON) {
            sparkle((V){-3, 2.6, 1}, t, 1.3, 0xffdf66);
            lantern(-1.4, 0, 0, true);
        }
        if (p.flags & PAID)
            for (int j = -5; j <= 5; j++)
                tri((V){j, 4, -3}, (V){j + .81, 4, -3}, (V){j + .4, 3.28, -3},
                    j % 2 ? 0xec6850 : 0xffcc54);
        for (int i = 0; i < 6; i++) {
            float x = i * 2 - 7 + 1.35 * sinf(t * 1.6 + i), z = i % 2 ? 13 : -19,
                  y = surface(0, x, z) + fabsf(sinf(t * 4 + i)) * .22;
            rabbit(x, y, z, cosf(t * 1.6 + i) > 0 ? PI / 2 : -PI / 2, 0);
        }
        for (int i = 0; i < nhouses; i++) {
            House b = houses[i];
            if (dist(b.x - p.x, b.z - p.z) > 38 || !inView(b.x, b.z, 5))
                continue;
            for (int j = 0; j < 4; j++) {
                float k = fmodf(t + i + j, 4);
                taper(b.x + b.w * .63 + k * .38, ground(b.x, b.z) + b.h + 4 + k, b.z + .6,
                      .26 + .09 * k, .32 + .08 * k, .68, 5, 0xdacdc1);
            }
        }
    }
}
