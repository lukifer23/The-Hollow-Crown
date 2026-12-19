#include "game.h"

void impact(Game *g, float x, float z, float height, Color color, int strength) {
    Fight *f = &g->fight;
    f->sparks[f->spark] = (Impact){21, strength, x, z, height, color};
    f->spark = (f->spark + 1) % IMPACTS;
}

void fire(Game *g, int n, int weaponId, float x, float z, float yaw, float reach, int power) {
    for (int i = 0; i < PROJECTILES; i++) {
        Missile *b = &g->fight.shots[i];
        if (b->left > 0)
            continue;
        *b = (Missile){n, weaponId, power, x, z, sinf(yaw), cosf(yaw), reach};
        g->sound = weaponId == BOW ? LOOSE : MAGIC;
        return;
    }
}
static void strike(Game *g, int n, int id, int amount) {
    Enemy *e = g->enemy + n;
    const Encounter *foe = encounters + n;
    if (!hostile(g, n))
        return;
    e->hp -= amount;
    e->flash = 9;
    e->last = (Point){g->p.x, g->p.z};
    e->memory = 174;
    g->fight.conflict = 180;
    train(g, discipline(id), e->hp <= 0 ? 6 : 2);
    Color hit = id == STAFF ? 0x86ffff : id == BOW ? 0xffd480 : 0xfff3ad;
    impact(g, e->x, e->z, foe->kind == WARDEN ? 1.65f : 1.06f, hit, e->hp <= 0 ? 3 : 1);
    g->sound = STEEL;
    if (e->hp > 0)
        return;
    e->wind = e->wave = 0;
    Save *p = &g->p;
    p->flags |= foe->flag;
    p->cleared |= foe->bit;
    gainExperience(p, foe->xp);
    int reward = (int)fminf(9999 - p->gold, foe->coins);
    p->gold += reward;
    char line[72];
    snprintf(line, sizeof line, "%s stilled    +%d coins", foe->name, reward);
    note(g, line);
    g->save = 1;
    g->sound = CHIME;
}

void hurt(Game *g, int n, bool wave) {
    if (g->invul || g->p.hp <= 0)
        return;
    if (g->dodge || (wave && g->y >= .35f)) {
        train(g, DEFENSE, 5);
        g->sound = CHIME;
        return;
    }
    Enemy *e = g->enemy + n;
    const Species *s = species + encounters[n].kind;
    int loss = s->damage * (g->opt.mode + 1) / 2;
    if (g->shield && g->fight.parry) {
        e->stun = 60;
        e->wind = 0;
        e->state = RECOVER;
        train(g, DEFENSE, 6);
        g->sound = BELL;
        impact(g, g->p.x, g->p.z, 1.06, 0x8ffff6, 2);
        g->invul = 28;
        g->fight.parry = 0;
        note(g, "Perfect guard!");
        return;
    }
    if (g->shield) {
        loss /= 4;
        g->energy = fmaxf(0, g->energy - (12 - rank(&g->p, DEFENSE)));
        train(g, DEFENSE, 4);
        g->sound = STEEL;
        impact(g, g->p.x, g->p.z, 1.03, 0xffbd6b, 1);
    } else {
        float dx = g->p.x - e->x, dz = g->p.z - e->z;
        float k = .105f / fmaxf(.001f, dist(dx, dz));
        for (int j = 0; j < 5; j++)
            moveTraveler(g, dx * k, dz * k);
        g->sound = HURT;
    }
    if (g->p.riding) {
        dismount(g);
        note(g, "Rowan has stepped back to safety");
    }
    g->p.hp -= loss;
    g->invul = 48;
}

static void projectiles(Game *g) {
    Save *p = &g->p;
    for (int i = 0; i < PROJECTILES; i++) {
        Missile *b = &g->fight.shots[i];
        if (b->left <= 0)
            continue;
        float speed = b->owner >= 0 ? 7.54f : b->weapon == BOW ? 32.f : 21.f;
        float len = fminf(b->left, speed * DT);
        float x = b->x + b->dx * len, z = b->z + b->dz * len;
        if (!missileLine(p->area, b->x, b->z, x, z)) {
            impact(g, b->x, b->z, 1.19f, 0xffae55, 1);
            b->left = 0;
            continue;
        }
        b->x = x;
        b->z = z;
        b->left -= len;
        if (b->owner >= 0) {
            if (dist(x - p->x, z - p->z) < .571f && clear(p->area, x, z, p->x, p->z)) {
                hurt(g, b->owner, false);
                b->left = 0;
            }
            continue;
        }
        for (int j = 0; j < ENCOUNTERS; j++) {
            if (!hostile(g, j))
                continue;
            Enemy *e = g->enemy + j;
            if (dist(e->x - x, e->z - z) > species[encounters[j].kind].radius + .268f ||
                !clear(p->area, x, z, e->x, e->z))
                continue;
            strike(g, j, b->weapon, b->damage);
            b->left = 0;
            break;
        }
    }
}
static int aim(const Game *g, int id) {
    const Save *p = &g->p;
    float best = 1e4f;
    int index = -1;
    for (int i = 0; i < ENCOUNTERS; i++) {
        if (!hostile(g, i))
            continue;
        const Enemy *e = g->enemy + i;
        float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
        if (d > weapon(id)->reach + .6f)
            continue;
        float dot = (dx * sinf(p->yaw) + dz * cosf(p->yaw)) / fmaxf(.001f, d);
        if (dot < .19f && d > 3.5f)
            continue;
        float priority = d + 3.61f * (1 - dot);
        if (priority < best && (id == SWORD ? clear(p->area, p->x, p->z, e->x, e->z)
                                            : missileLine(p->area, p->x, p->z, e->x, e->z))) {
            best = priority;
            index = i;
        }
    }
    return index;
}
static void attack(Game *g, Cmd c) {
    Save *p = &g->p;
    if (g->cool)
        g->cool--;
    if (g->attack && --g->attack == 9) {
        int id = g->attackId;
        const Weapon *w = weapon(id);
        if (id != SWORD)
            fire(g, -1, id, p->x, p->z, g->face, w->reach, damage(g, id));
        else
            for (int i = 0; i < ENCOUNTERS; i++) {
                if (!hostile(g, i))
                    continue;
                Enemy *e = g->enemy + i;
                float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
                float dot = dx * sinf(g->face) + dz * cosf(g->face);
                if (d <= w->reach && (d < 1 || dot > d * .15f) &&
                    clear(p->area, p->x, p->z, e->x, e->z))
                    strike(g, i, id, damage(g, id));
            }
    }
    if (g->cool || g->dodge || g->shield || !(c.held & (X | R | SHOT)))
        return;
    int id = c.held & R ? STAFF : c.held & SHOT ? BOW : p->weapon;
    if (!p->weapon) {
        if (c.hit & (X | R | SHOT))
            note(g, "Ask Talla for equipment");
        return;
    }
    if (id == STAFF) {
        if (g->mana < spellCost(p)) {
            if (c.hit & (R | X))
                note(g, "Mana is recharging");
            return;
        }
        g->mana -= spellCost(p);
    }
    g->attackId = id;
    g->attack = 15;
    g->cool = weaponDelay(p, id);
    g->sound = id == SWORD ? SWEEP : RUSTLE;
    g->face = p->yaw;
    int index = g->opt.assist ? aim(g, id) : -1;
    if (index != -1) {
        Enemy *e = g->enemy + index;
        g->face = atan2f(e->x - p->x, e->z - p->z);
    }
}

bool combat(Game *g, Cmd c) {
    Save *p = &g->p;
    if (!outside(p->area) && p->area != VAULT)
        return true;
    Fight *f = &g->fight;
    f->focus = -1;
    f->searches = 0;
    for (int i = 0; i < IMPACTS; i++)
        if (f->sparks[i].life)
            --f->sparks[i].life;
    if (f->conflict)
        --f->conflict;
    if (f->parry)
        --f->parry;
    g->shield = (c.held & L) && g->energy >= 12 - rank(p, DEFENSE) && !g->attack && !g->dodge;
    if (g->shield && (c.hit & L))
        f->parry = g->opt.mode == 0 ? 18 : 10;
    if (!g->shield)
        f->parry = 0;
    attack(g, c);
    projectiles(g);
    float best = 1e4;
    for (int i = 0; i < ENCOUNTERS; i++) {
        if (!hostile(g, i))
            continue;
        Enemy *e = g->enemy + i;
        advanceEnemy(g, i);
        float d = dist(e->x - p->x, e->z - p->z);
        float weight = d - (e->wind ? 20 : 0) - (e->flash ? 3 : 0);
        if ((d < 13 || e->memory > 0) && weight < best) {
            best = weight;
            f->focus = i;
        }
    }
    if (p->hp > 0)
        return true;
    p->hp = 100;
    p->area = FIELD;
    p->x = 0;
    p->z = -5;
    p->yaw = 0;
    resume(g, *p);
    note(g, "Ivi brought you home. Bag safe.");
    g->save = 1;
    return false;
}
