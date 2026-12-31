#include "conversations.h"
#include "memories.h"

// Some speakers change with a visit. Others are the name of the thing
// being examined, even when it shares a site with someone else.
bool talkReceipt(const Game *g, char *text, size_t size) {
    if (g->page != TALK || g->stories.mode || !size)
        return false;
    int xp = g->receipt.xp, coins = g->receipt.coins;
    if (!xp && !coins && !g->receipt.purseFull)
        return false;
    char found[24] = "", paid[24] = "";
    if (xp)
        snprintf(found, sizeof found, "+%d XP", xp);
    if (coins)
        snprintf(paid, sizeof paid, "+%d coin%s", coins, coins == 1 ? "" : "s");
    snprintf(text, size, "%s%s%s%s%s", found, xp && coins ? "   " : "", paid,
             (xp || coins) && g->receipt.purseFull ? "   " : "",
             g->receipt.purseFull ? "Purse full" : "");
    return true;
}

const char *snugName(const Save *p) {
    int id = p->area == SNUG ? callerSite(snugCaller(p)) : -1;
    return sites[id < 0 ? SNUG_GUEST : id].name;
}

const char *talkHeading(const Game *g) {
    const Save *p = &g->p;
    int id = g->dialog;
    if (id == SNUG_GUEST)
        return snugName(p);
    if (id >= FIRST_GUEST && id < FIRST_GUEST + INN_GUESTS) {
        int guest = innVisitor(p, id - FIRST_GUEST);
        if (guest >= 0)
            return innFriends[guest].name;
    }
    if (id == HIGH_RELAY && (p->knock & HEARD_SEDGE))
        return "Sedge  /  Drowned March";
    if (id >= ROOST_BED && id < ROOST_BED + ROOST_GUESTS)
        return roostName(id - ROOST_BED);
    if (id == ROOST_DOOR)
        return "The Dragon House";
    if (id == BED && roostBuilt(p))
        return "In the morning";
    if (id >= ROOST_TABLE && id <= ROOST_BOOK)
        return (const char *[]){"The breakfast tray", "The warm brush", "The story book"}[id - ROOST_TABLE];
    if (id == ROOST_GUESTBOOK)
        return "The guest book";
    if (id == COPY_BELL)
        return "The glass drum";
    if (id == REED_BELL)
        return "The reed pipe";
    return liveSite(g, id).name;
}

// Evidence is permanent. No topic can depend on the hour, current clothes,
// position or an item that could disappear after the conversation.
enum {
    SHOW_BLADES,
    SHOW_ARCHERY,
    SHOW_SORCERY,
    SHOW_DEFENSE,
    SHOW_EXPLORING,
    SHOW_CRAFT,
    MADE_PIPES,
    ANYTIME,
    SAW_SLEDGE,
    CRADLE_POST,
    RIVER_GANNET,
    RIVER_OSIER,
    WORE_WOOL,
    READ_REGISTER,
    IVI_SUNRISE,
    AT_WINDOW,
    FOUND_REED,
    FEN_SUNRISE,
    PRESENTED_KNOT,
    READ_WEDDING,
    RETURNED_FIRE,
    GAVE_PICTURE,
    HEARD_CHORD,
    SECOND_FIRE,
    RETURNED_TERN,
    HOME_MEAL,
    MADE_MOTH,
    READ_SIX,
    MENDED_MUG,
    MET_BORROWERS,
    SAW_AIM,
    FALLEN_DOOR,
    CART_RUT,
    SAW_CUPS,
    WATCH_SUN,
    SEEN_MOLT,
    KNOWS_CALL,
    READ_NINTH,
    BED_NOTE,
    MESS_BOWL,
    ONE_HAND,
    BROKEN_DIE,
    REFUSED_HOUR,
    WHEEL_SONG,
    PAIRED_VOICES,
    HORN_SENT,
    WING_SENT,
    MOTHER_LETTER,
    MANTLE_EARNED,
    SAW_WHEEL,
    FAMILY_HOME,
    AT_COUNTER,
    ROPE_HOUSE,
    AMBER_TRAIL,
    SPOKE_FIRST,
    SPOKE_LAST,
    FIRST_TYRE,
    SIX_FEET,
    SAW_RULE,
    BARGE_FIRST,
    STAIR_FIRST,
    WAGON_TEAMS,
    WATCHED_WINGS,
    STAG_SEEN,
    BAKERS_WORD,
    CHILDREN_HEARD,
    TWO_PAUSES,
    TURNED_DRUM,
    GOT_STAMP,
    REACHED_SEDGE,
    SHARED_SUPPER,
    SHARED_CUP,
    SAW_SPLICE,
    RAIN_DIARY,
    FOUND_FERRY,
    READ_HOLD_LOG,
    SOCK_CART,
    SAW_GROOVE,
    SAW_PEGS,
    ROAD_LIT,
    WORE_OWL,
    BLUE_ANSWER,
    ANSWERED_CUP,
    KNEW_SEDGE,
    SAW_BELL,
    KNEW_OSIER,
    CARRIED_HOME,
    SAW_CUPS_JUMP,
    SAW_YOKES,
    SAW_STEPS,
    WALKED_LAMPS,
    PUPS_GREW,
    ROAD_SKETCH,
    SAW_MOTH,
    OWL_BLINKED,
    BIRD_BOWED,
    BOTH_FISH,
    SMALL_PRINTS,
    MET_OTTERS,
    JUNIOR_WARDEN,
    MET_KEEPER,
    RANG_CHANGES,
    READ_WALL,
    HEARD_PIPE,
    HEARD_SLEEPER,
    SENT_HOME,
    LET_HER_STAY,
    RODE_FERRY,
    SAW_SNAIL,
    SAW_PANES,
    SAW_ARMOR,
    BEAT_CAPTAIN,
    KNEW_FROST,
    CROSSED_ICE,
    SAW_CRACK,
    SAW_RED_SIGN,
    SAW_STRAW_GANG,
    HEDGE_SAT,
    READ_HUNT_BOOK,
    RATTLE_DONE,
    WICK_DONE,
    TOM_DONE,
    READ_ROOT,
    WORD_SENT,
    SAT_IN_CHAIRS,
    HAS_KEY,
    DOORS_OPEN,
    ALL_MENDED,
    BRAM_WORKS,
    FIG_PLAYS,
    READ_HATCH,
    COPPER_HOME,
    FORGE_LIT,
    HEARD_STONE,
    READ_PLATE,
    TOOTH_OUT,
    SAW_HOOKS,
    BIG_ONE_SAT,
    KNOWS_EMBER,
    LAKE_AWAKE,
    READ_RACK,
    TURNED_OVER,
    SAW_DOORSTEPS,
    DIM_HOME,
    KNOWS_DEEP,
    WINDOW_MENDED,
    SAW_CHAIR,
    SAW_CITY,
    KNOWS_COAST,
    MARKED_PIPE,
    LETTER_READ,
    CHAIR_EMPTY,
    STAMP_DOWN,
    SECOND_TIME,
    KEPT_SPOON, // In the order the souvenirs are kept
    KEPT_BOAT,
    KEPT_BUTTON,
    KEPT_CHAIR,
    RAFT_SAILS,
    LID_OFF,
    DAWN_HOME
};
typedef struct {
    int key, evidence, required[2];
    const char *ask, *reply, *again;
    int overtaken; // What makes both answers out of date
    const char *later;
} Topic;
typedef struct {
    int site;
    const char *name;
    int first, count;
    uint32_t mask;
} Speaker;
#include "conversations.inc"

_Static_assert(COUNT(speakers) == CONTACTS, "Stable speaker identity");

static const Speaker *person(int site) {
    for (int i = 0; i < CONTACTS; ++i)
        if (speakers[i].site == site)
            return speakers + i;
    return NULL;
}
const char *speakerName(int site) {
    const Speaker *s = person(site);
    return s ? s->name : "";
}
uint32_t contactMask(unsigned id) {
    return id && id <= CONTACTS ? speakers[id - 1].mask : 0;
}
static bool told(const Save *p, int key) {
    return key && (p->conversations[key / 32 - 1] & (1u << (key % 32)));
}
bool canDiscuss(const Save *p, int site) {
    return person(site) && (site != RIME || (p->snow & WOKE_RIME)) && (site != WICK || p->wick) &&
           (site != HOBB || (p->amber & MET_HOBB)) &&
           (site != IRIS_WAIN || (p->amber & MET_IRIS)) &&
           (site != TANSY || (p->knock & MET_TANSY)) && (site != JOSS || (p->knock & MET_JOSS)) &&
           (site != BROCK || (p->hold & MET_BROCK)) && (site != DOT || (p->hold & MET_DOT)) &&
           (site != SEDGE || (p->march & MET_SEDGE)) &&
           (site != POLLARD || (p->march & MET_POLLARD)) &&
           (site != RIVER_WARDEN || (p->choir & MET_WARDEN)) &&
           (site != THISTLE || (p->wild & MET_THISTLE)) &&
           (site != HETTIE || (p->inn & MET_HETTIE)) && (site != BRAM || mended(p, MEND_KITCHEN)) &&
           (site != FIG || mended(p, MEND_HEARTH)) && (site != ONDRA || (p->ember & MET_ONDRA)) &&
           (site != SHALE || (p->ember & MET_SHALE)) && (site != NUB || (p->ember & MET_NUB)) &&
           (site != NOD || (p->deep & MET_NOD)) && (site != TUCK || (p->deep & MET_TUCK)) && (site != EIDER || (p->deep & MET_EIDER)) &&
           (site != MARRAM || (p->coast & MET_MARRAM)) && (site != BOOM || (p->coast & MET_BOOM)) &&
           (site != POSY || (p->city & MET_POSY)) && (site != BETTANY || (p->city & MET_BETTANY)) && (site != QUILL || (p->city & MET_QUILL));
}
bool metBefore(const Save *p, int site) {
    const Speaker *s = person(site);
    return s && (p->conversations[s - speakers] & 1);
}
int storiesAsked(const Save *p, int site) {
    const Speaker *s = person(site);
    return s ? __builtin_popcount(p->conversations[s - speakers] & ~1u) : 0;
}
void introduce(Game *g, int site) {
    if (!canDiscuss(&g->p, site))
        return;
    uint32_t *record = &g->p.conversations[person(site) - speakers];
    if (!*record) {
        *record = 1;
        g->save = 1;
    }
}

static bool wingEvidence(const Save *p) {
    return sketched(p, WIND_FAWN) || p->wings[FAN] || p->wings[DARNER] || p->wings[HUSH_MOTH];
}

// A conversation may replace a copied lead in the journal but still
// need it as evidence. Keep Ivi's question readable by earlier releases
// until tracks or a sighting can explain how we knew to ask.
StoryPages savedLeads(const Save *p) {
    StoryPages pages = activeLeads(p);
    if (hasLead(p, Q_LISTENER) && told(p, TOPIC_IVI_DRUMS) && !p->listener && !wingEvidence(p))
        addPage(&pages, Q_LISTENER);
    return pages;
}

static bool happened(const Save *p, int evidence) {
    switch (evidence) {
    case SHOW_BLADES: return trainedFor(p, BLADES);
    case SHOW_ARCHERY: return trainedFor(p, ARCHERY);
    case SHOW_SORCERY: return trainedFor(p, SORCERY);
    case SHOW_DEFENSE: return trainedFor(p, DEFENSE);
    case SHOW_EXPLORING: return trainedFor(p, EXPLORING);
    case SHOW_CRAFT: return trainedFor(p, CRAFT);
    case RAFT_SAILS:
        return p->coast & TOLD_MARRAM;
    case LID_OFF:
        return p->city & LID_OPEN;
    case DAWN_HOME:
        return p->table & RANG_HOME;
    case ANSWERED_CUP:
        return p->march & ANSWERED_BLUE;
    case KNEW_SEDGE:
        return p->march & MET_SEDGE;
    case SAW_BELL:
        return p->march & FOUND_BELL;
    case KNEW_OSIER:
        return p->march & NAMED_BELL;
    case CARRIED_HOME:
        return p->march & CARRIED_WORD;
    case SAW_CUPS_JUMP:
        return p->march & SEEN_HOOKS;
    case SAW_YOKES:
        return p->march & SEEN_YOKES;
    case SAW_STEPS:
        return p->march & SEEN_STEPS;
    case WALKED_LAMPS:
        return p->march & WALKED_ROUND;
    case PUPS_GREW:
        return pupStage(p) >= 2;
    case ROAD_SKETCH:
        for (int i = 0; i < ROAD_KINDS; i++)
            if (p->roadLife[i])
                return true;
        return false;
    case SAW_MOTH:
        return p->roadLife[TOAST_MOTH];
    case OWL_BLINKED:
        return p->roadLife[LANTERN_OWL];
    case BIRD_BOWED:
        return p->roadLife[CURTSEY_BIRD];
    case BOTH_FISH:
        return p->marchCatch[0] && p->marchCatch[1];
    case SMALL_PRINTS:
        return p->tracks & READ_BEND;
    case MET_OTTERS:
        return p->tracks & BEEN_KIND;
    case JUNIOR_WARDEN:
        return p->tracks & JUNIOR;
    case MET_KEEPER:
        return p->choir & MET_WARDEN;
    case RANG_CHANGES:
        return p->choir & RANG_WINDOWS;
    case READ_WALL:
        return p->choir & READ_WATERLIGHT;
    case HEARD_PIPE:
        return p->choir & HEARD_ORDER;
    case HEARD_SLEEPER:
        return p->choir & HEARD_BREATHER;
    case SENT_HOME:
        return p->choir & BELL_HOME;
    case LET_HER_STAY:
        return p->choir & BELL_STAYS;
    case RODE_FERRY:
        return p->choir & ENTERED_CHOIR;
    case SAW_SNAIL:
        return p->roadLife[WICK_SNAIL];
    case SAW_ARMOR:
        return p->crypt & SAW_SENTINEL;
    case BEAT_CAPTAIN:
        return p->crypt & BEAT_UNDERTOW;
    case KNEW_FROST:
        return p->frost & FROST_KNOWN;
    case CROSSED_ICE:
        return p->frost & MARCH_ICE;
    case SAW_CRACK:
        return p->frost & FROST_CRACK;
    case SAW_RED_SIGN:
        return p->briar & READ_RED_SIGN;
    case SAW_STRAW_GANG:
        return p->briar & SAW_STRAW;
    case HEDGE_SAT:
        return p->briar & BEAT_OLD_HEDGE;
    case READ_HUNT_BOOK:
        return p->wild & READ_HUNTS;
    case RATTLE_DONE:
        return p->wild & (BEAT_QUARRY << RATTLEBRIAR);
    case WICK_DONE:
        return p->wild & (BEAT_QUARRY << LAMPWICK);
    case TOM_DONE:
        return p->wild & (BEAT_QUARRY << LONG_TOM);
    case READ_ROOT:
        return p->court & READ_KEEP_ORDER;
    case WORD_SENT:
        return p->court & SENT_WORD;
    case SAT_IN_CHAIRS:
        return p->inn & SAW_INN;
    case HAS_KEY:
        return p->inn & OWN_INN;
    case DOORS_OPEN:
        return p->inn & INN_OPENED;
    case ALL_MENDED:
        return mendedCount(p) == REPAIRS;
    case BRAM_WORKS:
        return p->inn & HIRED_BRAM;
    case FIG_PLAYS:
        return p->inn & HIRED_FIG;
    case READ_HATCH:
        return p->inn & READ_CELLAR;
    case COPPER_HOME:
        return p->inn & BEAT_COPPER;
    case FORGE_LIT:
        return p->ember & LIT_FORGE;
    case HEARD_STONE:
        return p->ember & HEARD_MOUNTAIN;
    case READ_PLATE:
        return p->ember & READ_DRILL;
    case TOOTH_OUT:
        return p->ember & PULLED_SPLINTER;
    case SAW_HOOKS:
        return p->ember & READ_HOOKS;
    case BIG_ONE_SAT:
        return p->ember & BEAT_COLOSSUS;
    case KNOWS_EMBER:
        return p->ember & MET_ONDRA;
    case LAKE_AWAKE:
        return p->deep & LIT_LAKE;
    case READ_RACK:
        return p->deep & READ_LETTERS;
    case TURNED_OVER:
        return p->deep & SANG_LOW;
    case SAW_DOORSTEPS:
        return p->deep & READ_STEPS;
    case DIM_HOME:
        return p->deep & BEAT_BIG_DIM;
    case KNOWS_DEEP:
        return p->deep & MET_NOD;
    case WINDOW_MENDED:
        return p->coast & WINDOW_WHOLE;
    case SAW_CHAIR:
        return p->coast & SAW_PICTURE;
    case SAW_CITY:
        return p->coast & SAW_KINGS_REST;
    case KNOWS_COAST:
        return p->coast & MET_BOOM;
    case MARKED_PIPE:
        return p->city & FELT_PIPE;
    case LETTER_READ:
        return p->city & GAVE_LETTER;
    case CHAIR_EMPTY:
        return p->city & SAW_THRONE;
    case SECOND_TIME:
        return p->again;
    case KEPT_SPOON:
    case KEPT_BOAT:
    case KEPT_BUTTON:
    case KEPT_CHAIR:
        return p->again && souvenirOf(p) == evidence - KEPT_SPOON;
    case STAMP_DOWN:
        return p->city & TOLD_QUILL;
    case SAW_PANES:
        return p->roadLife[PANE_FISH];
    case READ_HOLD_LOG:
        return p->hold & READ_LOG;
    case SOCK_CART:
        return p->hold & TURNED_PAGE;
    case SAW_GROOVE:
        return p->hold & SEEN_GROOVE;
    case SAW_PEGS:
        return p->hold & COUNTED_PEGS;
    case ROAD_LIT:
        return p->hold & ROAD_OPEN;
    case WORE_OWL:
        return p->hold & OWL_BADGE;
    case BLUE_ANSWER:
        return (p->hold & ROAD_OPEN) && (p->knock & RETURN_WIRE);
    case TURNED_DRUM:
        return p->knock & DRUM_LIVE;
    case GOT_STAMP:
        return p->knock & FALSE_RECEIPT;
    case REACHED_SEDGE:
        return p->knock & HEARD_SEDGE;
    case SHARED_SUPPER:
        return (p->knock & RETURN_WIRE) && (p->knock & SENT_SUPPER);
    case SHARED_CUP:
        return (p->knock & RETURN_WIRE) && !(p->knock & SENT_SUPPER);
    case SAW_SPLICE:
        return p->knock & SEEN_SHRINE;
    case RAIN_DIARY:
        return p->knock & MEASURED_RAIN;
    case FOUND_FERRY:
        return p->knock & FLOOD_STEPS;
    case SAW_WHEEL:
        return p->amber & HUB_MARK;
    case AT_COUNTER:
        return p->amber & AMBER_RETURN;
    case FAMILY_HOME:
        return p->amber & IN_YARD;
    case ROPE_HOUSE:
        return p->partnership >= 3;
    case AMBER_TRAIL:
        return p->amber & (HUB_MARK | SAW_CHALK | BOOT_MARK);
    case SPOKE_FIRST:
        return (p->amber & AMBER_RETURN) && (p->dispatch & EARLY_HOBB);
    case SPOKE_LAST:
        return p->dispatch & LATE_HOBB;
    case FIRST_TYRE:
        return p->partnership >= 1;
    case SIX_FEET:
        return p->partnership == RUNS;
    case SAW_RULE:
        return p->amber & READ_RULE;
    case BARGE_FIRST:
        return p->dispatch & FIRST_BARGE;
    case STAIR_FIRST:
        return p->dispatch & FIRST_WEIGHHOUSE;
    case WATCHED_WINGS:
        return wingEvidence(p) || hasLead(p, Q_LISTENER) || p->listener;
    case STAG_SEEN:
        return p->listener & WHITE_SKETCH;
    case BAKERS_WORD:
        return p->listener & WINTER_WORD;
    case CHILDREN_HEARD:
        return p->listener & MOSS_GIFT;
    case TWO_PAUSES:
        return (p->listener & WINTER_WORD) && (p->keeper & HEARD_BOTH);
    case WAGON_TEAMS:
        return p->partnership >= 4;
    case ANYTIME:
        return true;
    case MADE_PIPES:
        return p->tales & PIPES;
    case CRADLE_POST:
        return p->line & WIRE_LETTER;
    case MENDED_MUG:
        return seenPlace(p, HALF_HULL);
    case MET_BORROWERS:
        return p->borrowers & HULL_LIT;
    case SEEN_MOLT:
        return seenPlace(p, FIRST_HIDE) || (p->sail & WING_CALL);
    case KNOWS_CALL:
        return p->sail & WING_CALL;
    case READ_NINTH:
        return p->room.read & NINTH_TALE;
    case SAW_AIM:
        return seenPlace(p, KINGSLIT);
    case FALLEN_DOOR:
        return seenPlace(p, WATCH_SEAL);
    case CART_RUT:
        return seenPlace(p, OX_TOKEN);
    case SAW_CUPS:
        return seenPlace(p, HOUR_TABLE);
    case BED_NOTE:
        return p->watch & TWELVE_BEDS;
    case MESS_BOWL:
        return p->watch & SPARE_PLATE;
    case ONE_HAND:
        return p->watch & FIVE_STAMPS;
    case BROKEN_DIE:
        return p->watch & MOULD_FREE;
    case PAIRED_VOICES:
        return p->keeper & HEARD_BOTH;
    case HORN_SENT:
        return p->keeper & SOUND_HORN;
    case WING_SENT:
        return p->keeper & RAISED_WING;
    case MOTHER_LETTER:
        return p->skyworks & READ_CRADLE;
    case MANTLE_EARNED:
        return p->keeper & COURT_SIGNAL;
    case WHEEL_SONG:
        return p->carriage == CART_OPEN;
    case REFUSED_HOUR:
        return p->watch & ORDER_STAYED;
    case WATCH_SUN:
        return seenPlace(p, HOUR_TABLE) || seenPlace(p, FAR_LENS) || (p->watch & MOULD_FREE);
    case SAW_SLEDGE:
        return seenPlace(p, BELL_RUNNER);
    case RIVER_GANNET:
        return p->works & GANNET_FLOW;
    case RIVER_OSIER:
        return p->works & OSIER_FLOW;
    case WORE_WOOL:
        return p->fold & WOOL_GIFT;
    case READ_REGISTER:
        return p->works & ROLL_READ;
    case IVI_SUNRISE:
        return p->dawnTales & 32;
    case AT_WINDOW:
        return p->nightlight;
    case FOUND_REED:
        return p->flags & REED;
    case FEN_SUNRISE:
        return p->dawnTales & 256;
    case PRESENTED_KNOT:
        return p->tales & STRIDER;
    case READ_WEDDING:
        return p->garland >= VOWS_ALIGHT;
    case RETURNED_FIRE:
        return p->firstFire;
    case GAVE_PICTURE:
        return p->skyInk;
    case HEARD_CHORD:
        return p->melody == VERSES;
    case HOME_MEAL:
        return (p->flags & DEED) && p->breakfast;
    case READ_SIX:
        return p->room.read & SIX_CHAIRS;
    case MADE_MOTH:
        return p->room.item[MOTH_SPINNER] != 0;
    case RETURNED_TERN:
        return p->lamps >= LOFT_LIT;
    case SECOND_FIRE:
        return p->secondFire;
    }
    return false;
}
static bool available(const Save *p, const Topic *t) {
    for (int i = 0; i < 2; ++i)
        if (t->required[i] && !told(p, t->required[i]))
            return false;
    return happened(p, t->evidence);
}

bool basketKnown(const Save *p) {
    return told(p, TOPIC_IRIS_BED);
}
bool linedBasket(const Save *p) {
    return told(p, TOPIC_IRIS_WOOL);
}
bool spareWool(const Save *p) {
    return told(p, TOPIC_LEN_NEST) && !linedBasket(p);
}
bool needsWool(const Save *p) {
    return told(p, TOPIC_IRIS_BED) && !told(p, TOPIC_LEN_NEST);
}

bool orrinEnding(const Save *p) {
    return told(p, TOPIC_ORRIN_CHAIR);
}
bool hasLenToy(const Save *p) {
    return told(p, TOPIC_LEN_CALL);
}
bool hasTorTree(const Save *p) {
    return told(p, TOPIC_IVI_PICTURE);
}
bool knowsMoth(const Save *p) {
    return told(p, TOPIC_PIP_MOTH);
}
bool knowsTheShoes(const Save *p) {
    return told(p, TOPIC_BESS_DAD);
}
bool rescuedBirds(const Save *p) {
    return told(p, TOPIC_BESS_CHILD);
}
bool metWriter(const Save *p) {
    return told(p, TOPIC_BESS_POST);
}
bool listenerKnown(const Save *p) {
    return p->listener || told(p, TOPIC_IVI_DRUMS);
}
bool tableKnown(const Save *p) {
    return told(p, TOPIC_MARN_HANDLE) || told(p, TOPIC_PIP_NOTE);
}
bool invitedInside(const Save *p) {
    return told(p, TOPIC_MARN_PLACE);
}
int tableSteps(const Save *p) {
    return told(p, TOPIC_PIP_NOTE) | (told(p, TOPIC_MARN_HANDLE) << 1) |
           (told(p, TOPIC_TALLA_BOWL) << 2) | (invitedInside(p) << 3);
}

bool validConversations(const Save *p) {
    if ((unsigned)p->breakfast > TABLE_DOOR || (p->breakfast && !invitedInside(p)) ||
        (p->tracked == Q_TABLE && !hasLead(p, Q_TABLE) && !tableKnown(p)))
        return false;
    if ((p->dispatch & PENNY_REST) && !linedBasket(p))
        return false;
    if (p->tracked == Q_BASKET && !hasLead(p, Q_BASKET) && !told(p, TOPIC_IRIS_BED))
        return false;
    for (int i = 0; i < CONTACTS; i++) {
        uint32_t bits = p->conversations[i];
        if (!bits)
            continue;
        const Speaker *s = speakers + i;
        if (!(bits & 1) || (bits & ~s->mask) || !canDiscuss(p, s->site))
            return false;
        for (int n = s->first; n < s->first + s->count; ++n)
            if (told(p, topics[n].key) && !available(p, topics + n))
                return false;
    }
    return true;
}

// Questions keep the same positions until the list is reopened. Advancing
// the highlighted question never reveals a fact to the listener.
static const Topic *question(const Game *g, int row, int *count) {
    const Speaker *s = person(g->dialog);
    int n = 0;
    const Topic *choice = NULL;
    if (s)
        for (int i = s->first; i < s->first + s->count; ++i) {
            const Topic *t = topics + i;
            if (available(&g->p, t) && n++ == row)
                choice = t;
        }
    if (count)
        *count = n;
    return choice;
}
int questionCount(const Game *g) {
    int count;
    question(g, -1, &count);
    return count;
}
Question questionAt(const Game *g, int row) {
    const Topic *t = question(g, row, NULL);
    if (!t)
        return (Question){0};
    const char *ask = t->ask;
    if (t->key == TOPIC_TALLA_ECHO && metWriter(&g->p))
        ask = "The child made it. I met the writer.";
    if (t->key == TOPIC_KIT_RUN && g->p.lamps >= LOFT_LIT)
        ask = "Can you see the new lights?";
    return (Question){ask, told(&g->p, t->key)};
}

void askAround(Game *g, int site) {
    if (!canDiscuss(&g->p, site))
        return;
    introduce(g, site);
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = QUESTIONS;
    g->stories.topic = 0;
    int n = questionCount(g);
    for (int i = 0; i < n; i++)
        if (!questionAt(g, i).heard) {
            g->stories.topic = i;
            break;
        }
    g->speaking = 600;
    g->notice = 0;
    g->sound = RUSTLE;
}

void converse(Game *g, unsigned h) {
    if (h & B) {
        storyInput(g, B);
        return;
    }
    if ((h & X) && askForStory(g, g->dialog))
        return;
    if (g->stories.mode == ANSWERING) {
        if (h & A) {
            g->stories.mode = QUESTIONS;
            g->speaking = 600;
        }
        return;
    }
    int n = questionCount(g);
    if (!n)
        return;
    int row = g->stories.topic;
    if (h & (UP | DOWN)) {
        g->stories.topic = (row + n + ((h & UP) ? -1 : 1)) % n;
        return;
    }
    const Topic *t = question(g, row, NULL);
    if (!t || !(h & A))
        return;
    Save *p = &g->p;
    bool first = !told(p, t->key);
    const char *line = t->later && happened(p, t->overtaken) ? t->later : first ? t->reply : t->again;
    if (first) {
        bool prior = tableKnown(p);
        p->conversations[t->key / 32 - 1] |= 1u << (t->key % 32);
        if (t->key == TOPIC_IVI_DRUMS)
            leadQuest(g, Q_LISTENER);
        if (t->key == TOPIC_IRIS_BED)
            leadQuest(g, Q_BASKET);
        if (!prior && tableKnown(p))
            leadQuest(g, Q_TABLE);
        g->save = 1;
        g->sound = CHIME;
        if (t->key == TOPIC_KIT_RUN || t->key == TOPIC_BESS_WINGS)
            askForLight(g);
    }
    if (t->key == TOPIC_IVI_DRUMS && (p->listener & WHITE_SKETCH)) {
        line = p->listener & MOSS_GIFT ? "Now the children are tapping it on their plates. Tor's "
                                         "got his spoon ready before the soup is out."
                                       : "Your sketch! Those little leaves caught in the tines. "
                                         "Could you hear them when the stag turned his head?";
    } else if (t->key == TOPIC_TALLA_ECHO && metWriter(p)) {
        line = first ? "Alive? Good. A hammer on that rim would go right through your teeth. Let's "
                       "keep the name out of the books a little longer."
                     : "I'm glad you found each other. No names. Somebody went to a lot of trouble "
                       "to hide that passenger.";
    } else if ((t->key == TOPIC_IRIS_BED || t->key == TOPIC_LEN_NEST) && linedBasket(p)) {
        line = t->key == TOPIC_IRIS_BED
                   ? "In her basket. The first night I kept waking up to put my hand on the coil. "
                     "Didn't feel right without a beetle."
                   : "She fits? Good. If the wren asks, I put out the usual amount.";
    } else if (t->key == TOPIC_IRIS_BED && spareWool(p)) {
        line = "Is that wool I can smell? Wait till you see what I've woven for her.";
    } else if (t->key == TOPIC_LEN_NEST && !first) {
        line = "Take it to Iris by the orange wagon. If the wren asks, I put out the usual amount.";
    } else if ((t->key == TOPIC_KIT_RUN || t->key == TOPIC_BESS_WINGS) && p->lamps >= TERN_SENT) {
        line = p->lamps >= LOFT_LIT
                   ? (g->dialog == BESS ? "Brass can teach the little ones now. Last time I had a "
                                          "whole family of fire-terns there was a spark in my soup."
                                        : "If the fog comes in I'll still see three pools of gold. "
                                          "Makes me want to step very carefully.")
                   : "Find the last lamp you lit. If you've gone ahead, ring the next bell and "
                     "give him a moment. Fire-terns hear for miles.";
    } else if (!first && (t->key == TOPIC_PIP_NOTE || t->key == TOPIC_MARN_HANDLE ||
                          t->key == TOPIC_TALLA_BOWL || t->key == TOPIC_MARN_PLACE)) {
        const char *news = rememberLadle(p, g->dialog);
        if (news)
            line = news;
    }
    g->stories.mode = ANSWERING;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}

// Do not ask for an object again after it has been returned, or assume
// that Marn knows what Pip did before the two actually sit down.
const char *rememberLadle(const Save *p, int site) {
    bool duck = p->breakfast == TABLE_DUCK;
    if (site == PIP && told(p, TOPIC_PIP_NOTE)) {
        if (p->breakfast)
            return duck ? "Marn says that's the first duck to come out of the soup smiling."
                        : "There's a door on Marn's ladle. If you hold it up to the fire, it looks like somebody's home.";
        if (invitedInside(p))
            return "You're coming to breakfast, aren't you? I've had a whole speech ready since "
                   "yesterday. Three words. I've got two of them.";
        if (told(p, TOPIC_MARN_HANDLE))
            return told(p, TOPIC_TALLA_BOWL)
                       ? "You've got the bowl. I'll bring the note. Meet you at the Kettle."
                       : "So Marn kept the handle. Could we ask Talla to make a new bowl? I want "
                         "to tell Marn myself.";
    }
    if (site == INNKEEPER && told(p, TOPIC_MARN_HANDLE)) {
        if (p->breakfast)
            return duck ? "There's a little brass duck on my ladle. He goes for a swim every "
                          "morning."
                        : "An open door, right in the palm of my hand. I feel it whenever I stir "
                          "the pot.";
        if (invitedInside(p))
            return "Pick any morning. Go inside the Copper Kettle and take a seat by the blue jug. "
                   "I'll round up the others.";
        if (told(p, TOPIC_TALLA_BOWL))
            return "What's that you've got there? I know Talla's hammer marks. Go on, show me.";
    }
    if (site == SMITH && invitedInside(p) && !p->breakfast)
        return "I'll find Pip. You get to the Kettle and save us two stools by the blue jug.";
    if (site == SMITH && p->breakfast)
        return duck ? "The duck was Pip's first try at a nail. Now every child in the village "
                      "wants a nail like it."
                    : "I made the door with my smallest punch. Made a second one for the forge.";
    return NULL;
}
