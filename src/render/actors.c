#include "render.h"
const Color coats[3] = {0xb72e36, 0x167c81, 0x78428b};
static V base;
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
static void person(Color coat, int id, float stride, float swing, int equip) {
    Color boot = 0x382635,
          hair = id == KEEPER ? 0xd6d1b7
                 : id == PIP  ? 0xa84920
                              : 0x532836,
          skin = id % 3 == 1 ? 0xb6704e : 0xffc182;
    for (int j = -1; j <= 1; j += 2) {
        float k = j * stride;
        part(j * .14, .79, 0, j * .16, .4, k * .21, .14, .107, 0x34304a);
        part(j * .16, .44, k * .21, j * .17, .1 + fabsf(k) * .11, k * .36, .12, .083, boot);
        part(j * .17, .12 + fabsf(k) * .11, k * .36 - .07, j * .17, .1 + fabsf(k) * .11,
             k * .36 + .16, .116, .09, boot);
        float u = j * (.38f + (j > 0 ? swing * .45f : 0)), v = .85f + (j > 0 ? swing * .56f : 0),
              w = .15f - k * .27f + (j > 0 ? swing * .52f : 0);
        part(j * .25, 1.24, 0, u, 1.01, w * .48, .15, .12, coat);
        part(u, 1.06, w * .48, u, v, w, .112, .09, boot);
        part(u, v + .05, w, u, v - .08, w, .1, .075, skin);
        if (j > 0 && equip) {
            if (equip == SWORD) {
                part(u, v, w, u + .5, v - .49 + swing * .97, w + 1.02, .085, 0, 0xe2f9ff);
                part(u - .15, v, w + .09, u + .19, v, w + .06, .05, .05, 0xfbbb4b);
            }
            if (equip == STAFF) {
                part(u, v - .79, w, u, v + 1, w, .048, .048, boot);
                part(u, v + .97, w, u, v + 1.27, w, .155, 0, 0x82ffff);
            }
            if (equip == BOW)
                for (int k = -1; k <= 1; k += 2)
                    part(u, v, w, u, v + .74 * k, w - .29, .06, .02, 0xc77b36);
        }
    }
    part(0, .59, 0, 0, 1.27, 0, .36, .27, coat);
    part(0, .83, 0, 0, .94, 0, .35, .33, boot);
    part(0, 1.22, 0, 0, 1.38, 0, .36, .26, 0xffb431);
    part(0, 1.35, 0, 0, 1.75, 0, .22, .305, skin);
    part(0, 1.67, -.02, 0, 1.91, -.04, .33, .21, hair);
    part(0, 1.73, -.13, 0, 1.44, -.18, .29, .22, hair);
    for (int j = -1; j <= 1; j += 2)
        part(.1 * j, 1.55, .23, .1 * j, 1.62, .24, .034, .026, boot);
    if (id == KEEPER)
        part(0, 1.49, .15, 0, 1.12, .29, .2, 0, hair);
    if (id >= 0 && id % 2 == 0) {
        part(0, 1.78, 0, 0, 1.85, 0, .42, .32, coat);
        part(0, 1.85, 0, 0, 2.2, -.14, .31, .02, coat);
    }
    if (id < 0) {
        float hem = -.47f - .12f * fabsf(stride);
        quad(at(-.26, 1.32, -.2), at(.26, 1.32, -.2), at(.39, .54, hem), at(-.39, .54, hem), coat);
        tri(at(0, 1.18, -.29), at(-.098, .94, (hem - .2) * .5 - .04),
            at(.098, .94, (hem - .2) * .5 - .04), 0xffda6a);
        part(0, 1.27, -.12, 0, 1.6, -.23, .33, .23, shade(coat, .8));
        part(0, 1.82, -.12, 0, 2.22, -.29, .12, .045, hair);
    }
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
void scene(Game *g) {
    Save p = g->p;
    int a = p.area;
    float t = g->tick * DT, gy = surface(a, p.x, p.z);
    day = a ? 1 : clamp(.62 + .68 * sinf(p.clock * 2 * PI / 51840 + .54), 0, 1);
    yaw = p.yaw;
    pitch = g->pitch;
    eye = (V){g->view.x, g->view.y, g->view.z};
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
        facing = PI - .44f;
    }
    if (dist(eye.x - p.x, eye.z - p.z) > 1.15) {
        taper(p.x, gy + .03, p.z, .51, .51, .01, 9, 0x745c50);
        pivot(p.x, gy + g->y + (g->dodge ? -.24 : 0), p.z, facing);
        person(coats[p.coat], -1, g->moving ? sinf(g->walk) : 0,
               g->attack ? sinf(PI * g->attack / 16) : 0, g->attack ? g->attackId : p.weapon);
        if (g->shield) {
            part(-.29, .99, .38, -.29, .99, .52, .46, .44, 0xe9b953);
            part(-.29, .99, .52, -.29, .99, .59, .38, .34, 0x31556a);
            part(-.29, .99, .59, -.29, .99, .69, .145, .08, 0xe9b953);
        }
    }
    stats.actors = 1;
    for (int i = 0; i < SITES; i++) {
        Site b = sites[i];
        if (a != b.area || dist(b.x - p.x, b.z - p.z) > 44)
            continue;
        float x = b.x, z = b.z, y = surface(a, x, z);
        if (i < TRACK) {
            pivot(x, y, z, atan2f(p.x - x, p.z - z));
            person(b.color, i, .035f * sinf(t + i), 0, 0);
            stats.actors++;
            if (g->opt.guide && goal(g)->site == i)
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
            bool on = p.puzzle > (i == SUN ? 2 : i == STAR ? 1 : 0);
            taper(x, 0, z, .78, .55, 1.1, 7, 0x55476a);
            diamond(x, 1.2 + .16 * sinf(t * 3), z, on ? 0x89ff94 : b.color);
            if (on)
                taper(x, 1, z, .11, 0, 1.5, 5, 0x54dfbd);
        } else if (i == LANTERN) {
            lantern(x, y, z, p.flags & BEACON);
            if (p.flags & BEACON)
                sparkle((V){x, y + 1.5, z}, t, .6, 0xffea7e);
        } else if (i == BURROW) {
            if (!(p.flags & REED))
                rabbit(x, y, z, PI, .05 * fabsf(sinf(t * 4)));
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
    if (a == HOME) {
        bool fest = p.flags & DECOR;
        for (int j = -1; j <= 1; j += 2) {
            for (int k = 0; k < 4; k++) {
                float u = 1.4f + k * .84;
                if (fest)
                    lantern(j * u, 0, 4.35, true);
                else {
                    taper(j * u, 0, 4.35, .22, .34, .69, 6, 0xc26d41);
                    taper(j * u, .69, 4.35, .44, .13, .67, 6, 0x88b148);
                    diamond(j * u, 1.19, 4.35, 0xff9a91);
                }
            }
            box3(j * 2.4, 2.9, 4.87, 1.1, 1.36, .07, fest ? 0xa13741 : 0x376674);
            diamond(j * 2.4, 3.28, 4.7, 0xffce5a);
        }
        if (fest)
            sparkle((V){0, 1.4, 4}, t, 2, 0xffce52);
    }
    if (a == VAULT) {
        if (!(p.flags & HATCH)) {
            float bob = .045f * sinf(t * 2);
            taper(0, .8f + bob, 11, .57f, .72f, .8f, 9, 0x75fcee);
            taper(0, 1.6f + bob, 11, .72f, .21f, .74f, 9, 0xffe6a3);
            sparkle((V){0, 1, 11}, t, .87, 0x89fff2);
        } else {
            for (int j = 0; j < 8; j++) {
                float u = j * PI / 4;
                taper(.64f * sinf(u), .8, 11 + .64f * cosf(u), .22, 0, .22f + .16f * (j % 2), 5,
                      0x75fcee);
            }
            pivot(1.32f, 1.f + .16f * sinf(t * 3), 11.25f, PI + .25f * sinf(1.8f * t));
            beast(t * 5, 2, 0x259ca8);
            stats.actors++;
        }
    }
    if (!a) {
        if (p.flags & REED) {
            float x = p.x + cosf(g->face) * 1.05, z = p.z - sinf(g->face) * 1.05;
            if (!solid(FIELD, x, z, .15))
                rabbit(x, surface(0, x, z), z, g->face, .17 * fabsf(sinf(g->walk)));
        }
        if (p.flags & BEACON) {
            sparkle((V){-3, 2.6, 1}, t, 1.3, 0xffdf66);
            lantern(-1.4, 0, 0, true);
        }
        if (p.flags & HATCH) {
            bool pet = p.flags & COMPANION;
            pivot(pet ? p.x - 1.68 : -3, (pet ? gy + 1.55 : 6) + .3 * sinf(t * 3),
                  pet ? p.z + 1 : -1, pet ? g->face : PI);
            beast(t * 5, 2, 0x259ca8);
            stats.actors++;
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
            if (dist(b.x - p.x, b.z - p.z) > 38)
                continue;
            for (int j = 0; j < 4; j++) {
                float k = fmodf(t + i + j, 4);
                taper(b.x + b.w * .63 + k * .38, ground(b.x, b.z) + b.h + 4 + k, b.z + .6,
                      .26 + .09 * k, .32 + .08 * k, .68, 5, 0xdacdc1);
            }
        }
    }
}
