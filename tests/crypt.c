#include "beats.h"
#include "conversations.h"
#include "fieldcraft.h"
#include "level.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

static const Save byTheLamp = {.hp = 100, .area = CRYPT, .z = -18, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                           .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = MET_WARDEN * 2 - 1,
                           .crypt = READ_WARNING | ENTERED_CRYPT, .flags = ARMED, .weapon = SWORD};

// What a careful player does. Wait for the shield to drop, guard late, hit often.
static Cmd duel(int n, bool patient) {
    const Enemy *e = g.enemy + n, *near = e;
    for (int k = CRYPT_FOES; k < ENCOUNTERS; k++)
        if (hostile(&g, k) && g.enemy[k].wind && (near == e ? !e->wind : g.enemy[k].wind < near->wind) &&
            dist(g.enemy[k].x - g.p.x, g.enemy[k].z - g.p.z) < 9)
            near = g.enemy + k;
    float x = e->x - g.p.x, z = e->z - g.p.z, d = dist(x, z);
    float a = atan2f(near->x - g.p.x, near->z - g.p.z), turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -1, 1);
    Cmd c = {.turn = turn};
    Point to = {e->x, e->z};
    if (!walkableLine(CRYPT, (Point){g.p.x, g.p.z}, to, .32f))
        nextStep(CRYPT, (Point){g.p.x, g.p.z}, (Point){e->x, e->z}, .32f, &to);
    float dir = atan2f(to.x - g.p.x, to.z - g.p.z) - g.p.yaw, stop = shieldUp(&g, n) ? 2.3f : 1.7f;
    if (near->wind && near->wind < 9) {
        c.held = L;
        c.hit = near->wind == 8 ? L : 0;
        return c;
    }
    if (d < 3.1f && !shieldUp(&g, n) && !patient)
        c.held = X;
    if (d > stop)
        c.x = sinf(dir), c.z = cosf(dir);
    return c;
}
// Meet the first sentinel and the captain on their own timing. Take
// other openings as they come, using the same movement and target rules.
// The unmarked player relies on the late parry. None of these commands
// bypass the game's attack windows, resources or damage checks.
Cmd prepareDuel(Cmd c, int kit, int n, bool watch, int *cast) {
    const Enemy *e = g.enemy + n;
    float d = dist(g.p.x - e->x, g.p.z - e->z);
    if (g.fight.action.counter || (g.fight.glide && !g.dodge)) {
        c.held = X;
        c.hit = 0;
        return c;
    }
    bool heavy = kit == HEARTH_GUARD || (kit == TWO_STYLES && n != UNDERTOW);
    bool light = kit == LANTERN_KEEPER, roots = kit == GREENWRIGHT || (kit == TWO_STYLES && !heavy);
    bool free = !g.dodge && !g.attack && !g.cool && !g.y;
    if (free && !*cast && d < 4.5f && (!e->wind || e->wind > 23)) {
        int button = kit == GLASS_WALKER && !e->chill ? A :
                     light && !keepLight(&g) ? Y : roots && !keepRoots(&g) ? WONDER : 0;
        if (button) {
            *cast = 1;
            return (Cmd){.held = L | button, .hit = button, .turn = c.turn};
        }
    }
    if (e->wind && d < 5) {
        if (roots && keepRoots(&g))
            return (Cmd){.turn = c.turn};
        if (heavy || (light && keepLight(&g)))
            return (Cmd){.turn = c.turn, .held = L};
        if (kit == GLASS_WALKER && e->chill && e->wind < 6 && !g.dodge && g.energy >= 25)
            return (Cmd){.turn = c.turn, .z = 1, .held = B, .hit = B};
    }
    if (watch && c.held == X)
        c.held = 0;
    return c;
}

// Stay on the assigned opponent, even if someone else is swinging.
// As with the other routes, use exact positions and the collision map.
// No reading wind, wait, shield state or incoming attacks in this pilot.
static Cmd followOne(int n) {
    Point from = {g.p.x, g.p.z}, enemy = {g.enemy[n].x, g.enemy[n].z}, to = enemy;
    if (!walkableLine(CRYPT, from, enemy, .32f))
        nextStep(CRYPT, from, enemy, .32f, &to);
    float turn = atan2f(enemy.x - from.x, enemy.z - from.z) - g.p.yaw;
    Cmd c = {.turn = clamp(remainderf(turn, 2 * PI) * 3, -1, 1)};
    if (dist(enemy.x - from.x, enemy.z - from.z) > 1.7f) {
        float angle = atan2f(to.x - from.x, to.z - from.z) - g.p.yaw;
        c.x = sinf(angle);
        c.z = cosf(angle);
    }
    return c;
}

// Hands see the single highlighted warning and two reaction prompts.
// The route still selects each opponent and steers around walls. Never
// use that navigator's knowledge of contact time to choose an action.
static Cmd tryHands(Practice *p, int n) {
    int id = frameOpponent(&g);
    bool visible = id >= 0 && !g.enemy[id].fading;
    Cue cue = {
        .bar = visible ? warningStrip(&g, id) : -1,
        .caller = visible,
        .ice = visible ? glassCue(&g, id) : NO_ICE_STEP,
        .sheltered = keepRoots(&g),
        .mirror = keepLight(&g) && (!g.magic.shelter || g.shield),
        .counter = g.fight.action.counter > 1 && g.p.weapon && !g.p.riding && !g.attack && !g.dodge,
        .glide = g.fight.glide && !g.dodge && !g.y && !g.p.riding && styleReady(&g.p, GLASS_WALKER),
        .spark = visible && encounters[id].kind == WISP
    };
    // The recording presents one view per two simulation ticks.
    // Do not read a one-tick call that never reached that picture.
    if (!(routeTicks() & 1))
        p->display = cue;
    else
        cue = p->display;
    unsigned held = buttons(p, cue, n == UNDERTOW);
    Cmd c = p->policy == FIXED ? followOne(n) : duel(n, false);
    if (p->stand)
        c.x = c.z = 0;
    c.held = held;
    c.hit = held & ~p->last;
    p->last = held;
    if (held & B)
        c.x = 0, c.z = 1;
    return c;
}

static bool face(int kit, int n, const char *warning, const char *won, Practice *p) {
    unsigned facts = g.p.crypt;
    if (g.enemy[n].hp <= 0) { // One wide swing can finish two of them.
        assert(!warning);
        assert(facts & (encounters[n].kind == WISP ? BEAT_WISP : BEAT_SENTINEL));
        return true;
    }
    assert(hostile(&g, n));
    int cast = 0, start = routeTicks(), last = g.p.hp;
    bool watch = kit >= 0 && (n == CRYPT_FOES || n == UNDERTOW);
    if (p)
        nextOpponent(p, watch);
    for (int i = 0; i < 9000 && g.enemy[n].hp > 0; i++) {
        if (p) {
            Cmd c = tryHands(p, n);
            cmd(c);
            if (warning && !(routeTicks() & 1) && g.enemy[n].wind) {
                mark(warning);
                warning = NULL;
            }
            if (g.p.z <= CRYPT_LINE)
                return false;
            if (g.page != PLAY || g.p.area != CRYPT || g.p.hp <= 0)
                fprintf(stderr, "At %d tick %d page %d hp %d area %d x%.3f z%.3f L%d held%u hit%u %s\n",
                        n, routeTicks(), g.page, g.p.hp, g.p.area, g.p.x, g.p.z, L, c.held, c.hit, g.msg);
            assert(g.page == PLAY && g.p.area == CRYPT && g.p.hp > 0);
            continue;
        }
        Cmd c = duel(n, warning); // Watch it swing once before joining in.
        if (kit >= 0) {
            c = prepareDuel(c, kit, n, watch && i < 420, &cast);
            if (g.enemy[n].wind == 1 || g.fight.action.counter || g.fight.glide)
                watch = false;
            if (i % 500 == 499)
                fprintf(stderr, "At %d t %d: foe %d wind %d traveler %d, mana %.1f, stamina %.1f\n",
                        n, i, g.enemy[n].hp, g.enemy[n].wind, g.p.hp, g.mana, g.energy);
        }
        if (warning && ((kit < 0 && g.enemy[n].wind == 20) || (kit >= 0 && g.enemy[n].wind > 0))) {
            markHeld(warning, c);
            warning = NULL;
            continue;
        }
        cmd(c);
        assert(g.page == PLAY && g.p.area == CRYPT && g.p.z > CRYPT_LINE);
        assert(g.p.hp > 0);
    }
    if (p && g.enemy[n].hp > 0)
        fprintf(stderr, "Stayed at %d x%.2f z%.2f target %.2f %.2f hp%d\n", n,
                g.p.x, g.p.z, g.enemy[n].x, g.enemy[n].z, g.enemy[n].hp);
    assert((kit >= 0 || !warning) && g.enemy[n].hp <= 0 && (g.p.crypt & facts) == facts);
    if (kit >= 0 && !p)
        printf("Trial %d n %d ticks %d hp %d->%d, cast %d\n", kit, n, routeTicks() - start, last, g.p.hp, cast);
    pauseSteps(12);
    if (p && g.p.z == refugeAt(CRYPT))
        return false;
    if (won)
        mark(won);
    return true;
}
static void beat(int kit, int n, const char *warning, const char *won) {
    assert(face(kit, n, warning, won, NULL));
}
static void readSite(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void along(const Point *p, int n) {
    for (int i = 0; i < n; i++)
        go(p[i].x, p[i].z);
}

static void lowDoor(void) {
    visitReader(SEDGE, NULL);
    static const Point steps[] = {{26, 17}, {34, 10}, {36, 0}, {30, -8}, {30.6f, -10.4f}};
    static const Point door[] = {{0, -7.8f}, {0, 3.2f}, {-11.2f, 3.2f}};
    along(steps, 5);
    use(CHOIR_STEPS);
    along(door, 3);
    look(-13.6f, 3.2f, .02f);
    mark("lowDoor"); // The same door for a veteran and a new traveler.
    readSite(CRYPT_DOOR, "DANGER", "theWarning");
    assert(g.p.area == CHOIR && g.p.crypt == READ_WARNING);
    press(A);
    assert(g.p.area == CRYPT && (g.p.crypt & ENTERED_CRYPT));
    for (int n = CRYPT_FOES; n <= UNDERTOW; n++)
        assert(hostile(&g, n)); // Through the door, not only from a save.
}

void patrolling(void) {
    int xp = g.p.xp, gold = g.p.gold;
    Point at;
    assert(workSlot(&g) == HUNT && waypoint(&g, &at));
    assert(at.x == g.enemy[CRYPT_FOES].x && at.z == g.enemy[CRYPT_FOES].z);
    go(0, -11);
    beat(-1, CRYPT_FOES, "secondSwing", "oneSound");
    assert(jobProgress(&g.p, HUNT) == 1 && g.p.gold == gold + 2 && g.p.xp == xp + 5);
    go(0, -14);
    pauseSteps(100);
    resumeTrip();
    assert(jobProgress(&g.p, HUNT) == 1 && hostile(&g, CRYPT_FOES) && !hostile(&g, UNDERTOW));
    assert(waypoint(&g, &at) && strstr(goal(&g)->goal, "wisp"));
    mark("listenAgain");
    go(0, -11);
    beat(-1, CRYPT_FOES, NULL, NULL);
    assert(jobProgress(&g.p, HUNT) == 1);
    go(-3.5f, -5.2f);
    go(-6.4f, -5.2f);
    beat(-1, CRYPT_FOES + 3, NULL, "twoSounds");
    assert(jobReady(&g.p, HUNT) && g.p.gold == gold + 5 && g.p.xp == xp + 13);
    go(-3.5f, -5.2f);
    go(0, -11);
    go(0, -14);
    pauseSteps(100);
}
// A late block can leave the traveler well away from the next
// doorway. Preserve the original route where the direct leg is open.
// A spark already in flight can still land between encounters.
static bool reachHall(Practice *p, float x, float z) {
    if (!p) {
        go(x, z);
        return true;
    }
    assert(g.page == PLAY && g.p.area == CRYPT);
    for (int i = 0; i < 1200; i++) {
        if (g.p.z == refugeAt(CRYPT))
            return false;
        Point from = {g.p.x, g.p.z}, to = {x, z};
        if (dist(x - from.x, z - from.z) < .18f)
            return true;
        if (!walkableLine(CRYPT, from, to, .32f))
            assert(nextStep(CRYPT, from, (Point){x,z}, .32f, &to));
        float dx = to.x - from.x, dz = to.z - from.z, d = dist(dx, dz);
        float s = sinf(g.p.yaw), c = cosf(g.p.yaw);
        assert(d > .001f);
        cmd((Cmd){.x = (dx * c - dz * s) / d, .z = (dx * s + dz * c) / d, .held = SPRINT});
    }
    fprintf(stderr,"Crypt at %.2f %.2f toward %.2f %.2f\n",g.p.x,g.p.z,x,z);
    abort();
}

static bool belowLamp(int kit, int xp, Practice *p) {
    if (!reachHall(p, 0, -11))
        return false;
    if (!face(kit, CRYPT_FOES, "sentinelSwing", "emptyAgain", p))
        return false;
    if (!reachHall(p, -3.5f, -5.2f))
        return false;
    if (!reachHall(p, -6.4f, -5.2f))
        return false;
    if (!face(kit, CRYPT_FOES + 3, NULL, NULL, p))
        return false;
    if (!reachHall(p, -9.6f, -6.4f))
        return false;
    readSite(OSIER_SHELF, "Seven pairs", "sevenPairs");
    if (g.p.threads & DRAWER_OPEN) {
        int pastGuard = g.p.xp, pocket = g.p.gold;
        readSite(OSIER_SHELF, "NELL inside", "redShoes");
        assert(threadCarried(&g.p, NELLS_SHOES));
        readSite(OSIER_SHELF, "in your pack", "sixPairs");
        assert(g.p.xp == pastGuard && g.p.gold == pocket && threadCarried(&g.p, NELLS_SHOES));
    }
    if (!reachHall(p, -6.4f, -5.2f))
        return false;
    if (!reachHall(p, -3, -5.2f))
        return false;
    if (!face(kit, CRYPT_FOES + 1, NULL, NULL, p))
        return false;
    if (!reachHall(p, 3, -.5f))
        return false;
    if (!reachHall(p, 7.2f, -.5f))
        return false;
    if (!face(kit, CRYPT_FOES + 4, NULL, NULL, p))
        return false;
    if (!face(kit, CRYPT_FOES + 2, NULL, NULL, p))
        return false;
    if (!reachHall(p, 12.4f, -7.4f))
        return false;
    int gold = g.p.gold;
    readSite(EAST_CHEST, "cordial", "eastHoard");
    assert(g.p.gold == gold + 26);
    readSite(EAST_CHEST, "tin", NULL);
    assert(g.p.gold == gold + 26);
    resumeTrip();
    assert(g.p.area == CRYPT && (g.p.crypt & EAST_HOARD));
    // Everybody is back on their feet after a rest. That's their job.
    assert(hostile(&g, CRYPT_FOES + 2) || !hostile(&g, UNDERTOW_WISPS));
    if (hostile(&g, CRYPT_FOES + 2) && !face(kit, CRYPT_FOES + 2, NULL, NULL, p))
        return false;
    if (hostile(&g, CRYPT_FOES + 4) && !face(kit, CRYPT_FOES + 4, NULL, NULL, p))
        return false;
    if (!reachHall(p, 9.25f, 3.6f))
        return false;
    if (!reachHall(p, 9.25f, 7.6f))
        return false;
    mark("lastHall");
    if (!face(kit, UNDERTOW, "anchorSwing", "stoodDown", p))
        return false;
    assert(g.p.crypt & BEAT_UNDERTOW);
    if (!reachHall(p, 0, 18.9f))
        return false;
    readSite(CLASP_STAND, "Tide clasp", "tideClasp");
    assert((g.p.crypt & TIDE_CLASP) && guardCost(&g.p) <= 6);
    Save fitted = g.p;
    readSite(CLASP_STAND, "I am always here.", "alwaysHere");
    assert(g.p.crypt == fitted.crypt && g.p.xp == fitted.xp && g.p.gold == fitted.gold);
    fitted.crypt &= ~TIDE_CLASP;
    assert(guardCost(&g.p) == (guardCost(&fitted) + 1) / 2);
    if (!reachHall(p, -8.6f, 18.8f))
        return false;
    readSite(TIDE_BOOK, "forty quiet winters", "tideBook");
    if (!reachHall(p, -9.4f, 9.2f))
        return false;
    if (!reachHall(p, -13.6f, 9.1f))
        return false;
    readSite(WEST_CHEST, "Not treasure", "notTreasure");
    if (!face(kit, CRYPT_FOES + 5, "wispSpark", NULL, p))
        return false;
    if (!reachHall(p, -14.2f, -17.6f))
        return false;
    if (!reachHall(p, -13.4f, -18.25f))
        return false;
    readSite(SIDE_BOLT, "Clunk", "sideDoor");
    if (!reachHall(p, -8, -18.25f))
        return false;
    if (!reachHall(p, 0, -18.25f))
        return false;
    assert(g.p.x > -1); // The short way round is open now.
    press(SELECT);
    press(A);
    mark("cryptMap");
    press(A);
    if (g.page != PLAY)
        press(B);
    if (p && !g.opt.guide) {
        // The bolt opens on the other side of the same straight hall.
        // No trail is drawn, so walk the last steps to the visible door.
        go(0, -20);
        assert(nearest(&g) == CRYPT_OUT);
    } else
        seek(CRYPT_OUT, NULL);
    use(CRYPT_OUT);
    assert(g.p.area == CHOIR && g.p.xp > xp + 60);
    return true;
}

static void firstLamp(bool shoes) {
    visitReader(SMITH, NULL);
    use(SMITH);
    if (g.page != PLAY)
        press(B);
    assert(g.p.weapon == SWORD);
    // An independent controller variant. Open the drawer before
    // entering the Crypt, then take the same route past the sentry.
    if (shoes) {
        assert(!g.p.threads && g.page == PLAY);
        strollTo(BOTTOM_DRAWER);
        readSite(BOTTOM_DRAWER, "Eight things", "ourDrawer");
        assert(g.p.threads == DRAWER_OPEN);
        travelTo(HOUSE_OUT + 4);
        use(HOUSE_OUT + 4);
        assert(g.p.area == FIELD);
    }
    lowDoor();
    pauseSteps(20);
    look(0, 0, .02f);
    mark("safeLamp");
    // Wait as long as you like. Nothing ever crosses the line.
    go(0, -14);
    for (int i = 0; i < 900; i++) {
        cmd((Cmd){0});
        assert(g.p.hp == 100);
        for (int n = CRYPT_FOES; n < ENCOUNTERS; n++)
            assert(!hostile(&g, n) || g.enemy[n].z > CRYPT_LINE);
    }
    assert(!g.enemy[CRYPT_FOES].wind);
    printf("Low Crypt first visit level %d sword %d outfit %d cuff %d blade %d guard %d marks %d %d\n",
           travelerLevel(&g.p), damage(&g, SWORD), g.p.outfit, cuffHand(g.p.school), g.p.blades, g.p.defense,
           g.p.sunMark, g.p.moonMark);
}

void cryptWalk(bool shoes) {
    firstLamp(shoes);
    startDuel(&g);
    assert(belowLamp(-1, g.p.xp, NULL));
    finishDuel(UNMARKED);
    go(-9, 3.2f);
    go(0, 3.2f);
    go(0, 10.6f);
    greetReader(RIVER_WARDEN, NULL);
    askReader("behind the little door", "littleDoor");
    askReader("Undertow has stood down", "thursdays");
    press(B);
    if (g.page == TALK)
        press(B);
    resumeTrip();
    assert(g.p.crypt == CRYPT_BITS && valid(&g.p) && completed(&g.p, Q_KEEPER));
    puts("PASS three sentinels, three wisps, Undertow, two chests, two old stories and a short way home");
    if (shoes) {
        assert(threadCarried(&g.p, NELLS_SHOES));
        ringFor(farStopOf(FIELD));
        catchUp(STRANGER);
        int before = g.p.xp, coins = g.p.gold;
        for (int n = 0; n < 4 && !threadHome(&g.p, NELLS_SHOES); ++n) {
            press(A);
            assert(g.page == TALK && g.dialog == STRANGER);
            if (threadHome(&g.p, NELLS_SHOES)) {
                assert(!strcmp(g.msg, lostThings[NELLS_SHOES].home));
                pauseSteps(35);
                mark("nellsDoor");
            }
            press(B);
        }
        assert(threadHome(&g.p, NELLS_SHOES) && g.p.xp == before + 12 && g.p.gold == coins + 15);
        resumeTrip();
        assert(threadHome(&g.p, NELLS_SHOES) && g.p.xp == before + 12 && g.p.gold == coins + 15);
        puts("PASS Nell's shoes through Undertow, Continue, delivery at home and Continue again");
    }
}

// The sword has both the Reed grip and a Bell guard. A single socket
// selects a style. Keep both for the mixed run and clear both for the
// reference run. Only the keeper changes weapon.
static void readyHands(int kit) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.page == BOOK && g.bookTab == SKILLS);
    press(A);
    assert(g.page == SUNMARKS);
    for (int slot = 0; slot < 2; slot++) {
        int style = kit == TWO_STYLES ? (slot ? GREENWRIGHT : HEARTH_GUARD)
                                : !slot ? kit : UNMARKED;
        int id = slot ? g.p.moonMark : g.p.sunMark;
        if (!id && style == UNMARKED)
            continue;
        int skill = style == UNMARKED ? markSkill(id) : fieldStyles[style].skill;
        if (style != UNMARKED && id == marks[skill].id)
            continue;
        for (int i = 0; i < SKILL_COUNT && g.row != skill; i++)
            press(RIGHT);
        assert(g.row == skill);
        if (g.markSlot != slot)
            press(DOWN);
        press(A);
        assert((slot ? g.p.moonMark : g.p.sunMark) == (style == UNMARKED ? 0 : marks[skill].id));
    }
    press(B);
    press(B);
    if (kit == LANTERN_KEEPER) {
        press(START);
        press(SPRINT);
        press(R);
        press(DOWN);
        press(DOWN);
        press(A);
        press(A);
        press(B);
        press(B);
    }
    assert(g.page == PLAY && g.p.weapon == (kit == LANTERN_KEEPER ? STAFF : SWORD));
    for (int i = 0; i < FIELD_STYLES; i++)
        assert(styleReady(&g.p, i) == (kit == i || (kit == TWO_STYLES && (i == HEARTH_GUARD || i == GREENWRIGHT))));
    if (kit == UNMARKED)
        assert(!g.p.sunMark && !g.p.moonMark);
}

static void lookAway(void) {
    go(0, -11);
    beat(UNMARKED, CRYPT_FOES, "sentinelSwing", "emptyAgain");
    go(-3.5f, -5.2f);
    int wisp = CRYPT_FOES + 3;
    bool launched = false, inFlight = false;
    for (int i = 0; i < 245; i++) {
        float turn = clamp((1.57f - g.p.yaw) * 3, -1, 1);
        cmd((Cmd){.turn = turn});
        int n = 0;
        for (int s = 0; s < PROJECTILES; ++s) {
            const Missile *m = g.fight.shots + s;
            if (m->left <= 0 || m->owner != wisp)
                continue;
            ++n;
            if (!launched) {
                launched = true;
                printf("First spark %d at %.2f %.2f yaw %.2f, target %.2f %.2f\n", routeTicks(),
                       m->x, m->z, g.p.yaw, g.p.x, g.p.z);
            }
        }
        if (n && !g.enemy[wisp].wind)
            inFlight = true;
        if (launched && !n) {
            printf("End spark %d\n", routeTicks());
            break;
        }
    }
    assert(launched && inFlight && g.page == PLAY && g.p.hp > 0);
    // Roll to and fro until one press cannot be paid for. Let the
    // brief input buffer expire, then recover without re-pressing.
    int paid = 0;
    while (paid < 15) {
        Cmd roll = {.held = B, .hit = B, .x = paid % 2 ? -1 : 1};
        cmd(roll);
        if (!g.dodge)
            break;
        while (g.dodge)
            cmd((Cmd){0});
        ++paid;
    }
    printf("Rolls %d energy %.2f price %.2f conflict %d queued %d at %.1f,%.1f\n",
           paid, g.energy, g.fight.action.rollPaid, g.fight.conflict, g.gait.queueDodge, g.p.x, g.p.z);
    assert(paid && paid < 15 && g.page == PLAY && g.gait.queueDodge && g.energy < rollStamina(&g));
    mark("wantsToRoll");
    pauseSteps(11);
    printf("Buffer %d dodge %d energy %.2f conflict %d\n",
        g.gait.queueDodge, g.dodge, g.energy, g.fight.conflict);
    assert(!g.gait.queueDodge && !g.dodge && g.energy < rollStamina(&g));
    mark("restForBreath");
    for (int i = 0; i < 180 && g.energy < rollStamina(&g); ++i) {
        cmd((Cmd){0});
        assert(!g.dodge && g.page == PLAY);
    }
    assert(g.p.hp > 0 && g.energy >= rollStamina(&g));
    mark("secondWind");
    press(B);
    assert(g.dodge);
    mark("backOnTheRoad");
}

static void difficulty(int mode) {
    if (g.opt.mode != mode) {
        press(START);
        for (int i = 0; i < 4; i++)
            press(DOWN);
        press(A);
        assert(g.page == OPTIONS && !g.row && g.opt.mode == 1);
        press(mode ? RIGHT : LEFT);
        press(B);
        press(B);
    }
    assert(g.page == PLAY && g.opt.mode == mode);
}

static void manualAim(void) {
    press(START);
    for (int i = 0; i < 4; ++i)
        press(DOWN);
    press(A);
    assert(g.page == OPTIONS && !g.row);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(B);
    press(B);
    assert(g.page == PLAY && !g.opt.guide && !g.opt.assist);
}

// Start every preparation from the same finished Odyssey pair, never an
// edited copy. A first real block at the lamp takes Defense over rank 3.
// Return to the safe side and continue before choosing a kit.
static void earnGuard(int kit, int mode) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back));
    assert(!back.crypt && rank(&back, DEFENSE) == 2 && !back.riding && back.weapon == SWORD);
    leaveBreakfast(&back);
    lowDoor();
    go(0, -11);
    for (int i = 0; i < 900 && g.p.defense == back.defense; i++) {
        Cmd c = duel(CRYPT_FOES, true);
        c.held = L;
        c.hit = i ? 0 : L;
        cmd(c);
    }
    assert(g.p.defense >= 35 && rank(&g.p, DEFENSE) == 3);
    go(0, -16);
    pauseSteps(240);
    resumeTrip();
    printf("Earned #%d, defense %d, hp %d at %.1f,%.1f in %d, foe %d\n", kit, g.p.defense,
           g.p.hp, g.p.x, g.p.z, g.p.area, g.enemy[CRYPT_FOES].hp);
    difficulty(mode);
}

void earnedCrypt(int kit, int mode) {
    earnGuard(kit, mode);
    if (kit == FLYING_SPARKS) {
        readyHands(UNMARKED);
        const char *volume = getenv("CROWN_WISP_VOLUME");
        if (volume)
            setPilotVolume(volume);
        lookAway();
        return;
    }
    readyHands(kit);
    printf("Setup %d hand %d marks %d %d\n", kit, g.p.weapon, g.p.sunMark, g.p.moonMark);
    int start = routeTicks(), gold = g.p.gold, xp = g.p.xp;
    startDuel(&g);
    assert(belowLamp(kit, g.p.xp, NULL));
    int felled = finishDuel(kit);
    resumeTrip();
    assert(g.p.area == CHOIR && valid(&g.p) && g.p.crypt == CRYPT_BITS);
    assert(g.p.gold > gold && g.p.hp > 0 && g.opt.mode == mode && g.card == CARD_OK);
    printf("Finish %d ticks %d xp %d earned %d hp %d flags %x\n",
           kit, routeTicks() - start, g.p.xp, g.p.gold - gold, g.p.hp, g.p.crypt);
    // Four sentinels (including one on return), four regular wisps,
    // two chests, the captain and only the summoned lights actually hit.
    int lamps = g.p.gold - gold - (4 * 2 + 4 + 26 + 18 + 40);
    assert(lamps == felled);
    assert(lamps >= 0 && lamps <= 2 && g.p.xp == xp + 4 * 5 + (4 + lamps) * 3 + 60);
    returnToRail(kit);
}

void practiceCrypt(int kit, int mode, int policy, int seed) {
    assert(policy < HABITS && seed < 3);
    if (kit > UNMARKED) {
        approachChoir();
        firstLamp(false);
        assert(travelerLevel(&g.p) == 5 && !g.p.sunMark && !g.p.moonMark);
        difficulty(mode);
        if (kit == UNMARKED + 2)
            manualAim();
    } else {
        earnGuard(kit, mode);
        readyHands(kit);
    }
    Practice p = {.kit = kit, .policy = policy, .seed = seed};
    int gold = g.p.gold, xp = g.p.xp, hp = g.p.hp;
    printf("Trial mode %d kit %d policy %d seed %d assist %d guide %d level %d xp %d hp %d gold %d hand %d marks %d %d\n",
           mode, kit, policy, seed, g.opt.assist, g.opt.guide, travelerLevel(&g.p), xp,
           hp, gold, g.p.weapon, g.p.sunMark, g.p.moonMark);
    startDuel(&g);
    bool won = belowLamp(kit, xp, &p);
    int left = won ? g.p.hp : 0;
    reportPractice(won ? 0 : 1);
    int gain = g.p.gold - gold, growth = g.p.xp - xp;
    assert(valid(&g.p) && gain >= 0 && growth >= 0 && g.card == CARD_OK);
    if (!won) {
        assert(g.p.hp == 100 && g.p.area == CRYPT && !inDanger(&g.p));
        assert(g.mana == 100 && g.energy == 100);
        mark("backAtLamp");
    } else
        assert(g.p.crypt == CRYPT_BITS && g.p.area == CHOIR);
    int back = routeTicks();
    resumeTrip();
    assert(g.p.gold == gold + gain && g.p.xp == xp + growth && g.opt.mode == mode);
    assert(g.p.hp == (won ? left : 100));
    printf("Ending won %d hp %d coins %d xp %d calls %d exposed %d raises %d casts %d rolls %d answers %d "
           "waiting %d presses %d holds %d return %d\n", won, left, gain, growth, p.warnings, p.exposures, p.guards,
           p.casts, p.rolls, p.follow, p.waited, p.attempts, p.holds, routeTicks() - back);
}

static void records(void) {
    int good = 0;
    for (unsigned k = 0; k <= CRYPT_BITS; k++) {
        Save p = byTheLamp;
        p.area = OWLHOLD;
        p.z = -6;
        p.crypt = k;
        bool past = k & ~(unsigned)READ_WARNING, ok = !past || (k & READ_WARNING);
        ok &= !(k & ~(unsigned)(READ_WARNING | ENTERED_CRYPT)) || (k & ENTERED_CRYPT);
        ok &= !(k & BEAT_SENTINEL) || (k & SAW_SENTINEL);
        ok &= !(k & BEAT_WISP) || (k & SAW_WISP);
        ok &= !(k & BEAT_UNDERTOW) || (k & SAW_UNDERTOW);
        ok &= !(k & TIDE_CLASP) || (k & BEAT_UNDERTOW);
        assert(validCrypt(&p) == ok && valid(&p) == ok);
        if (!ok)
            continue;
        good++;
        Save disk;
        if (k % 7 == 3)
            assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.crypt == k && valid(&disk));
        // The story never asks for any of it.
        Save calm = p;
        calm.crypt = 0;
        assert(choirChapter(&calm)->task.site == choirChapter(&p)->task.site &&
               samePages(finishedStories(&calm), finishedStories(&p)));
        p.area = CRYPT;
        p.z = -18;
        assert(valid(&p) == !!(k & ENTERED_CRYPT));
        p.area = OWLHOLD;
        p.z = -6;
        p.choir = THIRD_LOCK * 2 - 1;
        assert(valid(&p) == !k);
    }
    printf("PASS %d real histories of the low crypt, and the story asks for none of them\n", good);
}
static void shields(void) {
    static Game t;
    static const int blades[] = {SWORD, BOW, STAFF, MAUL};
    for (int i = 0; i < COUNT(blades); i++)
        for (int behind = 0; behind < 2; behind++) {
            resume(&t, byTheLamp);
            int n = CRYPT_FOES;
            Enemy *e = t.enemy + n;
            e->state = CHASE;
            t.p.x = e->x;
            t.p.z = e->z - 2;
            e->yaw = behind ? 0 : PI;
            assert(shieldUp(&t, n) == !behind);
            int hp = e->hp;
            strike(&t, n, blades[i], 24);
            int lost = hp - e->hp;
            assert(lost == (behind || blades[i] == MAUL ? 24 : 4));
            assert(!!e->stun == (!behind && blades[i] == MAUL));
            // It has to lower the door to swing, and is slow to raise it again.
            e->stun = 0;
            e->wind = 20;
            assert(!shieldUp(&t, n));
            e->wind = 0;
            e->wait = 20;
            assert(!shieldUp(&t, n));
        }
    puts("PASS a shield from the front, nothing from behind, and a maul that doesn't care");
}
static void company(void) {
    static Game t;
    resume(&t, byTheLamp);
    for (int n = CRYPT_FOES; n < ENCOUNTERS; n++) {
        const Encounter *d = encounters + n;
        assert(hostile(&t, n) == (n <= UNDERTOW) && d->z > CRYPT_LINE + species[d->kind].radius);
        assert(!sideDoor(&t.p, d->x, d->z, .5f));
    }
    // Upstairs, nobody is awake.
    Save up = byTheLamp;
    up.area = CHOIR;
    resume(&t, up);
    for (int n = CRYPT_FOES; n < ENCOUNTERS; n++)
        assert(!hostile(&t, n));
    // Stand on each side of the line, in every mode. One side is always safe.
    for (int mode = 0; mode < 3; mode++)
        for (int side = 0; side < 2; side++) {
            resume(&t, byTheLamp);
            t.page = PLAY;
            t.opt.mode = mode;
            t.p.z = side ? -9.6f : -13.6f;
            int hp = t.p.hp;
            for (int i = 0; i < 700 && t.p.hp == hp; i++) {
                t.tick++;
                if (t.invul)
                    --t.invul;
                combat(&t, (Cmd){0});
            }
            assert((t.p.hp < hp) == side);
        }
    // Falling down costs nothing at all.
    Save rich = byTheLamp;
    rich.gold = 77;
    rich.soup = 0;
    rich.crypt |= SAW_WISP | EAST_HOARD;
    resume(&t, rich);
    t.page = PLAY;
    t.p.z = -8;
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == CRYPT && t.p.z < CRYPT_LINE && t.p.hp == 100 &&
           t.p.gold == 77 && t.p.crypt == rich.crypt && valid(&t.p));
    // Half way, two wisps answer his bell. They leave when he does.
    resume(&t, byTheLamp);
    t.page = PLAY;
    t.p.z = 11;
    t.opt.mode = 0; // Every blow at its plain strength
    strike(&t, UNDERTOW, SWORD, 120);
    cryptPhase(&t);
    assert(!hostile(&t, UNDERTOW_WISPS));
    strike(&t, UNDERTOW, SWORD, 20);
    cryptPhase(&t);
    assert(hostile(&t, UNDERTOW_WISPS) && hostile(&t, UNDERTOW_WISPS + 1) && t.enemy[UNDERTOW].move);
    strike(&t, UNDERTOW_WISPS, STAFF, 99);
    cryptPhase(&t);
    assert(!hostile(&t, UNDERTOW_WISPS)); // Once only.
    int gold = t.p.gold, xp = t.p.xp;
    strike(&t, UNDERTOW, SWORD, 500);
    assert(!hostile(&t, UNDERTOW_WISPS + 1) && (t.p.crypt & BEAT_UNDERTOW) && t.p.gold == gold + 40 &&
           t.p.xp > xp && valid(&t.p));
    resume(&t, t.p);
    assert(!hostile(&t, UNDERTOW) && hostile(&t, CRYPT_FOES)); // He keeps his word.
    puts("PASS a safe line in three modes, a free second try, and a captain in two halves");
}
// Big fights last long enough to be seen. The bar never changes, so the
// second half still starts at the halfway mark, and nobody can be held still.
static void bigFights(void) {
    static Game t;
    static const int plain[] = {20, 12, 9};
    int big = 0;
    for (int n = 0; n < ENCOUNTERS; n++)
        big += bigFoe(n);
    assert(big == 18 + HOLLOWS && !bigFoe(BRASS_KEEPER) && !bigFoe(CRYPT_FOES) && !bigFoe(CORD_FOES));
    for (int mode = 0; mode < 3; mode++) {
        resume(&t, byTheLamp);
        t.page = PLAY;
        t.opt.mode = mode;
        t.p.z = 11;
        Enemy *e = t.enemy + UNDERTOW;
        int hp = e->hp;
        strike(&t, UNDERTOW, SWORD, 20);
        assert(e->hp == hp - plain[mode] && t.fight.amount == plain[mode]);
        strike(&t, UNDERTOW, SWORD, 1);
        assert(e->hp == hp - plain[mode] - 1);
        hp = t.enemy[CRYPT_FOES].hp;
        assert(staggered(&t, CRYPT_FOES, 25) && staggered(&t, CRYPT_FOES, 25)); // Little ones never learn
        // Once, and then not again until it has had a turn.
        e->wind = 30;
        assert(staggered(&t, UNDERTOW, 25) && e->stun == 25 && !e->wind);
        e->stun = 0;
        e->wind = 30;
        assert(!staggered(&t, UNDERTOW, 60) && !e->stun && e->wind == 30);
        int wait = 0;
        while (e->steady) {
            t.p.hp = 100;
            t.p.x = 9;
            t.p.z = -12;
            advanceEnemy(&t, UNDERTOW);
            assert(++wait < 400);
        }
        assert(wait >= STEADY && staggered(&t, UNDERTOW, 60) && e->stun == 60);
        // A tap that catches nothing can't be followed at once by another. Story forgives it.
        resume(&t, byTheLamp);
        t.page = PLAY;
        t.opt.mode = mode;
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.shield && t.fight.parry == (mode ? 10 : 18));
        combat(&t, (Cmd){0});
        assert(!t.fight.parry && t.fight.lapse == (mode ? LAPSE : 0));
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.shield && !t.fight.parry == !!mode); // It still blocks
        combat(&t, (Cmd){0});
        for (int i = 0; i < LAPSE; i++)
            combat(&t, (Cmd){0});
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.fight.parry);
    }
    puts("PASS twelve big foes, three lengths of fight and a shield that wants timing");
}
// A river record can be read before asking either shore. Returning
// the bell and leaving her under the March are both legitimate.
static void tideWords(void) {
    static Game t;
    const int choices[] = {0, BELL_HOME, BELL_STAYS};
    for (int i = 0; i < COUNT(choices); i++) {
        Save p = byTheLamp;
        if (i)
            p.choir = (BELL_HOME - 1) | choices[i];
        assert(valid(&p));
        resume(&t, p);
        const char *line = cryptVisit(&t, TIDE_BOOK);
        assert(strstr(line, "nine streets") && strlen(line) < sizeof t.msg);
        assert(!!strstr(line, "Home in Osier") == (i == 1));
        assert(!!strstr(line, "She sings here") == (i == 2));
        assert(!!strstr(line, "The deep sleeps.") == !!i);
        assert(!!strstr(line, "clean page") == !i);
        assert(t.p.choir == p.choir && t.p.crypt == (p.crypt | READ_TIDES));
        t.p.crypt = CRYPT_BITS;
        assert(valid(&t.p));
        line = cryptVisit(&t, CLASP_STAND);
        assert(strstr(line, "Why I Should Be Warden") && strlen(line) < sizeof t.msg);
        assert(strstr(line, "warm click.") && t.p.crypt == CRYPT_BITS && t.p.xp == p.xp);
    }
}

// A player can reach the same door without fighting a single sentinel.
static void westPassage(void) {
    static Game t;
    for (int west = 0; west < 2; west++) {
        Save p = byTheLamp, disk;
        if (west)
            p.x = -14;
        assert(valid(&p) && sideDoor(&p, BOLT_X, BOLT_Z, .1f));
        resume(&t, p);
        for (int i = 0; i < (west ? 12 : 188); i++)
            step(&t, (Cmd){.x = west ? 1 : -1});
        assert((t.p.x < BOLT_X) == west && !inDanger(&t.p) && t.target == SIDE_BOLT);
        // The landing may already afford a sighting for Ivi's book.
        t.slot = 2;
        finishSave(&t);
        unsigned seen = t.p.crypt;
        assert((seen & ~(SAW_SENTINEL | SAW_WISP)) == p.crypt);
        step(&t, (Cmd){.held = A, .hit = A});
        assert(t.page == TALK && t.dialog == SIDE_BOLT && strstr(t.msg, west ? "lamp" : "chain"));
        assert(t.p.crypt == (seen | DREW_BOLT) && t.save && t.sound == WOOD_LOW);
        finishSave(&t);
        assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY);
        assert(disk.crypt == t.p.crypt && !sideDoor(&disk, BOLT_X, BOLT_Z, .1f));
        resume(&t, disk);
        int old = t.p.xp;
        for (int i = 0; i < 34; i++)
            step(&t, (Cmd){.x = west ? 1 : -1});
        assert((t.p.x > BOLT_X) == west && !inDanger(&t.p));
        finishSave(&t);
        assert(strstr(cryptVisit(&t, SIDE_BOLT), west ? "chain" : "lamp"));
        assert(!t.save && (t.p.crypt & DREW_BOLT) && t.p.xp == old && t.p.hp == 100);
    }
    puts("PASS the west bolt from either side, open after reload with no fight");
}
// Controller responses to the first sentry. Only the guard case reads the
// remaining wind-up (for a controlled parry). The other three replays share
// the same opening and use fixed inputs, including a missed dodge as control.
static void sentryOnDuty(void) {
    static Game t;
    enum { ANSWER, FLANK, MISS, RETREAT };
    for (int mode = 0; mode < 3; mode++)
        for (int tactic = ANSWER; tactic <= RETREAT; tactic++) {
            resume(&t, byTheLamp);
            t.opt.mode = mode;
            Enemy *e = t.enemy + CRYPT_FOES;
            bool shield = false, aimed = false, rocked = false;
            for (int k = 0; k < 226; k++) {
                Cmd c = {0};
                if (k < 112)
                    c.z = 1;
                else if (tactic == ANSWER) {
                    if (e->wind && e->wind <= 7)
                        c.held = L, c.hit = e->wind == 7 ? L : 0;
                    else if (e->stun)
                        c.held = X, c.z = e->z - t.p.z > 1.6f;
                } else if (tactic == RETREAT) {
                    if (k >= 123 && k < 197)
                        c.z = -1;
                } else if (k < 136)
                    c.x = 1;
                else if (k >= 152 && k < 187) {
                    c.z = 1;
                    if (k == 152 && tactic == FLANK)
                        c.hit = c.held = B;
                } else if (k >= 187 && k < 218)
                    c.x = -1;
                step(&t, c);
                shield |= shieldUp(&t, CRYPT_FOES);
                aimed |= e->wind && !shieldUp(&t, CRYPT_FOES);
                rocked |= e->stun > 0;
            }
            assert(shield && aimed && e->attacks == 1 && t.page == PLAY && t.p.area == CRYPT);
            assert((t.p.hp < 100) == (tactic == MISS) && rocked == (tactic == ANSWER));
            assert((e->hp < encounters[CRYPT_FOES].hp) == (tactic == ANSWER));
            if (tactic == RETREAT)
                assert(!inDanger(&t.p) && !(t.p.crypt & BEAT_SENTINEL));
            if (tactic == FLANK)
                assert(t.p.z > e->z + 1 && !shieldUp(&t, CRYPT_FOES) && t.p.xp == byTheLamp.xp);
        }
    puts("PASS the raised shield, guard and answer, roll past, missed roll and retreat in three modes");
}

// Cross the west line, draw a real wisp volley and sprint back through
// the opening. The traveler need never press an attack or claim a win.
static void acrossTheBrass(void) {
    static Game t;
    const int n = CRYPT_FOES + 5;
    for (int mode = 0; mode < 3; mode++) {
        resume(&t, byTheLamp);
        t.opt.mode = mode;
        int flying = 0;
        bool exposed = false;
        for (int k = 0; k <= 456; k++) {
            Cmd c = {0};
            if (k < 184)
                c.x = -1;
            else if (k == 184 || (t.page == TALK && k % 8 == 0))
                c.held = c.hit = A;
            else if (t.page == PLAY) {
                if (t.p.x > -14)
                    c.x = -1;
                else if (k < 366)
                    c.z = 1;
                else if (t.p.z > -18)
                    c.z = -1, c.held = SPRINT;
            }
            step(&t, c);
            exposed |= inDanger(&t.p);
            int volley = 0;
            for (int j = 0; j < PROJECTILES; j++) {
                const Missile *m = t.fight.shots + j;
                if (m->left > 0 && m->owner == n) {
                    assert(m->z >= CRYPT_LINE);
                    volley++;
                }
            }
            if (volley > flying)
                flying = volley;
        }
        assert(exposed && t.enemy[n].attacks == 1 && flying == (mode ? 2 : 1));
        assert(!inDanger(&t.p) && t.p.x < BOLT_X && t.p.z <= -18 && t.p.hp == 100);
        assert((t.p.crypt & DREW_BOLT) && !(t.p.crypt & (BEAT_SENTINEL | BEAT_WISP | BEAT_UNDERTOW)));
    }
    puts("PASS the west passage with one or two sparks, no blows and no lost health");
}
// Walk up to the east chest with a single lantern across the aisle.
// The combat prompt used to open the lid instead of asking for Frost.
static void chestAndWisp(void) {
    static Game t;
    enum { SPELL, READ, LAST_SWING, EMPTY, ALONE };
    for (int mode = 0; mode < 3; ++mode)
        for (int choice = SPELL; choice <= ALONE; ++choice) {
            Save s = byTheLamp;
            int n = CRYPT_FOES + 4;
            s.knock |= MET_JOSS;
            s.frost = FROST_KNOWN;
            s.x = 11.82f;
            s.z = -5.87f;
            s.yaw = 2.18f;
            resume(&t, s);
            t.opt.mode = mode;
            for (int i = CRYPT_FOES; i < CRYPT_END; ++i)
                t.enemy[i].hp = 0;
            if (choice != ALONE)
                t.enemy[n] = (Enemy){.x = 10, .z = 1, .wind = 45, .windLength = 50, .state = WARNING,
                                      .memory = 90, .hp = 26};
            t.target = nearest(&t);
            assert(frostAvailable(&t));
            assert(frostOpponent(&t, n) == (choice != ALONE));
            assert(t.target == EAST_CHEST && !foesNear(&t, 6));
            assert(foesNear(&t, SIGHT_FOE) == (choice != ALONE));
            if (choice == LAST_SWING)
                t.cool = 7;
            if (choice == EMPTY)
                t.mana = 0;
            int mask = choice == READ ? A : L | A;
            step(&t, (Cmd){.held = mask, .hit = mask});
            if (choice == READ || choice == ALONE) {
                assert(t.page == TALK && !t.fight.askFrost && (t.p.crypt & EAST_HOARD));
                assert(t.p.gold == s.gold + 26);
                continue;
            }
            assert(t.page == PLAY && t.fight.askFrost && !(t.p.crypt & EAST_HOARD));
            step(&t, (Cmd){0});
            assert(t.p.gold == s.gold && t.page == PLAY && !t.fight.askFrost);
            if (choice == SPELL)
                assert(t.attack && t.fight.action.form == FROST_FAN);
            else
                assert(!t.attack && strstr(t.msg, choice == EMPTY ? "mana" : "settle"));
        }
    puts("PASS 15 chest visits with Frost, plain A, recovery, low mana or no wisp");
}

// The pair that answered his bell leave when he gives in. Their
// sparks must leave with them. A local wisp and a reflected shot are
// independent, including when the other summoned light fell earlier.
static void lastSparks(void) {
    static Game t;
    for (int mode = 0; mode < 3; ++mode)
        for (int fallen = 0; fallen < 4; ++fallen) {
            resume(&t, byTheLamp);
            t.opt.mode = mode;
            t.page = PLAY;
            t.invul = 0;
            t.p.z = 11;
            t.enemy[UNDERTOW].hp = 25;
            cryptPhase(&t);
            for (int k = 0; k < 2; ++k) {
                int n = UNDERTOW_WISPS + k;
                assert(hostile(&t, n));
                if (fallen & (1 << k))
                    strike(&t, n, STAFF, 99);
            }
            int before = t.p.gold;
            t.p.hp = 1;
            for (int i = 0; i < PROJECTILES; ++i)
                t.fight.shots[i] = (Missile){.owner = UNDERTOW_WISPS + i % 2, .x = t.p.x, .z = t.p.z,
                                              .left = 2, .dz = 1};
            t.fight.shots[3].owner = CRYPT_FOES + 5;
            t.fight.shots[4].owner = -1;
            t.fight.shots[4].reflected = true;
            strike(&t, UNDERTOW, SWORD, 500);
            assert((t.p.crypt & BEAT_UNDERTOW) && t.p.gold == before + 40);
            for (int i = 0; i < PROJECTILES; ++i)
                assert(t.fight.shots[i].left == (i == 3 || i == 4 ? 2 : 0));
            t.fight.shots[3].left = t.fight.shots[4].left = 0;
            assert(combat(&t, (Cmd){0}) && t.p.hp == 1 && t.p.z == 11);
        }
    puts("PASS both lanterns put out with their last sparks, local and reflected shots untouched");
}

void cryptChecks(void) {
    chestAndWisp();
    lastSparks();
    sentryOnDuty();
    acrossTheBrass();
    westPassage();
    tideWords();
    bigFights();
    records();
    shields();
    company();
}
