#include "game.h"
#include <stdio.h>

// Shift changes happen offstage. A parcel can wait until tomorrow. So can
// a post dragon. Nobody loses half a visit by taking the long way home.
_Static_assert((int)ROOST_GUESTS == KIND_COUNT, "a bed for each post dragon");
static const struct {
    const char *name, *hint, *meal, *brushed, *story, *morning;
    int bed;
} guests[ROOST_GUESTS] = {
    {"Parcel", "Something I can sort into piles, please. Long ones here. Short ones over there.",
     "A bun with one bite out of it. Parcel checks the label twice. For once it's addressed to him.",
     "Parcel holds very still until you get to the bell. He polishes that bit himself.",
     "A letter went round the world. 'You can come home now.' Parcel has one foot out of bed. You turn the sign to NO DELIVERIES. He draws it in.",
     "Parcel's made the bed. The long straws are on the left.", STRAW_BED},
    {"Nan Scorch", "Something I can heat right through. I'll lend it to the next one.",
     "Two crumpets and a spoonful of honey. Nan toasts both, including the spoon.",
     "All down her back. Now the tail. Nan counts again, just to be certain there's only the one.",
     "You read about the woman who went ahead lighting the lamps. Nan tells you the names of all the streets.",
     "Nan left a little heat in the stones. Just enough to dry two pairs of socks.", STONE_BED},
    {"Bluebell", "Soft as the fluff under a wing. Somebody else has the eggs tonight.",
     "Bluebell counts out six berries. Then she remembers she can eat every one.",
     "The brush gets lost in the fluff. There's a very small, very contented rumble.",
     "Five notes in a row, a rest, then one very low note. You have to sing the last bit twice.",
     "There's a feather in the wool. When you touch it, it hums.", WOOL_BED},
    {"Rusty", "A big yellow heap. The sort they make after harvest. I know what to do with those.",
     "You put a pear on the tray. Rusty shuts both eyes and opens them on the count of three. There's a core.",
     "A leaf comes off, then six more. It's autumn in here.",
     "The orchard keeper went out with a sack. Rusty is asleep before the first pear hits the ground.",
     "Rusty's left an apple on the windowsill. It still has the whole branch on it.", STRAW_BED},
    {"Fizz", "A very long towel, if you can get one. Failing that, a woolly blanket.",
     "Fizz blows a bubble round the pudding, for later. A button floats in it.",
     "Bubbles all the way to the rafters. You can see your face in every one.",
     "Once a little button held together two halves of a very important coat. Fizz asks which button.",
     "Fizz has fastened all the buttons on the blanket. There weren't any before.", WOOL_BED},
    {"Sleet", "Flat and smooth. Warm it a bit, and watch what happens round the edges.",
     "Sleet blows on the cream. You share a bowl of ice cream with a spoon each.",
     "A whole garden of frost flowers opens in the bristles. One of them has a bee in it.",
     "The sailor made a knot for every day at sea. Sleet knows the story. At the end they untie them together.",
     "Six little flowers of ice are growing out of the warm stone.", STONE_BED},
};
static const char *const bedding[] = {"bare boards", "straw", "wool", "warm stone"};
static const char *const fabrics[] = {"hearth red", "pear green", "kingfisher blue", "plum"};
static const char *const seats[] = {"bench", "window chest", "cloud cushion", "footstool"};
static const char *const corners[] = {"left of the door", "right of the door", "left of the fire", "right of the fire"};

bool roostOpen(const Save *p) {
    return (p->flags & DEED) && completed(p, Q_PEAK);
}
int roostFavourite(int i) {
    return (unsigned)i < ROOST_GUESTS ? guests[i].bed : 0;
}
const char *roostName(int i) {
    return (unsigned)i < ROOST_GUESTS ? guests[i].name : "";
}
bool validRoost(const Save *p) {
    const unsigned bits = p->roost;
    const int i = roostGuest(p), stayed = roostStays(p);
    if ((bits & ~(unsigned)ROOST_MASK) || (p->roostRoom & ~(unsigned)ROOST_ROOM_MASK))
        return false;
    if (bits && (!(bits & ROOST_POSTS) || !roostOpen(p)))
        return false;
    if (!roostBuilt(p))
        return p->area != DRAGON_HOUSE && !p->roostRoom && !(bits & ~(unsigned)ROOST_BUILT);
    if (i >= ROOST_GUESTS || ((i || stayed) && !(stayed & 1)))
        return false;
    if ((bits & ROOST_READ) && (!(stayed & 1 << i) || !(bits & ROOST_WASHED) || !(bits & ROOST_FED)))
        return false;
    return true;
}
bool roostBlock(const Save *p, float x, float z, float radius) {
    return (p->roost & ROOST_POSTS) && fabsf(x - ROOST_X) < ROOST_W + radius &&
           fabsf(z - ROOST_Z) < ROOST_D + radius;
}
Point roostSeat(const Save *p) {
    const int k = p->roostRoom / ROOST_CHAIR & 3;
    return (Point){(k & 1 ? 1 : -1) * 3.5f, k & 2 ? 4.55f : -4.55f};
}
static void nextGuest(Save *p) {
    const unsigned next = (roostGuest(p) + 1) % ROOST_GUESTS;
    p->roost = (p->roost & ~(unsigned)(ROOST_DAILY | 7 * ROOST_VISITOR)) | next * ROOST_VISITOR;
}
const char *roostGoodMorning(int guest) {
    return (unsigned)guest < ROOST_GUESTS ? guests[guest].morning : "";
}
void roostMorning(Save *p) {
    if (roostStays(p) && p->area != DRAGON_HOUSE && !roostTray(p) &&
        ((p->roost & ROOST_READ) || !(p->roost & ROOST_DAILY)))
        nextGuest(p);
}

static const Chapter blueprint = {1, {0, ROOST_DOOR, "Find Talla's drawing"},
    "The post dragons have a hill to set off from. Parcel wants somewhere to come back to. He says it's a different thing.",
    "Look just east of the front door of your cottage. Talla has marked out the ground."};
static const Chapter slates = {1, {0, BARLEY_KEEPER, "Ask Barley for slates"},
    "The posts are up. Remember the roof tiles in the storm? The windmill's got a yard full. Nan Scorch says she'll see to the fire.",
    "Ask Barley inside the white windmill in Windmere. Nan knows about fire. Either one first."};
static const Chapter onlySlates = {1, {0, BARLEY_KEEPER, "Ask Barley for slates"},
    "There's a warm hearth standing out in the rain. We could do with a roof.",
    "Ask Barley inside the white windmill in Windmere. The spare slates are there."};
static const Chapter firstFire = {1, {0, SCORCH, "A light from Warm Rock"},
    "The last slate's in. There are six beds inside and a very cold chimney.",
    "Ask Nan Scorch for a light. She's at the little school near the north end of Warm Rock."};
static const Chapter onTheRoad = {1, {0, KIND_SIT + KIND_NAN, "Find Nan in Blackroot"},
    "The last slate's in. Even the kettle's ready. Nan's taken the fire for a walk.",
    "Look for Nan Scorch in Blackroot today. She takes the fire back to Warm Rock in the morning."};
static const Chapter bed = {1, {0, ROOST_BED, "Make up Parcel's bed"},
    "Parcel can't settle. He's been sorting the cracks in the floor. There must be something better to sort.",
    "His bed is first on the left. With empty hands, tap A there to try different bedding. Try straw."};
static const Chapter breakfast = {1, {0, ROOST_TABLE, "Something to eat"},
    "There's a parcel on the table. I thought it was for delivery. Look at the name on it.",
    "Fetch the tray left of the fire. Bring it to Parcel, first on the left as you come in."};
static const Chapter wash = {1, {0, ROOST_BASIN, "A brush for the road dust"},
    "There's dust in the join of every scale. A good thing we put in the big basin.",
    "Take the warm brush to the right of the fire and bring it to Parcel."};
static const Chapter storyTime = {1, {0, ROOST_BOOK, "One story before bed"},
    "I heard him muttering in the dark. Brindlewick. Bellwater. Saltwake. I think he's still working.",
    "Take a book from the hearth. Bring it to Parcel and read him to sleep."};
static const Chapter returnWith = {1, {0, ROOST_BED, "Back to Parcel"},
    "Parcel's trying to read the address upside down. Something tells me he's awake.",
    "His bed is first on your left as you come in. You can put things back where you found them."};
static const Chapter quiet = {0, {0, -1, "A Roost at Home"},
    "There's a little sign on the door. NO DELIVERIES. I thought I'd have to remind them. They turn it over themselves now.",
    "Another visitor comes in the morning. Ring the guest bell after a story to invite the next one sooner."};

const Chapter *roostChapter(const Save *p) {
    const unsigned bits = p->roost;
    if (roostStays(p))
        return &quiet;
    if (!(bits & ROOST_POSTS))
        return &blueprint;
    if (!(bits & ROOST_SLATES))
        return bits & ROOST_FIRE ? &onlySlates : &slates;
    if (!(bits & ROOST_FIRE))
        return kindPlace(p, KIND_NAN) == BLACKROOT ? &onTheRoad : &firstFire;
    if (roostTray(p) && (roostTray(p) != GOOD_BOOK ||
        (roostBed(p, 0) == STRAW_BED && (bits & ROOST_FED) && (bits & ROOST_WASHED))))
        return &returnWith;
    if (roostBed(p, 0) != STRAW_BED)
        return &bed;
    return !(bits & ROOST_FED) ? &breakfast : !(bits & ROOST_WASHED) ? &wash : &storyTime;
}
const Task *roostTask(const Save *p, int quest) {
    if (quest != Q_ROOST || completed(p, quest))
        return NULL;
    if (!roostOpen(p))
        return peakTask(p, Q_PEAK);
    const Task *t = &roostChapter(p)->task;
    int to = sites[t->site].area;
    return p->area == to ? t : roadTo(p->area, to);
}
const char *roostHint(const Save *p, int quest) {
    return quest == Q_ROOST && roostOpen(p) ? roostChapter(p)->hint : NULL;
}
static void addWork(Game *g, unsigned bit, int xp) {
    g->p.roost |= bit;
    gainExperience(&g->p, xp);
    g->sound = BELL;
    g->save = 1;
    leadQuest(g, Q_ROOST);
}
const char *roostAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (!(p->roost & ROOST_POSTS))
        return NULL;
    if (site == BARLEY_KEEPER && !(p->roost & ROOST_SLATES)) {
        addWork(g, ROOST_SLATES, 35);
        return "The two blue ones? Those are ours. All the others came down from the Peak. Take them. Oh, look! That one's got the pawprint of the dragon who made it.";
    }
    if ((site == SCORCH || site == KIND_SIT + KIND_NAN) && !(p->roost & ROOST_FIRE)) {
        addWork(g, ROOST_FIRE, 35);
        return "Hold the jar away from your coat, dear. It's the little fire we had our first morning here. I'll bring it over. A house needs a morning.";
    }
    return NULL;
}

bool roostSiteOpen(const Save *p, int site) {
    if (site == ROOST_DOOR)
        return roostOpen(p);
    return site >= ROOST_OUT && site <= LAST_SITE && roostBuilt(p);
}

static const char *tray(Game *g, int which) {
    Save *p = &g->p;
    int was = roostTray(p);
    g->save = 1;
    g->sound = RUSTLE;
    p->roost &= ~(3u * ROOST_TRAY);
    if (was == which)
        return "You put it back where it came from.";
    p->roost |= which * ROOST_TRAY;
    static char text[160];
    static const char *const things[] = {"", "a covered tray", "a warm brush", "a book with a loose page"};
    snprintf(text, sizeof text, "You take %s. %s's bed is the %s on the %s, looking in from the door.",
             things[which], roostName(roostGuest(p)),
             (const char *[]){"first", "second", "third"}[roostGuest(p) / 2],
             roostGuest(p) % 2 ? "right" : "left");
    return text;
}
static const char *makeBed(Game *g, int i) {
    Save *p = &g->p;
    const bool here = i == roostGuest(p);
    const int hand = roostTray(p);
    if (here && (p->roost & ROOST_READ) && hand == EMPTY_PAWS && (p->night & MAIL_WROTE)) {
        static const char *const after[ROOST_GUESTS] = {
            "Parcel's fare board has one line on it. 'Smiles accepted at any hour.' He's asleep under it.",
            "Wick's match, still in its tin. Nan has breathed a warm spot into the quilt beside it.",
            "A little piece of shell under the pillow. Bluebell hums in her sleep. Somewhere near the oven, the shell hums back.",
            "A pear, with one careful bite out of it. The rest is labelled 'FOR AMA'.",
            "Fizz has made a bed for his towel. There's hardly room for the two of them.",
            "Sleet's tied the string to the bedpost. Not a single knot left between here and Yara."
        };
        note(g,"Fast asleep   /   Try the guest book by the door");
        return after[i];
    }
    if (here && (p->roost & ROOST_READ))
        return hand == EMPTY_PAWS ? "A gentle snore. The little light will stay on all night. Try the guest book for another visitor, or sleep in your cottage."
            : "Fast asleep. Put that back and sign the guest book by the door when you're ready for another visitor.";
    if (!here && hand != EMPTY_PAWS)
        return "A little card says who's coming. The bed with the lit lantern is the one to take this to.";
    if (hand != EMPTY_PAWS) {
        p->roost &= ~(3u * ROOST_TRAY);
        g->save = 1;
        g->sound = CHIME;
        if (hand == ROOST_BREAKFAST) {
            if (p->roost & ROOST_FED)
                return "The tray's empty. You were going to ask where the crumbs went. Then you saw the tongue.";
            p->roost |= ROOST_FED;
            return guests[i].meal;
        }
        if (hand == SOFT_BRUSH) {
            if (p->roost & ROOST_WASHED)
                return "You both have a look in the mirror. One of you is very shiny.";
            p->roost |= ROOST_WASHED;
            return guests[i].brushed;
        }
        if (roostBed(p, i) != guests[i].bed)
            return guests[i].hint;
        if (!(p->roost & ROOST_FED))
            return "There is an enormous rumble. 'Is that the thunder?' No. That's an empty stomach. There's a tray left of the fire.";
        if (!(p->roost & ROOST_WASHED))
            return "A cloud of dust settles on the page. There was a warm brush in the basin, just right of the fire.";
        const bool first = !roostStays(p);
        const unsigned name = ROOST_STAY << i;
        const bool last = roostStays(p) != ROOST_STAYS && (roostStays(p) | 1 << i) == ROOST_STAYS;
        if (first)
            addWork(g, ROOST_READ | name, 120);
        else
            p->roost |= ROOST_READ | name;
        if (first)
            note(g, "A Roost at Home   /   A key by every bed");
        else if (last)
            note(g, "All six home   /   Six lights over the hearth");
        g->household.settling = TUCK_IN_TICKS;
        return guests[i].story;
    }
    int cover = (roostBed(p, i) + 1) % 4;
    p->roostRoom = (p->roostRoom & ~(3u << (2 * i))) | (unsigned)cover << (2 * i);
    g->save = 1;
    g->sound = here && cover == guests[i].bed ? CHIME : RUSTLE;
    static char text[200];
    const char *line = cover == guests[i].bed ? "Just the thing." : guests[i].hint;
    snprintf(text, sizeof text, "%s's bed   /   %s.   %s%s", guests[i].name, bedding[cover],
             here ? "" : "A note on the pillow. ", line);
    return text;
}
static void furnish(Save *p) {
    int home = p->roostRoom / ROOST_CHAIR & 3, item = p->roostRoom / ROOST_STYLE & 3;
    if (++home == 4) {
        home = 0;
        item = (item + 1) % 4;
    }
    p->roostRoom = (p->roostRoom & ~(unsigned)(3 * ROOST_CHAIR | 3 * ROOST_STYLE)) |
                   home * ROOST_CHAIR | item * ROOST_STYLE;
}
void landRoost(Game *g) {
    // A rider lands facing the lit door. Coming out on foot, look along
    // the lane so the camera has space behind the traveler's shoulder.
    const bool riding = g->page == ROUND_PAGE;
    enter(g, FIELD, riding ? 14.45f : 14.12f, ROOST_Z);
    g->face = g->p.yaw = riding ? 1.28f : -.14f;
    g->pitch = .08f;
    g->page = PLAY;
    g->winds.aboard = g->winds.racing = g->winds.hold = 0;
    g->winds.peak.here = false;
    g->sound = LAND;
    g->save = 1;
}
const char *roostVisit(Game *g, int site) {
    Save *p = &g->p;
    static char words[192];
    if (site == ROOST_DOOR) {
        if (!(p->roost & ROOST_POSTS)) {
            addWork(g, ROOST_POSTS, 25);
            // Always build from outside the footprint, even after an odd approach.
            p->x = 14.62f;
            p->z = ROOST_Z;
            p->yaw = g->face = PI / 2;
            return "You hold a post. Talla hammers. When you let go, the whole frame stands up. 'Barley's got slates at the white mill. Ask Nan for a light.'";
        }
        if (!roostBuilt(p))
            return roostChapter(p)->hint;
        enter(g, DRAGON_HOUSE, 0, -6.4f);
        g->household.settling = 0;
        g->face = p->yaw = 0;
        g->pitch = .09f;
        g->page = PLAY;
        g->save = 1;
        g->sound = CHIME;
        if (!roostStays(p))
            note(g, "Parcel   /   First bed on the left");
        else
            note(g, "The Dragon House");
        return NULL;
    }
    if (site == ROOST_OUT) {
        landRoost(g);
        return NULL;
    }
    if (site == ROOST_LAUNCH) {
        windVisit(g, WIND_BOARD);
        if (flyerAsks(p, roostGuest(p)))
            g->winds.pick = roostGuest(p);
        return NULL;
    }
    if (site >= ROOST_BED && site < ROOST_BED + ROOST_GUESTS)
        return makeBed(g, site - ROOST_BED);
    if (site >= ROOST_TABLE && site <= ROOST_BOOK)
        return tray(g, ROOST_BREAKFAST + site - ROOST_TABLE);
    if (site == ROOST_GUESTBOOK) {
        if ((p->roost & ROOST_READ) && roostTray(p))
            return "A word in the margin. 'Leave things as you found them.' Put what you're carrying back first.";
        if (p->roost & ROOST_READ) {
            nextGuest(p);
            g->household.settling = 0;
            g->save = 1;
            g->sound = BELL;
        }
        const int i = roostGuest(p);
        snprintf(words, sizeof words, "%s   /   %s on the %s.   %s   %s", guests[i].name,
                 (const char *[]){"First", "Second", "Third"}[i / 2], i & 1 ? "right" : "left",
                 guests[i].hint, p->roost & ROOST_FED ?
                 (p->roost & ROOST_WASHED ? "Ready for a story." : "Time for a brush.") :
                 (p->roost & ROOST_WASHED ? "Ready for breakfast." : "Breakfast and a brush."));
        return words;
    }
    if (site == ROOST_LAMP) {
        unsigned lamp = (p->roostRoom / ROOST_LIGHT + 1) % 4;
        p->roostRoom = (p->roostRoom & ~(3u * ROOST_LIGHT)) | lamp * ROOST_LIGHT;
        g->sound = CHIME;
        g->save = 1;
        snprintf(words, sizeof words, "Lamps and rugs   /   %s. The little light outside changes too.", fabrics[lamp]);
        return words;
    }
    if (site == ROOST_SEAT) {
        furnish(p);
        g->sound = RUSTLE;
        g->save = 1;
        snprintf(words, sizeof words, "A %s, %s. Try all four places, then the next piece. The others stay in the cupboard.",
                 seats[p->roostRoom / ROOST_STYLE & 3], corners[p->roostRoom / ROOST_CHAIR & 3]);
        return words;
    }
    return NULL;
}
