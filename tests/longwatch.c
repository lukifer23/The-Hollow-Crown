#include "charge.h"
#include "conversations.h"
#include "duels.h"
#include "everywhere.h"
#include "pilot.h"
#include <string.h>

// Who lit one lamp? Every step in order, every step out of order, and what the
// two things are worth beside the ones that you've had all along.
static Save onTheTrail(int step) {
    Save p = everywhere;
    p.arms = (p.arms & ~(unsigned)LAMP_RECORD) | (unsigned)step * LAMP_STEP;
    p.outfit = WAYFARER;
    p.area = FIELD, p.x = -.07f, p.z = 1;
    return p;
}
static void lampRecords(void) {
    for (int step = 0; step < 8; step++) {
        Save p = onTheTrail(step), back;
        assert(valid(&p) == (step <= OWL_CARVED));
        if (step > OWL_CARVED)
            continue;
        assert(writeSave(2, &p) && load(2, &back) == 1 && back.arms == p.arms);
        assert(ownsLongwatch(&p) == (step >= BLADE_LIFTED) && canWear(&p, WARDEN_PLATE) == (step == OWL_CARVED));
        assert(sideDone(&p, SIDE_LAMP) == (step == OWL_CARVED));
        assert(sideOpen(&p, SIDE_LAMP) == (step < OWL_CARVED) && (lampSite(&p) < 0) == (step == OWL_CARVED));
        p.arms |= LONG_READY;
        p.arms &= ~((unsigned)ARM_READY << BODKIN);
        assert(valid(&p) == (step >= BLADE_LIFTED));
        p.outfit = WARDEN_PLATE;
        assert(valid(&p) == (step == OWL_CARVED));
        p.arms |= (unsigned)ARM_READY << BODKIN; // One sword at a time
        assert(!valid(&p));
    }
    Save p = onTheTrail(TORN_PAGE);
    p.hold &= ~TURNED_PAGE;
    assert(!valid(&p));
}
static void visit(Game *v, int site) {
    v->p.area = sites[site].area, v->p.x = sites[site].x, v->p.z = sites[site].z;
    v->page = PLAY;
    *v->msg = 0;
    interact(v, site);
}
static void lampInOrder(void) {
    Game v = {.p = onTheTrail(LAMP_UNREAD), .page = PLAY};
    // The sword doesn't come up for somebody who hasn't asked whose it is.
    visit(&v, STANDING_BLADE);
    assert(!ownsLongwatch(&v.p) && strstr(v.msg, "leave it alone"));
    visit(&v, EAST_BARRICADE);
    assert(!lampTrail(&v.p) && *v.msg && strlen(v.msg) < 158);
    static const int order[] = {WATCH_LOG, EAST_BARRICADE, STANDING_BLADE, RIVER_WARDEN, BROCK};
    for (int step = 0; step < COUNT(order); step++) {
        for (int early = step + 1; early < COUNT(order); early++) {
            visit(&v, order[early]);
            assert(lampTrail(&v.p) == step);
        }
        assert(lampSite(&v.p) == order[step] && sideSite(&v.p, SIDE_LAMP) == order[step]);
        const int xp = v.p.xp;
        visit(&v, order[step]);
        Save out = v.p; // The visit stands on the very spot, which can be inside a shelf
        out.area = FIELD, out.x = -.07f, out.z = 1;
        assert(lampTrail(&v.p) == step + 1 && v.save && valid(&out) && strlen(v.msg) < 158);
        assert(v.p.xp - xp == (step == 4 ? 60 : 0));
        Save once = v.p;
        visit(&v, order[step]);
        assert(v.p.arms == once.arms && v.p.xp == once.xp);
    }
    assert(canWear(&v.p, WARDEN_PLATE) && longReady(&v.p));
    int told = 0; // The journal has been asking for a long time
    for (int row = 0; row < recapCount(&v.p); row++) {
        const StoryCard card = storyCard(&v.p, row);
        told += card.quest == Q_LIGHT && card.question && strstr(card.question, "We do");
    }
    assert(told == 1);
    // Dot can hand it over as well.
    v.p = onTheTrail(VEIL_ANSWERED);
    visit(&v, DOT);
    assert(lampTrail(&v.p) == OWL_CARVED && strstr(v.msg, "good at owls"));
}
static void threeSwords(void) {
    Save p = onTheTrail(BLADE_LIFTED);
    p.weapon = SWORD;
    p.arms |= 3; // Bodkin as well
    p.arms &= ~((unsigned)ARM_READY << BODKIN);
    static const char *const ring[] = {"Bodkin", "Longwatch", "Sunsteel", "Bodkin"};
    for (int i = 0; i < COUNT(ring); i++) {
        assert(hasPair(&p, SWORD) && !strcmp(pairName(&p, SWORD), ring[i]));
        assert(equipArm(&p, SWORD, true) && valid(&p) && !strcmp(gearName(&p, SWORD), ring[i]));
    }
    p.arms &= ~(3u | (unsigned)ARM_READY << BODKIN); // Without it there are only two
    assert(!strcmp(pairName(&p, SWORD), "Longwatch") && equipArm(&p, SWORD, true) && longReady(&p));
    assert(equipArm(&p, SWORD, true) && !longReady(&p) && valid(&p));
    // The spare roll remembers which.
    p.xp = p.xp < ROLL_XP ? ROLL_XP : p.xp;
    assert(rollEarned(&p) && equipArm(&p, SWORD, true));
    p.spare = tieRoll(&p);
    assert(p.spare & LONG_ROLL && valid(&p));
    assert(equipArm(&p, SWORD, true) && !longReady(&p));
    Save out;
    assert(layOut(&p, &out) && longReady(&out) && !(out.spare & LONG_ROLL) && valid(&out));
    p.arms &= ~(7u * LAMP_STEP); // A roll can't hold what nobody found
    assert(!layOut(&p, NULL));
}
static Game facingOne(bool tall, bool plate) {
    Game v = {.p = onTheTrail(OWL_CARVED), .page = PLAY};
    v.p.weapon = SWORD;
    v.p.sunMark = v.p.moonMark = 0;
    v.p.arms &= ~((unsigned)ARM_READY << BODKIN | LONG_READY);
    if (tall)
        v.p.arms |= LONG_READY;
    v.p.outfit = plate ? WARDEN_PLATE : WAYFARER;
    v.opt.mode = 1;
    v.energy = v.mana = 100;
    v.shield = true;
    return v;
}
static void whatTheyreWorth(void) {
    int foe = -1, heavy = -1;
    for (int i = 0; i < ENCOUNTERS; i++) {
        if (encounters[i].kind == HOUND && foe < 0)
            foe = i;
        if (encounters[i].kind == HEDGEBACK && heavy < 0)
            heavy = i;
    }
    assert(foe >= 0 && heavy >= 0);
    // A blow on the shield goes into one sword and not the other. It keeps three.
    for (int tall = 0; tall < 2; tall++) {
        Game v = facingOne(tall, false);
        for (int blow = 1; blow <= 5; blow++) {
            v.invul = 0, v.energy = 100, v.p.hp = 100;
            hurt(&v, foe, false);
            assert(v.fight.kept == (tall ? blow < KEPT_MOST ? blow : KEPT_MOST : 0));
            assert(keptPower(&v) == v.fight.kept * KEPT_BLOW);
        }
        for (int i = 0; i < KEPT_TICKS; i++)
            keptTick(&v);
        assert(!v.fight.kept); // And not for ever
        v.shield = false, v.invul = 0;
        hurt(&v, foe, false);
        assert(!v.fight.kept); // It has to be the shield
    }
    // Put it away and it's gone.
    Game v = facingOne(true, false);
    hurt(&v, foe, false);
    assert(v.fight.kept == 1);
    v.p.weapon = BOW;
    assert(!keptPower(&v));
    keptTick(&v);
    assert(!v.fight.kept);
    // The plate: a heavy blow costs a shield no more than any other, and a roll costs more.
    Game light = facingOne(false, false), plate = facingOne(false, true);
    light.p.area = plate.p.area = encounters[heavy].area; // Past the gold line, beside it
    light.p.x = plate.p.x = encounters[heavy].x, light.p.z = plate.p.z = encounters[heavy].z;
    assert(!behindLine(&light, heavy) && heavyBlow(&light, heavy));
    hurt(&light, heavy, false), hurt(&plate, heavy, false);
    assert(100 - light.energy > 2.9f * (100 - plate.energy) && 100 - plate.energy > 0);
    light = facingOne(false, false), plate = facingOne(false, true);
    hurt(&light, foe, false), hurt(&plate, foe, false);
    assert(light.energy == plate.energy && light.p.hp == plate.p.hp);
    assert(rollStamina(&plate) > rollStamina(&light) + 3);
    // Slower and a little lighter than Sunsteel until it has something to give back.
    Game sun = facingOne(false, false), tall = facingOne(true, false);
    assert(damage(&sun, SWORD) - damage(&tall, SWORD) == 2 && weaponDelay(&tall.p, SWORD) - weaponDelay(&sun.p, SWORD) == 6);
    assert(weaponReach(&tall.p, SWORD) > weaponReach(&sun.p, SWORD) && weaponReach(&tall.p, SWORD) < 3.6f);
    printf("PASS Longwatch does %d and up to %d, Sunsteel %d. A roll costs %.1f in plate and %.1f without\n",
           damage(&tall, SWORD), damage(&tall, SWORD) + KEPT_MOST * KEPT_BLOW, damage(&sun, SWORD), rollStamina(&plate), rollStamina(&light));
}
void oneLampChecks(void) {
    lampRecords();
    lampInOrder();
    threeSwords();
    whatTheyreWorth();
    puts("PASS one lamp, five steps in one order, three swords in a ring and a suit of plate");
}

// Three blows on the shield, and then one cut. Buttons only.
static void giveItBack(int n) {
    int most = 0, before = 0, answered = 0;
    bool shown = false;
    for (int i = 0; i < 5400 && g.enemy[n].hp > 0; i++) {
        Cmd c = duel(n, true);
        const Enemy *e = g.enemy + n;
        const bool near = dist(e->x - g.p.x, e->z - g.p.z) < 2.6f;
        if (!answered && g.fight.kept < KEPT_MOST)
            c.held = e->wind || near ? L : 0, c.hit = 0; // Early, so that it isn't a perfect guard
        else if (near && !e->wind)
            c.held = X, c.hit = X;
        if (near)
            c.x = c.z = 0;
        const int kept = g.fight.kept;
        before = e->hp;
        cmd(c);
        assert(g.page == PLAY && g.p.hp > 0);
        most = g.fight.kept > most ? g.fight.kept : most;
        if (g.fight.kept == KEPT_MOST && !shown)
            shown = true, mark("threeBlows");
        if (kept == KEPT_MOST && !g.fight.kept && before > g.enemy[n].hp && !answered) {
            answered = before - g.enemy[n].hp;
            mark("allAtOnce");
        }
    }
    assert(most == KEPT_MOST && answered >= KEPT_MOST * KEPT_BLOW + 10 && g.enemy[n].hp <= 0);
    printf("PASS three blows on the shield and %d back in one cut, %d health left\n", answered, g.p.hp);
}

// Stand and read what it says, then put it away.
static void hear(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .05f);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word));
    pauseSteps(40);
    mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
// The whole of it, from the log to the big chest, with a hard way back.
void oneLampWalk(void) {
    ringFor(MAP_OWLHOLD);
    assert(lampOpen(&g.p) || !(g.p.hold & TURNED_PAGE));
    strollTo(WATCH_LOG);
    for (int i = 0; i < 3 && lampTrail(&g.p) < TORN_PAGE; i++) { // Two other pages come first
        press(A);
        assert(g.page == TALK);
        if (lampTrail(&g.p))
            pauseSteps(40), mark("tornPage");
        press(A);
    }
    assert(lampTrail(&g.p) == TORN_PAGE);
    ringFor(MAP_CHOIR);
    strollTo(EAST_BARRICADE);
    look(-13.4f, 13.25f, .05f);
    pauseSteps(20);
    mark("fromThisSide");
    hear(EAST_BARRICADE, "", "wetBoots");
    strollTo(CRYPT_DOOR);
    use(CRYPT_DOOR);
    assert(g.p.area == CRYPT);
    const int quiet = g.p.xp;
    travelTo(STANDING_BLADE);
    // The captain has stood down, so nobody has to be fought on the way in.
    assert(g.p.xp == quiet);
    for (int n = CRYPT_FOES; n < CRYPT_FOES + 3; n++)
        assert(g.enemy[n].hp == encounters[n].hp);
    go(8.9f, 16.1f);
    look(sites[STANDING_BLADE].x + 1.2f, sites[STANDING_BLADE].z, .05f);
    pauseSteps(20);
    mark("standingThere");
    strollTo(STANDING_BLADE);
    hear(STANDING_BLADE, "You light it first", "lampFirst");
    assert(ownsLongwatch(&g.p) && holdsLongwatch(&g.p));
    assert(!strcmp(liveSite(&g, STANDING_BLADE).name, "Two marks in the floor"));
    pauseSteps(30);
    mark("withoutASound");
    giveItBack(CRYPT_FOES + 1);
    // Up again by the short way, and past whoever's still walking about.
    travelTo(CRYPT_OUT);
    use(CRYPT_OUT);
    assert(g.p.area == CHOIR && ownsLongwatch(&g.p));
    travelTo(RIVER_WARDEN);
    hear(RIVER_WARDEN, "nearly", "askedIfItWasMorning");
    assert(lampTrail(&g.p) == VEIL_ANSWERED);
    ringFor(MAP_OWLHOLD);
    strollTo(BROCK);
    const int xp = g.p.xp;
    hear(BROCK, "No name?", "roomNextToOurs");
    assert(lampTrail(&g.p) == OWL_CARVED && g.p.xp == xp + 60);
    wearReward(WARDEN_PLATE, "wardensPlate", "plateBehind");
    resumeTrip();
    assert(g.p.outfit == WARDEN_PLATE && longReady(&g.p) && valid(&g.p));
    go(7.2f, 5.9f);
    look(9.8f, 6.1f, .03f);
    pauseSteps(30);
    mark("twoHandles");
    puts("PASS one torn page, one barricade, a sword, an answer and an owl");
}
