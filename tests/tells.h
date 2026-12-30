#pragma once
#include "game.h"
#include "warning.h"

// One authored placement in isolation, with a stationary traveler facing
// the opponent across open floor. Group scripts still need their journeys.
static bool atRange(Game *g, int n, int mode, int res) {
    const Encounter *spot = encounters + n;
    *g = (Game){.page = PLAY, .target = -1, .energy = 100, .mana = 100, .pitch = .22f,
                .p = {.area = spot->area, .hp = 100, .puzzle = 3, .clock = 18000,
                      .flags = ARMED, .weapon = SWORD},
                .opt = {.assist = true, .mode = mode, .res = res}};
    g->fight.focus = n;
    if (spot->area == TOLL_CUT)
        g->p.lateCart = AVIS_HERE;
    if (spot->area == HARES_TURN) {
        g->p.turn = WOUND_HARES;
        g->hares.runner = n;
    }
    Enemy *e = g->enemy + n;
    *e = (Enemy){.x = spot->x, .z = spot->z, .hp = spot->hp, .memory = 168, .state = CHASE};
    if (n >= BOLT && n <= ROOK) {
        int act = n == ROOK ? ROOK_ACT : n == BOLT ? BOLT_ACT : KITES_ACT;
        int count = mode == 0 ? 5 : mode == 1 ? 3 : 2;
        g->parade = (Parade){.active = true, .act = act, .ribbons = count, .initial = count};
        e->toy = n;
        e->wait = n == CHIME_KITE ? 97 : 24;
    }
    for (int i = 0; i < 16; ++i) {
        float angle = PI * (1 + i / 8.f);
        g->p.x = e->x + 1.45f * sinf(angle);
        g->p.z = e->z + 1.45f * cosf(angle);
        if (!solid(g->p.area, g->p.x, g->p.z, .3f) && !behindLine(g, n) &&
            clear(g->p.area, g->p.x, g->p.z, e->x, e->z)) {
            e->yaw = angle;
            g->face = g->p.yaw = angle - PI;
            updateCamera(g, true);
            return hostile(g, n);
        }
    }
    return false;
}

static void fightTick(Game *t, Cmd c) {
    ++t->tick;
    ++t->poseTime;
    t->sound = 0;
    combat(t, c);
}

typedef struct {
    int wait, wind, sound, release, shots, direct, first, loss, guard, stamina, ribbons, held;
} FirstBlow;

typedef void (*CaptureBlow)(const Game *t, int n, const char *what);

// Run the actual combat tick. Other actors are absent, so the contact
// time is for this position only. A ring or missile can arrive well
// after the strip fills. Compare holding the shield with doing nothing.
static bool firstBlow(int n, int mode, int res, FirstBlow *result, CaptureBlow show) {
    static Game t, shield;
    *result = (FirstBlow){.first = -1};
    int kind = encounters[n].kind;
    if (!atRange(&t, n, mode, res))
        return false;
    Enemy *e = t.enemy + n;
    while (!e->wind && t.p.hp == 100 && result->wait < 300) {
        fightTick(&t, (Cmd){0});
        ++result->wait;
    }
    if (show)
        show(&t, n, "call");
    if (!e->wind)
        return kind == OLD_CORD && t.p.hp == 100 && !e->attacks;
    if (kind == OLD_CORD || !t.sound || t.p.hp != 100)
        return false;
    result->wind = e->wind;
    result->sound = t.sound;
    shield = t;
    int last = -1;
    ShotPlan plan = {0};
    for (int left = e->wind; left > 0; --left) {
        if (t.p.hp != 100 || shield.p.hp != 100 || e->wind != left)
            return false;
        int width = warningStrip(&t, n);
        if (width < last || width > 218)
            return false;
        last = width;
        if (show && left == result->wind / 2)
            show(&t, n, "middle");
        if (left == 1) {
            if (show)
                show(&t, n, "last");
            plan = shotPlan(n, e, mode);
        }
        fightTick(&t, (Cmd){0});
        fightTick(&shield, (Cmd){.held = L, .hit = left == result->wind ? L : 0});
    }
    result->direct = 100 - t.p.hp;
    result->release = t.sound;
    if (e->wind || warningStrip(&t, n) != -1)
        return false;
    if (show)
        show(&t, n, "release");
    // A returning lid has a separate silhouette, trajectory and clock.
    for (int i = 0; i < PROJECTILES; ++i) {
        const Missile *b = &t.fight.shots[i];
        if (b->left <= 0 || b->owner != n || kind == BIG_COPPER)
            continue;
        int j = result->shots++;
        if (j >= plan.count || b->left != plan.reach || b->damage != plan.damage ||
            fabsf(b->dx - sinf(plan.angle[j])) > .00001f || fabsf(b->dz - cosf(plan.angle[j])) > .00001f)
            return false;
    }
    if (plan.count != result->shots)
        return false;
    if (result->direct)
        result->first = 0;
    // Allow a long-range kite to finish its first shot. Never include
    // a second attack in the same sample.
    for (int i = 1; i <= 80; ++i) {
        if (i > 36) {
            bool airborne = false;
            for (int k = 0; k < PROJECTILES; ++k) {
                const Missile *b = &t.fight.shots[k];
                airborne |= b->owner == n && b->left > 0;
            }
            if (!airborne || e->wind || result->first >= 0)
                break;
        }
        fightTick(&t, (Cmd){0});
        fightTick(&shield, (Cmd){.held = L});
        if (result->first < 0 && (t.p.hp < 100 || t.parade.ribbons < t.parade.initial))
            result->first = i;
        if (show && i == 7)
            show(&t, n, "after");
    }
    result->loss = 100 - t.p.hp;
    result->guard = 100 - shield.p.hp;
    result->stamina = 100 - shield.energy;
    result->ribbons = t.parade.initial - t.parade.ribbons;
    result->held = shield.parade.initial - shield.parade.ribbons;
    return true;
}
