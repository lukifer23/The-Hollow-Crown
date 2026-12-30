#include "charge.h"
#include "valvebeat.h"

static Game challenge(bool high, int weapon, bool hard) {
    Game t = {.page = PLAY,
              .opt = {.mode = hard},
              .p = {.area = high ? UPPER_GEAR : LOWER_GEAR, .hp = 84, .weapon = weapon}};
    keepKey(&t.p);
    t.p.palace = INTO_COURT | FIRES_EVEN | FIRST_GEAR;
    if (high)
        t.p.palace |= LOW_STEP * BY_CREWS | LAST_GEAR;
    assert(!palaceVisit(&t, high ? UPPER_RAIL : LOWER_RAIL));
    assert(t.palace.mode == SIGNED_RAIL && !onActionFloor(&t));
    palaceInput(&t, (Cmd){.hit = A});
    assert(onActionFloor(&t) && t.palace.rail.stage == AIM_GLOVE);
    return t;
}

static void frames(Game *t, int ticks, int held) {
    for (int i = 0; i < ticks; i++) {
        assert(onActionFloor(t));
        palaceInput(t, (Cmd){.hit = i ? 0 : held, .held = held});
    }
}

static void finish(Game *t) {
    bool high = t->p.area == UPPER_GEAR;
    int lives = t->palace.rail.lives;
    unsigned last = 0;
    for (int i = 0; i < 2200 && onActionFloor(t); i++) {
        unsigned key = meetGlove(t);
        palaceInput(t, (Cmd){.held = key, .hit = key & ~last});
        last = key;
        if (onActionFloor(t)) {
            if (t->palace.rail.lives != lives) {
                const RailFight *r = &t->palace.rail;
                fprintf(stderr,
                        "Valve missed on level %d, mode %d, weapon %d, limb %d, "
                        "frame %d, valve %d, x %.2f, z %.2f, %d catches, heat %d\n",
                        t->p.area, t->opt.mode, t->p.weapon, bowLimb(&t->p), i, t->palace.target,
                        r->x, r->z, r->broken, r->heat);
                assert(r->lives == lives);
            }
            assert(validPalace(&t->p));
        }
    }
    assert(t->page == PALACE_PAGE && t->palace.mode == GEAR_TURNS);
    assert(palaceMethod(t->p.palace, high) == BY_GLOVE && !(t->p.palace & SCORE_STATE));
    assert(validPalace(&t->p) && t->p.hp == 84);
    palaceInput(t, (Cmd){.hit = B});
    assert(t->page == PLAY && palaceVisit(t, high ? UPPER_CREW : LOWER_CREW));
}

static void lastTicks(Game *t, int ticks) {
    for (int i = 0; i < 400 && (t->palace.rail.stage != DROP_GLOVE || t->palace.rail.tick > ticks);
         i++)
        frames(t, 1, 0);
    assert(t->palace.rail.stage == DROP_GLOVE && t->palace.rail.tick == ticks);
}

static void magicGuards(void) {
    Game t = challenge(false, SWORD, true);
    RailFight *r = &t.palace.rail;
    frames(&t, 1, A);
    assert(!r->recover && !r->chill && !r->cast);
    t.p.school = SCHOOL_LESSONS | LONG_FROST | ROOT_REACH | BRIEF_GLOW;
    frames(&t, 1, A);
    assert(r->chill == 161 && r->recover && !r->heat);
    int start = r->tick;
    frames(&t, 28, LEFT);
    assert(start - r->tick == 14 && r->x < -3.4f);
    frames(&t, 1, Y);
    assert(!r->flare && r->chill);
    t = challenge(false, SWORD, true);
    t.p.school = BED_LESSON;
    frames(&t, 1, R);
    assert(t.palace.root == 1 && r->vine);
    frames(&t, 30, LEFT);
    lastTicks(&t, 1);
    frames(&t, 1, 0);
    assert(!r->vine && !r->spoiled && t.palace.opening && !overValve(r, 1));
    t = challenge(true, STAFF, true);
    t.p.school = PAN_LESSON;
    frames(&t, 32, LEFT);
    lastTicks(&t, 3);
    frames(&t, 3, L);
    assert(r->parried && t.palace.mirror && !gloveKnown(&t));
    frames(&t, 1, Y);
    assert(gloveKnown(&t) && r->flare);
    lastTicks(&t, 1);
    frames(&t, 1, 0);
    assert(!r->spoiled && !overValve(r, 2) && t.palace.opening);
    for (int hand = 0; hand < HANDS; hand++) {
        t = challenge(false, 0, true);
        t.p.school = SCHOOL_LESSONS | HAS_CUFF | ((hand + 1) * CUFF_RUNE);
        lastTicks(&t, 3);
        frames(&t, 3, L);
        assert(r->parried && r->spell == hand && r->ward && !r->recover);
        assert(hand == ICE_HAND ? r->chill : hand == GREEN_HAND ? r->vine : r->flare);
        assert(t.palace.root == t.palace.target || hand != GREEN_HAND);
    }
}

static void differentFeet(void) {
    Game t = challenge(false, SWORD, true);
    t.p.trials = HEAVY_GRIP * FITTING;
    t.p.ashbank |= BAKER_RING;
    RailFight *r = &t.palace.rail;
    assert(!gloveKnown(&t));
    t.p.palace |= DOWN_PLUMB | PLUMMET;
    assert(gloveKnown(&t));
    frames(&t, 10, LEFT);
    float heavyX = r->x;
    frames(&t, 10, RIGHT);
    frames(&t, 70, L);
    assert(r->guard && !r->steam && r->heat);
    t = challenge(false, SWORD, true);
    t.p.outfit = FEATHER_MAIL;
    frames(&t, 10, LEFT);
    assert(r->x < heavyX);
    frames(&t, 10, RIGHT);
    for (int n = 0; n < 70 && !r->steam; ++n)
        frames(&t, 1, L);
    assert(!r->guard && r->steam && t.sound == SWEEP);
    t = challenge(false, SWORD, true);
    lastTicks(&t, 4);
    frames(&t, 4, B);
    assert(!r->spoiled && !t.palace.opening && r->beat == 1);
    t = challenge(false, BOW, true);
    t.p.hammer = ARROW_GLASS | ARROW_LIGHT | WILLOW_BOW;
    lastTicks(&t, 4);
    frames(&t, 4, L);
    frames(&t, 4, X);
    frames(&t, 1, 0);
    assert(!r->broken && !r->flare);
    frames(&t, pullTime(WILLOW_BOW), X);
    frames(&t, 1, 0);
    assert(r->broken == 1 && r->flare && t.palace.shaft);
}

void gloveChecks(void) {
    int arms[] = {0, SWORD, MAUL, BOW, STAFF};
    for (int i = 0; i < COUNT(arms); i++)
        for (int high = 0; high < 2; high++)
            for (int hard = 0; hard < 2; hard++) {
                Game t = challenge(high, arms[i], hard);
                finish(&t);
            }
    Game t = challenge(true, SWORD, true);
    t.p.trials = HEAVY_GRIP * FITTING;
    t.p.ashbank |= BAKER_RING;
    t.p.pets |= WALKIES;
    finish(&t);
    t = challenge(true, BOW, true);
    t.p.hammer = HORN_BOW;
    finish(&t);
    magicGuards();
    differentFeet();
    puts("PASS both royal guards, all arms and bare hands, three schools and bindings, heat, parry "
         "and roll");
}
