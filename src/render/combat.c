#include "interface.h"
#include "warning.h"
#include "fieldcraft.h"
#include "dungeon.h"
#include "roster.h"
#include <string.h>
#include "rig.h"
#include "thicket.h"
#if defined(DF_IOS_PORT)
#include "DFPatrol.h"
#include "DFUnlit.h"
#include "DFHarrow.h"
#include "DFSpout.h"
#endif
#if defined(__APPLE__)
#include "DFPanels.h"
#include "DFWorldTap.h"
#include "DFPoseClock.h"
#include "DFWolves.h"
#endif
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
static void warning(int area, const Enemy *e, int id, int mode) {
    int kind = encounters[id].kind;
    if (e->wave)
        dangerArc(area, e, pulseRadius(kind, PULSE_STEPS - e->wave) + .13f, PI, 0xffcc59, .118f);
    if (!e->wind)
        return;
    float near = species[kind].radius, r = species[kind].reach;
    Color c = e->wind < 13 ? 0xff4c27 : e->toy ? 0xff623f : 0xff9154;
    if (kind == SOWER) {
        V side = {LANE_HALF_WIDTH * cosf(e->aim), 0, -LANE_HALF_WIDTH * sinf(e->aim)};
        V prev = at(area, e, e->aim, near, .052f);
        for (int j = 1; j <= 21; j++) {
            V next = at(area, e, e->aim, near + (r + WATCH_MARGIN - near) * j / 21, .055f);
            if (next.z < DROVE_LINE || !clear(area, prev.x, prev.z, next.x, next.z))
                break;
            for (int sign = -1; sign <= 1; sign += 2) {
                V a = {prev.x + sign * side.x, prev.y, prev.z + sign * side.z};
                V b = {next.x + sign * side.x, next.y, next.z + sign * side.z};
                limb(a, b, .037f, .037f, 4, j & 1 ? c : CREAM);
                if (!(j % 3))
                    limb(a, next, .04f, .012f, 4, GOLD);
            }
            prev = next;
        }
        return;
    }
    if (kind == BRASS_HARE) {
        // A landing mark and two broken lines. The leap is committed.
        float l = dist(e->last.x - e->x, e->last.z - e->z);
        float dx = sinf(e->aim), dz = cosf(e->aim);
        for (int side = -1; side <= 1; side += 2) {
            for (float s = near; s < l; s += .93f) {
                float x = e->x + s * dx + side * .97f * dz;
                float z = e->z + s * dz - side * .97f * dx;
                float k = fminf(.73f, l - s);
                quad((V){x, .086f, z}, (V){x + .11f * dz, .086f, z - .11f * dx},
                     (V){x + .11f * dz + k * dx, .086f, z - .11f * dx + k * dz},
                     (V){x + k * dx, .086f, z + k * dz}, c);
            }
        }
        dais(e->last.x, .089f, e->last.z, 1.08f, .16f, 18, c);
        return;
    }
    if (kind == TOLL_RAM) {
        // Two chalk lines stop at the same stones as the charge.
        float x = e->x, z = e->z, sx = sinf(e->aim), sz = cosf(e->aim);
        for (int i = 0; i < CHARGE_TICKS; ++i) {
            float u = x + SLATE_CHARGE * sx, v = z + SLATE_CHARGE * sz;
            if (v < SLATE_LINE + near || solid(TOLL_CUT, u, v, near))
                break;
            if (i % 5) {
                for (int sign = -1; sign <= 1; sign += 2) {
                    float r = sign * (near + .49f), a = r * sz, b = -r * sx;
                    quad((V){x + a, .07f, z + b}, (V){u + a, .07f, v + b},
                         (V){u + a + .094f * sz, .07f, v + b - .094f * sx},
                         (V){x + a + .094f * sz, .07f, z + b - .094f * sx}, c);
                }
            }
            x = u;
            z = v;
        }
        return;
    }
    if (kind == TOLL_BELL) {
        dangerArc(area, e, e->move ? .86f : r, PI, c, .068f);
        return;
    }
    if (kind == WATTLE || kind == BILLHOOK) {
        dangerArc(area, e, r + WATCH_MARGIN, kind == WATTLE ? 1.39f : 1.07f, c, .077f);
        return;
    }
    if (e->pulse) {
        float ring = ringReach(kind);
        dangerArc(area, e, ring, PI, c, .073f);
        dangerArc(area, e, .68f + clamp(e->wind / 72.f, 0, 1) * (ring - .78f), PI, 0xffda99, .066f);
        return;
    }
    if (kind != DROWNED_CAPTAIN && e->move == CLOCK_RUSH) {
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
    ShotPlan plan = shotPlan(id, e, mode);
    if (plan.count) {
        int pieces = plan.count == 1 || kind == CROWN_ROOK ? 28 : 24;
        float width = kind == COLOSSUS ? .11f : .087f;
        for (int j = 0; j < plan.count; ++j) {
            V start = at(area, e, plan.angle[j], 0, .089f);
            for (int i = 1; i <= pieces; ++i) {
                V end = at(area, e, plan.angle[j], plan.reach * i / pieces, .089f);
                if (!missileLine(area, start.x, start.z, end.x, end.z))
                    break;
                if (i % 3) {
#ifdef DF_IOS_PORT
                    if (area == CRYPT)
                        dfShotMark(start, end, plan.angle[j], width, i, c);
                    else
#endif
                        limb(start, end, width, width, 4, c);
                }
                start = end;
            }
        }
        return;
    }
    if (windGust(kind, e)) { // The whole width of the wind
        dangerArc(area, e, r + 1, .64f, c, .069f);
        for (int j = -1; j <= 1; j += 2)
            limb(at(area, e, e->aim + .64f * j, near, .079f), at(area, e, e->aim + .64f * j, r + 1, .079f), .045f, .04f, 3, c);
        return;
    }
    if (kind == BIG_COPPER && e->move == LID_TOSS) { // As wide as the lid, there and back.
        for (int s = -1; s <= 1; s += 2) {
            V side = {.7f * s * cosf(e->aim), 0, -.7f * s * sinf(e->aim)}, start = addV(at(area, e, e->aim, 1, .089f), side);
            for (int i = 1; i <= 18; i++) {
                V end = addV(at(area, e, e->aim, 1 + 8.f * i / 18, .089f), side);
                if (!missileLine(area, start.x, start.z, end.x, end.z))
                    break;
                if (i % 3)
                    limb(start, end, .087f, .087f, 4, c);
                start = end;
            }
        }
        return;
    }
#ifdef DF_IOS_PORT
    if (area == CRYPT) {
        dfBlowMark(area, e, r, c);
        return;
    }
#endif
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
// Come-Back throws a slice of moon. It spins one way going out, and the other way coming home.
static void crescent(const Missile *b, V m) {
    float spin = b->home == 2 ? -b->left : b->left, t = spin * 1.3f;
    float d = dist(m.x - eye.x, m.z - eye.z), s = clamp(.16f * d, .3f, 1);
    int first = nv;
    V was = {0};
    for (int i = 0; i <= 8; i++) {
        float a = t + (i - 4) * .36f, fat = .012f + .1f * sinf(PI * i / 8);
        V p = {m.x + .5f * s * sinf(a), m.y + .05f * s * sinf(a * 2), m.z + .5f * s * cosf(a)};
        if (i)
            limb(was, p, (.012f + .1f * sinf(PI * (i - 1) / 8)) * s, fat * s, 5, i % 2 ? 0xf4ecff : 0xc9b0ff);
        was = p;
    }
    for (int i = 0; i < 5; i++) { // Bits of evening
        float a = t * .7f - i * .5f, r = (.5f + .12f * i) * s;
        taper(m.x + r * sinf(a), m.y - .03f, m.z + r * cosf(a), .004f, .045f * s * (1 - i * .15f), .06f * s, 4, i % 2 ? 0xb79cff : 0xffffff);
    }
    aglow(first);
}
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
// Observe the geometry actually submitted, including the camera-local
// spell handoff. Armory display models have no combat slot.
static void traceShot(const Game *g, const Missile *b, V tip, V tail) {
    if (g)
        for (int i=0; i<PROJECTILES; ++i)
            if (b==g->fight.shots+i)
                appleDisplay.shots[i]=(DFShotTrace){tip,tail,true};
}
#else
#define traceShot(...) ((void)0)
#endif
void projectile(const Game *g, float base, const Missile *b) {
    float x = b->x, z = b->z;
    float h = base + MISSILE_HEIGHT + b->rise;
    V tip = {x, h, z};
    if (b->home) {
        traceShot(g,b,tip,tip);
        crescent(b, tip);
        return;
    }
    if (b->weapon == BOW) {
        float depth = dist(x - eye.x, z - eye.z);
        float far = clamp((depth - .92f) / 4.93f, 0, 1);
        float size = .53f + 1.28f * far;
        // The wake grows behind the arrow as it clears the nock. A
        // full length streak at launch would start behind the lens.
        float length = clamp(depth - .667f, 0, .896f);
        V dir = {b->dx, b->gradient, b->dz};
        V end = addV(tip, scaleV(dir, -length));
        if (b->charged || b->amber) {
#if defined(__APPLE__)
            Color light = b->charged ? 0x55e8ff : 0xffbb35;
            dfFXLight(x,h,z,1.98f,light,.92f);
            dfFXFlare(x,h,z,.53f,light,.62f);
#endif
            V streak =
                addV(tip, scaleV(dir, -fminf(length + .032f + 1.27f * far, length + .3f * depth)));
            limb(streak, tip, .005f * size, .043f * size, 5, b->charged ? 0x51f7ff : 0xffba37);
            if (b->charged)
                for (int s = -1; s <= 1; s += 2) {
                    V barb = {end.x + b->dz * .095f * s * size, h + .05f * size,
                              end.z - b->dx * .095f * s * size};
                    tri(streak, barb, tip, b->pierce ? 0xffdb55 : 0xadffff);
                }
        }
        traceShot(g,b,tip,end);
        broadhead(end, tip, size, b->hops || b->hopped ? 0xff8fb4 : 0xed5036);
        for (int i = 0; b->hopped && i < 4; i++) { // Chalk dust
            V p = addV(tip, scaleV(dir, -(.5f + .32f * i)));
            taper(p.x, p.y + .05f * (i % 2), p.z, .07f - .012f * i, .02f, .07f, 5, i % 2 ? 0x7fd8e8 : 0xffd05a);
        }
    } else {
        Color glow = b->owner >= 0 ? 0xff795e : b->reflected ? 0xffdd48 : 0x75fffa;
        float scale = 1.f;
        float wake = .981f;
#if defined(DF_IOS_PORT)
        // Start the trail at the caster, or at the turn for a pan
        // or mirror return. The first sample can still be at launch.
        if ((g && b->owner>=0) || b->reflected)
            wake = fminf(wake, dist(b->x - b->origin.x, b->z - b->origin.z));
#endif
        V tail = {x - wake * b->dx, h, z - wake * b->dz};
        if (b->weapon == STAFF && b->owner < 0 && !b->reflected) {
            float d = dist(x - eye.x, z - eye.z);
            scale = clamp(.18f * d, .36f, 1.f);
            float travel = weapon(STAFF)->reach - b->left - weapon(STAFF)->release;
            float length = clamp(travel, .001f, .981f);
            tail = (V){x - b->dx * length, h, z - b->dz * length};
            if (g && g->page == PLAY && g->opt.firstPerson && g->attack &&
                g->fight.action.form == KINDLE && travel < 1.75f) {
                // Join the close lens to the simulated flight for the
                // first five ticks. Keep hit tests on the swept path.
                V source = visorGlass(g);
                float w = clamp(travel / 1.75f, 0, 1);
                float u = w * w;
                tip = addV(scaleV(source, 1 - w), scaleV(tip, w));
                tail = addV(scaleV(source, 1 - u), scaleV(tail, u));
                x = tip.x;
                h = tip.y;
                z = tip.z;
            }
        }
#if defined(__APPLE__)
        dfFXLight(x,h,z,2.48f,glow,1.25f);
        dfFXFlare(x,h,z,.94f*scale,glow,.78f);
#endif
        traceShot(g,b,tip,tail);
        if (dist(tail.x - x, tail.z - z) > .01f)
            limb(tail, tip, .012f * scale, .171f * scale, 6, glow);
        taper(x, h - .241f * scale, z, .004f, .211f * scale, .231f * scale, 7, glow);
        taper(x, h - .01f * scale, z, .211f * scale, .003f, .231f * scale, 7, 0xffffff);
        float offset = fminf(.27f, wake);
        for (int j = 0; j < 6; j++) {
            float a = b->left * 2 + j * PI / 3;
            taper(x + scale * (-offset * b->dx + .313f * b->dz * sinf(a)),
                  h + scale * .311f * cosf(a), z - scale * (offset * b->dz + .313f * b->dx * sinf(a)),
                  .05f * scale, 0, .104f * scale, 4, glow);
        }
    }
}
static void burst(int area, const Impact *p) {
#if defined(__APPLE__)
    float t = clamp(1-(p->life+appleDisplay.tickBack)/21.f,0,1);
    dfFXImpact(p->x,surface(area,p->x,p->z)+p->height,p->z,
               .78f+.38f*p->strength,p->color,1-t);
#else
    float t = 1 - p->life / 21.f;
#endif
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
// A half swing pushes a bright crescent out beyond the steel shoe.
// The head follows this same bearing through the entire contact window.
void halfSwing(int area, V root, float facing, RenderAge age) {
    const Technique *s = forms + SWING_BELL;
    if (age < s->contact || age > s->through + 4)
        return;
    float start = fmaxf(s->contact - .73f, age - 4.9f);
    float finish = fminf(s->through + .47f, age + .38f);
    V rim = {0}, mid = {0}, inside = {0};
    bool join = false;
    for (int n = 0; n <= 14; n++) {
        float u = n / 14.f, strike = start + u * (finish - start);
        float a = facing + swingAngle(strike);
        float curl = sinf(PI * u) * clamp((s->through + 4.5f - age) * .31f, 0, 1);
        float length = 1.66f + curl * .94f;
        float height = 1.20f - .036f * (strike - s->contact) + .098f * curl;
        V radial = {sinf(a), 0, cosf(a)};
        V tip = addV(root, scaleV(radial, length));
        tip.y += height;
        bool free = clear(area, root.x, root.z, tip.x, tip.z);
        V r = addV(tip, scaleV(radial, -.156f * curl));
        r.y -= .045f * curl;
        V q = addV(tip, scaleV(radial, -.334f * curl));
        q.y -= .128f * curl;
        if (join && free) {
            quad(rim, mid, r, tip, 0xfff8bf);
            quad(mid, inside, q, r, 0xffae32);
            if (n % 3 == 0)
                tri(q, r, addV(q, scaleV(radial, -.38f * curl)), 0xffdf61);
        }
        rim = tip;
        mid = r;
        inside = q;
        join = free;
    }
}

void bellWave(int area, Point center, RenderAge age, bool perfect) {
    if (age < forms[GREAT_TOLL].contact || age > forms[GREAT_TOLL].through)
        return;
    Enemy source = {.x = center.x, .z = center.z};
    float radius = tollRadius((int)age, perfect);
#if defined(__APPLE__)
    radius += (tollRadius((int)age+1,perfect)-radius)*(age-(int)age);
#endif
    Color light = perfect ? 0x6cffee : 0xffc449;
    dangerArc(area, &source, radius, PI, light, .095f);
#if defined(__APPLE__)
    float height = area==TRAINING ? .03f : surface(area,center.x,center.z);
    float life = clamp(1-(age-forms[GREAT_TOLL].contact)/12.f,0,1);
    dfFXImpact(center.x,height+.14f,center.z,perfect ? 1.44f : .96f,light,life);
#endif
    // Eight shards of the glass bell lift from the advancing wave.
    float rise = .39f * sinf(PI * (age - forms[GREAT_TOLL].contact) / 12.f);
    for (int i = 0; i < 8; i++) {
        float a = PI * i * .25f;
        V u = at(area, &source, a, radius, .086f);
        if (!clear(area, center.x, center.z, u.x, u.z))
            continue;
        V next = at(area, &source, a + .131f, radius, .086f);
        V high = at(area, &source, a + .066f, radius + .097f, .128f + rise);
        tri(u, next, high, 0xffffd7);
        tri(u, high, at(area, &source, a - .081f, radius - .088f, .09f), light);
    }
}
void foes(Game *g) {
    if (g->attack && g->fight.action.form == GREAT_TOLL)
        bellWave(g->p.area, g->fight.action.bell, renderStrike(g,GREAT_TOLL),
                 g->fight.action.clearNote);
    int a = g->p.area;
    if (g->attack && g->fight.action.form == SWING_BELL)
        halfSwing(a, (V){g->p.x, surface(a, g->p.x, g->p.z) + g->y, g->p.z}, g->face,
                  renderStrike(g,SWING_BELL));
    if (g->page <= CREATE)
        return;
    for (FoeList local = foesIn(a); local.at != local.end; ++local.at) {
        int i = *local.at;
        const Encounter *def = &encounters[i];
        const Enemy *e = &g->enemy[i];
        if (i == VESPER || def->area != a || e->under || (e->hp <= 0 && !e->fading) ||
            dist(g->p.x - e->x, g->p.z - e->z) > 32)
            continue;
        bool guard = is(def->kind, TALL);
        if (e->wind || e->wave)
            warning(a, e, i, g->opt.mode);
#if defined(DF_IOS_PORT)
        // Once the Spout is beaten the old hit point can be well
        // behind the camera. Cull the returning shoe at its own depth.
        if (def->kind==SPOUT) {
            V foot=dfSpoutShoe(g);
            if (!inView(foot.x,foot.z,2.94f)) continue;
            float h=clamp(foot.y/.68f,0,1),r=.86f+.25f*h;
            contact(a,foot.x,foot.z,r,r*.92f,(int)(168-95*h));
#ifdef DF_REPLAY_AUDIT
            dfSpoutTrace.shadow=(Point){foot.x,foot.z};
#endif
            if (dist(eye.x-foot.x,eye.z-foot.z)<.82f && eye.y<foot.y+3) continue;
            // Selection and status effects keep the simulated center.
            if (!e->fading) {
                V aim={e->x,surface(a,e->x,e->z),e->z};
                if (e->chill) chillMark(e,species[SPOUT].radius,aim);
                dfWorldEnemy(i,aim,1.65f*targetHeight(SPOUT),species[SPOUT].radius);
            }
            dfSpoutDraw(g,e,foot,e->yaw,0,renderPose(g)*DT);
            stats.actors++;
            continue;
        }
#endif
        if (!inView(e->x, e->z, 2.44f))
            continue;
        float x = e->x, z = e->z;
        int shadeAlpha = 180;
        if (e->fading && !ashWolf(i)) {
            float age = STILL_TICKS - e->fading;
#if defined(DF_IOS_PORT)
            // When the body dissolves its feet and contact shadow share a
            // recoil. Sample that slide between ticks, including in the air.
            const Game *previous = dfPriorPlay(g);
            if (previous && previous->enemy[i].fading == e->fading + 1)
                age -= appleDisplay.poseBack;
#endif
            float u = clamp(age / 14.f, 0, 1);
            x += e->recoil.x * u * (2 - u);
            z += e->recoil.z * u * (2 - u);
            shadeAlpha = (int)(180 * clamp((e->fading - 18) / 22.f, 0, 1));
        }
#if defined(DF_IOS_PORT)
        if (def->kind==HARROW && e->fading) {
            Point at=dfHarrowCenter(g);
            x=at.x;
            z=at.z;
            shadeAlpha=180;
        }
        if (i==ROAD_HOUND || i==BOLT) dfHoundShadow(g,i,&x,&z,&shadeAlpha);
        if (ashWolf(i) && e->fading>0 && e->fading<24)
            shadeAlpha = (shadeAlpha * e->fading + 12) / 24;
        if (def->kind==DIMLING || def->kind==SNUFFER) {
            float padX=x,padZ=z,radius;
            dfUnlitShadow(g,i,&padX,&padZ,&radius,&shadeAlpha);
            if (shadeAlpha) contact(a,padX,padZ,radius,radius,shadeAlpha);
        } else
#endif
        if (shadeAlpha)
            contact(a, x, z, guard ? 1.432f : .827f, 1, shadeAlpha);
        // Backed up against somebody, the lens can end up inside them.
        // Their shadow and every warning stay on the floor.
        if (dist(eye.x - x, eye.z - z) < species[def->kind].radius + .2f && eye.y < surface(a, x, z) + (guard ? 4.6f : 1.5f))
            continue;
        Point grade = def->kind == HOUND ? footing(a, x, z, e->yaw, 1) : (Point){0};
        if (e->chill && !e->fading)
            chillMark(e, species[def->kind].radius, (V){x, surface(a, x, z), z});
#if defined(DF_IOS_PORT)
        if (def->kind==HARROW)
            dfHarrowDraw(g,e,(V){x,surface(a,x,z),z},e->yaw,0,renderPose(g)*DT);
        else
#endif
        if (deepFoe(i)) {
            V ground={x,surface(a,x,z),z};
            bool lit=inLight(g,e->x,e->z);
#if defined(DF_IOS_PORT)
            if (!dfUnlitDraw(g,i,e,def->kind,ground,renderPose(g)*DT,lit))
#endif
                dimBody(e,def->kind,ground,renderPose(g)*DT,lit);
        } else if (winterFoe(i))
            winterBody(e, def->kind, (V){x, surface(a, x, z), z}, renderPose(g) * DT, g->winterCold);
        else
            if (g->bout.remembers && def->kind == BRASS_OWL)
                owl(e, (V){x, surface(a, x, z), z}, renderPose(g) * DT, 1, g->bout.feathers);
            else
#if defined(DF_IOS_PORT)
                dfFieldOpponent(g,i,(V){x,surface(a,x,z),z},grade);
#else
                opponent(e, def->kind, (V){x, surface(a, x, z), z}, renderPose(g) * DT, grade);
#endif
#if defined(DF_IOS_PORT)
        if (!e->fading && e->hp>0)
            dfWorldEnemy(i,(V){x,surface(a,x,z),z},1.65f*targetHeight(def->kind),
                         fmaxf(.32f,species[def->kind].radius));
#endif
        stats.actors++;
    }
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].left > 0) {
            const Missile *b = g->fight.shots + i;
            projectile(g, surface(a, b->x, b->z), b);
        }
    for (int i = 0; i < IMPACTS; i++)
        if (g->fight.sparks[i].life > 0) {
#if defined(DF_IOS_PORT)
            Impact shown=dfPatrolBurst(g,i);
            burst(a,&shown);
#else
            burst(a, g->fight.sparks + i);
#endif
        }
}
static void pip(int x, int y, Color color) {
    rect(x - 5, y - 4, 11, 9, INK, 203);
    rect(x - 2, y - 2, 5, 5, color, 255);
}

// Look down the actual line of the charged shot, which is offset from
// the lens in the shoulder view. A narrowing pair of brackets leaves the
// body of a small target unobscured even at 320 wide.
static void bowSight(const Game *g) {
    const Save *p = &g->p;
    int n = bowTarget(g);
    float d = arrowReach(g), a = g->face;
    float x = p->x + d * sinf(a), z = p->z + d * cosf(a), y = MISSILE_HEIGHT;
    bool blocked = false;
    const Signal *vane = n < 0 ? signalAim(g) : NULL;
    if (vane) {
        x = vane->vane.x;
        z = vane->vane.z;
        y = 1.36f;
    } else if (n >= 0) {
        x = g->enemy[n].x;
        z = g->enemy[n].z;
        y = n == CAPTAIN ? 1.027f : targetHeight(encounters[n].kind);
        if (n == CAPTAIN) {
            x += .508f * sinf(g->enemy[n].yaw);
            z += .508f * cosf(g->enemy[n].yaw);
        }
    } else if (!missileLine(p->area, p->x, p->z, x, z)) {
        float lo = 0, hi = d;
        for (int i = 0; i < 6; i++) {
            float t = (lo + hi) * .5f;
            if (missileLine(p->area, p->x, p->z, p->x + t * sinf(a), p->z + t * cosf(a)))
                lo = t;
            else
                hi = t;
        }
        x = p->x + lo * sinf(a);
        z = p->z + lo * cosf(a);
        blocked = true;
    }
    float dx = x - eye.x, dz = z - eye.z, h = surface(p->area, x, z) + y - eye.y;
    float depth = dx * sinf(yaw) + dz * cosf(yaw);
    float forward = depth * cosf(pitch) - h * sinf(pitch);
    float s = 435.2f * lensScale / fmaxf(.28f, forward);
    int u = 320 + (int)(s * (dx * cosf(yaw) - dz * sinf(yaw)));
    int v = 240 - (int)(s * (depth * sinf(pitch) + h * cosf(pitch)));
    touchAimPoint(&u,&v);
    if (forward < .28f || u < 24 || u > 616 || v < 99 || v > 408) {
        u = clamp(u, 24, 616);
        v = clamp(v, 99, 408);
        pip(u, v, RUST);
        return;
    }
    float charge = g->fight.action.tension / (float)STRING_POWER;
    bool reachable = dist(x - p->x, z - p->z) <= d + .01f;
    Color color = blocked ? RUST : !reachable ? GOLD : charge >= 1 ? TEAL : CREAM;
    int w = 12 + 10 * (1 - charge);
    for (int i = -1; i <= 1; i += 2) {
        int col = u + i * w;
        rect(col - 2, v - 10, 5, 21, INK, 211);
        rect(col - 1, v - 8, 3, 17, color, 255);
        for (int j = -1; j <= 1; j += 2) {
            int left = col + (i > 0 ? -6 : 0);
            rect(left - 1, v + 8 * j - 2, 9, 5, INK, 206);
            rect(left, v + 8 * j - 1, 7, 3, color, 255);
        }
    }
    if (n < 0 && !vane)
        pip(u, v, color);
}

static void linkSight(const Game *g) {
    if (g->page != PLAY || !g->opt.guide || g->notice || g->target >= 0)
        return;
    int ids[LINKS];
    int count = previewWeave(g, ids);
    if (count < 2)
        return;
    if (TOUCH_UI) touchStartPrompt(426);
    else rect(146, 418, 348, 39, INK, 229);
    label(-320, 426, 0, GOLD, "L1 + X   Starweave    /    %d in reach", count);
    float s = sinf(yaw), c = cosf(yaw);
    for (int i = 0; i < count; ++i) {
        const Enemy *e = &g->enemy[ids[i]];
        float dx = e->x - eye.x, dz = e->z - eye.z;
        float d = dx * s + dz * c,
              h = surface(g->p.area, e->x, e->z) + targetHeight(encounters[ids[i]].kind) - eye.y;
        float depth = d * cosf(pitch) - h * sinf(pitch);
        if (depth < 1)
            continue;
        float k = 435.2f * lensScale / depth;
        int x = 320 + (int)((dx * c - dz * s) * k),
            y = 235 - (int)((h * cosf(pitch) + d * sinf(pitch)) * k);
        touchAimPoint(&x,&y);
        y -= (int)clamp(1.02f * k, 19, 65);
        if (x < 24 || x > 616 || y < 115 || y > 384)
            continue;
#if defined(__APPLE__)
        if (TOUCH_UI && !dfLinkNumber(&x,&y)) continue;
#endif
        rect(x - 11, y - 12, 22, 23, INK, 216);
        label(-x, y - 12, 0, i ? TEAL : GOLD, "%d", i + 1);
    }
}
// A gold arrow over the foe that swings, arrows and spells will favor.
static void foeMarker(const Game *g) {
    int id = g->fight.focus;
    if (!hostile(g, id) || id == VESPER || g->parade.active ||
        (!g->fight.chosen && foesNear(g, SIGHT_FOE) < 2))
        return;
    const Enemy *e = g->enemy + id;
    if (!g->fight.chosen && !clear(g->p.area, g->p.x, g->p.z, e->x, e->z))
        return;
    float dx = e->x - eye.x, dz = e->z - eye.z;
    float d = dx * sinf(yaw) + dz * cosf(yaw), across = dx * cosf(yaw) - dz * sinf(yaw);
    float h = surface(g->p.area, e->x, e->z) + targetHeight(encounters[id].kind) * 1.62f - eye.y;
    float z = d * cosf(pitch) - h * sinf(pitch), up = h * cosf(pitch) + d * sinf(pitch);
    if (z < .8f)
        return;
    float k = 435.2f * lensScale / z;
    int x = 320 + (int)(k * across), y = 240 - (int)(k * up);
    touchAimPoint(&x,&y);
    if (x < 20 || x > 620)
        return;
    Color tint = g->fight.chosen ? GOLD : CREAM;
#if defined(DF_IOS_PORT)
    if (TOUCH_UI && appleDisplay.hudHeight) {
        dfFoePointer(encounters[id].kind,x,y,k*appleDisplay.height/appleDisplay.hudHeight,tint);
        return;
    }
#endif
    y = (int)clamp(y, 118, 380);
    for (int i = 0; i < 6; i++)
        rect(x - 8 + i, y + 2 * i, 17 - 2 * i, 3, INK, 200);
    for (int i = 0; i < 5; i++)
        rect(x - 6 + i, y + 2 * i, 13 - 2 * i, 2, tint, 255);
}
// The same lens and safe margins as the first-person aiming brackets.
// An attack coming from behind the camera belongs below the player.
// Keep it there across a small change in bearing through dead astern.
static int edgeOfView(float x0, float z0, float height, int *px, int *py) {
    float dx = x0 - eye.x, dz = z0 - eye.z;
    float d = dx * sinf(yaw) + dz * cosf(yaw), across = dx * cosf(yaw) - dz * sinf(yaw);
    float h = height - eye.y;
    float z = d * cosf(pitch) - h * sinf(pitch), up = h * cosf(pitch) + d * sinf(pitch);
    float k = 435.2f * lensScale / fmaxf(.28f, z);
    int x = 320 + (int)(k * across), y = 240 - (int)(k * up);
    touchAimPoint(&x,&y);
    *px = x;
    *py = y;
    if (z < .28f && fabsf(across) <= .5f * fabsf(d))
        return RISK_BELOW;
    if (z < .28f || x < 20 || x > 620)
        return across < 0 ? RISK_LEFT : RISK_RIGHT;
    return y < 115 ? RISK_ABOVE : y > 393 ? RISK_BELOW : 0;
}

static int aimWindow(const Game *g, int id, int *px, int *py) {
    const Enemy *e = &g->enemy[id];
    float h = surface(g->p.area, e->x, e->z) + targetHeight(encounters[id].kind);
    return edgeOfView(e->x, e->z, h, px, py);
}

// A spark can outlive its wisp. Once it has left the bow or hand, follow
// the incoming shot, even if the attacker is gone. Give a moving traveler
// a little room on either side without flagging a whole fan of misses.
static int flyingRisk(const Game *g, const Missile *b, int edges) {
    if (b->left <= 0 || b->owner < 0 || behindLine(g, b->owner))
        return 0;
    const Save *p = &g->p;
    float dx = p->x - b->x, dz = p->z - b->z;
    float along = dx * b->dx + dz * b->dz;
    if (along <= 0 || along > b->left + .6f || fabsf(dx * b->dz - dz * b->dx) > 1.2f)
        return 0;
    int x, y;
    float h = surface(p->area, b->x, b->z) + MISSILE_HEIGHT + b->rise;
    int edge = edgeOfView(b->x, b->z, h, &x, &y);
    if (!edge || (edges & edge) || !missileLine(p->area, b->x, b->z, p->x, p->z))
        return 0;
    return edge;
}

// The enemy with the next blow need not be the one we are aiming at.
// Leave feints looking like attacks. Do not identify illusions for free.
int threatEdges(const Game *g) {
    int edges = 0;
    const Save *p = &g->p;
    for (FoeList local = foesIn(p->area); local.at != local.end; ++local.at) {
        int n = *local.at;
        const Enemy *e = g->enemy + n;
        if (!(e->wind || e->wave || e->drive) || n == VESPER || !hostile(g, n) ||
            behindLine(g, n) || dist(e->x - p->x, e->z - p->z) > 32)
            continue;
        int x, y;
        int edge = aimWindow(g, n, &x, &y);
        if (edge && !(edges & edge) && clear(p->area, p->x, p->z, e->x, e->z))
            edges |= edge;
    }
    for (int i = 0; i < PROJECTILES; ++i)
        edges |= flyingRisk(g, g->fight.shots + i, edges);
    return edges;
}

// A pointed pennant, never a specific instruction to block. Some of
// these attacks need a jump or a sidestep. One per edge, even in a group.
static void pennant(int x, int y, int dx, int dy) {
    rect(x - 13, y - 14, 27, 29, INK, 235);
    for (int i = 0; i < 5; ++i) {
        int r = 10 - 2 * i;
        int u = x + (12 + 2 * i) * dx, v = y + (12 + 2 * i) * dy;
        rect(u - (dy ? r + 2 : 1), v - (dx ? r + 2 : 1), dy ? 5 + 2 * r : 4, dx ? 5 + 2 * r : 4, INK, 235);
    }
    rect(x - 11, y - 12, 23, 25, GOLD, 255);
    for (int i = 0; i < 4; ++i) {
        int r = 8 - 2 * i;
        int u = x + (12 + 2 * i) * dx, v = y + (12 + 2 * i) * dy;
        rect(u - (dy ? r : 1), v - (dx ? r : 1), dy ? 1 + 2 * r : 3, dx ? 1 + 2 * r : 3, GOLD, 255);
    }
    rect(x - 2, y - 9, 5, 11, INK, 255);
    rect(x - 2, y + 5, 5, 5, INK, 255);
}

#if defined(__APPLE__)
// A snuffer can own the health strip while a wave crosses the room.
// The warning must not identify the original among its copies.
static const char *unlitWave(const Game *g) {
    const Enemy *e = g->enemy + BIG_DIM_FOE;
    if ((e->wave && e->hitWave) || behindLine(g, BIG_DIM_FOE)) return NULL;
    float d = dist(e->x - g->p.x, e->z - g->p.z);
    float reach = ringReach(BIG_DIM);
    if (d > reach + PULSE_EDGE || !clear(g->p.area, e->x, e->z, g->p.x, g->p.z))
        return NULL;
    // First possible contact at the current range. The wave advances
    // one step before the collision test. Ice delays the release.
    int arrival = (int)ceilf((d - PULSE_EDGE) * PULSE_STEPS / reach);
    int lead = releaseDelay(e) + (arrival < 1 ? 1 : arrival)
               - (e->wave ? PULSE_STEPS - e->wave : 0);
    if (lead < 1) return NULL;
    // A flat-ground jump clears .35 m from step 4 through 37.
    // Leave room for motion and re-evaluate until contact.
    if (lead > 31) return "Wave forming!";
    if (lead < 6 || g->y || g->dodge || attackLocksJump(g)) return "Wave!";
    return "Y   Jump the wave!";
}
#endif

// Keep the special warnings for waves, volleys and heavy swings. A
// Greenwright inside a live shelter can stay put for one ordinary hit.
// Do not tell a real attacker from its copies in the Unlit Rooms.
static const char *incoming(const Game *g, int id) {
    if (shotPlan(id, &g->enemy[id], g->opt.mode).count)
        return "Move sideways!";
    if (rootsInTime(g, id))
        return "Roots can hold!";
    if (g->fight.broken || g->energy < rollStamina(g))
        return "Move clear!";
    return "Dodge or guard!";
}

void reticle(const Game *g, int weaponId) {
    if (g->wild.progress || g->p.riding)
        return;
    int edges = threatEdges(g);
    if (edges & RISK_LEFT)
        pennant(29, 240, -1, 0);
    if (edges & RISK_RIGHT)
        pennant(611, 240, 1, 0);
    if (edges & RISK_ABOVE)
        pennant(320, 165, 0, -1);
    if (edges & RISK_BELOW)
        pennant(320, 370, 0, 1);
    if (drawing(g)) {
        bowSight(g);
        return;
    }
    if (weaponId == STAFF)
        linkSight(g);
    if (!g->opt.firstPerson) {
        foeMarker(g);
        if (!g->opt.assist && (weaponId == BOW || weaponId == STAFF))
            pip(320, 240, CREAM);
        return;
    }
    int n = assistedTarget(g, weaponId);
    int id = n >= 0 ? n : g->fight.focus;
    if (!hostile(g, id)) {
#if defined(DF_IOS_PORT)
        // Leave the face clear when greeting a friend at arm's length.
        if (!g->fight.conflict && !g->attack && weaponId != BOW && weaponId != STAFF &&
            (g->target == BIG_WOLF || storyButton(g)))
            return;
#endif
        pip(320, 240, CREAM);
        return;
    }
    int x, y;
    if (aimWindow(g, id, &x, &y)) {
        pip(320, 240, CREAM);
        return;
    }
    if (n < 0) {
        pip(320, 240, CREAM);
        return;
    }
    // Leave the center clear at low resolutions. Gold brackets indicate
    // a target close enough to turn toward but just out of reach.
    const Enemy *e = g->enemy + id;
    bool near = dist(e->x - eye.x, e->z - eye.z) <= weapon(weaponId)->reach;
    int offset = near ? 9 : 15;
    for (int i = -1; i <= 1; i += 2) {
        int left = x + i * offset;
        rect(left - 2, y - 8, 5, 17, INK, 192);
        rect(left - 1, y - 6, 3, 13, near ? TEAL : GOLD, 255);
    }
}

void danger(const Game *g) {
    if (g->p.area == TOLL_CUT && g->patrol.regroup) {
        rect(199, 12, 428, 36, INK, 211);
        label(-413, 18, 0, GOLD, "Next cart   /   Step back behind gold");
        return;
    }
    if (g->p.area == TOLL_CUT && g->patrol.engaged && cartsHome(g->p.lateCart) == 2) {
        const Patrol *t = &g->patrol;
        int n = t->covered;
        rect(199, 12, 298, 47, INK, 227);
        label(-348, 15, 0, coverReady(g) ? TEAL : GOLD,
              TOUCH_UI ? "%s   /   Hold Guard   %d of 3" : "%s   /   Hold L1    %d of 3",
              n == 2 ? "East" : n == 1 ? "West" : "Middle", n);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchCell(199,4,298,60,TOUCH_PRESS,0,L);
            touchName("Guard the cart");
        }
#endif
        int beat = STONE_BEAT + (g->opt.mode == 0 ? 30 : 0) + (n == 2 ? 46 : 0);
        rect(213, 46, 270, 6, 0x405269, 255);
        rect(213, 46, (int)(270 * (1 - clamp(t->stones / (float)beat, 0, 1))), 6, TEAL, 255);
        return;
    }
    int id = frameOpponent(g);
    if (id < 0 || id == VESPER)
        return;
    const Encounter *def = encounters + id;
    const Enemy *e = g->enemy + id;
    const Fight *f = &g->fight;
    const char *name = f->reflected ? "Mirror" : f->farShot ? "Amber Eye" : forms[f->lastForm].name;
    if (e->fading) {
        rect(211, 12, 218, 36, INK, 224);
        label(-320, 18, 0, TEAL, "%s    %d", name, f->amount);
        return;
    }
    const char *message = e->stun                                          ? "Stunned!"
                          : id == SOWER_FOE && e->wind                     ? "Step out of the lane!"
                          : id == WATTLE_FOE && e->wind                    ? "Hammer!   L1 Guard"
                          : id == HOOK_FOE && e->wind                      ? "Hook!   L1 Guard"
                          : watchFoe(id) && g->reedWatch.breath && g->reedWatch.breath <= PASS_TICKS &&
                            id == g->reedWatch.next                        ? "Break the pass!"
                          : watchFoe(id) && screened(g, id)                 ? "Go round the shield"
                          : e->pulse && (e->wave || e->wind)               ? def->kind == GLOAMCAP ? "Jump the puff!" : def->kind == BIG_CAP ? "Jump!   Then again!" : def->kind == HARP ? "Jump the notes!" : "Y   Jump the wave!"
                          : (e->wind || e->drive) && windGust(def->kind, e) ? "Shield or step aside!"
                          : (e->drive || e->wind) && heavyBlow(g, id) && !e->move ? wardensPlate(&g->p) ? "Heavy!   Shield up!" : "Heavy!   Step back!"
                          : e->drive || (e->wind && e->move == CLOCK_RUSH) ? "Dodge the rush!"
                          : e->wind && e->move == KING_TOSS                ? "Stand in a gap!"
                          : throwsBlots(def->kind) && e->wind && e->move == BLOTS ? "Stand in a gap!"
#if defined(DF_IOS_PORT)
                          : def->kind == SNUFFER && e->wind && TOUCH_UI    ?
                              g->fight.glow && !g->fight.broken ? "Guard your Glow!" : incoming(g, id)
#endif
                          : def->kind == SNUFFER && e->wind                ? "Shield your light!"
                          : (def->kind == DIMLING || def->kind == BIG_DIM) && !e->wind ? inLight(g, e->x, e->z) ? "It's lit!   Now!" : "Make some light!"
                          : def->kind == TIN_GUARD && !e->wind && g->p.z > (float)ARMORY_LINE ? trayUp(g, id) ? "Go round it, or wait" : "No tray!   Now!"
                          : showingOff(g, id)                              ? "Showing off!   Now!"
                          : def->kind == GRUMBLE && !e->wind               ? "Stand by a wall!"
                          : def->kind == HARROW && !e->wind && !e->drive   ? "Stand by the hay!"
                          : def->kind == SPOUT && !e->wind                 ? e->chill ? "Frozen!   Now!" : "Lead it over a drain!"
                          : def->kind == DRAUGHT && !e->wind && !e->drive  ? "Shut a door by it!"
                          : def->kind == HARP && !e->wind                  ? "Turn the bright peg!"
                          : def->kind == DUST_BUNNY && g->um.under         ? "Under a rug.   Look for the ears"
                          : def->kind == DUST_BUNNY && g->um.dizzy         ? "It's dizzy!   Now!"
                          : def->kind == CHANDELIER && g->topsy.dark       ? "It's gone dark!   Now!"
                          : def->kind == CHANDELIER && !e->wind && !e->drive ? "Put the candles out"
                          : def->kind == HEADWIND && g->play.blowing ? "Get behind a desk!"
                          : def->kind == HEADWIND && !e->wind && !e->drive ? e->stun ? "Out of puff!   Now!" : "Wait for the big one"
                          : def->kind == PLUG && !e->wind && !e->drive     ? e->state == RECOVER && e->wait ? "Out of puff!   Now!" : "Lead it into the kelp!"
                          : def->kind == MA_SNAFFLE && !e->wind            ? "Pull a peg over her!"
                          : def->kind == BAD_WINTER_FOE && !e->wind && !e->stun && stovesBurning(g) < 4 ? "Light a stove!"
                          : def->kind == EMPTY_ARMOR && !e->wind && !e->stun ? "It copies you"
                          : lookFoe(id) && def->kind != GLIMMER && !e->wind ? admiring(g, id) ? "It's admiring itself!   Now!" : "Wait for it..."
                          : e->wind && e->move == RUBBLE                   ? g->opt.mode ? "Stand between!" : "Step aside!"
                          : def->kind == COLOSSUS && e->chill              ? "It's cooling!   Now!"
                          : def->kind == BIG_COPPER && e->toy > 0          ? "Lid's off!   Now!"
                          : e->wind && e->move == LID_TOSS                 ? "Lid!   Step aside!"
                          : e->wind && e->move == CLOCK_VOLLEY             ? "Block or move!"
                          : e->wind ? incoming(g, id) : def->name;
    if (hareFoe(id)) {
        const HareWatch *t = &g->hares;
        message = t->phase == HARE_CROSS ? "Hares turning" :
                  t->phase == HARE_AIM ? "Spring!   L1" :
                  t->phase == HARE_DASH ? "Guard now!" :
                  hareVulnerable(g, t->runner) ?
                      (t->runner == SWIFT_FOE ? "Hit Swift" : "Hit Sure") :
                  t->anchor || !hostile(g, SWIFT_FOE) || !hostile(g, SURE_FOE) ? "Face the hare" :
                  t->hold ? "Hold on!" : "L1 on a light";
    }
    if (id == BELL_FOE && e->wind)
        message = e->move ? "Bell!   Strike now" : "Ring!   Jump";
    if (id == RAM_FOE) {
        if (e->wind)
            message = cartsHome(g->p.lateCart) == 1 && e->wind > SLATE_WIND ? "First stamp" : "Charge!   Step out";
        else if (e->drive)
            message = "Rush!   L1 Guard";
        else if (g->patrol.cracked)
            message = "Cracked plate!";
        else if (g->patrol.wall)
            message = "Armour up";
    }
    if (id == CAPTAIN && g->bout.remembers) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfRivalBar(g);
            return;
        }
#endif
        message = rivalBanner(g);
    }
#if defined(__APPLE__)
    bool dimPulse = TOUCH_UI && deepFoe(id) && blocksGlow(g, BIG_DIM_FOE);
    const char *wave = dimPulse ? unlitWave(g) : NULL;
    if (TOUCH_UI && id == BIG_DIM_FOE && e->pulse && (e->wave || e->wind))
        message = def->name; // Keep the jump on the same row across focus changes.
#endif
#if defined(DF_IOS_PORT) && defined(DF_REPLAY_AUDIT)
    if (def->kind==SNUFFER && e->wind && !e->stun && TOUCH_UI)
        dfUnlitTrace[id-DEEP_FOES].warning=!strcmp(message,"Guard your Glow!") ? 1 :
                !strcmp(message,"Move sideways!") ? 2 : -1;
#endif
    int top = combatBanner(g) || g->parade.active ? 12 : 57;
#if defined(__APPLE__)
    bool heading=TOUCH_UI && top==12 && id!=CAPTAIN && !g->parade.active;
    if (heading)
        dfOpponentBar(g,id,message,name);
    else
#endif
    {
        rect(211, top, 218, 46, INK, 222);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            char cue[160];
            int key=touchCue(message,cue,sizeof cue);
            drawText(-320,top+2,0,e->wind ? GOLD : CREAM,cue,208);
            if (key) {
                touchCell(211,top-4,218,60,TOUCH_PRESS,0,key);
                touchName(cue);
            }
        } else
#endif
            label(-320, top + 2, 0, e->wind ? GOLD : CREAM, "%s", message);
    }
    if (id == CAPTAIN && g->bout.remembers) {
        const Bout *b = &g->bout;
        for (int j = 0; j < CAP_FEATHERS; ++j)
            rect(222 + j * 33, top + 32, 29, 6, j < b->feathers ? GOLD : 0x435168, 255);
        // Say what she's ready for, not just that she is.
        int y = g->target >= 0 && g->notice ? 270 : 301;
        rect(416, y, 206, 74, INK, 233);
        label(-519, y + 6, 0, b->breaths == 1 ? GOLD : CREAM, "%s   %d", b->rail ? "Tick's breath" : "Breath", b->breaths);
        label(-519, y + 40, 0, TEAL, b->watching ? "Not %s" : "Anything goes", habitWord(b->watching));
        if (g->opt.guide && !g->notice && g->target < 0 && b->rail)
            label(-320, 426, 0, CREAM, "L1 Guard     X Cut     R1 Spark     R2 Arrow");
    } else if (id == CAPTAIN) {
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
#if defined(__APPLE__)
            if (TOUCH_UI) {
                char clock[48];
                snprintf(clock,sizeof clock,"Time   %.2f s",g->bout.ticks*DT);
                dfPlayMessage(-1,GOLD,clock,NULL,350);
            } else
#endif
            {
                int y = g->target >= 0 && g->notice ? 308 : 339;
                rect(428, y, 194, 36, INK, 233);
                label(-525, y + 6, 0, GOLD, "Time   %.2f s", g->bout.ticks * DT);
            }
        }
        if (g->opt.guide && !g->notice && g->target < 0 && g->p.tracked == Q_FEN && !drawing(g)) {
            int mark = nextExercise(g);
            const char *tip =
                mark == CUT_MARK && g->p.weapon != SWORD ? "Tap Left or Right to ready Sunsteel"
                : mark == CUT_MARK                       ? "Step close and hold X for three swings"
                : mark == GUARD_MARK ? g->bout.running ? "Tap L1 just before the hit, then X"
                                                       : "Hold L1 to block or tap B to dodge"
                : mark == AIM_MARK   ? "Step outside the gold ring and fire R2"
                : mark == SPARK_MARK ? "Aim at the Captain and cast with R1"
                                     : "Hourglass west   /   Tin Parade east";
#if defined(__APPLE__)
            if (TOUCH_UI) {
                touchStartPrompt(433);
                tip=mark==CUT_MARK && g->p.weapon!=SWORD ? "Choose Sword in Gear" :
                    mark==CUT_MARK ? "Hold Attack close for three cuts" :
                    mark==GUARD_MARK ? g->bout.running ? "Tap Guard, then Attack" : "Hold Guard or tap Dodge" :
                    mark==AIM_MARK ? "Step outside gold and tap Shoot" :
                    mark==SPARK_MARK ? "Aim at Clack and tap Cast" : "Hourglass west   /   Parade east";
            } else
#endif
            rect(85, 426, 470, 38, INK, 218);
            label(-320, 433, 0, CREAM, "%s", tip);
        }
    } else {
#if defined(__APPLE__)
        if (!heading)
#endif
        {
            rect(222, top + 32, 196, 6, 0x523048, 255);
            rect(222, top + 32, 196 * e->hp / def->hp, 6, e->stun ? TEAL : 0xe96452, 255);
        }
        // The same button does one thing with the shield up and one with it down.
        bool cold = frostOpponent(g, id);
        const char *does = NULL;
        if (cold && (g->shield || (!e->chill && foesNear(g, SIGHT_FOE) < 2))) {
            bool far = dist(e->x - g->p.x, e->z - g->p.z) > fanReach(id);
            does = far ? "Closer for Frost" : g->shield && g->target < 0 ? "A   Frost" : "L1 + A   Frost";
        } else if (g->target < 0 && !g->parade.active && foesNear(g, SIGHT_FOE) > 1)
            does = "A   Switch";
        if (knowsLull(&g->p) && g->p.weapon && !g->p.riding && !g->parade.active && nearTired(g) >= 0 &&
            !storyButton(g) && !canCool(g) && foesNear(g, 6))
            does = "L1 + A   Dot's song";
        int ice = glassCue(g, id);
        if (ice)
            does = ice == ROLL_ON_ICE ? "B   Ice step!" : "Ice   /   Wait...";
        // In the dark rooms the light matters more than anything else.
        if ((g->p.deep & KNOWS_GLOW) && g->p.weapon && !g->fight.glow && deepFoe(id) && !e->pulse &&
            (!TOUCH_UI || glowAvailable(g)))
            does = g->shield ? "Y   Glow" : "L1 + Y   Glow";
#if defined(__APPLE__)
        // Once the wave has passed, leave the spot empty until the
        // ring dies so a late jump cannot immediately switch targets.
        if (dimPulse) does = wave;
#endif
        // A chosen foe keeps its health strip. An attack by the other
        // two still gets an explicit warning, even with sound turned off.
        if (watchFoe(id) && g->reedWatch.calling && id != g->reedWatch.next) {
            int sender = g->reedWatch.next;
            does = sender == SOWER_FOE ? "Sower!   Sidestep" :
                   sender == WATTLE_FOE ? "Hammer!   L1 Guard" : "Hook!   L1 Guard";
        }
        if (slateFoe(id)) {
            const Enemy *ram = &g->enemy[RAM_FOE];
            if (id != RAM_FOE && ram->hp && (ram->wind || ram->drive))
                does = "Ram!   Step aside";
            else if (id != BELL_FOE && g->patrol.ringing)
                does = "Hit the bell!";
            else if (g->patrol.wall)
                does = "Lure into stone";
        }
        if (does) {
            Color tint=ice == ROLL_ON_ICE ? GOLD : ice ? 0xbdf3ff : does[4] == 'S' ? TEAL : strstr(does, "song") ? g->mana < lullCost(&g->p) ? MUTED : 0xffd9f0 : strstr(does, "Glow") ? g->mana < (float)GLOW_COST ? MUTED : 0xffe6a0 : g->mana < frostCost(&g->p) ? MUTED : 0xbdf3ff;
#if defined(__APPLE__)
            if (TOUCH_UI) dfOpponentCue(does,dimPulse ? GOLD : tint);
            else
#endif
            {
                rect(211, top + 52, 218, 28, INK, 210);
                label(-320, top + 55, 0, tint, "%s", does);
            }
        }
    }
#if defined(__APPLE__)
    if (heading) return;
#endif
    if (f->impactTime && f->lastTarget == id) {
        int rise = (33 - f->impactTime) / 6 - (g->parade.active ? 51 : 0);
        rect(438, top + 6 - rise, 184, 34, INK, 218);
        label(-530, top + 11 - rise, 0, TEAL, "%s    %d", name, f->amount);
    }
    if (e->wind)
        rect(211, top + 45, warningStrip(g, id), 4, GOLD, 255);
}
