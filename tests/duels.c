// Sample ordinary steps in the controller driver. No probes in the game,
// no injected inputs. Save visits and the resulting trace independently.
#include "beats.h"
#include <stdlib.h>
#include "duels.h"
#include "fieldcraft.h"
#include "pilot.h"

bool watchingDuel;
typedef struct {
    int tick, hp, enemy[CRYPT_END - CRYPT_FOES], counter, glide, dodge, attack;
    float mana, energy, x, z;
    bool fighting, roots, lamp, broken, phase;
} FightSample;
typedef struct {
    int ticks, blows, dealt, hits, lost, healed, guards, parries, rolls, counters, cuts;
    int brace, glide, light, root, swings, spells, breaks, phase;
    float energy, mana, lowEnergy, lowMana, gainEnergy, gainMana;
    float travel, contact;
    int dry, spent, stagger, lamps;
} DuelLog;
static FightSample prior;
static DuelLog score;
static int first, stop;

static FightSample sample(const Game *t) {
    FightSample m = {.tick = routeTicks(), .hp = t->p.hp, .mana = t->mana, .energy = t->energy,
                .x = t->p.x, .z = t->p.z,
                .fighting = t->page == PLAY && t->p.area == encounters[first].area,
                .counter = t->fight.action.counter, .glide = t->fight.glide,
                .roots = t->fight.rootGuard, .lamp = t->fight.lampGuard,
                .dodge = t->dodge, .attack = t->attack, .broken = t->fight.broken,
                .phase = first == CRYPT_FOES && t->enemy[UNDERTOW].move};
    if (m.fighting)
        for (int i = first; i < stop; ++i)
            m.enemy[i - first] = t->enemy[i].hp > 0 ? t->enemy[i].hp : 0;
    return m;
}
static void begin(const Game *t, int lo, int hi) {
    assert(!watchingDuel && lo < hi && hi - lo <= (int)COUNT(prior.enemy));
    first = lo;
    stop = hi;
    watchingDuel = true;
    prior = sample(t);
    score = (DuelLog){.lowMana = prior.mana, .lowEnergy = prior.energy};
}

void startDuel(const Game *t) {
    begin(t, CRYPT_FOES, CRYPT_END);
}
void startHunt(const Game *t, int wolf) {
    assert(ashWolf(wolf) && ashWolf(wolf + 1));
    begin(t, wolf, wolf + 2);
}

void watchDuel(const Game *t) {
    FightSample p = prior, m = sample(t);
    prior = m;
    if (!p.fighting || !m.fighting)
        return; // Reloading also refreshes enemies and resources.
    ++score.ticks;
    if (first == CRYPT_FOES && (t->p.crypt & BEAT_UNDERTOW)) {
        if (p.enemy[UNDERTOW - CRYPT_FOES] > 0)
            printf("Surrender at tick %d hp %d\n", m.tick, m.hp);
        for (int i = 0; i < PROJECTILES; i++) {
            const Missile *b = t->fight.shots + i;
            assert(b->left <= 0 || b->owner < UNDERTOW_WISPS || b->owner >= CRYPT_END);
        }
    }
    // A defeat restores all three bars and repopulates the Crypt on
    // the same tick. Cap lost health at what remained. Keep the refill,
    // return trip and recreated wisps out of the combat totals.
    if (first == CRYPT_FOES && p.z > CRYPT_LINE && m.z <= CRYPT_LINE && m.z == refugeAt(CRYPT)) {
        assert(m.hp == 100 && m.mana == 100 && m.energy == 100);
        ++score.hits;
        score.lost += p.hp;
        printf("Lamp took last %d at tick %d from %.2f %.2f\n", p.hp, m.tick, p.x, p.z);
        return;
    }
    float moved = dist(m.x - p.x, m.z - p.z);
    score.travel += moved;
    score.gainMana += fmaxf(m.mana - p.mana, 0);
    score.gainEnergy += fmaxf(m.energy - p.energy, 0);
    score.dry += m.mana <= .01f;
    score.spent += m.energy < rollStamina(t);
    score.stagger += m.broken;
    int wound = p.hp - m.hp;
    if (wound > 0) {
        ++score.hits;
        score.lost += wound;
        // Displacement on unshielded hit ticks includes ordinary motion.
        if (t->fight.hurtTime)
            score.contact += moved;
        if (t->shield || (!p.broken && m.broken))
            ++score.guards;
    } else
        score.healed -= wound;
    if (m.phase && !p.phase)
        ++score.phase;
    for (int i = first; i < stop; ++i) {
        // Ignore overkill. Wisps vanish when the captain falls. Never
        // credit those as hits.
        if (i >= UNDERTOW_WISPS && m.enemy[UNDERTOW - CRYPT_FOES] <= 0)
            continue;
        // The ringing tick can introduce and defeat a lantern before
        // the next sample. Count from its actual starting health then.
        int hp = i >= UNDERTOW_WISPS && m.phase && !p.phase
                     ? encounters[i].hp
                     : p.enemy[i - first];
        int loss = hp - m.enemy[i - first];
        if (loss > 0) {
            if (getenv("CROWN_SPLIT"))
                printf("Hit %d at %d from %d to %d, in %d, xp %d\n", i, m.tick,
                       hp, m.enemy[i - first], t->p.area, t->p.xp);
            ++score.blows;
            if (i >= UNDERTOW_WISPS && !m.enemy[i - first])
                ++score.lamps;
            score.dealt += loss;
        }
    }
    score.energy += fmaxf(p.energy - m.energy, 0);
    score.mana += fmaxf(p.mana - m.mana, 0);
    score.lowEnergy = fminf(score.lowEnergy, m.energy);
    score.lowMana = fminf(score.lowMana, m.mana);
    score.rolls += m.dodge > p.dodge;
    score.breaks += m.broken && !p.broken;
    if (m.attack > p.attack) {
        int form = t->fight.action.form;
        ++score.swings;
        score.counters += form == RIPOSTE;
        score.cuts += form == SLIPCUT;
        score.spells += t->attackId == STAFF;
    }
    bool braced = m.counter == BRACE_REPLY && m.counter >= p.counter;
    bool perfect = m.counter > BRACE_REPLY && m.counter >= p.counter;
    bool turned = perfect && p.lamp && !m.lamp;
    bool caught = p.roots && !m.roots && t->invul == 48 && wound <= 0;
    bool glide = m.glide && !p.glide;
    score.parries += perfect;
    score.brace += braced;
    score.light += turned;
    score.root += caught;
    score.glide += glide;
    if (getenv("CROWN_SPLIT") && (braced || perfect || caught || glide || wound > 0 ||
        (m.attack > p.attack && (t->fight.action.form == SLIPCUT || t->fight.action.form == RIPOSTE))))
        printf("Contact %d cost %d brace %d perfect %d glide %d light %d root %d counter %d form %d %s\n",
            m.tick, wound, braced, perfect, glide, turned, caught, m.counter,
            m.attack ? t->fight.action.form : -1, t->msg);
}
static void report(const char *leg, DuelLog s) {
    printf("%s ticks %d attacks %d staff %d contacts %d damage %d taken %d hits %d healed %d "
           "blocks %d parries %d breaks %d rolls %d ripostes %d slipcuts %d brace %d glide %d "
           "mirror %d roots %d phase %d spent %.1f %.1f low %.1f %.1f\n",
        leg, s.ticks, s.swings, s.spells, s.blows, s.dealt, s.lost, s.hits, s.healed, s.guards, s.parries,
        s.breaks, s.rolls, s.counters, s.cuts, s.brace, s.glide, s.light, s.root, s.phase,
        s.energy, s.mana, s.lowEnergy, s.lowMana);
    printf("Pace %s distance %.2f hitSteps %.2f gained %.1f %.1f empty %d tired %d "
           "guardLost %d summoned %d\n", leg, s.travel, s.contact, s.gainEnergy, s.gainMana,
           s.dry, s.spent, s.stagger, s.lamps);
}

void reportPractice(int fell) {
    assert(watchingDuel && first == CRYPT_FOES && score.ticks > 0);
    watchingDuel = false;
    if (fell)
        printf("Refuge at tick %d after the lamp restored health\n", prior.tick);
    report("Duel", score);
}

void finishHunt(void) {
    assert(watchingDuel && ashWolf(first));
    assert(score.dealt == encounters[first].hp + encounters[first + 1].hp);
    assert(!prior.enemy[0] && !prior.enemy[1]);
    watchingDuel = false;
    report("Wolves", score);
}

int finishDuel(int kit) {
    watchingDuel = false;
    DuelLog s = score;
    // Do not confuse winning with using the style, or a successful
    // parry with an early block. Ordinary equipment must win too.
    assert(s.phase == 1 && s.blows && s.swings && s.dealt >= encounters[UNDERTOW].hp);
    assert(s.lowEnergy >= 0 && s.lowMana >= 0);
    assert(!!s.brace == (kit == HEARTH_GUARD || kit == TWO_STYLES));
    assert(!!s.glide == (kit == GLASS_WALKER));
    assert(!!s.light == (kit == LANTERN_KEEPER));
    assert(!!s.root == (kit == GREENWRIGHT || kit == TWO_STYLES));
    if (s.light || s.brace)
        assert(s.counters && (s.light ? s.parries : s.guards));
    if (s.glide)
        assert(s.rolls && s.cuts);
    report("Duel", s);
    return s.lamps;
}
