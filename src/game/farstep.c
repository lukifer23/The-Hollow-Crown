#include "game.h"

// The coast opens after either launch. Nobody has to win the line game.
bool farstepOpen(const Save *p) {
    return (p->quay & BOAT_NAMED) != 0;
}

bool validFarstep(const Save *p) {
    unsigned k = p->farstep;
    if (!k)
        return p->area != FARSTEP;
    if ((k & ~(unsigned)STEP_BITS) || !(k & FOUND_FARSTEP) || !farstepOpen(p))
        return false;
    if ((k & (TREE_ACROSS | FIRST_LEDGE)) && (k & FORK_READY) != FORK_READY)
        return false;
    if ((k & NEXT_LEDGE) && !(k & FIRST_LEDGE))
        return false;
    if ((k & CALLED_ACROSS) && !(k & NEXT_LEDGE))
        return false;
    if ((k & TREE_ACROSS) == TREE_ACROSS || (k & STEP_CHART) == STEP_CHART)
        return false;
    if ((k & (STEP_CHART | CALLED_AGAIN | CUT_AGAIN)) && !(k & TREE_ACROSS))
        return false;
    if ((k & (HESTER_HOME | PINDA_LEAF)) && !(k & STEP_CHART))
        return false;
    if ((k & QUIET_WALK) && !(k & (CALLED_AGAIN | CALLED_ACROSS)))
        return false;
    return !(k & CLEAR_FORK) || (k & (STRAPS_CUT | CUT_AGAIN));
}

static const Chapter work[] = {
    {1,
     {0, STEP_HORN, "One tree behind"},
     "A whole forest walked past the end of the pier. Hester counted one fewer on the far side.",
     "Take the tender at Saltwake. Try the horn on the right near the stern of the Long Table."},
    {1,
     {0, HESTER, "At the signal tent"},
     "There is a noise like horses coming over a bridge. It has been going on for two days.",
     "Find Hester under a red cloth on the left above the landing."},
    {1,
     {0, LAST_TREE, "Under a handkerchief"},
     "Two keepers count off every tree across the fork. Who is left on this side?",
     "Look for little tracks to the right of the landing. Something there has a cold."},
    {1,
     {0, HEEL_ROCK, "Heel in the moss"},
     "The smallest tree needs a shorter step. I can make a map from the prints on the rim.",
     "Go round the left of the gap. Look for a print in the green rock."},
    {1,
     {0, SPLIT_BOUGH, "A split branch"},
     "At the back of the gap the trees turn. The bark has been rubbed right off.",
     "Go to the forked trunk behind the last stone, on the far rim."},
    {1,
     {0, NEST_WALK, "The traveling nest"},
     "A nest full of eggs has crossed this gap thirty times. How does it do that?",
     "Look on the right side of the gap for the three eggs."},
    {1,
     {0, FOREST_FORK, "Step into the fork"},
     "The map is ready. I can call the roots under the little tree or cut the keepers' straps.",
     "At the two posts by camp, choose the calls for an unhurried crossing or the fight for a "
     "challenge."},
    {1,
     {0, FOREST_FORK, "Next ledge"},
     "The little tree is resting on a ledge. The next time we try we can start together there.",
     "Back at the two posts by camp, try the calls again or face both keepers."},
    {1,
     {0, MERCY_STONE, "The last stone"},
     "The little one got through. One more thing. The next tree must find the way without us.",
     "Walk round to the low stone at the back of the gap. Leave a mark for the next crossing."},
    {0,
     {0, -1, "A line of small feet"},
     "Now each little tree can put its feet inside the prints of the one before. The wood walks "
     "slowly here.",
     "Go back to Hester and take your map to Pinda. Try either crossing again at the posts."},
    {0,
     {0, -1, "A note for home"},
     "There is a horn in the stone. When a little one calls, the big trees stop and wait.",
     "Go back to Hester and take your map to Pinda. Try either crossing again at the posts."},
};
const Chapter *farstepChapter(const Save *p) {
    unsigned k = p->farstep;
    if (!(k & FOUND_FARSTEP))
        return work;
    if (!(k & HESTER_MET))
        return work + 1;
    if (!(k & HEARD_SMALL))
        return work + 2;
    for (int i = 0; i < 3; i++)
        if (!(k & (HEEL_SKETCH << i)))
            return work + 3 + i;
    if (!(k & TREE_ACROSS))
        return work + 6 + !!(k & FIRST_LEDGE);
    if (!(k & STEP_CHART))
        return work + 8;
    return work + 9 + !!(k & HORN_TRAIL);
}
const Task *farstepTask(const Save *p, int quest) {
    if (quest != Q_FARSTEP || !farstepOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &farstepChapter(p)->task;
    return p->area == sites[t->site].area ? t : roadTo(p->area, sites[t->site].area);
}
const char *farstepHint(const Save *p, int quest) {
    return quest == Q_FARSTEP && farstepOpen(p) ? farstepChapter(p)->hint : NULL;
}
static void mark(Game *g, unsigned bit, int xp) {
    if (g->p.farstep & bit)
        return;
    g->p.farstep |= bit;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
}
void farstepPage(Game *g, int mode) {
    g->foot.mode = mode;
    g->foot.age = g->foot.notes = 0;
    g->notice = 0;
    g->page = FARSTEP_PAGE;
    g->sound = RUSTLE;
}
static void back(Game *g) {
    g->foot = (Footpath){0};
    g->hedge = (HedgeFight){0};
    g->page = PLAY;
    g->sound = UI;
}
static void gate(Game *g) {
    g->foot = (Footpath){.site = FOREST_FORK};
    g->hedge = (HedgeFight){0};
    farstepPage(g, STEP_GATE);
}
const char *farstepAsk(Game *g, int site) {
    unsigned k = g->p.farstep;
    if (!(k & STEP_CHART))
        return NULL;
    if (site == HESTER && !(k & HESTER_HOME)) {
        mark(g, HESTER_HOME, 0);
        return k & STRAPS_CUT ? "They handed me the straps this morning. No orders, no fighting. "
                                "The guard's got a wren in the crook of his arm."
                              : "You should hear the wood this morning. From one end of it to the "
                                "other, every tree is practicing little steps.";
    }
    if (site == PINDA && !(k & PINDA_LEAF)) {
        mark(g, PINDA_LEAF, 0);
        return k & HORN_TRAIL
                   ? "You have given me a map you can hear. I thought it was only our river that "
                     "could sing."
                   : "Mind if I borrow your little footprints? I used to draw the tiniest house "
                     "on every map, just to see who'd find it.";
    }
    return NULL;
}
const char *farstepVisit(Game *g, int site) {
    unsigned k = g->p.farstep;
    if (!farstepOpen(&g->p))
        return NULL;
    g->foot = (Footpath){.site = site};
    switch (site) {
    case STEP_HORN:
        farstepPage(g, STEP_OUT);
        break;
    case STEP_LAND:
        farstepPage(g, STEP_BACK);
        break;
    case HESTER:
        if (!(k & HESTER_MET)) {
            mark(g, HESTER_MET, 0);
            return "I counted forty trees at the water. Thirty-nine went by the last stone. The "
                   "guard says there are no more. Listen when he stops talking.";
        }
        if (k & STEP_CHART)
            return k & HEEL_TRAIL ? "Every set of prints is a different size. I thought it was a "
                                    "path. It's a family."
                                  : "Sometimes they blow the horn just to have everybody turn "
                                    "round and look at them.";
        if (k & TREE_ACROSS)
            return "You ought to see the last stone now. Even the little one's taller than it is.";
        if (!(k & HEARD_SMALL))
            return "If you hear a sneeze, stop. A sneeze in a wood goes on for ages. It's all the "
                   "pollen.";
        if ((k & FOREST_MAP) != FOREST_MAP)
            return "Take a rubbing at the heel, the fork and the nest. They've got the trick of "
                   "crossing. Their children were small once too.";
        return "Call them up a step at a time. Or cut the straps off the keepers. They have "
               "marched to the same order for three hundred years.";
    case LAST_TREE:
        if (k & TREE_ACROSS)
            return "The little tracks start again on the other side. There is a small, quite "
                   "disgusting handkerchief here.";
        mark(g, HEARD_SMALL, 0);
        return "Two roots in the shape of feet. They try to make a stride. They can't reach. A "
               "leaf pats your ankle. The little tree sneezes.";
    case HEEL_ROCK:
    case SPLIT_BOUGH:
    case NEST_WALK:
        mark(g, HEEL_SKETCH << (site - HEEL_ROCK), 10);
        farstepPage(g, STEP_TRACK);
        break;
    case PINE_CONE:
        mark(g, FOUND_NUT, 0);
        farstepPage(g, STEP_NUT);
        break;
    case FOREST_FORK:
        if ((k & FORK_READY) != FORK_READY)
            return farstepChapter(&g->p)->hint;
        gate(g);
        break;
    case MERCY_STONE:
        if (!(k & TREE_ACROSS))
            return "The last stone carries thirty-nine long scratches. There is room for one more.";
        farstepPage(g, k & STEP_CHART ? STEP_CODA : STEP_TRAIL);
        break;
    }
    return NULL;
}
void farstepWin(Game *g, bool battle) {
    bool again = (g->p.farstep & TREE_ACROSS) != 0;
    if (again)
        mark(g, battle ? CUT_AGAIN : CALLED_AGAIN, 0);
    else
        mark(g, battle ? STRAPS_CUT : CALLED_ACROSS, 80);
    if (battle && !g->hedge.wounds)
        mark(g, CLEAR_FORK, 0);
    if (!battle && !g->foot.marked)
        mark(g, QUIET_WALK, 0);
    g->foot.practice = again;
    g->foot.row = battle;
    farstepPage(g, STEP_WON);
    g->sound = TRUE_NOTE;
}

void farstepInput(Game *g, Cmd c) {
    Footpath *f = &g->foot;
    unsigned h = c.hit;
    if (f->age < 36000)
        f->age++;
    if (f->mode == STEP_BOUT) {
        hedgeInput(g, c);
        return;
    }
    if (f->mode == STEP_SONG) {
        guideRoots(g, h);
        return;
    }
    if ((f->mode == STEP_PAUSE || f->mode == STEP_RULES) && (h & Y) &&
        !(h & (A | B | SELECT | START))) {
        f->notes = (f->notes + 1) % 3;
        g->sound = UI;
        return;
    }
    switch (f->mode) {
    case STEP_HELP:
    case STEP_PAUSE:
        if (h & (B | SELECT))
            gate(g);
        else if (h & (A | START))
            farstepPage(g, f->mode == STEP_HELP ? STEP_SONG : STEP_BOUT);
        return;
    case STEP_LOST:
    case STEP_RULES:
        if (h & (B | SELECT))
            gate(g);
        else if (h & A)
            hedgeBegin(g);
        return;
    case STEP_ATLAS:
        if (h & (A | B | SELECT))
            gate(g);
        return;
    case STEP_GATE:
        if (h & (B | SELECT))
            back(g);
        else if (h & A)
            farstepWhistle(g);
        else if (h & X)
            farstepPage(g, STEP_RULES);
        else if (h & Y)
            farstepPage(g, STEP_ATLAS);
        return;
    case STEP_TRAIL:
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            f->row ^= 1;
            g->sound = UI;
        }
        break;
    case STEP_SIGN:
        if (h & B) {
            farstepPage(g, STEP_TRAIL);
            return;
        }
        break;
    }
    if (h & (B | SELECT)) {
        back(g);
        return;
    }
    if (!(h & A))
        return;
    switch (f->mode) {
    case STEP_OUT:
        if (!(g->p.farstep & FOUND_FARSTEP)) {
            mark(g, FOUND_FARSTEP, 0);
            leadQuest(g, Q_FARSTEP);
        }
        back(g);
        enter(g, FARSTEP, 0, -24);
        g->save = 1;
        break;
    case STEP_BACK:
        back(g);
        enter(g, SHIP_DECK, 3.2f, -9.7f);
        g->save = 1;
        break;
    case STEP_TRAIL:
        farstepPage(g, STEP_SIGN);
        break;
    case STEP_SIGN:
        if ((g->p.farstep & TREE_ACROSS) && !(g->p.farstep & STEP_CHART)) {
            mark(g, f->row ? HORN_TRAIL : HEEL_TRAIL, 45);
            farstepPage(g, STEP_CODA);
            g->sound = CHIME;
        }
        break;
    default:
        back(g);
        break;
    }
}
