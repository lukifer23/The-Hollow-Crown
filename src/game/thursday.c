#include "game.h"

_Static_assert(TIN_ECHO - TIN_SALT + 1 == THURSDAY_STOPS && THURSDAY_STOPS == 3,
               "One pull cord, game and float per town");

unsigned midwayStamp(int town) {
    return (unsigned)town < THURSDAY_STOPS ? (unsigned)SOCK_STAMP << town : 0;
}
unsigned midwayStar(int town) {
    return (unsigned)town < THURSDAY_STOPS ? (unsigned)SOCK_STAR << town : 0;
}
int midwayTown(const Save *p) {
    return (p->thursday / CART_TOWN) & 3;
}
int midwayFirst(const Save *p) {
    return (p->thursday / LEADING_FLOAT) & 3;
}
const char *midwayPlace(int town) {
    static const char *const places[] = {"Saltwake", "Brindlewick", "Bellbough"};
    return (unsigned)town < COUNT(places) ? places[town] : "";
}
static bool allHere(const Save *p) {
    return (p->thursday & ALL_STAMPS) == ALL_STAMPS;
}
bool thursdayOpen(const Save *p) {
    // Anyone who untangled the crab can go. If nobody's found him by
    // the time the lamps come on, Nettle puts up the notice herself.
    return (p->calls & KNOT_DONE) || p->lamps == LAMPS_KEPT;
}
bool validThursday(const Save *p) {
    unsigned k = p->thursday;
    if (!k)
        return true;
    if ((k & ~(unsigned)THURSDAY_BITS) || !(k & KNOT_TICKET) || !(p->calls & KNOT_DONE) ||
        midwayTown(p) >= THURSDAY_STOPS || midwayFirst(p) >= THURSDAY_STOPS)
        return false;
    if (!(k & SOCK_STAMP) && k != KNOT_TICKET)
        return false;
    for (int town = 0; town < THURSDAY_STOPS; ++town)
        if ((k & midwayStar(town)) && !(k & midwayStamp(town)))
            return false;
    if ((k & TWILL_CHEER) && (!(k & BOOT_STAMP) || !sawCall(p, TWILLS_ROPES)))
        return false;
    if ((k & JUNIPER_CHEER) && !(k & TEA_STAMP))
        return false;
    return k & FRONT_SEAT ? allHere(p) : !midwayFirst(p) && !(k & (NETTLE_CHEER | KNOT_WAVED));
}

static const Chapter street[] = {
    {1,
     {0, CALL_DOOR + TANGLE, "A knot that waves"},
     "Three ropes in Nettle's net. Something sticking out of them has just asked me what day it "
     "is.",
     "Go inside the Tangle in Saltwake. Pull the top rope first, then look for a little claw."},
    {1,
     {0, TIN_SALT, "A fair on a string"},
     "Nettle hung the nets out to dry. Somebody called it a carnival. Now she has to have one.",
     "Find the striped fish just south of the Tangle in Saltwake. Press A at the dangling cord."},
    {1,
     {0, TIN_SALT, "Catch the washing"},
     "Knot leads the parade. He's never seen it. We're making a new one to go past his chair.",
     "At the striped fish in Saltwake, catch three flying socks. X lets the wind wait for you."},
    {1,
     {0, TIN_BUN, "Tea on a tray"},
     "The fair's in Brindlewick. Juniper wants her goose to have tea on the move. Without spilling "
     "any.",
     "Look south of the inn. Try the tea tray. The farther a plate is from the middle, the more it "
     "tips."},
    {1,
     {0, TIN_ECHO, "The slip jig"},
     "Twill sent two boots for the parade. He oiled them very thoroughly. Both ends.",
     "Look by Bellbough's evening pot. Slide past all three bells and stop at the flag. X starts "
     "over."},
    {1,
     {0, TIN_SALT, "Send the fair on"},
     "One fish on the line. Shall we ask Brindlewick for tea, or Bellbough for dancing shoes?",
     "At the Saltwake cord press X. Pick a town that needs a stamp. I'll make my own way there."},
    {1,
     {0, TIN_BUN, "Send the fair on"},
     "A very steady goose. What else could we put in a parade?",
     "Press X at the fair south of the Brindlewick inn. Send it to Bellbough for the slip jig."},
    {1,
     {0, TIN_ECHO, "Send the fair on"},
     "Two boots dancing all by themselves. Now for something to keep them fed.",
     "Press X by the evening pot in Bellbough. Send the fair to Brindlewick to balance the tea."},
    {1,
     {0, TIN_SALT, "A very small seat"},
     "Three stamps. One crab on an upturned thimble. It's time to take the parade past him.",
     "Press Y at the Saltwake fair. Choose who goes first, then let them march. You can wave."},
    {1,
     {0, TIN_BUN, "Back to Saltwake"},
     "We've got the whole parade. We need a good place for Knot to sit.",
     "Press X south of Brindlewick's inn. Send the fair back to Saltwake, then meet it there."},
    {1,
     {0, TIN_ECHO, "Back to Saltwake"},
     "The parade's ready. Knot says there's a good seat by the sea.",
     "Press X near Bellbough's evening pot. Send the fair back to Saltwake, then meet it there."},
    {0,
     {0, -1, "A seat for Knot"},
     "Knot watched the whole thing. He's appointed himself the audience. The fair's in Saltwake "
     "now.",
     "There's a little parade at home. Return to Saltwake or call the fair from either of its "
     "other cords."},
    {0,
     {0, -1, "A seat for Knot"},
     "Knot watched the whole thing. He's appointed himself the audience. The fair's in Brindlewick "
     "now.",
     "Find it south of Brindlewick's inn. You can call it back from either of its other cords."},
    {0,
     {0, -1, "A seat for Knot"},
     "Knot watched the whole thing. He's appointed himself the audience. The fair's in Bellbough "
     "now.",
     "It's by the evening pot in Bellbough. You can call it back from either of its other cords."}};
const Chapter *thursdayChapter(const Save *p) {
    unsigned k = p->thursday;
    if (!(p->calls & KNOT_DONE))
        return street;
    if (!(k & KNOT_TICKET))
        return street + 1;
    int town = midwayTown(p);
    if (town >= THURSDAY_STOPS)
        return street;
    int step = k & FRONT_SEAT ? 3 : allHere(p) ? 2 : (k & midwayStamp(town)) ? 1 : 0;
    return street + 2 + step * THURSDAY_STOPS + town;
}
const Task *thursdayTask(const Save *p, int quest) {
    if (quest != Q_THURSDAY || !thursdayOpen(p) || completed(p, quest))
        return NULL;
    const Task *task = &thursdayChapter(p)->task;
    int area = sites[task->site].area;
    return p->area == area ? task : roadTo(p->area, area);
}
const char *thursdayHint(const Save *p, int quest) {
    return quest == Q_THURSDAY && thursdayOpen(p) ? thursdayChapter(p)->hint : NULL;
}
const char *thursdayAsk(Game *g, int site) {
    static const struct {
        int site;
        unsigned earned, said;
        const char *line;
    } cheers[] = {{NETTLE, FRONT_SEAT, NETTLE_CHEER,
                   "He sat so still, I thought he hadn't liked it. Then I found him in the button "
                   "tin showing the buttons how it went."},
                  {JUNIPER, TEA_STAMP, JUNIPER_CHEER,
                   "We've tried it with an actual goose. The tea went everywhere. It was very good "
                   "about paying for the tablecloth."},
                  {TWILL, BOOT_STAMP, TWILL_CHEER,
                   "The boots came home at six. I've given them the evening off. I can hear them "
                   "going round upstairs."}};
    for (int i = 0; i < COUNT(cheers); ++i)
        if (site == mateSite(&g->p, cheers[i].site) && (g->p.thursday & cheers[i].earned) &&
            !(g->p.thursday & cheers[i].said)) {
            g->p.thursday |= cheers[i].said;
            g->save = 1;
            if (site == NETTLE && !(g->p.thursday & KNOT_WAVED))
                return "I saved his seat for him. He keeps sitting in the button tin waiting for "
                       "the goose to come by again.";
            return cheers[i].line;
        }
    return NULL;
}

bool thursdaySite(const Save *p, int site) {
    return site >= TIN_SALT && site <= TIN_ECHO &&
           (site == TIN_SALT ? thursdayOpen(p) : (p->thursday & SOCK_STAMP) != 0);
}
static void change(Game *g, int mode, int town) {
    g->midway = (Thursday){.mode = mode, .town = town};
    g->sound = UI;
}
bool hasMusicBox(const Save *p) {
    return p->area == HOME && (p->flags & DEED) && (p->thursday & FRONT_SEAT);
}
void windParade(Game *g) {
    if (g->page == PANTRY && hasMusicBox(&g->p)) {
        g->page = THURSDAY;
        g->notice = 0;
        change(g, TIN_ORDER, midwayTown(&g->p));
        g->midway.choice = midwayFirst(&g->p);
    }
}
static void leave(Game *g) {
    // Keep the pantry's row and the direction of the next transfer.
    g->page = hasMusicBox(&g->p) ? PANTRY : PLAY;
    g->notice = 0;
    g->midway = (Thursday){0};
    g->sound = RUSTLE;
}
bool midwayCanMarch(const Save *p) {
    return allHere(p) && (midwayTown(p) == AT_TANGLE || (p->thursday & FRONT_SEAT));
}
const char *thursdayVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!thursdaySite(p, site) || p->area != sites[site].area)
        return NULL;
    if (!(p->calls & KNOT_DONE))
        return "A ticket pinned to a net. 'The leader of the parade's caught in my other net. "
               "Inside the Tangle. Bring fingers.   - Nettle'";
    int town = site - TIN_SALT;
    bool first = !p->thursday;
    if (first) {
        p->thursday |= KNOT_TICKET;
        leadQuest(g, Q_THURSDAY);
        g->save = 1;
    }
    g->page = THURSDAY;
    g->notice = 0;
    change(g, first ? TIN_TALK : town != midwayTown(p) ? TIN_CORD : TIN_MENU, town);
    return NULL;
}
static void sendCart(Game *g, int to, int mode) {
    Save *p = &g->p;
    if (to == midwayTown(p) || (unsigned)to >= THURSDAY_STOPS || !(p->thursday & SOCK_STAMP))
        return;
    p->thursday = (p->thursday & ~(3u * CART_TOWN)) | (unsigned)to * CART_TOWN;
    g->save = 1;
    change(g, mode, g->midway.town);
    g->sound = WHIRL;
}
void midwayWin(Game *g, bool star) {
    Thursday *t = &g->midway;
    unsigned *k = &g->p.thursday;
    unsigned stamp = midwayStamp(t->town), lace = midwayStar(t->town);
    bool first = !(*k & stamp);
    if (first || (star && !(*k & lace))) {
        *k |= stamp | (star ? lace : 0);
        g->save = 1;
    }
    change(g, TIN_STAMP, t->town);
    t->first = first;
    t->bright = star;
    g->sound = TRUE_NOTE;
}
static int nextTown(const Save *p) {
    int at = midwayTown(p);
    for (int i = 1; i < THURSDAY_STOPS; ++i) {
        int place = (at + i) % THURSDAY_STOPS;
        if (!(p->thursday & midwayStamp(place)))
            return place;
    }
    return at ? AT_TANGLE : AT_BAKERS;
}
static void curtainDown(Game *g) {
    Thursday *t = &g->midway;
    Save *p = &g->p;
    unsigned old = p->thursday;
    bool waved = t->wave;
    p->thursday = (old & ~(3u * LEADING_FLOAT)) | (unsigned)t->choice * LEADING_FLOAT | FRONT_SEAT;
    // The toy can wave its pincers but the real Knot cannot see it.
    if (waved && !hasMusicBox(p))
        p->thursday |= KNOT_WAVED;
    if (!(old & FRONT_SEAT))
        gainExperience(p, 65);
    if (p->thursday != old)
        g->save = 1;
    change(g, TIN_REPLY, t->town);
    t->choice = midwayFirst(p);
    t->first = !(old & FRONT_SEAT);
    t->wave = waved;
    g->sound = TRUE_NOTE;
}

void midwayInput(Game *g, Cmd c) {
    Thursday *t = &g->midway;
    unsigned h = c.hit;
    Save *p = &g->p;
    int town = t->town;
    if (g->page != THURSDAY)
        return;
    bool home = hasMusicBox(p);
    if (t->mode == TIN_BREAK) {
        if ((h & B) && home)
            leave(g);
        else if (h & B)
            change(g, TIN_MENU, town);
        else if (h & (START | A))
            t->mode = t->prev;
        return;
    }
    if (h & (START | SELECT)) {
        if (onActionFloor(g)) {
            t->prev = t->mode;
            t->mode = TIN_BREAK;
        } else
            leave(g);
        return;
    }
    if (h & B) {
        if (home || t->mode == TIN_MENU || t->mode == TIN_CORD || t->mode == TIN_GONE ||
            t->mode == TIN_TALK)
            leave(g);
        else
            change(g, TIN_MENU, town);
        return;
    }
    t->age = (t->age + 1) % 180000;
    if (t->until)
        --t->until;
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    switch (t->mode) {
    case TIN_CORD:
        if ((h & X) && (p->thursday & FRONT_SEAT))
            sendCart(g, town, TIN_MENU);
        else if (h & A)
            leave(g);
        break;
    case TIN_GONE:
        if (h & A)
            leave(g);
        break;
    case TIN_TALK:
    case TIN_STAMP:
    case TIN_REPLY:
        if (h & A) {
            change(g, home ? TIN_ORDER : TIN_MENU, town);
            if (home)
                t->choice = midwayFirst(p);
        }
        break;
    case TIN_MENU:
        if (h & A)
            change(g, TIN_RULES, town);
        else if ((h & X) && (p->thursday & SOCK_STAMP)) {
            change(g, TIN_ROADS, town);
            t->choice = nextTown(p);
        } else if ((h & Y) && midwayCanMarch(p)) {
            change(g, TIN_ORDER, town);
            t->choice = midwayFirst(p);
        }
        break;
    case TIN_ROADS:
    case TIN_ORDER:
        if (d) {
            do
                t->choice = (t->choice + THURSDAY_STOPS + d) % THURSDAY_STOPS;
            while (t->mode == TIN_ROADS && t->choice == town);
            g->sound = RUSTLE;
        } else if (h & A) {
            if (t->mode == TIN_ROADS)
                sendCart(g, t->choice, TIN_GONE);
            else if (midwayCanMarch(p)) {
                t->mode = TIN_MARCH;
                t->age = 0;
                g->sound = BELL;
            }
        }
        break;
    case TIN_MARCH:
        if (h & A) {
            t->wave = true;
            t->until = 60;
            g->sound = GOOSE_CALL;
        }
        if (t->age >= MARCH_LENGTH)
            curtainDown(g);
        break;
    default:
        sideshow(g, c);
        break;
    }
}
