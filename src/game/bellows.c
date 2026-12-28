#include "game.h"

// One road, two deliveries. Save the letter, fitted screens and settings.
// Never save a moving wall of ash, a pursuer, or half a lift ride.
bool greyOpen(const Save *p) {
    return (p->ashbank & BREAD_RISEN) != 0;
}

enum { POST_SCREENS = SOUTH_SCREEN | NORTH_SCREEN };

bool validBellows(const Save *p) {
    unsigned k = p->bellows;
    if (!k)
        return !greyWalk(p->area);
    if (!greyOpen(p) || !(k & GREY_ARRIVAL) || (k & ~(unsigned)BELL_BITS))
        return false;
    if (p->area == BELLOWS_HALL && !(k & SEEN_BELLOWS))
        return false;
    if (p->area == BIRCH_LOFT && !(k & SEEN_UPPER))
        return false;
    if (p->area == REED_VAULT && !(k & SAW_RETURN))
        return false;
    if ((k & (OPENED_PACK | DEAD_FIRE | PASS_FREE)) && !(k & MET_PELLEN))
        return false;
    if ((k & DEAD_FIRE) && (k & POST_SCREENS) != POST_SCREENS)
        return false;
    if ((k & PASS_FREE) == PASS_FREE || !!(k & KETTLE_FAR) != !!(k & MISLED_PACK))
        return false;
    if ((k & MISLED_PACK) && !(k & DEAD_FIRE))
        return false;
    if ((k & HELD_PACK) && !(k & OPENED_PACK))
        return false;
    if ((k & CLEAR_GUARD) && !(k & HELD_PACK))
        return false;
    if ((k & SEEN_BELLOWS) && !(k & PASS_FREE))
        return false;
    if ((k & (MET_NERIS | SEEN_UPPER)) && !(k & SEEN_BELLOWS))
        return false;
    if ((k & (MASS_BITS | BOTH_HEARTS)) && !(k & SEEN_UPPER))
        return false;
    if ((k & FAST_BELLOWS) && !(k & BOTH_HEARTS))
        return false;
    if ((k & SAW_RETURN) && (k & BOTH_HEARTS) != BOTH_HEARTS)
        return false;
    if ((k & (SHORT_LIFT | BOX_OPEN)) && !(k & SAW_RETURN))
        return false;
    if ((k & BOX_OPEN) && !(k & MET_NERIS))
        return false;
    if ((k & (LEFT_LETTER | GREY_RETURN)) && !(k & BOX_OPEN))
        return false;
    return !(k & DRY_SATCHEL) || (k & GREY_RETURN);
}

static const Chapter dispatch[] = {
    {1,
     {0, HIGH_MILE, "Two sets of tracks"},
     "Sennet has marked a white birch arch on my map. Two sets of little prints go round it and "
     "round it.",
     "Through Ashbank to the Cinder Cut. Look beyond Sennet for the arch bound with red thread."},
    {1,
     {0, PELLEN, "Last post"},
     "The road is breathing. It rattles every latch on the hill, one after the other.",
     "Speak to Pellen, the runner by the red bag. Keep left of the little white flags."},
    {1,
     {0, LOW_SCREEN, "One knot"},
     "Two brass martens are nosing round the shelter. They were made to find people buried in warm "
     "ash.",
     "Mend both screens on the left, or stand guard at the red gate. Pellen will explain."},
    {1,
     {0, HIGH_SCREEN, "Two knots"},
     "They follow heat. Each time the road takes a breath, they turn towards the night fire.",
     "The second screen is under the birches past the fire. The white flags mark the sheltered "
     "side."},
    {1,
     {0, BRAZIER, "Bank the fire"},
     "The screens are up. We can keep the night fire in if we can carry the heat of one coal "
     "across the road.",
     "At the night fire, pick a carrier that keeps the heat in till you open it."},
    {1,
     {0, GHOST_KETTLE, "A whistle in the ash"},
     "The coal is in its little iron fist. There's a kettle across the road, uphill, at the empty "
     "shelter.",
     "Wait for a fringe of ash to pass. Cross to the kettle and bring it to the boil."},
    {1,
     {0, MILE_HATCH, "Under the wood"},
     "Pellen's sister tunes the pipes under the wood. Is there a fire at the old kiln? The post "
     "needs her answer.",
     "Take the steps at the far end of the road. Look for Neris and a rack of tuning forks."},
    {1,
     {0, NERIS, "A fire on paper"},
     "Here are the lungs of the Grey Mile. A pair of lifts go up and down with each breath.",
     "Speak to Neris, on the entrance side of the bellows. You can also take the stairs at the "
     "back."},
    {1,
     {0, VALVE_WEST, "The first breath"},
     "The tuning room takes two keys. The little lifts cut a key each as they go.",
     "Take either lift when its teeth come apart. For all the time you need, take the stairs and "
     "study the gauge."},
    {1,
     {0, VALVE_EAST, "On the way out"},
     "A copper tooth has slid into the lock. The other side of the bellows moves the opposite way.",
     "Ride the EAST lift either way. Wait for the outward breath, or balance its weight upstairs."},
    {1,
     {0, VALVE_WEST, "On the way in"},
     "A silver tooth has slid into the lock. The pump takes in air through the west side.",
     "Ride the WEST lift either way. Wait for the inward breath, or balance its weight upstairs."},
    {1,
     {0, REED_DROP, "The open spiral"},
     "Both teeth are in. I can hear a tune, very faint, somewhere under the floor.",
     "On the upper walk, go down the spiral at the back, opposite the stairs."},
    {1,
     {0, COUNTER_LETTER, "A strip of paper"},
     "When the pipe is warm the reed sings. When it sings, it pricks a little hole in the paper.",
     "Look in the brass postbox beyond the reeds. Neris knows where to send the strip."},
    {1,
     {0, PELLEN, "The downhill post"},
     "The reed at the old kiln hasn't sung in eleven days. The palace has charged for all eleven.",
     "Take the little lift to Neris or go back up the spiral. Bring the answer to Pellen on the "
     "Grey Mile."},
    {0,
     {0, -1, "The long round"},
     "Pellen reads the strip aloud at every house on her round. The people have begun to keep "
     "their own count.",
     "Look for a line of little day marks by the post. Ask Sennet about the new round."},
    {0,
     {0, -1, "The short round"},
     "The strip is up at the bakery. The runners can keep their old round. Every evening, someone "
     "copies the day's count.",
     "Visit Winnow in Ashbank. Or see if you can bring Pellen a clean bag from the wood."}};

const Chapter *greyChapter(const Save *p) {
    unsigned k = p->bellows;
    if (!(k & MET_PELLEN))
        return dispatch + ((k & GREY_ARRIVAL) ? 1 : 0);
    if (!(k & PASS_FREE))
        return dispatch + (!(k & SOUTH_SCREEN)   ? 2
                           : !(k & NORTH_SCREEN) ? 3
                           : !(k & DEAD_FIRE)    ? 4
                                                 : 5);
    if (!(k & MET_NERIS))
        return dispatch + ((k & SEEN_BELLOWS) ? 7 : 6);
    if ((k & BOTH_HEARTS) != BOTH_HEARTS)
        return dispatch + (k & HEART_DOWN ? 9 : k & HEART_UP ? 10 : 8);
    return dispatch + (!(k & SAW_RETURN)    ? 11
                       : !(k & BOX_OPEN)    ? 12
                       : !(k & GREY_RETURN) ? 13
                       : k & LEFT_LETTER    ? 15
                                            : 14);
}

const Task *greyTask(const Save *p, int quest) {
    if (quest != Q_BELLOWS || !greyOpen(p) || completed(p, quest))
        return NULL;
    static const Task upper[] = {{0, HATCH_WEST, "West lift / In"},
                                 {0, HATCH_EAST, "East lift / Out"}};
    static const Task beyond = {0, CHUTE_HOME, "Little lift to Neris"};
    static const Task shortcut = {0, LETTER_LIFT, "To the tuning room"};
    const Task *t = &greyChapter(p)->task;
    int site = t->site, a = p->area;
    if (a == BIRCH_LOFT && (site == VALVE_WEST || site == VALVE_EAST))
        return upper + (site == VALVE_EAST);
    if (sites[site].area == a)
        return t;
    if (a == REED_VAULT)
        return &beyond;
    if (a == BELLOWS_HALL && (p->bellows & SHORT_LIFT) && site == COUNTER_LETTER)
        return &shortcut;
    return roadTo(a, sites[site].area);
}

const char *greyHint(const Save *p, int quest) {
    return quest == Q_BELLOWS && greyOpen(p) ? greyChapter(p)->hint : NULL;
}

const char *greyAsk(Game *g, int site) {
    unsigned k = g->p.bellows;
    if (!(k & GREY_RETURN) || (site == SENNET && (g->p.debt & BILL_STRUCK)) ||
        (site == WINNOW && (g->p.debt & TITLE_ROLL)))
        return NULL;
    if (site == SENNET)
        return k & LEFT_LETTER ? "We all stop at Winnow's for the day's count. Now when someone "
                                 "says the fire went out, we can tell them just when."
                               : "Pellen takes the long round now. I've an early start myself. "
                                 "You'd be surprised how many people are up to see her.";
    if (site == WINNOW && g->p.hp >= 100)
        return k & LEFT_LETTER ? "There it is beside the price of a loaf. Eleven blank days. I "
                                 "count every evening. Lint draws a lark beside each warm one."
                               : "We wait for Pellen to read out the new figures. Nobody minds a "
                                 "cold morning so much when it's a thing we can prove.";
    return NULL;
}

// Three clacks, a comb of white ash and a long rest. The lee of the
// flags is continuous. A gust checks your step once, never your health.
float frontLine(const Game *g) {
    return 25.f - (g->grey.wind - 90) * .155f;
}

bool inShelter(float x, float z) {
    return x < -3.45f || fabsf(z) >= 13.15f || (x > 5.66f && fabsf(z - 7.35f) < 1.65f);
}

// The old night fire and the kettle are visible from one another.
// The letter flies between their actual interaction points. Follow the
// same straight path for shelter in the open part of the Mile.
bool alongThread(const Game *g, float atX, float atZ) {
    if (g->p.area != GREY_MILE || !g->grey.thread)
        return false;
    const Site *a = sites + BRAZIER, *b = sites + GHOST_KETTLE;
    float dx = b->x - a->x, dz = b->z - a->z, x = atX - a->x, z = atZ - a->z;
    float u = clamp((dx * x + dz * z) / (dx * dx + dz * dz), 0, 1);
    return dist(x - u * dx, z - u * dz) <= 1.18f;
}

static const char *stitch(Game *g, int site) {
    WoodPost *w = &g->grey;
    if (w->thread && site != w->spool) {
        w->thread = 0;
        g->sound = TRUE_NOTE;
        if (!(g->p.watchfire & LETTER_LANDED)) {
            g->p.watchfire |= LETTER_LANDED;
            g->save = 1;
            return "The letter unfolds. 'Six pairs of boots. Twelve dry socks, please.' "
                   "A very small postmark walks off the page. Pellen will want to hear about this.";
        }
        return "The little paper runner tucks its wings in. This letter smells of toast.";
    }
    w->spool = site;
    w->thread = NEEDLE_SPAN;
    g->sound = CHIME;
    return site == BRAZIER
        ? "A letter grows wings. Follow the silver thread across the road to the kettle. "
          "Press A there. The line keeps off ash for two gusts."
        : "A folded letter takes flight. Follow the silver thread to the night fire across "
          "the road. Press A there. Two gusts before the line fades.";
}

void greyStep(Game *g) {
    WoodPost *w = &g->grey;
    Save *p = &g->p;
    if (p->area == GREY_MILE) {
        w->wind = (w->wind + 1) % 684;
        if (w->thread && !--w->thread)
            note(g, "Thread faded   /   Try again at either fire");
        if (w->grace > 0)
            --w->grace;
        if (w->wind == 1 || w->wind == 32 || w->wind == 63)
            g->sound = WOOD_LOW;
        if (w->wind == 90)
            g->sound = RUSTLE;
        if (!w->grace && !inShelter(p->x, p->z) && fabsf(p->z - frontLine(g)) < .72f &&
            !alongThread(g, p->x, p->z)) {
            w->cleanRun = false;
            w->grace = 168;
            for (int i = 0; i < 7; ++i)
                if (!solid(GREY_MILE, p->x, p->z - .094f, .36f))
                    p->z -= .094f;
            note(g, "Ash on the flap   /   Shelter left of the flags");
            g->sound = WOOD_LOW;
        }
    } else if (p->area == BELLOWS_HALL || p->area == BIRCH_LOFT) {
        w->pressure = (w->pressure + 1) % 480;
        if (w->pressure == 24 || w->pressure == 264)
            g->sound = w->pressure == 24 ? WOOD_LOW : CHIME;
    }
}

// The old gauge has three marks on the intake arm and one on the
// exhaust. Matching either mark holds just that jaw off its rack.
int woodWeight(unsigned k, unsigned side) {
    return (int)(k / (side ? RIGHT_MASS : LEFT_MASS) & 3);
}

bool feedHeld(unsigned k, unsigned side) {
    return woodWeight(k, side) == (side ? 1 : 3);
}

bool feedOpen(const Game *g, unsigned side) {
    int at = (g->grey.pressure + (side ? 240 : 0)) % 480;
    return feedHeld(g->p.bellows, side) || (at >= 24 && at < 228);
}

static void postMark(Game *g, unsigned bits, int xp) {
    if ((g->p.bellows & bits) == bits)
        return;
    g->p.bellows |= bits;
    gainExperience(&g->p, xp);
    g->save = 1;
}

void greyPage(Game *g, int mode) {
    WoodPost *w = &g->grey;
    g->page = GREY_PAGE;
    w->mode = mode;
    w->age = w->row = 0;
    w->advice = false;
    if (mode == GREY_PAUSE)
        w->hold.draw = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}

static void closeBag(Game *g) {
    g->page = PLAY;
    g->sound = UI;
}

void packWon(Game *g, bool held) {
    bool practice = (g->p.bellows & PASS_FREE) != 0;
    if (!practice) {
        postMark(g, held ? HELD_PACK : KETTLE_FAR | MISLED_PACK, 65);
        if (held && !g->grey.hold.stained)
            postMark(g, CLEAR_GUARD, 0);
    }
    greyPage(g, GREY_WIN);
    g->grey.row = practice ? 2 : held;
    g->sound = TRUE_NOTE;
}

static void downRoad(Game *g, int area, float x, float z) {
    enter(g, area, x, z);
    g->face = g->p.yaw = PI;
}

static const char *rideJaw(Game *g, int i) {
    bool west = i == VALVE_WEST || i == HATCH_WEST;
    bool upper = g->p.area == BIRCH_LOFT;
    if (!feedOpen(g, !west)) {
        // Waiting in a dialogue would stop the very clock the traveler
        // needs to see. Leave the world running on a missed stroke.
        note(g, west ? "West   /   Ride IN or balance the weight"
                     : "East   /   Ride OUT or balance the weight");
        g->sound = WOOD_LOW;
        return NULL;
    }
    bool held = feedHeld(g->p.bellows, !west);
    unsigned key = west ? HEART_DOWN : HEART_UP;
    bool newKey = !(g->p.bellows & key);
    postMark(g, SEEN_UPPER, 0);
    postMark(g, key, 15);
    if (!held)
        postMark(g, FAST_BELLOWS, 0);
    enter(g, upper ? BELLOWS_HALL : BIRCH_LOFT, west ? -6.01f : 6.01f, 1.82f);
    g->face = g->p.yaw = (west ? 1 : -1) * PI * .5f;
    if (newKey && (g->p.bellows & BOTH_HEARTS) == BOTH_HEARTS) {
        note(g, "Two teeth   /   Spiral open on the upper walk");
        g->sound = DEEP_BELL;
    } else if (newKey)
        note(g, west ? "Copper tooth   /   Take the east lift"
                     : "Silver tooth   /   Take the west lift");
    else
        note(g,
             upper ? "Below   /   Both lifts go back up" : "Above   /   Weights beside the gauge");
    return NULL;
}

const char *greyVisit(Game *g, int i) {
    Save *p = &g->p;
    unsigned k = p->bellows;
    WoodPost *w = &g->grey;
    if (i == HIGH_MILE && p->area == CINDER_CUT && ashOpen(p) && !greyOpen(p))
        return "A red thread across the road. 'Last post held up. Bring the bakery round first. "
               "Sennet has the parcel.'";
    if (!greyOpen(p) || i < HIGH_MILE || i > CHUTE_HOME || sites[i].area != p->area)
        return NULL;
    w->site = i;
    switch (i) {
    case HIGH_MILE:
        *w = (WoodPost){0};
        enter(g, GREY_MILE, 0, -17.4f);
        if (!(k & GREY_ARRIVAL)) {
            postMark(g, GREY_ARRIVAL, 0);
            leadQuest(g, Q_BELLOWS);
        }
        note(g, "Three clacks   /   Ash comes down the road");
        break;
    case MILE_OUT:
        w->thread = 0;
        downRoad(g, CINDER_CUT, -2.29f, 10.24f);
        break;
    case PELLEN:
        if (k & BOX_OPEN) {
            bool first = !(k & GREY_RETURN);
            postMark(g, GREY_RETURN, 60);
            if (w->cleanRun && !(k & DRY_SATCHEL)) {
                postMark(g, DRY_SATCHEL, 0);
                if (!first)
                    return "Not a speck of ash. Left of the flags all the way? Here's a white "
                           "ribbon for your bag. That's the runner's mark.";
            }
            if (first) {
                greyPage(g, GREY_THANKS);
                g->sound = TRUE_NOTE;
                break;
            }
            if ((p->watchfire & LETTER_LANDED) && !(p->watchfire & SOCKS_SENT)) {
                p->watchfire |= SOCKS_SENT;
                g->save = 1;
                return "Six pairs of socks. I'll take them up myself. I see the postmark's coming "
                       "along too. Rather a long walk on such little feet.";
            }
            if ((p->watchfire & NEEDLE_KEPT) && !(p->watchfire & LETTER_LANDED))
                return "My gran sewed that silver Needle into her little wooden coat. "
                       "Try it at the night fire. She could send a letter right through the ash.";
            return k & LEFT_LETTER ? "The bag comes back full of crumbs. The day's count goes up "
                                     "at Winnow's before the first batch comes out."
                                   : "An extra mile for me. A shorter one for the people with cold "
                                     "hands. Somebody puts a stool out at each door.";
        }
        if (k & PASS_FREE)
            return "Straight on past the flags. Take my question down to Neris. Does the reed for "
                   "the kiln still sing?";
        postMark(g, MET_PELLEN, 5);
        greyPage(g, GREY_INTRO);
        break;
    case LOW_SCREEN:
    case HIGH_SCREEN: {
        unsigned bit = i == LOW_SCREEN ? SOUTH_SCREEN : NORTH_SCREEN;
        if (k & bit)
            return "Two folds of sailcloth and a wooden button. Hold a hand towards the fire. You "
                   "can hardly feel it.";
        postMark(g, bit, 0);
        g->sound = WOOD_HIGH;
        if (k & PASS_FREE)
            return "You pull the last fold tight. Someone can sleep here now without breathing "
                   "ash.";
        if (!(k & MET_PELLEN))
            return "That mend will hold. A runner by the red bag is waving to you.";
        if (((k | bit) & POST_SCREENS) == POST_SCREENS)
            return "Two mended screens. The night fire is out of the wind. You can take a coal "
                   "now.";
        return i == LOW_SCREEN ? "One screen mended. The gap in the other is uphill, just beyond "
                                 "the night fire."
                               : "One screen mended. There's a tear in the lower one, just below "
                                 "the night fire.";
    }
    case BRAZIER:
        if (p->watchfire & NEEDLE_KEPT)
            return stitch(g, i);
        if (k & PASS_FREE)
            return "Enough here for the night watch. There are six pairs of boots drying round it, "
                   "all different sizes.";
        if (!(k & MET_PELLEN))
            return "Hands off the fire till you've asked the runner. Somebody sleeps here.";
        if (k & DEAD_FIRE)
            return "The fire is banked. Take the iron fist to the kettle in the empty shelter. "
                   "It's across the road and uphill.";
        if ((k & POST_SCREENS) != POST_SCREENS)
            return "The wind would take the last spark. Mend the two screens, uphill and downhill "
                   "along the flags.";
        greyPage(g, GREY_FIRE);
        break;
    case GHOST_KETTLE:
        if (p->watchfire & NEEDLE_KEPT)
            return stitch(g, i);
        if (k & PASS_FREE)
            return k & MISLED_PACK ? "Two tails around a kettle. Every time the whistle blows, "
                                     "both of them wag."
                                   : "There's water in the kettle again. The runners are using "
                                     "this shelter too.";
        if (!(k & DEAD_FIRE))
            return "A cold kettle with a big whistle. Across the white flags is a fire that could "
                   "make this the warmest spot on the road.";
        greyPage(g, GREY_BOARD);
        break;
    case MARTEN_GATE:
        if (!(k & MET_PELLEN))
            return "Two jaws and two hooked tails. Best ask Pellen before lifting the bar.";
        greyPage(g, GREY_GATE);
        break;
    case MILE_HATCH:
        if (!(k & PASS_FREE))
            return "Two sets of brass teeth on the catch. Get them clear of the night fire first. "
                   "Ask Pellen near the foot of the road.";
        w->thread = 0;
        postMark(g, SEEN_BELLOWS, 0);
        enter(g, BELLOWS_HALL, 0, -8.62f);
        note(g, "Bellows Under the Wood   /   Stairs at the back");
        break;
    case WOOD_BACK:
        downRoad(g, GREY_MILE, -2.2f, 17.26f);
        w->wind = w->grace = 0;
        w->cleanRun = (k & BOX_OPEN) != 0;
        note(g, w->cleanRun ? "Keep the bag clean   /   Take the flag side"
                            : "Flags on the right going down");
        break;
    case NERIS:
        if (k & BOX_OPEN)
            return k & LEFT_LETTER ? "Up in the bakery, where people can come and count for "
                                     "themselves. Good. I'll put a fresh strip through every day."
                                   : "She'll read it at every door. All those stairs with her poor "
                                     "knee. But she'll reach the ones who can't get out.";
        postMark(g, MET_NERIS, 5);
        if (!(k & MET_NERIS))
            return "My sister wants proof. The kiln reed sings when it gets heat. There's a record "
                   "in the brass box below. Take both lifts to open the spiral.";
        return (k & BOTH_HEARTS) == BOTH_HEARTS
                   ? "Down the spiral. A hole for each warm day. Don't tear off the end with the "
                     "dates. That's the part that makes them listen."
                   : "West on the in breath, east on the out. If you're tired of waiting, look at "
                     "the gauge upstairs. There's a weight for each stroke.";
    case VALVE_WEST:
    case VALVE_EAST:
    case HATCH_WEST:
    case HATCH_EAST:
        return rideJaw(g, i);
    case WOOD_STAIR:
        postMark(g, SEEN_UPPER, 0);
        downRoad(g, BIRCH_LOFT, -5.6f, 8.11f);
        note(g, "Above   /   Look past the lung for the gauge");
        break;
    case WOOD_DOWN:
        downRoad(g, BELLOWS_HALL, -5.6f, 8.11f);
        break;
    case MASS_WEST:
    case MASS_EAST:
        greyPage(g, GREY_WEIGHT);
        w->preview = k & MASS_BITS;
        break;
    case BREATH_GLASS:
        greyPage(g, GREY_GAUGE);
        break;
    case REED_DROP:
        if ((k & BOTH_HEARTS) != BOTH_HEARTS)
            return k & HEART_DOWN
                       ? "The east lift cuts the missing silver tooth. Ride it on the way out."
                   : k & HEART_UP
                       ? "The west lift cuts the missing copper tooth. Ride it on the way in."
                       : "Two teeth missing. Ride both lifts, either way. The gauge across the "
                         "walk shows how to hold them still.";
        postMark(g, SAW_RETURN, 0);
        enter(g, REED_VAULT, 0, -5.46f);
        note(g, "One silent reed   /   Listen beyond the pipes");
        break;
    case REED_UP:
        downRoad(g, BIRCH_LOFT, 3.7f, 8.1f);
        break;
    case CHUTE_HOME:
        postMark(g, SHORT_LIFT, 0);
        enter(g, BELLOWS_HALL, 4.94f, -6.05f);
        note(g, "Little lift   /   Now runs both ways");
        break;
    case LETTER_LIFT:
        if (!(k & SHORT_LIFT))
            return "The rope's caught below. You could free it from the tuning room and come "
                   "straight back here.";
        enter(g, REED_VAULT, 4.96f, .05f);
        break;
    case COUNTER_LETTER:
        if (!(k & MET_NERIS))
            return "A strip of paper, longer than my arm. Ask Neris before taking it. The little "
                   "lift goes straight back to her.";
        if (k & BOX_OPEN)
            return "A new roll. Eleven days of silence at the kiln, and the little needle still "
                   "hasn't moved.";
        greyPage(g, GREY_STAMP);
        break;
    }
    return NULL;
}

void greyInput(Game *g, Cmd c) {
    WoodPost *w = &g->grey;
    Save *p = &g->p;
    if (w->mode == GREY_RUN) {
        packStep(g, c);
        return;
    }
    if (w->age < 36000)
        ++w->age;
    unsigned h = c.hit;
    if (h & B) {
        closeBag(g);
        return;
    }
    if (h & Y) {
        w->advice = !w->advice;
        g->sound = UI;
        return;
    }
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        int n = (h & (LEFT | UP)) ? -1 : 1;
        if (w->mode == GREY_WEIGHT) {
            unsigned factor = w->site == MASS_EAST ? RIGHT_MASS : LEFT_MASS;
            unsigned value = (w->preview / factor + (n > 0 ? 1u : 3u)) & 3u;
            w->preview = (w->preview & ~(3u * factor)) | factor * value;
        } else if (w->mode == GREY_FIRE || w->mode == GREY_STAMP) {
            int count = w->mode == GREY_STAMP ? 2 : 3;
            w->row = (w->row + n + count) % count;
            w->advice = false;
        } else
            return;
        g->sound = WOOD_HIGH;
        return;
    }
    if (!(h & A) && !(w->mode == GREY_PAUSE && (h & START)))
        return;
    switch (w->mode) {
    case GREY_GATE:
    case GREY_LOST:
        if (!(p->bellows & PASS_FREE))
            postMark(g, OPENED_PACK, 0);
        packBegin(g);
        return;
    case GREY_PAUSE:
        w->mode = GREY_RUN;
        w->hold.draw = 0;
        g->sound = UI;
        return;
    case GREY_FIRE:
        if (w->row != 1) {
            w->advice = true;
            g->sound = WOOD_LOW;
            return;
        }
        postMark(g, DEAD_FIRE, 0);
        closeBag(g);
        note(g, "A live coal   /   To the uphill kettle");
        return;
    case GREY_BOARD:
        packWon(g, false);
        return;
    case GREY_WEIGHT: {
        bool east = w->site == MASS_EAST;
        unsigned next = (p->bellows & ~(unsigned)MASS_BITS) | w->preview;
        if (next != p->bellows) {
            p->bellows = next;
            g->save = 1;
        }
        closeBag(g);
        if (feedHeld(next, east)) {
            note(g, east ? "East held   /   Ride at any time" : "West held   /   Ride at any time");
            g->sound = CHIME;
        } else
            note(g, east ? "East moving   /   Read the right arm"
                         : "West moving   /   Read the left arm");
        return;
    }
    case GREY_STAMP:
        postMark(g, BOX_OPEN | (w->row ? LEFT_LETTER : 0), 0);
        closeBag(g);
        note(g, "The count is safe   /   Take it to Pellen");
        return;
    default:
        closeBag(g);
    }
}
