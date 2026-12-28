#include "roadtime.h"
#include "roster.h"
#include "game.h"

// Who lives along the wardens' road, and the trail that leads to one family.
// One home for each, so a stamp in a save can only ever name that place.
const uint16_t roadDistricts[ROAD_KINDS] = {[TOAST_MOTH] = BOUGH_PATHS,
                                            [LANTERN_OWL] = WARDENS_HALL,
                                            [STAIR_OTTER] = MARCH_TOWN,
                                            [CURTSEY_BIRD] = MARCH_TOWN,
                                            [HUSHFIN] = MARCH_TOWN,
                                            [WICK_SNAIL] = SUNK_CHOIR,
                                            [PANE_FISH] = SUNK_CHOIR};
_Static_assert((int)ROAD_KINDS == (int)ROAD_PAGES &&
                   LEAF_PANEFISH - LEAF_TOAST + 1 == (int)ROAD_KINDS,
               "One stable page for each creature of the road");
const int roadHabitat[ROAD_KINDS] = {BELLBOUGH, OWLHOLD, MARCH, MARCH, MARCH,
                                    CHOIR,     CHOIR};

// Each animal has to be there to be seen. The facts only ever grow, so a
// sighting that was honest once stays valid for good.
bool roadHome(const Save *p, int kind) {
    switch (kind) {
    case TOAST_MOTH:
        return roadsLit(p) > 0;
    case LANTERN_OWL:
        return p->hold & ENTERED_HOLD;
    case STAIR_OTTER:
        return p->tracks & FOUND_HOLT;
    case CURTSEY_BIRD:
    case HUSHFIN:
        return p->march & ROW_SET;
    case WICK_SNAIL:
    case PANE_FISH:
        return p->choir & ENTERED_CHOIR;
    default:
        return false;
    }
}
// Work out the place from the clock and the traveler. The three quay animals
// have a few regular spots and use whichever is nearest.
static Point closest(const Save *p, const Point *spots, int n) {
    int best = 0;
    for (int i = 1; i < n; i++)
        if (dist(p->x - spots[i].x, p->z - spots[i].z) <
            dist(p->x - spots[best].x, p->z - spots[best].z))
            best = i;
    return spots[best];
}
Roost roadPerch(const Game *g, int kind) {
    static const Point wading[] = {{-12.3f, 19.2f}, {-20.3f, 53.2f}, {-11.4f, -12.6f}};
    static const Point school[] = {{-24.3f, 51.3f}, {-12.8f, 8.2f}};
    // On the columns of the drowned hall, and in its three channels.
    static const Point column[] = {{-6.1f, -8.42f}, {6.1f, .62f}, {-6.1f, 7.18f}};
    static const Point channel[] = {{3.6f, -7.8f}, {-3.6f, 0}, {3.6f, 7.8f}};
    const Save *p = &g->p;
    switch (kind) {
    case WICK_SNAIL:
    {
        // Each one keeps to its own side of the stone.
        Point at = closest(p, column, COUNT(column));
        return (Roost){at, 2.05f, at.z > 0 && at.z < 1 ? 0 : PI};
    }
    case PANE_FISH:
        return (Roost){closest(p, channel, COUNT(channel)), -.4f, 0};
    case TOAST_MOTH: {
        Point at = closest(p, roadPosts, roadsLit(p) ? roadsLit(p) : 1);
        float in = at.z > 15.5f ? -.9f : .9f;
        return (Roost){{at.x, at.z + in}, 2.5f, 0};
    }
    case LANTERN_OWL:
        return (Roost){{-8.95f, .1f}, 2.68f, PI * .5f};
    case STAIR_OTTER:
        return (Roost){{-11.5f, -18.7f}, .3f, 1.1f};
    case CURTSEY_BIRD:
        return (Roost){closest(p, wading, COUNT(wading)), .5f, .4f};
    default:
        return (Roost){closest(p, school, COUNT(school)), 0, 0};
    }
}

int watchingRoad(const Game *g) {
    static const float reach[ROAD_KINDS] = {7.5f, 9, 8, 9, 8.5f, 6.5f, 6.5f};
    const Save *p = &g->p;
    if (g->moving || g->y || g->fight.conflict || g->attack || g->dodge || p->riding ||
        drawing(g) || g->page != PLAY)
        return -1;
    int match = -1;
    float near = 100;
    unsigned animals = roster(p->area)->animals;
    while (animals) {
        int k = takeFirst(&animals);
        if (!roadHome(p, k))
            continue;
        // The whole school is down out of sight while the bell sounds.
        if (k == HUSHFIN && marchBell(g->tick) > 0)
            continue;
        Roost h = roadPerch(g, k);
        float x = h.at.x - p->x, z = h.at.z - p->z, d = dist(x, z);
        if (d > reach[k] || d > near || d < .4f || x * sinf(p->yaw) + z * cosf(p->yaw) < .84f * d)
            continue;
        // Nobody can see a snail through a column.
        if (k == WICK_SNAIL && z * cosf(h.yaw) > .1f * d)
            continue;
        near = d;
        match = k;
    }
    return match;
}

// The same short, still look that finds the small wings. True while one of
// these animals has the traveler's attention, so the flowers wait their turn.
bool studyRoad(Game *g, Cmd c) {
    static const char *const hello[ROAD_KINDS] = {
        "Toast moth!   Hold L1 for a closer look", "That owl blinked!   Hold L1 for a closer look",
        "Stair otter!   Hold L1 for a closer look",
        "Curtsey bird!   Hold L1 for a closer look", "Hushfins!   Hold L1 for a closer look",
        "Wick snail!   Hold L1 for a closer look", "Pane fish!   Hold L1 for a closer look"};
    static const int voice[ROAD_KINDS] = {MOTH_TICK, OWL_WHIRR, OTTER_CHIRP, CURTSEY_PIPE,
                                          HUSH_PLOP, MOTH_TICK, HUSH_PLOP};
    Wildlife *w = &g->wild;
    Save *p = &g->p;
    w->road = 0;
    int area = p->area;
    if (area != BELLBOUGH && area != OWLHOLD && area != MARCH && area != CHOIR && area != CRYPT)
        return false;
    int k = watchingRoad(g);
    if (k < 0)
        return false;
    bool looking = (c.held & L) && !(c.hit & A);
    int key = -1 - k;
    if (w->spray != key) {
        w->spray = key;
        w->still = 0;
    }
    w->glass = 0;
    if (looking)
        w->road = k + 1;
    if (w->still >= FLOWER_STUDY)
        return true;
    ++w->still;
    int page = LEAF_TOAST + k;
    if (w->still == 26) {
        if (!g->sound)
            g->sound = voice[k];
        if (!p->roadLife[k]) {
            int minute = localMinute(p);
            unsigned v = roadDistricts[k];
            if (roadNight(minute))
                v |= DUSK_NOTED;
            if (outside(area) && weatherAt(p).rain > .25f)
                v |= RAIN_NOTED;
            p->roadLife[k] = (uint16_t)v;
            p->latestNote = page + 1;
            g->leafStage[page] = PICTURE;
            g->save = 1;
        }
        if (storyGuide(g) && !g->notice && !w->road && !(p->roadLife[k] & ACTION_NOTED))
            note(g, hello[k]);
    }
    if (w->still == FLOWER_STUDY && !(p->roadLife[k] & ACTION_NOTED)) {
        p->roadLife[k] |= ACTION_NOTED;
        p->latestNote = page + 1;
        g->leafStage[page] = FIELD_NOTE;
        g->save = 1;
        if (!g->sound)
            g->sound = RUSTLE;
        if (!g->notice)
            note(g, "Field note!   Skills / X / Up");
    }
    return true;
}

const Water waters[WATERS] = {
    [RIVER] = {TROUT, 18, 58, "Minnow bend", "Trout", "Trout", "Wait for the splash",
               "Beautiful catch!"},
    [QUAY_WATER] = {HUSHFIN_FISH, 12, 34, "Cup house quay", "Hushfin", "Hushfins",
                    "They hide when the bell rings", "Quiet as a whisper!"},
    [STEP_WATER] = {STAIR_EEL, 40, 90, "The red steps", "Stair eel", "Eels",
                    "Back down the stairs it went", "What a long one!"},
    [BELL_WATER] = {NO_ITEM, 0, 0, "Below the mill", "", "", "It's gone round again.", ""},
    [SALT_WATER] = {NO_ITEM, 0, 0, "Saltwake beach", "", "", "Off it went. It waved.", ""},
    [ICE_WATER] = {NO_ITEM, 0, 0, "Mirror Lake", "", "", "It's gone to warm up.", ""},
    [HOT_WATER] = {NO_ITEM, 0, 0, "Emberfall spring", "", "", "Too hot to hold!", ""},
    [QUIET_WATER] = {NO_ITEM, 0, 0, "The quiet lake", "", "", "Shh. It's gone back to its book.", ""},
    [GLASS_WATER] = {NO_ITEM, 0, 0, "The Glass Coast", "", "", "You nearly had yourself, there.", ""}};
int catchCount(const Save *p, int water) {
    return water == RIVER ? p->catches : water <= STEP_WATER ? p->marchCatch[water - 1] : 0;
}
int catchBest(const Save *p, int water) {
    return water == RIVER ? p->longest : water <= STEP_WATER ? p->marchBest[water - 1] : 0;
}

// Five prints between the first lamp post and the old slipway. The order of
// the pages is the order of the walk, and each asks only what it can show.
const TrackPage trackPages[PRINTS_READ] = {
    {TRACK_POST,
     READ_POST,
     WAY_EAST,
     DAYS_AGO,
     1,
     {{ASK_WHO, 1, {WOLF_PAW, WEB_FOOT, SMALL_BOOT}, "Who stood under this lamp?",
       "Five round toes with skin between them. Webbed! Somebody who swims.",
       "Look between the toes. Is there anything there?"},
      {ASK_WAY, WAY_EAST, {0}, "Which way did they go?",
       "Toes point the way. East, towards the fort.", "Toes go first. Heels come after."}},
     "Webbed feet, going east   /   Look by the den"},
    {TRACK_TURN,
     READ_BEND,
     WAY_EAST,
     LAST_NIGHT,
     3,
     {{ASK_COUNT, 1, {2, 3, 4}, "How many walked here together?",
       "One big and two small. It was never a thief on tiptoe. It's somebody with children.",
       "Count the different sizes, and then count the lines."},
      {ASK_AGE, LAST_NIGHT, {0}, "When were they here?",
       "The edges are dry but still sharp. No leaves in them yet. Last night.",
       "Fresh prints shine. Old ones crumble and fill up with leaves."}},
     "A family, last night   /   Look inside the fort"},
    {TRACK_HALL,
     READ_HALL,
     WAY_EAST,
     JUST_NOW,
     3,
     {{ASK_AGE, JUST_NOW, {0}, "How old are these?",
       "Still wet! They came through while Brock was counting stitches.",
       "Touch one. Is your finger dry?"},
      {ASK_WHO, 2, {SMALL_BOOT, WOLF_PAW, WEB_FOOT}, "Is it the same animal?",
       "The same five toes, and the same skin between them. In one door and out the other.",
       "Hold it up against the first drawing."}},
     "Wet prints to the east doors   /   Look in the March"},
    {TRACK_ROW,
     READ_ROW,
     WAY_EAST,
     LAST_NIGHT,
     4,
     {{ASK_WHO, 0, {BIRD_TOES, WEB_FOOT, WOLF_PAW}, "Who walked over the top of them?",
       "Three long toes. A curtsey bird, going about its morning.",
       "These came later. Look at the thin ones on top."},
      {ASK_COUNT, 2, {2, 3, 4}, "How many otters, now?",
       "Four! The smallest one was being carried until here.",
       "Leave the bird out of it. Count the webbed ones."}},
     "Four otters, going east   /   Look past the market"},
    {TRACK_STAIR,
     READ_STAIR,
     WAY_SOUTH,
     JUST_NOW,
     4,
     {{ASK_WAY, WAY_SOUTH, {0}, "Which way is home?",
       "South, down to the old slipway. There are drips of lamp oil all the way.",
       "Toes first. Follow the drips."},
      {ASK_AGE, JUST_NOW, {0}, "Are they close?",
       "The water in this one is still moving. Walk softly.",
       "Look at the puddle in the biggest one."}},
     "They're home   /   Look by the slipway"}};
int trackChoices(const TrackQuestion *q) {
    return q->kind == ASK_WAY ? 4 : 3;
}

// Somebody's evening, from the lamp posts to the slipway.
const PrintLine printLines[PRINT_LINES] = {
    {BELLBOUGH, READ_GAP, 3, {{33.4f, 17}, {33, 18}, {32.2f, 18.6f}}},
    {BELLBOUGH, READ_POST, 5, {{32.2f, 18.6f}, {34, 16.6f}, {38, 15.5f}, {42, 16.6f}, {45, 17.4f}}},
    {BELLBOUGH, READ_BEND, 3, {{45, 17.4f}, {46.6f, 16.4f}, {48.2f, 15.6f}}},
    {OWLHOLD, READ_BEND, 5, {{.4f, -11.6f}, {2.6f, -7}, {3.4f, 1}, {4.4f, 7.4f}, {8.8f, 8.6f}}},
    {MARCH, READ_HALL, 4, {{-49.5f, 16.4f}, {-44, 15.2f}, {-38.4f, 17}, {-31, 16.2f}}},
    {MARCH, READ_ROW, 6, {{-13, 16}, {-6, 14}, {-5, 8}, {-2.2f, 1}, {-7.4f, -9}, {-9.6f, -16}}}};

int nextPrint(const Save *p) {
    if (!(p->tracks & READ_GAP))
        return -1;
    for (int i = 0; i < PRINTS_READ; i++)
        if (!(p->tracks & trackPages[i].fact))
            return i;
    return -1;
}
// A print is only a mark in the mud until somebody has a reason to look.
bool trackSiteOpen(const Save *p, int site) {
    for (int i = 0; i < PRINTS_READ; i++)
        if (trackPages[i].site == site)
            return (p->tracks & trackPages[i].fact) || nextPrint(p) == i;
    if (site == HOLT)
        return p->tracks & READ_STAIR;
    if (site == DOTS_LOG)
        return p->hold & OWL_BADGE;
    if (site == QUAY_LINE)
        return p->march & ROW_SET;
    return true;
}

bool validTracks(const Save *p) {
    unsigned k = p->tracks;
    if (k & ~(unsigned)TRACK_BITS)
        return false;
    for (int i = 0; i < ROAD_KINDS; i++) {
        unsigned v = p->roadLife[i];
        if (v && ((v & 0x8000u) || (v & LOCALE_BITS) != roadDistricts[i] || !roadHome(p, i) ||
                  (!outside(roadHabitat[i]) && (v & RAIN_NOTED))))
            return false;
    }
    const int larder[] = {p->hushfins, p->eels, p->soup, p->storedHush, p->storedEels,
                          p->storedSoup};
    for (int i = 0; i < COUNT(larder); i++)
        if ((unsigned)larder[i] > 99)
            return false;
    // Catches need the quay they came from. Nobody sells either fish.
    static const unsigned reach[] = {ROW_SET, MARKET_SET};
    const int kept[] = {p->hushfins + p->storedHush, p->eels + p->storedEels};
    for (int i = 0; i < 2; i++) {
        const Water *w = waters + 1 + i;
        int caught = p->marchCatch[i], best = p->marchBest[i];
        if (caught < 0 || caught > 9999 || (caught ? best < w->low || best > w->high : best != 0) ||
            (caught && !(p->march & reach[i])) || (kept[i] && !caught))
            return false;
    }
    if ((p->soup || p->storedSoup) && !(p->marchCatch[0] && p->marchCatch[1]))
        return false;
    if (!k)
        return p->tracked != Q_TRACKS || hasLead(p, Q_TRACKS);
    if (!(p->hold & OWL_BADGE))
        return false;
    // One long walk. Every fact needs the one before it, and two need a place.
    static const unsigned walk[] = {READ_GAP, READ_POST,  READ_BEND,  READ_HALL, READ_ROW,
                                    READ_STAIR, FOUND_HOLT, BEEN_KIND, JUNIOR};
    for (int i = 1; i < COUNT(walk); i++)
        if ((k & walk[i]) && !(k & walk[i - 1]))
            return false;
    return !((k & HUNG_LOW) && !(k & BEEN_KIND)) &&
           !((k & READ_ROW) && !(p->march & ENTERED_MARCH)) &&
           !((k & READ_STAIR) && !(p->march & ROW_SET));
}

const Chapter *trackChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, DOTS_LOG, "Read Dot's lamp log"},
         "Dot counts the little road lamps every morning. Some mornings there are fewer than there "
         "were at night.",
         "Dot's log lies on the small desk by the bunks in Owlhold. Press A to read it."},
        {1,
         {0, TRACK_POST, "Look under the last lamp"},
         "Three lamps gone in one week. Brock says wolves. Dot says wolves don't have pockets. "
         "Somebody left prints under the last post.",
         "Take the path west from Owlhold to the last lamp post. The prints are in the mud beside "
         "it."},
        {1,
         {0, TRACK_TURN, "Follow the webbed prints east"},
         "Webbed feet! It isn't a wolf at all. The prints go back along the road towards the fort.",
         "Follow the prints on the path. There's a clear patch between the den and the fort."},
        {1,
         {0, TRACK_HALL, "Look for prints in Owlhold"},
         "One big and two small, side by side. They walked straight past the den and didn't tread "
         "on anybody.",
         "Go into the fort and walk north. Look at the stone floor in front of the east doors."},
        {1,
         {0, TRACK_ROW, "Look for prints in the March"},
         "They're still wet. In at one door and out at the other, right behind Brock's chair.",
         "Go out through the east doors. The prints are halfway along the mooring row."},
        {1,
         {0, TRACK_STAIR, "Follow the prints past the market"},
         "Four of them now. A bird has walked over the top. Nobody here minds about anybody "
         "else's feet.",
         "Cross to the market and take the walk south. The prints are by the low lamp."},
        {1,
         {0, HOLT, "Look by the old slipway"},
         "The prints are full of water and the water is still moving. There are drips of lamp oil "
         "as well.",
         "Keep going south to the end of the walk. Listen by the old slipway."},
        {1,
         {0, HOLT, "Decide about the lamps"},
         "An otter family! The water came into their house, so they moved under the slipway. The "
         "cubs won't sleep without a light.",
         "Press A at the slipway. You can let them keep the lamps or hang one there for them."},
        {1,
         {0, DOT, "Tell Dot who has the lamps"},
         "The cubs have a light to sleep by now. Dot will want to know. Dot will want to "
         "know everything.",
         "Go back up the walk, west along the mooring row and through the doors. Dot is by the "
         "road table."},
        {0,
         {0, -1, "Junior Nightwarden   /   Somebody left a light on"},
         "The gap in the log has a drawing in it now: one big otter and three small ones. Under it "
         "Dot wrote 'Nobody trod on anybody.'",
         "The warden's sash is in your outfits, and there's a print for the cottage wall. Visit "
         "the slipway any time."}};
    unsigned k = p->tracks;
    int page = 0;
    static const unsigned done[] = {READ_GAP,   READ_POST,  READ_BEND, READ_HALL, READ_ROW,
                                    READ_STAIR, FOUND_HOLT, BEEN_KIND, JUNIOR};
    while (page < COUNT(done) && (k & done[page]))
        page++;
    return pages + page;
}

// Between the March and the rest of the world there is one way through.
const Task *wardensWay(int from, int to) {
    static const Task west = {0, MARCH_OUT, "Back to Owlhold"};
    static const Task east = {0, MARCH_DOOR, "Through the east doors"};
    static const Task south = {0, HOLD_OUT, "Back to Bellbough"};
    static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
    static const Task down = {0, CHOIR_STEPS, "Down the red steps"};
    static const Task up = {0, CHOIR_OUT, "Back up the red steps"};
    static const Task stairs = {0, CRYPT_OUT, "Back up to the choir"};
    if (from == to)
        return NULL;
    if (from == CRYPT)
        return &stairs;
    if (from == CHOIR)
        return &up;
    if (from == MARCH)
        return to == CHOIR ? &down : &west;
    // A map pin in the practice yard uses the west door. The east
    // doors lead to the March, and the south door back to Bellbough.
    if (from == OWLHOLD && to == DRILL_YARD)
        return roadTo(from, to);
    if (from == OWLHOLD)
        return to == MARCH || to == CHOIR ? &east : &south;
    if (to != MARCH && to != OWLHOLD && to != CHOIR)
        return roadTo(from, to);
    return from == BELLBOUGH ? &fort : roadTo(from, BELLBOUGH);
}
const Task *trackTask(const Save *p, int quest) {
    static const Task row = {0, ROW_ROPES, "Set the mooring row to cross"};
    const Task *next = &trackChapter(p)->task;
    if (quest != Q_TRACKS || completed(p, Q_TRACKS))
        return NULL;
    const Task *way = wardensWay(p->area, sites[next->site].area);
    if (way)
        return way;
    // The last prints lie across water that needs its boats first.
    return next->site == TRACK_STAIR && !(p->march & ROW_SET) ? &row : next;
}
const char *trackHint(const Game *g, int quest) {
    const Save *p = &g->p;
    const Task *t = trackTask(p, quest);
    if (t && t->site == ROW_ROPES)
        return marchChapter(&(Save){.march = ENTERED_MARCH})->hint;
    if (t && t->site == HOLD_DOOR)
        return holdChapter(&(Save){0})->hint;
    return trackChapter(p)->hint;
}

static void readPrint(Game *g, int print) {
    g->page = TRACK_BOOK;
    g->track = (TrackPanel){.print = print};
    g->notice = 0;
    g->sound = RUSTLE;
}
const char *trackVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned before = p->tracks;
    const char *line = NULL;
    if (site == DOTS_LOG) {
        g->sound = RUSTLE;
        if (p->tracks & JUNIOR)
            return p->tracks & HUNG_LOW
                       ? "'Forty lamps. All home.' Then, in a box of its own: 'One extra, for otters. "
                         "Nobody trod on anybody.' Dot has drawn four otters, all waving."
                       : "'Forty lamps. Thirty seven here and three lent. Nobody trod on anybody.' "
                         "Dot has drawn four otters, all waving.";
        if (p->tracks & BEEN_KIND)
            return "The gap is still there. Dot has sharpened a pencil and put it ready.";
        p->tracks |= READ_GAP;
        line = before & READ_GAP
                   ? "'Forty lamps. Thirty nine. Thirty eight. Thirty seven.' Under it: 'Not "
                     "wolves. Wolves haven't got pockets.' That's underlined."
                   : "'Forty lamps. Thirty nine. Thirty eight.' Then a gap. Then, very small: 'I "
                     "counted them right. Somebody is taking them. There are feet by the last post.'";
    }
    for (int i = 0; i < PRINTS_READ; i++)
        if (trackPages[i].site == site && trackSiteOpen(p, site)) {
            if (p->tracks & trackPages[i].fact)
                return trackPages[i].question[0].right;
            readPrint(g, i);
            return NULL;
        }
    if (site == HOLT) {
        if (!(p->tracks & READ_STAIR))
            return NULL;
        g->sound = OTTER_CHIRP;
        if (p->tracks & BEEN_KIND)
            return p->tracks & HUNG_LOW
                       ? "Your lamp hangs over the holt. Three cubs lie under it in a pile. One of "
                         "them has hold of somebody else's tail."
                       : "Three small lamps, three small cubs. Their mother puts her chin on her "
                         "paws and looks at you for a while. It feels like thank you.";
        if (!(p->tracks & FOUND_HOLT)) {
            p->tracks |= FOUND_HOLT;
            leadQuest(g, Q_TRACKS);
            g->save = 1;
        }
        // Both ways of being kind are right. The choice is only which one.
        g->page = TRACK_BOOK;
        g->track = (TrackPanel){.gift = true};
        g->notice = 0;
        return NULL;
    }
    if (p->tracks != before) {
        leadQuest(g, Q_TRACKS);
        g->save = 1;
    }
    return line;
}
const char *juniorWord(Game *g) {
    Save *p = &g->p;
    if (!(p->tracks & BEEN_KIND) || (p->tracks & JUNIOR))
        return NULL;
    p->tracks |= JUNIOR;
    gainExperience(p, 60);
    leadQuest(g, Q_TRACKS);
    earnedOutfit(g, WARDEN_SASH);
    g->save = 1;
    g->sound = TRUE_NOTE;
    return p->tracks & HUNG_LOW
               ? "Otters! With a lamp of their own! Brock made you a Nightwarden. I'm making you a "
                 "Junior Nightwarden. It's better, because until now it was only me."
               : "Otters! They can keep them. We've got thirty seven more. Brock made you a "
                 "Nightwarden. I'm making you a Junior Nightwarden. It's better. It was only me.";
}

void trackInput(Game *g, Cmd c) {
    TrackPanel *t = &g->track;
    unsigned h = c.hit;
    if (t->wait > 0)
        --t->wait;
    if (h & (B | START)) {
        g->page = PLAY;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (t->gift) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            t->pick ^= 1;
            g->sound = UI;
        } else if (h & A) {
            g->p.tracks |= BEEN_KIND | (t->pick ? HUNG_LOW : 0);
            g->page = PLAY;
            g->sound = OTTER_CHIRP;
            g->save = 1;
            note(g, t->pick ? "A lamp of their own   /   Tell Dot"
                            : "They can keep them   /   Tell Dot");
        }
        return;
    }
    const TrackPage *page = trackPages + t->print;
    const TrackQuestion *q = page->question + t->step;
    int n = trackChoices(q);
    if (t->right) {
        // Leave the answer up until it has been read.
        if (!(h & A) || t->wait)
            return;
        t->right = t->help = false;
        t->errors = t->pick = 0;
        g->sound = RUSTLE;
        if (++t->step < ASKED)
            return;
        t->step = 0;
        g->p.tracks |= page->fact;
        g->page = PLAY;
        gainExperience(&g->p, 6);
        train(g, EXPLORING, 1);
        leadQuest(g, Q_TRACKS);
        note(g, page->found);
        g->sound = CHIME;
        g->save = 1;
        return;
    }
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (d) {
        t->pick = (t->pick + n + d) % n;
        t->wait = 0;
        g->sound = UI;
    } else if (h & Y) {
        t->help = true;
        t->pick = q->answer;
        g->sound = CHIME;
    } else if (h & A) {
        if (t->pick == q->answer) {
            t->right = true;
            t->wait = 18;
            g->sound = CHIME;
        } else {
            t->errors++;
            t->wait = 150;
            g->sound = WOOD_LOW;
            // Story mode turns to the right drawing by itself after two tries.
            if (g->opt.mode == 0 && t->errors >= 2)
                t->help = true;
        }
    }
}
