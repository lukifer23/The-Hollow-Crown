#include "game.h"

// The clocks are for people who work opposite shifts. Neither clock
// reads the player's own time or asks them to wait for nightfall.
bool sandOpen(const Save *p) {
    return (p->tallrain & FERRY_HOME) != 0;
}
bool validSands(const Save *p) {
    unsigned k = p->sundrift;
    if (!k)
        return p->area != SUNDRIFT && p->area != UNDERGLASS;
    if (!sandOpen(p) || !(k & FOUND_SANDS) || (k & ~(unsigned)SANDS_BITS))
        return false;
    if (!(k & MET_TAVI) && k != FOUND_SANDS)
        return false;
    if ((k & UNDER_SAND) && (k & TWIN_SHADE) != TWIN_SHADE)
        return false;
    if (!(k & UNDER_SAND) &&
        (p->area == UNDERGLASS || (k & ~(unsigned)(FOUND_SANDS | MET_TAVI | TWIN_SHADE))))
        return false;
    if ((k & (LATCH_FOUR | SPARE_TOOTH)) == SPARE_TOOTH)
        return false;
    if ((k & GARDEN_FLOW) == GARDEN_FLOW || ((k & GARDEN_FLOW) && !(k & SPARE_TOOTH)))
        return false;
    if (!(k & GARDEN_FLOW) && (k & (TAVI_SAT | GARDEN_SHOOT | GARDEN_STORY | GARDEN_PLUM)))
        return false;
    if ((k & LENS_FOUND) && !(k & LATCH_TWO))
        return false;
    if ((k & LENS_SET) && !(k & LENS_FOUND))
        return false;
    if ((k & LENS_FITTED) && !(k & LENS_SET))
        return false;
    if ((k & SHORT_POUR) && !(k & LATCH_FOUR))
        return false;
    if ((k & GARDEN_SHOOT) && !handLearned(p->school, GREEN_HAND))
        return false;
    if ((k & GARDEN_PLUM) && !(k & GARDEN_STORY))
        return false;
    unsigned level = (k & WATER_LINES) / CUP_LEVEL;
    if (level >= 24)
        return false;
    // Both glasses can be partly full only after a Frost stop.
    return !(level % 4) || level % 4 == 3 || !(level / 4) || level / 4 == 5 ||
           handLearned(p->school, ICE_HAND);
}

static const Chapter hours[] = {
    {1,
     {0, SAND_CHART, "A loose tooth"},
     "A tooth from a clock arrived in an envelope. Both clocks in Sundrift keep perfect time. Tavi "
     "wants me to help put that right.",
     "When the ferry is home, try the left chart at the bow of the Long Table. The tender is south "
     "of Saltwake."},
    {1,
     {0, TAVI, "Clock mender"},
     "Two minute hands, each as long as a boat. I can see them turning all the way from the jetty.",
     "Follow the sand to the striped awning on the right. Tavi has an oven glove on each hand."},
    {1,
     {0, DIAL_FIVE, "The clock on the left"},
     "One shift winds the clocks, the other looks after the lamps underground. Once a day the "
     "hands ought to meet.",
     "At Five, turn the short hand to the star first. Up or Down changes hands. Then turn the long "
     "one."},
    {1,
     {0, DIAL_THREE, "The clock on the right"},
     "At Three the short hand carries the long one two steps at a time. Both shadows have to fall "
     "on the star.",
     "On the right, turn the short hand until the gap between hands closes. Turn both together "
     "with the long one."},
    {1,
     {0, SHADE_WELL, "Two shadows"},
     "Where the hands met the sand went dark. There's a flight of steps in the well.",
     "Go past the clocks to the round well on the far side of the dunes. You can always come back "
     "up."},
    {1,
     {0, WATER_HANDLES, "Four cups"},
     "A clock measures water as well as time. Four cups in the tall glass will raise the great "
     "wheel. Look for the two small catches too.",
     "Fill Five and pour into Three. Empty Three and pour again. Fill Five. Pour once more. Turn "
     "the catch with X."},
    {1,
     {0, LONG_MINUTE, "A wheel with a gap"},
     "A wheel has come up in the lamplight. Someone put their name on the inside.",
     "Go up the slope past the glasses. Look inside the wheel at the far end. Both gardens can "
     "take the water."},
    {1,
     {0, LONG_MINUTE, "Where shall we meet?"},
     "The missing minute watered a patch of flowers. For that one minute both shifts were off. I "
     "can send it up to the market or down to the lamps.",
     "Look inside the wheel again. Pick a garden and confirm. Everyone can come to either one."},
    {0,
     {0, -1, "The garden in the market"},
     "We put the minute back. The first flowers opened under the market awning. Everybody stood "
     "about with their hands in their pockets. It took practice.",
     "Sit in the garden by the landing. Try one cup for the stair or two for the workshop. Take "
     "the story to Plum."},
    {0,
     {0, -1, "The garden under glass"},
     "We put the minute back. The lamp keepers got down on their knees to see the first flowers. "
     "The people from the market came down the stairs in their aprons.",
     "Sit by the bed below the well. Try one cup for the stair or two for the workshop. Take the "
     "story to Plum."}};
const Chapter *sandChapter(const Save *p) {
    unsigned k = p->sundrift;
    if (!(k & FOUND_SANDS))
        return hours;
    if (!(k & MET_TAVI))
        return hours + 1;
    if (!(k & WEST_SHADE))
        return hours + 2;
    if (!(k & EAST_SHADE))
        return hours + 3;
    if (!(k & UNDER_SAND))
        return hours + 4;
    if (!(k & LATCH_FOUR))
        return hours + 5;
    if (!(k & SPARE_TOOTH))
        return hours + 6;
    if (!(k & GARDEN_FLOW))
        return hours + 7;
    return hours + ((k & SUN_GARDEN) ? 8 : 9);
}
const Task *sandTask(const Save *p, int quest) {
    if (quest != Q_SUNDRIFT || !sandOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &sandChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *sandHint(const Save *p, int quest) {
    if (quest != Q_SUNDRIFT || !sandOpen(p))
        return NULL;
    const Chapter *story = sandChapter(p);
    if ((p->tallrain & FAST_KNOT) && (story == hours + 2 || story == hours + 3))
        return "The mooring knot holds the other hand still. Turn each to the star. Up or Down "
               "changes hands.";
    if ((p->tallrain & SLIP_KNOT) && (story == hours + 2 || story == hours + 3))
        return story == hours + 2 ? "The slip knot pulls the other way. Try three right on the "
                                    "short hand, then one left on the long one."
                                  : "The slip knot winds backwards. Try four left on the short "
                                    "hand, then two left on the long one.";
    return story->hint;
}

static void setSand(Game *g, unsigned bit, int xp) {
    if (g->p.sundrift & bit)
        return;
    g->p.sundrift |= bit;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
}
const char *sandAsk(Game *g, int site) {
    unsigned k = g->p.sundrift;
    if (!(k & GARDEN_FLOW))
        return NULL;
    if (site == TAVI && !(k & TAVI_SAT)) {
        setSand(g, TAVI_SAT, 0);
        return k & SUN_GARDEN ? "Dad came up in his lamp hat. He lit it before he sat down. He "
                                "said you should be able to see a flower from underneath."
                              : "I took the kettle down. Dad took the kettle up. We met on the "
                                "stairs. Both of us said, 'Don't get up. I'll do it.'";
    }
    if ((site == SHIP_PLUM || site == BOSUN_PLUM) && (k & GARDEN_STORY) && !(k & GARDEN_PLUM)) {
        setSand(g, GARDEN_PLUM, 0);
        return "A minute nobody has to steer? I think I can arrange it. Look. I've drawn a little "
               "flower at the end of every watch.";
    }
    return NULL;
}
static void page(Game *g, int m) {
    g->sand.mode = m;
    g->sand.age = g->sand.note = 0;
    g->sound = UI;
}
static void openSand(Game *g, int m) {
    g->page = SAND_PAGE;
    g->notice = 0;
    g->sand = (Sandbook){0};
    page(g, m);
}
void readSands(Game *g, bool book) {
    openSand(g, SAND_READ);
    g->sand.book = book;
}
static void closeSand(Game *g) {
    g->page = g->sand.book ? BOOK : PLAY;
    g->sand = (Sandbook){0};
    g->sound = UI;
}
static void walkTo(Game *g, int area, float x, float z) {
    closeSand(g);
    enter(g, area, x, z);
    g->sound = RUSTLE;
    g->save = 1;
}
static void dialStart(Game *g, int station) {
    openSand(g, SAND_DIAL);
    Sandbook *s = &g->sand;
    s->station = station;
    s->hand[0] = station ? 8 : 2;
    s->hand[1] = station ? 4 : 7;
    s->pick = 1;
    if (g->p.sundrift & (WEST_SHADE << station))
        s->hand[0] = s->hand[1] = shadeMark(station);
}
static void glassStart(Game *g) {
    openSand(g, SAND_POUR);
    Sandbook *s = &g->sand;
    unsigned level = (g->p.sundrift & WATER_LINES) / CUP_LEVEL;
    s->glass[0] = level / 4;
    s->glass[1] = level % 4;
    // A practice star has to start with both glasses empty.
    if (level)
        s->turns = 99;
    s->station = !(g->p.sundrift & LATCH_FOUR) ? 0 : !(g->p.sundrift & LATCH_TWO) ? 1 : 2;
}
const char *sandVisit(Game *g, int site) {
    unsigned k = g->p.sundrift;
    if (!sandOpen(&g->p))
        return NULL;
    switch (site) {
    case SAND_CHART:
        openSand(g, SAND_SAIL);
        break;
    case SAND_PIER:
        openSand(g, SAND_DEPART);
        break;
    case TAVI:
        if (!(k & MET_TAVI))
            openSand(g, SAND_INTRO);
        else if (k & LENS_FOUND)
            openSand(g, SAND_FIT);
        else
            readSands(g, false);
        break;
    case DIAL_FIVE:
    case DIAL_THREE:
        if (!(k & MET_TAVI))
            return "Two hands. One has a thumbprint in jam on it. There's a trail of little orange "
                   "prints back to the striped awning.";
        dialStart(g, site == DIAL_THREE);
        break;
    case SHADE_WELL:
        if ((k & TWIN_SHADE) != TWIN_SHADE)
            return "Two narrow slits in the stone cover. One points to each clock. Someone has "
                   "scratched a star at the end of each.";
        openSand(g, SAND_BELOW);
        break;
    case WELL_LADDER:
        openSand(g, SAND_RISE);
        break;
    case WATER_HANDLES:
        glassStart(g);
        break;
    case LAMP_STAIR:
    case AWNING_STAIR:
        if (!(k & LATCH_ONE))
            return site == LAMP_STAIR
                       ? "An iron stair on a chain. To let it down, catch one cup in the short "
                         "glass. Use the handles at the foot of the slope."
                       : "A hatch with a small stair painted on it. The handle must be underneath.";
        openSand(g, SAND_STAIR);
        break;
    case TOOTH_BENCH:
        if (!(k & LATCH_TWO))
            return "A drawer of lenses. The catch says TWO IN FIVE. Try the handles at the foot of "
                   "the slope.";
        openSand(g, SAND_LENS);
        break;
    case LONG_MINUTE:
        if (!(k & LATCH_FOUR))
            return "A slot big enough to put your hand through. Far below it something is ticking. "
                   "Raise the wheel with four cups in the tall glass.";
        if (k & GARDEN_FLOW)
            return k & SUN_GARDEN
                       ? "The tooth is hollow. A little silver stream runs up the stair towards "
                         "the market."
                       : "In the gap between two ticks I can hear water running towards the lamps.";
        openSand(g, k & SPARE_TOOTH ? SAND_CHOOSE : SAND_MINUTE);
        break;
    case LAMP_BED:
    case MARKET_BED:
        if (!(k & GARDEN_FLOW))
            return "A row of little clay nameplates in a bed of dry sand. Some names have a sun "
                   "beside them. Others a lamp.";
        if (!(k & (site == MARKET_BED ? SUN_GARDEN : LAMP_GARDEN)))
            return site == MARKET_BED
                       ? "Gone below for a minute. Come to the flowers under the well."
                       : "Back in a minute. We've all gone up to the market.";
        openSand(g, SAND_BED);
        break;
    }
    return NULL;
}
static void dialInput(Game *g, unsigned h) {
    Sandbook *s = &g->sand;
    unsigned bit = WEST_SHADE << s->station;
    if (g->p.sundrift & bit) {
        if (h & A)
            closeSand(g);
        return;
    }
    if (h & A) {
        if (s->hand[0] == shadeMark(s->station) && s->hand[1] == s->hand[0]) {
            setSand(g, bit, 15);
            s->note = CLOCK_READY;
            g->sound = TRUE_NOTE;
        } else {
            s->note = MISALIGNED;
            g->sound = WOOD_LOW;
        }
        return;
    }
    if (h & Y) {
        s->clue = !s->clue;
        g->sound = UI;
        return;
    }
    if ((h & R) && handLearned(g->p.school, BRIGHT_HAND)) {
        s->step = s->step ? 0 : 240;
        g->sound = CHIME;
        return;
    }
    if (h & X) {
        dialStart(g, s->station);
        return;
    }
    if (h & (UP | DOWN)) {
        s->pick ^= 1;
        g->sound = UI;
    } else if (h & (LEFT | RIGHT)) {
        shadeTurn(s->hand, s->station, s->pick, h & LEFT ? -1 : 1, g->p.tallrain);
        g->sound = s->pick ? WOOD_HIGH : WOOD_LOW;
    } else
        return;
    s->note = SAND_CLEAR;
}
static void waterMark(Game *g) {
    const Sandbook *s = &g->sand;
    unsigned mark = (unsigned)(s->glass[0] * 4 + s->glass[1]) * CUP_LEVEL;
    if ((g->p.sundrift & WATER_LINES) != mark) {
        g->p.sundrift = (g->p.sundrift & ~(unsigned)WATER_LINES) | mark;
        g->save = 1;
    }
}
static void pourInput(Game *g, unsigned h) {
    Sandbook *s = &g->sand;
    if (!h)
        return;
    s->note = SAND_CLEAR;
    if (h & X) {
        unsigned locks = waterLatch(s->glass);
        if (!locks) {
            s->note = WRONG_LEVEL;
            g->sound = WOOD_LOW;
            return;
        }
        waterMark(g);
        if (locks & LATCH_FOUR) {
            setSand(g, LATCH_FOUR, 20);
            if (s->turns == 6)
                setSand(g, SHORT_POUR, 0);
        }
        if (locks & LATCH_TWO)
            setSand(g, LATCH_TWO, 0);
        if (locks & LATCH_ONE)
            setSand(g, LATCH_ONE, 0);
        s->note = WATER_SET;
        g->sound = TRUE_NOTE;
        s->clue = false;
        return;
    }
    if (h & Y) {
        s->clue = !s->clue;
        g->sound = UI;
        return;
    }
    if (h & L) {
        s->station = (s->station + 1) % 3;
        g->sound = UI;
        return;
    }
    if ((h & R) && handLearned(g->p.school, ICE_HAND)) {
        s->cooled = !s->cooled;
        g->sound = s->cooled ? FROST_SOUND : UI;
        return;
    }
    if (h & (LEFT | RIGHT)) {
        s->pick ^= 1;
        g->sound = UI;
        return;
    }
    if (!(h & (UP | DOWN | A)))
        return;
    int move = h & A ? POUR_ACROSS : h & UP ? TAKE_WATER : TIP_WATER;
    s->from[0] = s->glass[0];
    s->from[1] = s->glass[1];
    if (!glassMove(s->glass, s->pick, move, s->cooled)) {
        s->note = EMPTY_GLASS;
        s->step = 0;
        g->sound = WOOD_LOW;
        return;
    }
    s->flow = s->pick * GLASS_MOVES + move;
    s->step = 20;
    if (s->cooled && move == POUR_ACROSS)
        s->turns = 99;
    if (s->turns < 99)
        ++s->turns;
    if (!s->glass[0] && !s->glass[1])
        s->turns = 0;
    g->sound = SPLASH;
}
void sandInput(Game *g, Cmd c) {
    Sandbook *s = &g->sand;
    unsigned k = g->p.sundrift, h = c.hit;
    if (s->age < 3600)
        ++s->age;
    if (s->step > 0)
        --s->step;
    if (!h)
        return;
    if (h & B) {
        if (s->mode == SAND_POUR)
            waterMark(g);
        if (s->mode == SAND_CHECK)
            page(g, SAND_CHOOSE);
        else if (s->mode == SAND_REST || s->mode == SAND_CUPS)
            page(g, SAND_BED);
        else
            closeSand(g);
        return;
    }
    switch (s->mode) {
    case SAND_SAIL:
        if (h & A) {
            if (!k) {
                setSand(g, FOUND_SANDS, 0);
                leadQuest(g, Q_SUNDRIFT);
            }
            walkTo(g, SUNDRIFT, 0, -31);
        }
        break;
    case SAND_DEPART:
        if (h & A)
            walkTo(g, SHIP_DECK, -2.4f, 8.28f);
        break;
    case SAND_INTRO:
        if (h & A)
            page(g, SAND_TELL);
        break;
    case SAND_TELL:
        if (h & A) {
            setSand(g, MET_TAVI, 0);
            readSands(g, false);
        }
        break;
    case SAND_READ:
        if ((h & X) && (k & LENS_SET))
            page(g, SAND_FIT);
        else if (h & A)
            closeSand(g);
        break;
    case SAND_DIAL:
        dialInput(g, h);
        break;
    case SAND_BELOW:
        if (h & A) {
            setSand(g, UNDER_SAND, 0);
            walkTo(g, UNDERGLASS, 0, -13.74f);
        }
        break;
    case SAND_RISE:
        if (h & A)
            walkTo(g, SUNDRIFT, 0, 23.87f);
        break;
    case SAND_STAIR:
        if (h & A) {
            if (g->p.area == UNDERGLASS)
                walkTo(g, SUNDRIFT, 12, -24.5f);
            else
                walkTo(g, UNDERGLASS, -11, .4f);
        }
        break;
    case SAND_POUR:
        pourInput(g, h);
        break;
    case SAND_LENS:
        if (h & A) {
            setSand(g, LENS_FOUND, 0);
            closeSand(g);
            g->sound = CHIME;
        }
        break;
    case SAND_FIT:
        if (h & A) {
            g->p.sundrift = (k | LENS_SET) ^ LENS_FITTED;
            g->save = 1;
            closeSand(g);
            g->sound = CHIME;
        }
        break;
    case SAND_MINUTE:
        if (h & A) {
            setSand(g, SPARE_TOOTH, 0);
            page(g, SAND_CHOOSE);
        }
        break;
    case SAND_CHOOSE:
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            s->pick ^= 1;
            g->sound = UI;
        } else if (h & A)
            page(g, SAND_CHECK);
        break;
    case SAND_CHECK:
        if ((h & A) && !(k & GARDEN_FLOW)) {
            setSand(g, s->pick ? LAMP_GARDEN : SUN_GARDEN, 70);
            page(g, SAND_WOKEN);
            g->sound = TRUE_NOTE;
        }
        break;
    case SAND_WOKEN:
        if (h & A)
            closeSand(g);
        break;
    case SAND_REST:
        if (h & A) {
            page(g, SAND_CUPS);
            g->sound = WOOD_HIGH;
        }
        break;
    case SAND_CUPS:
        if (h & A)
            page(g, SAND_BED);
        break;
    case SAND_BED:
        if (h & X)
            page(g, SAND_REST);
        else if (h & A) {
            setSand(g, GARDEN_STORY, 0);
            s->note = IN_POCKET;
            g->sound = RUSTLE;
        } else if ((h & R) && !(k & GARDEN_SHOOT) && handLearned(g->p.school, GREEN_HAND)) {
            setSand(g, GARDEN_SHOOT, 0);
            s->note = SPROUTED;
            g->sound = RUSTLE;
        }
        break;
    }
}
