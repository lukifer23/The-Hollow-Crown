#include "fieldmagic.h"

// The old bell, the village and the theater can each be left alone.
// Tuck has to have shown us Glow. Joss can teach Frost on this journey.
static const Chapter millPages[] = {
    {1,
     {0, SEED_DOOR, "An urgent seed packet"},
     "Somebody has posted me a handful of wet earth. A little river is coming out of it.",
     "On the shore at Osier, take the green arch east of the purple boat."},
    {1,
     {0, CRESS, "Two thousand trees"},
     "The roofs are steaming up. A woman in a gardening apron is tying knots in the stream.",
     "Look to the left of the nursery door. Ask Cress what's going on."},
    {1,
     {0, PRACTICE_BED, "Bend toward the light"},
     "Three schools built this wheel. Cress knows Growing. She has given me a very small cloud.",
     "Try the bed behind Cress. Or start with Joss at Bellbough or Tuck in Hushwater."},
    {1,
     {0, JOSS, "The ferryman"},
     "To mend the millrace I need a cold hand. Joss at Bellbough makes boats that sail on ice.",
     "Find the ferryman by the little rain tub at Bellbough."},
    {1,
     {0, FROST_TUB, "A tub of rain"},
     "Joss says all I have to do to make ice is ask the water to hold still.",
     "Try the tub beside Joss. Learn Frost there first."},
    {1,
     {0, FROST_RILL, "Paper boats on ice"},
     "Joss has cut a channel from the rain tub. We can freeze the cross current under one boat.",
     "At Bellbough look just east of the rain tub. Try ice and open water. Up undoes a move."},
    {1,
     {0, TUCK_GLASS, "Polish both sides"},
     "Tuck knows how to send light round corners. It has something to do with the washing up.",
     "In Hushwater, past the Listening Mine. Turn the mirrors on the small rack south of Tuck."},
    {1,
     {0, SLUICE_TABLE, "See the first catch"},
     "Light gets round the bend. I can find the catch by its shadow or spar with Whorl to free it.",
     "At the nursery in Osier. Take the table on the left or stand beside Whorl on the right."},
    {1,
     {0, SLUICE_TABLE, "Against the flow"},
     "The second catch is red hot. A piece of ice on the race, or Frost on the turn in a duel.",
     "Send ice through the reeds at the table. Or spar and cool the red part as Whorl rushes."},
    {1,
     {0, SLUICE_TABLE, "The broken tooth"},
     "A tooth has snapped off the wheel. We can grow a new one, at the table or on Whorl's back.",
     "Feed a root through both drops of water. Or halt the spring with Growing in a duel."},
    {1,
     {0, WILLOW_BANK, "Two thousand holes"},
     "The millrace runs true. Now Cress wants me to put my hands into the mud.",
     "Follow the stream past the wheel. Stand close. Hold L1 and click either stick for Growing."},
    {1,
     {0, CRESS, "The first one up"},
     "One little white root. Then two. There's a ripple going across the bank. Come and see, "
     "Cress.",
     "Tell Cress by the practice bed. She was counting on one tree in particular."},
    {0,
     {0, -1, "A school of willows"},
     "Two thousand cuttings from the last willow. Next time the bank gives way they will be "
     "holding hands.",
     "Choose a different lesson at the bench. Take ice to Emberfall or Glow and Growing to "
     "Windmere."}};
bool schoolOpen(const Save *p) {
    return curtainOpen(p) && (p->deep & KNOWS_GLOW);
}
bool validSchool(const Save *p) {
    unsigned k = p->school;
    if (p->area == NURSERY && !(k & ENTERED_GLASS))
        return false;
    if (!k)
        return true;
    if (!schoolOpen(p) || !(p->lake & SAW_OSIER) || !(k & ENTERED_GLASS) || (k & ~SCHOOL_MASK))
        return false;
    if (!(k & MET_CRESS))
        return k == ENTERED_GLASS;
    if ((k & TUB_LESSON) && !knowsFrost(p))
        return false;
    if (((k >> 3) & SCHOOL_LESSONS) & ~k)
        return false;
    if ((k & CUFF_INLAY) && (!(k & HAS_CUFF) || !handLearned(k, cuffHand(k))))
        return false;
    if ((k & HAS_CUFF) && !(k & SCHOOL_LESSONS))
        return false;
    unsigned open = (k & OPEN_RUNS) / OPEN_RUN;
    if ((open & (open + 1)) || ((k & SHELL_WINS) / SHELL_WIN & ~open) ||
        (open && (k & SCHOOL_LESSONS) != SCHOOL_LESSONS))
        return false;
    if ((k & WILLOW_ROOTS) && open != 7)
        return false;
    if ((k & WATER_RIGHT) && !(k & WILLOW_ROOTS))
        return false;
    if ((k & (WON_WHIRL | JOSS_AFTER | TUCK_AFTER | TEASEL_AFTER)) && !(k & WATER_RIGHT))
        return false;
    if ((k & VALVE_GLASS) && !(k & TUB_LESSON))
        return false;
    if ((k & SAW_FOOTING) && !(k & PAN_LESSON))
        return false;
    if ((k & FOUND_PIP) && !(k & BED_LESSON))
        return false;
    return !(k & APPLE_TREE) || (k & (FOUND_PIP | PAN_LESSON)) == (FOUND_PIP | PAN_LESSON);
}
const Chapter *schoolChapter(const Save *p) {
    unsigned k = p->school;
    int i = k & WATER_RIGHT        ? 12
            : k & WILLOW_ROOTS     ? 11
            : !(k & ENTERED_GLASS) ? 0
            : !(k & MET_CRESS)     ? 1
            : !(k & BED_LESSON)    ? 2
            : !(k & TUB_LESSON)    ? (knowsFrost(p)           ? 5
                                      : (p->knock & MET_JOSS) ? 4
                                                              : 3)
            : !(k & PAN_LESSON)    ? 6
                                   : 7 + runsOpen(k);
    return millPages + i;
}
const Task *schoolTask(const Save *p, int q) {
    if (q != Q_SCHOOL || !schoolOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &schoolChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *schoolHint(const Save *p, int q) {
    return q == Q_SCHOOL && schoolOpen(p) ? schoolChapter(p)->hint : NULL;
}
const char *schoolAsk(Game *g, int site) {
    unsigned k = g->p.school;
    if (!(k & WATER_RIGHT))
        return NULL;
    unsigned bit = site == JOSS     ? JOSS_AFTER
                   : site == TUCK   ? TUCK_AFTER
                   : site == TEASEL ? TEASEL_AFTER
                                    : 0;
    if (!bit || (k & bit))
        return NULL;
    g->p.school |= bit;
    g->save = 1;
    if (site == JOSS)
        return "Cress sent a boat back. One willow leaf, folded the long way. It keeps trying to "
               "put down roots in the tub.";
    if (site == TUCK)
        return k & SAW_FOOTING ? "You saw the steps? Those are my footprints, all the way up the "
                                 "wall. I was trying to get a spoon back from the ceiling."
                               : "A little tree for me? I'll polish a pan for it every day. Think "
                                 "of the sun it'll get. Try Glow at the wall past my mirrors.";
    return "Two thousand willows. That's ten thousand baskets. I'll have to start teaching "
           "somebody. Do you think Rue would sit still?";
}
bool schoolSite(const Save *p, int site) {
    unsigned k = p->school;
    switch (site) {
    case SEED_DOOR:
        return (p->lake & SAW_OSIER) && schoolOpen(p);
    case NURSERY_OUT:
    case CRESS:
    case PRACTICE_BED:
    case BINDING_BENCH:
    case SLUICE_TABLE:
    case WHORL:
    case WILLOW_BANK:
        return k & ENTERED_GLASS;
    case FROST_RILL:
    case TUCK_GLASS:
        return k & MET_CRESS;
    case APPLE_PIP:
        return k & BED_LESSON;
    case STEAM_VALVE:
        return k & TUB_LESSON;
    case LAMP_STEPS:
        return k & PAN_LESSON;
    default:
        return false;
    }
}
void millPage(Game *g, int mode) {
    g->page = MILL_PAGE;
    g->mill.mode = mode;
    g->mill.age = g->mill.row = g->mill.message = g->mill.hint = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
void millClose(Game *g) {
    g->page = PLAY;
    g->mill = (Millrace){0};
    g->shell = (Whorl){0};
    g->sound = UI;
}
void spillway(Game *g, bool duel) {
    unsigned k = g->p.school;
    int n = runsOpen(k);
    if (n >= 3 || (k & SCHOOL_LESSONS) != SCHOOL_LESSONS)
        return;
    g->p.school |= OPEN_RUN << n;
    if (duel)
        g->p.school |= SHELL_WIN << n;
    int xp = g->p.xp;
    gainExperience(&g->p, 20);
    g->mill.earned = g->p.xp - xp;
    g->mill.awarded = true;
    millPage(g, MILL_MENDED);
    g->save = 1;
    g->sound = BELL_DROP;
}
static const char *outsideSchool(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->school;
    switch (site) {
    case STEAM_VALVE:
        if (k & VALVE_GLASS)
            return "Around the little pipe the smith has planted ice flowers. Every now and then "
                   "one of them sneezes.";
        if (!g->magic.vent && (k & PAN_LESSON))
            return "A mirror under the steam. Glow with L1 and Y. Freeze it with L1 and A. The "
                   "light will stay in the ice until you leave. Then reach in with A.";
        if (!g->magic.vent)
            return "Something's caught in the vent. Hold L1 and tap A here to cool the iron. Then "
                   "reach in with A.";
        if (!changeStock(p, SKY_GLASS, 1))
            return "Sky glass! Make room for one piece first. The iron will cool again.";
        bool lit = g->magic.vent == VENT_LIT;
        g->magic.vent = 0;
        p->school |= VALVE_GLASS;
        g->save = 1;
        g->sound = TRUE_NOTE;
        if (lit)
            return "A little sun, turning in the ice. Out comes one sky glass. The maker has "
                   "left a thumbprint on it. Just like mine.";
        return "One sky glass, still cold in the middle. Just right for Cress's binding bench. The "
               "steam goes up the right pipe now.";
    case LAMP_STEPS:
        if (k & SAW_FOOTING)
            return "The last print is very small. Someone has drawn a crown on it. In flour.";
        if (!g->magic.beacon && !g->fight.glow)
            return "Little steps up the wall. Hold L1 and tap Y to shine Glow on the stitches.";
        p->school |= SAW_FOOTING;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "Under the prints a message from Tuck shines through. 'A pip fallen east of the "
               "road in Windmere. Give it a little Glow before you grow it.'";
    case APPLE_PIP:
        if ((k & APPLE_TREE) && (p->watchfire & WINTER_FRAME)) {
            if (!(p->watchfire & APPLE_SHELTER)) {
                p->watchfire |= APPLE_SHELTER;
                g->save = 1;
                g->sound = RUSTLE;
                return "The iron branches open over the sapling. One leaf is the shape of "
                       "a small round hand. I can rest here whenever I like.";
            }
            if (p->hp < 100) {
                p->hp = 100;
                g->save = 1;
                g->sound = CHIME;
                return "The wind passes over my head. I feel well again.";
            }
            return "An apple shelter. A beetle has moved in. Beside the door, two little boots.";
        }
        if (k & APPLE_TREE)
            return "One leaf is just the shape of a small round hand. Under it there's room for "
                   "half a beetle.";
        if (!(k & FOUND_PIP)) {
            p->school |= FOUND_PIP;
            g->save = 1;
            g->sound = RUSTLE;
            return "I've gathered the last brown pip and tucked it under a stone. It needs light. "
                   "I could learn how at Tuck's mirrors in Hushwater.";
        }
        if (!(k & PAN_LESSON))
            return "It needs Tuck's trick with Glow. Look by the mirrors in Hushwater.";
        return "Hold L1 and tap Y here. While the beacon shines, hold L1 and click a stick to ask "
               "the pip to grow.";
    default:
        return NULL;
    }
}
const char *schoolVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!schoolSite(p, site) || sites[site].area != p->area)
        return NULL;
    unsigned k = p->school;
    g->mill = (Millrace){0};
    switch (site) {
    case SEED_DOOR:
        p->school |= ENTERED_GLASS;
        if (!k)
            leadQuest(g, Q_SCHOOL);
        enter(g, NURSERY, 0, -13.25f);
        g->save = 1;
        g->sound = CHIME;
        break;
    case NURSERY_OUT:
        enter(g, OSIER_TOWN, 6.04f, -13.46f);
        g->save = 1;
        g->sound = CHIME;
        break;
    case CRESS:
        if (!(k & MET_CRESS)) {
            p->school |= MET_CRESS;
            g->save = 1;
            return "That wheel ran on moonlight for three hundred years. Sun makes it go "
                   "backwards! See the little bed? Let me show you Growing.";
        }
        if ((k & WATER_RIGHT) && (p->watchfire & APPLE_SHELTER))
            return "I know that gate. Malka's mother used to tie her apron to it. Every spring "
                   "it set out across the valley, full of apple flowers.";
        if (k & WATER_RIGHT)
            return k & APPLE_TREE ? "Did you start an apple tree? You'll have to come and tell me "
                                    "if it has my nose. They sometimes do."
                                  : "Try what Tuck showed you on a windfall near the honeycomb in "
                                    "Windmere. Then let Growing do the rest.";
        if (k & WILLOW_ROOTS) {
            millPage(g, MILL_ANSWER);
            break;
        }
        if ((k & SCHOOL_LESSONS) == SCHOOL_LESSONS)
            return runsOpen(k) == 3
                       ? "Press a thumb into the bank. Hold L1 and click either stick. Listen very "
                         "carefully."
                       : "Whorl's my old teacher. He keeps the spare parts under his shell. You "
                         "can spar for them, or use the table and leave him to his nap.";
        return "Joss has ice at Bellbough, Tuck has light at Hushwater and I have a bed behind me. "
               "Any order. The bench will remember what you've learned.";
    case PRACTICE_BED:
    case FROST_RILL:
    case TUCK_GLASS:
        if (!(k & MET_CRESS))
            return "A seed bed. The lady by the door is beckoning.";
        if (site == FROST_RILL && !knowsFrost(p))
            return "First ask Joss by the rain tub. Try the tub to learn Frost.";
        g->mill.hand = site == PRACTICE_BED ? GREEN_HAND
                       : site == FROST_RILL ? ICE_HAND
                                            : BRIGHT_HAND;
        millPage(g, MILL_LESSON);
        break;
    case BINDING_BENCH:
        if (!(k & SCHOOL_LESSONS))
            return "Three holes in a piece of old leather. 'Try a lesson first,' says Cress. 'The "
                   "first one's by my elbow.'";
        g->mill.bench = true;
        millPage(g, MILL_BENCH);
        g->mill.row = cuffHand(k) + 1;
        break;
    case SLUICE_TABLE:
    case WHORL:
        if ((k & SCHOOL_LESSONS) != SCHOOL_LESSONS)
            return site == WHORL ? "The snail opens one enormous eye. 'I spar with graduates. And "
                                   "lettuce. Come back with three lessons or a lettuce.'"
                                 : "Three drawings on the table. A seedling, a boat and a mirror. "
                                   "One lesson for each.";
        if ((k & OPEN_RUNS) == OPEN_RUNS && !(k & WATER_RIGHT))
            return "The water runs the right way now. Hurry to the bank at the back of the "
                   "nursery.";
        g->mill.race = true;
        g->mill.practice = k & WATER_RIGHT ? 1 : 0;
        g->mill.hand = raceHand(g->mill.practice ? 0 : runsOpen(k));
        millPage(g, site == WHORL ? MILL_ROUND : MILL_RETURN);
        break;
    case WILLOW_BANK:
        if (k & WILLOW_ROOTS)
            return "There are so many little trees. No matter where I start counting I always get "
                   "one more.";
        if ((k & OPEN_RUNS) != OPEN_RUNS)
            return "Nothing can grow here while the wheel is sucking up the water. Cress is by the "
                   "door.";
        return "Hold L1 and click either stick here. The bank is ready for Growing.";
    default:
        return outsideSchool(g, site);
    }
    return NULL;
}

static void chooseHand(Game *g, int hand) {
    g->mill.hand = hand;
    millPage(g, MILL_CHOICE);
    g->mill.row = !!(g->p.school & (LONG_FROST << hand));
}
// One reusable setting. Pay only for the first inlay and only on A.
// There is no way to take the glass back out of the guard.
static void bindCuff(Game *g) {
    int h = g->mill.hand;
    Save *p = &g->p;
    unsigned k = p->school;
    if (!g->mill.bench || p->area != NURSERY || h == cuffHand(k) || (h >= 0 && !handLearned(k, h)))
        return;
    if (!(k & HAS_CUFF) && !changeStock(p, SKY_GLASS, -1)) {
        g->mill.message = 1;
        g->sound = WOOD_LOW;
        return;
    }
    p->school = (k & ~CUFF_INLAY) | HAS_CUFF | ((h + 1) * CUFF_RUNE);
    millPage(g, MILL_APPLIED);
    g->save = 1;
    g->sound = TRUE_NOTE;
}
void millInput(Game *g, Cmd c) {
    Millrace *m = &g->mill;
    Save *p = &g->p;
    unsigned k = p->school, h = c.hit;
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (m->age < 36000)
        ++m->age;
    if (m->mode == MILL_DUEL) {
        if (h & START)
            millPage(g, MILL_HOLD);
        else
            whorlStep(g, c);
        return;
    }
    if (m->mode == MILL_HOLD) {
        if (h & (START | B | A))
            millPage(g, MILL_DUEL);
        else if (h & X)
            millClose(g);
        return;
    }
    if (m->mode == MILL_NOTES) {
        if (h & (B | SPRINT | SELECT | START)) {
            g->page = BOOK;
            g->sound = UI;
        } else if (d) {
            m->row = (m->row + d + HANDS) % HANDS;
            g->sound = RUSTLE;
        }
        return;
    }
    if (h & (B | START)) {
        if ((h & B) && m->bench &&
            (m->mode == MILL_BIND || m->mode == MILL_CHOICE || m->mode == MILL_APPLIED)) {
            millPage(g, MILL_BENCH);
            m->row = m->hand + 1;
        } else
            millClose(g);
        return;
    }
    if (!h)
        return;
    switch (m->mode) {
    case MILL_LESSON:
    case MILL_RETURN:
        if (h & A) {
            millPage(g, MILL_PUZZLE);
            millStart(m);
        } else if (m->practice && d) {
            m->practice = (m->practice - 1 + d + 3) % 3 + 1;
            m->hand = raceHand(m->practice - 1);
            g->sound = RUSTLE;
        } else if (!m->race && handLearned(k, m->hand) && (h & X))
            chooseHand(g, m->hand);
        break;
    case MILL_PUZZLE: {
        int old = m->step;
        millTry(m, h);
        g->sound = m->message       ? WOOD_LOW
                   : old != m->step ? (m->hand == ICE_HAND && (h & A) ? FROST_SOUND : RUSTLE)
                                    : UI;
        if (!m->done)
            break;
        if (m->race && !m->practice)
            spillway(g, false);
        else {
            if (!handLearned(k, m->hand)) {
                p->school |= TUB_LESSON << m->hand;
                int xp = p->xp;
                gainExperience(p, 15);
                m->earned = p->xp - xp;
                m->awarded = true;
                g->save = 1;
            }
            millPage(g, m->practice ? MILL_PRACTICE : MILL_LEARNED);
            g->sound = TRUE_NOTE;
        }
        break;
    }
    case MILL_LEARNED:
        if (h & A)
            millClose(g);
        else if (h & X)
            chooseHand(g, m->hand);
        break;
    case MILL_BENCH:
        if (d) {
            m->row = (m->row + d + 4) % 4;
            m->message = 0;
            g->sound = RUSTLE;
        } else if (h & (A | X)) {
            int hand = m->row - 1;
            if ((hand >= 0 && !handLearned(k, hand)) || ((h & X) && hand < 0)) {
                m->message = 1;
                g->sound = WOOD_LOW;
            } else if (h & X)
                chooseHand(g, hand);
            else if (hand == cuffHand(k)) {
                m->message = 2;
                g->sound = UI;
            } else {
                m->hand = hand;
                millPage(g, MILL_BIND);
            }
        }
        break;
    case MILL_CHOICE:
        if (d) {
            m->row ^= 1;
            g->sound = RUSTLE;
        } else if ((h & A) && handLearned(k, m->hand)) {
            unsigned bit = LONG_FROST << m->hand;
            p->school = m->row ? k | bit : k & ~bit;
            if (p->school != k)
                g->save = 1;
            millPage(g, MILL_APPLIED);
            m->message = 1;
            g->sound = CHIME;
        }
        break;
    case MILL_BIND:
        if (h & A)
            bindCuff(g);
        break;
    case MILL_MENDED:
    case MILL_PRACTICE:
    case MILL_APPLIED:
        if (h & A)
            millClose(g);
        break;
    case MILL_ROUND:
        if (h & A)
            whorlBegin(g);
        else if (h & X) {
            millClose(g);
            followSpot(g, SLUICE_TABLE);
        } else if (d && m->practice) {
            m->practice = (m->practice - 1 + d + 3) % 3 + 1;
            m->hand = raceHand(m->practice - 1);
            g->sound = RUSTLE;
        }
        break;
    case MILL_REST:
        if (h & A)
            whorlBegin(g);
        else if (h & X) {
            millClose(g);
            followSpot(g, SLUICE_TABLE);
        }
        break;
    case MILL_ANSWER:
        if (h & A) {
            if (!m->row) {
                m->row = 1;
                g->sound = RUSTLE;
            } else if (!(k & WATER_RIGHT)) {
                int xp = p->xp, coins = p->gold;
                callReward(g, &p->school, WATER_RIGHT, 30, 75);
                m->earned = p->xp - xp;
                m->coins = p->gold - coins;
                m->awarded = true;
                millPage(g, MILL_WELCOME);
                g->sound = TRUE_NOTE;
            }
        }
        break;
    case MILL_WELCOME:
        if (h & A)
            millClose(g);
        break;
    }
}
