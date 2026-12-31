#include "recap.h"
#include "pilot.h"
#include "conversations.h"
#include <stdlib.h>

// A coordinate in the right district is not enough. The local object
// must exist in this state. Vesper's sockets take a reflected beam, not A.
static bool liveLead(const Game *g, int site) {
    if (site < 0)
        return true;
    if (site >= SITES || liveSite(g, site).area != g->p.area)
        return false;
    if (site >= MOON_SOCKET && site <= SUN_SOCKET)
        return g->p.area == MERIDIAN && site == MOON_SOCKET + unbound(&g->p);
    return siteStands(g, site);
}

static void tryNeedle(const Game *g, const char *title) {
    Point pt;
    const Task *next = goal(g);
    if (!next || !*next->goal || !liveLead(g, next->site) ||
        !destination(g, &pt) || !isfinite(pt.x) || !isfinite(pt.z)) {
        fprintf(stderr, "Cannot follow %s in %s at %d XP. Needle %d gives %s (%d)\n",
                title, places[g->p.area].name, g->p.xp, g->pin,
                next ? next->goal : "nothing", next ? next->site : -1);
        abort();
    }
}

// Exercise live state here. A reload alone loses a moving leaf, a boat,
// a person on a walk and other things that change during a visit.
static void liveNotices(const Game *here) {
    Game t = *here;
    for (int k = 0; k < SIDE_NOTICES; ++k) {
        if (!sideOpen(&t.p, k))
            continue;
        t.pin = here->pin;
        followSide(&t, k, false);
        assert(t.page == PLAY && t.pin && t.p.tracked == here->p.tracked);
        tryNeedle(&t, sideNotice(k)->title);
        // A bare area marker must lead beyond the door. If this happens
        // to be the room already, a fresh selection mustn't just say leave.
        if (t.pin == AREA_PIN - t.p.area) {
            int target = goal(&t)->site;
            if (target >= 0 && wayTo(target) >= 0) {
                fprintf(stderr, "Notice %s leads straight out of %s via %s\n",
                        sideNotice(k)->title, places[t.p.area].name, sites[target].name);
                abort();
            }
            reachArea(&t);
            assert(t.pin);
        }
    }
    for (int slot = 0; slot < JOB_SLOTS; ++slot) {
        int id = heldJob(&t.p, slot);
        if (id) {
            followJob(&t, slot);
            assert(workSlot(&t) == slot);
            tryNeedle(&t, jobAt(id)->title);
        }
    }
}

// Ask the same questions a player can ask in the journal at every
// checkpoint of every command route. Do not change their active quest.
void checkDirections(const Game *here) {
    if (here->page <= CREATE || runningCourse(here->p.riding))
        return;
    liveNotices(here);
    Game view = *here;
    const Save *p = &view.p;
    int previous = -1;
    // On this copy the traveler doesn't change until tracking begins.
    // Pair every card with its page without rebuilding both books per row.
    Prints prints = witnessed(p);
    int cards = printTotal(prints);
    StoryPages visible = bookPages(p);
    for (int i = 0; i < cards; ++i) {
        StoryCard card = readCard(p, prints, i);
        if (i == 1 && p->again) { // Always second, whatever else has happened
            assert(card.plate == AGAIN_PLATE);
            continue;
        }
        // The original sheet keeps its IDs. First light, fifteen additions,
        // the old order, then the Far Shore through Living Roads.
        int rank = card.plate;
        assert(rank >= 0 && rank < STORY_PRINTS);
        if (rank >= 27 && rank <= 31) {
            assert(card.quest == -1);
            StoryCard note = activityNotes(p, rank);
            assert(note.plate == rank && note.quest == -1 && *note.title && *note.memory && *note.question);
        } else {
            assert((unsigned)card.quest < QUEST_COUNT && hasPage(visible, card.quest));
            assert(*questStep(&view, card.quest)->goal);
        }
        if (rank >= 94 && rank < 109)
            rank -= 93;
        else if (rank && rank < 94)
            rank += 15;
        assert(rank > previous);
        if (card.plate >= 94)
            assert(completed(p, card.quest));
        assert(*card.title && *card.memory && *card.question);
        previous = rank;
    }
    view.page = PAUSE;
    openContents(&view);
    const QuestList *list = &view.index;
    assert(samePages(list->visible, visible));
    assert(list->count == journalCount(p) && list->ids[list->cursor] == p->tracked);
    for (int j = 0; j < list->count; ++j)
        assert(list->ids[j] == journalId(p, j));
    assert(list->totals[LIST_DONE] + list->totals[LIST_OPEN] == list->count);
    assert(list->totals[LIST_HERE] <= list->totals[LIST_OPEN]);
    for (int n = 0; n < LIST_FILTERS; ++n) {
        browseContents(&view, (Cmd){.hit = RIGHT});
        assert(list->count > 0 && list->count == list->totals[list->filter]);
        for (int i = 0; i < list->count; ++i) {
            int id = list->ids[i];
            if (list->filter == LIST_ASIDE) {
                int k = id - QUEST_COUNT;
                assert(sideNotice(k) && (sideOpen(p, k) || sideDone(p, k)));
                if (sideOpen(p, k) && farState(p, farStopOf(sideArea(p, k))) == PLACE_HIDDEN)
                    fprintf(stderr, "Nobody could find %s: %s is off the map\n", sideNotice(k)->title, places[sideArea(p, k)].name);
                if (sideOpen(p, k)) // And the needle can always start for it
                    assert(sideArea(p, k) >= 0 && farStopOf(sideArea(p, k)) >= 0 && farState(p, farStopOf(sideArea(p, k))) != PLACE_HIDDEN);
                continue;
            }
            if (list->filter == LIST_HERE) {
                assert(!completed(p,id) && list->metres[id] >= 0);
                if (i)
                    assert(list->metres[list->ids[i-1]] <= list->metres[id]);
            } else if (list->filter != LIST_ALL)
                assert(completed(p,id) == (list->filter == LIST_DONE));
        }
    }
    browseContents(&view, (Cmd){.hit = B});
    assert(view.pin == here->pin && view.p.tracked == here->p.tracked && view.page == PAUSE);
    for (int id = 0; id < QUEST_COUNT; ++id) {
        trackQuest(&view, id);
        const Task *task = questStep(&view, id);
        assert(questTitle(id)[0] && task && task->goal[0]);
        const char *hint = hintFor(&view, id);
        assert(questStory(&view, id)[0] && hint[0]);
        const Gate *gate = gateAt(task->site);
        // A room's own job on somebody else's page brings its own hint along
        const Chapter *own = chapter(p, id);
        for (int k = 0; !gate && own && own->task.site != task->site && task->site >= 0 && k < QUEST_COUNT; k++) {
            const Chapter *c = k == id || completed(p, k) ? NULL : chapter(p, k);
            if (c && c->task.site == task->site && !strcmp(c->task.goal, task->goal)) {
                assert(strcmp(hint, own->hint) || !strcmp(hint, c->hint));
                break;
            }
        }
        // And the way out is where it says it is
        if (strstr(hint, "Look for the gold glint.") && task->site >= 0 && task->site < SITES && (strstr(hint, " at the ") || strstr(hint, "south wall")))
            assert((strstr(hint, "north") != NULL) == (sites[task->site].z > 0));
        if (gate) {
            assert(!strcmp(hint, gate->hint));
            assert(strstr(hint, "ress A"));
        }
        if (task->site >= 0 &&
            (task->site >= SITES || liveSite(&view, task->site).area != p->area)) {
            fprintf(stderr, "%s in %s gives an off-map target: %s (%d)\n", questTitle(id),
                    places[p->area].name, task->goal, task->site);
            assert(0);
        }
        if (p->area == KITE_SEA)
            continue; // the player chooses an island on the flight chart
        Point pt;
        bool guided = waypoint(&view, &pt);
        // Hiding is a timed instruction. The stars have left their post.
        bool hiding = id == Q_SKYFUL && p->area == DARK_BIT && view.skyful.hiding;
        if (hiding) {
            assert(!guided && task->site == READY_STAR && liveLead(&view, task->site));
            assert(hidingSeconds(&view, goal(&view)) == (view.skyful.hiding + 59) / 60);
            assert(!destination(&view, &pt) && questMetres(&view, id) == -1);
        } else if (outside(p->area) && completed(p, id))
            assert(!guided && task->site == -1);
        else if (!guided) {
            fprintf(stderr, "%s in %s has no directions: %s\n", questTitle(id),
                    places[p->area].name, task->goal);
            assert(0);
        }
        if (guided)
            assert(isfinite(pt.x) && isfinite(pt.z));
        // The list ignores pins. Its distances must match the actual destination once followed.
        if (hasPage(visible, id)) {
            if (!completed(p, id)) {
                if (!liveLead(&view, task->site)) {
                    fprintf(stderr, "Missing step in %s, %s at %d XP. %s (%d)\n",
                            places[p->area].name, questTitle(id), p->xp, task->goal, task->site);
                    abort();
                }
                if (!hiding)
                    tryNeedle(&view, questTitle(id));
            }
            int metres = -1;
            if (outside(p->area) && !completed(p,id) && !gateAt(task->site) &&
                destination(&view, &pt))
                metres = (int)roundf(dist(pt.x-p->x,pt.z-p->z));
            if (list->metres[id] != metres) {
                fprintf(stderr,"%s in %s list distance %d, travel %d\n",
                        questTitle(id),places[p->area].name,list->metres[id],metres);
                assert(0);
            }
        }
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
        if ((p.flags & HATCH) && !eligible) {
            assert(strstr(s.msg, "Cinder"));
            if (p.flags & ARMED) {
                const char *left = p.flags & PRINTS ? "hound" : "tracks";
                assert(strstr(s.msg, left) && strstr(questStory(&s, Q_BELL), left));
            }
        }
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
        if (eligible) {
            assert(strstr(s.msg, "cottage") && strstr(questStory(&s, Q_BELL), "key"));
            interact(&s, COTTAGE);
            assert(s.p.area == HOME && completed(&s.p,Q_BELL));
            assert(!strstr(questStory(&s, Q_BELL), "key"));
        }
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
                if (stage) {
                    interact(&s, SHEPHERD);
                    const char *reminder = stage == 1 ? "rabbit"
                                            : stage == 3 ? "bell"
                                            : want == INNKEEPER ? "Marn" : "lantern";
                    assert(strstr(s.msg, reminder) && s.p.herbs == herbs && !s.p.gold);
                }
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
            if (id == Q_VESPER || id == Q_PRINTER)
                t.p.skyworks = SAW_ORRERY | SAW_CISTERN | SAW_RISE | SKY_FIVE | (2u << SKY_HAND) |
                               (7u << SKY_BITE);
            if (id == Q_ORBITS || id == Q_VESPER || id == Q_PRINTER)
                t.p.watch = WATCH_RECORDS;
            if (id == Q_PRINTER) {
                t.p.keeper =
                    SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH | SOUND_HORN;
                addPage(&t.p.leads, Q_PRINTER);
            }
            if (id == Q_BASKET) {
                t.p.amber = amberHousehold();
                addPage(&t.p.leads, Q_BASKET);
            }
            if (id == Q_LIGHT)
                t.p.knock = ENTERED_BOUGH, t.p.hold = ENTERED_HOLD;
            if (id == Q_WATERBELL)
                t.p.knock = ENTERED_BOUGH, t.p.hold = HOLD_BITS, t.p.march = ENTERED_MARCH;
            if (id == Q_TRACKS)
                t.p.knock = ENTERED_BOUGH, t.p.hold = HOLD_BITS, t.p.tracks = READ_GAP;
            if (id == Q_KEEPER)
                t.p.knock = ENTERED_BOUGH, t.p.hold = HOLD_BITS, t.p.march = MARCH_BITS, t.p.choir = PAID_FARE;
            if (id == Q_EMBER || id == Q_ASHBANK || id == Q_BELLOWS || id == Q_DEBT || id == Q_FURNACE || id == Q_AUDIENCE)
                t.p.ember = ENTERED_EMBER;
            if (id == Q_ASHBANK)
                t.p.ashbank = FOUND_ASHBANK;
            if (id == Q_BELLOWS) {
                t.p.ashbank = BREAD_DELIVERED;
                t.p.bellows = GREY_ARRIVAL;
            }
            if (id == Q_DEBT) {
                t.p.ashbank = BREAD_DELIVERED;
                t.p.bellows = GREY_DELIVERED;
                t.p.debt = CASE_BEGUN;
            }
            if (id == Q_AUDIENCE) {
                t.p.ashbank = BREAD_DELIVERED;
                t.p.bellows = GREY_DELIVERED;
                t.p.debt = HEARING_SETTLED;
                t.p.furnace = DAWN_JAWS;
                t.p.audience = INTO_RELAY;
            }
            if (id == Q_FURNACE) {
                t.p.ashbank = BREAD_DELIVERED;
                t.p.bellows = GREY_DELIVERED;
                t.p.debt = HEARING_SETTLED;
                t.p.furnace = TO_THE_WORKS;
            }
            if (id == Q_DEEP) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = ENTERED_DEEP;
            }
            if (id == Q_CITY) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = DEEP_BITS;
                t.p.coast = COAST_BITS;
                t.p.city = ENTERED_CITY;
            }
            if (id == Q_MEETING) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = DEEP_BITS;
                t.p.coast = COAST_BITS;
                t.p.city = CITY_BITS;
                t.p.table = ASKED_CHAIRS;
            }
            if (id == Q_STARS || id == Q_TEAPOT || id == Q_WAVE || id == Q_PLAY || id == Q_TOPSY || id == Q_UM || id == Q_SKYFUL) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = DEEP_BITS;
                t.p.coast = COAST_BITS;
                t.p.city = CITY_BITS;
                t.p.table = TABLE_BITS & ~RETURNED_HOURS;
                t.p.snow = MET_YARA | WOKE_RIME, t.p.suns = SUNS_ALL;
                t.p.isles = id == Q_STARS ? ASKED_YARA : LOOKED_UP * 2 - 1;
                t.p.teapot = id == Q_WAVE || id == Q_PLAY || id == Q_TOPSY || id == Q_UM || id == Q_SKYFUL ? FIFTH_UP * 2 - 1 : id == Q_TEAPOT ? ASKED_POT : 0;
                t.p.wave = id == Q_WAVE ? ASKED_WAVE : id == Q_PLAY || id == Q_TOPSY || id == Q_UM || id == Q_SKYFUL ? (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP : 0;
                t.p.playtime = id == Q_PLAY ? ASKED_BELL : id == Q_TOPSY || id == Q_UM || id == Q_SKYFUL ? (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP : 0;
                t.p.topsy = id == Q_TOPSY ? ASKED_TOPSY : id == Q_UM || id == Q_SKYFUL ? (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP : 0;
                t.p.um = id == Q_UM ? ASKED_UM : id == Q_SKYFUL ? (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP : 0;
                t.p.skyful = id == Q_SKYFUL ? ASKED_SKY : 0;
            }
            if (id == Q_TALLRAIN || id == Q_SUNDRIFT || id == Q_TRESTLE || id == Q_FARSTEP || id == Q_SLEEVE || id == Q_SUPPER) {
                t.p.passage = CASE_BEGUN|RIGGED|FED_CREW|ADRIFT|GUESSED_WEIGHT|NEEDLE_TEST|
                              TRUE_NORTH|ROUND_SPIT|FIRST_VOYAGE|IRON_DRAW|KEPT_COURSE|63u*CASE_NOTE;
                t.p.tallrain = SAILED_EAST;
            }
            if (id == Q_SUNDRIFT || id == Q_TRESTLE || id == Q_FARSTEP || id == Q_SLEEVE || id == Q_SUPPER) {
                t.p.tallrain |= FERRY_SHEET|TALL_CHART|THREE_MUFFLES|NEW_CHANNEL|FERRY_HOME;
                t.p.sundrift = FOUND_SANDS;
                if (id == Q_TRESTLE || id == Q_FARSTEP || id == Q_SLEEVE || id == Q_SUPPER) {
                    t.p.sundrift |= MET_TAVI|TWIN_SHADE|UNDER_SAND|LATCH_FOUR|SPARE_TOOTH|LAMP_GARDEN;
                    t.p.quay = CASE_BEGUN;
                    if (id == Q_FARSTEP || id == Q_SLEEVE || id == Q_SUPPER) {
                        t.p.quay = CASE_BEGUN | 63u*CASE_NOTE | QUAY_LINKS | HOUSE_THEORY | RED_THREAD | NAMES_DRY | NAME_PROW;
                        t.p.farstep = FOUND_FARSTEP;
                        if (id == Q_SLEEVE || id == Q_SUPPER) {
                            t.p.farstep |= FORK_READY | STRAPS_CUT | HORN_TRAIL;
                            t.p.calls |= 1u << TANGLE;
                            t.p.sleeve = HELD_THE_END;
                            if (id == Q_SUPPER) {
                                t.p.sleeve |= HOME_SLEEVE | TIDE_SLEEVE | SHIP_SLEEVE |
                                              NETTLE_SAILED | SAILED_TOGETHER;
                                t.p.pearYard = PEAR_GATE;
                            }
                        }
                    }
                }
            }
            if (id == Q_VOYAGE || id == Q_TALLRAIN || id == Q_SUNDRIFT || id == Q_TRESTLE || id == Q_FARSTEP || id == Q_SLEEVE || id == Q_SUPPER) {
                introduce(&t, BESS);
                t.save = 0;
                t.p.lamps = LAMPS_KEPT;
            }
            if (id == Q_VOYAGE) {
                t.p.passage = CASE_BEGUN;
            }
            if (id == Q_THURSDAY) {
                t.p.calls = (1u << TANGLE) | KNOT_DONE;
                t.p.thursday = KNOT_TICKET;
            }
            if (id == Q_HAMMER) {
                t.p.flags |= ARMED;
                t.p.weapon = SWORD;
                t.p.knock = ENTERED_BOUGH;
                t.p.hold = HOLD_BITS;
                t.p.hammer = TALLA_SENT;
            }
            if (id == Q_TRIALS) {
                t.p.knock = ENTERED_BOUGH;
                t.p.hold = HOLD_BITS;
                t.p.trials = YARD_ENTERED;
            }
            if (id == Q_MINUTE) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = DEEP_BITS;
                t.p.coast = COAST_BITS;
                t.p.city = CITY_BITS;
                t.p.minuteCase = CASE_BEGUN;
            }
            if (id == Q_SCHOOL) {
                t.p.lake=SAW_OSIER;
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
                t.p.school=ENTERED_GLASS;
            }
            if (id == Q_CURTAIN) {
                t.p.lake=SAW_OSIER;
                t.p.curtain=TOOK_HOOD;
            }
            if (id == Q_THIRD) {
                t.p.lamps=LAMPS_KEPT;
                introduce(&t,BESS);
                t.p.thirdCup=CASE_BEGUN;
            }
            if (id == Q_POCKETS) {
                t.p.flags |= ARMED | BOSS | PAID | DEED | HATCH;
                t.p.puzzle = 3, t.p.weapon = SWORD;
                t.p.braid = FOX_MISSING;
            }
            if (id == Q_CASE) {
                t.p.flags |= ARMED | BOSS | PAID | DEED | HATCH;
                t.p.puzzle = 3, t.p.weapon = SWORD;
                t.p.riverCase = CASE_BEGUN;
            }
            if (id == Q_POST || id == Q_WARM || id == Q_KINDS || id == Q_WINDS || id == Q_PEAK || id == Q_CROSS || id == Q_ROOST || id == Q_NIGHT) {
                t.p.flags |= ARMED | BOSS | PAID | DEED | HATCH;
                t.p.puzzle = 3, t.p.weapon = SWORD;
                t.p.snow = MET_YARA | WOKE_RIME, t.p.suns = SUNS_ALL;
                t.p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP;
                t.p.post = id != Q_POST ? POST_BITS : ASKED_POST;
                t.p.warm = id >= Q_KINDS ? WARM_BITS : id == Q_WARM ? GOT_REPLY : 0;
                t.p.kinds = id >= Q_WINDS ? KIND_BITS : id == Q_KINDS ? KINDS_ASKED : 0;
                t.p.winds = id == Q_PEAK || id == Q_CROSS || id == Q_ROOST || id == Q_NIGHT ? WIND_BITS & ~(7 * SKY_TODAY | 7 * LAST_FLYER) : id == Q_WINDS ? WINDS_ASKED : 0;
                t.p.peak = id == Q_PEAK ? PEAK_ASKED : id == Q_ROOST || id == Q_NIGHT ? PEAK_BITS : 0;
                t.p.night = id == Q_NIGHT ? NIGHT_ASKED : 0;
                t.p.roost = id == Q_ROOST ? ROOST_POSTS : 0;
                t.p.loft = id == Q_CROSS ? FURL_ASKED : 0;
            }
            if (id == Q_COAST) {
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.deep = DEEP_BITS;
                t.p.coast = ENTERED_COAST;
            }
            if (id == Q_LISTENER || id == Q_KNOCK)
                addPage(&t.p.leads, id);
            if (id == Q_AMBER)
                t.p.amber = SAW_CHALK;
            if (id == Q_CART)
                t.p.carriage = CART_FOUND;
            if (id == Q_TOR)
                t.p.hillside = kinds[BARLEY_GOOSE].stamp;
            if (id == Q_SHADOW)
                t.p.watch = WATCH_GLASS;
            if (id == Q_WINGS)
                t.p.sail = HEARD_KID;
            if (id == Q_POTS)
                t.p.shore = 1u << (SHELL_KILN - PASS_BOWL);
            if (id == Q_TERN)
                t.p.lamps = LAMP_RUMOR;
            if (id == Q_CABLE) {
                t.p.cutRead = 1 << (HIGH_WINCH - BELL_CUT);
                t.p.line = WIRE_BOOK;
            }
            if (id == Q_TABLE)
                tableFixture(&t.p, 1);
            if (id == Q_SHEEP)
                t.p.placesRead |= 1 << BARLEY;
            if (id == Q_GARLAND)
                t.p.placesRead |= 1 << RELAY;
            if (id == Q_WINDOW)
                t.p.placesRead |= 1 << SHAREHOUSE;
            if (id == Q_FLEET)
                t.p.works |= DRIFT_LIFTED | BOTH_SEALS | ROLL_READ | OSIER_FLOW;
            if (id == Q_TEETH || id == Q_ADDRESS || id == Q_BUTTON || id == Q_LAST_CART)
                t.p.leads = onePage(id); // Invitation before visiting the first site
            if (id == Q_POSTSCRIPT) {
                postVisitFixture(&t.p, false, true);
                t.p.leads = onePage(id);
            }
            if (id == Q_RUFUS || id == Q_TURN) {
                t.p.lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_HOME | (42 * AVIS_CART);
                if (id == Q_TURN)
                    t.p.roadLamps = LAMP_AGREED | NIGHT_RUN | AT_KETTLE * TIN_CUP | AT_BELLWATER * TIN_MITT;
                t.p.leads = onePage(id);
            }
            if (id == Q_WHEEL)
                t.p.leads = onePage(id); // Copied from the board before seeing the cart
            if (id == Q_LID) {
                t.p.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
                t.p.leads = onePage(id); // Pip's note, before meeting the apprentice
            }
            // The traveler left the tracked story to fly over Blackroot.
            // Set prerequisites above, never the location of the petal.
            assert(t.p.area == BLACKROOT);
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
    puts("PASS other stories with and without pins through Fox's petals, both replies and map");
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
        if (n) {
            assert(!strstr(questStory(&t,Q_ROOTS), "Wick"));
            assert(!strstr(storyCard(&t.p,1).memory, "Wick"));
        }
        assert(t.page==TALK && t.p.tracked==Q_PETALS && !completed(&t.p,Q_PETALS) && strstr(t.msg,"Wick"));
        assert(goal(&t)->site==(n==0||n==EVERY_DOOR?WICK:OLD_TREE));
        interact(&t,WICK);
        if (n) assert(strstr(t.msg, "I'm Wick"));
        assert(t.p.tracked==Q_PETALS && goal(&t)->site==(n==EVERY_DOOR?PETAL_TARGET:OLD_TREE));
    }
    puts("PASS school first at both entrances, Veil and patrol rewards, Fox with 16 window patterns");
}
static void patrolOrder(void) {
    for (int threats=0; threats < 4; ++threats) {
        Game t={.p={.hp=100,.tracked=Q_ROAD,.weapon=SWORD,.flags=ARMED,.cleared=threats}};
        interact(&t,GUARD);
        assert(strstr(t.msg,"chest") && !t.p.xp);
        t.p.flags |= FOUND;
        interact(&t,GUARD);
        assert(strstr(t.msg,"Veil") && !t.p.xp);
        interact(&t,STRANGER);
        assert((t.p.tales&LETTER) && t.p.xp==10);
        interact(&t, STRANGER);
        assert(t.p.xp == 10 && strstr(t.msg, threats == 3 ? "Fen" : threats & 1 ? "glasswing" : "millstone"));
        interact(&t,GUARD);
        if (threats != 3) {
            assert(strstr(t.msg,(threats&1)?"glasswing":"millstone") && t.p.xp==10);
            t.p.cleared=3;
            interact(&t,GUARD);
        }
        assert(completed(&t.p,Q_ROAD) && t.p.gold==16 && t.p.xp==40);
        interact(&t,GUARD);
        assert(t.p.gold==16 && t.p.xp==40);
    }
    puts("PASS patrol chest, Veil, four threat orders and Fen's thread");
}

// Read either record before meeting the scholar. Revisiting the wrong
// room, Pip or the hooks must point to the one thing still missing.
static void bothRecords(void) {
    for (int first = 1; first <= 2; ++first) {
        Game t = {.p = {.hp = 100, .z = -10, .flags = OPEN, .tracked = Q_SCORE}};
        bool log = first == 1;
        t.p.area = log ? ARCHIVE : RILL;
        t.p.x = log ? 4.4f : -5.61f;
        t.p.z = log ? -10 : 10.3f;
        interact(&t, log ? MEMORY : TALLY);
        assert(t.p.histories == first && !t.p.tales && valid(&t.p));
        const char *other = log ? "Singing Rill" : "Lantern Archive";
        assert(strstr(hintFor(&t, Q_SCORE), other));
        t.p.area = HUSH;
        t.p.x = log ? 6.89f : -6.89f;
        t.p.z = 0;
        assert(goal(&t)->site == (log ? WATER_WAY : LIGHT_WAY));
        assert(strstr(hintFor(&t, Q_SCORE), other));
        t.p.area = FIELD;
        assert(goal(&t)->site == TOWER);
        interact(&t, SAGE);
        assert(strstr(t.msg, other) && !t.p.xp);
        interact(&t, PIP);
        assert(strstr(t.msg, "Una") && !t.p.xp);
        t.p.area = log ? RILL : ARCHIVE;
        t.p.x = log ? -5.61f : 4.4f;
        t.p.z = log ? 10.3f : -10;
        assert(goal(&t)->site == (log ? TALLY : MEMORY));
        interact(&t, goal(&t)->site);
        assert(t.p.histories == 3 && !t.p.tales && !t.p.xp);
        t.p.area = FIELD;
        t.p.x = -3;
        t.p.z = -2;
        interact(&t, CHIMES);
        assert(strstr(t.msg, "Una"));
        interact(&t, PIP);
        assert(strstr(t.msg, "Una") && !t.p.xp);
        interact(&t, SAGE);
        interact(&t, SAGE);
        assert(strstr(t.msg, "Pip") && t.p.xp == 15);
        interact(&t, CHIMES);
        assert(strstr(t.msg, "Pip") && t.p.tales == SCORE);
        interact(&t, PIP);
        interact(&t, PIP);
        assert(strstr(t.msg, "pipes") && t.p.xp == 25 && t.p.tales == (SCORE | PIPES));
        assert(goal(&t)->site == CHIMES && valid(&t.p));
    }
    puts("PASS both record orders, wrong wing, early chimes, Pip and Una referrals");
}

void consistencyChecks(void) {
    bothRecords();
    patrolOrder();
    beforeTheMilestone();
    orrin();
    blossom();
    petals();
    foxSideTrip();
    osierChecks();
    puts("PASS 64 bellkeeper arrivals, 256 bloom states and 192 guidance samples on Fox's lilies");
}
