#include "game.h"
int deadPercent(int index) {
    static const int sizes[] = {18, 24, 30, 10, 14};
    return sizes[(unsigned)index < COUNT(sizes) ? index : 0];
}
Point shapeStick(float x, float z, float dead) {
    float r = dist(x, z);
    if (r <= dead)
        return (Point){0};
    float k = clamp((r - dead) / (.94f - dead), 0, 1) / r;
    return (Point){x * k, z * k};
}
int ticks(double *acc, double dt) {
    *acc += dt;
    int n = 0;
    while (*acc >= 1. / 60 && n < 6) {
        n++;
        *acc -= 1. / 60;
    }
    if (*acc >= 1. / 60)
        *acc = fmod(*acc, 1. / 60);
    return n;
}
void note(Game *g, const char *s) {
    snprintf(g->msg, sizeof g->msg, "%s", s);
    g->notice = 145;
}
void resume(Game *g, Save p) {
    Settings opt = g->opt;
    int slot = g->slot;
    *g = (Game){.page = PLAY,
                .slot = slot,
                .opt = opt,
                .p = p,
                .pitch = .22f,
                .face = p.yaw,
                .energy = 100,
                .mana = 100,
                .target = -1,
                .tile = -1,
                .invul = 90,
                .enemy = {{4, 46, (p.flags & WOOD) ? 0 : 60, 0, 0, 0, 0},
                          {0, 7, (p.flags & BOSS) ? 0 : 145, 0, 0, 0, 0}}};
    g->target = nearest(g);
    follow(g);
    updateCamera(g, true);
}
void refreshSlots(Game *g) {
    for (int i = 0; i < 3; i++) {
        Save p = {0};
        g->slotState[i] = load(i, &p);
        g->slotArea[i] = p.area;
        g->slotLevel[i] = 1 + p.xp / 50;
    }
}
void init(Game *g) {
    *g = (Game){.opt = {.mode = 1,
                        .guide = 1,
                        .assist = 1,
                        .speed = 4,
                        .volume = 7,
                        .music = 6,
                        .effects = 8,
                        .res = 2}};
    options(&g->opt, false);
    resume(g, (Save){.z = -27, .hp = 100, .tea = 2});
    g->page = TITLE;
    refreshSlots(g);
}
void finishSave(Game *g) {
    if (!g->save)
        return;
    int mode = g->save;
    g->save = 0;
    if (writeSave(g->slot, &g->p)) {
        if (mode == 2) {
            g->page = TITLE;
            g->row = g->slot;
            g->notice = 0;
            refreshSlots(g);
        } else if (mode == 3)
            note(g, "Saved");
        else
            g->saved = 90;
    } else {
        note(g, "Save failed! Check storage.");
        g->page = PAUSE;
        g->row = 2;
    }
}
static void hatch(Game *g) {
    g->page = PLAY;
    g->p.flags |= HATCH;
    if (g->row == 0)
        g->p.flags |= COMPANION;
    gainExperience(&g->p, 25);
    note(g, g->row ? "Cinder flies to the village bell" : "Cinder joins you");
    g->save = 1;
    g->sound = CHIME;
}
static void menu(Game *g, Cmd c) {
    int h = c.hit;
    if (!h)
        return;
    g->sound = UI;
    if (g->page == PANTRY) {
        pantryInput(g, c);
        return;
    }
    if (g->page == NAMING) {
        handleFriends(g, c);
        return;
    }
    if (g->page == WEAVING) {
        loomInput(g, c);
        return;
    }
    if (g->page == SHOP) {
        trading(g, c);
        return;
    }
    if (g->page == SUPPLIES) {
        supplies(g, c);
        return;
    }
    if (g->page == BOOK || g->page == MAP) {
        journalInput(g, c);
        return;
    }
    int n = g->page == TITLE                             ? 4
            : (g->page == CREATE || g->page == DRESSING) ? 4
            : g->page == PAUSE                           ? 6
            : g->page == OPTIONS                         ? 13
            : g->page == CHOICE                          ? 2
                                                         : 1;
    int d = !!(h & DOWN) - !!(h & UP), lr = !!(h & RIGHT) - !!(h & LEFT);
    g->row = (g->row + d + n) % n;
    if (h & B) {
        if (g->page == TITLE)
            return;
        if (g->page == DRESSING) {
            dress(g, false);
            return;
        }
        if (g->page == CREATE) {
            g->page = TITLE;
            g->row = g->slot;
            refreshSlots(g);
            return;
        }
        if (g->page == OPTIONS || g->page == HELP || g->page == PAD_CHECK) {
            if (g->page == OPTIONS && !options(&g->opt, true))
                note(g, "Settings write failed");
            g->page = PAUSE;
            g->row = g->oldRow;
            return;
        }
        g->page = PLAY;
        return;
    }
    if (g->page == OPTIONS) {
        int *values[] = {&g->opt.mode,       &g->opt.guide,  &g->opt.assist,   &g->opt.speed,
                         &g->opt.invert,     &g->opt.volume, &g->opt.music,    &g->opt.effects,
                         &g->opt.res,        &g->opt.stats,  &g->opt.deadzone, &g->opt.steady,
                         &g->opt.firstPerson};
        int caps[] = {3, 2, 2, 9, 2, 11, 11, 11, 4, 2, 5, 2, 2};
        int *v = values[g->row], cap = caps[g->row];
        *v = (*v + cap + lr + !!(h & A)) % cap;
        updateCamera(g, true);
        return;
    }
    if (g->page == CREATE || g->page == DRESSING) {
        int *parts[] = {&g->p.coat, &g->p.style, &g->p.hair, &g->p.skin};
        int counts[] = {3, 3, 5, 5};
        int n = counts[g->row], *v = parts[g->row];
        *v = (*v + lr + n) % n;
        if (h & Y)
            g->showBack = !g->showBack;
    }
    if (!(h & A)) {
        if ((h & START) && g->page == PAUSE)
            g->page = PLAY;
        return;
    }
    switch (g->page) {
    case TITLE: {
        if (g->row == 3) {
            g->quit = 1;
            break;
        }
        g->slot = g->row;
        Save s;
        int r = load(g->slot, &s);
        if (r > 0) {
            resume(g, s);
            note(g, r == SLOT_RECOVERED ? "Backup recovered"
                    : r == SLOT_MOVED   ? "Moved to nearby safe ground"
                                        : "Welcome back");
        } else if (!r) {
            resume(g, (Save){.z = -27, .hp = 100, .tea = 2});
            g->page = CREATE;
            g->row = 0;
            g->notice = 0;
        } else
            note(g, "Protected file. Check saves.");
        break;
    }
    case CREATE:
        resume(g, g->p);
        g->save = 1;
        g->sound = BELL;
        note(g, "Brindlewick   /   The first sunrise in 300 years");
        break;
    case PAUSE:
        g->oldRow = g->row;
        switch (g->row) {
        case 0:
            g->page = PLAY;
            break;
        case 1:
            g->page = HELP;
            break;
        case 2:
            g->save = 3;
            break;
        case 3:
            g->page = OPTIONS;
            break;
        case 4:
            g->page = PAD_CHECK;
            break;
        case 5:
            g->save = 2;
            break;
        }
        g->row = 0;
        break;
    case DRESSING:
        dress(g, true);
        break;
    case CHOICE:
        hatch(g);
        break;
    case TALK:
        if (g->dialog == TRADER)
            openShop(g, g->p.fish ? SELL : BUY);
        else
            g->page = PLAY;
        break;
    }
}
static void combat(Game *g, Cmd c) {
    Save *p = &g->p;
    int a = p->area;
    if (a > VAULT)
        return;
    Enemy *e = &g->enemy[a];
    bool live = e->hp > 0 && (!a || p->puzzle == 3);
    float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz), k = fmaxf(.001f, d);
    bool sight = live && d < 19 && clear(a, p->x, p->z, e->x, e->z);
    g->shield = (c.held & L) && g->energy >= 12 - rank(p, DEFENSE) && !g->attack && !g->dodge;
    if (e->flash)
        e->flash--;
    if (g->cool)
        g->cool--;
    if (g->beam)
        g->beam--;
    if (g->attack)
        g->attack--;
    if (g->attack == 9) {
        int id = g->attackId; // attack ID latched at swing start
        const Weapon *w = weapon(id);
        float dot = (dx * sinf(g->face) + dz * cosf(g->face)) / k;
        bool hit = sight && d <= w->reach && (d < 1 || dot > (id == SWORD ? .15f : .93f));
        if (id != SWORD) {
            g->beam = 10;
            g->fromX = p->x;
            g->fromZ = p->z;
            g->boltX = hit ? e->x : p->x + sinf(g->face) * w->reach;
            g->boltZ = hit ? e->z : p->z + cosf(g->face) * w->reach;
            g->sound = MAGIC;
        }
        if (hit) {
            e->hp -= damage(g, id);
            e->flash = 10;
            train(g, discipline(id), e->hp <= 0 ? 6 : 2);
            g->sound = STEEL;
            if (e->hp <= 0) {
                p->flags |= a ? BOSS : WOOD;
                gainExperience(p, a ? 60 : 35);
                p->gold = clamp(p->gold + (a ? 18 : 8), 0, 9999);
                g->save = 1;
                g->sound = CHIME;
                note(g, a ? "Keeper stilled   +18 coins" : "Hound stilled   +8 coins");
                return;
            }
        }
    }
    if (!g->cool && !g->dodge && (c.held & (X | R | SHOT))) {
        int id = c.held & R ? STAFF : c.held & SHOT ? BOW : p->weapon;
        if (!p->weapon) {
            if (c.hit & (X | R | SHOT))
                note(g, "Ask Talla for equipment");
        } else if (id != STAFF || g->mana >= spellCost(p)) {
            if (id == STAFF)
                g->mana -= spellCost(p);
            g->attackId = id;
            g->attack = 15;
            g->cool = weaponDelay(p, id);
            g->sound = id == SWORD ? STEEL : UI;
            g->face = p->yaw;
            if (g->opt.assist && sight && d <= weapon(id)->reach + .6f)
                g->face = atan2f(dx, dz);
        }
    }
    if (!live)
        return;
    if (e->wait)
        e->wait--;
    // Below half health the guardian rings a widening shock wave.
    // A jump, dodge or guard can answer it. Never penetrate a column.
    float range = e->pulse ? 6.5f : a ? 3.6f : 2.5f;
    if (e->wind) {
        if (!--e->wind) {
            e->wait = e->pulse ? 78 : 50;
            g->sound = ROAR;
            if (d < range && sight && !g->invul && (g->dodge || (e->pulse && g->y >= .35f))) {
                train(g, DEFENSE, 5);
            } else if (d < range && sight && !g->invul) {
                int loss = (a ? 21 : 13) * (g->opt.mode + 1) / 2;
                if (g->shield) {
                    loss /= 4;
                    g->energy -= 12 - rank(p, DEFENSE);
                    train(g, DEFENSE, 4);
                    g->sound = STEEL;
                } else {
                    g->sound = HURT;
                    for (int i = 0; i < 5; i++)
                        moveTraveler(g, -dx * .10f / k, -dz * .10f / k);
                }
                p->hp -= loss;
                g->invul = 48;
                if (p->hp <= 0) {
                    p->hp = 100;
                    p->area = FIELD;
                    p->x = 0;
                    p->z = -5;
                    p->yaw = 0;
                    resume(g, *p);
                    note(g, "Ivi brought you home. Bag safe.");
                    g->save = 1;
                }
            }
        }
        return;
    }
    if (e->wait || e->flash)
        return;
    e->pulse = a && e->hp <= 80;
    if (sight && d < (e->pulse ? 6 : range - .55f)) {
        e->wind = e->pulse ? 72 : a ? 56 : 38;
        g->sound = ROAR;
    } else if (sight && d < (a ? 18 : 10)) {
        float v = (a ? 2.4f : 3.6f) * DT / k;
        slide(a, &e->x, &e->z, -dx * v, -dz * v, .35f);
    } else {
        float u = (a ? 0 : 4) + sinf(g->tick * .018f) * 1.6f - e->x, v = (a ? 7 : 46) - e->z;
        float m = fmaxf(1, dist(u, v));
        slide(a, &e->x, &e->z, u * DT / m, v * DT / m, .35f);
    }
}
void step(Game *g, Cmd c) {
    g->poseTime = (g->poseTime + 1) % 5184000;
    g->sound = 0;
    if (g->saved)
        g->saved--;
    if (g->respond)
        g->respond--;
    if (g->notice)
        g->notice--;
    if (g->page == ANGLING) {
        angleLine(g, c);
        return;
    }
    if (g->page == CHOICE && g->hatching) {
        if (c.hit & B) {
            g->hatching = 0;
            g->page = PLAY;
        } else if (c.hit & A)
            g->hatching = 0;
        else if (--g->hatching == 57)
            g->sound = CHIME;
        return;
    }
    if (g->page != PLAY) {
        menu(g, c);
        return;
    }
    Save *p = &g->p;
    if (c.hit & (START | SELECT)) {
        g->page = c.hit & START ? PAUSE : BOOK;
        g->bookTab = QUESTS;
        g->hint = 0;
        g->row = g->page == BOOK ? p->tracked : 0;
        g->notice = 0;
        return;
    }
    if (g->skillTimer)
        g->skillTimer--;
    if (g->foundTimer && !g->skillTimer)
        g->foundTimer--;
    g->tick = (g->tick + 1) % 5184000;
    p->clock = (p->clock + 1) % 51840;
    if (!p->clock)
        p->picked = p->harvest = 0;
    if (p->catchWait)
        p->catchWait--;
    if (p->crop && p->crop < 3601)
        p->crop++;
    if (g->tick % 1800 == 0)
        g->save = 1;
    if (!p->area && g->tick % 60 == 0) {
        float bell = dist(p->x + 3, p->z - 1);
        if (p->flags & BEACON && bell < 9 && p->hp < 100)
            p->hp++;
        if (watchesTown(p) && bell < 20) {
            if (p->hp < 100)
                p->hp = (int)fminf(p->hp + 2 + bond(p, BELLWING), 100);
            g->mana = fminf(100, g->mana + 18);
        }
    }
    if (g->tick % 683 == 0 && !p->area)
        g->sound = BIRD;
    if (g->invul)
        g->invul--;
    if (c.hit & UP) {
        p->yaw = g->face;
        g->pitch = .22f;
    }
    float s = .016f + .006f * g->opt.speed;
    p->yaw = remainderf(p->yaw + c.turn * s, 2 * PI);
    g->pitch = clamp(g->pitch + c.tilt * s * (g->opt.invert ? -1 : 1), -.25, .86);
    if ((c.hit & (LEFT | RIGHT)) && p->weapon) {
        p->weapon = 11 * (1 + (p->weapon / 11 + (c.hit & RIGHT ? 0 : 1)) % 3);
        g->sound = UI;
    }
    if (c.hit & DOWN)
        consume(g, quickItem(p));
    float x = c.x * cosf(p->yaw) + c.z * sinf(p->yaw), z = c.z * cosf(p->yaw) - c.x * sinf(p->yaw);
    float m = dist(x, z);
    if (m > 1) {
        x /= m;
        z /= m;
    }
    if ((c.hit & B) && g->energy >= 25 && !g->dodge && !g->attack) {
        g->energy -= 25;
        g->dodge = 16;
        g->dashX = m > .1f ? x : -sinf(p->yaw);
        g->dashZ = m > .1f ? z : -cosf(p->yaw);
    }
    if (g->energy >= 22 || !(c.held & SPRINT))
        g->tired = false;
    float v = 4.4f;
    if (g->dodge) {
        g->dodge--;
        v = 10;
        x = g->dashX;
        z = g->dashZ;
    } else if ((c.held & SPRINT) && m > .2f && g->energy > 1 && !g->tired) {
        v = 7.3f;
        g->energy -= .32f - .025f * rank(p, EXPLORING);
        if (g->energy <= 1)
            g->tired = true;
    } else
        g->energy = fminf(100, g->energy + .24f + (following(p, HARE) ? .033f * bond(p, HARE) : 0));
    g->mana = fminf(100, g->mana + .16f + (following(p, BELLWING) ? .014f * bond(p, BELLWING) : 0));
    if (!g->attack && m > .1f)
        g->face = atan2f(x, z);
    if (c.held & L)
        v *= .52f;
    if ((c.hit & Y) && g->y == 0)
        g->vy = 6;
    g->vy -= 17 * DT;
    g->y += g->vy * DT;
    if (g->y < 0)
        g->y = g->vy = 0;
    float ox = p->x, oz = p->z;
    moveTraveler(g, v * x * DT, v * z * DT);
    float len = dist(ox - p->x, oz - p->z);
    g->moving = len > .001f;
    float target = clamp(len * 60 * .176f, 0, 1.19f);
    g->stride += clamp(target - g->stride, -.245f, .19f);
    float w = g->walk;
    g->walk = fmodf(w + len * 3, 2 * PI);
    if (!g->y && sinf(g->walk) * sinf(w) < 0)
        g->sound = FOOT;
    if (g->pin && p->area == FIELD) {
        const Site *s = sites + landmarks[g->pin - 1].site;
        if (dist(s->x - p->x, s->z - p->z) < 2.5f)
            g->pin = 0;
    }
    chart(g);
    if (p->area == RILL)
        walkRill(g);
    combat(g, c);
    g->target = nearest(g);
    int previousArea = p->area;
    if ((c.hit & A) && g->target >= 0)
        interact(g, g->target);
    if (p->area != previousArea)
        g->target = nearest(g);
    follow(g);
    updateCamera(g, p->area != previousArea);
}
