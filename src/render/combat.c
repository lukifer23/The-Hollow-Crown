#include "interface.h"
#include "rig.h"
static V at(int area, const Enemy *e, float a, float r, float h) {
    float x = e->x + sinf(a) * r, z = e->z + cosf(a) * r;
    return (V){x, surface(area, x, z) + h, z};
}
static void dangerArc(int area, const Enemy *e, float radius, float span, Color c, float y) {
    int n = span > 2 ? 40 : 20;
    for (int i = 0; i < n; i++) {
        float a = e->aim + span * (2.f * i / n - 1), b = a + 1.84f * span / n;
        V u = at(area, e, a, radius, y), v = at(area, e, b, radius, y);
        if (!clear(area, e->x, e->z, u.x, u.z))
            continue;
        quad(u, v, at(area, e, b, radius - .13f, y), at(area, e, a, radius - .13f, y), c);
        if (span > 2 && y > .1f) {
            V w = u;
            w.y += .293f;
            tri(v, u, w, c);
        }
    }
}
static void warning(int area, const Enemy *e, int kind) {
    if (e->wave)
        dangerArc(area, e, (26 - e->wave) * .25f + .13f, PI, 0xffcc59, .118f);
    if (!e->wind)
        return;
    float near = species[kind].radius, r = species[kind].reach;
    Color c = e->wind < 13 ? 0xff4c27 : e->toy ? 0xff623f : 0xff9154;
    if (e->pulse) {
        dangerArc(area, e, 6.5f, PI, c, .073f);
        dangerArc(area, e, .68f + clamp(e->wind / 72.f, 0, 1) * 5.72f, PI, 0xffda99, .066f);
        return;
    }
    if (e->move == CLOCK_RUSH) {
        V side = {cosf(e->aim) * (near + .659f), 0, -sinf(e->aim) * (near + .659f)};
        for (int i = 1; i <= 17; i++) {
            float z = (i - 1) * RUSH_STEP * 2;
            V u = at(area, e, e->aim, z, .085f),
              v = at(area, e, e->aim, z + RUSH_STEP * 1.84f, .085f);
            if (solid(area, v.x, v.z, near))
                break;
            for (int s = -1; s <= 1; s += 2)
                quad(addV(u, scaleV(side, s)), addV(v, scaleV(side, s)),
                     addV(v, scaleV(side, .91f * s)), addV(u, scaleV(side, .91f * s)), c);
            if (i % 3 == 2) {
                tri(addV(u, scaleV(side, .375f)), v, addV(u, scaleV(side, -.375f)), 0xffbd67);
            }
        }
        return;
    }
    if (kind == LANTERN_MOTH || e->move == CLOCK_VOLLEY) {
        int fan = kind == CROWN_ROOK ? 1 : 0;
        for (int j = -fan; j <= fan; j++) {
            V start = at(area, e, e->aim, 0, .089f);
            for (int i = 1; i <= 28; i++) {
                V end =
                    at(area, e, e->aim + j * FAN_ANGLE, (e->toy ? 22.f : r + 1.5f) * i / 28, .089f);
                if (!missileLine(area, start.x, start.z, end.x, end.z))
                    break;
                if (i % 3)
                    limb(start, end, .087f, .087f, 4, c);
                start = end;
            }
        }
        return;
    }
    float width = 1.307f;
    dangerArc(area, e, r, width, c, .069f);
    for (int j = -1; j <= 1; j += 2) {
        float a = e->aim + width * j;
        int n = 7;
        for (int k = 0; k < n; k++) {
            float d = near + (r - near) * k / n;
            V v = at(area, e, a, near + (r - near) * (k + .88f) / n, .079f);
            if (!clear(area, e->x, e->z, v.x, v.z))
                break;
            limb(at(area, e, a, d, .079f), v, .045, .039, 3, c);
        }
    }
}
void projectile(float base, const Missile *b) {
    float x = b->x, z = b->z;
    float h = base + 1.23f + b->rise;
    V tip = {x, h, z};
    if (b->weapon == BOW) {
        V end = {x - .914f * b->dx, h, z - .914f * b->dz};
        if (b->amber) {
            V glow = {x - b->dx * 1.68f, h, z - b->dz * 1.68f};
            limb(glow, tip, .002f, .087f, 5, 0xffba37);
            limb(glow, end, .01f, .052f, 4, 0xffffea);
        }
        limb(end, tip, .034, .034, 4, 0xffde83);
        limb(tip, (V){x + .259f * b->dx, h, z + .259f * b->dz}, .097, .011, 4, 0xfff5d5);
        limb(end, (V){x - .664f * b->dx, h, z - .664f * b->dz}, .111, .035, 4, 0xf16f45);
    } else {
        Color glow = b->owner >= 0 ? 0xff795e : b->reflected ? 0xffdd48 : 0x75fffa;
        V tail = {x - .981f * b->dx, h, z - .981f * b->dz};
        limb(tail, tip, .012, .171, 6, glow);
        taper(x, h - .241, z, .004, .211, .231, 7, glow);
        taper(x, h - .01, z, .211, .003, .231, 7, 0xffffff);
        for (int j = 0; j < 6; j++) {
            float a = b->left * 2 + j * PI / 3;
            taper(x - .27f * b->dx + .313f * b->dz * sinf(a), h + .311 * cosf(a),
                  z - .27f * b->dz - .313f * b->dx * sinf(a), .05, 0, .104, 4, glow);
        }
    }
}
static void burst(int area, const Impact *p) {
    float t = 1 - p->life / 21.f;
    for (int i = 0; i < p->strength * 7 + 3; i++) {
        float a = i * 2.4f;
        float x = cosf(a), z = sinf(a);
        float d = (.14f + .48f * t + .307f * p->strength * t) * (1 + (i % 4) * .241f);
        float y = surface(area, p->x, p->z) + p->height + (i % 6) * .388f * t - 1.446f * t * t;
        V tip = {p->x + x * d, y, p->z + z * d};
        limb((V){tip.x - x * .314f, y - .103f, tip.z - z * .314f}, tip, .066f * (1 - t), 0, 4,
             p->color);
    }
}
void foes(Game *g) {
    int a = g->p.area;
    if (g->page <= CREATE)
        return;
    for (int i = 0; i < ENCOUNTERS; i++) {
        const Encounter *def = &encounters[i];
        const Enemy *e = &g->enemy[i];
        if (def->area != a || e->hp <= 0 || dist(g->p.x - e->x, g->p.z - e->z) > 32)
            continue;
        bool guard = def->kind == WARDEN;
        if (e->wind || e->wave)
            warning(a, e, def->kind);
        if (!inView(e->x, e->z, 2.44f))
            continue;
        float y = surface(a, e->x, e->z);
        contact(a, e->x, e->z, guard ? 1.432f : .827f, 1, 180);
        opponent(e, def->kind, (V){e->x, y, e->z}, g->poseTime * DT);
        stats.actors++;
    }
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].left > 0) {
            const Missile *b = g->fight.shots + i;
            projectile(surface(a, b->x, b->z), b);
        }
    for (int i = 0; i < IMPACTS; i++)
        if (g->fight.sparks[i].life > 0)
            burst(a, g->fight.sparks + i);
}
static void pip(int x, int y, Color color) {
    rect(x - 5, y - 4, 11, 9, INK, 203);
    rect(x - 2, y - 2, 5, 5, color, 255);
}

void reticle(const Game *g, int weaponId) {
    if (g->wild.progress || g->p.riding)
        return;
    if (!g->opt.firstPerson) {
        if (!g->opt.assist && (weaponId == BOW || weaponId == STAFF))
            pip(320, 240, CREAM);
        return;
    }
    int n = assistedTarget(g, weaponId);
    int id = n >= 0 ? n : g->fight.focus;
    if (!hostile(g, id)) {
        pip(320, 240, CREAM);
        return;
    }
    const Enemy *e = &g->enemy[id];
    float dx = e->x - eye.x, dz = e->z - eye.z;
    float d = dx * sinf(yaw) + dz * cosf(yaw), across = dx * cosf(yaw) - dz * sinf(yaw);
    float h = surface(g->p.area, e->x, e->z) + targetHeight(encounters[id].kind) - eye.y;
    float z = d * cosf(pitch) - h * sinf(pitch), up = h * cosf(pitch) + d * sinf(pitch);
    float k = 435.2f * lensScale / fmaxf(.28f, z);
    int x = 320 + (int)(k * across), y = 240 - (int)(k * up);
    if (z < .28f || x < 20 || x > 620 || y < 115 || y > 393) {
        // A visible warning when the opponent winds up beyond the lens.
        if (e->wind || e->wave) {
            if (z < .28f || x < 20 || x > 620) {
                x = across < 0 ? 22 : 618;
                y = 240;
            } else {
                x = clamp(x, 40, 600);
                y = clamp(y, 123, 390);
            }
            icon(x - 17, y - 17, 34, I_SHIELD, RUST);
        }
        pip(320, 240, CREAM);
        return;
    }
    if (n < 0) {
        pip(320, 240, CREAM);
        return;
    }
    // Leave the center clear at low resolutions. Gold brackets indicate
    // a target close enough to turn toward but just out of reach.
    bool near = dist(dx, dz) <= weapon(weaponId)->reach;
    int offset = near ? 9 : 15;
    for (int i = -1; i <= 1; i += 2) {
        int left = x + i * offset;
        rect(left - 2, y - 8, 5, 17, INK, 192);
        rect(left - 1, y - 6, 3, 13, near ? TEAL : GOLD, 255);
    }
}

void danger(const Game *g) {
    int id = g->fight.focus;
    if (!hostile(g, id))
        return;
    const Encounter *def = encounters + id;
    const Enemy *e = g->enemy + id;
    const char *message = e->stun                                          ? "Stunned!"
                          : e->pulse && (e->wave || e->wind)               ? "Jump the wave!"
                          : e->drive || (e->wind && e->move == CLOCK_RUSH) ? "Dodge the rush!"
                          : e->wind && e->move == CLOCK_VOLLEY             ? "Block or move!"
                          : e->wind
                              ? (def->kind == LANTERN_MOTH ? "Move sideways!" : "Dodge or guard!")
                              : def->name;
    int top = combatBanner(g) || g->parade.active ? 12 : 57;
    rect(211, top, 218, 46, INK, 222);
    label(-320, top + 2, 0, e->wind ? GOLD : CREAM, "%s", message);
    if (id == CAPTAIN) {
        int marks = g->bout.running ? g->bout.marks : g->p.badges;
        for (int j = 0; j < 4; j++) {
            int bit = 1 << j;
            rect(222 + j * 50, top + 32, 46, 6,
                 (marks & bit)            ? TEAL
                 : bit == nextExercise(g) ? GOLD
                                          : 0x435168,
                 255);
        }
        if (g->bout.running) {
            int y = g->target >= 0 && g->notice ? 308 : 339;
            rect(428, y, 194, 36, INK, 233);
            label(-525, y + 6, 0, GOLD, "Time   %.2f s", g->bout.ticks * DT);
        }
        if (g->opt.guide && !g->notice && g->target < 0 && g->p.tracked == Q_FEN) {
            int mark = nextExercise(g);
            const char *tip = mark == CUT_MARK     ? "Step close and hold X for three swings"
                              : mark == GUARD_MARK ? g->bout.running
                                                         ? "Tap L1 just before the hit, then X"
                                                         : "Hold L1 to block or tap B to dodge"
                              : mark == AIM_MARK   ? "Step outside the gold ring and fire R2"
                              : mark == SPARK_MARK ? "Aim at the Captain and cast with R1"
                                                   : "Hourglass west   /   Tin Parade east";
            rect(85, 426, 470, 38, INK, 218);
            label(-320, 433, 0, CREAM, "%s", tip);
        }
    } else {
        rect(222, top + 32, 196, 6, 0x523048, 255);
        rect(222, top + 32, 196 * e->hp / def->hp, 6, e->stun ? TEAL : 0xe96452, 255);
    }
    const Fight *f = &g->fight;
    if (f->impactTime && f->lastTarget == id) {
        const char *name = f->reflected ? "Mirror"
                           : f->farShot ? "Amber Eye"
                                        : forms[f->lastForm].name;
        int rise = (33 - f->impactTime) / 6 - (g->parade.active ? 51 : 0);
        rect(438, top + 6 - rise, 184, 34, INK, 218);
        label(-530, top + 11 - rise, 0, TEAL, "%s    %d", name, f->amount);
    }
    if (e->wind) {
        int n = e->windLength
                    ? e->windLength
                    : (e->pulse ? 72 : species[def->kind].windup) + (g->opt.mode == 0 ? 12 : 0);
        rect(211, top + 45, 218 * (n - e->wind) / n, 4, GOLD, 255);
    }
}
