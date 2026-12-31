#include "game.h"
#include "memories.h"
#include <stdio.h>
#include <stdlib.h>

// A lamp reaches its own post and every post one step along the path.
const NightRoad nightRoads[ROADS] = {
    {"The near road",
     7,
     2,
     0,
     {{0, 2}, {1, 2}, {2, 2}, {3, 1}, {4, 1}, {4, 0}, {1, 1}},
     {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {1, 6}},
     6},
    {"The ford road",
     9,
     3,
     1 << 8,
     {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {4, 2}, {1, 2}, {2, 2}, {3, 2}},
     {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {1, 6}, {6, 7}, {7, 8}},
     8},
    {"The long road",
     12,
     4,
     1 << 6 | 1 << 11,
     {{0, 2}, {1, 2}, {2, 2}, {3, 2}, {3, 3}, {4, 3}, {4, 2}, {3, 1}, {3, 0}, {4, 0}, {4, 1}, {1, 1}},
     {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {3, 7}, {7, 8}, {8, 9}, {9, 10}, {1, 11}, {7, 10}},
     12}};

int litPosts(const NightRoad *r, int lamps) {
    int lit = lamps;
    for (int i = 0; i < r->paths; i++) {
        int a = r->path[i][0], b = r->path[i][1];
        if (lamps & (1 << a))
            lit |= 1 << b;
        if (lamps & (1 << b))
            lit |= 1 << a;
    }
    return lit;
}
static int lampCount(int lamps) {
    int n = 0;
    for (; lamps; lamps &= lamps - 1)
        n++;
    return n;
}
bool roadReady(const NightRoad *r, int lamps) {
    return lampCount(lamps) <= r->lamps && litPosts(r, lamps) == (((1 << r->posts) - 1) & ~r->dens);
}
int roadAnswer(const NightRoad *r) {
    for (int lamps = 1; lamps < 1 << r->posts; lamps++)
        if (roadReady(r, lamps))
            return lamps;
    return 0;
}
int roadTip(const NightRoad *r, int lamps, bool *lift) {
    int answer = roadAnswer(r), wrong = lamps & ~answer, missing = answer & ~lamps;
    *lift = wrong && lampCount(lamps) >= r->lamps;
    int pick = *lift ? wrong : missing;
    for (int i = 0; i < r->posts; i++)
        if (pick & (1 << i))
            return i;
    return -1;
}
// The knitted owl softens a traveler's step from dusk to dawn.
bool wardenNight(const Save *p) {
    return (p->hold & OWL_BADGE) && p->clock >= 29900 && p->clock < 48800;
}

bool validHold(const Save *p) {
    unsigned k = p->hold;
    if (!k)
        return p->area != OWLHOLD && !(heard(p) & (BROCK_BIT | DOT_BIT)) &&
               (p->tracked != Q_LIGHT || hasLead(p, Q_LIGHT));
    if ((k & ~HOLD_BITS) || !(k & ENTERED_HOLD) || !(p->knock & ENTERED_BOUGH))
        return false;
    if (((k & FORD_LIT) && !(k & NEAR_LIT)) || ((k & LONG_LIT) && !(k & FORD_LIT)))
        return false;
    if ((k & TURNED_PAGE) && !(k & READ_LOG))
        return false;
    if ((k & ROAD_OPEN) && !((k & LONG_LIT) && (k & READ_LOG)))
        return false;
    if ((k & SENT_GOODNIGHT) && !(k & ROAD_OPEN))
        return false;
    return !(k & OWL_BADGE) || ((k & ROAD_OPEN) && (k & MET_BROCK));
}

const Chapter *holdChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, BROCK, "Meet the Nightwardens"},
         "A road runs east out of Bellbough to an old fort. There's a lamp in one window and "
         "nobody has lit the rest.",
         "From the Common Tree take the east path under the big trees. Press A at the door with "
         "the owl on it."},
        {1,
         {0, ROAD_TABLE, "Light the near road"},
         "The road lamps went out, so the wolves are sleeping on the path. Brock wants people in "
         "the light and wolves in the dark.",
         "Press A at the big table. A lamp lights its own post and each post one step away. You "
         "have two."},
        {1,
         {0, ROAD_TABLE, "Light the ford road"},
         "The near road is bright again. The next stretch goes past a den. Wolves need the dark "
         "to sleep.",
         "Back to the table. Light every post but leave the den dark. Y shows a good place for "
         "a lamp."},
        {1,
         {0, ROAD_TABLE, "Light the long road"},
         "Two roads lit. The last one goes all the way down to the water, past two dens.",
         "Four lamps for the long road. Keep both dens dark. Y shows a good place for a lamp."},
        {1,
         {0, WATCH_LOG, "Read the old log"},
         "Every post has a lamp. The great lamp at the north window lost its handle on the night "
         "the fort emptied.",
         "The log lies open on a stand to the right of the great lamp. Press A to read it."},
        {1,
         {0, ROAD_LAMP, "Wake the great lamp"},
         "The old wardens were told to put out their lamps and see nothing. A bell went by in the "
         "dark. They wrote it down.",
         "The handle was tied to the log with a ribbon. Walk to the north window and press A at "
         "the great lamp."},
        {1,
         {0, BROCK, "Tell Brock about the blue light"},
         "I blinked the great lamp and somebody blinked back. A little blue light, far down where "
         "the road meets the water.",
         "Brock is by the road table in the middle of the fort."},
        {0,
         {0, -1, "Nightwarden   /   Quiet steps after dark"},
         "The road is lit to the edge of the Drowned March. A bell went down it once. A blue light "
         "is waiting at the far end.",
         "Wear the knitted owl anywhere. After dark, creatures notice you later. Tell Tansy, Joss "
         "or Jory what you found."}};
    unsigned k = p->hold;
    return pages + ((k & OWL_BADGE)                        ? 7
                    : (k & ROAD_OPEN)                      ? 6
                    : (k & LONG_LIT)                       ? (k & READ_LOG ? 5 : 4)
                    : (k & FORD_LIT)                       ? 3
                    : (k & NEAR_LIT)                       ? 2
                    : (k & MET_BROCK)                      ? 1
                                                           : 0);
}
const Task *holdTask(const Save *p, int quest) {
    static const Task door = {0, HOLD_DOOR, "East to Owlhold"};
    static const Task out = {0, HOLD_OUT, "Back to Bellbough"};
    if (p->area == OWLHOLD)
        return quest != Q_LIGHT || completed(p, Q_LIGHT) ? &out : &holdChapter(p)->task;
    if (p->area == BELLBOUGH)
        return completed(p, Q_LIGHT) ? &holdChapter(p)->task : &door;
    return roadTo(p->area, BELLBOUGH);
}
const char *holdHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == OWLHOLD && (quest != Q_LIGHT || completed(p, Q_LIGHT)))
        return "The south doors open onto the path to Bellbough. The Common Tree is due west.";
    if (p->area == BELLBOUGH && !completed(p, Q_LIGHT))
        return holdChapter(&(Save){0})->hint;
    return holdChapter(p)->hint;
}

static const char *askBrock(Game *g) {
    Save *p = &g->p;
    if ((p->hold & ROAD_OPEN) && !(p->hold & OWL_BADGE)) { // Before anything else he'd like to say
        p->hold |= MET_BROCK | OWL_BADGE;
        gainExperience(p, 64);
        g->sound = TRUE_NOTE;
        return "Somebody answered? After all this time? Here. I knitted you an owl. Nightwardens "
               "wear one. After dark, creatures won't notice you so soon.";
    }
    const char *home = p->hold & OWL_BADGE ? homeWords(p, BROCK) : NULL;
    if (home)
        return home;
    if (wardenRank(p) == WARDEN_CAPTAIN && (p->sunrises & 1))
        return "Captain. No, I'm going to say it. Captain! I've knitted you a second owl, to go with the "
               "first one. In case it gets lonely.";
    if (p->tracks & JUNIOR)
        return "Otters. I had my chair by those doors all week and I never heard a thing. I've "
               "started a very small pair of mittens. Three pairs. No. Six.";
    if ((p->march & NAMED_BELL) && (p->hold & OWL_BADGE) && (p->choir & BELL_HOME))
        return "Osier's bell went home? Good. I've kept the lamp lit by the east doors all the same. "
               "Somebody else might need to find their way back.";
    if ((p->march & NAMED_BELL) && (p->hold & OWL_BADGE))
        return "Osier's bell. So that's what the old wardens saw go by. I've lit one more lamp, by "
               "the east doors. It's for whoever comes looking for it.";
    if (p->hold & OWL_BADGE)
        return "I used to count to a hundred in the dark. Now I count lamps. I always fall asleep "
               "before I get to the last one.";
    if (!(p->hold & MET_BROCK)) {
        p->hold |= MET_BROCK;
        return "Boots off the map, please. I'm Brock and that's Dot. We keep the night road. The "
               "lamps went out and now the wolves sleep on the path. Can you help?";
    }
    if (!(p->hold & LONG_LIT))
        return p->hold & NEAR_LIT
                   ? "Wolves don't hate us. They hate being trodden on. Put the light on the road "
                     "and leave their dens nice and dark."
                   : "You put little lamps on the map and I'll hang the big ones. Each one lights "
                     "its own post and the posts next door.";
    if (!(p->hold & READ_LOG))
        return "That's every post! Now for the great lamp. Its handle vanished the night this "
               "place emptied. Try the old log. I haven't been brave enough.";
    return "You found the handle! The great lamp is by the north window. I'll be right here. It's "
           "a bit dark over there and I've dropped a stitch.";
}
static const char *askDot(Game *g) {
    Save *p = &g->p;
    unsigned before = p->hold;
    p->hold |= MET_DOT;
    if (g->nightWalk.active)
        return askOnRound(g);
    const char *news = juniorWord(g);
    if (news)
        return news;
    if (startRound(g))
        return p->march & WALKED_ROUND
                   ? "It's dark! Rounds! I've got the can and my best socks on. I'll meet you "
                     "outside the door."
                   : "It's dark enough! Do you want to come on my rounds? It's three lamps and "
                     "then home. I go first. I'll wait outside the door.";
    if ((p->hold & OWL_BADGE) && !(p->tracks & READ_GAP) && (before & MET_DOT))
        return "Nightwarden! Good. Somebody is taking my little lamps. I've written it all down. "
               "It's in my log, on the desk by the bunks. Brock thinks it's wolves. It is not.";
    const char *home = !(p->tracks & READ_GAP) || (p->tracks & JUNIOR) ? homeWords(p, DOT) : NULL;
    if (home && (p->hold & OWL_BADGE))
        return home;
    if (wardenRank(p) == WARDEN_CAPTAIN && (p->sunrises & 1))
        return "CAPTAIN on deck! Brock says we haven't got a deck. I saluted anyway. You have to do one "
               "back, or my arm stays up.";
    if (p->tracks & JUNIOR && p->tracks & HUNG_LOW)
        return "Button is the smallest one. I haven't met her yet. I just know she's called "
               "Button. Now they've got a lamp and nobody has trodden on anybody.";
    if (p->tracks & JUNIOR)
        return "Button is the smallest one. I haven't met her yet. I just know she's called "
               "Button. We've lent out three lamps and nobody has trodden on anybody.";
    if (p->tracks & READ_GAP)
        return "Did you find feet? Look at the toes first. Then see if they're wet. Then count "
               "them. Don't stand on them, or you'll only find you.";
    if ((p->march & WALKED_ROUND) && (p->march & NAMED_BELL))
        return "Brock let me write OSIER in the log in capitals. It's the biggest word in the "
               "whole book.";
    if (p->hold & OWL_BADGE)
        return "You've got your owl! Come and find me when it's dark. I do the rounds and you can "
               "do them too. I got my owl when I was six.";
    if (p->hold & ROAD_OPEN)
        return "It blinked! Did you see? Blue! I said goodnight back. You have to, or it's rude.";
    if (p->hold & LONG_LIT)
        return "Dumpling went home to her den! She's got four babies in there. They look exactly "
               "like potatoes.";
    if (!(before & MET_DOT))
        return "I'm Dot. I'm nine. I named all the wolves. The big one is Dumpling. She isn't "
               "cross. Someone keeps stepping on her tail in the dark.";
    return "Put lamps where the feet go. Don't put any where the wolves go. That's the whole job. "
           "Brock makes it sound harder.";
}

static void openTable(Game *g, int road, int mode) {
    g->page = LAMP_TABLE;
    g->road = (RoadTable){.road = road, .mode = mode, .goodnight = true};
    g->notice = 0;
    g->sound = UI;
}
const char *holdVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == HOLD_DOOR) {
        bool first = !p->hold;
        int guest = visitingSite(g), pin = g->pin;
        bool keep = guidedTravel(g) || (guest >= 0 && (sites[guest].area == OWLHOLD ||
                                                      sites[guest].area == MARCH));
        // The fort can be found before a word with Tansy. Bellbough itself
        // was entered through a gate, so its own first fact is already set.
        p->knock |= ENTERED_BOUGH;
        p->hold |= ENTERED_HOLD;
        vaultArrival(g, HOLD_OUT, 0, 1);
        g->pin = keep ? pin : 0;
        g->pitch = .04f;
        note(g, "Owlhold");
        if (first) {
            leadQuest(g, Q_LIGHT);
            g->save = 1;
        }
        return NULL;
    }
    if (site == HOLD_OUT) {
        int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
        vaultArrival(g, HOLD_DOOR, -1, 0);
        g->pin = pin;
        note(g, "Bellbough");
        return NULL;
    }
    unsigned before = p->hold;
    const char *line = NULL;
    switch (site) {
    case BROCK:
        line = askBrock(g);
        break;
    case DOT:
        line = askDot(g);
        break;
    case ROAD_TABLE:
        if (p->hold & LONG_LIT) {
            line = p->hold & ROAD_OPEN
                       ? "Three roads of little lights on the wardens' map. Someone has added a "
                         "tiny blue one, right at the edge of the paper."
                       : "Every post on the map has a lamp. Dot has drawn whiskers on both dens.";
            break;
        }
        openTable(g, roadsLit(p), HANG_LAMPS);
        return NULL;
    case WATCH_LOG:
        if (!(p->hold & READ_LOG)) {
            p->hold |= READ_LOG;
            g->sound = RUSTLE;
            line = "'Order came by pipe. A tired voice. Lamps out tonight, and see nothing. I saw "
                   "a bell as big as a house.' A brass handle is tied to the page!";
            break;
        }
        line = tornPage(g);
        if (line)
            break;
        p->hold |= TURNED_PAGE;
        g->sound = RUSTLE;
        line = "'Then a cart came the other way. Seven children in socks. I lit one lamp so the "
               "driver could see the road. I am not sorry.' Signed with an owl.";
        break;
    case SLEDGE_GROOVE:
        p->hold |= SEEN_GROOVE;
        g->sound = WOOD_LOW;
        line = "Two grooves in the stone, each as wide as a barrel. In at the west doors, out at "
               "the east. Something enormous was dragged right through here.";
        break;
    case SOCK_PEGS:
        p->hold |= COUNTED_PEGS;
        line = threadHome(p, JORYS_SOCK) ? "Seven little pegs. There's a new sock on the last one, blue, and rather wobbly. Jory's been learning to knit. 'For whoever's next,' he says."
               : threadGot(p, JORYS_SOCK) ? "Seven little pegs, and all of them bare. There's a clean patch on the last one, the shape of a sock. It won't be empty long. Dot's told it so."
                                          : "Seven little pegs, low enough for small hands. Six are bare. On the last hangs one "
               "blue sock. Somebody darned the toe with great care.";
        break;
    case HOLD_STOVE:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        line = driverSupper(g);
        break;
    case ROAD_LAMP:
        if (p->hold & ROAD_OPEN) {
            g->sound = CHIME;
            line = p->hold & SENT_GOODNIGHT
                       ? "One long blink, two short. Down by the water the blue light says "
                         "goodnight back."
                       : "Lamp after lamp, all the way to the black water. The blue light gives a "
                         "cheerful little wink.";
        } else if (!(p->hold & LONG_LIT))
            line = "A lamp as tall as a door. No use waking it until the road outside has lamps "
                   "of its own.";
        else if (!(p->hold & READ_LOG))
            line = "There's a square hole in the side where a handle ought to go.";
        else {
            openTable(g, ROADS - 1, CHOOSE_BLINK);
            return NULL;
        }
        break;
    default:
        return NULL;
    }
    if (p->hold != before) {
        leadQuest(g, Q_LIGHT);
        g->save = 1;
    }
    return line;
}

static void sayAt(Game *g, int site, const char *line) {
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
static void lightRoad(Game *g) {
    static const char *const lines[ROADS] = {
        "Brock hangs the lamps. Outside, a line of gold creeps along the path. A very big wolf "
        "yawns, gets up and trots off into the trees.",
        "The ford shines. In the den nobody even twitches an ear. Dot holds her breath the whole "
        "time and then needs a sit down.",
        "The last lamp is up! The road is gold all the way to the water. Two dens sleep on in the "
        "dark, just as they like it."};
    Save *p = &g->p;
    int road = g->road.road;
    p->hold |= NEAR_LIT << road;
    leadQuest(g, Q_LIGHT);
    g->save = 1;
    sayAt(g, ROAD_TABLE, lines[road]);
    g->sound = road == ROADS - 1 ? GUEST_CALL : GLASS_CALL;
}
static void movePost(Game *g, unsigned h) {
    RoadTable *t = &g->road;
    const NightRoad *r = nightRoads + t->road;
    int dx = !!(h & RIGHT) - !!(h & LEFT), dy = !!(h & DOWN) - !!(h & UP);
    int x = r->at[t->post][0], y = r->at[t->post][1], best = 1000;
    for (int i = 0; i < r->posts; i++) {
        int u = r->at[i][0] - x, v = r->at[i][1] - y;
        int along = u * dx + v * dy, aside = abs(u * dy) + abs(v * dx);
        if (along <= 0 || 4 * along + 5 * aside >= best)
            continue;
        best = 4 * along + 5 * aside;
        t->post = i;
    }
    g->sound = UI;
}
void roadInput(Game *g, Cmd c) {
    RoadTable *t = &g->road;
    unsigned h = c.hit;
    if (t->wait)
        --t->wait;
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (t->mode == CHOOSE_BLINK) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            t->goodnight = !t->goodnight;
            g->sound = UI;
        } else if (h & A) {
            Save *p = &g->p;
            p->hold |= ROAD_OPEN | (t->goodnight ? SENT_GOODNIGHT : 0);
            leadQuest(g, Q_LIGHT);
            g->save = 1;
            sayAt(g, ROAD_LAMP,
                  t->goodnight
                      ? "One long blink, two short. Far down the road a light blinks back. Blue. "
                        "One long, two short. Somebody out there says goodnight too!"
                      : "You swing the beam down the whole road. All clear! A tiny blue light "
                        "answers from the water. It blinks so fast it must be laughing.");
            g->sound = GUEST_CALL;
        }
        return;
    }
    const NightRoad *r = nightRoads + t->road;
    if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & A) {
        int bit = 1 << t->post;
        t->wait = 0;
        if (t->lamps & bit) {
            t->lamps &= ~bit;
            g->sound = WOOD_LOW;
        } else if (lampCount(t->lamps) >= r->lamps) {
            t->wait = 96;
            t->issue = OUT_OF_LAMPS;
            g->sound = RUSTLE;
        } else {
            t->lamps |= bit;
            g->sound = WOOD_HIGH;
        }
    } else if (h & X) {
        if (roadReady(r, t->lamps)) {
            lightRoad(g);
            return;
        }
        if (t->errors < 2)
            ++t->errors;
        t->wait = 96;
        t->issue = litPosts(r, t->lamps) & r->dens ? LIGHT_IN_DEN : DARK_POST;
        g->sound = WOOD_LOW;
        // Story mode offers the first good place after two honest tries.
        if (!g->opt.mode && t->errors >= 2)
            t->help = true;
    } else if (h & (LEFT | RIGHT | UP | DOWN))
        movePost(g, h);
}
