#include "conversations.h"
#include "challenges.h"
#include <stdlib.h>

_Static_assert((int)LIST_SIDES == (int)SIDE_NOTICES, "room on the board for each");
const FarStop farStops[FAR_STOPS] = {
    [MAP_VALE] = {FIELD, 178, 222, -1, false, "Home. The bell, the market, your cottage and the old fort on the pass.", ""},
    [MAP_WINDMERE] = {WINDMERE, 84, 226, MAP_VALE, false, "Wheat, windmills and a very fast hill. Rowan's meadow is here.",
                      "Take the west road out of Brindlewick, to the red apple arch."},
    [MAP_BELLWATER] = {BELLWATER, 270, 214, MAP_VALE, false, "The falls, the paddle house and a river of blue glass.",
                       "Take the east road out of Brindlewick, to the blue arch."},
    [MAP_SPINE] = {SPINE, 88, 142, MAP_WINDMERE, false, "Snow, a frozen lake and a dragon who minds the post.",
                   "From Windmere, go north over Heron Rise."},
    [MAP_BLACKROOT] = {BLACKROOT, 356, 226, MAP_BELLWATER, false, "Little houses in very big trees. Wick lights the lamps.",
                       "Follow the road east across Bellwater, to the green leaf arch."},
    [MAP_BELLBOUGH] = {BELLBOUGH, 438, 212, MAP_BLACKROOT, false, "A town on a wire. Ropes, bells and Tansy's blue cups.",
                       "In Blackroot, turn north before the Bookbinder and follow the copper pipe."},
    [MAP_OWLHOLD] = {OWLHOLD, 514, 224, MAP_BELLBOUGH, false, "The Nightwardens' fort. There's another job board, and a big wolf.",
                     "Take the lamp road east out of Bellbough."},
    [MAP_MARCH] = {MARCH, 584, 236, MAP_OWLHOLD, false, "A town standing in the water. Mind the tide.",
                   "Lift the bar on the east doors in Owlhold."},
    [MAP_CHOIR] = {CHOIR, 588, 300, MAP_MARCH, false, "The River Warden's home, down the red steps.",
                   "Joss will row you to the red steps, if you pay him a tale."},
    [MAP_CRYPT] = {CRYPT, 530, 306, MAP_CHOIR, true, "Dry shelves under the wet choir. It's safe by the lamp.",
                   "There's a red sign in the choir. You never have to go in."},
    [MAP_BRIAR] = {BRIAR, 350, 298, MAP_BLACKROOT, true, "Hedges that woke up cross. It's safe by Brock's lamp.",
                   "There's a red sign in Blackroot. You never have to go in."},
    [MAP_WILD] = {THORNWILD, 412, 306, MAP_BRIAR, true, "Three big hunts, and Thistle's camp. The hunt book is at Owlhold.",
                  "The way in is past Old Hedge's roses."},
    [MAP_COURT] = {THORN_COURT, 472, 294, MAP_WILD, true, "The Briar King's hall. It's safe by the lamp.",
                   "There's a door with a crown on it in the Thornwild."},
    [MAP_INN] = {ROADHOUSE, 268, 290, MAP_BELLWATER, false, "Your inn. The till, the larder and the paint are all in the ledger.",
                 "An old inn by the Bellwater road. There's a price on the board outside."},
    [MAP_CELLAR] = {INN_CELLAR, 204, 304, MAP_INN, true, "Pans. It's safe on the stairs.",
                    "Read the note on the cellar hatch in your inn."},
    [MAP_EMBER] = {EMBERFALL, 164, 92, MAP_SPINE, false, "A warm town inside the mountain. Ondra's forge is in the middle.",
                   "On the White Spine, take the path east of the lake."},
    [MAP_MINE] = {LISTENING_MINE, 238, 84, MAP_EMBER, false, "Shale listens to the mountain here. It listens back.",
                  "Take the lift in the corner of Emberfall."},
    [MAP_WORKINGS] = {OLD_WORKINGS, 172, 152, MAP_EMBER, true, "Old machines, still walking their rounds. It's safe by the lamp.",
                      "There's Nub's red sign in Emberfall. You never have to go in."},
    [MAP_HUSHWATER] = {UNDERDEEP, 312, 90, MAP_MINE, false, "A town that whispers. Slippers are by the lid.",
                       "Knock on the round lid by the lift in the Listening Mine."},
    [MAP_PILLOW] = {PILLOW, 384, 82, MAP_HUSHWATER, false, "Somebody very large is asleep here. Shh.",
                    "Through the quiet curtain, at the north end of Hushwater."},
    [MAP_UNLIT] = {UNLIT_ROOMS, 306, 152, MAP_HUSHWATER, true, "The palace took the light and left the dark. It's safe by the lamp.",
                   "There's a small red sign in Hushwater. You never have to go in."},
    [MAP_COAST] = {GLASS_COAST, 456, 92, MAP_PILLOW, false, "The sea, the tide caves and the old observatory on its island.",
                   "Go through the gap the sleeper left in the Pillow."},
    [MAP_LOOKING] = {LOOKING_ROOMS, 440, 154, MAP_COAST, true, "Mirrors that pull faces. It's safe by the lamp.",
                     "There's a red sign in the tide caves. You never have to go in."},
    [MAP_CITY] = {KINGS_REST, 550, 84, MAP_COAST, false, "The old capital. Posy keeps one window lit.",
                  "The big raft goes from the Glass Coast when the tide's in."},
    [MAP_PALACE] = {LONG_HALL, 590, 132, MAP_CITY, false, "The Long Hall. The Sun Loft is upstairs and the Round Room is at the end.",
                    "The tall doors are at the top of the square in King's Rest."},
    [MAP_ARMORY] = {ARMORY, 508, 150, MAP_CITY, true, "Armor that still thinks it's on duty. It's safe by the lamp.",
                    "There's a red sign by the palace. You never have to go in."},
    [MAP_WINTER] = {BAD_WINTER, 580, 180, MAP_PALACE, true, "The winter he was so frightened of. It's safe by the door.",
                    "There's a red sign in the Long Hall. You never have to go in."},
    [MAP_GULLY] = {GULLY, 88, 84, MAP_SPINE, true, "The Snaffles live here, and so does everybody's other sock. It's safe by the lamp.",
                   "There's a red sign high up on the White Spine. You never have to go in."},
    [MAP_ISLES] = {STARLESS, 46, 100, MAP_SPINE, false, "Nought lives in a tea cozy up here. If you miss a jump, a cloud puts you back.",
                   "There's a gap in the stars. Rime will fly you, once she has a lamp to get home by."},
    [MAP_OSIER] = {OSIER_TOWN, 150, 292, MAP_VALE, false, "A village that's moved upstairs. Row your own boat round it.",
                   "West of Brindlewick, by the lake. There's a little boat at the old landing."},
    [MAP_HALFWAY] = {HALFWAY, 40, 146, MAP_ISLES, false, "Mizzle's cloud sheep, and a signpost with nothing left on it. The teapot is parked here.",
                     "Take the big spoon in Nought's teapot, and point it at the rock with the sheep on."},
    [MAP_DRIP] = {DRIP_END, 40, 192, MAP_ISLES, false, "The sea fell up here, and stayed up. Everybody's got an umbrella.",
                  "Ask Nought about the arrow with a wave on it, and take the big spoon."},
    [MAP_DAWDLE] = {DAWDLE, 84, 178, MAP_ISLES, false, "There's a school here for small clouds. It's playtime. It's usually playtime.",
                    "Ask Nought about the arrow with a bell on it, and take the big spoon."},
    [MAP_TOPSY] = {TOPSY, 34, 236, MAP_ISLES, false, "A town that hangs from the bottom of a rock. They say goodbye when you get here.",
                   "Ask Nought about the arrow that's upside down, and take the big spoon."},
    [MAP_UM] = {UM, 44, 280, MAP_ISLES, false, "An island everybody forgot. It's a bit brighter every time you look.",
                "Ask Nought about the arrow with nothing on it, and take the big spoon."}};

static int landmarksSeen(const Save *p, int area) {
#define SEEN(place, image, size, flags)                                                            \
    if (area == place)                                                                             \
        return p->flags != 0;
    LANDSCAPES(SEEN)
#undef SEEN
    return 0;
}
// Their own footprints there.
static bool steppedIn(const Save *p, int i) {
    switch (i) {
    case MAP_VALE:
        return true;
    case MAP_WINDMERE:
        return landmarksSeen(p, WINDMERE);
    case MAP_BELLWATER:
        return landmarksSeen(p, BELLWATER);
    case MAP_SPINE:
        return landmarksSeen(p, SPINE);
    case MAP_BLACKROOT:
        return landmarksSeen(p, BLACKROOT);
    case MAP_BELLBOUGH:
        return p->knock & ENTERED_BOUGH;
    case MAP_OWLHOLD:
        return p->hold;
    case MAP_MARCH:
        return p->march & ENTERED_MARCH;
    case MAP_CHOIR:
        return p->choir & ENTERED_CHOIR;
    case MAP_CRYPT:
        return p->crypt & ENTERED_CRYPT;
    case MAP_BRIAR:
        return p->briar & ENTERED_BRIAR;
    case MAP_WILD:
        return p->wild & ENTERED_WILD;
    case MAP_COURT:
        return p->court & ENTERED_COURT;
    case MAP_INN:
        return p->inn & (SAW_INN | OWN_INN);
    case MAP_CELLAR:
        return p->inn & ENTERED_CELLAR;
    case MAP_EMBER:
        return p->ember & ENTERED_EMBER;
    case MAP_MINE:
        return p->ember & ENTERED_MINE;
    case MAP_WORKINGS:
        return p->ember & ENTERED_WORKINGS;
    case MAP_HUSHWATER:
        return p->deep & ENTERED_DEEP;
    case MAP_PILLOW:
        return p->deep & ENTERED_PILLOW;
    case MAP_UNLIT:
        return p->deep & ENTERED_UNLIT;
    case MAP_COAST:
        return p->coast & ENTERED_COAST;
    case MAP_LOOKING:
        return p->coast & ENTERED_LOOK;
    case MAP_CITY:
        return p->city & ENTERED_CITY;
    case MAP_PALACE:
        return p->city & ENTERED_HALL;
    case MAP_ARMORY:
        return p->city & ENTERED_ARMORY;
    case MAP_WINTER:
        return p->table & ENTERED_WINTER;
    case MAP_GULLY:
        return p->gully & ENTERED_GULLY;
    case MAP_ISLES:
        return p->isles & ON_ISLE;
    case MAP_OSIER:
        return p->lake & SAW_OSIER;
    case MAP_HALFWAY:
        return p->teapot & SAW_HALFWAY;
    case MAP_DRIP:
        return p->wave & SAW_DRIP_END;
    case MAP_DAWDLE:
        return p->playtime & SAW_DAWDLE;
    case MAP_TOPSY:
        return p->topsy & SAW_TOPSY;
    case MAP_UM:
        return p->um & SAW_UM;
    default:
        return false;
    }
}
// Nobody gets to the far end of a road without passing the near one.
bool beenTo(const Save *p, int i) {
    if (steppedIn(p, i) || i == farStopOf(p->area))
        return true;
    for (int k = 0; k < FAR_STOPS; k++)
        if (farStops[k].from == i && beenTo(p, k))
            return true;
    return false;
}
// A place goes on the sheet as soon as somebody could walk there.
static bool wayOpen(const Save *p, int i) {
    switch (i) {
    case MAP_WINDMERE:
        return true;
    case MAP_BELLWATER:
        return true;
    case MAP_SPINE:
        return beenTo(p, MAP_WINDMERE);
    case MAP_BLACKROOT:
        return beenTo(p, MAP_BELLWATER);
    case MAP_BELLBOUGH:
        return beenTo(p, MAP_BLACKROOT);
    case MAP_OWLHOLD:
        return p->knock & ENTERED_BOUGH;
    case MAP_MARCH:
        return p->hold & OWL_BADGE;
    case MAP_CHOIR:
        return p->march & CARRIED_WORD;
    case MAP_CRYPT:
        return p->choir & MET_WARDEN;
    case MAP_BRIAR:
        return p->hold & OWL_BADGE || p->briar;
    case MAP_WILD:
        return p->briar & BEAT_OLD_HEDGE;
    case MAP_COURT:
        return huntsPaid(p) == QUARRIES;
    case MAP_INN:
        return beenTo(p, MAP_BELLWATER);
    case MAP_CELLAR:
        return p->inn & OWN_INN;
    case MAP_EMBER:
        return p->choir & HEARD_BREATHER;
    case MAP_MINE:
        return p->ember & LIT_FORGE;
    case MAP_WORKINGS:
        return p->ember & ENTERED_EMBER;
    case MAP_HUSHWATER:
        return p->ember & PULLED_SPLINTER;
    case MAP_PILLOW:
        return p->deep & LIT_LAKE;
    case MAP_UNLIT:
        return p->deep & ENTERED_DEEP;
    case MAP_COAST:
        return p->deep & SANG_LOW;
    case MAP_LOOKING:
        return p->coast & ENTERED_CAVES;
    case MAP_CITY:
        return p->coast & TOLD_MARRAM;
    case MAP_PALACE:
        return (p->city & FELT_PIPE) && (p->city & MET_BETTANY);
    case MAP_ARMORY:
        return p->city & ENTERED_CITY;
    case MAP_WINTER:
        return p->table & ENTERED_ROUND;
    case MAP_GULLY:
        return beenTo(p, MAP_SPINE);
    case MAP_ISLES:
        return p->isles & ASKED_YARA;
    case MAP_OSIER:
        return p->choir & BELL_CHOSEN;
    case MAP_HALFWAY:
        return p->teapot & KETTLE_ON;
    case MAP_DRIP:
        return p->wave & ASKED_WAVE;
    case MAP_DAWDLE:
        return p->playtime & ASKED_BELL;
    case MAP_TOPSY:
        return p->topsy & ASKED_TOPSY;
    case MAP_UM:
        return p->um & ASKED_UM;
    default:
        return false;
    }
}
// Nothing on the notice board can be somewhere that isn't on the map.
static bool sideWaits(const Save *p, int i) {
    for (int k = 0; k < SIDE_NOTICES; k++)
        if (k != SIDE_BELLS && sideArea(p, k) == farStops[i].area && sideOpen(p, k))
            return true;
    return false;
}
// One map redraw (or one move of the cursor) only needs one survey of
// the board. Rebuild it from this save so returning from a quest cannot
// leave a stale path or reveal a room that should still be hidden.
void farStates(const Save *p, int states[FAR_STOPS]) {
    bool waiting[AREAS] = {false};
    for (int k = 0; k < SIDE_NOTICES; k++)
        if (k != SIDE_BELLS && sideOpen(p, k))
            waiting[sideArea(p, k)] = true;
    for (int i = 0; i < FAR_STOPS; i++)
        states[i] = beenTo(p, i) ? PLACE_BEEN :
                    wayOpen(p, i) || waiting[farStops[i].area] ? PLACE_NEW : PLACE_HIDDEN;
}
int farState(const Save *p, int i) {
    if ((unsigned)i >= FAR_STOPS)
        return PLACE_HIDDEN;
    return beenTo(p, i) ? PLACE_BEEN : wayOpen(p, i) || sideWaits(p, i) ? PLACE_NEW : PLACE_HIDDEN;
}
// Rooms count as the place they're in.
int farStopOf(int area) {
    if (area == DROWNED_STAGE || area == NURSERY)
        return MAP_OSIER;
    if (area == FARSTEP || area == TRESTLE || area == SUNDRIFT || area == UNDERGLASS || area == TALLRAIN || area == WEIGH_HOUSE || aboardShip(area))
        return farStopOf(FIELD);
    if (area == DRILL_YARD)
        return MAP_OWLHOLD;
    if (area == WEST_ROOM)
        return MAP_CITY;
    for (int i = 0; i < FAR_STOPS; i++)
        if (farStops[i].area == area)
            return i;
    if (callOf(area) >= 0)
        return farStopOf(callTown(callOf(area)));
    if (hollowOf(area) >= 0) // Drawn on the country that it's in
        return farStopOf(nuisances[hollowOf(area)].land);
    if (area == ASHBANK || area == CINDER_CUT || greyWalk(area) || inAbbey(area) || inFurnace(area) || inAudience(area) || inPalace(area))
        return MAP_EMBER;
    if (area == TEAPOT_ROOM)
        return MAP_ISLES;
    if (area == HIGH_TIDE)
        return MAP_DRIP;
    if (area == LONG_HALLWAY)
        return MAP_DAWDLE;
    if (area == TOPSIDE)
        return MAP_TOPSY;
    if (area == BACK_CUPBOARD)
        return MAP_UM;
    if (area == DARK_BIT)
        return MAP_ISLES;
    return area == TIDE_CAVES || area == OBSERVATORY                          ? MAP_COAST
           : area == SUN_LOFT || area == ROUND_ROOM || area == SUN_STORE      ? MAP_PALACE
                                                                              : MAP_VALE;
}
// Only where they've been. Every save asks, so don't look up what's waiting anywhere.
int farFound(const Save *p) {
    int n = 0;
    for (int i = 0; i < FAR_STOPS; i++)
        n += beenTo(p, i);
    return n;
}
void followArea(Game *g, int area) {
    pinDirection(g, AREA_PIN - area);
}
void reachArea(Game *g) {
    int to = areaPin(g);
    if (to < 0 || spotPin(g) >= 0 || g->p.area != to || keepChallenge(g, to))
        return;
    g->pin = 0;
    if (g->notice || g->page == TALK)
        return;
    char line[80];
    snprintf(line, sizeof line, "You're here   /   %s", to == ROADHOUSE ? innTitle(&g->p) : places[to].name);
    note(g, line);
}

// Keep the cursor, badge and A action on the same destination. Resolve locally
// again when reopening the map, since people and wildlife can move.
int pinnedStop(const Game *g) {
    if (!g->pin)
        return -1;
    int kind = wildPin(g);
    if (kind >= 0)
        return farStopOf(wildSearchArea(kind, g->p.area));
    int area = areaPin(g);
    if (area >= 0)
        return farStopOf(area);
    int slot = workSlot(g);
    if (slot >= 0)
        return farStopOf(workArea(g, slot));
    if (flagIndex(g) >= 0 || placeIndex(g) >= 0)
        return MAP_VALE;
    int visit = visitingSite(g);
    if (visit >= 0)
        return farStopOf(liveSite(g, visit).area);
    if (g->pin > 0 && g->pin <= nlandmarks)
        return farStopOf(sites[landmarks[g->pin - 1].site].area);
    return -1;
}
void openFarMap(Game *g) {
    g->far.from = g->page;
    g->far.row = g->row;
    g->far.look = 0;
    g->far.ring = false;
    g->far.at = farStopOf(g->p.area);
    int to = pinnedStop(g);
    if (to >= 0 && farState(&g->p, to) != PLACE_HIDDEN)
        g->far.at = to;
    g->page = FAR_MAP;
    g->notice = 0;
    g->sound = RUSTLE;
}
void farMapInput(Game *g, unsigned h) {
    if (h & (B | START | SELECT)) {
        g->page = h & SELECT ? PLAY : g->far.from;
        g->row = g->far.row;
        g->far.ring = false;
        if (g->page != MAP)
            g->desk.mode = ATLAS_CLOSED;
        g->notice = 0;
        return;
    }
    int dx = !!(h & RIGHT) - !!(h & LEFT), dy = !!(h & DOWN) - !!(h & UP);
    int state[FAR_STOPS];
    if (dx || dy || (h & (L | R)))
        farStates(&g->p, state);
    if (dx || dy) {
        // The nearest place on that side. Straight ahead counts for more.
        const FarStop *here = farStops + g->far.at;
        int best = 1 << 30, found = -1;
        for (int i = 0; i < FAR_STOPS; i++) {
            int x = farStops[i].x - here->x, y = farStops[i].y - here->y;
            int along = x * dx + y * dy, aside = abs(dx ? y : x);
            if (i == g->far.at || state[i] == PLACE_HIDDEN || along < 12)
                continue;
            int cost = along + 2 * aside;
            if (cost < best) {
                best = cost;
                found = i;
            }
        }
        if (found >= 0) {
            g->notice = 0;
            g->far.at = found;
            g->sound = RUSTLE;
        }
        return;
    }
    if (h & (L | R)) { // Every place in turn, for anybody who'd rather not aim
        do
            g->far.at = (g->far.at + (h & L ? FAR_STOPS - 1 : 1)) % FAR_STOPS;
        while (state[g->far.at] == PLACE_HIDDEN);
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if ((h & X) && !g->far.ring && beenTo(&g->p, g->far.at)) {
        lookCloser(g, farStops[g->far.at].area);
        return;
    }
    if (!(h & A))
        return;
    if (g->far.at == pinnedStop(g) && (!g->far.ring || !beenTo(&g->p, g->far.at))) {
        // The map may have opened on a notice, a job, or a person behind
        // several doors. Never shorten that journey to the town boundary.
        g->page = PLAY;
        g->desk.mode = ATLAS_CLOSED;
        g->sound = CHIME;
        note(g, "Following your pin");
        return;
    }
    if (g->far.at == farStopOf(g->p.area)) {
        if (g->far.ring || g->p.area != farStops[g->far.at].area) {
            note(g, g->far.ring ? "You're already here. Try L1 or R1 for another bell."
                                 : "You're already here. Press X to look closer.");
            return;
        }
        g->desk.mode = ATLAS_CLOSED;
        followSpot(g, bellSite(g->far.at));
        g->page = PLAY;
        g->sound = CHIME;
        note(g, "The needle points at the waybell");
        return;
    }
    if (g->far.ring && rideBell(g, g->far.at))
        return;
    g->desk.mode = ATLAS_CLOSED;
    followArea(g, farStops[g->far.at].area);
    g->page = PLAY;
    g->sound = CHIME;
    note(g, g->far.ring ? "Walk there once. Then the bells will know it." : "The needle knows the way");
}

static const SideNotice sides[SIDE_NOTICES] = {
    [SIDE_INN] = {"An inn for sale", "FOR SALE. One inn, a bit leaky. 120 coins. The kettle is lovely. Come and look round, it's free.   - Hettie",
                  "Read the board outside the inn at Bellwater."},
    [SIDE_CELLAR] = {"Noises in the cellar", "There's something banging about under your inn. It's only pans. It's quite a lot of pans, though.   - Hettie",
                     "Read the note on the cellar hatch in your inn."},
    [SIDE_BRIAR] = {"Cross hedges", "The hedges past Blackroot have woken up cross. My lamp by the gate stays lit. Nobody has to go.   - Brock",
                    "Find the red sign in Blackroot."},
    [SIDE_HUNTS] = {"Three big hunts", "Three very big things in the Thornwild. Read the hunt book before you pack your boots.   - Brock",
                    "The hunt book is at Owlhold. The camp is safe."},
    [SIDE_KING] = {"The door with a crown", "There's somebody behind that door. He's been king of nobody for a very long time. I think he's lonely.   - Thistle",
                   "Go through the door with the crown in the Thornwild."},
    [SIDE_CRYPT] = {"Under the choir", "Something is pulling at the doors in the old store. You don't have to look. I'd like to know, all the same.   - The River Warden",
                    "Find the red sign in the Drowned Choir."},
    [SIDE_WORKINGS] = {"Still digging", "The big digging thing is STILL digging. Nobody told it to stop. Somebody brave should tell it.   - Nub",
                       "Find Nub's red sign in Emberfall."},
    [SIDE_UNLIT] = {"Who's putting out the lamps?", "The lamps by the small red sign keep going out. I've left one on for you.   - Tuck",
                    "Find the small red sign in Hushwater."},
    [SIDE_LOOKING] = {"Rude mirrors", "There are some very big mirrors behind the caves. They pull faces. Go if you like. You needn't.   - Marram",
                      "Find the red sign in the tide caves."},
    [SIDE_ARMORY] = {"Armor on duty", "The palace armor is still guarding a cupboard. Could somebody tell it that it's bedtime?   - Posy",
                     "Find the red sign by the palace."},
    [SIDE_WINTER] = {"The bad winter", "It's still in its room. I don't think anybody has told it that it's over.   - Quill",
                     "Find the red sign in the Long Hall."},
    [SIDE_LIGHTS] = {"Little lights", "Somebody keeps leaving little lights about. They aren't mine. I've counted.   - Dot",
                     "Look in places you've stood before."},
    [SIDE_KITTENS] = {"Six kittens", "LOST. Six kittens. Small. They like other people's houses. If something in your cupboard purrs, it's mine.   - Tibb",
                      "Look in the six houses in Brindlewick. Tibb's is out west."},
    [SIDE_COTTAGE] = {"Room to grow", "You know that cottage of yours? I've drawn some plans. They're by your door. No rush. I like drawing.   - Talla",
                      "Read the plans inside your cottage."},
    [SIDE_NEWCOMERS] = {"Three new neighbors", "HELLO. There are three of us and we're new. One bakes, one's lost, and one has a very big horn. Come and say hello?   - J, H and P",
                        "Meet Juniper, Hollis and Perrin in Brindlewick."},
    [SIDE_CLUB] = {"Members wanted", "THE MUDDY KNEES CLUB. We grow things, knock on rocks and follow feet. No clean trousers. We have one member so far.   - B",
                   "Find the wheelbarrow east of the south road."},
    [SIDE_BELLS] = {"Who's humming?", "There's a bell by the market and it HUMS. I rang it and I was in Windmere. I had to walk home. I'd only got one shoe on.   - Pip",
                    "Ring the waybell near the notice board."},
    [SIDE_CALLS] = {"Do come in", "Seven doors and five puzzles. Four doors in Saltwake. Three in our big tree. Wipe your feet, except at Ebb's.   - Tansy",
                    "Knock at the doors in Saltwake and Bellbough."},
    [SIDE_VISITS] = {"Nobody ever knocks", "Nine kettles on and seven games to try. Three houses in Emberfall and six further along. Do knock!   - Pop",
                     "Knock at the doors under the picture signs."},
    [SIDE_FRAMES] = {"Eight empty frames", "Eight neighbors live in eight places and NOBODY has drawn them. Stand still and they'll come out. Frames by my house. - Ivi",
                     "Look at the frames beside Ivi's house."},
    [SIDE_GULLY] = {"Who took my sock?", "One sock, one rolling pin, one tea cozy. ALL GONE. There are small muddy feet going up the mountain.   - Yara",
                    "Find the red sign on the White Spine. Take a hot supper."},
    [SIDE_BODKIN] = {"A very small knight", "Dame Pipkin was so short that she had to be QUICK. Her sword's under one of the cold pools. Three pools. Try Bellwater.   - V",
                     "Freeze the little pools. Joss teaches Frost."},
    [SIDE_HOPSCOTCH] = {"The duck was fine", "There's a story in chalk that only shows when you Glow. A girl, a bow and a duck. It starts on a stone at Windmere.   - V",
                        "Glow by the blank old stones. Tuck teaches Glow."},
    [SIDE_COME_BACK] = {"Lost: one staff", "LOST by a wizard, a long time ago. It ALWAYS comes back, he said. It hasn't. He left clues. Start at the Glass Coast.   - V",
                        "Follow the clues. A pool, a picture and a rock."},
    [SIDE_NUMBER_NINE] = {"Something goes clang", "A giant hid her best frying pan, and wrote on the rocks. COLD, WARMER, HOT. The COLD one's west of the bell.   - V",
                          "Crack the rocks. Talla makes the bell maul."},
    [SIDE_TREASURES] = {"Wanted: treasures", "Twelve empty stands, very well dusted. If you find something odd, I'd love to look after it. I'm under your rug.   - Velvet",
                        "Look for something odd in every place you go."},
    [SIDE_KEEPING] = {"Eight of everything", "Lost bells. Odd socks. Stones with faces. There are eight of each, and they're ever so small. Mind your feet.   - Velvet",
                      "Look on the ground, all over the kingdom."},
    [SIDE_SKIES] = {"Wanted: weather", "All seven kinds, for my book. You only have to stand under it. It'll be sunny all week, so there's no hurry.   - Izzy Barr",
                    "Ask Izzy, past the clock house. Ask her hen, too."},
    [SIDE_TUNES] = {"What's that tune?", "Wind the box behind the boots. It knows your tunes. Back from the Isles? It may have caught one you missed.   - Velvet",
                    "Hear 40 tunes. Every place has its own."},
    [SIDE_FRIENDS] = {"Three new lodgers", "I knocked a hole in your cottage. It's a room now! Three friends live in it. One's loud, one's flat, one's HUGE.   - Talla",
                      "Say hello to each, and give each a treat, every day."},
    [SIDE_SAGE] = {"A very small dragon", "She sits on a warm rock on the Glass Coast. She's yellow, and she's got a beard. She knows three things.   - Boom",
                   "Learn Andarna's three things."},
    [SIDE_MONEY] = {"Coins that come back", "Put coins into my shop and more come back, every day, all by themselves! It isn't magic. It's toffee.   - Dilly",
                    "Buy a share in a shop, a wagon or an inn."},
    [SIDE_POT] = {"Something in the pot", "A big pot, and no ideas! Put things in and stir. If it goes wrong it only goes BLORP. Somebody's always hungry.   - Marn",
                  "Find six dishes. Press Y in any kitchen."},
    [SIDE_FISH] = {"Gone fishing", "I've been at it for forty years and I've never caught one. YOU have a go. There are twenty kinds. I'm by the river.   - Fathom",
                   "Find ten kinds of fish, by the river and further off."},
    [SIDE_SHOW] = {"The Muddy Show", "Bring something you grew, caught or cooked. A new judge every day. Ribbons for everybody. The striped tent, by the south gate.",
                   "Win six red ribbons in the tent by the south gate."},
    [SIDE_NEWS] = {"What happened next", "EVERYBODY'S got news, and they all want to tell YOU. I've started a list. I ran out of paper, so this is it.   - Tansy",
                   "Say hello to forty people. The needle finds them."},
    [SIDE_CHAIRS] = {"A chair for whoever's next", "We've put a chair out by the bunks, for nobody. Every town's got one now! Somebody should sit in them ALL.   - Dot",
                     "Sit in the spare chair in all twelve towns."},
    [SIDE_BOOK] = {"The Book of Everybody", "Ivi's book has eighty creatures in it and not ONE person. I've sewn in more pages. Would you go and say hello?   - Una",
                   "Say hello to sixty people. The needle finds them."},
    [SIDE_SPY] = {"I spy", "There's a goose teaching a class! And somebody's hat got away again. Una sewed me one more page, for things going by.   - Ivi",
                  "Spot eight of the twelve. Press X in Ivi's book."},
    [SIDE_SNUG] = {"Pull the red book", "I bricked up a door in your big room, and put a bookcase over it. Then I felt bad about it. So pull the red book.   - Talla",
                   "Light the fire in the Snug, and finish three jigsaws."},
    [SIDE_SECOND] = {"Things that want settling", "I have made a hunt book as well. Mine has FOUR in it. You do not have to squash them. There is a SONG. Come and see.   - Dot",
                     "Follow four trails. Dot's book is in the yard at Owlhold."},
    [SIDE_THREADS] = {"The bottom drawer", "I've eight labels with nothing on the end. Lost things, that nobody ever found. You go everywhere. Would you look?   - Mabel",
                      "Take eight lost things home. Start at Lost Property."},
    [SIDE_YEAR] = {"It's still summer", "It's been summer for as long as I've been looking. There's a big wheel by my mast, and it's stuck. Should it go round?   - Izzy",
                   "Set the year going, and try two things in every season."},
    [SIDE_BAND] = {"Wanted: a band", "I have a stick, a bandstand and eight chairs. All I need is a band. No, you don't have to be good.   - Quaver",
                   "Find Quaver, by the bandstand on the green"},
    [SIDE_PARLORS] = {"The door was open", "Eight doors. Eight games. Knock again if the door stays shut. Some of us have very noisy jobs!",
                      "Read the door, then go in. Try all eight games."},
    [SIDE_WALKS] = {"Room for two", "I know six lovely places to sit, and there's room for two in every one. Fetch your hats! Both of them.   - Rowan",
                    "Get the hats from the porch, and sit in all six"},
    [SIDE_TRICKS] = {"Nine tricks needed", "We're putting on a Very Small Circus, and we haven't got any acts. Do you know a bird? A cat? A dog?   - Tor",
                     "Look for three tins, in the big room and the yard"},
    [SIDE_OSIER] = {"The water's staying", "So we're moving upstairs. We've got hammers, a goose, and a list of seven wishes. Bring dry socks.   - Teasel, Osier",
                    "Take the little boat, by the old landing in the west"},
    [SIDE_FAIR] = {"The fair hasn't left", "It's still snowing up the lane, so we've stayed. Hoops, a bell, a very big tree, and room at the table.   - Nutmeg",
                   "Through the gate at the back of your own yard"},
    [SIDE_MAKING] = {"Twelve things to make", "Three sets, all by hand. Coats, hats, handles and chairs. No straight lines needed.   - Bobbin, the Making Shed",
                     "The shed at the Midwinter Fair"},
    [SIDE_HEARD] = {"Everybody heard", "There are nine NEW stars, and I know who did it! Everybody wants to tell you what they think. They're all talking at ONCE.   - Pip",
                    "Say hello to forty people. The needle finds them."},
    [SIDE_OUTING] = {"A teapot full of people", "They got out, and off they went! One to a town, nine of them. They've come to see where you LIVE. Do go and say hello.   - Hobb",
                     "Find nine visitors from the Isles, one to a town."},
    [SIDE_ORDERS] = {"A first consignment", "My press can read again! Bring sky glass from the mine or a trout for Hettie. I'll pay on the spot.   - Talla",
                     "Send a load at the press west of Talla's forge."},
    [SIDE_LESSONS] = {"Flying lessons, free", "Do you know anybody small, with wings? Three lessons. Up, Fetch, and Mind the Curtains. Bring a cushion.   - Auntie Billow",
                      "Over the stile, on the west side of your back yard"},
    [SIDE_LAMP] = {"Whoever lit one lamp", "I keep going back to that page in the log. One lamp, for a cart of children. There's no name, and I don't know what came of them.   - Brock",
                   "Read the old log at Owlhold again."}};
const SideNotice *sideNotice(int k) {
    return (unsigned)k < SIDE_NOTICES ? sides + k : NULL;
}
bool sideDone(const Save *p, int k) {
    switch (k) {
    case SIDE_INN:
        return p->inn & OWN_INN;
    case SIDE_CELLAR:
        return p->inn & BEAT_COPPER;
    case SIDE_BRIAR:
        return p->briar & BEAT_OLD_HEDGE;
    case SIDE_HUNTS:
        return huntsPaid(p) == QUARRIES;
    case SIDE_KING:
        return p->court & SENT_WORD;
    case SIDE_CRYPT:
        return p->crypt & BEAT_UNDERTOW;
    case SIDE_WORKINGS:
        return p->ember & BEAT_COLOSSUS;
    case SIDE_UNLIT:
        return p->deep & BEAT_BIG_DIM;
    case SIDE_LOOKING:
        return p->coast & BEAT_LOOKING;
    case SIDE_ARMORY:
        return p->city & BEAT_ARMOR;
    case SIDE_WINTER:
        return p->table & BEAT_WINTER;
    case SIDE_LIGHTS:
        return p->again & SAT_DOWN;
    case SIDE_BELLS:
        return p->bells || p->moreBells;
    case SIDE_CALLS:
        return callsAllDone(p);
    case SIDE_VISITS:
        return visitsAllDone(p);
    case SIDE_FRAMES:
        return wildFriend(p);
    case SIDE_GULLY:
        return gullyDone(p);
    case SIDE_SKIES:
        return p->skies & OWNS_UMBRELLA;
    case SIDE_TUNES:
        return tunesHeard(p) >= TUNES_ENOUGH;
    case SIDE_FRIENDS:
        return bestOfFriends(p);
    case SIDE_MONEY:
        return inBusiness(p) || p->inn & OWN_INN;
    case SIDE_POT:
        return dishesKnown(p) >= ENOUGH_DISHES;
    case SIDE_FISH:
        return p->tackle & OWNS_FLOAT;
    case SIDE_SHOW:
        return redRibbons(p) >= ENOUGH_RIBBONS;
    case SIDE_NEWS:
        return newsHeard(p) >= ENOUGH_NEWS;
    case SIDE_CHAIRS:
        return chairsTried(p) == CHAIRS;
    case SIDE_HEARD:
        return skiesTold(p) >= ENOUGH_HEARD;
    case SIDE_OUTING:
        return supperHad(p);
    case SIDE_ORDERS:
        return (p->parcels & (RETURN_BOUGHT - TRADE_SENT)) != 0;
    case SIDE_LAMP:
        return lampTrail(p) == OWL_CARVED;
    case SIDE_LESSONS:
        return p->hop & STOOD_TALL;
    case SIDE_BOOK:
        return folkCount(p) >= ENOUGH_FOLK;
    case SIDE_SPY:
        return spiedCount(p) >= ENOUGH_SPIED;
    case SIDE_SECOND:
        return nuisancesThanked(p) == HOLLOWS;
    case SIDE_THREADS:
        return threadsTied(p);
    case SIDE_YEAR:
        return p->year & YEAR_BOOK;
    case SIDE_BAND:
        return p->band & BAND_PLAYED;
    case SIDE_PARLORS:
        return parlorsAllDone(p);
    case SIDE_WALKS:
        return placesSat(p) == TWO_PLACES;
    case SIDE_TRICKS:
        return p->together & CIRCUS_DONE;
    case SIDE_FAIR:
        return p->made & FEASTED;
    case SIDE_MAKING:
        return madeCount(p) == HAND_MADE;
    case SIDE_OSIER:
        return p->lake & ALL_HOME;
    case SIDE_SNUG:
        return p->snug & LIT_ONCE && picturesHung(p) >= ENOUGH_JIGSAWS;
    case SIDE_SAGE:
        return lessonsLearned(p) == ALL_LESSONS;
    case SIDE_BODKIN:
    case SIDE_HOPSCOTCH:
    case SIDE_COME_BACK:
    case SIDE_NUMBER_NINE:
        return ownsArm(p, k - SIDE_BODKIN);
    case SIDE_TREASURES:
        return treasuresFound(p) == ODDITIES;
    case SIDE_KEEPING:
        return setShown(p, LOST_BELLS) && setShown(p, ODD_SOCKS) && setShown(p, PAINTED_STONES);
    case SIDE_CLUB:
        return fullMember(p);
    case SIDE_NEWCOMERS:
        return livesWithYou(p) || (favorsDone(p, 0) == FAVORS && favorsDone(p, 1) == FAVORS && favorsDone(p, 2) == FAVORS && partnerOf(p) < 0);
    case SIDE_COTTAGE:
        return firstWorks(p); // The pond came later. Nobody's list opens again
    case SIDE_KITTENS:
        return p->homes & CATS_HOME;
    default:
        return true;
    }
}
// Nobody pins one up until its door will open.
bool sideOpen(const Save *p, int k) {
    if (sideDone(p, k))
        return false;
    switch (k) {
    case SIDE_INN:
        return completed(p, Q_BELL) || p->inn;
    case SIDE_CELLAR:
        return p->inn & INN_OPENED;
    case SIDE_BRIAR:
        return p->hold & OWL_BADGE;
    case SIDE_HUNTS:
        return p->briar & BEAT_OLD_HEDGE;
    case SIDE_KING:
        return huntsPaid(p) == QUARRIES;
    case SIDE_CRYPT:
        return p->choir & MET_WARDEN;
    case SIDE_WORKINGS:
        return p->ember & TOLD_ONDRA;
    case SIDE_UNLIT:
        return p->deep & SANG_LOW;
    case SIDE_LOOKING:
        return p->coast & TOLD_MARRAM;
    case SIDE_ARMORY:
        return p->city & TOLD_QUILL;
    case SIDE_WINTER:
        return p->table & DAWN_CAME;
    case SIDE_NEWS:
    case SIDE_CHAIRS:
        return journeyDone(p);
    case SIDE_HEARD:
    case SIDE_OUTING:
        return skyNamed(p);
    case SIDE_ORDERS:
        return completed(p, Q_ADDRESS);
    case SIDE_LAMP:
        return lampOpen(p);
    case SIDE_LESSONS:
        return hillOpen(p);
    case SIDE_LIGHTS:
        return p->again;
    case SIDE_BELLS:
        return farFound(p) > 1;
    case SIDE_VISITS: // Whichever of the three towns anybody has got to
        return beenTo(p, farStopOf(callTown(nextVisit(p))));
    case SIDE_CALLS: { // You can walk to Saltwake on the first morning.
        int call = nextCall(p);
        if (call >= SALT_CALLS)
            return beenTo(p, MAP_BELLBOUGH);
        const Site *door = &sites[callDoor(call)];
        return completed(p, Q_BELL) || p->calls || visitedPlace(p, TIDE_COURT) ||
               (p->area == FIELD && dist(p->x - door->x, p->z - door->z) < 24);
    }
    case SIDE_FRAMES:
        return framesOpen(p);
    case SIDE_GULLY:
        return p->snow & MET_YARA || p->gully;
    case SIDE_SKIES: // The same morning as Burdock's
        return sideOpen(p, SIDE_CLUB) || sideDone(p, SIDE_CLUB) || p->skies & MET_IZZY;
    case SIDE_TUNES:
    case SIDE_FRIENDS:
    case SIDE_SNUG:
        return p->flags & DEED;
    case SIDE_SECOND: // Once you've brought Brock one back
        return secondOpen(p);
    case SIDE_THREADS: // Once anybody could have something to say about it
        return completed(p, Q_BELL) || p->threads;
    case SIDE_YEAR:
        return completed(p, Q_BELL) || p->year;
    case SIDE_BAND:
        return completed(p, Q_BELL) || p->band;
    case SIDE_PARLORS:
        // A walker can reach either mill before the first bell story.
        // Neither keeper needs that story to open the door.
        return (completed(p, Q_BELL) || p->parlors || beenTo(p, MAP_WINDMERE) ||
                beenTo(p, MAP_BELLWATER)) && nextParlor(p) >= 0;
    case SIDE_WALKS:
        return livesWithYou(p);
    case SIDE_TRICKS:
        return nextTrick(p) >= 0 || tricksKnown(p) == ALL_TRICKS;
    case SIDE_FAIR:
        return p->flags & DEED;
    case SIDE_MAKING:
        return p->flags & DEED && p->made & SAW_SNOWFAIR;
    case SIDE_OSIER:
        return p->choir & BELL_CHOSEN || p->lake;
    case SIDE_SAGE:
        return beenTo(p, MAP_COAST);
    case SIDE_BODKIN: // Each goes up once you've been where it starts, or near whoever can teach you
        return beenTo(p, MAP_BELLBOUGH) || armStep(p, BODKIN);
    case SIDE_HOPSCOTCH:
        return beenTo(p, MAP_HUSHWATER) || armStep(p, HOPSCOTCH);
    case SIDE_COME_BACK:
        return beenTo(p, MAP_COAST) || armStep(p, COME_BACK);
    case SIDE_NUMBER_NINE:
        return p->maul || armStep(p, NUMBER_NINE);
    case SIDE_TREASURES:
    case SIDE_KEEPING:
        return p->flags & DEED || onShow(p);
    case SIDE_MONEY:
    case SIDE_POT:
    case SIDE_FISH:
    case SIDE_SHOW:
    case SIDE_CLUB:
    case SIDE_NEWCOMERS:
    case SIDE_BOOK:
    case SIDE_SPY:
        return completed(p, Q_BELL);
    case SIDE_COTTAGE:
        return p->flags & DEED;
    case SIDE_KITTENS:
        return completed(p, Q_BELL) || p->homes;
    default:
        return false;
    }
}
// Which neighbor the needle goes to, or none when it's time for the frames.
int framesNext(const Save *p) {
    return p->frames & READ_FRAMES ? nextNeighbor(p) : -1;
}
int sideArea(const Save *p, int k) {
    static const int areas[SIDE_NOTICES] = {ROADHOUSE, INN_CELLAR, BRIAR, THORNWILD, THORN_COURT, CRYPT, OLD_WORKINGS, UNLIT_ROOMS,
                                            LOOKING_ROOMS, ARMORY, BAD_WINTER, FIELD, CAT_HOTEL, FIELD, FIELD, FIELD, FIELD};
    if (k == SIDE_ORDERS || k == SIDE_LESSONS || k == SIDE_FAIR || k == SIDE_MAKING || k == SIDE_CALLS || k == SIDE_VISITS || k == SIDE_FRIENDS || k == SIDE_SAGE || k == SIDE_MONEY || k == SIDE_POT || k == SIDE_FISH || k == SIDE_SHOW || k == SIDE_SNUG || k == SIDE_SECOND || k == SIDE_THREADS || k == SIDE_YEAR || k == SIDE_BAND || k == SIDE_PARLORS || k == SIDE_WALKS || k == SIDE_TRICKS || k == SIDE_OSIER)
        return mateArea(p, sideSite(p, k));
    if (k == SIDE_NEWS || k == SIDE_CHAIRS || k == SIDE_HEARD || k == SIDE_OUTING || k == SIDE_LAMP ||
        k == SIDE_BOOK || k == SIDE_SPY || (k >= SIDE_BODKIN && k <= SIDE_KEEPING)) {
        int site = sideSite(p, k);
        return site < 0 ? FIELD : mateArea(p, site);
    }
    if (k == SIDE_FRAMES) {
        int kind = framesNext(p);
        return kind < 0 ? FIELD : wildSearchArea(kind, p->area);
    }
    if (k == SIDE_GULLY)
        return GULLY;
    if (k == SIDE_INN)
        return BELLWATER; // The board with the price on it is outside.
    if (k == SIDE_HUNTS && huntBookDue(p))
        return OWLHOLD;
    if (k == SIDE_KITTENS) {
        // Round the houses, and back to Tibb with whoever turned up.
        for (int i = 0; i < KITTENS; i++)
            if (i != CAT_HOUSE && !hasKitten(p, i))
                return SWEET_SHOP + i;
        return CAT_HOTEL;
    }
    if (k == SIDE_LIGHTS || k == SIDE_TUNES || k == SIDE_COTTAGE || k == SIDE_NEWCOMERS)
        return sites[sideSite(p, k)].area;
    return areas[k];
}
// A notice identifies the invitation, not an index into the scenery. Only
// reconstruct a step that still belongs in the saved destination. Some
// visits count on entry, before we've so much as greeted the host.
int noticeSite(const Save *p, int side, int area) {
    if ((unsigned)side >= SIDE_NOTICES || (unsigned)area >= AREAS)
        return -1;
    int call = callOf(area);
    if (call >= 0 && call < FIRST_LAKE &&
        side == (call < FIRST_VISIT ? SIDE_CALLS : call < FIRST_PARLOR ? SIDE_VISITS : SIDE_PARLORS)) {
        // A closer door may now be on offer. Restore the actual referral.
        if (p->area == area || (sideOpen(p, side) && visitAvailable(p, call)))
            return visitHost(call);
        return -1;
    }
    // Money can refer us back to this same press after the first sale.
    if (side == SIDE_ORDERS && completed(p, Q_ADDRESS) && area == sites[PRESS_CASE].area)
        return PRESS_CASE;
    // A moving subject depends on the hour. The road to a new town
    // remains useful even if the traveler stops for the night.
    if (!sideOpen(p, side) || (side == SIDE_SPY && nextSpied(p) >= 0))
        return -1;
    int site = sideSite(p, side);
    // Before 1.84 a label for Hollis could still say indoors at noon.
    if (side == SIDE_THREADS && site == GARDEN_MATE && area == HOME)
        return site;
    return site >= 0 && mateArea(p, site) == area ? site : -1;
}

// Where to stand, for the ones that begin at a thing or a person.
int sideSite(const Save *p, int k) {
    switch (k) {
    case SIDE_LIGHTS: {
        int next = nextLight(p);
        return next < 0 ? HILL_SEAT : DAWN_LIGHT + next;
    }
    case SIDE_INN:
        if (!(p->inn & READ_SALE))
            return SALE_BOARD;
        return !(p->inn & MET_HETTIE) ? HETTIE : !(p->inn & SAW_INN) ? INN_DOOR : SALE_BOARD;
    case SIDE_HUNTS:
        return huntBookDue(p) ? HUNT_BOOK : -1;
    case SIDE_COTTAGE:
        return COTTAGE_PLANS;
    case SIDE_KITTENS: // Whichever's still out, and then Tibb
        for (int i = 0; i < KITTENS; i++)
            if (i != CAT_HOUSE && !hasKitten(p, i))
                return KITTEN + i;
        return TIBB;
    case SIDE_NEWCOMERS:
        if (partnerOf(p) >= 0)
            return !(p->company & CAKE_MADE) ? DILLY : !(p->company & TOR_COMING) ? TOR_SITE : GREEN_ARCH;
        for (int i = 0; i < NEWCOMERS; i++)
            if (!metNew(p, i))
                return JUNIPER + i;
        for (int i = 0; i < NEWCOMERS; i++)
            if (favorsDone(p, i) < FAVORS)
                return JUNIPER + i;
        return GREEN_ARCH; // Finished, no more invitations on the board
    case SIDE_FRAMES:
        return framesNext(p) < 0 ? IVI_FRAMES : -1;
    case SIDE_GULLY:
        return gullySettled(p) ? HEAP : -1;
    case SIDE_BODKIN:
    case SIDE_HOPSCOTCH:
    case SIDE_COME_BACK:
    case SIDE_NUMBER_NINE: {
        int arm = k - SIDE_BODKIN;
        return ownsArm(p, arm) ? -1 : propSite(p, armTrails[arm].steps[armStep(p, arm)]);
    }
    case SIDE_TREASURES:
        return nextTreasure(p) < 0 ? -1 : propSite(p, nextTreasure(p));
    case SIDE_KEEPING: // A finished set wants taking home first.
        for (int i = 0; i < SETS; i++)
            if (setCount(p, i) == SET_SIZE && !setShown(p, i) && p->flags & DEED)
                return SET_WALL + i;
        for (int i = 0; i < SETS; i++)
            if (nextPiece(p, i) >= 0 && (sites[KEEPING + nextPiece(p, i)].area == p->area || beenTo(p, farStopOf(sites[KEEPING + nextPiece(p, i)].area))))
                return KEEPING + nextPiece(p, i);
        for (int i = 0; i < SETS; i++)
            if (nextPiece(p, i) >= 0)
                return KEEPING + nextPiece(p, i);
        // Somebody who collected all 24 before earning a cottage still
        // has an errand. The bell story opens the way to the first wall.
        for (int i = 0; i < SETS; i++)
            if (!setShown(p, i))
                return SET_WALL + i;
        return -1;
    case SIDE_SKIES:
        return IZZY_BARR;
    case SIDE_TUNES:
        return MUSIC_BOX;
    case SIDE_FRIENDS:
        for (int k = 0; k < HOUSE_PETS; k++) // Whoever you haven't said hello to today, and then whoever hasn't had a treat
            if (petBond(p, k) < BEST_OF_FRIENDS && !(p->pets & (unsigned)CUDDLED << k))
                return k == STELLUM_PET ? STELLUM : k == CLAUDE_PET ? CLAUDE : SASHA;
        for (int k = 0; k < HOUSE_PETS; k++)
            if (petBond(p, k) < BEST_OF_FRIENDS && !(p->pets & (unsigned)TREATED << k))
                return k == STELLUM_PET ? NUT_JAR : k == CLAUDE_PET ? CAT_BRUSH : DOG_BOWL;
        return BED; // They'd all like it to be tomorrow
    case SIDE_SAGE:
        return ANDARNA;
    case SIDE_SECOND:
        return secondSite(p);
    case SIDE_THREADS:
        return threadSite(p);
    case SIDE_YEAR:
        return yearSite(p);
    case SIDE_BAND:
        return bandSite(p);
    case SIDE_PARLORS: {
        int next = nextParlor(p);
        return next >= 0 ? visitHost(FIRST_PARLOR + next) : WHITE_MILL;
    }
    case SIDE_WALKS:
        return !outWalking(p) || nextTwo(p) < 0 ? WALK_HATS : TWO_PLACE + nextTwo(p);
    case SIDE_TRICKS:
        return nextTrick(p) >= 0 ? TRICK_TIN + nextTrick(p) / TRICKS_EACH : BIG_HOOP;
    case SIDE_FAIR:
        return nextFair(p) < 0 ? FEAST_TABLE : nextFair(p);
    case SIDE_MAKING:
        return WORK_BENCH;
    case SIDE_OSIER:
        return nextLake(p) < 0 ? WISH_BOARD : nextLake(p);
    case SIDE_SNUG:
        return p->snug & LIT_ONCE ? SNUG_TABLE : SNUG_FIRE;
    case SIDE_POT:
        return p->flags & DEED ? STIR_POT : HEARTH;
    case SIDE_SHOW:
        return SHOW_JUDGE;
    case SIDE_NEWS:
    case SIDE_HEARD: {
        int n = k == SIDE_NEWS ? nextNews(p) : nextSky(p);
        return n < 0 ? -1 : mateSite(p, newsSite(n));
    }
    case SIDE_OUTING:
        return nextOut(p);
    case SIDE_ORDERS:
        return PRESS_CASE;
    case SIDE_LAMP:
        return lampSite(p);
    case SIDE_LESSONS:
        return nextHop(p) < 0 ? BILLOW : nextHop(p);
    case SIDE_BOOK:
        return folkSite(p, nextFolk(p));
    case SIDE_SPY: {
        int next = nextSpied(p);
        if (next >= 0)
            return spied[next].near;
        // Three in the valley, three in Windmere and two in Bellwater.
        // One of the two public roads still leads to something unseen.
        unsigned wind = (1 << HAY_CART) | (1 << GOOSE_SCHOOL) | (1 << HAT_CHASE);
        return sideDone(p, k) ? -1 : (p->spied & wind) == wind ? EAST_ROAD : WEST_ROAD;
    }
    case SIDE_CHAIRS:
        return nextChair(p) < 0 ? -1 : VISITOR_CHAIR + nextChair(p);
    case SIDE_FISH: {
        int next = fishNext(p), w = next < 0 ? -1 : fishes[next].water;
        if (!(p->tackle & MET_FATHOM) || fishKnown(p) >= FLOAT_AT || w < 0 || !waterReached(p, w))
            return FATHOM;
        return w == RIVER ? FISH : w == QUAY_WATER ? QUAY_LINE : w == STEP_WATER ? STEP_LINE : FISH_SPOT + w - BELL_WATER;
    }
    case SIDE_MONEY: // The cheapest share, and the nearest
        return DILLY;
    case SIDE_CLUB:
        return BURDOCK;
    // Mark the host. areaWay knows which door leads to them and the
    // marker will still be there after that door has closed behind us.
    case SIDE_CALLS:
        return visitHost(nextCall(p));
    case SIDE_VISITS:
        return visitHost(nextVisit(p));
    case SIDE_BELLS:
        return WAYBELL + MAP_VALE;
    default:
        return -1;
    }
}
// Keep the actual paper in the sender's words. The short caption belongs
// to the traveler and can change as the work progresses.
// The letter describes the whole invitation. Its last line belongs to
// this door. Name the town too, especially for the two mills.
static const char *const doorWork[FIRST_LAKE] = {
    [TANGLE] = "Saltwake. Ask Nettle about the knot.",
    [SECOND_BOWL] = "Saltwake. Visit Brim under two bowls.",
    [RIGHT_SHELL] = "Saltwake. Help Winkle house three crabs.",
    [DRY_ROOM] = "Saltwake. Find Ebb under the umbrella.",
    [UPSIDE_BAKERY] = "Bellbough. Visit Madder at the bun sign.",
    [ECHO_OFFICE] = "Bellbough. Ask Hark about echoes.",
    [TWILLS_ROPES] = "Bellbough. Try Twill's four bells.",
    [TOAST_WORKS] = "Emberfall. Make toast with Pop.",
    [CHIMNEY_HATS] = "Emberfall. Help Purl follow the wool.",
    [BUBBLE_HOUSE] = "Emberfall. Find Suds at the bubble sign.",
    [QUIET_KITCHEN] = "Hushwater. See Nibble in the kitchen.",
    [NEWT_NURSERY] = "Hushwater. Help Lull tuck in the newts.",
    [BOOK_HOUSE] = "Hushwater. Help Mumble sort the books.",
    [PAINT_HOUSE] = "King's Rest. Pose for Dab.",
    [TOY_HOUSE] = "King's Rest. Ask Ratchet about the toys.",
    [COCOA_HOUSE] = "King's Rest. See Fudge at the hot tap.",
    [WIND_MILL] = "Windmere. Ask Barley about the mouse.",
    [SOCK_MILL] = "Bellwater. Help Tumble pair the socks.",
    [CRUMB_BAKERY] = "Blackroot. Help Crumb check the pies.",
    [LUTE_SHOP] = "Blackroot. Ask Fret about the lost peg.",
    [COAT_SHOP] = "Blackroot. Help Galosh dye three coats.",
    [BOOK_BINDER] = "Blackroot. Make a book with Vellum.",
    [THREE_BUCKETS] = "Saltwake. Ask Bosun Plum about Nip.",
    [KNOCK_HOUSE] = "Saltwake. Visit Titter for a joke."};

const char *noticeAction(const Save *p, int side) {
    switch (side) {
    case SIDE_INN:
        switch (sideSite(p, side)) {
        case HETTIE:
            return "Say hello to Hettie by the inn.";
        case INN_DOOR:
            return "Step inside the inn. Looking is free.";
        default:
            return p->inn & READ_SALE ? "Buy at the board outside for 120 coins." : sides[side].action;
        }
    case SIDE_CALLS:
    case SIDE_VISITS:
    case SIDE_PARLORS: {
        int call = callOf(sideArea(p, side));
        return (unsigned)call < FIRST_LAKE && visitAvailable(p, call) ? doorWork[call] : sides[side].action;
    }
    case SIDE_MAKING:
        return "Make all twelve things at Bobbin's bench.";
    case SIDE_NEWCOMERS: {
        int site = sideSite(p, side);
        if (site == DILLY)
            return "Ask Dilly in the sweet shop for a cake.";
        if (site == TOR_SITE)
            return "Invite Tor. He's at home in Brindlewick.";
        if (site == GREEN_ARCH)
            return p->company & FLOWERS_UP ? "Meet under the arch on the green." : "Take three starblooms to the arch.";
        if (metNew(p, site - JUNIPER)) {
            static const char *const favor[NEWCOMERS][FAVORS] = {
                {"Ask Juniper which pie to try.", "Take a honeycomb to Juniper.", "Find the goose with the rolling pin."},
                {"Ask Hollis about the three lost corners.", "Ask Hollis which flag to find.", "Bring Hollis one piece of sky glass."},
                {"Ask Perrin for the tune. Try his pedals.", "Take one trout to Perrin.", "Ask Perrin who to invite. Then go back."}};
            return favor[site - JUNIPER][favorsDone(p, site - JUNIPER)];
        }
        break;
    }
    default:
        break;
    }
    return sides[side].action;
}

int sidesOpen(const Save *p) {
    int n = 0;
    for (int k = 0; k < SIDE_NOTICES; k++)
        n += sideOpen(p, k);
    return n;
}
// Everything on the board at once, so that something new can be noticed.
BoardNews boardNews(const Save *p) {
    BoardNews up = {0};
    up.chapters = pendingStories(p);
    _Static_assert(SIDE_NOTICES <= 32 * SIDE_WORDS, "one bit for each notice");
    for (int k = 0; k < SIDE_NOTICES; k++)
        up.sides[k / 32] |= (uint32_t)sideOpen(p, k) << k % 32;
    return up;
}
bool newsSince(BoardNews now, BoardNews then) {
    for (int i = 0; i < SIDE_WORDS; i++)
        if (now.sides[i] & ~then.sides[i])
            return true;
    return anyPages(withoutPages(now.chapters, then.chapters));
}
