#include "game.h"

static const Chapter passage[] = {
    {1,
     {0, SALT_TENDER, "Four places at dinner"},
     "A ship built by people who've never seen the sea. Bosun Plum needs someone to take the wheel "
     "on the first run.",
     "Go south through Saltwake. At the end of the road find a little boat east of the daymark."},
    {1,
     {0, HALYARDS, "A sail in three pieces"},
     "Every town sent something. We've still got to join the sail and make dinner. I can do either "
     "job first.",
     "Try the ropes forward on the left. Each rope pulls two pieces. Line up all three pennants."},
    {1,
     {0, MESS_POT, "Something hot"},
     "Brim has potatoes and a sea chest full of good things. We'll have to eat before the tide "
     "turns.",
     "Take the stair opposite Plum. Pick two things for Brim's chowder at the stove. X stirs."},
    {1,
     {0, SHIP_WHEEL, "First watch"},
     "A full sail and a full pot. I can take the Long Table out as far as the lights on the spit.",
     "Take the wheel near the stern. Watch the tide. X gives you time to plan each turn."},
    {1,
     {0, SHIP_LOG, "North by soup"},
     "Dinner came up. North went sideways. Nobody could have come aboard or left. Whose hand was "
     "on the wheel?",
     "Read the log beside the wheel or press Y on this page. Follow a lead with A. Look over the "
     "bow and ask Plum."},
    {1,
     {0, SHIP_LOG, "Put two and two together"},
     "What pulls at iron? What did the lights do? What goes up when our dishes go down?",
     "In the casebook, compare the two views of the ship. Try the spoons with Nip's pin or Brim's "
     "bells with the lift."},
    {1,
     {0, SHIP_LOG, "What moved north?"},
     "We could put it to the crew now. There's still time to look into anything we missed.",
     "Open the casebook here with Y or go to the log by the wheel. X lets you name the cause."},
    {1,
     {0, LIFT_RAIL, "Make north move"},
     "Can the empty tray do it? Try changing just one thing. Then show Plum what happens if we "
     "change it back.",
     "At the lift in the galley, test the stone high, then low. Try a brick at the same height as "
     "the stone."},
    {1,
     {0, LIFT_RAIL, "A place for the compass"},
     "We've found out how to turn north. Now to stop it. Nip volunteers to give up his bucket at "
     "the bow.",
     "At the lift, choose between keeping the stone in the weight bag or keeping the needle beside "
     "the wheel."},
    {1,
     {0, SHIP_WHEEL, "Round the spit"},
     "The tall light slips past the short one. This time we really are turning. There's a cross "
     "tide under the cliffs.",
     "Steer past the spit. A stream to the right carries you one mark right. Turn left to make up "
     "for it."},
    {1,
     {0, SHIP_WHEEL, "On the home tide"},
     "No land ahead. Plum lets go of the rail. For a whole minute we can see nothing that anybody "
     "owns.",
     "Bring the ship home. Watch for the change of tide and the final pair of lights."},
    {0,
     {0, -1, "The first crossing"},
     "We went out of sight of home. We came back. There's a place for me at the long table and a "
     "brick in the lift.",
     "Have supper aboard or try the night watch. A clean run without waiting earns a star in the "
     "log."},
    {0,
     {0, -1, "The first crossing"},
     "We went out of sight of home. We came back. Nip reads north from the bow now. Two whistles "
     "mean right.",
     "Try the night watch or cook with Brim. Find the compass by Nip's old bucket."}};

const Chapter *voyageChapter(const Save *p) {
    unsigned k = p->passage;
    if (!k)
        return passage;
    if (!(k & RIGGED))
        return passage + 1;
    if (!(k & FED_CREW))
        return passage + 2;
    if (!(k & ADRIFT))
        return passage + 3;
    if (!(k & GUESSED_WEIGHT)) {
        if (bearingReady(p))
            return passage + 6;
        return passage + (__builtin_popcount((k / CASE_NOTE) & CASE_NOTES) >= 4 ? 5 : 4);
    }
    if (!(k & NEEDLE_TEST))
        return passage + 7;
    if (!(k & TRUE_NORTH))
        return passage + 8;
    if (!(k & ROUND_SPIT))
        return passage + 9;
    if (!(k & FIRST_VOYAGE))
        return passage + 10;
    return passage + (k & BOW_COMPASS ? 12 : 11);
}
const Task *voyageTask(const Save *p, int quest) {
    if (quest != Q_VOYAGE || !voyageOpen(p) || completed(p, quest))
        return NULL;
    const Task *task = &voyageChapter(p)->task;
    int area = sites[task->site].area;
    return p->area == area ? task : roadTo(p->area, area);
}
const char *voyageHint(const Save *p, int quest) {
    return quest == Q_VOYAGE && voyageOpen(p) ? voyageChapter(p)->hint : NULL;
}
const char *voyageAsk(Game *g, int site) {
    unsigned k = g->p.passage;
    if (!(k & FIRST_VOYAGE))
        return NULL;
    if (site == BOSUN_PLUM && !(k & PLUM_REMEMBERS)) {
        g->p.passage |= PLUM_REMEMBERS;
        g->save = 1;
        return k & BOW_COMPASS ? "Even at home, now, every time the kettle whistles twice I turn "
                                 "right. Nearly walked into the cupboard."
                               : "The house used to be a ship. The ship's got a kitchen. I keep "
                                 "going to sea in my slippers.";
    }
    if (site == BRIM && !(k & BRIM_REMEMBERS)) {
        g->p.passage |= BRIM_REMEMBERS;
        g->save = 1;
        return k & BOW_COMPASS ? "I asked Nip how I was to call them to dinner. Three whistles, he "
                                 "says. I've had to buy a very little kettle."
                               : "Found eight spoons under the stove with that stone. Only seven "
                                 "are mine. I'm putting a notice up.";
    }
    return NULL;
}

void embarkMode(Game *g, int mode) {
    ShipWatch *t = &g->helm;
    t->mode = mode;
    t->age = t->choice = t->error = t->until = 0;
    g->sound = UI;
}
static void embark(Game *g, int mode) {
    g->helm = (ShipWatch){0};
    g->page = SHIP_PAGE;
    g->notice = 0;
    embarkMode(g, mode);
}
static void land(Game *g, int area, float x, float z) {
    g->page = PLAY;
    enter(g, area, x, z);
    g->save = 1;
    g->sound = CHIME;
}
static int crossing(unsigned k) {
    return !(k & ADRIFT) ? 0 : !(k & ROUND_SPIT) ? 1 : !(k & FIRST_VOYAGE) ? 2 : 3;
}
const char *shipVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->passage;
    if (!voyageOpen(p))
        return NULL;
    bool evidence = (k & ADRIFT) != 0;
    switch (site) {
    case SALT_TENDER:
        embark(g, SEA_SIGN);
        break;
    case SHIP_STERN:
        embark(g, SEA_LEAVE);
        break;
    case SHIP_STAIR:
        land(g, GALLEY, -2.73f, -.72f);
        break;
    case GALLEY_STAIR:
        land(g, SHIP_DECK, -2.74f, -.72f);
        break;
    case BUILDERS:
        embark(g, SEA_MANIFEST);
        break;
    case HALYARDS:
        embark(g, SEA_HALYARDS);
        break;
    case MESS_POT:
        embark(g, SEA_STEW);
        break;
    case SHIP_WHEEL:
        if ((k & (RIGGED | FED_CREW)) != (RIGGED | FED_CREW))
            return voyageChapter(p)->hint;
        if (evidence && !(k & TRUE_NORTH))
            return "The anchor's down. Plum has put a dab of red wax on the wheel. Best find out "
                   "where north went first.";
        embark(g, SEA_HELM);
        g->helm.leg = crossing(k);
        break;
    case SHIP_LOG:
        if (!evidence)
            return "First watch. A blank page with one little footprint on it. Nip has signed us "
                   "in.";
        bearingFile(g, false);
        break;
    case BINNACLE:
        if (k & BOW_COMPASS)
            return "Four neat screw holes. A new plaque. IF LOST, ASK THE CRAB.";
        if (k & TRUE_NORTH)
            return "Up comes the tray. Down goes the tray. The needle stays exactly where it is.";
        if (evidence)
            return "The needle points out over the side. The two lights are ahead. A little black "
                   "shape bumps against the boards underfoot.";
        return "It points to the taller light, right over the shorter one. That's north. I can "
               "feel the little steady tap of the cook's knife through my boots.";
    case GALLEY_BRIM:
        if (!evidence)
            return "Potatoes first. Then two good things from the chest, but only one strong "
                   "flavor. Give it a stir. No harm in trying.";
        takeBearing(g, MEAL_LOG);
        break;
    case SHIP_PLUM:
        if (!evidence)
            return "Couldn't sleep last night. It was easy making the ship. Now I've got to trust "
                   "it. Will you take the first watch?";
        takeBearing(g, WAX_WHEEL);
        break;
    case FIRST_NIP:
        if (!evidence)
            return "Nip has a bucket marked FIRST MATE. Inside is a smaller bucket marked ALSO "
                   "FIRST MATE. Just in case.";
        takeBearing(g, STUCK_PIN);
        break;
    case STUCK_SPOONS:
        if (!evidence)
            return "Three iron spoons, one wooden. Brim has carved a tiny fork on the end of the "
                   "wooden one, specially for Nip.";
        takeBearing(g, SPOON_MARKS);
        break;
    case LEADING_LIGHTS:
        if (!evidence)
            return "A high light behind a low one. Plum calls them leading lights. While they're "
                   "one above the other we're heading straight out.";
        takeBearing(g, TWIN_BEACONS);
        break;
    case LIFT_RAIL:
        if (!evidence)
            return "A tray on one rope, a black stone in a sling on the other. Brim can lift a "
                   "whole cauldron with one finger.";
        if (!(k & GUESSED_WEIGHT) || !(k & (CASE_NOTE << SHAFT_RAIL)))
            takeBearing(g, SHAFT_RAIL);
        else if (k & TRUE_NORTH)
            return k & BOW_COMPASS
                       ? "The old stone still pulls up the pot. Far overhead and forward, a very "
                         "small officer is polishing a brass compass."
                       : "The brick has a name now. Somebody's written NORTH on it in flour.";
        else
            embark(g, k & NEEDLE_TEST ? SEA_CHANGE : SEA_LIFT);
        break;
    default:
        break;
    }
    return NULL;
}

static void leaveWatch(Game *g) {
    g->page = PLAY;
    g->sound = UI;
    g->helm = (ShipWatch){0};
}
static void signedOff(Game *g, unsigned bit) {
    unsigned *k = &g->p.passage;
    if (!(*k & bit)) {
        const unsigned ready = FED_CREW | RIGGED;
        bool waiting = (*k & ready) != ready;
        *k |= bit;
        if (waiting && (*k & ready) == ready)
            gainExperience(&g->p, 20);
        g->save = 1;
    }
    g->sound = CHIME;
}
static void turnChoice(Game *g, int d, int n) {
    if (!d)
        return;
    ShipWatch *t = &g->helm;
    t->choice = (t->choice + d + n) % n;
    g->sound = RUSTLE;
}
int turnRope(int state, int pull) {
    // Each line runs back down through the next block. Three heights,
    // with the spliced ends joined. The sum modulo three never changes.
    int a = state % 3, b = state / 3 % 3, c = state / 9;
    int v[3] = {a, b, c};
    if ((unsigned)pull >= 3)
        return state;
    int next = (pull + 1) % 3;
    v[pull] = (v[pull] + 1) % 3;
    v[next] = (v[next] + 2) % 3;
    return v[0] + 3 * v[1] + 9 * v[2];
}
int shipSupper(const Save *p) {
    return (p->passage / PIE_BOAT) & 3;
}
const char *menuAboard(int dish) {
    static const char *const names[] = {"Smoked haddock", "Apple and clove", "Garden pea"};
    return (unsigned)dish < COUNT(names) ? names[dish] : "";
}
static void stir(Game *g, unsigned h, int d) {
    ShipWatch *t = &g->helm;
    turnChoice(g, d, SEA_TASTES);
    if (h & A) {
        t->recipe ^= 1 << t->choice;
        t->until = 0;
        g->sound = TONE_LOW + t->choice % 4;
    } else if (h & X) {
        // Potato broth is already in. Pick a base and a seasoning.
        // Salt spoils the apples and cloves overpower the fish.
        int m = t->recipe;
        int dish = m == 9 ? 0 : m == 18 ? 1 : m == 12 || m == 20 ? 2 : -1;
        if (dish < 0) {
            t->error = m == 10 ? 2 : m == 17 ? 3 : 1;
            t->until = 170;
            g->sound = WEIGHT;
            return;
        }
        t->load = dish;
        Save *p = &g->p;
        t->first = !(p->passage & FED_CREW);
        unsigned old = p->passage;
        p->passage = (old & ~(PIE_BOAT | GREEN_BOAT)) | ((unsigned)dish * PIE_BOAT);
        if (p->hp < 100 || old != p->passage) {
            p->hp = 100;
            g->save = 1;
        }
        embarkMode(g, SEA_DISH);
        signedOff(g, FED_CREW);
    }
}
int needleAngle(const ShipWatch *t) {
    return t->brick ? 0 : t->height == 2 ? 88 : t->height == 1 ? 21 : 0;
}
static void experiment(Game *g, unsigned h, int d) {
    ShipWatch *t = &g->helm;
    // Compare the same two positions with a control weight. There is no
    // prescribed order and the soup never leaves the table.
    if (h & Y) {
        t->brick = !t->brick;
        g->sound = WEIGHT;
    } else if (d) {
        t->height = (t->height + d + 3) % 3;
        g->sound = TONE_LOW + t->height;
    } else if (h & A) {
        t->until = 82;
        if (t->height == 1 || (t->height == 0 && t->brick)) {
            t->error = 1;
            g->sound = RUSTLE;
            return;
        }
        int mark = t->brick ? 4 : t->height == 0 ? 1 : 2;
        t->error = t->trial & mark ? 2 : 0;
        t->trial |= mark;
        g->sound = CHIME;
        if (t->trial == 7) {
            signedOff(g, NEEDLE_TEST);
            embarkMode(g, SEA_TESTED);
            g->sound = TRUE_NOTE;
        }
    }
}
void passageInput(Game *g, Cmd c) {
    ShipWatch *t = &g->helm;
    unsigned h = c.hit;
    Save *p = &g->p;
    int d = !!(h & (RIGHT | UP)) - !!(h & (LEFT | DOWN));
    t->age = (t->age + 1) % 36000;
    if (t->until)
        --t->until;
    if (t->mode == SEA_RUN || t->mode == SEA_STOP || t->mode == SEA_HELM) {
        conningInput(g, c);
        return;
    }
    if (h & (B | SELECT)) {
        if (t->mode == SEA_SET)
            embarkMode(g, SEA_CHANGE);
        else
            leaveWatch(g);
        return;
    }
    switch (t->mode) {
    case SEA_SIGN:
        if (h & A) {
            if (!p->passage) {
                p->passage = CASE_BEGUN;
                leadQuest(g, Q_VOYAGE);
            }
            land(g, SHIP_DECK, 0, -11.25f);
        }
        break;
    case SEA_LEAVE:
        if (h & A)
            land(g, FIELD, 12.f, -703.f);
        break;
    case SEA_MANIFEST:
        turnChoice(g, d, 6);
        if ((h & X) && (p->passage & FIRST_VOYAGE)) {
            embarkMode(g, SEA_TABLE);
            t->load = shipSupper(p);
        } else if (h & A)
            turnChoice(g, 1, 6);
        break;
    case SEA_TABLE:
        if (h & A) {
            if (++t->choice == 2) {
                unsigned told = SAILOR_STORY << t->load;
                if (!(p->passage & told)) {
                    p->passage |= told;
                    g->save = 1;
                    g->sound = TRUE_NOTE;
                }
            } else if (t->choice >= 3)
                leaveWatch(g);
            else
                g->sound = RUSTLE;
        }
        break;
    case SEA_HALYARDS:
        if (p->passage & RIGGED) {
            if (h & A)
                leaveWatch(g);
            break;
        }
        turnChoice(g, d, 3);
        if (h & X) {
            t->sign = 0;
            g->sound = UI;
        } else if (h & A) {
            t->sign = turnRope(t->sign, t->choice);
            g->sound = TONE_LOW + t->choice;
            if (t->sign == 26) {
                embarkMode(g, SEA_READY);
                signedOff(g, RIGGED);
            }
        }
        break;
    case SEA_STEW:
        stir(g, h, d);
        break;
    case SEA_LIFT:
        experiment(g, h, d);
        break;
    case SEA_TESTED:
        if (h & A)
            embarkMode(g, SEA_CHANGE);
        break;
    case SEA_CHANGE:
        turnChoice(g, d, 2);
        if (h & A) {
            t->load = t->choice;
            embarkMode(g, SEA_SET);
        }
        break;
    case SEA_SET:
        if (h & A) {
            if (!(p->passage & TRUE_NORTH)) {
                if (t->load)
                    p->passage |= BOW_COMPASS;
                signedOff(g, TRUE_NORTH);
                embarkMode(g, SEA_NORTH);
                g->sound = TRUE_NOTE;
            } else
                leaveWatch(g);
        }
        break;
    case SEA_RESULT:
        if (h & A) {
            if (!t->leg)
                embarkMode(g, SEA_REPORT);
            else if (t->leg == 2)
                embarkMode(g, SEA_HOME);
            else
                leaveWatch(g);
        }
        break;
    case SEA_HOME:
    case SEA_NORTH:
    case SEA_REPORT:
    case SEA_DISH:
    case SEA_READY:
        if (h & A)
            leaveWatch(g);
        break;
    }
}
