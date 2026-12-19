#include "game.h"

// Animation and gameplay share these clocks. Contact and through are the
// inclusive hit window at 60 Hz. Projectiles release once at contact.
const Technique forms[FORMS] = {
    [SWEEP_OUT] = {"Crosscut", 22, 7, 11, 0}, [SWEEP_BACK] = {"Return cut", 19, 6, 10, 3},
    [SUNFALL] = {"Sunfall", 29, 12, 16, 12},  [RIPOSTE] = {"Riposte", 23, 5, 9, 17},
    [DRAW_BOW] = {"Draw", 27, 15, 15, 0},     [KINDLE] = {"Kindle", 30, 13, 13, 0},
};
_Static_assert(ENCOUNTERS <= 32, "a bit for each enemy hit by one swing");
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

static void faceTarget(Game *g, int id, bool first) {
    float target = g->p.yaw;
    int n = g->opt.assist ? aim(g, id) : -1;
    if (n >= 0) {
        const Enemy *e = g->enemy + n;
        target = atan2f(e->x - g->p.x, e->z - g->p.z);
    }
    float delta = remainderf(target - g->face, 2 * PI);
    // Turn during anticipation. Once the blade is moving, don't snap to
    // another target even when the initial target has fallen.
    float limit = first ? .84f : .54f;
    g->face = remainderf(g->face + clamp(delta, -limit, limit), 2 * PI);
}

static void sweep(Game *g, int age) {
    Save *p = &g->p;
    Sequence *a = &g->fight.action;
    const Technique *move = forms + a->form;
    float forward = cosf(g->face), side = sinf(g->face);
    float t = (float)(age - move->contact) / (move->through - move->contact);
    float angle = (1 - 2 * t) * (a->form == SWEEP_OUT ? 1.07f : a->form == SWEEP_BACK ? -1.07f : 0);
    float radius = weapon(SWORD)->reach;
    float extent = a->form == SUNFALL ? .84f : a->form == RIPOSTE ? .67f : .72f;
    for (int i = 0; i < ENCOUNTERS; ++i) {
        if (a->struck & (1u << i) || !hostile(g, i))
            continue;
        Enemy *e = &g->enemy[i];
        float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
        if (d > radius)
            continue;
        float bearing = atan2f(dx * forward - dz * side, dx * side + dz * forward);
        float arc = extent + .34f / fmaxf(.6f, d);
        if (fabsf(bearing - angle) > arc || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        a->struck |= 1u << i;
        strike(g, i, SWORD, damage(g, SWORD) + move->bonus);
        if (e->hp > 0 && (a->form == SUNFALL || a->form == RIPOSTE) &&
            encounters[i].kind != WARDEN) {
            e->stun = (int)fmaxf(e->stun, 24);
            e->state = RECOVER;
            e->wind = 0;
        }
    }
}

static void playMove(Game *g) {
    Sequence *a = &g->fight.action;
    const Technique *move = forms + a->form;
    const Weapon *w = weapon(g->attackId);
    int age = move->duration - --g->attack;
    if (age < move->contact)
        faceTarget(g, w->id, false);
    if (age < move->contact || age > move->through)
        return;
    if (w->id == SWORD)
        sweep(g, age);
    else if (age == move->contact)
        fire(g, -1, w->id, g->p.x, g->p.z, g->face, w->reach, damage(g, w->id));
}

static int binding(const Save *p, unsigned buttons) {
    return buttons & R ? STAFF : buttons & SHOT ? BOW : buttons & X ? p->weapon : 0;
}

static void begin(Game *g, int id, bool reply) {
    Sequence *a = &g->fight.action;
    int form = id == STAFF ? KINDLE
               : id == BOW ? DRAW_BOW
               : reply     ? RIPOSTE
               : a->window ? a->next
                           : SWEEP_OUT;
    // The counters already advanced this tick. Start exactly at the
    // shoulder and grip position visible on the preceding frame.
    a->fromWindow = a->poised && (form == SWEEP_BACK || form == SUNFALL) ? a->window + 1 : 0;
    a->poised = form == SWEEP_OUT || form == SWEEP_BACK;
    a->form = form;
    a->struck = 0;
    a->queued = a->counter = a->buffer = 0;
    g->attackId = id;
    g->attack = forms[form].duration;
    g->cool = weaponDelay(&g->p, id);
    if (form == SWEEP_BACK)
        g->cool -= 4;
    if (form == SUNFALL)
        g->cool += 9;
    if (form == SWEEP_OUT || form == SWEEP_BACK) {
        a->window = g->cool + CHAIN_TICKS;
        a->next = form == SWEEP_OUT ? SWEEP_BACK : SUNFALL;
    } else
        a->window = 0;
    g->sound = id == SWORD ? SWEEP : RUSTLE;
    g->shield = g->fight.parry = 0;
    faceTarget(g, id, true);
}

void attackStep(Game *g, Cmd c) {
    Sequence *a = &g->fight.action;
    Save *p = &g->p;
    if (g->cool)
        --g->cool;
    if (g->attack)
        playMove(g);
    if (a->window)
        --a->window;
    if (!a->window || g->shield || g->dodge || p->weapon != SWORD)
        a->poised = false;
    if (a->counter)
        --a->counter;
    if (a->buffer && !--a->buffer)
        a->queued = 0;
    if (p->riding) {
        *a = (Sequence){0};
        return;
    }
    const unsigned actions = X | SHOT | R;
    if (!p->weapon) {
        if (c.hit & actions)
            note(g, "Ask Talla for equipment");
        return;
    }
    // A press at the end of the swing or a roll survives until the next
    // opening. Holding the button is enough to repeat a full sequence.
    bool reply = a->counter && ((c.held | c.hit) & X);
    if (c.hit & actions) {
        a->queued = reply ? SWORD : binding(p, c.hit);
        a->buffer = 12;
    }
    if (g->dodge || g->attack || (g->shield && !reply)) {
        if (g->shield)
            a->buffer = a->queued = 0;
        return;
    }
    if (g->cool && !reply)
        return;
    int id = reply ? SWORD : a->queued ? a->queued : binding(p, c.held);
    if (!id)
        return;
    if (id == STAFF) {
        if (g->mana < spellCost(p)) {
            if (c.hit & (X | R))
                note(g, "Mana is recharging");
            a->buffer = a->queued = 0;
            return;
        }
        g->mana -= spellCost(p);
    }
    begin(g, id, reply);
}

// The journal's lesson runs on its own clock. No live attack, resource or
// position is advanced while a player studies a move.
void moveGuide(Game *g, Cmd c) {
    int h = c.hit, n = FORMS + 1;
    float rotation = .056f * clamp(c.turn, -1, 1);
    rotation += .052f * (!!(c.held & R) - !!(c.held & L));
    if (h & (L | R))
        rotation += .156f * (!!(h & R) - !!(h & L));
    g->spin = remainderf(g->spin + rotation, 2 * PI);
    if (h & (B | SELECT | START)) {
        g->spin = 0;
        g->page = h & (SELECT | START) ? PLAY : BOOK;
        g->sound = UI;
        return;
    }
    if (h & Y) {
        g->lesson.slow = !g->lesson.slow;
        g->sound = UI;
    }
    int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (d || (h & (A | X))) {
        g->lesson.form = (g->lesson.form + d + n) % n;
        g->lesson.time = 0;
        g->sound = UI;
        return;
    }
    int form = g->lesson.form;
    const Technique *move = forms + (form == FORMS ? SWEEP_OUT : form);
    int old = g->lesson.time / 3;
    g->lesson.time += g->lesson.slow ? 1 : 3;
    if (g->lesson.time >= (move->duration + 33) * 3)
        g->lesson.time = 0;
    if (g->lesson.time / 3 == move->contact && old != move->contact)
        g->sound = form == KINDLE     ? MAGIC
                   : form == DRAW_BOW ? LOOSE
                   : form == FORMS    ? STEEL
                                      : SWEEP;
}
