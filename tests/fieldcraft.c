#include "charge.h"
#include "fieldcraft.h"
#include "warning.h"
#include <string.h>

static void meeting(Game *t, int n) {
    const Encounter *e = encounters + n;
    *t = (Game){.page = PLAY, .energy = 100, .mana = 100, .opt.mode = 1};
    t->p = (Save){.hp = 100, .area = e->area, .weapon = SWORD, .flags = ARMED, .maul = 1,
                  .x = e->x, .z = e->z - 1.7f, .blades = 35, .defense = 35, .crafting = 35, .magic = 35,
                  .school = TUB_LESSON | PAN_LESSON | BED_LESSON,
                  .knock = MET_JOSS, .frost = FROST_KNOWN, .deep = KNOWS_GLOW};
    t->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = e->hp};
    assert(fieldContact(t, n) && clear(e->area, t->p.x, t->p.z, e->x, e->z));
}

static void fitted(Game *t, int style) {
    Save *p = &t->p;
    p->sunMark = marks[fieldStyles[style].skill].id;
    if (style == HEARTH_GUARD)
        p->trials = FITTING_PAID | HEAVY_GRIP * FITTING;
    if (style == GLASS_WALKER)
        p->trials = FITTING_PAID | QUICK_GRIP * FITTING;
    if (style == LANTERN_KEEPER)
        p->weapon = STAFF;
    assert(validMarks(p) && styleReady(p, style));
}

static void early(Game *t, int n) {
    // Let the perfect guard expire before an ordinary, telegraphed blow.
    t->enemy[n].wait = 90;
    for (int i = 0; i < 23; i++)
        combat(t, (Cmd){.held = L, .hit = i ? 0 : L});
    assert(t->shield && !t->fight.parry && t->fight.brace == BRACE_TICKS);
}

static void roadAndCrypt(int n) {
    Game t;
    // No mark or special weapon required. A timed parry always works.
    meeting(&t, n);
    assert(!styleReady(&t.p, HEARTH_GUARD));
    combat(&t, (Cmd){.held = L, .hit = L});
    hurt(&t, n, false);
    assert(t.p.hp == 100 && t.fight.action.counter == 50 && t.enemy[n].stun == 60);

    meeting(&t, n);
    early(&t, n);
    hurt(&t, n, false);
    int spent = 100 - t.energy, damage = 100 - t.p.hp;
    assert(spent && damage && !t.fight.action.counter && !t.enemy[n].stun);

    meeting(&t, n);
    fitted(&t, HEARTH_GUARD);
    early(&t, n);
    t.mana = 47;
    hurt(&t, n, false);
    assert(t.energy == 100 - spent && t.p.hp == 100 - damage && t.mana == 47 && !t.enemy[n].stun);
    assert(t.fight.action.counter == BRACE_REPLY && !t.fight.ward);
    attackStep(&t, (Cmd){.held = X, .hit = X});
    assert(t.attack && t.fight.action.form == RIPOSTE && !t.fight.action.counter);

    meeting(&t, n);
    fitted(&t, HEARTH_GUARD);
    early(&t, n);
    t.energy = guardCost(&t.p);
    hurt(&t, n, false);
    assert(!t.shield && t.fight.broken && !t.fight.action.counter);

    // A free roll on landing or a Slipcut. Both spend the opening.
    for (int cut = 0; cut <= 1; ++cut) {
        meeting(&t, n);
        fitted(&t, GLASS_WALKER);
        frostSpell(&t);
        assert(t.enemy[n].chill && (t.fight.iceReady & foe(n)) && t.mana == 100 - frostCost(&t.p));
        travel(&t, (Cmd){.held = B, .hit = B});
        assert(t.dodge && t.energy == 75);
        hurt(&t, n, false);
        assert(t.fight.glide && !t.fight.iceReady && t.p.hp == 100);
        for (int i = 0; i < 30 && t.dodge; i++) {
            travel(&t, (Cmd){0});
            attackStep(&t, (Cmd){0});
        }
        assert(!t.dodge && t.fight.glide && t.fight.action.slip);
        if (cut) {
            attackStep(&t, (Cmd){.hit = X, .held = X});
            assert(t.attack && t.fight.action.form == SLIPCUT);
        } else {
            t.energy = 0;
            travel(&t, (Cmd){.held = B, .hit = B});
            assert(t.dodge && t.energy == 0);
            hurt(&t, n, false);
        }
        assert(!t.fight.glide);
    }

    meeting(&t, n);
    fitted(&t, LANTERN_KEEPER);
    glowSpell(&t);
    assert(keepLight(&t));
    t.enemy[n].stun = 0;
    early(&t, n);
    hurt(&t, n, false);
    assert(!keepLight(&t) && t.magic.beacon && t.p.hp == 100 && t.energy == 100 &&
           t.fight.action.counter == 50 && t.enemy[n].stun == 60);
    t.invul = 0;
    hurt(&t, n, false);
    assert(t.energy == 100 - spent && t.p.hp == 100 - damage);

    // Pocket Stove and Bell Ward together. Block for a reply, or
    // stand still with the shield down. The same blow cannot pay twice.
    meeting(&t, n);
    fitted(&t, HEARTH_GUARD);
    t.p.moonMark = POCKET_STOVE;
    assert(validMarks(&t.p) && styleReady(&t.p, GREENWRIGHT));
    castGrowing(&t);
    assert(keepRoots(&t) && t.mana == 100 - ROOT_COST);
    early(&t, n);
    hurt(&t, n, false);
    assert(keepRoots(&t) && t.p.hp == 100 - damage && t.fight.action.counter == BRACE_REPLY);
    t.shield = t.invul = t.fight.action.counter = 0;
    float z = t.p.z;
    hurt(&t, n, false);
    assert(t.p.hp == 100 - damage && t.p.z == z && t.invul && !keepRoots(&t) &&
           !t.magic.shelter && !t.fight.action.counter);
    t.invul = 0;
    hurt(&t, n, false);
    assert(t.p.hp < 100 - damage && t.fight.hurtTime);
    assert(!t.p.xp && !t.p.gold && !t.p.crypt && t.enemy[n].hp == encounters[n].hp);
    printf("PASS %s, held block costs %d health and %d stamina, four preparations, hybrid and plain parry\n",
           encounters[n].name, damage, spent);
}

static void pairedStyles(void) {
    Game t;
    meeting(&t, ROAD_HOUND);
    fitted(&t, HEARTH_GUARD);
    Save *p = &t.p;
    p->moonMark = POCKET_STOVE;
    p->crafting = nextRank(FIELD_RANK - 1);
    p->school = BED_LESSON;
    assert(validMarks(p) && styleReady(p, HEARTH_GUARD) && styleReady(p, GREENWRIGHT));
    p->school |= ROOT_REACH;
    assert(!styleReady(p, GREENWRIGHT) && styleReady(p, HEARTH_GUARD));
    p->school &= ~ROOT_REACH;
    p->weapon = STAFF;
    assert(styleReady(p, GREENWRIGHT) && !styleReady(p, HEARTH_GUARD));
}

static void beforeAndAfter(void) {
    Game t;
    assert(!styleReady(&(Save){0}, -1) && !styleReady(&(Save){0}, FIELD_STYLES));
    for (int k = 0; k < FIELD_STYLES; ++k) {
        meeting(&t, ROAD_HOUND);
        fitted(&t, k);
        Save kit = t.p;
        int skill = fieldStyles[k].skill;
        t.p.sunMark = 0;
        assert(!styleReady(&t.p, k));
        t.p = kit;
        t.p.defense = t.p.blades = t.p.magic = t.p.crafting = 34;
        assert(validMarks(&t.p) && !styleReady(&t.p, k));
        train(&t, skill, 1);
        assert(rank(&t.p, skill) == 3 && t.skillUp == skill && t.save && styleReady(&t.p, k));
        if (k == HEARTH_GUARD) {
            t.p.trials = 0;
            assert(!styleReady(&t.p, k));
            t.p.weapon = MAUL;
            assert(styleReady(&t.p, k));
        } else if (k == GLASS_WALKER) {
            t.p.trials = 0;
            assert(!styleReady(&t.p, k));
            t.p.outfit = FEATHER_MAIL;
            assert(styleReady(&t.p, k));
            t.p.frost = 0;
        } else if (k == LANTERN_KEEPER) {
            t.p.school &= ~PAN_LESSON;
            assert(!styleReady(&t.p, k));
            t.p = kit;
            t.p.deep = 0;
        } else {
            t.p.school |= ROOT_REACH;
            assert(!styleReady(&t.p, k));
            t.p.school = 0;
        }
        if (k != HEARTH_GUARD)
            assert(!styleReady(&t.p, k));
    }
    for (int i = 0; i <= 100; ++i) {
        Save p = {.crafting = i, .blades = i, .defense = i, .magic = i, .archery = i};
        int r = (i >= 5) + (i >= 15) + (i >= 35) + (i >= 60) + (i == 100);
        assert(teaHealing(&p) == 50 + r * 5 && guardCost(&p) == 12 - r);
        for (int w = 0; w < 4; ++w) {
            p.weapon = gear[w].id;
            for (int j = 0; j < 3; ++j) {
                p.xp = j == 0 ? 0 : j == 1 ? 399 : MAX_XP;
                assert(armDamage(&p, p.weapon) == gear[w].damage + (j == 0 ? 0 : j == 1 ? 14 : 16) + 2 * r);
            }
        }
    }
}

// Keep the one-tick difference between an even and an odd chill.
// A step on the first offered frame should still be live at contact.
static void throughTheSwing(void) {
    static Game t;
    int n = CRYPT_FOES;
    for (int mode = 0; mode < 3; ++mode)
        for (int ticks = 1; ticks <= 30; ++ticks) {
            meeting(&t, n);
            fitted(&t, GLASS_WALKER);
            t.opt.mode = mode;
            frostSpell(&t);
            Enemy *e = &t.enemy[n];
            e->windLength = species[SENTINEL].windup;
            e->wind = (ticks + 1) / 2;
            e->chill = 100 + (ticks & 1);
            e->aim = PI;
            e->state = WARNING;
            bool offered = ticks < EVADE_TICKS + ICE_LEAD;
            assert(glassCue(&t, n) == (offered ? ROLL_ON_ICE : WAIT_FOR_ICE));
            // Up to eight ticks too soon, the press waits for the swing. A
            // roll before the label is the control. It can miss the blow or
            // take it, but can never earn the second step.
            for (int i = 1; i <= ticks; ++i) {
                Cmd c = i == 1 ? (Cmd){.held = B, .hit = B, .z = 1} : (Cmd){0};
                travel(&t, c);
                assert(combat(&t, c) && e->attacks == (i == ticks));
                if (i < ticks)
                    assert(!t.fight.glide);
            }
            if (!!t.fight.glide != offered)
                fprintf(stderr,"Mode %d, roll %d, distance %.3f hp %d\n", mode,ticks,dist(t.p.x-e->x,t.p.z-e->z),t.p.hp);
            assert(!!t.fight.glide == offered);
        }
    meeting(&t, n);
    fitted(&t, GLASS_WALKER);
    frostSpell(&t);
    Enemy *e = &t.enemy[n];
    e->wind = 4;
    assert(glassCue(&t, n) == ROLL_ON_ICE);
    t.energy = rollStamina(&t) - .01f;
    assert(!glassCue(&t, n));
    t.energy = rollStamina(&t);
    assert(glassCue(&t, n));
    t.p.sunMark = 0;
    assert(!glassCue(&t, n));
    fitted(&t, GLASS_WALKER);
    e->pulse = 1;
    assert(!glassCue(&t, n));
    e->pulse = 0;
    e->chill = 8;
    assert(!glassCue(&t, n));
    e->chill = 10;
    assert(glassCue(&t, n) == ROLL_ON_ICE);
    e->stun = 1;
    assert(!glassCue(&t, n));
    n = CRYPT_FOES + 3;
    meeting(&t, n);
    fitted(&t, GLASS_WALKER);
    frostSpell(&t);
    t.enemy[n].wind = 4;
    assert(t.fight.iceReady && !glassCue(&t, n));
    puts("PASS 60 rolls across a chilled swing, low stamina, melting ice, sparks, waves and changed marks");
}

static void oldIce(void) {
    const int n = CRYPT_FOES, other = n + 1;
    Game t;
    meeting(&t, n);
    fitted(&t, GLASS_WALKER);
    t.mana = 0;
    frostSpell(&t);
    assert(!t.fight.iceReady && !t.enemy[n].chill);
    t.mana = 100;
    frostSpell(&t);
    t.enemy[other] = t.enemy[n];
    t.dodge = 3;
    hurt(&t, other, false); // Already cold but outside this fan.
    assert(!t.fight.glide && t.fight.iceReady == foe(n));
    t.dodge = 0;
    t.enemy[n].chill = 0;
    t.p.school |= HAS_CUFF | CUFF_RUNE;
    t.shield = 1;
    guardMagic(&t, n);
    assert(t.enemy[n].chill && !t.fight.iceReady);
    t.shield = 0;
    t.dodge = 3;
    hurt(&t, n, false);
    assert(!t.fight.glide);
    t.dodge = 0;
    frostSpell(&t);
    assert(t.fight.iceReady == (foe(n) | foe(other)));
    shatter(&t, other, MAUL, 10);
    assert(t.fight.iceReady == foe(n));
    t.dodge = 3;
    hurt(&t, n, false);
    assert(t.fight.glide == 3 + LANDING_REPLY && !t.fight.iceReady);
    for (int i = 0; i < 3 + LANDING_REPLY; i++)
        attackStep(&t, (Cmd){0});
    assert(!t.fight.glide);
    t.dodge = 0;
    t.energy = 0;
    travel(&t, (Cmd){.held = B, .hit = B});
    assert(!t.dodge);
}

static void keepTheLamp(void) {
    const int n = ROAD_HOUND;
    Game t;
    meeting(&t, n);
    fitted(&t, LANTERN_KEEPER);
    t.enemy[n].stun = 84;
    glowSpell(&t);
    assert(t.enemy[n].stun == 84 && keepLight(&t));
    t.magic.bx = t.p.x + LIGHT_POOL + .01f;
    assert(!keepLight(&t));
    t.magic.bx = t.p.x;
    t.y = .15f;
    assert(!keepLight(&t));
    t.y = 0;
    t.shield = 1;
    t.fight.parry = 3;
    hurt(&t, n, false);
    assert(keepLight(&t) && t.p.hp == 100); // Don't spend the reflection on a timed parry.
    t.invul = 0;
    t.enemy[n].stun = 0;
    fire(&t, n, 0, t.p.x, t.p.z + .45f, PI, 4, 18);
    combat(&t, (Cmd){.held = L});
    assert(!keepLight(&t) && t.p.hp == 100 && t.fight.shots[0].reflected);
    assert(t.fight.shots[0].owner == -1);
    for (int k = 0; k < 20 && t.fight.shots[0].left > 0; ++k)
        combat(&t, (Cmd){0});
    assert(t.enemy[n].hp < encounters[n].hp && !t.fight.shots[0].left);
    glowSpell(&t);
    t.shield = 1;
    t.p.school |= HAS_CUFF | 2 * CUFF_RUNE;
    guardMagic(&t, n);
    assert(t.magic.beacon && !keepLight(&t));
    glowSpell(&t);
    t.fight.glow = 1;
    deepTick(&t);
    assert(!t.fight.lampGuard);
    glowSpell(&t);
    t.magic.beacon = 1;
    tickMagic(&t);
    assert(!t.fight.lampGuard);
}

static void melting(void) {
    const int n = CRYPT_FOES;
    static Game t;
    for (int chill = 0; chill <= 21; ++chill)
        for (int spare = 0; spare <= 1; ++spare) {
            meeting(&t, n);
            fitted(&t, GREENWRIGHT);
            castGrowing(&t);
            Enemy *e = &t.enemy[n];
            e->state = WARNING;
            e->stun = 0;
            e->wind = 8;
            e->aim = PI;
            e->chill = chill;
            int ticks = releaseDelay(e);
            t.magic.shelter = ticks + spare;
            assert(rootsInTime(&t, n) == (spare != 0));
            for (int i = 0; i < ticks; ++i) {
                assert(releaseDelay(e) == ticks - i && !e->attacks);
                tickMagic(&t);
                assert(combat(&t, (Cmd){0}));
            }
            assert(e->attacks == 1 && (t.p.hp == 100) == (spare != 0));
        }
}

static void awayFromShelter(void) {
    Game t;
    const int n = ROAD_HOUND;
    meeting(&t, n);
    fitted(&t, GREENWRIGHT);
    t.mana = ROOT_COST - 1;
    castGrowing(&t);
    assert(!t.magic.shelter && !keepRoots(&t));
    t.mana = 100;
    castGrowing(&t);
    assert(keepRoots(&t));
    t.magic.x += ROOT_CIRCLE + .01f;
    assert(!keepRoots(&t));
    hurt(&t, n, false);
    assert(!t.magic.shelter && !t.fight.rootGuard && t.p.hp == 100 - (species[HOUND].damage + 1) / 2);
    t.shield = 1;
    t.p.school |= HAS_CUFF | 3 * CUFF_RUNE;
    guardMagic(&t, n);
    assert(t.magic.shelter && !keepRoots(&t));
    meeting(&t, n);
    fitted(&t, GREENWRIGHT);
    castGrowing(&t);
    t.magic.shelter = 1;
    tickMagic(&t);
    assert(!t.fight.rootGuard && t.magic.roots);
    meeting(&t, n);
    fitted(&t, GREENWRIGHT);
    t.p.school |= ROOT_REACH;
    t.enemy[n].hp = 0;
    castGrowing(&t);
    assert(!t.magic.roots && t.mana == 100);
    t.enemy[n].hp = 20;
    castGrowing(&t);
    assert(t.enemy[n].stun == 87 && !t.magic.shelter && !t.fight.rootGuard);
    meeting(&t, n);
    fitted(&t, GREENWRIGHT);
    castGrowing(&t);
    enter(&t, HOME, 0, -1);
    assert(!t.fight.rootGuard && !t.magic.shelter && !t.magic.roots);
}

static void holdAgainstWind(int n) {
    float push[3];
    for (int i = 0; i < 3; ++i) {
        Game t;
        meeting(&t, n);
        // Beyond the short spell's snare, still inside a gust.
        t.p.z = t.enemy[n].z - 3.9f;
        assert(!solid(t.p.area, t.p.x, t.p.z, .3f));
        assert(clear(t.p.area, t.p.x, t.p.z, t.enemy[n].x, t.enemy[n].z));
        if (i)
            fitted(&t, GREENWRIGHT);
        castGrowing(&t);
        assert(!t.enemy[n].stun);
        if (i == 2)
            t.magic.x += ROOT_CIRCLE + .2f;
        assert(t.magic.shelter && keepRoots(&t) == (i == 1));
        Enemy *e = t.enemy + n;
        e->aim = PI;
        e->drive = GUST;
        Point start = {t.p.x, t.p.z};
        for (int j = 0; j < GUST && e->drive; j++)
            huff(&t, n);
        assert(!e->drive && !t.magic.shelter && !t.fight.rootGuard);
        assert(t.p.hp == (i == 1 ? 100 : 100 - (species[encounters[n].kind].damage + 1) / 2));
        push[i] = dist(t.p.x - start.x, t.p.z - start.z);
        if (i == 1) {
            assert(e->wait == species[encounters[n].kind].rest && !e->stun);
            // A second blast gets through if the spell isn't renewed.
            t.invul = e->wait = e->hitWave = 0;
            e->drive = GUST;
            huff(&t, n);
            assert(t.p.hp == 100 - species[encounters[n].kind].damage && t.p.z < start.z);
        }
    }
    printf("%s wind, ordinary shelter %.2f, in roots %.2f, walked out %.2f\n",
           encounters[n].name, push[0], push[1], push[2]);
    fflush(stdout);
    assert(push[0] > 1 && !push[1] && push[2] == push[0]);
}

// An earned counter must hit. A free second roll cannot mint stamina,
// and a discounted roll can never return more than half its price.
static void landTheCut(void) {
    for (int k = 0; k <= 3; ++k) {
        for (int option = 0; option < 4; ++option) {
            Game t;
            meeting(&t, ROAD_HOUND);
            fitted(&t, GLASS_WALKER);
            t.p.xp = (int[]){400, 550, 1700, 4950}[k];
            t.p.blades = 60;
            if (option == 1)
                t.p.outfit = STORMWEAVE;
            if (option == 2)
                t.fight.glide = 5;
            float quoted = rollStamina(&t);
            t.energy = 60;
            travel(&t, (Cmd){.held = B, .hit = B, .x = 1});
            int price = option == 1 ? 18 : option == 2 ? 0 : 25;
            assert(quoted == price);
            assert(t.dodge && t.energy == 60 - price && t.fight.action.rollPaid == price);
            for (int i = 0; i < 30 && t.dodge; ++i)
                travel(&t, (Cmd){0});
            assert(!t.dodge && t.fight.action.slip == 19 + (k ? 8 : 0));
            // Use the same range after the dodge, to isolate the cost.
            Enemy *target = t.enemy + ROAD_HOUND;
            t.p.x = target->x;
            t.p.z = target->z - 1.5f;
            t.face = t.p.yaw = option == 3 ? PI : 0;
            if (option == 3)
                target->z += 12;
            int before = target->hp;
            t.energy = 40;
            attackStep(&t, (Cmd){.hit = X, .held = X});
            assert(t.attack && t.fight.action.form == SLIPCUT);
            for (int i = 0; i < 30 && t.attack; ++i)
                attackStep(&t, (Cmd){0});
            int reward = option >= 2 || k < 2 ? 0 : k == 2 ? 6 : option == 1 ? 9 : 10;
            assert((target->hp < before) == (option != 3));
            assert(t.energy == 40 + reward);
        }
    }
    puts("PASS a paid, light and free roll and a missed cut at all four costs");
}

// A gift stays on its stand. Compare each one to the same traveler,
// with and without a matching field style and its shorter spell.
static void giftsOnTheRoad(void) {
    int n = ROAD_HOUND;
    Game t;
    for (int shortCast = 0; shortCast < 2; ++shortCast) {
        int glow = 0, chill = 0;
        for (int bits = 0; bits < 4; ++bits) {
            meeting(&t, n);
            unsigned gifts = ((bits & 1) ? 1u << STAYED_WAVE : 0) | ((bits & 2) ? 1u << POCKET_DARK : 0);
            t.p.oddities = gifts;
            if (shortCast)
                fitted(&t, GLASS_WALKER);
            frostSpell(&t);
            if (!bits)
                chill = t.enemy[n].chill;
            assert(chill > 0 && t.enemy[n].chill == chill + ((bits & 1) ? 60 : 0));
            assert(t.mana == 100 - frostCost(&t.p));

            meeting(&t, n);
            t.p.oddities = gifts;
            if (shortCast) {
                fitted(&t, LANTERN_KEEPER);
                t.p.school |= BRIEF_GLOW;
            }
            glowSpell(&t);
            if (!bits)
                glow = t.fight.glow;
            int extra = GLOW_TICKS / 3 / (shortCast ? 2 : 1);
            assert(glow > 0 && t.fight.glow == glow + ((bits & 2) ? extra : 0));
        }
    }
    // The parade pays no cash itself. Its one extra coin may not
    // follow us into the next transaction, even with a full purse.
    for (int spare = 0; spare < 3; ++spare) {
        t = (Game){.page = PLAY, .p = {.area = TRAINING, .hp = 100, .gold = MAX_COINS - spare,
                                       .oddities = 1u << ROYAL_LIST}};
        t.enemy[BOLT].hp = 1;
        strike(&t, BOLT, SWORD, 10);
        assert(t.enemy[BOLT].hp <= 0 && t.p.gold == MAX_COINS - spare + !!spare && !t.receipt.listCoin);
        t.p.gold = 3;
        giveCoins(&t, 1);
        assert(t.p.gold == 4);
    }
    puts("PASS an extra second of Frost, longer light under either lens and a coin at the parade");
}

static void listAndPurse(void) {
    static const struct { int foe, coins; } trips[] = {
        {ROAD_HOUND, 8}, {CRYPT_FOES, 2}, {UNDERTOW, 40},
    };
    int misses = 0;
    for (int k = 0; k < COUNT(trips); ++k) {
        int n = trips[k].foe;
        for (int list = 0; list < 2; ++list) {
            int prize = trips[k].coins + list;
            int space[] = {0, 1, prize - 1, prize, MAX_COINS};
            for (int i = 0; i < COUNT(space); ++i) {
                Game t;
                meeting(&t, n);
                if (list)
                    t.p.oddities |= 1u << ROYAL_LIST;
                t.p.gold = MAX_COINS - space[i];
                int before = t.p.gold;
                t.enemy[n].hp = 1;
                strike(&t, n, SWORD, 100);
                int paid = prize < space[i] ? prize : space[i];
                assert(t.enemy[n].hp <= 0 && t.p.gold == before + paid && t.notice);
                char part[24];
                snprintf(part, sizeof part, "+%d coin", paid);
                if (paid ? !strstr(t.msg, part) : strstr(t.msg, "coin") != NULL) {
                    fprintf(stderr, "Purse grew by %d. Message: %s\n", paid, t.msg);
                    ++misses;
                }
                strike(&t, n, SWORD, 100);
                assert(t.p.gold == before + paid);
                assert(!t.receipt.listCoin);
                t.p.gold = 0;
                giveCoins(&t, 5);
                assert(t.p.gold == 5);
            }
        }
    }
    assert(!misses);
    puts("PASS King's Shopping List and purse agree on road, sentinel and Undertow");
}

void fieldcraftChecks(void) {
    listAndPurse();
    giftsOnTheRoad();
    landTheCut();
    pairedStyles();
    roadAndCrypt(ROAD_HOUND);
    roadAndCrypt(CRYPT_FOES);
    roadAndCrypt(UNDERTOW);
    beforeAndAfter();
    throughTheSwing();
    melting();
    oldIce();
    keepTheLamp();
    awayFromShelter();
    holdAgainstWind(WORK_FOES + 3);
    holdAgainstWind(HOLLOW_FOES + 2);
    puts("PASS ranks, fitting, marks, Frost fan, reflection, shelter and loss of footing");
}
