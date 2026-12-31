// Six ways of fighting on five sorts of ground. Fixtures, not journeys: one
// veteran's kit, set down near real opponents, with the same delayed hands
// that tried the Low Crypt. They see the warning strip and the two prompts,
// 9, 13 or 17 ticks late. Prints a table. It doesn't judge anybody.
#include "beats.h"
#include "everywhere.h"
#include "fieldcraft.h"
#include "level.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

enum { OPEN_PAIR, SNOW_CROWD, SLINGERS, NO_REST, BIG_ONE, GROUNDS };
static const struct {
    const char *name;
    float x, z;
    int foes[8];
} arena[GROUNDS] = {
    [OPEN_PAIR] = {"Open pair", 44, -26, {ASH_WOLVES, ASH_WOLVES + 1, -1}},
    [SNOW_CROWD] = {"Snow crowd", 0, -9.4f, {WINTER_FOES, WINTER_FOES + 1, WINTER_FOES + 4, -1}},
    [SLINGERS] = {"Slingers", 0, -9, {GULLY_FOES + 4, GULLY_FOES + 5, -1}},
    [NO_REST] = {"No rest", 0, -9, {GULLY_FOES, GULLY_FOES + 1, GULLY_FOES + 4, GULLY_FOES + 2, GULLY_FOES + 5, GULLY_FOES + 3, -1}},
    [BIG_ONE] = {"Big one", -18, -7, {QUARRY_FOES, -1}},
};
static const char *const kitName[] = {"Hearthguard", "Glasswalker", "Lantern Keeper", "Greenwright", "Both marks", "Unmarked"};
static const int hands[] = {MEASURED, LEARNED, RUSH};
static const char *const policyName[] = {"Measured", "Learned", "Rush"};

typedef struct {
    int won, ticks, lost, hits, tricks, calls, windows, open, shortest;
} Round;

static Save veteran(int kit, int where) {
    Save p = everywhere;
    p.hp = 100;
    p.xp = 12857;
    p.flags |= ARMED;
    p.blades = p.archery = p.magic = p.defense = p.exploration = p.crafting = 38;
    p.maul = 1;
    p.school |= TUB_LESSON | PAN_LESSON | BED_LESSON;
    p.outfit = 0;
    p.riding = 0;
    p.weapon = kit == LANTERN_KEEPER ? STAFF : SWORD;
    int fit = kit == GLASS_WALKER ? QUICK_GRIP : kit == HEARTH_GUARD || kit == TWO_STYLES ? HEAVY_GRIP : ORIGINAL_GRIP;
    p.trials = YARD_ENTERED | FITTING_PAID | (unsigned)fit * FITTING;
    p.arms &= ~((unsigned)LONG_READY | (unsigned)ARM_READY << BODKIN);
    p.sunMark = kit == UNMARKED ? 0 : marks[fieldStyles[kit == TWO_STYLES ? HEARTH_GUARD : kit].skill].id;
    p.moonMark = kit == TWO_STYLES ? marks[CRAFT].id : 0;
    p.area = encounters[arena[where].foes[0]].area;
    p.x = arena[where].x, p.z = arena[where].z;
    memset(p.jobs, 0, sizeof p.jobs);
    if (where == OPEN_PAIR)
        p.jobs[HUNT] = OAT_WOLVES;
    if (where == SLINGERS || where == NO_REST)
        p.gully = READ_GULLY | ENTERED_GULLY;
    if (where == BIG_ONE)
        p.wild = READ_HUNTS | ENTERED_WILD | 7 * WILD_SIGNS;
    p.clock = 11 * DAY_TICKS / 24;
    return p;
}
static bool shooter(int n) {
    int k = encounters[n].kind;
    return k == WISP || k == SLINGER || k == FLURRY || k == MOTHLIGHT;
}
static Cmd toward(int n) {
    Point from = {g.p.x, g.p.z}, enemy = {g.enemy[n].x, g.enemy[n].z}, to = enemy;
    if (!walkableLine(g.p.area, from, enemy, .32f))
        nextStep(g.p.area, from, enemy, .32f, &to);
    float turn = atan2f(enemy.x - from.x, enemy.z - from.z) - g.p.yaw;
    Cmd c = {.turn = clamp(remainderf(turn, 2 * PI) * 3, -1, 1)};
    if (dist(enemy.x - from.x, enemy.z - from.z) > 1.7f) {
        float angle = atan2f(to.x - from.x, to.z - from.z) - g.p.yaw;
        c.x = sinf(angle), c.z = cosf(angle);
    }
    return c;
}
static Round meet(int where, int kit, int mode, int hand, int delay) {
    memset(&g, 0, sizeof g);
    resume(&g, veteran(kit, where));
    g.page = PLAY;
    g.opt.mode = mode;
    g.opt.guide = g.opt.assist = 1;
    g.mana = g.energy = 100;
    for (int i = 0; i < FIELD_STYLES; ++i)
        assert(styleReady(&g.p, i) == (kit == i || (kit == TWO_STYLES && (i == HEARTH_GUARD || i == GREENWRIGHT))));
    Practice p = {.kit = kit, .policy = hands[hand], .seed = delay, .renew = true};
    for (int i = 0; i < 8; ++i) // Feet on the ground first
        step(&g, (Cmd){0});
    int spell = 0;
    Round r = {.shortest = 999};
    int run = 0;
    for (int f = 0; arena[where].foes[f] >= 0; ++f) {
        int n = arena[where].foes[f];
        assert(g.enemy[n].hp > 0 || f);
        nextOpponent(&p, false);
        for (int i = 0; g.enemy[n].hp > 0 && !g.enemy[n].fading; ++i) {
            if (i == 4800)
                return r; // Never caught up with it
            int id = frameOpponent(&g);
            bool seen = id >= 0 && !g.enemy[id].fading;
            Cue cue = {.bar = seen ? warningStrip(&g, id) : -1, .caller = seen && dist(g.enemy[id].x - g.p.x, g.enemy[id].z - g.p.z) < (kit == GLASS_WALKER ? FROST_REACH : 9),
                       .ice = seen ? glassCue(&g, id) : NO_ICE_STEP, .sheltered = keepRoots(&g),
                       .mirror = keepLight(&g) && (!g.magic.shelter || g.shield),
                       .counter = g.fight.action.counter > 1 && g.p.weapon && !g.attack && !g.dodge,
                       .glide = g.fight.glide && !g.dodge && !g.y && styleReady(&g.p, GLASS_WALKER),
                       .spark = seen && shooter(id)};
            if (cue.ice == ROLL_ON_ICE)
                ++run;
            else if (run) {
                ++r.windows, r.open += run;
                if (run < r.shortest)
                    r.shortest = run;
                run = 0;
            }
            // The label comes back when there's mana and nothing's already
            // waiting. One try every second and a half is plenty.
            spell -= spell > 0;
            bool idle = !g.attack && !g.cool && !g.dodge && !g.y, slowed = id >= 0 && g.enemy[id].chill > 60;
            bool cast = idle && !spell && !slowed && !keepLight(&g) && !keepRoots(&g) && g.mana >= 30;
            p.prepared = !cast;
            unsigned held = buttons(&p, cue, kit == TWO_STYLES && f % 2);
            if (cast && p.prepared)
                spell = 90;
            Cmd c = toward(n);
            if (p.stand)
                c.x = c.z = 0;
            c.held = held, c.hit = held & ~p.last, p.last = held;
            if (held & B)
                c.x = 0, c.z = 1;
            int hp = g.p.hp, counter = g.fight.action.counter, glide = g.fight.glide;
            bool roots = g.fight.rootGuard, light = g.fight.lampGuard;
            Point at = {g.p.x, g.p.z};
            step(&g, c);
            ++r.ticks;
            if (dist(g.p.x - at.x, g.p.z - at.z) > 3 || g.p.hp <= 0 || g.page != PLAY) {
                r.lost += hp, ++r.hits;
                return r;
            }
            if (g.p.hp < hp)
                r.lost += hp - g.p.hp, ++r.hits;
            r.tricks += (g.fight.action.counter == BRACE_REPLY && counter < BRACE_REPLY) || (g.fight.glide && !glide) ||
                        (roots && !g.fight.rootGuard && g.invul == 48 && g.p.hp == hp) ||
                        (light && !g.fight.lampGuard && g.fight.action.counter > 45 && counter < 45);
        }
    }
    r.won = 1;
    r.calls = p.warnings;
    return r;
}
void stylesTable(void) {
    puts("ground,kit,mode,hands,delay,won,ticks,lost,hits,tricks,warnings,windows,open,shortest");
    for (int where = 0; where < GROUNDS; ++where)
        for (int kit = 0; kit < COUNT(kitName); ++kit)
            for (int mode = 0; mode < 3; ++mode)
                for (int hand = 0; hand < COUNT(hands); ++hand)
                    for (int delay = 0; delay < 3; ++delay) {
                        Round r = meet(where, kit, mode, hand, delay);
                        printf("%s,%s,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", arena[where].name, kitName[kit], mode,
                               policyName[hand], 9 + 4 * delay, r.won, r.ticks, r.lost, r.hits, r.tricks, r.calls,
                               r.windows, r.open, r.windows ? r.shortest : 0);
                    }
}

// Three bows and a glass arrow, on the same five grounds. An archer who looks
// at the target, draws all the way and lets go. In close they step back.
typedef struct {
    int won, ticks, lost, shots, full;
} Volley;
static Volley loose(int where, int limb, bool glass, bool draw, int mode, int late, unsigned pets) {
    memset(&g, 0, sizeof g);
    Save p = veteran(UNMARKED, where);
    p.weapon = BOW;
    p.arms &= ~((unsigned)ARM_READY << HOPSCOTCH);
    p.hammer = (p.hammer & ~(LIMB_MASK | ARROW_LIGHT)) | PAID_LIMBS | (unsigned)limb | (glass ? ARROW_GLASS | ARROW_LIGHT : 0);
    p.pets = pets;
    p.flags |= DEED;
    assert(validHammer(&p) && validPets(&p) && bowLimb(&p) == limb && fireflyBow(&p) == glass);
    resume(&g, p);
    g.page = PLAY;
    g.opt.mode = mode;
    g.opt.guide = g.opt.assist = 1;
    g.mana = g.energy = 100;
    for (int i = 0; i < 8; ++i)
        step(&g, (Cmd){0});
    Volley v = {0};
    for (int f = 0; arena[where].foes[f] >= 0; ++f) {
        int n = arena[where].foes[f], held = 0, wait = 0;
        for (int i = 0; g.enemy[n].hp > 0 && !g.enemy[n].fading; ++i) {
            if (i == 4800)
                return v;
            Cmd c = toward(n);
            float away = dist(g.enemy[n].x - g.p.x, g.enemy[n].z - g.p.z);
            // Over the ground as well as past the trees. An arrow won't go through a hill.
            Point from = {g.p.x, g.p.z}, to = {g.enemy[n].x, g.enemy[n].z};
            bool sight = missileLine(g.p.area, from.x, from.z, to.x, to.z) &&
                         (g.p.area != FIELD || sweptShot(FIELD, from, surface(FIELD, from.x, from.z) + 1.23f, to, surface(FIELD, to.x, to.z) + 1.23f));
            if (sight && away < (draw ? weapon(BOW)->reach - 2 + stringExtra(limb) : 13))
                c.x = 0, c.z = away < 5 ? -1 : 0;
            int id = frameOpponent(&g), bar = id >= 0 && !g.enemy[id].fading ? warningStrip(&g, id) : -1;
            unsigned b = 0;
            wait = bar >= 0 ? wait + 1 : 0;
            if (wait == late && !g.dodge && g.energy > 30)
                b = B, c.x = 1, c.z = 0; // Out of the way, sideways
            else if (sight && (drawing(&g) ? g.fight.action.tension < STRING_POWER : fabsf(c.turn) < .2f && !g.attack && !g.cool && !g.dodge))
                b = draw ? L | SHOT : SHOT;
            else if (drawing(&g))
                b = L; // Let go
            if (drawing(&g) && g.fight.action.tension == STRING_POWER && held & SHOT && !(b & SHOT))
                ++v.full;
            c.held = b, c.hit = b & ~held, held = b;
            int hp = g.p.hp;
            Point at = {g.p.x, g.p.z};
            v.shots += !!(c.hit & SHOT);
            step(&g, c);
            ++v.ticks;
            if (dist(g.p.x - at.x, g.p.z - at.z) > 3 || g.p.hp <= 0 || g.page != PLAY) {
                v.lost += hp;
                return v;
            }
            if (g.p.hp < hp)
                v.lost += hp - g.p.hp;
        }
    }
    v.won = 1;
    return v;
}
void archeryTable(void) {
    static const int late[] = {9, 13, 17};
    const unsigned petsOut = (unsigned)MET_PET << STELLUM_PET | (unsigned)MET_PET << SASHA_PET |
                             (unsigned)BEST_OF_FRIENDS << (BOND + 3 * STELLUM_PET) | (unsigned)BEST_OF_FRIENDS << (BOND + 3 * SASHA_PET) |
                             WALKIES | ON_SHOULDER;
    int same = 0;
    puts("ground,limb,glass,draw,mode,delay,won,ticks,lost,shots,full");
    for (int where = 0; where < GROUNDS; ++where)
        for (int limb = 0; limb < LIMBS; ++limb)
            for (int how = 0; how < 3; ++how) // Quick, drawn, and drawn with a glass arrow
                for (int mode = 0; mode < 3; ++mode)
                    for (int d = 0; d < COUNT(late); ++d) {
                        bool glass = how == 2, draw = how > 0;
                        Volley v = loose(where, limb, glass, draw, mode, late[d], 0);
                        printf("%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", arena[where].name, limbName(limb), glass, draw, mode, late[d], v.won, v.ticks, v.lost, v.shots, v.full);
                        if (glass || d)
                            continue;
                        // The same hands with the dog out and somebody on a shoulder
                        Volley both = loose(where, limb, glass, draw, mode, late[d], petsOut);
                        same += !memcmp(&v, &both, sizeof v);
                        if (memcmp(&v, &both, sizeof v))
                            fprintf(stderr, "%s %s mode %d alone %d %d %d, with friends %d %d %d\n", arena[where].name, limbName(limb), mode, v.won, v.ticks, v.lost, both.won, both.ticks, both.lost);
                    }
    fprintf(stderr, "%d of %d fights exactly the same with two friends along\n", same, GROUNDS * LIMBS * 2 * 3);
}
