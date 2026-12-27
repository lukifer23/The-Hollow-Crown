#include "game.h"

// The order here also belongs to the four calls, letters and buttons.
// Saltwake is the fifth destination. It never counts as a new visit.
static const int port[] = {TALLRAIN, SUNDRIFT, TRESTLE, FARSTEP, FIELD};
static const int host[] = {PINDA, TAVI, NETTY, HESTER};

int sleevePort(int area) {
    for (int i = 0; i < COUNT(port); i++)
        if (port[i] == area)
            return i;
    return -1;
}
bool sleeveOpen(const Save *p) {
    return (p->farstep & STEP_CHART) != 0;
}
bool validSleeve(const Save *p) {
    unsigned k = p->sleeve;
    if (!k)
        return true;
    if ((k & ~(unsigned)SLEEVE_BITS) || !sleeveOpen(p) || !(k & HELD_THE_END) ||
        !sawCall(p, TANGLE))
        return false;
    for (int i = 0; i < FRAMES_TO_SEW; i++) {
        if ((k & (HOME_SLEEVE << i)) && !(k & (HELD_THE_END << i)))
            return false;
        if ((k & (NEAT_HEM << i)) && !(k & (HOME_SLEEVE << i)))
            return false;
    }
    if ((k & TIN_HELP) && !(p->calls & KNOT_DONE))
        return false;
    if (!(k & NETTLE_SAILED))
        return !(k & (3 * FIRST_BUTTON | FOUR_BUTTONS | NETTLE_TOLD | BRIM_TOLD | FOUR_LETTERS)) &&
               k < SAILED_TOGETHER;
    unsigned visits = k / SAILED_TOGETHER;
    if (!(k & SHIP_SLEEVE) || !(visits & (1u << ((k / FIRST_BUTTON) & 3))))
        return false;
    if (((k & FOUR_BUTTONS) / PINDA_BUTTON) & ~visits)
        return false;
    return !(k & FOUR_LETTERS) || ((k & FOUR_BUTTONS) == FOUR_BUTTONS && (k & NETTLE_TOLD));
}

static const Chapter sewing[] = {
    {1,
     {0, THREAD_TIN, "The button tin"},
     "Four letters have come from across the sea. Each one asks for the person who holds the end "
     "of the rope.",
     "Go to the Tangle in Saltwake. Look on the coil of rope to the right as you enter."},
    {1,
     {0, THREAD_TIN, "The first sleeve"},
     "Only Nettle can read the tugs on the line. If we can tell one call from another, anyone can "
     "take her watch.",
     "At the button tin, match both ends of each thread. Try Up or Down. L shows a turn."},
    {1,
     {0, SALT_TENDER, "The shore end"},
     "The little sleeve fits. The one at the water has a brass pin in it. Bess might know a way to "
     "see the threads better.",
     "At the tender on the end of the long pier press A, then X. The middle crossing stays put."},
    {1,
     {0, THREAD_BELL, "The ship end"},
     "All four bells are ringing in Saltwake. Someone aboard the Long Table is ringing back.",
     "Take the tender. Down in the galley, look left of the stove. The two brass eyes turn "
     "together."},
    {1,
     {0, THREAD_BELL, "An empty hand"},
     "For the first time in her life Nettle can let go of the rope. All four invitations are still "
     "good.",
     "At the bell rope in the galley, choose a first crossing together. Any of the four will do."},
    {0,
     {0, -1, "Threads together"},
     "Nettle liked the far end of the rope. She left a sleeve at every landing so the next person "
     "to go could be anybody.",
     "Press X at the tender or a landing to sail together. Visit each host for a button. Take all "
     "four back to Nettle."}};
const Chapter *sleeveChapter(const Save *p) {
    unsigned k = p->sleeve;
    return sewing + (!(k & HELD_THE_END)    ? 0
                     : !(k & HOME_SLEEVE)   ? 1
                     : !(k & TIDE_SLEEVE)   ? 2
                     : !(k & SHIP_SLEEVE)   ? 3
                     : !(k & NETTLE_SAILED) ? 4
                                            : 5);
}
const Task *sleeveTask(const Save *p, int quest) {
    if (quest != Q_SLEEVE || !sleeveOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &sleeveChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *sleeveHint(const Save *p, int quest) {
    return quest == Q_SLEEVE && sleeveOpen(p) ? sleeveChapter(p)->hint : NULL;
}

static void sew(Game *g, unsigned bit, int xp) {
    if (g->p.sleeve & bit)
        return;
    g->p.sleeve |= bit;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
}
const char *sleeveAsk(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->sleeve;
    if (!k)
        return NULL;
    if (site == BESS && !(k & LOFT_LESSON)) {
        sew(g, LOFT_LESSON, 0);
        return p->thirdCup & BESS_DAY
                   ? "Kit made this from the glass we had left over. Clip it to a cord. Press R at "
                     "the frame and watch the spot of light run along it."
                   : "My dad taught me to read a tangle. Clip a little lamp to each thread. Press "
                     "R at the frame. See how the light travels?";
    }
    if (!(k & NETTLE_SAILED))
        return NULL;
    if (site == NETTLE && !(k & NETTLE_TOLD)) {
        static const char *const answer[] = {
            "Nobody told me the rain grew so tall. Pinda gave me an umbrella with a little orchard "
            "on top.",
            "One minute in the garden. I did the most extraordinary thing. I took my watch off.",
            "I went out for my breakfast and came back to the same door in a different hat. So did "
            "the door.",
            "To think I used to stand here waiting for a tree to come past. I should have waved."};
        sew(g, NETTLE_TOLD, 0);
        return answer[(k / FIRST_BUTTON) & 3];
    }
    if (site == NETTLE && (k & FOUR_BUTTONS) == FOUR_BUTTONS && !(k & FOUR_LETTERS)) {
        sew(g, FOUR_LETTERS, 25);
        return "Just enough to do up my coat. I've got four more invitations. They're all from "
               "here. People want to see the buttons.";
    }
    if ((site == GALLEY_BRIM || site == BRIM) && !(k & BRIM_TOLD)) {
        sew(g, BRIM_TOLD, 0);
        return p->tallrain & RETURN_CARGO
                   ? "Nettle sent me a whole crate of those oranges. There's an invitation carved "
                     "in the peel of each one. I shall have to go."
                   : "She's knitted me a cover for the new bell. I asked her how I was supposed to "
                     "hear it. It's for my day off, she said.";
    }
    int i = sleevePort(p->area);
    if (i < 0 || i >= PILOT_ENDS || site != host[i] || !(k & (SAILED_TOGETHER << i)) ||
        (k & (PINDA_BUTTON << i)))
        return NULL;
    sew(g, PINDA_BUTTON << i, 0);
    switch (i) {
    case 0:
        return p->tallrain & CAUGHT_ECHO
                   ? "Mum let Nettle ring every bell on the river. Here's a button with a rattle "
                     "in it. Tell her it goes on her cuff."
                   : "Nettle taught Mum a knot. Mum has been trying to get out of it since "
                     "breakfast. Here, a little bell for her sleeve.";
    case 1:
        return p->sundrift & SUN_GARDEN
                   ? "We sat so long under the stripes I missed my shift. Dad did it for me. A "
                     "little sun for her coat, for the minute he gave us."
                   : "Nettle put her hand over the lamp. A great fox ran across the garden wall. "
                     "Give her this glass button. It holds the light.";
    case 2:
        return p->quay & NAME_OARS ? "She's made mittens for all the oars. She knows their names, "
                                     "too. Take her the little blue button off my old post bag."
                                   : "She can say the whole name without drawing breath. I timed "
                                     "her. Here's a button from the paint shop. Check it's dry.";
    default:
        return p->farstep & STRAPS_CUT
                   ? "One guard brought her a button of horn. The other brought her a wren. Would "
                     "you mind just taking the button?"
                   : "I found them walking up the hill together. She was going at tree speed. A "
                     "nut for a button, from her walking companion.";
    }
}

bool sleeveGlow(const Save *p) {
    return (p->sleeve & LOFT_LESSON) || (p->deep & KNOWS_GLOW);
}
// Immutable choices only. A later practice run never changes the answer.
int sleevePattern(const Save *p, int frame) {
    if (frame == HOME_FRAME)
        return !!(p->tallrain & CAUGHT_ECHO);
    if (frame == TIDE_FRAME)
        return !!(p->sundrift & LAMP_GARDEN) + 2 * !!(p->passage & BOW_COMPASS);
    return !!(p->farstep & HORN_TRAIL) + 2 * !!(p->quay & NAME_OARS);
}
static void show(Game *g, int mode) {
    g->page = SLEEVE_PAGE;
    g->hem.mode = mode;
    g->hem.age = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
static void leave(Game *g) {
    g->page = PLAY;
    g->hem = (Crossing){0};
    g->sound = UI;
}
static void eyelets(Game *g, int frame) {
    threadSleeve(&g->hem.frame, frame, sleevePattern(&g->p, frame));
    show(g, HEM_RULE);
}
static void fares(Game *g) {
    int origin = sleevePort(g->p.area);
    g->hem = (Crossing){.origin = origin, .row = origin == 0};
    show(g, HEM_CHOOSE);
}
const char *sleeveVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->sleeve;
    if (!sleeveOpen(p))
        return NULL;
    g->hem = (Crossing){0};
    if (site == THREAD_TIN) {
        if (!k) {
            sew(g, HELD_THE_END, 0);
            leadQuest(g, Q_SLEEVE);
        }
        show(g, HEM_OFFER);
    } else if (!(k & TIDE_SLEEVE))
        return sleeveChapter(p)->hint;
    else if (!(k & SHIP_SLEEVE))
        eyelets(g, SHIP_FRAME);
    else
        fares(g);
    return NULL;
}

// Keep A on every original return trip. X only acts on a departure
// card. A chart in a book or an encounter on the same beach can't sail.
bool sleeveShortcut(Game *g, unsigned h) {
    if (!(h & X) || h & (A | B | START | SELECT | Y) || !(g->p.sleeve & HOME_SLEEVE))
        return false;
    bool shore = g->page == SHIP_PAGE && g->helm.mode == SEA_SIGN;
    if (shore && !(g->p.sleeve & TIDE_SLEEVE)) {
        g->hem = (Crossing){0};
        eyelets(g, TIDE_FRAME);
        return true;
    }
    if (!(g->p.sleeve & NETTLE_SAILED))
        return false;
    if (!shore && !(g->page == RAIN_PAGE && g->rain.mode == RAIN_BACK) &&
        !(g->page == SAND_PAGE && g->sand.mode == SAND_DEPART) &&
        !(g->page == QUAY_PAGE && g->quay.mode == QUAY_HOME) &&
        !(g->page == FARSTEP_PAGE && g->foot.mode == STEP_BACK))
        return false;
    fares(g);
    return true;
}

static void goTogether(Game *g) {
    Crossing *c = &g->hem;
    int to = c->row;
    bool together = (g->p.sleeve & NETTLE_SAILED) != 0;
    if (!(g->p.sleeve & SHIP_SLEEVE) || to < 0 || to == sleevePort(g->p.area) ||
        to >= PILOT_ENDS + together) {
        leave(g);
        return;
    }
    if (!together)
        sew(g, NETTLE_SAILED | (unsigned)to * FIRST_BUTTON, 55);
    bool first = to < PILOT_ENDS && !(g->p.sleeve & (SAILED_TOGETHER << to));
    if (first)
        sew(g, SAILED_TOGETHER << to, 0);
    static const float z[] = {-31, -31, -18, -24, -703};
    enter(g, port[to], to == PILOT_ENDS ? 12.f : 0.f, z[to]);
    if (first)
        show(g, HEM_LAND);
    else
        leave(g);
    g->sound = SPLASH;
    g->save = 1;
}
static void turn(Game *g, int col, int d) {
    Sleeve *s = &g->hem.frame;
    if (s->frame == TIDE_FRAME && col == 2) {
        s->miss = -1;
        g->sound = BELL;
        return;
    }
    turnEye(s, col, d);
    if (s->turns < 999)
        ++s->turns;
    s->miss = s->hint = 0;
    g->sound = UI;
}
static void lace(Game *g, unsigned h, int dx, int dy) {
    Sleeve *s = &g->hem.frame;
    if (h & A) {
        for (int row = 0; row < PILOT_ENDS; row++)
            if (s->goal[pullCord(s, row, s->count)] != row) {
                s->miss = row + 1;
                s->hint = 0;
                g->sound = BELL;
                return;
            }
        bool practice = (g->p.sleeve & (HOME_SLEEVE << s->frame)) != 0;
        sew(g, HOME_SLEEVE << s->frame, 25);
        if (!s->helped && s->turns == s->best)
            sew(g, NEAT_HEM << s->frame, 0);
        show(g, !practice && s->frame == SHIP_FRAME ? HEM_SAIL : HEM_SET);
        g->sound = TRUE_NOTE;
    } else if (h & X) {
        int frame = s->frame;
        threadSleeve(s, frame, sleevePattern(&g->p, frame));
        g->sound = RUSTLE;
    } else if (h & L || ((h & Y) && (g->p.calls & KNOT_DONE))) {
        int hint;
        sleeveMoves(s, &hint);
        s->hint = hint;
        s->miss = 0;
        s->helped = true;
        if (!hint) {
            s->miss = -2;
            g->sound = CHIME;
        } else if (h & L) {
            s->cursor = (hint < 0 ? -hint : hint) - 1;
            g->sound = CHIME;
        } else {
            s->cursor = (hint < 0 ? -hint : hint) - 1;
            turn(g, s->cursor, hint < 0 ? -1 : 1);
            s->miss = -3; // Leave a claw on the eye that Knot just turned.
            sew(g, TIN_HELP, 0);
            g->sound = CHIME;
        }
    } else if ((h & R) && sleeveGlow(&g->p)) {
        s->glow = !s->glow;
        g->hem.age = 0;
        g->sound = CHIME;
    } else if (dx) {
        s->cursor = (s->cursor + s->count + dx) % s->count;
        s->miss = s->hint = 0;
        g->sound = UI;
    } else if (dy)
        turn(g, s->cursor, dy);
}

void sleeveInput(Game *g, Cmd cmd) {
    Crossing *c = &g->hem;
    unsigned h = cmd.hit, k = g->p.sleeve;
    int dx = !!(h & RIGHT) - !!(h & LEFT);
    int dy = !!(h & DOWN) - !!(h & UP);
    int d = dx ? dx : dy;
    if (c->age < 36000)
        c->age++;
    if (c->mode == HEM_SAIL) {
        if (c->age == 28)
            g->sound = BELL;
        if (c->age == 67)
            g->sound = CHIME;
    }
    if (h & (B | SELECT | START)) {
        if (c->mode == HEM_LETTER)
            show(g, c->parent);
        else if (c->mode == HEM_KNOT)
            show(g, HEM_CHOOSE);
        else if (c->mode == HEM_TURN)
            show(g, HEM_RULE);
        else
            leave(g);
        return;
    }
    switch (c->mode) {
    case HEM_OFFER:
    case HEM_LOG:
        if (h & Y) {
            c->parent = c->mode;
            show(g, HEM_LETTER);
        } else if (c->mode == HEM_OFFER && h & A) {
            if (k & HOME_SLEEVE)
                show(g, HEM_LOG);
            else
                eyelets(g, HOME_FRAME);
        } else if (c->mode == HEM_LOG) {
            int n = (k & SHIP_SLEEVE) ? 3 : (k & TIDE_SLEEVE) ? 2 : 1;
            if (d) {
                c->row = (c->row + n + d) % n;
                g->sound = UI;
            } else if (h & A)
                eyelets(g, c->row);
        }
        break;
    case HEM_LETTER:
        if (d || (h & A)) {
            c->letter = (c->letter + PILOT_ENDS + (d ? d : 1)) % PILOT_ENDS;
            g->sound = RUSTLE;
        }
        break;
    case HEM_RULE:
        if (h & A)
            show(g, HEM_TURN);
        break;
    case HEM_TURN:
        lace(g, h, dx, dy);
        break;
    case HEM_SAIL:
        if (h & A)
            fares(g);
        break;
    case HEM_CHOOSE:
        if (h & A)
            show(g, HEM_KNOT);
        else if (d) {
            int n = PILOT_ENDS + !!(k & NETTLE_SAILED);
            do {
                c->row = (c->row + n + d) % n;
            } while (c->row == c->origin);
            g->sound = UI;
        }
        break;
    case HEM_KNOT:
        if (h & A)
            goTogether(g);
        break;
    default:
        if (h & A)
            leave(g);
        break;
    }
}
