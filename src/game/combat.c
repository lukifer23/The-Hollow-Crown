#include "fieldcraft.h"
#include "game.h"
#include "roster.h"
#include "earnings.h"
#include "hoofbeat.h"

void impact(Game *g, float x, float z, float height, Color color, int strength) {
    Fight *f = &g->fight;
    f->sparks[f->spark] = (Impact){21, strength, x, z, height, color};
    f->spark = (f->spark + 1) % IMPACTS;
}

// Whoever's straight ahead, for a shot over open country. The turning help
// has already lined them up. Without this the arrow sloped to the ground at
// the end of its reach, and somebody standing in a dip was never hit.
static const Enemy *aheadOf(const Game *g, const Missile *b) {
    const Enemy *best = NULL;
    float nearest = b->left;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int j = *local.at;
        const Enemy *e = g->enemy + j;
        float x = e->x - b->x, z = e->z - b->z, along = x * b->dx + z * b->dz;
        if (!hostile(g, j) || along <= .5f || along > nearest ||
            fabsf(x * b->dz - z * b->dx) > species[encounters[j].kind].radius + .268f)
            continue;
        nearest = along;
        best = e;
    }
    return best;
}

void fire(Game *g, int n, int weaponId, float x, float z, float yaw, float reach, int power) {
    for (int i = 0; i < PROJECTILES; i++) {
        Missile *b = &g->fight.shots[i];
        if (b->left > 0)
            continue;
        const Weapon *w = weapon(weaponId);
        *b = (Missile){n,
                       weaponId,
                       power,
                       x,
                       z,
                       sinf(yaw),
                       cosf(yaw),
                       reach,
                       w ? w->release : 0,
                       w ? w->height - MISSILE_HEIGHT + g->y : 0,
                       g->p.area == TRAINING &&
                           dist(x - g->enemy[CAPTAIN].x, z - g->enemy[CAPTAIN].z) >= BOW_RING,
                       n < 0 && weaponId == BOW && bears(&g->p, AMBER_EYE),
                       false,
                       0,
                       {x, z},
                       0,
                       false,
                       false,
                       .hopped = false};
        if (b->amber)
            b->eye = markDepth(&g->p, ARCHERY);
        if (n<0 && g->p.area==FIELD &&
            (g->y>4.5f || dist(x,z-24)>58 ||
             dist(x+b->dx*reach,z+b->dz*reach-24)>58)) {
            float end=surface(FIELD,x+b->dx*reach,z+b->dz*reach);
            float grade=(end - surface(FIELD,x,z)-g->y)/fmaxf(1,reach);
            b->freeFlight=true;
            b->gradient=g->fight.action.form==SUNSTRING ? -tanf(g->view.pitch)
                                                         : clamp(grade,-.91f,.91f);
            const Enemy *e = g->opt.assist && !signalAim(g) ? aheadOf(g, b) : NULL;
            if (e)
                b->gradient = clamp((surface(FIELD, e->x, e->z) - surface(FIELD, x, z) - b->rise) /
                                    dist(e->x - x, e->z - z), -.91f, .91f);
        }
        if (weaponId == BOW && n < 0 && g->attack && g->fight.action.form == SUNSTRING &&
            g->fight.action.tension == STRING_POWER) {
            b->charged = true;
            b->firefly = fireflyBow(&g->p) && !g->magic.shaftDelay;
            b->pierce = rank(&g->p, ARCHERY) >= 2;
        }
        if (n < 0 && holds(&g->p, weaponId)) {
            b->hops = weaponId == BOW ? 2 : 0;
            b->home = weaponId == STAFF && g->attack && g->fight.action.form == KINDLE;
        }
        g->sound = weaponId == BOW ? LOOSE : MAGIC;
        return;
    }
}
bool bigFoe(int n) {
    return n == UNDERTOW || n == OLD_HEDGE_FOE || (n >= QUARRY_FOES && n < QUARRY_FOES + QUARRIES) || n == KING_FOE ||
           n == COPPER_FOE || n == COLOSSUS_FOE || n == BIG_DIM_FOE || n == LOOKING_FOE || n == EMPTY_FOE || n == WINTER_FOE || n == MA_FOE || n == PLUG_FOE || n == HEADWIND_FOE || n == CHANDELIER_FOE || n == BUNNY_FOE || n == SHUSH_FOE || hollowFoe(n);
}
// Heavy blows stop anybody once. Something this big then plants its feet, so
// that one move can't keep it from ever having a turn. A caught blow still does.
bool staggered(Game *g, int n, int ticks) {
    Enemy *e = g->enemy + n;
    if (e->steady)
        return false;
    if (thanked(&g->p, OLD_HARROW))
        ticks += ticks / 4;
    if (bigFoe(n))
        e->steady = ticks + STEADY;
    e->stun = e->stun > ticks ? e->stun : ticks;
    e->wind = 0;
    e->state = RECOVER;
    return true;
}
// In twentieths. The health bar and the halfway mark never move, so everything
// a big foe does is still seen by somebody who has come a long way first.
static int lands(const Game *g, int n, int amount) {
    static const int share[] = {20, 12, 9};
    if (!bigFoe(n) || amount < 2)
        return amount;
    amount = (amount * share[g->opt.mode] + 10) / 20;
    return amount ? amount : 1;
}
static void victory(Game *g, int n);

void strike(Game *g, int n, int id, int amount) {
    Enemy *e = g->enemy + n;
    const Encounter *foe = encounters + n;
    if (!hostile(g, n))
        return;
    Fight *f = &g->fight;
    f->impactTime = 33;
    f->farShot = false;
    f->reflected = false;
    if (cryptFoe(n) && behindLine(g, n)) {
        if (!g->notice)
            note(g, "The brass line works both ways");
        return;
    }
    if (n == ROOK && !e->stun && !e->wait)
        amount = (amount + 1) / 2;
    if (keepsake(&g->p, LONG_TOM) && heavyHit(g, id))
        amount += amount / 5;
    if (id == BOW && thanked(&g->p, TANGLE_HARP))
        amount += (amount + 4) / 8;
    amount = shatter(g, n, id, amount);
    if (cryptFoe(n))
        amount = cryptBlow(g, n, id, amount);
    if (briarFoe(n) && !(amount = briarBlow(g, n, amount)))
        return;
    if (wildFoe(n) && !(amount = wildBlow(g, n, amount)))
        return;
    if (courtFoe(n) && !(amount = courtBlow(g, n, amount)))
        return;
    if (cellarFoe(n) && !(amount = cellarBlow(g, n, amount)))
        return;
    if (workFoe(n) && !(amount = workBlow(g, n, amount)))
        return;
    if (deepFoe(n) && !(amount = deepBlow(g, n, amount)))
        return;
    if (lookFoe(n) && !(amount = lookBlow(g, n, amount)))
        return;
    if (armorFoe(n) && !(amount = armorBlow(g, n, id, amount)))
        return;
    if (winterFoe(n) && !(amount = winterBlow(g, n, amount)))
        return;
    if (gullyFoe(n) && !(amount = gullyBlow(g, n, amount)))
        return;
    if (hushFoe(n) && !(amount = hushBlow(g, n, amount)))
        return;
    if (dustFoe(n) && !(amount = dustBlow(g, n, amount)))
        return;
    if (ballFoe(n) && !(amount = ballBlow(g, n, amount)))
        return;
    if (hallFoe(n) && !(amount = hallBlow(g, n, amount)))
        return;
    if (seaFoe(n) && !(amount = seaBlow(g, n, amount)))
        return;
    if (hollowFoe(n) && !(amount = hollowBlow(g, n, amount)))
        return;
    if (hareFoe(n) && !(amount = postHareBlow(g, n, amount)))
        return;
    if (slateFoe(n) && !(amount = slateBlow(g, n, id, amount)))
        return;
    if (watchFoe(n) && !(amount = watchBlow(g, n, id, amount)))
        return;
    amount = lands(g, n, amount);
    f->amount = amount;
    f->lastTarget = n;
    f->lastForm = id == BOW ? DRAW_BOW : id == STAFF ? KINDLE : f->action.form;
    if (n == VESPER) {
        cutBinding(g, id, amount);
        return;
    }
    if (n == CAPTAIN) {
        e->flash = 10;
        impact(g, e->x, e->z, 1.18f, 0xffdc64, 1);
        g->sound = STEEL;
        if (g->bout.remembers) {
            rivalStruck(g, id);
            return;
        }
        if (id == SWORD && f->action.form == SUNFALL)
            onLesson(g, CUT_MARK);
        if (id == SWORD && f->action.form == RIPOSTE)
            onLesson(g, GUARD_MARK);
        if (id == STAFF)
            onLesson(g, SPARK_MARK);
        return;
    }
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
    tally(&g->p, LEDGER_FOES, 1);
    e->wind = e->wave = e->drive = 0;
    e->fading = STILL_TICKS;
    float dx = e->x - g->p.x, dz = e->z - g->p.z;
    float fall = (foe->kind == WARDEN ? .23f : .61f) / fmaxf(.05f, dist(dx, dz));
    Point origin = {e->x, e->z};
    for (int k = 0; k < 3; k++, fall *= .5f) {
        Point to = {e->x + dx * fall, e->z + dz * fall};
        if (walkableLine(foe->area, origin, to, species[foe->kind].radius)) {
            e->recoil = (Point){to.x - origin.x, to.z - origin.z};
            break;
        }
    }
    g->receipt.listCoin = treasured(&g->p, ROYAL_LIST);
    victory(g, n);
    payListCoin(g); // Foes without a cash reward still count.
}

static void victory(Game *g, int n) {
    const Encounter *foe = encounters + n;
    if (n >= BOLT && n <= ROOK) {
        g->sound = CHIME;
        return;
    }
    if (cryptFoe(n)) {
        cryptWon(g, n);
        return;
    }
    if (briarFoe(n)) {
        briarWon(g, n);
        return;
    }
    if (wildFoe(n)) {
        wildWon(g, n);
        return;
    }
    if (courtFoe(n)) {
        courtWon(g, n);
        return;
    }
    if (cellarFoe(n)) {
        cellarWon(g, n);
        return;
    }
    if (workFoe(n)) {
        workWon(g, n);
        return;
    }
    if (deepFoe(n)) {
        deepWon(g, n);
        return;
    }
    if (lookFoe(n)) {
        lookWon(g, n);
        return;
    }
    if (armorFoe(n)) {
        armorWon(g, n);
        return;
    }
    if (winterFoe(n)) {
        winterWon(g, n);
        return;
    }
    if (hareFoe(n)) {
        postHareWon(g);
        return;
    }
    if (slateFoe(n)) {
        slateWon(g, n);
        return;
    }
    if (watchFoe(n)) {
        watchWon(g, n);
        return;
    }
    if (gullyFoe(n)) {
        gullyWon(g, n);
        return;
    }
    if (hushFoe(n)) {
        hushWon(g, n);
        return;
    }
    if (dustFoe(n)) {
        dustWon(g, n);
        return;
    }
    if (ballFoe(n)) {
        ballWon(g, n);
        return;
    }
    if (hallFoe(n)) {
        hallWon(g, n);
        return;
    }
    if (seaFoe(n)) {
        seaWon(g, n);
        return;
    }
    if (hollowFoe(n)) {
        hollowWon(g, n);
        return;
    }
    if (n >= ASH_WOLVES) {
        routWolf(g, n);
        return;
    }
    Save *p = &g->p;
    p->flags |= foe->flag;
    p->cleared |= foe->bit;
    int xp = p->xp;
    gainExperience(p, foe->xp);
    xp = p->xp - xp;
    int gold = p->gold;
    giveCoins(g, foe->coins);
    int reward = p->gold - gold;
    char line[72];
    snprintf(line, sizeof line, "%s stilled", foe->name);
    appendEarnings(line, sizeof line, xp, reward);
    note(g, line);
    g->save = 1;
    g->sound = CHIME;
}

// The movement of the defense itself winds the little breast clock.
// Only live threats can trigger the mantle. A wall screens the flash.
static void featherGuard(Game *g) {
    Save *p = &g->p;
    p->hp = p->hp > 92 ? 100 : p->hp + 8;
    g->fight.healing = 38;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (i == VESPER || !hostile(g, i))
            continue;
        Enemy *enemy = g->enemy + i;
        if (dist(p->x - enemy->x, p->z - enemy->z) > 5.8f ||
            !clear(p->area, p->x, p->z, enemy->x, enemy->z))
            continue;
        enemy->wind = enemy->wave = 0;
        enemy->stun = 84;
        enemy->state = RECOVER;
        impact(g, enemy->x, enemy->z, targetHeight(encounters[i].kind), 0xffe380, 2);
    }
}
int guardCost(const Save *p) {
    int cost = 12 - rank(p, DEFENSE) - (p->city & SPARE_STRAP ? 2 : 0);
    return p->crypt & TIDE_CLASP ? (cost + 1) / 2 : cost;
}
static bool turnInLight(const Game *g, int n) {
    return g->shield && !g->fight.parry && keepLight(g) && fieldContact(g, n);
}
void hurt(Game *g, int n, bool wave) {
    if (behindLine(g, n))
        return;
    if (decoy(n)) // It goes right through you, and looks just as surprised.
        return;
    if ((g->invul && n != CAPTAIN) || g->p.hp <= 0)
        return;
    if (g->dodge || (wave && g->y >= .35f)) {
        g->sound = CHIME;
        if (n != CAPTAIN && g->dodge && (g->p.knock & RETURN_WIRE) && g->mana < 100) {
            g->mana = fminf(100, g->mana + 15);
            impact(g, g->p.x, g->p.z, 1.12f, 0x84e4fb, 1);
            g->sound = WOOD_HIGH;
        }
        Enemy *near = g->enemy + n;
        if (g->dodge && (g->p.briar & BRAMBLE_STEP) && n != CAPTAIN && (n < BOLT || n > VESPER) &&
            dist(near->x - g->p.x, near->z - g->p.z) < 4.2f) {
            near->stun = near->stun > 46 ? near->stun : 46;
            near->wind = near->drive = 0;
            near->state = RECOVER;
            impact(g, near->x, near->z, .4f, 0x9bbf5a, 3);
            note(g, "Snagged!   /   Bramble step");
        }
        if (g->dodge && (g->fight.iceReady & foe(n)) && near->chill && fieldContact(g, n) &&
            styleReady(&g->p, GLASS_WALKER)) {
            g->fight.iceReady = 0;
            g->fight.glide = g->dodge + LANDING_REPLY;
            impact(g, g->p.x, g->p.z, .33f, 0xb8faff, 3);
            note(g, "A step on glass!");
        }
        if (n != CAPTAIN)
            train(g, DEFENSE, 5);
        else if (!g->bout.running)
            onLesson(g, GUARD_MARK);
        return;
    }
    Enemy *e = g->enemy + n;
    const Species *s = species + encounters[n].kind;
    int loss = s->damage * (g->opt.mode + 1) / 2;
    bool mirror = turnInLight(g, n);
    if (g->shield && (g->fight.parry || mirror)) {
        if (mirror)
            g->fight.lampGuard = false;
        e->stun = g->p.coast & HAND_MIRROR ? 84 : 60; // They like to see how that looked.
        e->wind = 0;
        e->state = RECOVER;
        if (n != CAPTAIN)
            train(g, DEFENSE, 6);
        g->sound = BELL;
        impact(g, g->p.x, g->p.z, 1.06, 0x8ffff6, 2);
        g->invul = 28;
        g->fight.parry = 0;
        keepBlow(g);
        bool spring = (g->p.watchfire & FORGE_CLEAR) && ovenRing(&g->p,g->p.weapon) &&
                      g->p.area != TRAINING;
        if (spring)
            g->cool = 0;
        g->fight.action.counter = spring ? 72 : 50;
        if ((g->p.court & SENT_WORD) && n != CAPTAIN && g->p.hp < 100) {
            g->p.hp = g->p.hp > 100 - ROSE_HEALTH ? 100 : g->p.hp + ROSE_HEALTH;
            impact(g, g->p.x, g->p.z, 1.3f, 0xff9fc0, 2);
        }
        bool strap = hasBrace(&g->p) && g->p.area != TRAINING;
        if (strap) {
            g->energy = fminf(g->energy + 24, 100);
            impact(g, g->p.x, g->p.z, .74f, 0xffbe51, 1);
        }
        if (bears(&g->p, BELL_WARD)) {
            g->mana = fminf(100, g->mana + 20);
            g->fight.wardStart = g->fight.ward = wardTicks(markDepth(&g->p, DEFENSE));
        }
        bool heron = g->p.outfit == SUN_HERON && g->p.area != TRAINING;
        if (heron)
            featherGuard(g);
        note(g, mirror ? "Lantern Keeper turned the blow!" : heron ? "Heron light!" :
                spring ? "Return spring" : strap ? "Kite strap" : "Perfect guard!");
        if (n == CAPTAIN && !g->bout.running)
            onLesson(g, GUARD_MARK);
        guardMagic(g,n);
        return;
    }
    if (g->shield) {
        loss /= 4;
        g->energy = fmaxf(0, g->energy - guardCost(&g->p) * (heavyBlow(g, n) && !wardensPlate(&g->p) ? 3 : 1));
        keepBlow(g);
        g->sound = STEEL;
        if (n != CAPTAIN)
            train(g, DEFENSE, 4);
        else if (!g->bout.running)
            onLesson(g, GUARD_MARK);
        impact(g, g->p.x, g->p.z, 1.03, 0xffbd6b, 1);
        // An empty bar used to drop the shield without a word.
        if (n != CAPTAIN && g->energy < guardCost(&g->p)) {
            g->fight.broken = g->opt.mode ? GUARD_BROKEN : GUARD_BROKEN / 2;
            g->shield = 0;
            g->sound = WOOD_LOW;
            impact(g, g->p.x, g->p.z, 1.2f, 0xff8a5c, 3);
            note(g, "Guard broken!   Move clear");
        }
        // An early block costs health and stamina. It never stuns,
        // restores mana or fires the return spring like a perfect guard.
        if (g->shield && g->fight.brace == BRACE_TICKS && g->fight.action.counter < BRACE_REPLY &&
            styleReady(&g->p, HEARTH_GUARD) && fieldContact(g, n)) {
            g->fight.action.counter = BRACE_REPLY;
            note(g, "Hearthguard held!");
        }
        guardMagic(g,n);
    } else {
        if (keepRoots(g) && fieldContact(g, n)) {
            g->fight.rootGuard = false;
            g->magic.shelter = 0;
            g->invul = 48;
            g->sound = RUSTLE;
            impact(g, g->p.x, g->p.z, .77f, 0xbbfb85, 3);
            note(g, "The roots held!");
            return;
        }
        if (g->magic.shelter && n != CAPTAIN && n != VESPER && !g->parade.active) {
            loss = (loss + 1) / 2;
            g->magic.shelter = 0;
            impact(g, g->p.x, g->p.z, .76f, 0xbbfb85, 2);
            g->fight.rootGuard = false;
            note(g, "Roots took half the blow");
        }
        float dx = g->p.x - e->x, dz = g->p.z - e->z;
        float k = .105f / fmaxf(.001f, dist(dx, dz));
        if (n != CAPTAIN)
            for (int j = 0; j < 5; j++)
                moveTraveler(g, dx * k, dz * k);
        g->sound = n == CAPTAIN ? RUSTLE : HURT;
        g->fight.hurtTime = 17;
    }
    if (g->p.riding) {
        dismount(g);
        note(g, "Rowan has stepped back to safety");
    }
    if (loss > 0 && g->p.outfit == FEATHER_MAIL)
        loss = (3 * loss + 2) / 4;
    if (loss > 0 && gullyDone(&g->p)) // Starch
        loss = (9 * loss + 5) / 10;
    if (g->parade.active) {
        if (!g->shield && g->parade.ribbons > 0)
            --g->parade.ribbons;
    } else if (loss > 0) {
        g->fight.beforeHit = g->p.hp;
        g->fight.hitTicks = 48;
        g->p.hp -= loss;
    }
    if (deepFoe(n))
        snuffed(g, n);
    g->invul = 48;
}

// Whoever else it can see from here. It never picks the one it has just hit.
static bool hop(Game *g, Missile *b) {
    int to = -1;
    float best = HOP_REACH;
    if (!b->hops || b->rise > 3) // Up over the trees, there's nothing to hop off
        return false;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int j = *local.at;
        const Enemy *e = g->enemy + j;
        float d = dist(e->x - b->x, e->z - b->z);
        if (d < best && d > .01f && !(b->passed & foe(j)) && j != CAPTAIN && j != VESPER && hostile(g, j) && missileLine(g->p.area, b->x, b->z, e->x, e->z)) {
            best = d;
            to = j;
        }
    }
    if (to < 0)
        return false;
    b->hops--;
    b->hopped = true;
    b->dx = (g->enemy[to].x - b->x) / best;
    b->dz = (g->enemy[to].z - b->z) / best;
    b->left = best + 1;
    b->rise = fminf(b->rise, .3f);
    b->freeFlight = false;
    b->damage = (3 * b->damage + 2) / 5;
    b->charged = b->amber = false;
    impact(g, b->x, b->z, 1.2f, 0xffa8d0, 2);
    g->sound = b->hops ? WOOD_HIGH : WOOD_LOW;
    return true;
}
// Out, and round, and home. It can hit everybody again on the way.
static void turnBack(Game *g, Missile *b) {
    b->home = 2;
    b->passed = (Foes)0;
    b->left = 30;
    b->freeFlight = false;
    b->rise = 0;
    impact(g, b->x, b->z, MISSILE_HEIGHT, 0xc9b6ff, 1);
}
static void homing(Game *g, Missile *b) {
    float x = g->p.x - b->x, z = g->p.z - b->z, d = dist(x, z);
    if (d < .7f) { // Caught. It says thank you.
        b->left = 0;
        g->mana = fminf(100, g->mana + 5);
        impact(g, b->x, b->z, MISSILE_HEIGHT, 0xe6dcff, 1);
        return;
    }
    b->dx = x / d;
    b->dz = z / d;
}
static void projectileStep(Game *g, Missile *b, float length) {
    const Save *p = &g->p;
    float x = b->x + b->dx * length, z = b->z + b->dz * length;
    float worldY=0;
    bool pass;
    if(b->freeFlight) {
        worldY=surface(p->area,b->x,b->z)+MISSILE_HEIGHT+b->rise;
        float end=worldY+b->gradient*length;
        pass=sweptShot(p->area,(Point){b->x,b->z},worldY,(Point){x,z},end);
        if(pass) b->rise=end-MISSILE_HEIGHT-surface(p->area,x,z);
    } else
        pass=missileLine(p->area,b->x,b->z,x,z);
    if (!pass) {
        impact(g, b->x, b->z, 1.19f + b->rise, 0xffae55, 1);
        if (b->home == 1)
            turnBack(g, b);
        else if (!hop(g, b))
            b->left = 0;
        return;
    }
    b->x = x;
    b->z = z;
    b->left -= length;
    if (b->owner >= 0) {
        // Returning over the line must beat an arrow already in flight.
        // Resolve the boundary before any hit, deflection or training.
        float line;
        if (lairFoe(b->owner) && (!inDanger(p) || (lineAt(p->area, &line) && z <= line))) {
            b->left = 0;
            return;
        }
        if (clipSpark(g, x, z)) {
            impact(g, x, z, MISSILE_HEIGHT + b->rise, 0xffea7e, 2);
            g->sound = CHIME;
            b->left = 0;
            return;
        }
        if (g->fight.ward && dist(x - p->x, z - p->z) < 2.23f &&
            missileLine(p->area, x, z, p->x, p->z)) {
            impact(g, x, z, MISSILE_HEIGHT + b->rise, 0x95fffe, 2);
            b->left = 0;
            return;
        }
        if (g->y > 1.36f + b->rise)
            return;
        if (dist(x - p->x, z - p->z) < .571f && clear(p->area, x, z, p->x, p->z)) {
            int owner = b->owner;
            bool mirror = !g->invul && !g->dodge && p->hp > 0 &&
                          ((g->shield && g->fight.parry && mirrorShield(p) && hostile(g, owner)) ||
                           turnInLight(g, owner));
            hurt(g, owner, false);
            b->left = 0;
            if (mirror) {
                // Turn the same projectile around. Subsequent steps still
                // test walls and other bodies before reaching the attacker.
                Enemy *e = g->enemy + owner;
                float d = fmaxf(.001f, dist(e->x - x, e->z - z));
                *b = (Missile){.owner = -1,
                               .weapon = STAFF,
                               .damage = 26,
                               .x = x,
                               .z = z,
                               .dx = (e->x - x) / d,
                               .dz = (e->z - z) / d,
                               .left = 22,
                               .reflected = true,
                               .origin = {x, z}};
                note(g, "Mirror shield   /   Return shot!");
            }
        }
        return;
    }
    if (b->charged && signalHit(g, b)) {
        b->left = 0;
        return;
    }
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int j = *local.at;
        if ((b->passed & foe(j)) || !hostile(g, j))
            continue;
        Enemy *e = g->enemy + j;
        if (b->rise > (is(encounters[j].kind, TALL) || j == ROOK || j == VESPER ? 1.69f : .754f))
            continue;
        if (dist(e->x - x, e->z - z) > species[encounters[j].kind].radius + .268f ||
            !clear(p->area, x, z, e->x, e->z))
            continue;
        bool far = b->amber && dist(e->x - b->origin.x, e->z - b->origin.z) >= amberRange(b->eye);
        if (b->firefly)
            nimbleShot(g, b, j);
        strike(g, j, b->weapon, b->damage + (far ? FAR_BONUS : 0));
        if (b->reflected)
            g->fight.reflected = true;
        if (b->charged) {
            g->fight.lastForm = SUNSTRING;
            impact(g, x, z, 1.32f, 0x68fffc, 2);
        }
        if (far) {
            g->fight.farShot = true;
            impact(g, e->x, e->z, 1.52f, 0xffc64a, 2);
        }
        if (j == CAPTAIN && b->weapon == BOW) {
            if (g->bout.remembers)
                ;
            else if (b->outsideRing)
                onLesson(g, AIM_MARK);
            else if (!(AIM_MARK & (g->bout.running ? g->bout.marks : p->badges)))
                note(g, "Try an arrow outside the gold ring");
        }
        if ((b->pierce && !b->passed) || b->home) {
            b->passed |= foe(j);
            continue;
        }
        b->passed |= foe(j);
        if (hop(g, b))
            return;
        b->left = 0;
        return;
    }
}
static void projectiles(Game *g) {
    for (int i = 0; i < PROJECTILES; i++) {
        Missile *b = &g->fight.shots[i];
        if (b->left <= 0)
            continue;
        if (b->launch > 0) {
            // Start the visible flight at the arrowhead or crystal, but
            // sweep the entire reach from the body to catch close cover.
            float length = fminf(b->left, b->launch);
            b->launch = 0;
            for (int j = 0; j < 4 && b->left > 0; j++)
                projectileStep(g, b, length * .25f);
        } else {
            float speed = b->owner >= 0 ? 7.54f : b->weapon == BOW ? 32.f : 21.f;
            float length = fminf(b->left, speed * DT);
            if(!b->freeFlight) b->rise *= 1 - length * .261f;
            if (b->home == 2)
                homing(g, b);
            if (b->left > 0)
                projectileStep(g, b, length);
            if (b->home == 1 && b->left <= 0)
                turnBack(g, b);
        }
    }
}
// A beaten wolf turns tail. The run lasts as long as the picture does.
static void wolfRun(Game *g, Enemy *e) {
    float x = e->x - g->p.x, z = e->z - g->p.z, d = fmaxf(.05f, dist(x, z));
    Point from = {e->x, e->z};
    slide(g->p.area, &e->x, &e->z, 6.2f * DT * x / d, 6.2f * DT * z / d, species[HOUND].radius);
    float delta = dist(e->x - from.x, e->z - from.z);
    e->speed = delta / DT;
    e->walk = nextStride(e->walk, delta, legScale(HOUND_STEP), 1);
    e->yaw += clamp(remainderf(atan2f(x, z) - e->yaw, 2 * PI), -.24f, .24f);
}
// Awake, in the open and close enough to matter.
static bool facing(const Game *g, int n, float range) {
    const Enemy *e = g->enemy + n;
    return hostile(g, n) && n != VESPER && !behindLine(g, n) &&
           dist(e->x - g->p.x, e->z - g->p.z) < range &&
           (e->memory > 0 || e->wind || e->wait || e->stun) &&
           clear(g->p.area, g->p.x, g->p.z, e->x, e->z);
}
int foesNear(const Game *g, float range) {
    int n = 0;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        n += facing(g, i, range);
    }
    return n;
}
#if defined(DF_IOS_PORT)
bool dfCanFocus(const Game *g, int n) {
    return (unsigned)n < ENCOUNTERS && !g->parade.active && (g->p.area != FIELD || g->y < 5) &&
           facing(g, n, SIGHT_FOE);
}

bool dfFocusFoe(Game *g, int n) {
    if (!dfCanFocus(g, n) || foesNear(g, SIGHT_FOE) < 2)
        return false;
    g->fight.focus = n;
    g->fight.chosen = n + 1;
    g->sound = UI;
    return true;
}
#endif
// Step to the next foe clockwise from the present one.
bool switchFoe(Game *g) {
    Fight *f = &g->fight;
    if (g->parade.active || foesNear(g, SIGHT_FOE) < 2)
        return false;
    const Save *p = &g->p;
    float from = p->yaw, best = 9, nearest = 0, previous = -1;
    if (hostile(g, f->focus) && facing(g, f->focus, SIGHT_FOE)) {
        float dx = g->enemy[f->focus].x - p->x, dz = g->enemy[f->focus].z - p->z;
        from = atan2f(dx, dz);
        previous = dx * dx + dz * dz;
    }
    int next = -1;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (i == f->focus || !facing(g, i, SIGHT_FOE))
            continue;
        float dx = g->enemy[i].x - p->x, dz = g->enemy[i].z - p->z;
        float turn = remainderf(atan2f(dx, dz) - from, 2 * PI);
        // In a corridor several opponents can occupy the same bearing.
        // Visit them near to far, with stable IDs breaking exact ties.
        float r = dx * dx + dz * dz;
        bool passed = r < previous || (r == previous && i < f->focus);
        if (turn < 0 || (turn == 0 && passed))
            turn += 2 * PI;
        if (turn < best || (turn == best && (r < nearest || (r == nearest && i < next)))) {
            best = turn;
            nearest = r;
            next = i;
        }
    }
    if (next < 0)
        return false;
    f->focus = next;
    f->chosen = next + 1;
    g->sound = UI;
    return true;
}
bool combat(Game *g, Cmd c) {
    Save *p = &g->p;
    if (!outside(p->area) && p->area != VAULT && p->area != TRAINING && p->area != MERIDIAN &&
        !signedDanger(p->area))
        return true;
    Fight *f = &g->fight;
    if (f->ring)
        --f->ring;
    if (f->ward)
        --f->ward;
    if (f->healing)
        --f->healing;
    if (f->impactTime)
        --f->impactTime;
    if (f->hurtTime)
        --f->hurtTime;
    f->focus = -1;
    f->searches = 0;
    for (int i = 0; i < IMPACTS; i++)
        if (f->sparks[i].life)
            --f->sparks[i].life;
    if (f->conflict)
        --f->conflict;
    if (f->lapse)
        --f->lapse;
    if (f->parry && !--f->parry && g->opt.mode)
        f->lapse = LAPSE; // Nothing came. Tapping away at the shield isn't timing.
    if (f->broken)
        --f->broken;
    keptTick(g);
    g->shield = (c.held & L) && !g->labor.hoist && !f->broken && g->energy >= guardCost(p) && !g->attack && !g->dodge;
    if (g->shield && (c.hit & L) && !f->lapse)
        f->parry = parryWindow(g);
    if (!g->shield && f->parry) {
        f->parry = 0;
        f->lapse = g->opt.mode ? LAPSE : 0;
    }
    // Finish the retreat of a fading enemy even after leaving the region.
    for (int i = 0; i < ENCOUNTERS; i++) {
        Enemy *e = g->enemy + i;
        if (e->fading) {
            --e->fading;
            if (ashWolf(i))
                wolfRun(g, e);
            if (e->flash)
                --e->flash;
        }
    }
    attackStep(g, c);
    equipStep(g, c);
    // The parry takes effect immediately. Arms and feet take a few
    // ticks to settle, and can reverse anywhere through the raise.
    if (g->attack || g->dodge || p->riding)
        f->brace = 0;
    else if (g->shield && f->brace < BRACE_TICKS)
        f->brace++;
    else if (!g->shield && f->brace)
        f->brace--;
    projectiles(g);
    if (p->area == HARES_TURN)
        haresTick(g);
    if (p->area == TOLL_CUT)
        patrolTick(g);
    if (p->area == TOOTH_GAP)
        watchTick(g);
    bool refuge = signedDanger(p->area) && !inDanger(p);
    float best = 1e4;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (!hostile(g, i))
            continue;
        Enemy *e = g->enemy + i;
        advanceEnemy(g, i);
        float d = dist(e->x - p->x, e->z - p->z);
        float weight = d - (e->wind ? 20 : 0) - (e->flash ? 3 : 0);
        if (!refuge && (d < 13 || (d < 30 && e->memory > 0)) && weight < best &&
            (p->area!=FIELD || g->y < 5)) {
            best = weight;
            f->focus = i;
        }
    }
    // A foe chosen with A stays chosen until it's beaten or out of sight.
    int chosen = f->chosen - 1;
    if (hostile(g, chosen) && (p->area != FIELD || g->y < 5) &&
        facing(g, chosen, SIGHT_FOE))
        f->focus = chosen;
    else
        f->chosen = 0;
    if (g->parade.active) {
        paradeStep(g);
        return g->page == PLAY;
    }
    if (p->hp > 0)
        return true;
    p->hp = 100;
    if (p->area == MERIDIAN) {
        // Reaching the line costs neither gear nor a single open lock.
        enter(g, MERIDIAN, 0, -14.4f);
        g->mana = g->energy = 100;
        g->pitch = -.074f;
        updateCamera(g, true);
        note(g, "Safe behind the line. Try a shadow.");
        return false;
    }
    if (signedDanger(p->area)) {
        // Back by the lamp, with everything still in the bag.
        enter(g, p->area, 0, refugeAt(p->area));
        populate(g);
        g->mana = g->energy = 100;
        updateCamera(g, true);
        note(g, p->area == HARES_TURN ? "Safe by the table. Map kept." : "Safe by the lamp. Nothing lost.");
        return false;
    }
    p->area = FIELD;
    p->x = 0;
    p->z = -5;
    p->yaw = 0;
    // Ivi takes the same traveler home. This visit continues.
    VisitClock visit = g->visit;
    resume(g, *p);
    g->visit = visit;
    note(g, "Ivi brought you home. Bag safe.");
    g->save = 1;
    return false;
}
