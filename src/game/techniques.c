#include "fieldcraft.h"
#include "game.h"
#include "roster.h"

// Animation and gameplay share these clocks. Contact and through are the
// inclusive hit window at 60 Hz. Projectiles release once at contact.
const Technique forms[FORMS] = {
    [SWEEP_OUT] = {"Crosscut", 22, 7, 11, 0},
    [SWEEP_BACK] = {"Return cut", 19, 6, 10, 3},
    [SUNFALL] = {"Sunfall", 29, 12, 16, 12},
    [RIPOSTE] = {"Riposte", 23, 5, 9, 17},
    [DRAW_BOW] = {"Draw", 27, 15, 15, 0},
    [KINDLE] = {"Kindle", 30, 13, 13, 0},
    [SLIPCUT] = {"Slipcut", 26, 8, 12, 8},
    [MEND] = {"Hearthfire", 38, 17, 17, 0},
    [SWING_BELL] = {"Half swing", 37, 14, 20, 0},
    [GREAT_TOLL] = {"Great Toll", 60, 34, 45, 21},
    [SUNWHEEL] = {"Sunwheel", 44, 11, 27, 10},
    [STARWEAVE] = {"Starweave", 56, WEAVE_CAST, WEAVE_LAST, 12},
    [KESTREL] = {"Kestrel", 40, DIVE_LAND, DIVE_LAND + 5, 10},
    [SUNSTRING] = {"Sunstring", 56, TAUT + 1, TAUT + 1, 30},
    [GLOW_RING] = {"Glow", 34, GLOW_CONTACT, GLOW_CONTACT, 0},
    [FROST_FAN] = {"Frost", 34, FROST_CONTACT, FROST_CONTACT, 0},
    [LULL_SONG] = {"Lull", 44, LULL_CONTACT, LULL_CONTACT, 0},
};
int formWeapon(int f) {
    return f == SWING_BELL || f == GREAT_TOLL           ? MAUL
           : f == KINDLE || f == MEND || f == STARWEAVE || f == FROST_FAN || f == GLOW_RING || f == LULL_SONG ? STAFF
           : f == DRAW_BOW || f == SUNSTRING            ? BOW
                                                        : SWORD;
}
int assistedTarget(const Game *g, int id) {
    const Weapon *w = weapon(id);
    if (!w || !g->opt.assist)
        return -1;
    if (id == BOW && drawing(g))
        return bowTarget(g);
    const Save *p = &g->p;
    int picked = g->fight.chosen - 1;
    if (hostile(g, picked)) {
        const Enemy *e = g->enemy + picked;
        if (dist(e->x - p->x, e->z - p->z) <= weaponReach(p, id) + .6f &&
            (id == SWORD || id == MAUL ? clear(p->area, p->x, p->z, e->x, e->z)
                                       : missileLine(p->area, p->x, p->z, e->x, e->z)))
            return picked;
    }
    float best = 1e4f;
    int index = -1;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (!hostile(g, i))
            continue;
        const Enemy *e = g->enemy + i;
        float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
        if (d > weaponReach(p, id) + .6f)
            continue;
        float dot = (dx * sinf(p->yaw) + dz * cosf(p->yaw)) / fmaxf(.001f, d);
        if (dot < .19f && d > 3.5f)
            continue;
        float priority = d + 3.61f * (1 - dot);
        if (priority < best &&
            (id == SWORD || id == MAUL ? clear(p->area, p->x, p->z, e->x, e->z)
                                       : missileLine(p->area, p->x, p->z, e->x, e->z))) {
            best = priority;
            index = i;
        }
    }
    return index;
}

static void faceTarget(Game *g, int id, bool first) {
    float target = g->p.yaw;
    int n = assistedTarget(g, id);
    if (n >= 0) {
        const Enemy *e = g->enemy + n;
        target = atan2f(e->x - g->p.x, e->z - g->p.z);
    }
    if (n < 0 && id == BOW && drawing(g)) {
        const Signal *s = signalAim(g);
        if (s)
            target = atan2f(s->vane.x - g->p.x, s->vane.z - g->p.z);
    }
    float delta = remainderf(target - g->face, 2 * PI);
    // Turn during anticipation. Once the blade is moving, don't snap to
    // another target even when the initial target has fallen.
    float limit = g->fight.action.form == KESTREL ? .235f : first ? .84f : .54f;
    g->face = remainderf(g->face + clamp(delta, -limit, limit), 2 * PI);
}

// The traveler winds right, turns around one planted toe, then catches
// the weight on the free leg. The lens and movement heading stay level.
// Slower at each end, with continuous angular speed through both keys.
float wheelSpin(float age) {
    const Technique *m = forms + SUNWHEEL;
    float u = clamp((age - m->contact) / (m->through - m->contact), 0, 1);
    float wind = clamp(age / m->contact, 0, 1);
    float land = clamp((WHEEL_LAND - age) / (WHEEL_LAND - (float)m->through), 0, 1);
    float omega = 2 * PI * .578f / (m->through - m->contact);
    return -2 * PI * u * (.578f + .422f * u * (3 - 2 * u)) +
           omega * (m->contact * wind * wind * (1 - wind) -
                    (WHEEL_LAND - m->through) * land * land * (1 - land));
}

static bool inArc(float angle, float extent, float d, float bearing) {
    float arc = extent + .34f / fmaxf(.6f, d);
    return fabsf(remainderf(bearing - angle, 2 * PI)) <= arc;
}

// Catch a moving spark only where the edge is passing. The backswing
// and follow-through provide no protection.
bool clipSpark(const Game *g, float x, float z) {
    if (!g->attack || g->fight.action.form != SUNWHEEL)
        return false;
    const Technique *m = forms + SUNWHEEL;
    int age = m->duration - g->attack;
    if (age < m->contact || age > m->through)
        return false;
    const Save *p = &g->p;
    float dx = x - p->x, dz = z - p->z, d = dist(dx, dz);
    return d <= weaponReach(p, SWORD) && d >= .44f &&
           inArc(WHEEL_EDGE + wheelSpin(age), .384f, d, atan2f(dx, dz) - g->face) &&
           missileLine(p->area, p->x, p->z, x, z);
}

static void sweep(Game *g, int age) {
    Save *p = &g->p;
    Sequence *a = &g->fight.action;
    const Technique *move = forms + a->form;
    float forward = cosf(g->face), side = sinf(g->face);
    float t = (float)(age - move->contact) / (move->through - move->contact);
    float angle = a->form == KESTREL      ? 1.18f - 2.31f * t
                  : a->form == SUNWHEEL   ? WHEEL_EDGE + wheelSpin(age)
                  : a->form == SWING_BELL ? swingAngle(age)
                                          : (1 - 2 * t) * (a->form == SWEEP_OUT    ? 1.07f
                                                           : a->form == SWEEP_BACK ? -1.07f
                                                           : a->form == SLIPCUT    ? .71f
                                                                                   : 0);
    int id = g->attackId;
    float radius = weaponReach(p, id);
    bool other = holds(p, id);
    bool first = !a->struck; // One cut spends everything the blade kept
    int kept = id == SWORD ? keptPower(g) : 0;
    float extent = a->form == SUNWHEEL  ? .318f
                   : a->form == SUNFALL ? .84f
                   : a->form == RIPOSTE ? .67f
                                        : other && id == SWORD ? .46f : .72f; // A point, not an edge
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if ((a->struck & foe(i)) || !hostile(g, i))
            continue;
        Enemy *e = &g->enemy[i];
        float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
        if (d > radius ||
            g->y > (is(encounters[i].kind, ROOTED) || i == ROOK || i == VESPER ? 2.02f : 1.2f))
            continue;
        float bearing = atan2f(dx * forward - dz * side, dx * side + dz * forward);
        if (!inArc(angle, extent, d, bearing) || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        int before = e->hp;
        bool firstCut = a->form == SLIPCUT && !a->struck;
        a->struck |= foe(i);
        bool crest = a->form == KESTREL && a->dive.crest;
        strike(g, i, id, damage(g, id) + move->bonus + (crest ? CREST_BONUS : 0) + kept);
        if (kept && e->hp > 0 && g->fight.kept == KEPT_MOST && i != CAPTAIN && i != ROOK && i != VESPER && !bigFoe(i))
            staggered(g, i, 46);
        // Pay once at most, even if a sweep catches the whole group.
        if (firstCut && e->hp < before) {
            float back = fminf(.5f * a->rollPaid, slipReturn(wornDepth(p, BLADES)));
            g->energy = fminf(100, g->energy + back);
        }
        if (e->hp > 0 && (a->form == SUNFALL || a->form == RIPOSTE || crest) &&
            !is(encounters[i].kind, ROOTED) && i != ROOK &&
            i != VESPER) {
            if (i != CAPTAIN) {
                // A solid hit carries a little momentum after the edge passes.
                float j = (crest ? .688f : .348f) / fmaxf(.01f, d);
                e->shove = (Point){dx * j, dz * j};
                e->stagger = 10;
            }
            e->stun = (int)fmaxf(e->stun, 24);
            e->state = RECOVER;
            e->wind = 0;
        }
        // Small foes hear the bell for a while. A pan's a good deal closer to the ear.
        if (e->hp > 0 && a->form == SWING_BELL && i != CAPTAIN && i != ROOK && i != VESPER && !bigFoe(i) && encounters[i].kind != WARDEN &&
            !is(encounters[i].kind, ROOTED) && staggered(g, i, other ? 34 : 20) && other && !g->notice)
            note(g, "Dong!");
    }
    if (kept && first && a->struck) {
        g->fight.kept = g->fight.keptFor = 0;
        impact(g, p->x + 1.4f * side, p->z + 1.4f * forward, 1.1f, 0xffc870, 3);
        g->sound = BELL;
    }
}

// The low approach is a real, collision-tested step. Hold the
// heading during the push so a missed cut cannot turn in place.
static void advanceCut(Game *g, int age) {
    static const float travel[] = {.068f, .167f, .255f, .262f, .197f, .116f, .048f};
    int n = age - 3;
    if ((unsigned)n < COUNT(travel))
        moveTraveler(g, sinf(g->face) * travel[n], cosf(g->face) * travel[n]);
}

// The bottom of a frying pan is the best shield anybody ever ate an egg out of.
static void batAway(Game *g, int age) {
    const Save *p = &g->p;
    for (int i = 0; i < PROJECTILES; i++) {
        Missile *b = g->fight.shots + i;
        float dx = b->x - p->x, dz = b->z - p->z, d = dist(dx, dz);
        if (b->left <= 0 || b->owner < 0 || d > 2.7f || !inArc(swingAngle(age), .8f, d, atan2f(dx, dz) - g->face) || !missileLine(p->area, p->x, p->z, b->x, b->z))
            continue;
        float x = -b->dx, z = -b->dz;
        if (hostile(g, b->owner)) {
            const Enemy *e = g->enemy + b->owner;
            float far = fmaxf(.001f, dist(e->x - b->x, e->z - b->z));
            x = (e->x - b->x) / far, z = (e->z - b->z) / far;
        }
        *b = (Missile){.owner = -1, .weapon = STAFF, .damage = 24, .x = b->x, .z = b->z, .dx = x, .dz = z, .left = 20, .reflected = true, .origin = {b->x, b->z}};
        impact(g, b->x, b->z, MISSILE_HEIGHT, 0xffd66e, 2);
        note(g, "Dong!   /   Return to sender");
        g->sound = PAN_DONG;
    }
}
// Dame Pipkin never waited for anybody to come to her.
static void stepIn(Game *g, int age) {
    static const float travel[] = {.05f, .13f, .16f, .12f, .06f};
    int n = age - 3, at = assistedTarget(g, SWORD);
    if (at >= 0 && dist(g->enemy[at].x - g->p.x, g->enemy[at].z - g->p.z) < 1.5f)
        return;
    if ((unsigned)n < COUNT(travel) && !g->y)
        moveTraveler(g, sinf(g->face) * travel[n], cosf(g->face) * travel[n]);
}

static void playMove(Game *g) {
    Sequence *a = &g->fight.action;
    const Technique *move = forms + a->form;
    const Weapon *w = weapon(g->attackId);
    int age = move->duration - --g->attack;
    if (a->form == KESTREL) {
        // Let aim help settle during the gather. Commit before the descent.
        if (age <= 4 && g->opt.assist && assistedTarget(g, SWORD) >= 0)
            faceTarget(g, SWORD, false);
        if (age == DIVE_LAND - 4)
            g->sound = WHIRL;
        if (age == DIVE_LAND)
            g->sound = DIVE_TOUCH;
        if (age >= move->contact && age <= move->through && !g->y)
            sweep(g, age);
        return;
    }
    if (a->form == MEND) {
        if (age == move->contact) {
            int gain = (int)fminf(100 - g->p.hp, HEAL_AMOUNT);
            g->p.hp += gain;
            g->fight.healing = 38;
            g->sound = CHIME;
            g->save = 1;
            char line[64];
            snprintf(line, sizeof line, "Hearthfire   +%d health", gain);
            note(g, line);
        }
        return;
    }
    if (a->form == SUNWHEEL && age == move->contact - 2)
        g->sound = WHIRL;
    if (a->form == SUNWHEEL && age == WHEEL_LAND - 3)
        g->sound = FOOT;
    if (a->form == SWING_BELL && age == 11)
        g->sound = WEIGHT;
    if (a->form == GREAT_TOLL && age == NOTE_CLOSE + 1)
        g->sound = WEIGHT;
    if (age < move->contact && a->form != SUNWHEEL && (a->form != SLIPCUT || age <= 3) &&
        (a->form != GREAT_TOLL || age <= NOTE_CLOSE))
        faceTarget(g, w->id, false);
    if (a->form == SLIPCUT)
        advanceCut(g, age);
    if (a->form == SWEEP_OUT && holds(&g->p, SWORD))
        stepIn(g, age);
    if ((a->form == SWING_BELL || a->form == GREAT_TOLL) && age == move->contact)
        askProps(g, ASKS_RING, 3.2f);
    if (age < move->contact || age > move->through)
        return;
    if (a->form == FROST_FAN)
        frostSpell(g);
    else if (a->form == GLOW_RING)
        glowSpell(g);
    else if (a->form == LULL_SONG)
        lullSpell(g);
    else if (a->form == STARWEAVE)
        weaveSpell(g, age);
    else if (a->form == GREAT_TOLL)
        toll(g, age);
    else if (w->id == SWORD || w->id == MAUL) {
        if (a->form == SWING_BELL && holds(&g->p, MAUL)) {
            if (age == move->contact)
                g->sound = PAN_DONG;
            batAway(g, age);
        }
        sweep(g, age);
    }
    else if (age == move->contact) {
        int bonus = a->form == SUNSTRING ? a->tension * move->bonus / STRING_POWER : 0;
        float range = a->form == SUNSTRING ? arrowReach(g) : w->reach;
        if (w->id == STAFF)
            range = weaponReach(&g->p, STAFF);
        fire(g, -1, w->id, g->p.x, g->p.z, g->face, range, damage(g, w->id) + bonus);
    }
}

static int binding(const Save *p, unsigned buttons) {
    return buttons & R ? STAFF : buttons & SHOT ? BOW : buttons & X ? p->weapon : 0;
}

static void begin(Game *g, int id, int form) {
    Sequence *a = &g->fight.action;
    // The counters already advanced this tick. Start exactly at the
    // shoulder and grip position visible on the preceding frame.
    a->fromWindow = a->poised && (form == SWEEP_BACK || form == SUNFALL) ? a->window + 1 : 0;
    a->poised = form == SWEEP_OUT || form == SWEEP_BACK;
    a->form = form;
    a->struck = 0;
    a->tension = 0;
    a->pullTicks = 0;
    a->released = a->clearNote = false;
    a->queued = a->counter = a->buffer = a->slip = 0;
    g->fight.glide = 0;
    g->attackId = id;
    g->attack = forms[form].duration;
    g->cool = weaponDelay(&g->p, id);
    if (form == KESTREL) {
        a->dive = (Dive){g->y, clamp(.21f * g->vy + .45f, -.2f, 1.42f), atCrest(g)};
        g->cool = 43;
        g->gait.queueJump = g->gait.updraft = 0;
        g->gait.gliding = false;
        g->gait.folded = true;
    }
    if (form == STARWEAVE) {
        a->stars = (StarPath){.power = damage(g, STAFF) + forms[form].bonus};
        g->cool = 67;
    }
    if (form == MEND || form == SUNWHEEL)
        g->cool = 51;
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
    if (form == KESTREL) {
        if (g->opt.assist && assistedTarget(g, id) >= 0)
            faceTarget(g, id, true);
        g->sound = a->dive.crest ? DIVE_CALL : RUSTLE;
    } else if (form == SUNWHEEL)
        g->sound = RUSTLE;
    else if (form != MEND)
        faceTarget(g, id, true);
}

void attackStep(Game *g, Cmd c) {
    Sequence *a = &g->fight.action;
    Save *p = &g->p;
    if (!(c.held & SHOT) || (c.hit & SHOT))
        g->fight.lowerTrigger = false;
    if (g->fight.lowerTrigger)
        c.held &= ~SHOT;
    if (g->cool)
        --g->cool;
    if (g->attack && g->attackId == MAUL)
        liftMaul(g, c);
    if (drawing(g) && drawBow(g, c)) {
        faceTarget(g, BOW, false);
        return;
    }
    if (g->attack)
        playMove(g);
    if (a->window)
        --a->window;
    if (!a->window || g->shield || g->dodge || p->weapon != SWORD)
        a->poised = false;
    if (a->counter)
        --a->counter;
    if (g->fight.glide) {
        if (g->y || p->riding || !styleReady(p, GLASS_WALKER))
            g->fight.glide = 0;
        else
            --g->fight.glide;
    }
    if (a->slip)
        --a->slip;
    if (g->dodge || g->y || p->weapon != SWORD || !bears(p, SLIP_EDGE))
        a->slip = 0;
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
    if ((c.held & L) && (c.hit & SHOT)) {
        if (!g->attack && !g->cool && !g->dodge)
            begin(g, BOW, SUNSTRING);
        return;
    }
    if (g->fight.askGlow) {
        g->fight.askGlow = false;
        a->buffer = a->queued = 0;
        if (g->mana < GLOW_COST)
            note(g, "Glow needs 16 mana");
        else if (!g->attack && !g->cool && !g->dodge) {
            g->mana -= GLOW_COST;
            begin(g, STAFF, GLOW_RING);
        }
        return;
    }
    if (g->fight.askLull) {
        g->fight.askLull = false;
        a->buffer = a->queued = 0;
        if (g->mana < lullCost(p))
            note(g, lullCost(p) < LULL_COST ? "Dot's song needs 9 mana" : "Dot's song needs 14 mana");
        else if (!g->attack && !g->cool && !g->dodge && !g->y) {
            g->mana -= lullCost(p);
            begin(g, STAFF, LULL_SONG);
        }
        return;
    }
    if (g->fight.askFrost) {
        g->fight.askFrost = false;
        a->buffer = a->queued = 0;
        if (g->mana < frostCost(p))
            note(g, frostCost(p) < FROST_COST ? "Frost needs 9 mana" : "Frost needs 14 mana");
        else if (!g->attack && !g->cool && !g->dodge && !g->y) {
            // A cold breath may find only air. Pay on contact.
            begin(g, STAFF, FROST_FAN);
        } else
            note(g, "Frost   /   Wait for your feet to settle");
        return;
    }
    if ((c.held & L) && (c.hit & R) && bears(p, HEARTHFIRE)) {
        a->buffer = a->queued = 0;
        int cost = mendPrice(markDepth(p, SORCERY));
        if (p->hp == 100)
            note(g, "Health is full");
        else if (g->mana < cost) {
            char line[48];
            snprintf(line, sizeof line, "Hearthfire needs %d mana", cost);
            note(g, line);
        } else if (!g->shield || g->cool)
            note(g, "Wait until you can guard");
        else {
            g->mana -= cost;
            begin(g, STAFF, MEND);
        }
        return;
    }
    bool reply = a->counter && ((c.held | c.hit) & X);
    if (!reply && !g->attack && !g->dodge && (c.held & L) && (c.hit & X) && p->weapon == STAFF) {
        a->queued = a->buffer = 0;
        int price = spellCost(p) + WEAVE_EXTRA;
        if (rank(p, SORCERY) < 2)
            note(g, "Reach Magic rank 2 for Starweave");
        else if (g->mana < price) {
            char msg[48];
            snprintf(msg, sizeof msg, "Starweave needs %d mana", price);
            note(g, msg);
        } else if (g->y || g->cool)
            note(g, "Wait for your feet to settle");
        else {
            g->mana -= price;
            begin(g, STAFF, STARWEAVE);
        }
        return;
    }
    if (!reply && !g->attack && !g->dodge && (c.held & L) && (c.hit & X) && p->weapon == SWORD) {
        a->queued = a->buffer = 0;
        if (rank(p, BLADES) < 2)
            note(g, "Reach Blades rank 2 for Sunwheel");
        else if (g->energy < WHEEL_COST)
            note(g, "Sunwheel needs 32 stamina");
        else if (g->y || g->cool)
            note(g, "Wait for your feet to settle");
        else {
            g->energy -= WHEEL_COST;
            begin(g, SWORD, SUNWHEEL);
        }
        return;
    }
    // At altitude the mantle folds first. Keep X held to enter the
    // ordinary Kestrel timing only after reaching a safe approach height.
    if(!(c.held&X) || (c.held&L) || !g->y || p->weapon!=SWORD)
        g->gait.diving=false;
    if(!reply && !g->attack && p->area==FIELD && p->weapon==SWORD &&
       !(c.held&L) && (c.hit&X) && (g->y>6.25f || g->gait.over))
        g->gait.diving=true;
    if(g->gait.diving) {
        if(!canDive(g))
            return;
        c.hit|=X;
        g->gait.diving=false;
    }
    if (!reply && (c.hit & X) && !(c.held & L) && canDive(g)) {
        if (g->energy >= DIVE_COST) {
            g->energy -= DIVE_COST;
            begin(g, SWORD, KESTREL);
            return;
        }
        if (g->opt.guide)
            note(g, "Kestrel needs 18 stamina");
    }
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
    int form = id == MAUL    ? SWING_BELL
               : id == STAFF ? KINDLE
               : id == BOW   ? DRAW_BOW
               : reply       ? RIPOSTE
               : a->slip     ? SLIPCUT
               : a->window   ? a->next
                             : SWEEP_OUT;
    begin(g, id, form);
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
#if defined(__APPLE__)
        g->lesson.paused = false;
        g->lesson.stageTime = 0;
#endif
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
#if defined(__APPLE__)
        g->lesson.paused = false;
#endif
        g->sound = UI;
        return;
    }
#if defined(__APPLE__)
    if (g->lesson.paused) return;
    g->lesson.stageTime = (g->lesson.stageTime + (g->lesson.slow ? 1 : 3)) % (3*5184000);
#endif
    int form = g->lesson.form;
    const Technique *move = forms + (form == FORMS ? SWEEP_OUT : form);
    int old = g->lesson.time / 3;
    g->lesson.time += g->lesson.slow ? 1 : 3;
    if (g->lesson.time >= (move->duration + 33) * 3)
        g->lesson.time = 0;
    if (g->lesson.time / 3 == move->contact && old != move->contact)
        g->sound = form == KESTREL                           ? DIVE_TOUCH
                   : form == SUNWHEEL                        ? WHIRL
                   : form == GREAT_TOLL                      ? TRUE_NOTE
                   : form == SWING_BELL                      ? WEIGHT
                   : form == MEND                            ? CHIME
                   : form == FROST_FAN                           ? FROST_SOUND
                   : form == GLOW_RING                           ? MAGIC
                   : form == LULL_SONG                           ? CHIME
                   : form == STARWEAVE                       ? THREAD_ONE
                   : form == KINDLE                          ? MAGIC
                   : (form == DRAW_BOW || form == SUNSTRING) ? LOOSE
                   : form == FORMS                           ? STEEL
                                                             : SWEEP;
}
