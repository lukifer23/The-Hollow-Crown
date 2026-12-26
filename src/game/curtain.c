#include "game.h"

// The old village remains flooded whichever bell they chose. The
// theater was made to hold a pocket of air below the water line.
static const Chapter bill[] = {
    {1,
     {0, DIVER_JETTY, "Applause in the nets"},
     "Something under the boards is clapping. Rill has a glass hood and a coil of rope.",
     "Take the purple boat at the old landing. On the left bank at Osier, look for a brass dome."},
    {1,
     {0, SPOOL_STAND, "The basket maker's wire"},
     "My hood has no pull line. Teasel's people used to sell spring wire. The shop's still down "
     "there.",
     "Look left along the bank. Teasel sells wire or knows where to find it for free."},
    {1,
     {0, DIVER_JETTY, "Down to the old shop"},
     "There is a spool in the old basket shop. It's under the water at Osier. The hood has air all "
     "day.",
     "Dive. Follow the basket to the left of the red chimney. Sink with R to four metres. Take it "
     "with A."},
    {1,
     {0, DIVER_JETTY, "A line through the green"},
     "I need a line through the current. The eyelets on Rill's hood point in different directions.",
     "At the dome, thread the eyelets from the wide end. Then dive under the arch on the far "
     "side."},
    {1,
     {0, DIVER_JETTY, "An arch with teeth"},
     "A mouth in the wall. There's air inside. And something very large just went past.",
     "Dive down to eight metres. Swim on past the tall chimney. Get under the arch and press A."},
    {1,
     {0, HOUSE_SIGN, "Tonight only"},
     "The room under the lake is full of air. There's a notice on an easel, just inside.",
     "By the door, on the left. From Osier, use X at the brass hood to pull straight down."},
    {1,
     {0, FOOTLIGHTS, "The first catch"},
     "Rattlefin's chains are fouled. That noise is the actors' stair trying to open. Three catches "
     "hold it shut.",
     "Choose at the red rail. Fight the fish or take the little shutter board in the left wing."},
    {1,
     {0, FOOTLIGHTS, "The down stroke"},
     "One catch is open. The water's pushing back. The second chain is under the boards.",
     "Watch the counterweight on the second shutter. In a fight, get a pillar between you and the "
     "snout."},
    {1,
     {0, FOOTLIGHTS, "The singer's last breath"},
     "The last catch is above the door. Every time the singer breathes in we slide towards the "
     "pit.",
     "The shutters turn in two pairs. Or interrupt the last breath twice. You can switch after a "
     "miss."},
    {1,
     {0, FINAL_SEAT, "The last seat"},
     "They could have put another row in here but there's just one chair. It faces the exit.",
     "Walk upstage between the pillars. Look at the name on the seat."},
    {1,
     {0, DIVER_JETTY, "One penny"},
     "The actors' stair is free. Rill has the other end of the line. Take the last ticket back.",
     "Take the line by the entrance. Give Rill the ticket at the hood on the lake shore."},
    {0,
     {0, -1, "A seat facing the door"},
     "At Osier the first seat is for the first one in. The last is for the person who waits to "
     "count them out.",
     "Visit the rail for another performance. There is a loose page under the water to the "
     "right."}};
bool curtainOpen(const Save *p) {
    return osierOpen(p, OSIER_STEPS);
}
bool validCurtain(const Save *p) {
    unsigned k = p->curtain;
    if (p->area == DROWNED_STAGE && !(k & SAW_STAGE))
        return false;
    if (!k)
        return true;
    if (!(p->lake & SAW_OSIER) || !(k & TOOK_HOOD) || (k & ~THEATER_MASK))
        return false;
    if ((k & HAS_SPOOL) == HAS_SPOOL || ((k & PAID_SPOOL) && !(k & SAW_COUNTER)) ||
        ((k & LIFELINE) && !(k & HAS_SPOOL)) || ((k & SAW_STAGE) && !(k & LIFELINE)) ||
        ((k & SAW_SIGN) && !(k & SAW_STAGE)))
        return false;
    unsigned lifted = (k & LAMPS_UP) / LAMP_UP;
    if ((lifted & (lifted + 1)) || (((k & CUT_CHAINS) / CUT_CHAIN) & ~lifted) ||
        (lifted && !(k & SAW_SIGN)) || ((k & SINGER_BADGE) && !(k & (CUT_CHAIN << 2))) ||
        ((k & SHUNT_BITS) && (!(k & SAW_SIGN) || lifted == 7)))
        return false;
    return (!(k & LAST_SEAT) || lifted == 7) &&
           (!(k & (TOOK_SEAT | GAVE_SHOW)) || (k & LAST_SEAT)) &&
           (!(k & (RILL_THANKS | RUE_THANKS | REED_THANKS)) || (k & GAVE_SHOW));
}
const Chapter *curtainChapter(const Save *p) {
    unsigned k = p->curtain;
    int i = k & GAVE_SHOW     ? 11
            : k & LAST_SEAT   ? 10
            : k & SAW_SIGN    ? 6 + houseRound(k)
            : k & SAW_STAGE   ? 5
            : k & LIFELINE    ? 4
            : k & HAS_SPOOL   ? 3
            : k & SAW_COUNTER ? 2
            : k & TOOK_HOOD   ? 1
                              : 0;
    return &bill[i];
}
const Task *curtainTask(const Save *p, int q) {
    if (q != Q_CURTAIN || !curtainOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &curtainChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *curtainHint(const Save *p, int q) {
    return q == Q_CURTAIN && curtainOpen(p) ? curtainChapter(p)->hint : NULL;
}
const char *curtainAsk(Game *g, int site) {
    Save *p = &g->p;
    if (p->area != OSIER_TOWN || !(p->curtain & GAVE_SHOW))
        return NULL;
    unsigned bit = site == RILL_BUILDER ? RILL_THANKS
                   : site == TEASEL     ? REED_THANKS
                   : site == LITTLE_RUE ? RUE_THANKS
                                        : 0;
    if (!bit || (p->curtain & bit))
        return NULL;
    p->curtain |= bit;
    g->save = 1;
    if (site == TEASEL)
        return p->curtain & PAID_SPOOL
                   ? "Somebody paid for a length of spring wire and I bought us a whole row of "
                     "lights. Listen. Each one goes ting when a boat goes by."
                   : "You found it in the basket shop? My gran used to make stars out of the short "
                     "ends. Look. You have to start with six fingers.";
    if (site == LITTLE_RUE)
        return p->curtain & TOOK_SEAT ? "Did you count me twice? Only I went round the back and "
                                        "came in again, in case you didn't have enough people."
                                      : "I've got someone for the last seat. Trumpet stands by the "
                                        "door of the Boat House and waits till everybody's out.";
    return p->curtain & CUT_CHAINS
               ? "There's a nick in the chain where you hit it. Look what gets through there. Fish "
                 "fry! A whole river of little shining eyes."
               : "Those shutters! When you got them all going the water ran right through my boat. "
                 "Left three little fish on the cushion.";
}
bool curtainSite(const Save *p, int site) {
    return site >= DIVER_JETTY && site <= FINAL_SEAT && (p->lake & SAW_OSIER) &&
           (site <= SPOOL_STAND || (p->curtain & SAW_STAGE));
}
void theaterPage(Game *g, int mode) {
    g->page = GREEN_PAGE;
    g->notice = 0;
    g->green.mode = mode;
    g->green.row = g->green.age = g->green.message = g->green.turn = 0;
    g->sound = RUSTLE;
}
static void leave(Game *g) {
    g->page = PLAY;
    g->green = (GreenWater){0};
    g->fin = (Singer){0};
    g->sound = UI;
}
void toFootlights(Game *g) {
    leave(g);
    bool first = !(g->p.curtain & SAW_STAGE);
    g->p.curtain |= SAW_STAGE;
    enter(g, DROWNED_STAGE, 0, -9.44f);
    g->save = 1;
    if (first)
        theaterPage(g, STAGE_LANDING);
}
void houseRelease(Game *g, bool bout) {
    unsigned k = g->p.curtain;
    int round = houseRound(k);
    if (round >= HOUSE_CATCHES)
        return;
    g->p.curtain = (k & ~SHUNT_BITS) | (LAMP_UP << round);
    if (bout)
        g->p.curtain |= CUT_CHAIN << round;
    gainExperience(&g->p, 25);
    theaterPage(g, STAGE_WIN);
    g->save = 1;
    g->sound = BELL_DROP;
}
const char *curtainVisit(Game *g, int i) {
    Save *p = &g->p;
    if (!curtainSite(p, i) || sites[i].area != p->area)
        return NULL;
    unsigned k = p->curtain;
    if (!(k & TOOK_HOOD)) {
        p->curtain = TOOK_HOOD;
        leadQuest(g, Q_CURTAIN);
        g->save = 1;
    }
    switch (i) {
    case DIVER_JETTY:
        theaterPage(g, (k & LAST_SEAT) && !(k & GAVE_SHOW) ? STAGE_RILL : HOOD_PAGE);
        break;
    case SPOOL_STAND:
        if (!(k & SAW_COUNTER)) {
            p->curtain |= SAW_COUNTER;
            g->save = 1;
        }
        theaterPage(g, SPOOL_PAGE);
        break;
    case STAGE_OUT:
        leave(g);
        enter(g, OSIER_TOWN, -4.943f, -12.593f);
        g->face = p->yaw = 0;
        g->save = 1;
        g->sound = CHIME;
        break;
    case HOUSE_SIGN:
        if (!(k & SAW_SIGN)) {
            p->curtain |= SAW_SIGN;
            g->save = 1;
        }
        theaterPage(g, STAGE_BILL);
        break;
    case FOOTLIGHTS:
    case PROMPT_BOX:
        if (!(k & SAW_SIGN))
            return "Red rail. The brass fish opens its mouth. A puff of cold air blows out every "
                   "lamp but the one by the notice at the door.";
        if ((k & LAMPS_UP) == LAMPS_UP)
            return "No more clapping. There are three little catches on the stair. None of them is "
                   "bigger than your thumb.";
        theaterPage(g, i == PROMPT_BOX ? STAGE_PIPES : STAGE_RULES);
        break;
    case TICKET_RAIL:
        if (!(k & LAST_SEAT))
            return k & PROMPT_CARD
                       ? "Your wet scrap fits the torn page. 'On the last shutter, wheels 1 "
                         "and 3 turn the next one BACK.' There's room below for a name."
                       : "There's a page missing from the prompt book. The corner's caught in a "
                         "bit of fishing line. Try the roofs out to the right.";
        if (!(k & GAVE_SHOW))
            return "One ticket left. Underneath it, in pencil, a note from Rill. 'Bring this up "
                   "to the jetty. Rue's been practising all morning.'";
        theaterPage(g, STAGE_ENCORE);
        break;
    case FINAL_SEAT:
        if ((k & LAMPS_UP) != LAMPS_UP)
            return "The chain goes right through the back of the chair. There's a name on the "
                   "other side of it, just out of sight.";
        theaterPage(g, k & LAST_SEAT ? STAGE_BOW : STAGE_CHAIR);
        break;
    }
    return NULL;
}

int lacingTurn(int n) {
    static const int face[] = {LEFT, RIGHT, RIGHT, LEFT};
    return n < COUNT(face) ? face[n] : A;
}
static void stopForAir(Game *g) {
    g->green.previous = g->green.mode;
    // Hold the entire underwater pose, including heading and progress.
    // B on the confirmation returns to exactly the same place.
    g->green.mode = SURFACE_LINE;
    g->sound = UI;
}
void curtainInput(Game *g, Cmd c) {
    GreenWater *d = &g->green;
    Save *p = &g->p;
    unsigned h = c.hit;
    int move = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    d->time = (d->time + 1) % 360000;
    if (d->age < 36000)
        ++d->age;
    if (d->mode == SURFACE_LINE) {
        if (h & B)
            d->mode = d->previous;
        else if (h & A)
            leave(g);
        return;
    }
    if (d->mode == STAGE_FIGHT) {
        if (h & (SELECT | START)) {
            theaterPage(g, STAGE_STOP);
            return;
        }
        finTick(g, c);
        return;
    }
    if (h & B) {
        if (d->mode == BELOW_WATER)
            stopForAir(g);
        else if (d->mode == DIVER_FOUND || d->mode == STAGE_STOP)
            theaterPage(g, d->mode == DIVER_FOUND ? BELOW_WATER : STAGE_FIGHT);
        else if (d->mode == SPOOL_CONFIRM)
            theaterPage(g, SPOOL_PAGE);
        else if (d->mode == THREAD_LINE)
            theaterPage(g, HOOD_PAGE);
        else
            leave(g);
        return;
    }
    if (d->mode == BELOW_WATER) {
        greenSwim(g, c);
        return;
    }
    if (!h)
        return;
    if (d->mode == STAGE_PIPES) {
        stagePipes(g, h);
        return;
    }
    switch (d->mode) {
    case HOOD_PAGE:
        if (h & A) {
            if ((p->curtain & HAS_SPOOL) && !(p->curtain & LIFELINE))
                theaterPage(g, THREAD_LINE);
            else
                diveIn(g);
        } else if (h & X) {
            if (p->curtain & SAW_STAGE)
                toFootlights(g);
            else if (!(p->curtain & HAS_SPOOL)) {
                leave(g);
                followSpot(g, SPOOL_STAND);
            }
        } else if (h & Y)
            d->message ^= 1;
        break;
    case SPOOL_PAGE:
        if (h & A) {
            leave(g);
            followSpot(g, DIVER_JETTY);
        } else if ((h & X) && !(p->curtain & HAS_SPOOL))
            theaterPage(g, SPOOL_CONFIRM);
        break;
    case SPOOL_CONFIRM:
        if (!(h & A) || p->curtain & HAS_SPOOL)
            break;
        if (p->gold < SPOOL_PRICE) {
            d->message = 1;
            g->sound = WEIGHT;
        } else {
            p->gold -= SPOOL_PRICE;
            p->curtain |= PAID_SPOOL;
            g->save = 1;
            theaterPage(g, SPOOL_RECEIPT);
            g->sound = CHIME;
        }
        break;
    case SPOOL_RECEIPT:
        if (h & A) {
            leave(g);
            followSpot(g, DIVER_JETTY);
        }
        break;
    case THREAD_LINE:
        if (h & X)
            d->turn = d->message = 0;
        else if (h & Y)
            d->message = 1;
        else if (h & (A | LEFT | RIGHT)) {
            int wanted = lacingTurn(d->turn);
            if ((h & (A | LEFT | RIGHT)) != (unsigned)wanted) {
                d->message = 2;
                g->sound = WEIGHT;
            } else if (wanted == A) {
                p->curtain |= LIFELINE;
                g->save = 1;
                theaterPage(g, HOOD_PAGE);
                g->sound = TRUE_NOTE;
            } else {
                ++d->turn;
                d->age = d->message = 0;
                g->sound = CHIME;
            }
        }
        break;
    case DIVER_FOUND:
        if (h & A) {
            int mark = d->chosen;
            theaterPage(g, BELOW_WATER);
            if (mark != DOWN_THEATER)
                d->chosen = DOWN_THEATER;
        } else if (h & X)
            leave(g);
        break;
    case STAGE_RULES:
        if (move) {
            d->row ^= 1;
            g->sound = RUSTLE;
        } else if (h & A) {
            if (d->row)
                finBegin(g);
            else {
                leave(g);
                followSpot(g, PROMPT_BOX);
            }
        } else if (h & Y)
            d->message ^= 1;
        break;
    case STAGE_STOP:
        if (h & A)
            theaterPage(g, STAGE_FIGHT);
        else if (h & X)
            leave(g);
        break;
    case STAGE_REST:
        if (h & A)
            finBegin(g);
        else if (h & X) {
            leave(g);
            followSpot(g, PROMPT_BOX);
        }
        break;
    case STAGE_CHAIR:
        if (move) {
            d->row ^= 1;
            g->sound = RUSTLE;
        } else if ((h & A) && !(p->curtain & LAST_SEAT)) {
            p->curtain |= LAST_SEAT | (d->row ? TOOK_SEAT : 0);
            g->save = 1;
            theaterPage(g, STAGE_BOW);
            g->sound = TRUE_NOTE;
        }
        break;
    case STAGE_RILL:
        if ((h & A) && !(p->curtain & GAVE_SHOW)) {
            callReward(g, &p->curtain, GAVE_SHOW, 25, 80);
            train(g, EXPLORING, 4);
            theaterPage(g, STAGE_ENCORE);
            g->sound = TRUE_NOTE;
        }
        break;
    case STAGE_ENCORE:
        if (h & A) {
            if (d->row == 2)
                leave(g);
            else {
                ++d->row;
                d->age = 0;
                g->sound = CHIME;
            }
        }
        break;
    default:
        if (h & A)
            leave(g);
    }
}
