#include "game.h"
#include "mixer.h"
#include <stdio.h>

const char *const seasonNames[SEASONS] = {"summer", "autumn", "winter", "spring"};

int seasonOf(const Save *p) {
    return p->year & YEAR_TURNS ? (int)(p->year >> YEAR_NOW & 3) : SUMMER;
}
int seasonIn(const Save *p, int days) {
    Save later = {.year = p->year};
    while (days-- > 0)
        yearMorning(&later);
    return seasonOf(&later);
}
// Everybody has a favorite time of year. Nobody's ever away, so nothing has to wait for it.
int fishSeason(int kind) {
    static const uint8_t likes[FISH_KINDS] = {
        [A_TROUT] = SPRING, [A_HUSHFIN] = WINTER, [AN_EEL] = AUTUMN, [RAINDROP] = SPRING, [MOON_CARP] = AUTUMN, [WHEEL_PERCH] = SUMMER,
        [UMBRELLA_BREAM] = SPRING, [PANCAKE] = SUMMER, [FLYING_PLAICE] = AUTUMN, [FOGHORN] = AUTUMN, [MITTEN_FISH] = WINTER, [SNOW_PUFFER] = WINTER,
        [TOAST_FISH] = WINTER, [KETTLE_COD] = WINTER, [LANTERN_GUPPY] = AUTUMN, [NOBODY_FISH] = AUTUMN, [MIRROR_MULLET] = SUMMER, [TOMORROW_TROUT] = SPRING,
        [SLIPPER_EEL] = WINTER, [GOT_AWAY] = SUMMER};
    return likes[kind];
}
bool plump(const Save *p, int kind) {
    return p->year & YEAR_TURNS && fishSeason(kind) == seasonOf(p);
}
int cropSeason(int crop) {
    static const uint8_t likes[CROPS + 1] = {0, SUMMER, AUTUMN, WINTER, SPRING, AUTUMN, SUMMER, WINTER};
    return likes[crop];
}
bool inSeason(const Save *p, int crop) {
    return p->year & YEAR_TURNS && crop && cropSeason(crop) == seasonOf(p);
}
// The open country by the river. Further off, every place has a year of its own.
bool blooming(int area) {
    return area == FIELD || area == WINDMERE || area == BELLWATER;
}
void yearMorning(Save *p) {
    if (!(p->year & YEAR_TURNS) || p->year & YEAR_WEDGED)
        return;
    unsigned days = (p->year >> YEAR_DAYS & 7) + 1, now = p->year >> YEAR_NOW & 3;
    if (days >= SEASON_DAYS)
        days = 0, now = (now + 1) % SEASONS;
    p->year = (p->year & ~(7u << YEAR_DAYS | 3u << YEAR_NOW)) | days << YEAR_DAYS | now << YEAR_NOW;
}
bool validYear(const Save *p) {
    unsigned y = p->year, found = y / YEAR_FOUND & 7, hung = y / YEAR_HUNG & 7;
    if (y & ~(unsigned)YEAR_BITS || (y && !(y & WHEEL_SEEN)) || hung & ~found || (y >> YEAR_DAYS & 7) >= SEASON_DAYS)
        return false;
    if (y & YEAR_TURNS)
        return hung == 7 && (!(y & YEAR_BOOK) || (y / YEAR_SAW & 255) == 255);
    return !(y & ~(unsigned)(WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG));
}

bool yearTurns(const Save *p) {
    return p->year & YEAR_TURNS;
}
bool yearFound(const Save *p, int k) {
    return p->year / YEAR_FOUND >> k & 1;
}
bool yearHung(const Save *p, int k) {
    return p->year / YEAR_HUNG >> k & 1;
}
bool yearSaw(const Save *p, int k) {
    return p->year / YEAR_SAW >> k & 1;
}
int yearSights(const Save *p) {
    return __builtin_popcount(p->year / YEAR_SAW & 255);
}
bool yearOpen(const Game *g, int site) {
    const Save *p = &g->p;
    if (site == YEAR_WHEEL)
        return true;
    if (site == YEAR_CHOCK)
        return yearTurns(p);
    if (site >= YEAR_SPOT)
        return yearTurns(p) && seasonOf(p) == (site - YEAR_SPOT) / 2;
    if (!(p->year & WHEEL_SEEN))
        return false;
    if (site < FIRST_FLAKE)
        return !yearFound(p, FIND_LEAF) && site - FIRST_LEAF == g->turning.hop;
    if (site == FIRST_FLAKE)
        return !yearFound(p, FIND_FLAKE);
    return !yearFound(p, FIND_BUD);
}
// The nearest of the three, then the wheel. Once it's turning, whatever Izzy
// hasn't got for the season that it is.
int yearSite(const Save *p) {
    static const short find[YEAR_FINDS] = {FIRST_LEAF, FIRST_FLAKE, FIRST_BUD};
    if (yearTurns(p)) {
        for (int k = 0; k < 2; k++)
            if (!yearSaw(p, 2 * seasonOf(p) + k))
                return YEAR_SPOT + 2 * seasonOf(p) + k;
        return yearSights(p) == YEAR_SIGHTS ? IZZY_BARR : YEAR_WHEEL;
    }
    int best = YEAR_WHEEL;
    if (p->year & WHEEL_SEEN)
        for (int k = 0; k < YEAR_FINDS; k++)
            if (!yearFound(p, k) && beenTo(p, farStopOf(sites[find[k]].area)) && (best == YEAR_WHEEL || sites[find[k]].area == p->area))
                best = find[k];
    return best;
}
static void foundOne(Game *g, int k) {
    g->p.year |= (unsigned)YEAR_FOUND << k;
    gainExperience(&g->p, 15);
    g->save = 1;
    g->sound = CHIME;
    followSpot(g, yearSite(&g->p));
}
static const char *wheel(Game *g) {
    Save *p = &g->p;
    static char line[200];
    static const char *const hangs[YEAR_FINDS] = {"You hang up the first leaf.", "You hang up the first snowflake. It doesn't melt.", "You hang up the first bud. It's still yawning."};
    static const char *const turned[SEASONS] = {
        "GRONK. Creak. SUMMER! It's warm, and everything's green, and something's gone fluffy by the path.",
        "GRONK. Creak. AUTUMN! Every leaf in the valley goes gold at once. Somebody ought to jump in them.",
        "GRONK. Creak. WINTER! It goes very quiet, and very white, and somebody small goes 'tik'.",
        "GRONK. Creak. SPRING! There's pink all over the trees. Listen. Something's going peep."};
    if (!(p->year & WHEEL_SEEN)) {
        p->year |= WHEEL_SEEN;
        g->save = 1;
        g->sound = WOOD_LOW;
        followSpot(g, yearSite(p));
        return "A wheel, with a season in each quarter. It's stuck on SUMMER, and three pegs are empty. 'It MOVES?' says Izzy. 'I thought it was a picture of a pie.'";
    }
    if (yearTurns(p)) {
        unsigned now = (seasonOf(p) + 1) % SEASONS;
        p->year = (p->year & ~(7u << YEAR_DAYS | 3u << YEAR_NOW)) | now << YEAR_NOW;
        g->turning.spin = 1;
        g->save = 1;
        g->sound = WOOD_LOW;
        return turned[now];
    }
    for (int k = 0; k < YEAR_FINDS; k++)
        if (yearFound(p, k) && !yearHung(p, k)) {
            p->year |= (unsigned)YEAR_HUNG << k;
            g->save = 1;
            g->sound = CHIME;
            int left = YEAR_FINDS - __builtin_popcount(p->year / YEAR_HUNG & 7);
            snprintf(line, sizeof line, "%s %s", hangs[k], left == 2 ? "Two pegs to go." : left ? "One peg to go." : "That's all of them. The wheel goes 'mm?' Give it a push!");
            followSpot(g, yearSite(p));
            return line;
        }
    if ((p->year / YEAR_HUNG & 7) == 7) {
        p->year |= YEAR_TURNS | (unsigned)AUTUMN << YEAR_NOW;
        p->gold = clamp(p->gold + 80, 0, 9999);
        gainExperience(p, 70);
        g->turning.spin = 1;
        g->save = 1;
        g->sound = BELL;
        followSpot(g, IZZY_BARR);
        return "It goes GRONK. It goes creak. Then, very slowly, it goes ROUND. Oh! Look at the trees! It'll go on by itself now, or whenever you push it.";
    }
    followSpot(g, yearSite(p));
    return !yearFound(p, FIND_LEAF)    ? "It won't budge. The autumn peg wants the first leaf to fall. There's one in Windmere that never has. It's still hanging on."
           : !yearFound(p, FIND_FLAKE) ? "It won't budge. The winter peg wants the first snowflake. It's up on the White Spine, and it's shy."
                                       : "It won't budge. The spring peg wants the first bud. It's by the river at Bellwater, and nobody's ever told it good morning.";
}
static const char *leaf(Game *g) {
    static const char *const off[LEAF_HOPS] = {
        "One yellow leaf, holding on with all its might. 'It's all right,' you tell it. 'You can let go.' It does! And the wind has it. After it!",
        "It's having a lovely time. You nearly, nearly have it... and off it goes again. It isn't being naughty. It's never been anywhere before.",
        "It comes down on your head, and stays there. You've got the first leaf of autumn! It's a bit out of breath."};
    int k = g->turning.hop;
    if (k == LEAF_HOPS - 1) {
        g->turning.hop = 0;
        foundOne(g, FIND_LEAF);
    } else {
        g->turning.hop++;
        g->sound = RUSTLE;
        followSpot(g, FIRST_LEAF + g->turning.hop);
    }
    return off[k];
}
// Something different happens in each, and it only counts once.
static const char *sight(Game *g, int k) {
    Save *p = &g->p;
    static const char *const lines[YEAR_SIGHTS][2] = {
        {"You blow. PFFFF! It's one o'clock. No, it's all over your sleeve. A hundred seeds go up, and every one of them is off somewhere.", "PFFFF! It's grown a new one. They do that."},
        {"You put your toes in. It's FREEZING. Then it isn't. A very small fish comes to look at your feet, and tells another one.", "Splosh, splosh, splosh. The small fish has brought its family."},
        {"One. Two. Three. WHUMP! You're in it up to your ears. It smells of toast. Somebody has to pile it all up again, and it's you.", "WHUMP! Just as good. Possibly better."},
        {"You shake the branch. Tok! Tok! Tok! Three shiny ones. You put the shiniest in your pocket and keep hold of it.", "Tok! You don't need another one. You take another one."},
        {"You hold out some crumbs. A robin thinks about it. Hop. Hop. And there are two tiny feet on your thumb, and they're cold.", "It's back! It's brought a friend, who's staying over there and having a look."},
        {"You run, and then you stop running, and you DON'T STOP. Wheeeee! It's four yards long. It felt like forty.", "Wheeeee! You went backward that time. You meant to."},
        {"One, two, three, four, five... and a sixth one, going as fast as it can, shouting for everybody to wait.", "All six. The last one's third now. It's very proud."},
        {"You stand underneath and look up. It comes down all round you, and doesn't make a sound. There's a petal on your nose.", "Still coming down. You could stay here all day. You could, you know."}};
    bool first = !yearSaw(p, k);
    if (first) {
        p->year |= (unsigned)YEAR_SAW << k;
        p->gold = clamp(p->gold + 10, 0, 9999);
        gainExperience(p, 10);
        g->save = 1;
        followSpot(g, yearSite(p));
    }
    g->turning.show = k + 1;
    g->turning.playing = SIGHT_SHOW;
    g->sound = k == 1 ? SPLASH : k == 4 || k == 6 ? CHIME : RUSTLE;
    return lines[k][!first];
}
const char *yearVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == YEAR_WHEEL)
        return wheel(g);
    if (site == YEAR_CHOCK) {
        p->year ^= YEAR_WEDGED;
        g->save = 1;
        g->sound = UI;
        return p->year & YEAR_WEDGED ? "You kick the wedge in. The wheel stays where it is now, until you push it or take the wedge out." : "Out comes the wedge. The year will go round by itself again, a bit at a time, while you sleep.";
    }
    if (site < FIRST_FLAKE)
        return leaf(g);
    if (site == FIRST_FLAKE) {
        g->turning.still = 1;
        g->turning.x = p->x, g->turning.z = p->z;
        g->sound = RUSTLE;
        return "One snowflake, going round and round by itself. It's shy. Hold out your hand, and then stand VERY still. Don't move at all.";
    }
    if (site == BUD_WATER) {
        g->turning.wet = 1;
        g->sound = SPLASH;
        followSpot(g, FIRST_BUD);
        return "Rainwater, and it's been in the sun all day. You fill both hands. Quick, before it all runs out!";
    }
    if (site == FIRST_BUD) {
        if (!g->turning.wet) {
            g->sound = RUSTLE;
            followSpot(g, BUD_WATER);
            return "A tiny bud, fast asleep under a leaf. It's very dry. There's a barrel of rainwater, just along the path.";
        }
        g->turning.wet = 0;
        foundOne(g, FIND_BUD);
        return "Drip. Drip. 'Good morning,' you say. It opens one eye. 'Is it?' says the first bud of spring. 'Is it really? I've been ready for AGES.'";
    }
    return sight(g, site - YEAR_SPOT);
}
void yearLine(const Save *p, char *out, int size) {
    int left = 2 - yearSaw(p, 2 * seasonOf(p)) - yearSaw(p, 2 * seasonOf(p) + 1);
    snprintf(out, size, "I've got %d of 8 on my page! It's %s, and %s", yearSights(p), seasonNames[seasonOf(p)], left == 2 ? "there are two things to try. I can't wait." : left ? "there's one thing left to try." : "you've tried it all. Give the wheel a push, and it'll be the next one!");
}
const char *tellYear(Game *g, int site) {
    Save *p = &g->p;
    if (site != IZZY_BARR || !yearTurns(p) || !(p->skies & MET_IZZY))
        return NULL;
    if (!(p->year & YEAR_TOLD)) {
        p->year |= YEAR_TOLD;
        g->save = 1;
        g->sound = CHIME;
        followSpot(g, yearSite(p));
        return "It isn't summer! I'll have to LOOK now! I've never had to look! I'm starting a new page. Two good things to do in every season. Will you try them for me?";
    }
    if (yearSights(p) == YEAR_SIGHTS && !(p->year & YEAR_BOOK)) {
        p->year |= YEAR_BOOK;
        p->gold = clamp(p->gold + 60, 0, 9999);
        gainExperience(p, 80);
        g->save = 1;
        g->sound = TRUE_NOTE;
        note(g, "Izzy's whole year    +60 gold");
        return "Two of everything! That's a whole YEAR! I've drawn a pie round it. Barometer says my next page ought to be about her. Here. Everybody chipped in.";
    }
    if (!(p->year & YEAR_BOOK) && (g->turning.said = !g->turning.said)) { // Turn and turn about with the other page
        static char line[160];
        yearLine(p, line, sizeof line);
        return line;
    }
    return NULL;
}
void yearTick(Game *g) {
    Turning *n = &g->turning;
    Save *p = &g->p;
    if (n->playing && !--n->playing)
        n->show = 0;
    n->spin = fmaxf(0, n->spin - .008f);
    if (n->hop && p->area != sites[FIRST_LEAF].area) {
        if (spotPin(g) == FIRST_LEAF + n->hop)
            followSpot(g, FIRST_LEAF);
        n->hop = 0; // It goes back to its branch, and holds on
    }
    if (n->wet && p->area != sites[FIRST_BUD].area)
        n->wet = 0;
    if (!n->still || g->page != PLAY)
        return;
    const Site *s = sites + FIRST_FLAKE;
    if (p->area != s->area || yearFound(p, FIND_FLAKE) || dist(p->x - s->x, p->z - s->z) > 6) {
        n->still = 0;
        return;
    }
    if (dist(p->x - n->x, p->z - n->z) > .04f) {
        if (n->still > 20)
            note(g, "It's gone up again. Stand very still.");
        n->x = p->x, n->z = p->z, n->still = 1;
        return;
    }
    if (++n->still < FLAKE_WAIT)
        return;
    n->still = 0;
    foundOne(g, FIND_FLAKE);
    note(g, "It's in your hand! The first snowflake");
}
