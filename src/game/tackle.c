#include "game.h"
#include "earnings.h"

const Fish fishes[FISH_KINDS] = {
    [A_TROUT] = {RIVER, ANY_TIME, 18, 58, "River trout", "Beautiful catch!", "In the river, whenever you like."},
    [A_HUSHFIN] = {QUAY_WATER, ANY_TIME, 12, 34, "Hushfin", "Quiet as a whisper!", "Off the quay in the March. They hide when the bell rings."},
    [AN_EEL] = {STEP_WATER, ANY_TIME, 40, 90, "Stair eel", "What a long one!", "On the red steps in the March, where it's deep."},
    [RAINDROP] = {RIVER, IN_RAIN, 4, 9, "Raindrop minnow", "It fell in this morning and it's staying.", "It comes down with the rain, and lands in the river."},
    [MOON_CARP] = {RIVER, AT_NIGHT, 30, 70, "Moon carp", "It's a bit fuller than it was last night.", "In the river after dark. It thinks it's the moon."},
    [WHEEL_PERCH] = {BELL_WATER, ANY_TIME, 14, 30, "Wheel perch", "It's lived by the mill too long. It only turns left.", "By the mill in Bellwater. It goes round and round."},
    [UMBRELLA_BREAM] = {BELL_WATER, IN_RAIN, 20, 42, "Umbrella bream", "FWUMP! It's opened. You both feel better.", "In Bellwater, when it's raining. It hates getting wet."},
    [PANCAKE] = {SALT_WATER, ANY_TIME, 18, 40, "Pancake flounder", "Nice and brown on this side. Turn it over.", "Off the beach at Saltwake. Very, very flat."},
    [FLYING_PLAICE] = {SALT_WATER, IN_WIND, 22, 44, "Flying plaice", "It went past your ear, and came back for a look.", "At Saltwake, on a windy day. Look up as well."},
    [FOGHORN] = {SALT_WATER, IN_FOG, 10, 20, "Foghorn goby", "HONK. All of Saltwake has put its boots on.", "At Saltwake, in the fog. You'll hear it first."},
    [MITTEN_FISH] = {ICE_WATER, ANY_TIME, 10, 22, "Mitten fish", "Warm and woolly. It's looking for the other one.", "Under the ice on Mirror Lake. It's knitted."},
    [SNOW_PUFFER] = {ICE_WATER, IN_SNOW, 12, 28, "Snowglobe puffer", "Shake gently. There's a tiny village in there!", "Under the ice on Mirror Lake, while it's snowing."},
    [TOAST_FISH] = {HOT_WATER, ANY_TIME, 12, 26, "Toast fish", "Done on both sides. It always lands butter down.", "In the hot spring at Emberfall. Crunchy."},
    [KETTLE_COD] = {HOT_WATER, AT_DAWN, 24, 48, "Kettle cod", "It whistles when it's ready. It's ready.", "In the hot spring at Emberfall, before breakfast."},
    [LANTERN_GUPPY] = {QUIET_WATER, ANY_TIME, 5, 12, "Lantern guppy", "It was reading. It'd like you to hurry up.", "In the quiet lake in the Underdeep. Look for a light."},
    [NOBODY_FISH] = {QUIET_WATER, AT_NIGHT, 20, 40, "Nobody fish", "There's nothing on the hook. It's wriggling.", "In the Underdeep, late at night. There's nobody there."},
    [MIRROR_MULLET] = {GLASS_WATER, ANY_TIME, 18, 36, "Mirror mullet", "It looks just like you. It's pulling a face.", "Off the Glass Coast. Smile at it."},
    [TOMORROW_TROUT] = {GLASS_WATER, AT_DAWN, 24, 50, "Tomorrow trout", "You catch it tomorrow. It's very good about it.", "Off the Glass Coast, very early. Or possibly late."},
    [SLIPPER_EEL] = {STEP_WATER, AT_NIGHT, 44, 96, "Slipper eel", "One tartan slipper. It'd like the stairs quiet, please.", "On the red steps, after dark. It's come down for a biscuit."},
    [GOT_AWAY] = {-1, LAST_OF_ALL, 90, 127, "The One That Got Away", "It's THIS big! And this time, somebody saw.", "It could be anywhere. It's waiting till you've met all the others."}};

int fishBest(const Save *p, int kind) {
    if (kind < OLD_FISH)
        return catchBest(p, kind);
    int k = kind - OLD_FISH;
    return p->shoal[k / 4] >> k % 4 * 7 & 127;
}
int fishKnown(const Save *p) {
    int n = 0;
    for (int k = 0; k < FISH_KINDS; k++)
        n += fishBest(p, k) > 0;
    return n;
}
static int hourNow(const Save *p) {
    return (6 + p->clock / (60 * MINUTE_TICKS)) % 24;
}
// Outdoors it goes by the sky. It's always the right weather for somebody.
bool bitesNow(const Save *p, int kind) {
    Weather w = weatherAt(p);
    int h = hourNow(p);
    switch (fishes[kind].when) {
    case IN_RAIN:
        return w.rain > .15f;
    case IN_SNOW:
        return w.snow > .15f;
    case IN_FOG:
        return w.fog > .3f;
    case IN_WIND:
        return w.wind > .6f;
    case AT_NIGHT:
        return h >= 20 || h < 5;
    case AT_DAWN:
        return h >= 5 && h < 9;
    case LAST_OF_ALL:
        return fishKnown(p) - (fishBest(p, GOT_AWAY) > 0) == FISH_KINDS - 1;
    default:
        return true;
    }
}
// One you haven't met comes up every other time. After that they take turns.
int whoBites(const Save *p, int water, unsigned roll) {
    int plain = -1, fresh[FISH_KINDS], old[FISH_KINDS], n = 0, m = 0;
    for (int k = 0; k < FISH_KINDS; k++) {
        const Fish *f = fishes + k;
        if (f->water != water && f->water >= 0)
            continue;
        if (f->when == ANY_TIME) {
            plain = k;
            continue;
        }
        if (!(p->tackle & MET_FATHOM) || !bitesNow(p, k))
            continue;
        if (fishBest(p, k))
            old[m++] = k;
        else
            fresh[n++] = k;
    }
    roll ^= roll >> 13;
    if (n && roll & 1)
        return fresh[roll / 2 % n];
    if (m && roll / 2 % 3 == 0)
        return old[roll / 6 % m];
    return plain;
}
static int daysTill(const Save *p, int when) {
    return when == IN_RAIN ? daysUntil(p, SKY_SHOWER) : when == IN_FOG ? daysUntil(p, SKY_FOG) : when == IN_WIND ? daysUntil(p, SKY_BLOW) : when == IN_SNOW ? daysUntil(p, SKY_PASS_SNOW) : 0;
}
// The easiest one left: somewhere you can get to, and the soonest sky.
int fishNext(const Save *p) {
    int best = -1, soon = 1000;
    for (int k = 0; k < FISH_KINDS - 1; k++) {
        int w = fishes[k].water;
        if (fishBest(p, k))
            continue;
        int cost = daysTill(p, fishes[k].when) * 4 + (fishes[k].when >= AT_NIGHT && !bitesNow(p, k)) * 2 + (fishes[k].when != ANY_TIME);
        if (!waterReached(p, w))
            cost += 200;
        if (cost < soon) {
            soon = cost;
            best = k;
        }
    }
    return best >= 0 ? best : fishBest(p, GOT_AWAY) ? -1 : GOT_AWAY;
}
const char *fishWhen(const Save *p, int kind, char *line, int size) {
    int days = daysTill(p, fishes[kind].when);
    static const char *const now[] = {"Any time", "When it rains", "When it snows", "On a foggy day", "On a windy day", "Between eight at night and five", "Between five and nine in the morning", "When you've met the other nineteen"};
    if (days > 1)
        snprintf(line, size, "%s. Try in %d days", now[fishes[kind].when], days);
    else
        snprintf(line, size, "%s%s", now[fishes[kind].when], days == 1 ? ". Try tomorrow" : bitesNow(p, kind) && fishes[kind].when != ANY_TIME ? ". That's now!" : "");
    return line;
}
int fishPrize(int kind) {
    return kind == GOT_AWAY ? 40 : kind >= OLD_FISH && kind < FISH_KINDS ? 4 : 0;
}
_Static_assert(4 * (NEW_FISH - 1) + 40 <= 127, "First catches must fit the keeper's purse");

bool validFish(const Save *p) {
    if (p->tackle & ~(unsigned)FATHOM_BITS || (p->tackle && !(p->tackle & MET_FATHOM)))
        return false;
    unsigned earned = 0;
    for (int k = OLD_FISH; k < FISH_KINDS; k++) {
        int best = fishBest(p, k);
        if (best)
            earned += fishPrize(k);
        if (best && (best < fishes[k].low || best > fishes[k].high || !(p->tackle & MET_FATHOM)))
            return false;
    }
    if (p->fishPay > earned)
        return false;
    for (int i = 0; i < FISH_WORDS; i++)
        if (p->shoal[i] >> (i == NEW_FISH / 4 ? NEW_FISH % 4 * 7 : 28))
            return false;
    return !((p->tackle & OWNS_FLOAT && fishKnown(p) < FLOAT_AT) || (p->tackle & OWNS_GOLD_ROD && (fishKnown(p) < FISH_KINDS || !(p->tackle & OWNS_FLOAT))));
}

static const int waterStop[WATERS] = {[BELL_WATER] = MAP_BELLWATER, [ICE_WATER] = MAP_SPINE, [QUAY_WATER] = MAP_MARCH, [STEP_WATER] = MAP_MARCH,
                                      [HOT_WATER] = MAP_EMBER, [QUIET_WATER] = MAP_HUSHWATER, [GLASS_WATER] = MAP_COAST};
bool waterReached(const Save *p, int water) {
    if (water == RIVER || water == SALT_WATER)
        return true;
    if (water == QUAY_WATER || water == STEP_WATER)
        return p->march & (water == QUAY_WATER ? ROW_SET : MARKET_SET);
    return beenTo(p, waterStop[water]);
}
bool tackleOpen(const Save *p, int site) {
    return site != FISH_SPOT + GLASS_WATER - BELL_WATER || coastOpen(p, COAST_OUT);
}
// It's a kinder reel, if you've met everybody
float reelWidth(const Game *g) {
    return hookWidth(g->opt.mode) * (g->p.tackle & OWNS_GOLD_ROD ? 1.35f : 1);
}
void landed(Game *g) {
    Save *p = &g->p;
    Rod *r = &g->rod;
    int k = r->kind - OLD_FISH, best = fishBest(p, r->kind);
    r->fresh = !best;
    if (r->size > best) {
        r->record = true;
        p->shoal[k / 4] = (p->shoal[k / 4] & ~(127u << k % 4 * 7)) | (unsigned)r->size << k % 4 * 7;
    }
    if (r->fresh) {
        bool legend = r->kind == GOT_AWAY;
        gainExperience(p, legend ? 60 : 10);
        setAside(g, &p->fishPay, fishPrize(r->kind));
    } else if (r->record)
        train(g, EXPLORING, 3);
    p->catchWait = 240;
    g->save = 1;
}
void openFishBook(Game *g) {
    int next = fishNext(&g->p);
    g->page = FISH_BOOK;
    g->row = next < 0 ? 0 : next;
    g->notice = 0;
    g->sound = RUSTLE;
}
void fishBookInput(Game *g, unsigned h) {
    if (!h)
        return;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h & (UP | DOWN)) {
        g->row = (g->row + (h & UP ? FISH_KINDS - 1 : 1)) % FISH_KINDS;
        g->notice = 0;
        g->sound = UI;
    } else if (h & (LEFT | RIGHT | L | R)) {
        g->row = (g->row + FISH_KINDS / 2) % FISH_KINDS;
        g->notice = 0;
        g->sound = UI;
    } else if (h & A) {
        int w = fishes[g->row].water;
        if (w < 0)
            note(g, "It could be anywhere at all");
        else if (!waterReached(&g->p, w))
            note(g, "You haven't found the way there yet");
        else {
            markSpot(g, w == RIVER ? FISH : w == QUAY_WATER ? QUAY_LINE : w == STEP_WATER ? STEP_LINE : FISH_SPOT + w - BELL_WATER);
            g->page = PLAY;
            g->row = 0;
        }
    }
}
static const char *fathom(Game *g) {
    Save *p = &g->p;
    static char line[200];
    int n = fishKnown(p), next = fishNext(p);
    if (!(p->tackle & MET_FATHOM)) {
        p->tackle |= MET_FATHOM;
        g->save = 1;
        g->sound = CHIME;
        note(g, "A fish book, with twenty pages");
        return "Fathom. Forty years I've fished here, and never caught one. I like the sitting. YOU catch them, and I'll write it down. There are twenty kinds!";
    }
    if (n >= FLOAT_AT && !(p->tackle & OWNS_FLOAT)) {
        p->tackle |= OWNS_FLOAT;
        int beforeXP = p->xp, beforeGold = p->gold;
        gainExperience(p, 40);
        g->save = 1;
        g->sound = TRUE_NOTE;
        earningsNote(g, "Fathom's patient float", beforeXP, beforeGold);
        return "Ten kinds! Take my float. It's very patient, so the fish aren't. They'll come sooner. I shan't need it. I took the hook off in the first year.";
    }
    if (n == FISH_KINDS && !(p->tackle & OWNS_GOLD_ROD)) {
        p->tackle |= OWNS_GOLD_ROD;
        int beforeXP = p->xp, beforeGold = p->gold;
        gainExperience(p, 120);
        g->save = 1;
        g->sound = TRUE_NOTE;
        earningsNote(g, "The golden rod", beforeXP, beforeGold);
        return "All twenty. Even THAT one! I've told people about it for forty years, and nobody believed me. Here's my golden rod. I'm going to sit down.";
    }
    // A full purse never gets in the way of the float, rod or next clue.
    if (p->fishPay) {
        int paid = collectPrize(g, &p->fishPay);
        if (paid) {
            if (p->fishPay)
                snprintf(line, sizeof line, "There's %d from the fish book. Another %u in my tin. Come back when you've room.", paid, p->fishPay);
            else
                snprintf(line, sizeof line, "Found a coin in my worm tin once. Now I keep two tins. Here's the last of your fishing money. %d coin%s.", paid, paid == 1 ? "" : "s");
            return line;
        }
    }
    if (n == FISH_KINDS)
        return "I went to see your tank. I sat in front of it all afternoon and didn't catch a thing. Best day's fishing I've ever had.";
    if (next == GOT_AWAY)
        return "Nineteen! There's only one left. It's THIS big. No, bigger. It could be in any water, and it knows about you by now. Good luck.";
    if (p->year & YEAR_TURNS && (g->turning.said = !g->turning.said)) { // One thing, and then the other
        int fat[FISH_KINDS], m = 0;
        for (int k = 0; k < FISH_KINDS - 1; k++)
            if (plump(p, k) && fishBest(p, k))
                fat[m++] = k;
        if (m) {
            int k = fat[p->sunrises % m];
            snprintf(line, sizeof line, "It's %s, so the %s has been eating. They're never bigger. Yours was %d cm. I'd have another go, if I was a person who had goes.", seasonNames[seasonOf(p)], fishes[k].name, fishBest(p, k));
            return line;
        }
    }
    snprintf(line, sizeof line, "%d of 20 in the book. Next, try for the %s. %s", n, fishes[next].name, fishes[next].hint);
    return line;
}
const char *tackleVisit(Game *g, int site) {
    if (site == FATHOM)
        return fathom(g);
    if (site == FISH_TANK) {
        openFishBook(g);
        return NULL;
    }
    if (!(g->p.tackle & MET_FATHOM))
        return "A stool, a tin of worms and a sign. THIS STOOL IS FATHOM'S. THE WORMS AREN'T FOR EATING. ASK ME, BY THE RIVER IN BRINDLEWICK.";
    castAt(g, BELL_WATER + site - FISH_SPOT);
    return NULL;
}
