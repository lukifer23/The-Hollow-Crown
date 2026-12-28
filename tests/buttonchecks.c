#include "charge.h"
#include <string.h>

static Game pond;
static bool reachable[PICNIC_BITS + 1];

static void tap(unsigned hit) {
    assert(pond.page == BUTTON_PAGE);
    buttonInput(&pond, (Cmd){.hit = hit, .held = hit});
}
static void board(Save p, int mate) {
    resume(&pond, p);
    openButton(&pond);
    tap(A);
    assert(pond.tub.mode == AT_THE_QUAY && pond.tub.guest == MICE);
    for (int i = 0; i < MICE && pond.tub.guest != mate; ++i)
        tap(DOWN);
    assert(pond.tub.guest == mate);
    tap(UP);
    tap(DOWN);
    assert(pond.tub.guest == mate);
    tap(Y);
    assert(pond.tub.hint);
    tap(Y);
    assert(!pond.tub.hint && !pond.save);
}

// Explore the legal queue choices independently. Test every boarding
// with and without water in the cup, and leave just short of the bank.
static int crossing(Save p, int pilot, int mate) {
    static const int loads[] = {2, 3, 1, 2, 0};
    int weight = loads[pilot] - loads[mate];
    if (weatherAt(&p).rain > .25f)
        weight += (pilot == TEACAKE) - (mate == TEACAKE);
    unsigned disembark = p.picnic | (1u << pilot);
    if (mate != MICE)
        disembark |= 1u << mate;
    disembark += FIRST_SAIL;
    bool all = (disembark & MICE_OVER) == MICE_OVER;
    for (int abort = 1; abort >= 0; --abort) {
        board(p, mate);
        ButtonBoat *b = &pond.tub;
        assert(b->pilot == pilot && b->bobbin == 0);
        for (int i = 0; i < 4; ++i)
            tap(LEFT);
        assert(b->bobbin == -3);
        for (int k = -3; k <= 3; ++k) {
            if (k != weight) {
                tap(A);
                assert(b->mode == AT_THE_QUAY && b->lean && !pond.save);
            }
            tap(RIGHT);
            if (k < 3)
                assert(pond.sound == (k + 1 < weight   ? TONE_LOW
                                      : k + 1 > weight ? TONE_HIGH
                                                       : TONE_MIDDLE));
            else
                assert(pond.sound == UI);
        }
        assert(b->bobbin == 3);
        for (int k = 3; k > weight; --k)
            tap(LEFT);
        tap(A);
        assert(b->mode == CAST_OFF);
        for (int i = 1; i < ALL_ASHORE - 1; ++i) {
            assert(b->age == i && !pond.save);
            tap(i == TIE_OFF ? DOWN : 0);
        }
        assert(pond.p.picnic == p.picnic && pond.p.xp == p.xp && !pond.save);
        tap(abort ? B | A : 0);
        if (abort) {
            assert(pond.page == PLAY && !pond.save && pond.p.picnic == p.picnic &&
                   pond.p.xp == p.xp);
            continue;
        }
        assert(b->mode == AT_FAR_BANK && pond.save && pond.p.picnic == disembark);
        assert(pond.p.xp == p.xp + (all ? 80 : 0) && valid(&pond.p));
        Save kept = pond.p;
        resume(&pond, kept);
        assert(completed(&pond.p, Q_BUTTON) == all);
        assert(!!buttonTask(&pond.p, Q_BUTTON) == !all);
        assert(!all || buttonChapter(&pond.p)->task.site == -1);
    }
    return (int)disembark;
}
static void queue(Save p) {
    assert(valid(&p));
    if (reachable[p.picnic])
        return;
    reachable[p.picnic] = true;
    int pilot = 0;
    while (pilot < MICE && (p.picnic & (1u << pilot)))
        ++pilot;
    if (pilot == MICE)
        return;
    for (int mate = pilot + 1; mate <= MICE; ++mate) {
        if (mate != MICE && (p.picnic & (1u << mate)))
            continue;
        Save next = p;
        next.picnic = crossing(p, pilot, mate);
        queue(next);
    }
}

static void changeSeats(Save p) {
    board(p, SKEIN);
    int tick = pond.tick, motion = pond.poseTime;
    for (int i = 0; i < 30; ++i)
        step(&pond, (Cmd){0});
    assert(pond.poseTime == motion + 30 && pond.tick == tick && pond.p.clock == p.clock);
    ButtonBoat *b = &pond.tub;
    assert(b->board[SKEIN] == 1);
    for (int j = 1; j <= 31; ++j) {
        tap(DOWN);
        for (int i = 0; i < j; ++i) {
            tap(0);
            int inAir = 0;
            for (int k = SKEIN; k <= PICKLES; ++k)
                inAir += b->board[k] > 0;
            assert(inAir <= 1 && b->board[CHIVE] == 1);
        }
    }
    assert(b->guest == MICE);
    tap(DOWN);
    for (int i = 0; i < 21; ++i)
        tap(0);
    assert(b->guest == SKEIN && b->board[SKEIN] == 1);
    tap(UP);
    tap(UP);
    tap(A);
    assert(b->mode == CAST_OFF && b->guest == PICKLES);
    while (b->age < TIE_OFF)
        tap(0);
    assert(b->board[PICKLES] == 1 && b->board[SKEIN] == 0);
    assert(pond.p.clock == p.clock && pond.tick == tick && !pond.save);
    tap(B);
    assert(pond.page == PLAY && !pond.p.picnic && !pond.save);
}

static void again(Save p) {
    p.picnic = MICE_OVER + 3 * FIRST_SAIL;
    p.xp = 80;
    resume(&pond, p);
    openButton(&pond);
    assert(pond.tub.mode == TEA_FOR_FIVE);
    tap(A);
    for (int i = 0; i < MICE; ++i) {
        assert(pond.tub.again && pond.tub.mode == AT_THE_QUAY && pond.tub.pilot == i);
        for (int k = 0; k < passengers[i].weight; ++k)
            tap(RIGHT);
        tap(A);
        for (int j = 1; j < ALL_ASHORE; ++j)
            tap(0);
        assert(pond.tub.mode == AT_FAR_BANK && !pond.save && pond.tub.xp == 0);
        assert(pond.p.xp == p.xp && pond.p.picnic == p.picnic && valid(&pond.p));
        tap(A);
    }
    assert(!pond.tub.again && pond.tub.mode == TEA_FOR_FIVE && !pond.save);
    tap(B);
    assert(pond.page == PLAY && !pond.save && pond.p.picnic == p.picnic);
}

// The water trough stands on a patch of previously open grass. Recover
// both walking and mounted saves all the way through the old footprint.
static void oldSchoolyard(void) {
    for (int ride = 0; ride < 2; ++ride) {
        int moved = 0;
        float radius = ride ? .49f : .31f;
        for (int i = -13; i <= 13; ++i) {
            for (int j = -12; j <= 12; ++j) {
                float x = TUB_X + .25f * i, z = TUB_Z + .25f * j;
                Save p = {.area = FIELD,
                          .x = x,
                          .z = z,
                          .hp = 100,
                          .gold = 17,
                          .riding = ride,
                          .apples = 7,
                          .sunhart = MET_AMA | FED_ROWAN | COURIER};
                bool blocked = solid(FIELD, x, z, radius);
                assert(recoverPosition(&p) && valid(&p));
                assert(p.area == FIELD && !solid(FIELD, p.x, p.z, radius));
                assert(p.riding == ride && !p.picnic && p.gold == 17);
                float shift = dist(p.x - x, p.z - z);
                assert(blocked ? shift > 0 && shift <= 3.26f : shift == 0);
                moved += blocked;
            }
        }
        assert(moved > 300);
    }
    puts("PASS old schoolyard positions on foot and in the saddle");
}

static void experienceLimit(void) {
    for (int left = 0; left <= 2; ++left) {
        Save p = {.hp = 100,
                  .z = -5,
                  .xp = MAX_XP - left,
                  .picnic = 2 * FIRST_SAIL | 7,
                  .tracked = Q_BUTTON};
        assert(valid(&p));
        board(p, MICE);
        assert(pond.tub.pilot == PICKLES);
        tap(RIGHT);
        tap(RIGHT);
        tap(A);
        for (int j = 1; j < ALL_ASHORE; ++j)
            tap(0);
        assert(pond.save && pond.tub.xp == left && pond.p.xp == MAX_XP);
        assert(completed(&pond.p, Q_BUTTON) && valid(&pond.p));
    }
}

void buttonChecks(void) {
    oldSchoolyard();
    experienceLimit();
    init(&pond);
    Save p = {.z = -5, .hp = 100, .flags = HEARD};
    resume(&pond, p);
    followSpot(&pond, SAGE);
    int pin = pond.pin;
    assert(pin && buttonAsk(&pond, BUTTON_TUB));
    assert(!buttonAsk(&pond, BUTTON_TUB));
    assert(hasLead(&pond.p, Q_BUTTON) && pond.pin == pin && pond.p.tracked == Q_BELL);
    openButton(&pond);
    tap(X);
    assert(!pond.pin && pond.p.tracked == Q_BUTTON && pond.save && valid(&pond.p));
    for (int rain = 0; rain <= 1; ++rain) {
        p.clock = rain ? MINUTE_TICKS * (7 * 60 + 15) : 0;
        assert((weatherAt(&p).rain > .25f) == rain);
        memset(reachable, 0, sizeof reachable);
        queue(p);
        int count = 0;
        for (unsigned k = 0; k <= PICNIC_BITS; ++k) {
            Save candidate = p;
            candidate.picnic = k;
            assert(valid(&candidate) == reachable[k]);
            count += reachable[k];
        }
        assert(count == 12);
    }
    p.picnic = PICNIC_BITS + 1;
    assert(!valid(&p));
    p.picnic = 0;
    p.clock = 0;
    assert(valid(&p));
    again(p);
    changeSeats(p);
    puts("PASS every load and landing, interrupted voyages, rain and shine, a free replay and all "
         "128 "
         "receipts");
}
