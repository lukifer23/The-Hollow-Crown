#include "pilot.h"

// Ask the same questions a player can ask in the journal at every
// checkpoint of every command route. Do not change their active quest.
void checkDirections(const Game *here) {
    if (here->page <= CREATE || runningCourse(here->p.riding))
        return;
    Game view = *here;
    const Save *p = &view.p;
    for (int id = 0; id < QUEST_COUNT; ++id) {
        trackQuest(&view, id);
        const Task *task = questStep(&view, id);
        assert(questTitle(id)[0] && task && task->goal[0]);
        assert(questStory(&view, id)[0] && hintFor(&view, id)[0]);
        if (task->site >= 0 && (task->site >= SITES || sites[task->site].area != p->area)) {
            fprintf(stderr, "%s in %s gives an off-map target: %s (%d)\n", questTitle(id),
                    places[p->area].name, task->goal, task->site);
            assert(0);
        }
        if (p->area == KITE_SEA)
            continue; // the player chooses an island on the flight chart
        Point pt;
        bool guided = waypoint(&view, &pt);
        if (outside(p->area) && completed(p, id))
            assert(!guided && task->site == -1);
        else if (!guided) {
            fprintf(stderr, "%s in %s has no directions: %s\n", questTitle(id),
                    places[p->area].name, task->goal);
            assert(0);
        }
        if (guided)
            assert(isfinite(pt.x) && isfinite(pt.z));
    }
}

static void orrin(void) {
    // Check both choices, with every subset of evidence the player may
    // have when reaching the bell. Missing evidence must stay a real task.
    for (int mask = 0; mask < 64; ++mask) {
        Save p = {.hp = 100, .z = -3, .x = 0, .tracked = Q_BELL};
        if (mask & 1)
            p.flags |= HEARD;
        if (mask & 2) {
            p.flags |= ARMED;
            p.weapon = SWORD;
        }
        if (mask & 4)
            p.flags |= PRINTS;
        if (mask & 8)
            p.flags |= WOOD;
        if (mask & 16) {
            p.flags |= HATCH | BOSS | OPEN;
            if (mask & 32)
                p.flags |= COMPANION;
            p.puzzle = 3;
        }
        assert(valid(&p));
        Game s = {0};
        resume(&s, p);
        assert(nearest(&s) == KEEPER);
        step(&s, (Cmd){.hit = A, .held = A});
        assert(s.page == TALK && s.dialog == KEEPER && (s.p.flags & HEARD));
        bool eligible = (mask & 30) == 30;
        assert(!!(s.p.flags & PAID) == eligible);
        assert(s.p.gold == (eligible ? 35 : 0));
        assert(s.p.xp == ((mask & 1) ? 0 : 5) + (eligible ? 40 : 0));
        assert(!completed(&s.p, Q_BELL));
        if (eligible)
            assert(goal(&s)->site == COTTAGE);
        else if (!(mask & 2))
            assert(goal(&s)->site == SMITH);
        else if (!(mask & 4))
            assert(goal(&s)->site == TRACK);
        else if (!(mask & 8))
            assert(goal(&s)->site == -2);
        else
            assert(goal(&s)->site == TOWER);
        int paid = s.p.gold, points = s.p.xp;
        step(&s, (Cmd){.hit = B, .held = B});
        step(&s, (Cmd){.hit = A, .held = A});
        assert(s.p.gold == paid && s.p.xp == points && valid(&s.p));
    }
}

static void blossom(void) {
    for (int stage = 0; stage < 4; stage++)
        for (int picked = 0; picked < 16; picked++)
            for (int herbs = 0; herbs <= 3; herbs++) {
                Game s = {0};
                Save p = {.hp = 100, .z = -7, .tracked = Q_LAMP, .herbs = herbs, .picked = picked};
                if (stage > 0)
                    p.flags |= FAVOR;
                if (stage > 1)
                    p.flags |= REED;
                if (stage > 2)
                    p.flags |= BEACON;
                resume(&s, p);
                bool shortfall = (!stage && !herbs) || (stage == 2 && herbs < 2);
                int want = stage == 3   ? -1
                           : shortfall  ? (picked == 15 ? INNKEEPER : -3)
                           : stage == 2 ? LANTERN
                           : stage == 1 ? BURROW
                                        : SHEPHERD;
                assert(goal(&s)->site == want);
                assert(needsDawn(&p) == (want == INNKEEPER));
                if (want == -3) {
                    Point t;
                    assert(waypoint(&s, &t));
                    for (int i = 0; i < 4; i++)
                        assert(!(picked & (1 << i)) || t.x != sites[HERB1 + i].x ||
                               t.z != sites[HERB1 + i].z);
                }
            }
}

static void petals(void) {
    for (int mask = 0; mask < 7; ++mask)
        for (int i = 0; i < PETALS; i++) {
            const WindFlower *f = &windFlowers[i];
            if (mask & f->bit)
                continue;
            Save p = {.hp = 100,
                      .area = BLACKROOT,
                      .wick = 1,
                      .windows = EVERY_DOOR,
                      .secondFire = 1,
                      .petals = mask,
                      .tracked = Q_PETALS};
            const Chapter *chapter = NULL;
            for (int n = 0; n <= 15; n++) {
                p.x = f->bud.x + (f->petal.x - f->bud.x) * n / 15;
                p.z = f->bud.z + (f->petal.z - f->bud.z) * n / 15;
                assert(nextLily(&p) == f);
                if (!n)
                    chapter = petalChapter(&p);
                assert(chapter == petalChapter(&p));
                Game s = {.p = p, .y = n > 0};
                Point t;
                assert(waypoint(&s, &t) && t.x == f->petal.x && t.z == f->petal.z);
                assert(!completed(&p, Q_PETALS));
            }
        }
}

static void foxSideTrip(void) {
    // No quest selection or map pin should be necessary to pick up a petal.
    // A chosen story stays with the player through all three and the reply.
    for (int id = 0; id < QUEST_COUNT; id++) {
        if (id == Q_ROOTS || id == Q_PETALS)
            continue;
        for (int pin = 0; pin <= 1; pin++) {
            Game t = {.p = {.hp = 100,
                            .tracked = id,
                            .area = BLACKROOT,
                            .wick = 1,
                            .windows = EVERY_DOOR,
                            .secondFire = 1,
                            .rootSites = 4,
                            .placesRead = (1 << SPLIT_MILL) | (1 << FIRST_STONE),
                            .works = UNDER_MILL}};
            if (id == Q_WINDOW)
                t.p.placesRead |= 1 << SHAREHOUSE;
            if (id == Q_FLEET)
                t.p.works |= DRIFT_LIFTED | BOTH_SEALS | ROLL_READ | OSIER_FLOW;
            int chosen = pin ? mapLandmark(&t.p, 1) + 1 : 0;
            assert(!pin || (chosen > 0 && landmarks[chosen - 1].site == OLD_TREE));
            t.pin = chosen;
            assert(!completed(&t.p, id));
            for (int i = PETALS - 1; i >= 0; i--) {
                const WindFlower *f = &windFlowers[i];
                t.p.x = f->petal.x;
                t.p.z = f->petal.z;
                t.gait.gliding = true;
                t.y = petalHeight(f) - surface(BLACKROOT, t.p.x, t.p.z) - 1.246f;
                liftPetal(&t);
                assert(t.p.petals & f->bit);
                assert(t.save && t.p.tracked == id && t.pin == chosen);
                t.save = 0;
                liftPetal(&t);
                assert(!t.save);
            }
            t.gait.gliding = false;
            t.y = 0;
            t.p.x = -27.72f;
            t.p.z = 42.57f;
            assert(valid(&t.p));
            assert(nearest(&t) == FOX_PERCH);
            for (int i = 0; i < 2; i++) {
                interact(&t, FOX_PERCH);
                assert(t.page == FOX_REPLY);
                writeLetter(&t, (Cmd){.hit = (i == pin ? LEFT : RIGHT)});
                writeLetter(&t, (Cmd){.hit = A});
                assert(completed(&t.p, Q_PETALS) && t.p.xp == 25 && t.p.tracked == id);
                t.page = BOOK;
                t.bookTab = QUESTS;
                t.row = Q_PETALS;
                journalInput(&t, (Cmd){.hit = A});
                assert(t.page == MAP);
                assert(t.p.tracked == id && t.pin == chosen);
                assert(valid(&t.p));
            }
        }
    }
    puts("PASS 16 other stories with and without pins through Fox's petals, both replies and map");
}

// The register itself identifies the town, even if the mill came first.
// Veil can still recognise the writer without consuming the patrol turn-in.
static void beforeTheMilestone(void) {
    int base=UNDER_MILL|DRIFT_LIFTED|BOTH_SEALS|ROLL_READ;
    for(int i=0;i<3;i++)for(int side=0;side<2;side++){
        Game t={.p={.hp=100,.x=-8,.z=41,.tracked=Q_VANISHED,.works=base|(i==0?0:i==1?OSIER_FLOW:GANNET_FLOW),
            .placesRead=1<<(side?SPLIT_MILL:FOUNTAIN_HEAD)}};
        assert(valid(&t.p));
        assert(roadClues(&t.p)==(INSCRIPTION|MOORING));
        assert(roadLead(&t.p)==OLD_SURVEY);
        interact(&t,STRANGER);
        assert(strstr(t.msg,"Nell")&&strstr(t.msg,"Osier")&&t.save);
        assert(t.p.towpath==VEIL_TOLD && t.p.xp==0 && valid(&t.p));
        t.p.flags|=FOUND;
        interact(&t,STRANGER);
        assert((t.p.tales&LETTER)&&t.p.xp==10);
        interact(&t,STRANGER);
        assert(strstr(t.msg,"Nell")&&t.p.xp==10&&t.p.tracked==Q_VANISHED);
        readPlace(&t,OLD_SURVEY);
        assert(roadLead(&t.p)==LINTEL);
        if(i) assert(strstr(inscription(&t.p,SPLIT_MILL),"turns"));
    }
    for(int n=0;n<=EVERY_DOOR;n++){
        Game t={.p={.hp=100,.area=BLACKROOT,.windows=n,.x=-28,.z=44}};
        interact(&t,FOX_PERCH);
        assert(t.page==TALK && t.p.tracked==Q_PETALS && !completed(&t.p,Q_PETALS) && strstr(t.msg,"Wick"));
        assert(goal(&t)->site==(n==0||n==EVERY_DOOR?WICK:OLD_TREE));
        interact(&t,WICK);
        assert(t.p.tracked==Q_PETALS && goal(&t)->site==(n==EVERY_DOOR?PETAL_TARGET:OLD_TREE));
    }
    puts("PASS school first at both entrances, Veil and patrol rewards, Fox with 16 window patterns");
}
void consistencyChecks(void) {
    beforeTheMilestone();
    orrin();
    blossom();
    petals();
    foxSideTrip();
    osierChecks();
    puts("PASS 64 bellkeeper arrivals, 256 bloom states and 192 guidance samples on Fox's lilies");
}
