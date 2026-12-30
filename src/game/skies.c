#include "game.h"
#include "earnings.h"
#include "mixer.h"

#define TUNE_NAME(id, name) name,
const char *const tuneNames[THEMES] = {TUNES(TUNE_NAME)};
#undef TUNE_NAME
const char *const skyNames[SKIES] = {"a good shower", "a rainbow", "far-off thunder", "a fog", "a proper wind", "snow in the village", "snow on the White Spine"};

int skiesSeen(const Save *p) {
    return __builtin_popcount(p->skies & (MET_IZZY - 1));
}
int snowRolled(const Save *p) {
    return p->skies >> SNOW_ROLLED & 3;
}
int snowmen(const Save *p) {
    return p->skies >> SNOWMEN & 15;
}
int tunesHeard(const Save *p) {
    int n = 0;
    for (int i = 0; i < TUNE_WORDS; i++)
        n += __builtin_popcount(p->heardTunes[i]);
    return n;
}
bool tuneHeard(const Save *p, int k) {
    return (unsigned)k < THEMES && p->heardTunes[k / 32] >> k % 32 & 1;
}
bool tunesWritten(int word, unsigned heard) { // None that nobody has written yet
    return (unsigned)word < TUNE_WORDS && !(heard & ~catalogueMask(THEMES, word));
}
bool knownTunes(const unsigned *heard) {
    // Saved by number. If one of these moves, everybody's tunes turn into other tunes.
    _Static_assert(M_TITLE == 0 && M_HICCUPS == 67 && M_COMEIN == 70 && M_ONETWOTHREE == 73 && M_BUNNYHOP == 76 && M_SHHH == 79 && M_TIPTOP == 80 && M_LONGROAD == 82 && M_SMALLCLASS == 84 && M_SITSTILL == 85 && M_ROUNDWEGO == 86 && M_FOLDED == 87 && M_CROSS == 88 && M_ELEPHANTS == 89 && M_REEDLOFT == 90 && M_OFFDUTY == 91 && M_HANDS == 92 && M_SNAPLOCK == 93 && M_BARLEYKEY == 94 && M_CROSSSTEP == 95 && M_WESTLIGHT == 96 && M_ISEL == 97 && M_MOONBOARD == 98 && M_PADDED == 99 && M_PULL == 100 && M_ONEBOOT == 101 && M_WEIGHER == 102 && M_FOURTHSEAT == 103 && M_BELOWGLASS == 104 && M_RATTLEFIN == 105 && M_BACKTOSHOW == 106 && M_SEEDGLASS == 107 && M_NAUTILUS == 108 && M_WILLOWS == 109 && M_BUTTONROW == 110 && M_OFFING == 111 && M_MOTHBEND == 112 && M_TAMBOUR == 113 && M_TWOGLOVES == 114 && M_FREETICK == 115 && M_TIDEHOUSE == 116 && M_ALLHANDS == 117 && M_LONGSTRIDE == 118 && M_TWOKEEPERS == 119 && M_ONEBEHIND == 120 && M_TWOENDS == 121 && M_PEARLEAF == 122 && M_LARKLOAF == 123 && M_INWARD == 124 && M_REDWAX == 125 && M_GREYMILE == 126 && M_HALFTEETH == 127 && M_SILENTREED == 128 && M_TONGUETIED == 129 && M_SUNONLEAD == 130 && M_READOUT == 131 && M_MATCHSTICK == 132 && M_SECONDARM == 133 && M_LINETENDER == 134 && M_WAITABELL == 135 && M_ONEGLOVE == 136 && M_THROUGHLEAD == 137 && M_LINENPART == 138 && M_KNUCKLES == 139 && M_HOTCUP == 140, "new ones go on the end");
    for (int i = 0; i < TUNE_WORDS; i++)
        if (!tunesWritten(i, heard[i]))
            return false;
    return true;
}
bool validSkies(const Save *p) {
    if (p->skies & ~(unsigned)SKIES_BITS || !knownTunes(p->heardTunes) || (unsigned)p->boxTune > THEMES)
        return false;
    if (p->skies & OWNS_UMBRELLA && (skiesSeen(p) < SKIES || !(p->skies & MET_IZZY)))
        return false;
    return (!(p->skies & SHUT_UMBRELLA) || p->skies & OWNS_UMBRELLA) && (!p->boxTune || tuneHeard(p, p->boxTune - 1));
}
bool skyOpen(const Save *p, int site) {
    return site != SNOW_HEAP || (p->area == FIELD && snowAtHeap(p));
}
void skyMorning(Save *p) {
    p->skies &= ~(3u << SNOW_ROLLED); // He had to go. He'll be back.
}

// What it's going to do, and the hen's way of saying so. The pass and the
// village keep the same calendar, so one answer does for both.
static const char *truth(const Save *p, int days) {
    int sunrise = p->sunrises + days;
    bool winter = seasonIn(p, days) == WINTER;
    switch (dayInMind(sunrise)) {
    case DAY_WINDY:
        return "a proper wind";
    case DAY_SNOWY:
        return "SNOW in the village";
    case DAY_FOGGY:
        return "fog till dinner time";
    }
    if (winter)
        return "SNOW, and then some more";
    return sunrise % 5 == 0 ? "rain at about one" : sunrise % 5 == 1 ? "rain and rumbles at tea time" : sunrise % 5 == 2 ? "rain in the morning" : "rain and rumbles at bedtime";
}
static const char *when(int days, char *room, size_t n) {
    if (days == NEVER_YET)
        return "not while that wedge is in";
    if (days == 0)
        return "today";
    if (days == 1)
        return "tomorrow";
    snprintf(room, n, "in %d days", days);
    return room;
}
// How many sunrises until a page of the book has a chance of turning up
int daysUntil(const Save *p, int sky) {
    for (int k = 0; k < 35; k++) {
        int d = p->sunrises + k, mind = dayInMind(d);
        bool winter = seasonIn(p, k) == WINTER, wet = !mind && !winter; // It all comes down as snow
        bool on = sky == SKY_SHOWER ? wet : sky == SKY_BOW ? wet && d % 5 < 3 : sky == SKY_RUMBLE ? wet && (d % 5 == 1 || d % 5 == 4)
                : sky == SKY_FOG ? mind == DAY_FOGGY : sky == SKY_BLOW ? mind == DAY_WINDY : sky == SKY_VILLAGE_SNOW ? mind == DAY_SNOWY || winter : mind != DAY_WINDY && mind != DAY_FOGGY;
        if (on)
            return k;
    }
    return NEVER_YET; // Somebody's put the wedge in
}
static const char *izzy(Game *g) {
    Save *p = &g->p;
    static char line[200];
    if (!(p->skies & MET_IZZY)) {
        p->skies |= MET_IZZY;
        g->save = 1;
        g->sound = CHIME;
        return "Izzy Barr, weather! Hot and sunny all week, I'm sure of it. That's Barometer. She's a hen. She disagrees, and she's never been wrong. It's awful.";
    }
    if (skiesSeen(p) == SKIES && !(p->skies & OWNS_UMBRELLA)) {
        p->skies |= OWNS_UMBRELLA;
        int beforeXP = p->xp, beforeGold = p->gold;
        gainExperience(p, 90);
        g->save = 1;
        g->sound = TRUE_NOTE;
        earningsNote(g, "Izzy's second-best umbrella", beforeXP, beforeGold);
        return "All seven skies! My book's FULL! Have my second-best umbrella. It pops up by itself when it rains, so your hands are free. The best one blew away.";
    }
    if (p->skies & OWNS_UMBRELLA) {
        p->skies ^= SHUT_UMBRELLA;
        g->save = 1;
        g->sound = RUSTLE;
        return p->skies & SHUT_UMBRELLA ? "You'd like to get wet? I'll do up the button, then. Come back if you change your mind. Dry socks are on the line."
                                        : "Button undone! It'll pop up the next time it rains. Which it won't. I've got a very good feeling about today.";
    }
    int want = -1, soon = 999;
    for (int k = 0; k < SKIES; k++)
        if (!(p->skies & 1u << k) && daysUntil(p, k) < soon) {
            want = k;
            soon = daysUntil(p, k);
        }
    char room[24];
    snprintf(line, sizeof line, "%d of 7 skies in my book! Just stand under one, and it counts. Next, I'd like %s. Barometer thinks %s. I think sunshine. We'll see.", skiesSeen(p), skyNames[want],
             when(soon, room, sizeof room));
    return line;
}
static const char *hen(Game *g) {
    static char line[200];
    static const char *const ways[] = {"She sits down flat", "She faces backwards", "She stands on one leg", "She shuts both eyes"};
    int mind = dayInMind(g->p.sunrises), next = dayInMind(g->p.sunrises + 1);
    g->sound = SOFT_COO;
    g->skies.hop = 40;
    snprintf(line, sizeof line, "%s. That's %s, today. Then %s. That's %s, tomorrow.", ways[mind], truth(&g->p, 0),
             next == DAY_SHOWERY ? mind ? "she sits down flat" : "she wriggles" : next == DAY_WINDY ? "she turns her back" : next == DAY_SNOWY ? "she lifts a leg" : "she shuts her eyes", truth(&g->p, 1));
    return line;
}
static const char *rollSnow(Game *g) {
    Save *p = &g->p;
    int k = snowRolled(p);
    if (k == FULL_SNOWMAN) {
        static const char *const chat[] = {"He's a very good listener.", "He says that it's a lovely day for it.", "He hasn't blinked once. You tried.", "You ask him if he's cold. He thinks that's very funny."};
        return chat[g->tick / 7 % COUNT(chat)];
    }
    p->skies += 1u << SNOW_ROLLED;
    g->save = 1;
    g->sound = k == 2 ? BELL : RUSTLE;
    if (k < 2) {
        note(g, k ? "Heave! Two snowballs, one on the other" : "One very big snowball");
        return NULL;
    }
    int xp = p->xp;
    if (snowmen(p) < 15)
        p->skies += 1u << SNOWMEN;
    gainExperience(p, 15);
    char line[80];
    snprintf(line, sizeof line, "He's got a hat! Snowman number %d", snowmen(p));
    appendEarnings(line, sizeof line, p->xp - xp, 0);
    note(g, line);
    return NULL;
}
// A resolved visit can outlive the chance to hear its music, particularly
// with an older traveler. Let the box play the missing parts on request.
// Leave the collection and the current tune alone until the player winds it.
static int missingAir(const Save *p) {
    if (plugSettled(p) && !tuneHeard(p, M_HICCUPS))
        return M_HICCUPS;
    if (windSettled(p) && !tuneHeard(p, M_COMEIN))
        return M_COMEIN;
    if (chandelierSettled(p) && !tuneHeard(p, M_ONETWOTHREE))
        return M_ONETWOTHREE;
    if (bunnySettled(p) && !tuneHeard(p, M_BUNNYHOP))
        return M_BUNNYHOP;
    if ((p->skyful & HID_WELL) && !tuneHeard(p, M_HEREICOME))
        return M_HEREICOME;
    if (shushSettled(p) && !tuneHeard(p, M_SHHH))
        return M_SHHH;
    return -1;
}
static void rememberTune(Save *p, int tune) {
    p->heardTunes[tune / 32] |= 1u << tune % 32;
}
static const char *windBox(Game *g) {
    Save *p = &g->p;
    int tune = missingAir(p), at = p->boxTune;
    if (tune >= 0) {
        rememberTune(p, tune);
        at = tune + 1;
    } else {
        do
            at = (at + 1) % (THEMES + 1);
        while (at && !tuneHeard(p, at - 1));
    }
    if (p->boxTune == at) {
        note(g, "It only plays tunes that you've heard");
        return NULL;
    }
    p->boxTune = at;
    g->save = 1;
    g->sound = CHIME;
    char line[96];
    if (tune >= 0)
        snprintf(line, sizeof line, "Found a tune!   /   %s", tuneNames[tune]);
    else if (at)
        snprintf(line, sizeof line, "%s   /   %d of %d tunes", tuneNames[at - 1], tunesHeard(p), THEMES);
    else
        snprintf(line, sizeof line, "Wound down. Back to the usual tunes");
    note(g, line);
    return NULL;
}
// A good seat, and somebody to sit with. It lasts until the weather does
// something, or until tomorrow.
static bool doing(const Save *p) {
    Weather w = weatherAt(p);
    return w.rain > .6f || w.bow > .6f || w.fog > .6f || w.snow > .5f || (w.wind > .8f && w.rain < .1f);
}
static const char *waitAWhile(Game *g) {
    Save *p = &g->p;
    if (g->fight.conflict)
        return "Not just now. There's somebody cross about.";
    bool was = doing(p), came = false;
    while (!came && p->clock + 5 * MINUTE_TICKS < DAY_TICKS) {
        passTime(p, 5 * MINUTE_TICKS);
        came = doing(p) && !was;
        was = doing(p);
    }
    if (!came)
        passTime(p, DAY_TICKS - p->clock);
    updateNeighbors(g, true); // Everybody else's morning went by as well
    placeWildlife(g);
    walkHart(g, true);
    tendFlock(g, true);
    g->save = 1;
    g->sound = came ? SOFT_COO : BELL;
    g->skies.hop = came ? 60 : 0;
    note(g, came ? "Barometer fluffs up. Here it comes!" : "You both nod off. It's tomorrow!");
    return NULL;
}
const char *skyVisit(Game *g, int site) {
    if (site == WEATHER_SEAT)
        return waitAWhile(g);
    return site == IZZY_BARR ? izzy(g) : site == WEATHER_HEN ? hen(g) : site == SNOW_HEAP ? rollSnow(g) : windBox(g);
}
// The musical box plays all over the cottage, and nowhere else.
int homeTune(const Save *p, int usual) {
    return p->boxTune ? p->boxTune - 1 : usual;
}
bool umbrellaUp(const Game *g) {
    return (g->p.skies & (OWNS_UMBRELLA | SHUT_UMBRELLA)) == OWNS_UMBRELLA && weatherAt(&g->p).rain > .12f;
}

static bool sees(const Save *p, const Weather *w, int sky) {
    switch (sky) {
    case SKY_SHOWER:
        return w->rain > .5f;
    case SKY_BOW:
        return w->bow > .4f;
    case SKY_FOG:
        return w->fog > .5f;
    case SKY_BLOW:
        return p->area == FIELD && w->wind > .7f && w->rain < .1f && !w->snow;
    case SKY_VILLAGE_SNOW:
        return p->area == FIELD && w->snow > .4f;
    case SKY_PASS_SNOW:
        return p->area == SPINE && w->snow > .4f;
    }
    return false;
}
static void bookIt(Game *g, int sky) {
    Save *p = &g->p;
    if (p->skies & 1u << sky || (g->notice && p->skies & MET_IZZY))
        return;
    static const char *const said[SKIES] = {"Rain!", "A rainbow!", "Far-off thunder! It's miles away", "Fog! The birds won't see you coming", "Hold on to your hat!", "It's SNOWING in the village!", "Snow on the White Spine!"};
    p->skies |= 1u << sky;
    if (!(p->skies & MET_IZZY)) // She'll be very pleased when she hears
        return;
    g->save = 1;
    if (!g->sound)
        g->sound = CHIME;
    char line[100];
    snprintf(line, sizeof line, "%s   /   %d of 7", said[sky], skiesSeen(p));
    note(g, line);
}
void skyTick(Game *g) {
    Save *p = &g->p;
    Skies *s = &g->skies;
    s->hop -= s->hop > 0;
    s->shake = fmaxf(0, s->shake - .003f);
    // A live fight or voyage has its own music and stops the ordinary
    // walking clock. Sample only during play, never while paused or
    // reading directions. Snow, tracks and weather still belong to PLAY.
    bool walking = g->page == PLAY;
    if ((walking ? g->tick : g->poseTime) % 120 == 0 && (walking || onActionFloor(g))) {
        int tune = listenTo(g).theme;
        if (!tuneHeard(p, tune)) {
            int before = tunesHeard(p);
            rememberTune(p, tune);
            if (setShown(p, LOST_BELLS) || p->arms & SAW_CELLAR)
                g->save |= tunesHeard(p) / 10 > before / 10;
        }
    }
    if (!walking || (!outside(p->area) && !openAir(p->area)))
        return;
    Weather w = weatherAt(p);
    // One track in deep snow, two feet at a time. The pass always has some.
    if ((w.lying > .4f || p->area == SPINE) && !p->riding && g->y <= 0 && g->moving) {
        s->walked += fminf(dist(p->x - s->wasX, p->z - s->wasZ), .3f);
        if (s->walked > .56f) {
            float side = (s->turn ^= 1) ? .13f : -.13f;
            s->step[s->steps % STEPS_KEPT].x = p->x + side * cosf(g->face);
            s->step[s->steps % STEPS_KEPT].z = p->z - side * sinf(g->face);
            s->step[s->steps % STEPS_KEPT].yaw = g->face;
            s->step[s->steps % STEPS_KEPT].area = p->area;
            s->steps++;
            s->walked = 0;
        }
    }
    s->wasX = p->x;
    s->wasZ = p->z;
    bool rumble = w.rumble > .5f && g->tick % 660 == 0;
    if (rumble && !g->sound) {
        g->sound = FAR_THUNDER;
        s->shake = 1;
    }
    if (p->area == MARCH && w.fog > .4f && g->tick % 1140 == 0 && !g->sound)
        g->sound = FOG_HORN;
    if (g->fight.conflict)
        return;
    if (g->tick % 30 == 0)
        for (int k = 0; k < SKIES; k++)
            if (k == SKY_RUMBLE ? s->shake > .05f : sees(p, &w, k))
                bookIt(g, k);
}
bool snowmanBlocks(const Save *p, int area, float x, float z, float r) {
    return area == FIELD && snowRolled(p) && dist(x - sites[SNOW_HEAP].x, z - sites[SNOW_HEAP].z) < r + .4f && dist(p->x - sites[SNOW_HEAP].x, p->z - sites[SNOW_HEAP].z) > .8f;
}
