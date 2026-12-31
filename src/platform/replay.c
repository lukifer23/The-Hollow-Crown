#include "platform.h"
#include "conversations.h"
#include "room.h"
#include "fieldcraft.h"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>

// Replays use real simulation commands. Accept the original four columns
// and the extended form with two analog camera axes.
bool readCommand(FILE *f, Cmd *out) {
    char line[144];
    if (!fgets(line, sizeof line, f) || !strchr(line, '\n'))
        return false;
    char *p = line, *end;
    double values[6] = {0};
    int n = 0;
    while (n < 6) {
        while (isspace((unsigned char)*p))
            ++p;
        if (!*p)
            break;
        errno = 0;
        double v = strtod(p, &end);
        if (errno || p == end || !isfinite(v) || !isspace((unsigned char)*end))
            return false;
        if (n < 2 && fabs(v) > 1.01)
            return false;
        if ((n == 2 || n == 3) && (v < 0 || v >= 2 * WONDER || v != (int)v))
            return false;
        if (n >= 4 && fabs(v) > 50)
            return false;
        values[n++] = v;
        p = end;
    }
    while (isspace((unsigned char)*p))
        ++p;
    if (*p || (n != 4 && n != 6))
        return false;
    *out =
        (Cmd){values[0], values[1], values[4], values[5], (unsigned)values[2], (unsigned)values[3]};
    return true;
}

static bool greyDelivered(const Save *s, const Save *p, bool held) {
    unsigned route = held ? OPENED_PACK | HELD_PACK | FAST_BELLOWS | CLEAR_GUARD
                          : SOUTH_SCREEN | NORTH_SCREEN | DEAD_FIRE | KETTLE_FAR | MISLED_PACK |
                            (3 * LEFT_MASS) | RIGHT_MASS | LEFT_LETTER;
    unsigned path = GREY_ARRIVAL | MET_PELLEN | SEEN_BELLOWS | MET_NERIS | SEEN_UPPER |
                    BOTH_HEARTS | SAW_RETURN | SHORT_LIFT | BOX_OPEN | GREY_RETURN | DRY_SATCHEL;
    return s->bellows == (path | route) &&
           s->bellows == p->bellows && completed(s, Q_BELLOWS);
}

static bool heardBells(const Save *s, const Save *p, bool rose) {
    unsigned route = rose ? 3 * ROSE_STEP | ROSE_UNLATCHED | DEBT_PIPE
                          : UP_TO_PRISM | ALL_THE_NAMES | DEBT_PEAL | (CASE_NOTE << KEEPER_LEAF);
    unsigned common = CASE_BEGUN | (CASE_NOTE << LEVY_LEAF) | (CASE_NOTE << MOUSE_LEAF) |
                      (CASE_NOTE << SEAL_LEAF) | (CASE_NOTE << MAP_LEAF) | (CASE_NOTE << TEXT_LEAF) |
                      DEBT_FIRE | ENTERED_NAVE | AT_THE_WELL | PRISM_STEP | (2 * GUTTER_STEP) |
                      WEIGHED_DROP | DEBT_THEORY | BILL_STRUCK | TITLE_ROLL | MOUSE_SUPPER;
    return greyDelivered(s, p, rose) &&
           s->debt == (common | route) && p->debt == s->debt && completed(s, Q_DEBT);
}

static bool eastWheel(const Save *s, const Save *p, bool old) {
    unsigned worked = TO_THE_WORKS | MET_MALKA | THREE_COLD | TWO_WARM | FIRST_JAW | TWIN_JAWS |
                      SAW_STORE | MET_RUSK | (DRIFT_HOME * DRIFT_STEP) | SAW_BEDS | FOUND_SEAM |
                      (2 * WEST_CUT) | EAST_CUT |
                      CHANNEL_CUT;
    unsigned route = old ? LOAD_STRUCK | TRUE_TEMPER | (OPEN_SEAM * WHEEL_STEP)
                         : LOAD_DIVERTED | (OLD_FLOAT * WHEEL_STEP);
    return heardBells(s, p, old) && p->tracked == s->tracked &&
           s->furnace == (worked | route) && p->furnace == s->furnace && completed(s, Q_FURNACE);
}

static bool fourthBell(const Save *s, const Save *p, bool old) {
    unsigned common = INTO_RELAY | READ_WRIT | TRIED_BRICK | OATH_MADE;
    unsigned path = old ? SEEN_WALK | MET_VESKA | LIT_LOFT | (PIPE_PROOF * ANSWER_STEP) |
                              ON_THE_STREET | (0x43c3u * PULL_STEP)
                        : (SEALED_REPLY * ANSWER_STEP) | (0x1696u * PULL_STEP);
    return eastWheel(s, p, old) && s->audience == (common | path) && p->audience == s->audience &&
           completed(s, Q_AUDIENCE);
}

static bool ordinaryMorning(const Save *s, const Save *p, bool old, bool returned) {
    unsigned shared = INTO_COURT | FIRES_EVEN | FIRST_GEAR | LAST_GEAR | SEEN_TABLE;
    unsigned path = old ? BY_GLOVE * (LOW_STEP | HIGH_STEP) | WATCHED_FIRE | 2 * PLATE_STEP
                        : DOWN_PLUMB | PLUMMET | BY_CREWS * (LOW_STEP | HIGH_STEP) |
                              STREET_FIRES | 3 * PLATE_STEP;
    if (returned)
        path |= DOWN_PLUMB | PLUMMET;
    return fourthBell(s, p, old) && s->palace == (shared | path) && p->palace == s->palace &&
           completed(s, Q_WINTER) && completed(p, Q_WINTER);
}

static bool lastWatch(const Save *s, const Save *p, bool old, bool returned) {
    unsigned stamps = old ? FORGE_CLEAR | GUARD_CLEAR : ROAD_CLEAR | SLED_CLEAR;
    unsigned tools = old ? APPLE_SHELTER : BELL_KEPT | RESCUE_FIRST | LETTER_LANDED | SOCKS_SENT;
    // The old traveler put off the vault until after the final letter.
    // Keep both exact checkpoints, including what was left behind.
    if (returned)
        tools |= BELL_KEPT;
    unsigned expected = stamps | (stamps << 4) | WINTER_FRAME | tools;
    return ordinaryMorning(s, p, old, returned) && completed(s,Q_WATCHFIRE) && completed(p,Q_WATCHFIRE) &&
           s->watchfire == expected && p->watchfire == s->watchfire && !s->whiteTrip &&
           !s->lastTrip && !p->whiteTrip && !p->lastTrip && p->xp == s->xp;
}

bool verifyRun(const Game *g, const char *name) {
    Save s = {0};
    const Save *p = &g->p;
    if (g->page != PLAY || load(g->slot, &s) != SLOT_READY || p->area != s.area || p->flags != s.flags ||
        s.gold != p->gold || s.xp != p->xp)
        return false;
    if (!strcmp(name, "story")) {
        int required =
            DEED | COMPANION | PAID | HATCH | BOSS | WOOD | ARMED | HEARD | PRINTS | OPEN;
        return s.area == FIELD && (s.flags & required) == required && s.stored == 1 &&
               s.gold == 61 && s.xp == 180 && s.seals == BOTH_KEYS;
    }
    if (!strcmp(name, "village"))
        return s.area == FIELD && s.flags == (HEARD | ARMED) && s.catches == 1 &&
               s.fish == 1 && p->fish == s.fish && s.weapon == SWORD && s.xp == 10;
    if (!strcmp(name, "lamp"))
        return s.area == FIELD && completed(&s, Q_LAMP) && s.rabbitName && s.rabbitBond == 1 &&
               following(&s, HARE) && !s.weapon && s.gold == 25 && s.xp == 70;
    if (!strcmp(name, "market"))
        return s.area == INN && s.quick == NECTAR && s.cordial == 2 && !s.herbs && !s.honey &&
               (s.harvest & sourceAt(HIVE1)->bit) && (s.picked & (1 << (HERB2 - HERB1))) &&
               !s.fish && s.catches == 1 && s.gold == 6 && s.xp == 20;
    if (!strcmp(name, "hunt"))
        return s.area == FIELD && completed(&s, Q_ROAD) && s.tracked == Q_ROAD &&
               s.cleared == 3 && s.gold == 52 && s.xp == 129;
    if (!strcmp(name, "score"))
        return s.area == FIELD && s.tracked == Q_SCORE && completed(&s, Q_SCORE) &&
               s.histories == 3 && s.melody == VERSES && !s.weapon && s.xp == 65 && !s.gold;
    if (!strcmp(name, "flags")) {
        Point home = flagPoint(&s, HOME_BELL);
        return s.area == FIELD && !s.followFlag && s.flagsOnMap[0].set &&
               s.flagsOnMap[0].z == -592 && !s.flagsOnMap[1].set && !s.flagsOnMap[2].set &&
               !s.flagsOnMap[3].set && p->flagsOnMap[0].x == s.flagsOnMap[0].x && !g->pin &&
               !s.flags && !s.xp && s.flagsOnMap[0].x == 45 &&
               dist(s.x - home.x, s.z - home.z) < 2.4f && valid(p);
    }
    if (!strcmp(name, "decorator"))
        return s.area == HOME && s.room.read == 3 && orrinEnding(&s) &&
               placedAt(&s, READING_CHAIR) == BAY_FIRST && s.room.item[SEED_CHEST] == PUT_AWAY &&
               s.xp == 293 && s.gold == 71 && s.breakfast == TABLE_DUCK && s.resting == 3 &&
               !s.honey && !s.glass && knowsMoth(&s) && placedAt(&s, HARE_BASKET) == BAY_LAST &&
               placedAt(&s, WING_NEST) == BAY_FIRST + 2 &&
               placedAt(&s, MOTH_SPINNER) == WEST_GLASS &&
               placedAt(&s, BRASS_WORK) == RIGHT_LEDGE &&
               !memcmp(s.room.item, p->room.item, sizeof s.room.item) &&
               p->room.read == s.room.read &&
               !memcmp(s.conversations, p->conversations, sizeof s.conversations) && valid(p);
    if (!strcmp(name, "tern"))
        return s.area==FIELD && s.lamps==LAMPS_KEPT && s.xp==28 && s.teaSet==CUP_SUN && s.lamps==p->lamps &&
               !s.flags && !s.line && s.tracked==Q_TERN && (s.bySun>>16)==3 &&
               (s.nightTales>>16)==3 && (s.dawnTales>>16)==3 && metBefore(&s,KIT) && valid(p);
    if (!strcmp(name, "barley"))
        return s.area == FIELD && s.carriage == CART_OPEN && s.chimes == CART_SONG &&
               s.tracked == Q_CART && s.xp == 32 && !s.flags && !s.weapon && !s.gold &&
               p->chimes == s.chimes && p->carriage == s.carriage &&
               !memcmp(s.conversations, p->conversations, sizeof s.conversations) && valid(p);
    if (!strcmp(name, "hurdle"))
        return s.area == FIELD && s.xp == 80 && !s.gold && s.flags == (HEARD | ARMED) && s.weapon == SWORD &&
               s.drove == (DROVE_HEARD | DROVE_SILENT | DROVE_OPEN) &&
               p->drove == s.drove && s.tracked == Q_BELL && completed(&s, Q_TEETH) && valid(p);
    if (!strcmp(name, "knocker") || !strcmp(name, "cushion") || !strcmp(name, "innkeys")) {
        bool owner = !strcmp(name, "innkeys");
        bool west = owner || !strcmp(name, "knocker");
        unsigned survey = TURN_HERE | READ_ENDS | PAIR_PRINT |
                          (west ? WITH_OLWEN | SAW_GLASS | SET_GLASS | DRY_WALK :
                                  WITH_CORIN | WOUND_HARES | STOPPED_HARES | MAIL_COACH);
        unsigned post = GOOSE_BAG | BOTH_DELIVERED | SHARED_MORNING | HOT_PLATE | (west ? 0 : EAST_FIRST);
        const Site *box = sites + ROADHOUSE_BOX;
        return s.turn == survey && p->turn == survey && s.area == BELLWATER &&
               dist(s.x - box->x, s.z - box->z) < TALK_RANGE &&
               s.xp == (owner ? 878 : west ? 400 : 440) && p->xp == s.xp &&
               s.gold == (owner ? 189 : 0) && s.flags == (owner ? ARMED : west ? 0 : HEARD | ARMED) &&
               s.inn == p->inn && s.innTill == p->innTill && s.innLarder == p->innLarder &&
               (owner ? (s.inn & INN_OPENED) && mendedCount(&s) == REPAIRS && windowSign(s.roadLamps, 1) == TIN_CUP :
                        !(s.inn & OWN_INN)) &&
               s.tracked == (west ? Q_POSTSCRIPT : Q_BELL) && p->tracked == s.tracked &&
               s.lateCart == p->lateCart && s.roadLamps == p->roadLamps && s.postscript == post && p->postscript == post &&
               completed(&s, Q_LAST_CART) && completed(&s, Q_RUFUS) && completed(&s, Q_TURN) &&
               completed(&s, Q_POSTSCRIPT) && valid(p);
    }
    if (!strcmp(name, "turnglass") || !strcmp(name, "turnbell")) {
        bool walk = !strcmp(name, "turnglass");
        unsigned k = TURN_HERE | READ_ENDS | PAIR_PRINT |
                     (walk ? WITH_OLWEN | SAW_GLASS | SET_GLASS | DRY_WALK :
                             WITH_CORIN | WOUND_HARES | STOPPED_HARES | MAIL_COACH);
        const Site *at = sites + (walk ? TURN_RIVERSIDE : TURN_WAYSIDE);
        return s.turn == k && p->turn == k && s.area == at->area &&
               dist(s.x - at->x, s.z - at->z) < TALK_RANGE &&
               s.xp == (walk ? 310 : 350) && !s.gold && s.flags == (walk ? 0 : HEARD | ARMED) &&
               s.tracked == (walk ? Q_TURN : Q_BELL) && p->tracked == s.tracked &&
               s.lateCart == p->lateCart && s.roadLamps == p->roadLamps &&
               completed(&s, Q_LAST_CART) && completed(&s, Q_RUFUS) && completed(&s, Q_TURN) && valid(p);
    }
    if (!strcmp(name, "lampglass") || !strcmp(name, "nightride")) {
        bool west = !strcmp(name, "lampglass");
        unsigned trip = AVIS_SIGN | AVIS_NOTE | AVIS_HERE | AVIS_HOME |
            (west ? AVIS_WOOL | AVIS_WAIT | AVIS_RUBBINGS | 21 * AVIS_CART : 42 * AVIS_CART);
        unsigned tin = NIGHT_RUN | LAMP_AGREED | (west ? TIN_CRESCENT * AT_KETTLE + TIN_MITT * AT_BELLWATER :
                       LAMP_PASSED + TIN_MITT * AT_KETTLE + TIN_CRESCENT * AT_BELLWATER);
        const Site *at = sites + (west ? THREE_BOWLS : KETTLE_LIGHT);
        return s.area == FIELD && s.xp == (west ? 230 : 240) && !s.gold &&
               s.flags == (west ? 0 : HEARD | ARMED) && s.tracked == (west ? Q_RUFUS : Q_BELL) &&
               s.lateCart == p->lateCart && s.roadLamps == p->roadLamps && (s.lateCart & ~AVIS_DAWN) == trip &&
               (s.roadLamps & ~LAMP_DAWN) == tin && completed(&s, Q_LAST_CART) && completed(&s, Q_RUFUS) &&
               dist(s.x - at->x, s.z - at->z) < TALK_RANGE && valid(p);
    }
    if (!strcmp(name, "shutters")) {
        unsigned trip = AVIS_NOTE | AVIS_WOOL | AVIS_SIGN | AVIS_WAIT | AVIS_HERE | AVIS_HOME |
                        AVIS_RUBBINGS | AVIS_CART * (1 + 4 + 16);
        return s.area == FIELD && s.xp == 170 && !s.gold && !s.flags && s.tracked == Q_LAST_CART &&
               (s.lateCart & ~AVIS_DAWN) == trip && s.lateCart == p->lateCart &&
               completed(&s, Q_LAST_CART) && s.hp == 100 && valid(p) &&
               dist(s.x - sites[THREE_BOWLS].x, s.z - sites[THREE_BOWLS].z) < TALK_RANGE;
    }
    if (!strcmp(name, "gatewatch")) {
        unsigned trip = AVIS_SIGN | AVIS_HERE | AVIS_HOME | AVIS_CART * 2 * (1 + 4 + 16);
        return s.area == FIELD && s.xp == 180 && !s.gold && s.flags == (HEARD | ARMED) &&
               s.tracked == Q_BELL && s.weapon == SWORD && completed(&s, Q_LAST_CART) &&
               (s.lateCart & ~(AVIS_NOTE | AVIS_DAWN)) == trip && s.lateCart == p->lateCart &&
               dist(s.x - sites[THREE_BOWLS].x, s.z - sites[THREE_BOWLS].z) < TALK_RANGE;
    }
    if (!strcmp(name, "cloudcup"))
        return s.area == FIELD && s.xp == 388 && s.gold == 61 && s.tracked == p->tracked &&
               s.tracked == Q_RIVER && s.pets == p->pets && (s.pets & WALKIES) &&
               (s.pets & ON_SHOULDER) && wildNoted(&s, PUDDLE_FROG) &&
               s.picnic == (MICE_OVER | 4 * FIRST_SAIL) && s.picnic == p->picnic &&
               completed(&s, Q_BUTTON) && weatherAt(&s).rain > .25f && valid(p) &&
               dist(s.x - sites[BUTTON_TUB].x, s.z - sites[BUTTON_TUB].z) < TALK_RANGE;
    if (!strcmp(name, "goodhands")) // Everything handed in, and one slip at half pay
        return s.area == FIELD && (s.flags & PAID) && !heldJob(&s, DELIVER) && !heldJob(&s, LOOKOUT) &&
               s.jobs[DELIVER] >> 19 >= 3 && s.jobs[LOOKOUT] >> 19 >= 2 && !s.followWork && valid(p);
    if (!strcmp(name, "captainsround"))
        return s.area == OWLHOLD && wardenRank(&s) == 4 && !heldJob(&s, HUNT) && s.jobs[HUNT] >> 19 && !s.followWork && valid(p);
    if (!strcmp(name, "onelamp"))
        return s.area == OWLHOLD && s.outfit == WARDEN_PLATE && longReady(&s) && lampTrail(&s) == OWL_CARVED && s.crypt == CRYPT_BITS &&
               completed(&s, Q_KEEPER) && s.xp >= 386 && s.xp == p->xp && s.gold == p->gold && valid(p);
    if (!strcmp(name, "oldfriend")) // Both ways of standing up to her, and home none the richer
        return s.area == TRAINING && s.badges == GRADUATED && s.bestBout > 0 && stoodUp(&s) &&
               (s.rival & (HELD_FLOOR | CALLED_FLOOR)) == (HELD_FLOOR | CALLED_FLOOR) && s.rival == p->rival &&
               s.xp == p->xp && s.gold == p->gold && !g->bout.running && valid(p);
    if (!strcmp(name, "wayside")) // A walk, and nothing to show for it but a rest
        return s.area == FIELD && !s.xp && !s.gold && !s.flags && s.hp == 100 && valid(p) &&
               dist(s.x - sites[STOP_WIND_SEAT].x, s.z - sites[STOP_WIND_SEAT].z) < TALK_RANGE;
    if (!strcmp(name, "plimsoll"))
        return s.area == FIELD && s.xp == 80 && !s.gold && !s.flags && s.tracked == Q_BUTTON &&
               s.picnic == (MICE_OVER | 2 * FIRST_SAIL) && s.picnic == p->picnic &&
               completed(&s, Q_BUTTON) && !s.parcels && valid(p) &&
               dist(s.x - sites[BUTTON_TUB].x, s.z - sites[BUTTON_TUB].z) < TALK_RANGE;
    if (!strcmp(name, "beeline") || !strcmp(name, "hinges")) {
        bool inn = !strcmp(name, "hinges");
        unsigned bills = BOTH_LABELS | NEW_PLATE | BOTH_FITTED |
                         (inn ? INN_FIRST | (TRADE_SENT << INN_TRADE) : TRADE_SENT | RETURN_BOUGHT);
        return s.area == (inn ? WINDMERE : FIELD) && s.xp == 120 && s.xp == p->xp &&
               s.gold == (inn ? 7 : 2) && s.gold == p->gold &&
               s.tracked == Q_ADDRESS && s.parcels == p->parcels && s.parcels == bills &&
               completed(&s, Q_ADDRESS) && !s.partnership && !(s.inn & OWN_INN) &&
               !s.fish && !s.glass && !s.supper && s.catches == inn && s.tea == 2 + !inn && valid(p);
    }
    if (!strcmp(name, "scull"))
        return s.area == FIELD && s.xp == 234 && !s.flags && !s.weapon && !s.gold &&
               s.tracked == Q_DRIVER && completed(&s, Q_LIGHT) && completed(&s, Q_DRIVER) &&
               s.trials == YARD_ENTERED && s.convoy == p->convoy &&
               s.convoy == (DRIVER_NOTE | DRIVER_CUP | 7 * (BLUE_ROAD | RED_ROAD | BLUE_SMOOTH | RED_SMOOTH) |
                            5 * (PAPER_TRY | CART_SKILL) | DRIVER_TITLE * WORN_TITLE) &&
               metBefore(&s, SMITH) && !memcmp(s.conversations, p->conversations, sizeof s.conversations) &&
               valid(p);
    if (!strcmp(name, "pennant"))
        return s.area == OWLHOLD && s.xp == 234 && !s.weapon && !s.flags && !s.gold &&
               s.tracked == Q_DRIVER && completed(&s, Q_LIGHT) && completed(&s, Q_DRIVER) &&
               s.trials == YARD_ENTERED && s.convoy == p->convoy &&
               s.convoy == (DRIVER_NOTE | DRIVER_CUP | 7 * BLUE_ROAD | 7 * BLUE_SMOOTH |
                            PAPER_TRY | CART_SKILL | WORN_TITLE) && valid(p);
    if (!strcmp(name, "portrait")) {
        Save other;
        return !g->slot && load(1, &other) == SLOT_READY && valid(&other) && !other.weapon &&
               !other.drove && !other.xp && !other.spare && !other.flags && s.area == FIELD && s.xp == 10 && !s.gold && s.flags == (HEARD | ARMED) &&
               s.weapon == SWORD && p->weapon == s.weapon && !s.spare && !p->spare &&
               s.tracked == Q_BELL && s.tracked == p->tracked && !g->pin &&
               s.drove == DROVE_HEARD && s.drove == p->drove && !completed(&s, Q_TEETH) && valid(p);
    }
    if (!strcmp(name, "whistle"))
        return s.area == FIELD && s.xp == 70 && !s.gold && !s.flags && !s.weapon &&
               s.drove == (DROVE_HEARD | DROVE_REED | DROVE_PIN | DROVE_OPEN | DROVE_LOWER) &&
               p->drove == s.drove && s.tracked == Q_TEETH && completed(&s, Q_TEETH) && valid(p);
    if (!strcmp(name, "duckling"))
        return s.area == FIELD && s.xp == 125 && !s.gold && !s.flags && !s.weapon &&
               s.wheel == (MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS) &&
               s.lid == (PIP_DESIGN | EXTRA_LID | IVI_FELT | LID_LEVEL | BILL_EAST | MARN_FED | TAP_TWICE) &&
               s.tracked == Q_LID && s.wheel == p->wheel && s.lid == p->lid && supperTime(&s) &&
               metBefore(&s, PIP) && metBefore(&s, HEALER) && metBefore(&s, INNKEEPER) &&
               completed(&s, Q_LID) && completed(&s, Q_WHEEL) && valid(p);
    if (!strcmp(name, "pail"))
        return s.area == FIELD && s.xp == 75 && !s.gold && s.flags == ARMED && p->flags == s.flags &&
               completed(&s, Q_WHEEL) && s.wheel == p->wheel && !s.glass &&
               s.cordial == 2 && p->cordial == 2 && !s.honey && !p->honey &&
               s.wheel == (RIM_UNIT * YARD_RIM | MET_JEMIMA | HOOP_QUIET | ON_AXLE |
                           CART_UNIT * CART_TICKS | GOODS_IN | TALLA_ORDER | WATER_MUSIC |
                           VICO_RECEIPT) && valid(p);
    if (!strcmp(name, "signs"))
        return s.area == FIELD && !s.flags && s.xp == 3 && seenPlace(&s, GOLDEN_MILL) &&
               s.tracked == Q_BELL && !s.followFlag && !s.followPlace && onSign(&s, WATCH_SEAL) &&
               !visitedPlace(&s, WATCH_SEAL) && onSign(&s, SHAREHOUSE) && valid(p);
    if (!strcmp(name, "bounties"))
        return s.area == FIELD && !s.flags && !s.weapon && !s.xp && s.gold == 37 && !s.herbs &&
               s.tracked == Q_BELL && !anyPages(s.leads) && !heldJob(&s, GATHER) &&
               !heldJob(&s, ESCORT) && offeredJob(&s, GATHER) == SWEET_LOAF &&
               offeredJob(&s, ESCORT) == GOOSE_PROFESSOR && !memcmp(s.jobs, p->jobs, sizeof s.jobs) &&
               valid(p);
    if (!strcmp(name, "wolfpack"))
        return s.area == FIELD && s.weapon == SWORD && s.gold == 13 && s.xp == 5 && !s.cleared &&
               !(s.flags & WOOD) && offeredJob(&s, HUNT) == LANE_WOLVES &&
               !memcmp(s.jobs, p->jobs, sizeof s.jobs) && valid(p);
    if (!strcmp(name, "notices"))
        return s.area == GREAT_HALL && !s.flags && !s.weapon && !s.xp && s.sail == HEARD_KID &&
               s.watch == WATCH_GLASS && s.tracked == Q_SHADOW && !anyPages(s.leads) &&
               !anyPages(activeLeads(p)) && journalCount(&s) == Q_VANISHED + 2 && valid(p);
    if (!strcmp(name, "tideletter"))
        return s.area == BELLBOUGH && !s.flags && !s.weapon && !s.gold && s.xp == 58 &&
               (s.knock & ~(SENT_SUPPER | TRIAL_NOTES)) == s.knock && s.knock == p->knock &&
               s.knock == (KNOCK_BITS & ~(SENT_SUPPER | TRIAL_NOTES)) && s.boughSites == 1023 &&
               metBefore(&s, JOSS) && metBefore(&s, TANSY) &&
               !memcmp(s.conversations, p->conversations, sizeof s.conversations) &&
               completed(&s, Q_KNOCK) && valid(p);
    if (!strcmp(name, "footprints"))
        return s.area == OWLHOLD && !s.flags && !s.weapon && !s.gold && s.soup == 1 &&
               s.tracked == Q_TRACKS && completed(&s, Q_TRACKS) && s.tracks == p->tracks &&
               s.tracks == TRACK_BITS && s.march == p->march && s.outfit == WARDEN_SASH &&
               p->outfit == s.outfit && research(&s, LEAF_TOAST) >= PICTURE &&
               research(&s, LEAF_LANTERN) >= PICTURE && research(&s, LEAF_OTTER) >= PICTURE &&
               research(&s, LEAF_CURTSEY) >= PICTURE && research(&s, LEAF_HUSHFIN) >= PICTURE &&
               s.marchCatch[0] == 1 && s.marchCatch[1] == 1 && valid(p);
    if (!strcmp(name, "keeper"))
        return !s.flags && !s.weapon && !s.gold && s.xp == 226 && s.tracked == Q_KEEPER &&
               completed(&s, Q_KEEPER) && s.choir == (CHOIR_BITS & ~BELL_STAYS) &&
               s.choir == p->choir && !s.crypt && s.outfit == FERRY_COAT && p->outfit == s.outfit &&
               valid(p);
    if (!strcmp(name, "riverjobs"))
        return !s.weapon && s.gold == 39 && s.xp == 226 && completed(&s, Q_KEEPER) &&
               (s.choir & BELL_CHOSEN) == BELL_STAYS && s.choir == p->choir &&
               !memcmp(s.jobs, p->jobs, sizeof s.jobs) && s.jobs[DELIVER] && s.jobs[LOOKOUT] &&
               s.jobs[ESCORT] && !heldJob(&s, DELIVER) && !heldJob(&s, LOOKOUT) &&
               !heldJob(&s, ESCORT) && valid(p);
    if (!strcmp(name, "shortstraw") || !strcmp(name, "loosescrew")) {
        bool yard = !strcmp(name, "shortstraw");
        unsigned marks = (BOUT_MARK | CLEAN_MARK | BRIDGE_MARK) * 7;
        if (yard ? s.area != OWLHOLD || s.trials != p->trials || !completed(&s, Q_TRIALS) ||
                   (s.trials & marks) != marks || (s.flags & ARMED)
                 : s.area != FIELD || s.hp != 100 || s.badges != GRADUATED || !mirrorShield(&s) ||
                   s.rookTime != p->rookTime || s.boltTime != p->boltTime || s.kiteTime != p->kiteTime ||
                   s.rosettes != p->rosettes || g->parade.active)
            return false;
        return s.xp == (yard ? 234 : 100) && s.gold == (yard ? 11 : 66) &&
               p->xp == s.xp && p->gold == s.gold && s.jobs[HUNT] == (1u << 19) &&
               !s.followWork && !memcmp(s.jobs, p->jobs, sizeof s.jobs) && valid(p);
    }
    if (!strcmp(name, "twosounds"))
        return s.area == OWLHOLD && s.weapon == SWORD && s.gold == 116 && s.xp == 339 &&
               s.crypt == CRYPT_BITS && s.crypt == p->crypt && s.choir == p->choir &&
               completed(&s, Q_KEEPER) && research(&s, LEAF_UNDERTOW) == FIELD_NOTE &&
               s.jobs[HUNT] == (1u << 19) && !s.followWork &&
               !memcmp(s.jobs, p->jobs, sizeof s.jobs) && valid(p);
    // Extra recorded paths out of the same Odyssey. Check Continue
    // after both a defeat and a win that left only four health.
    if (!strncmp(name, "timing", 6)) {
        if (g->slot || g->opt.mode != 1 || !g->opt.assist || !g->opt.guide ||
            s.hp != p->hp || s.crypt != p->crypt || s.weapon != p->weapon ||
            s.sunMark != p->sunMark || s.moonMark != p->moonMark || !valid(p) ||
            !samePages(finishedStories(p), firstPages(QUEST_COUNT)))
            return false;
        if (!strcmp(name, "timing1100"))
            return s.area == CRYPT && !inDanger(p) && p->hp == 100 && (s.crypt & EAST_HOARD) &&
                   !(s.crypt & BEAT_UNDERTOW) && s.xp == 12889 && s.gold == 1060 && styleReady(p, GLASS_WALKER);
        if (s.area != CHOIR || s.crypt != CRYPT_BITS || research(&s, LEAF_UNDERTOW) != FIELD_NOTE)
            return false;
        if (!strcmp(name, "timing1230"))
            return s.gold == 1118 && s.xp == 12949 && s.hp == 4 && s.weapon == STAFF &&
                   styleReady(p, LANTERN_KEEPER);
        if (s.gold != 1119 || s.xp != 12952 || s.weapon != SWORD)
            return false;
        if (!strcmp(name, "timing1160"))
            return s.hp == 78 && styleReady(p, GLASS_WALKER);
        if (!strcmp(name, "timing1461"))
            return s.hp == 89 && styleReady(p, HEARTH_GUARD) && styleReady(p, GREENWRIGHT);
        return false;
    }
    if (!strcmp(name, "lowcrypt") || !strcmp(name, "dryshoes")) {
        bool shoes = !strcmp(name, "dryshoes");
        unsigned receipt = DRAWER_OPEN | ((unsigned)(THREAD_GOT | THREAD_HOME) << NELLS_SHOES);
        return s.area == (shoes ? FIELD : CHOIR) && s.weapon == SWORD &&
               s.gold == (shoes ? 112 : 97) && s.xp == (shoes ? 338 : 326) &&
               s.threads == (shoes ? receipt : 0) && s.threads == p->threads &&
               s.crypt == CRYPT_BITS && s.crypt == p->crypt && s.choir == p->choir &&
               completed(&s, Q_KEEPER) && research(&s, LEAF_SENTINEL) == FIELD_NOTE &&
               research(&s, LEAF_WISP) == FIELD_NOTE && research(&s, LEAF_UNDERTOW) == FIELD_NOTE &&
               valid(p);
    }
    if (!strcmp(name, "briar"))
        return s.area == OWLHOLD && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp &&
               s.gold == 158 && s.briar == BRIAR_BITS && s.briar == p->briar &&
               s.frost == p->frost && (s.frost | FROST_CRACK) == FROST_BITS &&
               research(&s, LEAF_HEDGEBACK) == FIELD_NOTE && research(&s, LEAF_GLOAMCAP) == FIELD_NOTE &&
               research(&s, LEAF_STRAW) == FIELD_NOTE && research(&s, LEAF_OLD_HEDGE) == FIELD_NOTE &&
               !s.crypt && valid(p);
    if (!strcmp(name, "thorncourt")) // Everything past Old Hedge, in one long evening
        return s.area == OWLHOLD && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp &&
               s.gold == 415 && s.wild == WILD_BITS && s.wild == p->wild && s.court == COURT_BITS &&
               s.court == p->court && wardenRank(&s) == WARDEN_CAPTAIN && s.briar == BRIAR_BITS && valid(p);
    if (!strcmp(name, "dinah"))
        return s.area == ROADHOUSE && dinahVisiting(&s) && innVisitor(&s, 2) == INN_DINAH &&
               s.flags == ARMED && s.xp == 708 && s.gold == 189 && s.tracked == Q_RUFUS &&
               s.inn == p->inn && mendedCount(&s) == REPAIRS &&
               s.innTill == p->innTill && s.innLarder == p->innLarder && s.xp == p->xp && s.gold == p->gold &&
               s.roadLamps == p->roadLamps && (s.roadLamps & RUFUS_EAST) && s.lateCart == p->lateCart &&
               completed(&s, Q_LAST_CART) && completed(&s, Q_RUFUS) && valid(p);
    if (!strcmp(name, "roadhouse")) // An inn, from the sale board to the copper lid
        return s.area == BELLWATER && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.inn == p->inn &&
               s.innTill == p->innTill && s.innLarder == p->innLarder && mendedCount(&s) == REPAIRS &&
               (s.inn & (HIRED_BRAM | HIRED_FIG | BEAT_COPPER | CELLAR_HOARD)) ==
                   (HIRED_BRAM | HIRED_FIG | BEAT_COPPER | CELLAR_HOARD) &&
               innName(&s) == 2 && innShelf(&s) == 7 && research(&s, LEAF_COPPER) == FIELD_NOTE && !s.court && valid(p);
    if (!strcmp(name, "underdeep")) // From a knitted lid to a cushion with its own lamp
        return s.area == LISTENING_MINE && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.deep == p->deep &&
               s.deep == DEEP_BITS && completed(&s, Q_DEEP) && canWear(&s, NIGHTCOAT) && s.outfit == NIGHTCOAT &&
               stock(&s, SKY_GLASS) == stock(p, SKY_GLASS) && research(&s, LEAF_BIG_DIM) == FIELD_NOTE &&
               research(&s, LEAF_NEWT) == FIELD_NOTE && s.ember == p->ember && valid(p);
    if (!strcmp(name, "muddyknees")) // Sell the first harvest, make compost with the second
        return s.area == FIELD && s.gold == 13 && s.xp == 16 && s.gold == p->gold && s.xp == p->xp &&
               s.club == p->club && madeIt(&s, COMPOST) && s.patch == p->patch && !barrowWorth(&s) &&
               bedReady(&s, 1) && bedCrop(bedAt(s.patch, 1)) == GOURD && bedAt(s.patch, 1) & WET &&
               s.finds == p->finds && knowsLike(&s, SUNBEAN) && knowsLike(&s, GOURD) &&
               s.finds >> KNOWS_FEET & 1 && nextCurio(&s, 0) < 0 && !s.spoor && valid(p);
    if (!strcmp(name, "newcomers")) // Eight favors done, a goose caught, and somebody still can't see
        return s.area == FIELD && s.gold == 48 && s.company == p->company && metNew(&s, HOLLIS_TOO) && partnerOf(&s) < 0 &&
               favorsDone(&s, JUNIPER_TOO) == FAVORS && favorsDone(&s, HOLLIS_TOO) == FAVORS - 1 && favorsDone(&s, PERRIN_TOO) == FAVORS &&
               !s.honey && !s.fish && valid(p);
    if (!strcmp(name, "roomtogrow")) // A blue cottage with a plum roof, and flowers
        return s.area == FIELD && s.gold == 6 && s.cottage == p->cottage && built(&s, WORK_PAINT) && built(&s, WORK_BOXES) && worksDone(&s) == 2 &&
               wallColor(&s) == 1 && roofColor(&s) == 3 && (s.homes & TOAST_DONE) && completed(&s, Q_BELL) && valid(p);
    if (!strcmp(name, "saltdoors")) // Four doors by the sea, and one dry cat
        return s.area == FIELD && s.calls == p->calls && callsSeen(&s) == SALT_CALLS && (s.calls & KNOT_DONE) && (s.calls & CRABS_DONE) &&
               (s.calls & TIDE_DONE) && s.gold == p->gold && valid(p);
    if (!strcmp(name, "neighbors")) // Two rows of four frames
        return s.frames == p->frames && s.gold == p->gold && sideDone(&s, SIDE_FRAMES) && valid(p);
    if (!strcmp(name, "weatherbook")) // Seven pages, an umbrella, one snowman and a tune on the box
        return s.skies == p->skies && s.skies & OWNS_UMBRELLA && skiesSeen(&s) == SKIES && snowmen(&s) == 1 && s.boxTune == p->boxTune && s.boxTune && sideDone(&s, SIDE_SKIES) && valid(p);
    if (!strcmp(name, "friends")) // Two of them out for a walk, and one asleep
        return s.area == FIELD && s.pets == p->pets && bestOfFriends(&s) && s.pets & WALKIES && s.pets & ON_SHOULDER && sideDone(&s, SIDE_FRIENDS) && s.gold == p->gold && valid(p);
    if (!strcmp(name, "fence")) // Two visits after breakfast, home with the book shut
        return s.area == HOME && s.pets == p->pets && petBond(&s, SASHA_PET) == BEST_OF_FRIENDS &&
               s.table == p->table && (s.table & RANG_HOME) && s.rabbitName == p->rabbitName &&
               samePages(finishedStories(&s), firstPages(QUEST_COUNT)) && samePages(finishedStories(p), finishedStories(&s)) &&
               myRoad(&s, 0, NULL) == ROAD_PRINTS + lifePage(&s, 0, NULL) && myRoad(p, 0, NULL) == myRoad(&s, 0, NULL) &&
               lifePage(&s, 0, NULL) > 2 &&
               !g->endingFrom && valid(p);
    if (!strcmp(name, "basketHome")) // Two pots on the wagon's account, one bottle from the purse
        return s.area == HOME && s.partnership == RUNS && s.storedHoney == 2 && p->storedHoney == 2 &&
               s.storedCordial == p->storedCordial && s.cordial && s.cordial == p->cordial && s.gold == 1013 &&
               s.travels[LEDGER_EARNED] == p->travels[LEDGER_EARNED] &&
               s.travels[LEDGER_SPENT] == p->travels[LEDGER_SPENT] &&
               samePages(finishedStories(&s), firstPages(QUEST_COUNT)) && !g->hamper.count && valid(p);
    if (!strcmp(name, "jarRound")) // Two shares, one beetle, and every jar emptied at the wagon
        return s.area == FIELD && s.partnership == RUNS && s.dispatch == p->dispatch && s.dispatch & PENNY_ROUND &&
               otherJars(&s, NULL) == ROUND_JARS && tradeShare(&s, SWEET_TRADE) == 2 && tradeShare(&s, BOWL_TRADE) == 1 &&
               !business(&s, WAGON_TRADE).waiting && s.gold == p->gold &&
               samePages(finishedStories(&s), firstPages(QUEST_COUNT)) && valid(p);
    if (!strcmp(name, "pondHome")) // Stones, reeds, and at least one line in the water
        return s.area == FIELD && built(&s, WORK_POND) && s.cottage == p->cottage && s.catches == p->catches &&
               s.fish == p->fish && !memcmp(s.shoal, p->shoal, sizeof s.shoal) &&
               samePages(finishedStories(&s), firstPages(QUEST_COUNT)) && valid(p);
    if (!strcmp(name, "potluck")) // One dish, sent out and then eaten
        return s.area == SWEET_SHOP && s.pot == p->pot && knowsDish(&s, STAR_JAM) && mealToday(&s) == STAR_JAM && ordersSent(&s) == 1 && s.gold == p->gold && valid(p);
    if (!strcmp(name, "gonefishing")) // One fish that nobody's going to eat
        return s.area == BIG_ROOM && s.tackle == MET_FATHOM && !memcmp(s.shoal, p->shoal, sizeof s.shoal) && s.shoal[(WHEEL_PERCH - OLD_FISH) / 4] | s.shoal[0] && s.gold == p->gold && valid(p);
    if (!strcmp(name, "muddyshow")) { // Six morning visitors, one red ribbon and a packet of seeds
        for (int i = 0; i < FOLK_PAGES; i++)
            if (everybody[i].site == SHOW_JUDGE && (!folkMet(&s, i) || !folkMet(p, i)))
                return false;
        return s.area == FIELD && s.show == p->show && s.showbook == p->showbook && redRibbons(&s) == 1 && onTable(&s, COOKED_IT) == STAR_JAM && finerOn(&s, HAT_PLACE) == RED_BOW && finerOn(p, HAT_PLACE) == RED_BOW &&
               seedsWon(&s, CLOUD_MELON) && s.gold == p->gold && valid(p);
    }
    if (!strcmp(name, "readyornot")) // Four new stars, and nobody still hiding on this one
        return s.area == FIELD && s.isles == p->isles && completed(&s, Q_STARS) && s.outfit == STAR_CAPE && s.gold == p->gold && valid(p);
    if (!strcmp(name, "underarug")) // One boot, a few small things, and a visitor already
        return s.area == TREASURE_HALL && s.arms == p->arms && treasured(&s, LEFT_BOOT) && s.keeping == p->keeping && cellarGuest(&s) && s.gold == p->gold && valid(p);
    if (!strcmp(name, "treasures")) // All forty, then a supper from Number Nine
        return s.arms == p->arms && s.oddities == p->oddities && s.keeping == p->keeping &&
               armsOwned(&s) == ARMS && treasuresFound(&s) == ODDITIES &&
               onShow(&s) == ODDITIES + ARMS + SETS * SET_SIZE && s.area == FIELD &&
               panInHand(&s) && panInHand(p) && !bears(&s, POCKET_STOVE) && !bears(p, POCKET_STOVE) &&
               s.pot == p->pot && knowsDish(&s, STAR_JAM) && mealToday(&s) == STAR_JAM && !ordersSent(&s) &&
               !s.herbs && !p->herbs && !s.honey && !p->honey && s.gold == 618 && s.xp == 1241 && valid(p);
    if (!strcmp(name, "onehotsupper")) // One trout, and nobody was so much as poked
        return s.area == SPINE && s.gully == p->gully && (s.gully & HAD_SUPPER) && !(s.gully & BEAT_MA) && gullyDone(&s) && !s.weapon &&
               !s.supper && s.gold == p->gold && valid(p);
    if (!strcmp(name, "midwinter")) // Six lanterns, five dishes and a coat
        return s.area == BACK_YARD && s.made == p->made && s.made & FEASTED && wholeSet(&s) == BERRY_SET && lanternsUp(&s) == TREE_LANTERNS && s.fairBest == p->fairBest && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "hereicome")) // Everybody's out, and one of them's a cat
        return s.area == STARLESS && s.skyful == p->skyful && s.us[0] == p->us[0] && s.us[1] == p->us[1] && completed(&s, Q_SKYFUL) && s.skyful & TOLD_SHUSH && s.skyful & JAR_FOUND && ownsFinery(&s, STARRY_CAP) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "dayout")) // Nine visitors, one opinion, and somebody for supper
        return s.area == FIELD && !memcmp(s.heard, p->heard, sizeof s.heard) && supperHad(&s) && skiesTold(&s) == 1 && s.us[0] == p->us[0] && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "flyinglessons")) // Up, Fetch, Lamps, and taller than the door
        return s.area == FIELD && s.hop == p->hop && cinderGrown(&s) && lessonsPassed(&s) && sideDone(&s, SIDE_LESSONS) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "warmbrick")) {
        unsigned covered = FOUND_ASHBANK | MET_WINNOW | MET_LINT | SOOT_RING | READ_CROWN | OVEN_COLD |
                           FOUND_CUT | MET_SENNET | FEEDS | WICK_LIT | BASKET_READY | COURAGE_COVER |
                           BREAD_RISEN | BAKER_RING | FIRST_CRUST | STOOD_WATCH;
        return s.area == FIELD && s.tracked == Q_WATCHFIRE && lastWatch(&s, p, false, false) &&
               s.ashbank == covered && p->ashbank == s.ashbank && s.xp == 1035 && !s.gold &&
               completed(&s, Q_ASHBANK) && !completed(&s,Q_EMBER) && valid(p);
    }
    if (!strcmp(name, "postroads")) // Nine lamps, six letters, and somebody a long way off
        return s.area == OLD_ROAD && s.post == p->post && s.post == POST_BITS && completed(&s, Q_POST) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "sundrift") || !strcmp(name, "trestle") || !strcmp(name, "farstep") ||
        !strcmp(name, "buttonline") || !strcmp(name, "pearleaf")) {
        bool pear = !strcmp(name, "pearleaf");
        bool buttons = pear || !strcmp(name, "buttonline");
        unsigned feast = PEAR_GATE | PEAR_GUESTS | BREAD_ASHORE | STEW_ASHORE | LATE_TRAY |
                         FIRST_HELPING | UNDER_SAIL | 13 * BEST_STEW;
        bool forest = buttons || !strcmp(name, "farstep");
        bool port = forest || !strcmp(name, "trestle");
        unsigned marks = FOUND_FARSTEP | FORK_READY | STRAPS_CUT | HORN_TRAIL | HESTER_HOME |
                         PINDA_LEAF | QUIET_WALK | CLEAR_FORK | CALLED_AGAIN | FOUND_NUT;
        unsigned town = CASE_BEGUN | 15u * CASE_NOTE | WEST_PRINT | EAST_PRINT | HOUSE_THEORY |
                        RED_THREAD | NAMES_DRY | NAME_PROW | NETTY_ROUND | PLUM_LOG | PENNANT_SEWN | LINE_HAND;
        unsigned garden = FOUND_SANDS | MET_TAVI | TWIN_SHADE | UNDER_SAND | LATCH_TWO | LATCH_FOUR |
                          SPARE_TOOTH | SUN_GARDEN | TAVI_SAT | SHORT_POUR | GARDEN_STORY |
                          GARDEN_PLUM | LENS_FOUND | LENS_SET | LENS_FITTED | 19u * CUP_LEVEL;
        return s.area == FIELD && s.tracked == (pear ? Q_SUPPER : buttons ? Q_SLEEVE : forest ? Q_FARSTEP : port ? Q_TRESTLE : Q_SUNDRIFT) &&
               s.pearYard == p->pearYard && s.pearYard == (pear ? feast : 0) &&
               completed(&s,Q_SUPPER) == pear &&
               s.sleeve == p->sleeve && completed(&s, Q_SLEEVE) == buttons &&
               s.sleeve == (buttons ? SLEEVE_BITS - TIN_HELP : 0) &&
               p->tracked == s.tracked && s.farstep == (forest ? marks : 0) && s.farstep == p->farstep &&
               completed(&s, Q_FARSTEP) == forest &&
               s.quay == (port ? town : 0) && s.quay == p->quay && completed(&s, Q_TRESTLE) == port &&
               s.passage == p->passage && completed(&s,Q_VOYAGE) && completed(&s,Q_TERN) &&
               completed(&s,Q_TALLRAIN) && (s.tallrain & THREE_MUFFLES) == THREE_MUFFLES &&
               !(s.tallrain & (TIDE_LESSON | SHOES_ON | CAUGHT_ECHO)) && s.tallrain == p->tallrain &&
               s.sundrift == garden && p->sundrift == garden && completed(&s, Q_SUNDRIFT) &&
               !s.school && s.xp == (pear ? 923 : buttons ? 803 : forest ? 648 : port ? 493 : 368) && s.xp == p->xp && !s.gold && !p->gold && valid(p);
    }
    if (!strcmp(name, "tallrain")) {
        unsigned awards = SAILED_EAST | FERRY_SHEET | TALL_CHART | NEW_CHANNEL | FERRY_HOME |
                          POD_FOUND | RESIN_SHOES | SHOES_ON | CAUGHT_ECHO | MAP_POSTED | RETURN_CARGO | PINDA_POST | TIDE_LESSON | SLIP_KNOT;
        return s.area == FIELD && s.tracked == Q_TALLRAIN && p->tracked == s.tracked &&
               s.passage == p->passage && completed(&s,Q_VOYAGE) && completed(&s,Q_TERN) &&
               completed(&s,Q_TALLRAIN) && (s.tallrain & awards)==awards &&
               !(s.tallrain & POD_BOUGHT) && s.tallrain == p->tallrain &&
               s.xp == p->xp && s.gold == p->gold && valid(p);
    }
    if (!strcmp(name, "longtable")) {
        unsigned voyage = WATCH_LINKS | BOW_COMPASS | FIRST_VOYAGE | WATCH_STAR | (SAILOR_STORY << 1);
        return s.area == FIELD && s.tracked == Q_VOYAGE && p->tracked == s.tracked &&
               s.passage == p->passage && (s.passage & voyage) == voyage &&
               shipSupper(&s) == 1 && completed(&s,Q_VOYAGE) && completed(&s,Q_TERN) &&
               s.xp == p->xp && s.gold == p->gold && valid(p);
    }
    if (!strcmp(name, "thursday")) {
        unsigned awards = ALL_STAMPS | FRONT_SEAT | SOCK_STAR | TEA_STAR | BOOT_STAR | NETTLE_CHEER | KNOT_WAVED;
        return s.area == FIELD && s.tracked == Q_THURSDAY && p->tracked == s.tracked &&
               (s.calls & KNOT_DONE) && s.calls == p->calls && completed(&s, Q_TERN) &&
               s.thursday == p->thursday && (s.thursday & awards) == awards &&
               (s.thursday & (TWILL_CHEER | JUNIPER_CHEER)) == (TWILL_CHEER | JUNIPER_CHEER) &&
               completed(&s, Q_THURSDAY) && midwayTown(&s) == AT_BAKERS && midwayFirst(&s) == AT_TWILLS &&
               s.xp == p->xp && s.gold == p->gold && valid(p);
    }
    if (!strcmp(name, "hammer")) {
        Save other;
        return s.area == FIELD && s.tracked == Q_HAMMER && p->tracked == s.tracked &&
               completed(&s, Q_HAMMER) && completed(&s, Q_SCHOOL) && s.school == p->school &&
               s.hammer == p->hammer && s.spare == p->spare && (s.hammer & TALLA_READ) &&
               (s.hammer & DOT_READ) &&
               (s.hammer & CLEAN_HAMMER) && !(s.hammer & BRAKED_HAMMER) &&
               bowLimb(&s) == HORN_BOW && fireflyBow(&s) && layOut(&s, &other) &&
               bowLimb(&other) == ASH_BOW && !fireflyBow(&other) && s.glass == 0 &&
               s.glass == p->glass && s.gold == 52 - LIMB_COST && s.xp == 611 + 75 &&
               s.crafting == 6 && s.crafting == p->crafting && valid(p);
    }
    if (!strcmp(name, "millrace"))
        return s.area==FIELD && s.school==p->school && completed(&s,Q_SCHOOL) &&
               (s.school&SHELL_WINS)==SHELL_WINS && (s.school&WON_WHIRL) &&
               (s.school&APPLE_TREE) && (s.school&VALVE_GLASS) && (s.school&SAW_FOOTING) &&
               cuffHand(s.school)==GREEN_HAND && !(s.curtain&TOOK_HOOD) &&
               s.tracked==Q_SCHOOL && s.gold==52 && s.gold==p->gold && s.xp==611 && s.xp==p->xp && valid(p);
    if (!strcmp(name, "footlights"))
        return s.area==FIELD && s.curtain==p->curtain && completed(&s,Q_CURTAIN) &&
               (s.curtain&CUT_CHAINS)==CUT_CHAINS && (s.curtain&SINGER_BADGE) &&
               (s.curtain&REED_SPOOL) && (s.curtain&PROMPT_CARD) && (s.curtain&TOOK_SEAT) &&
               s.tracked==Q_CURTAIN && s.gold==25 && s.gold==p->gold && s.xp==381 && s.xp==p->xp;
    if (!strcmp(name, "thirdcup"))
        return s.area==FIELD && s.thirdCup==p->thirdCup && completed(&s,Q_THIRD) &&
               cupLinks(s.thirdCup)==3 && (s.thirdCup&DAYS_DONE)==DAYS_DONE && (s.thirdCup&OLD_ABOVE) &&
               (s.thirdCup&BESS_THANKS) && (s.thirdCup&KIT_THANKS) && s.tracked==Q_THIRD &&
               s.teaSet==CUP_SUN && s.lamps==LAMPS_KEPT && s.xp==133 && s.xp==p->xp &&
               !s.flags && !s.gold && !p->gold && valid(&s) && valid(p);
    if (!strcmp(name, "pockets"))
        return s.area == FIELD && s.braid == p->braid && completed(&s, Q_POCKETS) && foundWith(s.braid) == FIND_DOG &&
               (s.braid & FOX_CHAT) && (s.braid & FOX_STAR) && loopDye(s.braid) == 1 && !hidAgain(s.braid) &&
               (s.pets & WALKIES) && s.pets == p->pets && s.gold == 61 && p->gold == 61 && s.xp == 410 && p->xp == 410 && valid(&s);
    if (!strcmp(name, "yard"))
        return s.area == OWLHOLD && s.trials == p->trials && completed(&s, Q_TRIALS) &&
               (s.trials & (BOUT_MARK * 7 | CLEAN_MARK * 7 | BRIDGE_MARK * 7)) == (BOUT_MARK * 7 | CLEAN_MARK * 7 | BRIDGE_MARK * 7) &&
               !(s.flags & ARMED) && s.xp == p->xp && s.gold == p->gold && valid(&s);
    if (!strcmp(name, "midnight"))
        return s.area == KINGS_REST && s.minuteCase == p->minuteCase && completed(&s, Q_MINUTE) &&
               (s.minuteCase & (SIGN_BY_NAME | TOOK_TEA | WEST_NAP)) == (SIGN_BY_NAME | TOOK_TEA | WEST_NAP) &&
               westGuest(&s) == 4 && westLamp(&s) == 1 && westCloth(&s) == 2 &&
               !s.riverCase && !s.table && p->table == s.table && s.xp == p->xp && s.gold == p->gold && valid(&s);
    if (!strcmp(name, "casebook"))
        return s.area == FIELD && s.riverCase == p->riverCase && s.riverCase == CASE_MASK &&
               completed(&s, Q_CASE) && s.gold == p->gold && s.xp == p->xp && valid(&s);
    if (!strcmp(name, "nightpost"))
        return s.area == FIELD && completed(&s, Q_NIGHT) && mailCount(&s) == MAIL_STOPS &&
               s.night == p->night && (s.night & (MAIL_FOUND | MAIL_CLEAR)) == (MAIL_FOUND | MAIL_CLEAR) &&
               (s.night / MAIL_ESCORT & MAIL_ALL) == MAIL_ALL && (s.night / MAIL_FLOWN & MAIL_ALL) == 21 &&
               !s.roost && s.gold == p->gold && s.xp == p->xp && valid(&s);
    if (!strcmp(name, "roost"))
        return s.area == FIELD && s.roost == p->roost && s.roostRoom == p->roostRoom &&
               completed(&s, Q_ROOST) && completed(&s, Q_PEAK) && (roostStays(&s) & 3) == 3 &&
               roostBed(&s, 0) == STRAW_BED && roostBed(&s, 1) == STONE_BED &&
               roostGuest(&s) == KIND_BLUEBELL && !roostTray(&s) &&
               s.company == p->company && favorsDone(&s, JUNIPER_TOO) == FAVORS && partnerOf(&s) == JUNIPER_TOO &&
               livesWithYou(&s) && !(s.company & MARRIED) && s.together == p->together && !outWalking(&s) &&
               satAt(&s, 0) && placesSat(&s) == 1 && s.gold == 29 && s.xp == 3663 &&
               s.gold == p->gold && s.xp == p->xp && valid(&s);
    if (!strcmp(name, "crosswinds"))
        return s.area == FIELD && s.loft == p->loft && completed(&s, Q_CROSS) && s.loft & GOLD_THREAD &&
               s.loft & BY_THE_LEE && s.gooseTime && s.shuttleTime && s.gooseTime == p->gooseTime &&
               s.shuttleTime == p->shuttleTime && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "peak")) // Five small ones and a big one, and somebody told Marn
        return s.peak == p->peak && (s.peak & (EVERY_MUTTER | BOOM_CALM | PEAK_TOLD)) == (EVERY_MUTTER | BOOM_CALM | PEAK_TOLD) && completed(&s, Q_PEAK) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "wings")) // Four labels, back where they go, and a drawer to choose from
        return s.winds == p->winds && (s.winds & (EVERY_LABEL | EVERY_HOOK | WINDS_TOLD)) == (EVERY_LABEL | EVERY_HOOK | WINDS_TOLD) && completed(&s, Q_WINDS) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "sixkinds")) // Six pages, and nobody kept still
        return s.area == WARM_ROCK && p->area == WARM_ROCK && s.kinds == p->kinds && s.kinds == KIND_BITS && completed(&s, Q_KINDS) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "warmrock")) // Nine little lamps, from the other end
        return s.area == WARM_ROCK && s.warm == p->warm && s.warm == WARM_BITS && completed(&s, Q_WARM) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "um")) // Nine stars, one cap, and somebody's got their name back
        return s.area == STARLESS && s.um == p->um && completed(&s, Q_UM) && s.um & NAMED_BUNNY && s.um & BUTTONS_FOUND && ownsFinery(&s, PROPELLER_CAP) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "topsy")) // Eight stars, one boot, and somebody's been asked to dance
        return s.area == STARLESS && s.topsy == p->topsy && completed(&s, Q_TOPSY) && s.topsy & DANCED && s.topsy & CLOAKROOM && ownsFinery(&s, HEAD_BOOT) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "playtime")) // Seven stars, one crown, and the Headwind has put its voice down
        return s.area == STARLESS && s.playtime == p->playtime && completed(&s, Q_PLAY) && s.playtime & SAID_SORRY && s.playtime & BLOWN_BACK && ownsFinery(&s, PAPER_CROWN) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "fellup")) // Six stars, one tune, and nobody has hiccups any more
        return s.area == STARLESS && s.wave == p->wave && completed(&s, Q_WAVE) && s.wave & FED_PLUG && s.wave & PLUG_HOARD && ownsFinery(&s, BROLLY_HAT) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "flyingteapot")) // Five stars, six sheep and a hat with a hole for the spout
        return s.area == STARLESS && s.teapot == p->teapot && completed(&s, Q_TEAPOT) && bestRings(&s) >= 10 && s.outfit == p->outfit && ownsFinery(&s, COZY_HAT) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "sevenwishes")) // Three houses, seven coats and one more hook
        return s.area == OSIER_TOWN && s.lake == p->lake && s.lake & ALL_HOME && wishesGranted(&s) == WISHES && hullColor(&s) == 5 && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "smallcircus")) // Nine tricks, and forty coins in a hat
        return s.area == BACK_YARD && s.together == p->together && s.together & CIRCUS_DONE && tricksKnown(&s) == ALL_TRICKS && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "eightdoors")) // A mouse, a moth, a crab, and a dragon who went under the sea
        return callOf(s.area) < 0 && s.area == FIELD && s.parlors == p->parlors && parlorsAllDone(&s) && ownBook(&s) == 13 && s.windows == 15 &&
               s.wick && s.secondFire && completed(&s, Q_ROOTS) && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "onesong")) // Eight tunes, and one concert
        return s.band == p->band && s.band & BAND_PLAYED && tunesKnown(&s) == TUNE_KINDS && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "fourseasons")) // Izzy's page is full, and it's summer again
        return s.year == p->year && s.year & YEAR_BOOK && seasonOf(&s) == SUMMER && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "loosethreads")) // Most of a drawer, gone home
        return s.area == LOST_PROPERTY && s.threads == p->threads && threadsHome(&s) >= 5 && s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "dotsbook")) // Four settled, one of them by singing
        return s.area == OWLHOLD && s.second == p->second && s.thanks == p->thanks && s.thanks == THANKS_BITS && nuisancesThanked(&s) == HOLLOWS && s.second & (unsigned)SANG_IT << TANGLE_HARP && s.gold == p->gold && valid(p);
    if (!strcmp(name, "eveningin")) // One picture on the wall, one hand of pairs and one cat
        return s.area == FIELD && s.snug == p->snug && s.snug & FIRE_LIT && s.games == p->games && s.games == (HUNG | PAIRED | BEATEN) && snugColor(&s, FRONT_DOOR) == 1 && valid(p);
    if (!strcmp(name, "sayhello")) // One new friend, on a page of her own
        return s.area == FIELD && !memcmp(s.folkMet, p->folkMet, sizeof s.folkMet) && folkCount(&s) && folkCount(&s) == folkCount(p) && valid(p);
    if (!strcmp(name, "whatnow")) // Asked, and got there
        return s.area == FIELD && completed(&s, Q_BELL) && !memcmp(s.folkMet, p->folkMet, sizeof s.folkMet) && s.gold == p->gold && valid(p);
    if (!strcmp(name, "whatsnext")) // Four friends with news, and somewhere to sit in every town
        return s.area == FIELD && newsHeard(&s) == 4 && chairsTried(&s) == CHAIRS && !memcmp(s.news, p->news, sizeof s.news) &&
               s.gold == p->gold && s.xp == p->xp && s.table == p->table && valid(p);
    if (!strcmp(name, "snaffles")) // One boss, one box of socks, one apology
        return s.area == SPINE && s.gully == p->gully && (s.gully & BEAT_MA) && (s.gully & GULLY_HOARD) && gullyDone(&s) &&
               s.gold == p->gold && s.xp == p->xp && valid(p);
    if (!strcmp(name, "treedoors")) // Three doors in a tree. Supper's off
        return s.area == BELLBOUGH && s.calls == p->calls && callsSeen(&s) == CALLS - SALT_CALLS && (s.calls & ECHOES_DONE) && (s.calls & TUNE_DONE) &&
               s.gold == p->gold && valid(p);
    if (!strcmp(name, "fardoors")) // Nine more, a long way from anywhere. The snail went first
        return s.area == KINGS_REST && s.visits == p->visits && visitsAllDone(&s) && s.gold == p->gold && s.xp == p->xp &&
               s.ember == p->ember && s.deep == p->deep && completed(&s, Q_CITY) && valid(p);
    if (!strcmp(name, "opendoors")) // Six houses before breakfast. And breakfast.
        return s.area == FIELD && s.gold == 21 && !s.flags && s.homes == p->homes && shopShare(&s) == 1 && houseCat(&s) == 0 &&
               (s.homes & CATS_HOME) && (s.homes & CLOCKS_DONE) && (s.homes & SHADES_DONE) && (s.homes & TOAST_DONE) && valid(p);
    if (!strcmp(name, "anotherdawn")) // The end of one journey, and then the first morning of the next
        return s.area == WINDMERE && !s.gold && !s.table && !s.city &&
               s.guideChoice == GUIDE_PATHFINDER && s.guideChoice == p->guideChoice && s.again == p->again && s.trunk == p->trunk && canWear(&s, DAWN_COAT) &&
               s.again == (SECOND_DAWN | LAST_SHARED | LITTLE_CHAIR << KEEPSAKE_SHIFT | 1 << JOURNEY_SHIFT | FOUND_LIGHT | FOUND_LIGHT << 1) && valid(p);
    if (!strcmp(name, "meeting")) // From nine sharp pencils to a rope with no bow in it
        return s.area == FIELD && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.table == p->table &&
               s.table == (TABLE_BITS & ~RETURNED_HOURS) && completed(&s, Q_MEETING) && canWear(&s, DAWN_COAT) && s.outfit == DAWN_COAT &&
               stock(&s, SKY_GLASS) == stock(p, SKY_GLASS) && research(&s, LEAF_WINTER) == FIELD_NOTE &&
               research(&s, LEAF_SWIFT) == FIELD_NOTE && s.city == p->city && valid(p);
    if (!strcmp(name, "byhand")) // Two visits left until after the bell
        return s.area == HOME && s.xp == p->xp && s.gold == p->gold && s.table == p->table && (s.table & RETURNED_HOURS) &&
               (s.flags & DEED) && onDisplay(&s, BAY_FIRST) == NIGHT_LIGHT && onDisplay(&s, BAY_FIRST + 1) == EXTRA_STOOL &&
               s.room.item[SEED_CHEST] == PUT_AWAY && s.room.item[READING_CHAIR] == PUT_AWAY &&
               s.ember == p->ember && s.deep == p->deep && s.coast == p->coast && s.city == p->city && (s.city & GAVE_LETTER) &&
               completed(&s, Q_MEETING) && completed(&s, Q_DEEP) && completed(&s, Q_EMBER) && canWear(&s, DAWN_COAT) &&
               canWear(&s, NIGHTCOAT) && canWear(&s, SMITH_APRON) && knownDesign(&s, NIGHT_LIGHT) && knownDesign(&s, EXTRA_STOOL) && valid(p);
    if (!strcmp(name, "kingsrest")) // From a second bathtub to a seat on a bucket
        return s.area == KINGS_REST && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.city == p->city &&
               s.city == CITY_BITS && completed(&s, Q_CITY) && canWear(&s, LAMP_CAPE) && s.outfit == LAMP_CAPE &&
               stock(&s, SKY_GLASS) == stock(p, SKY_GLASS) && research(&s, LEAF_EMPTY) == FIELD_NOTE &&
               research(&s, LEAF_QUAYCAT) == FIELD_NOTE && s.coast == p->coast && valid(p);
    if (!strcmp(name, "glasscoast")) // From a gap in the rock to a mirror with a compliment
        return s.area == GLASS_COAST && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.coast == p->coast &&
               (s.coast | SEA_OUT) == COAST_BITS && completed(&s, Q_COAST) && canWear(&s, BEACH_COAT) && s.outfit == BEACH_COAT &&
               stock(&s, SKY_GLASS) == stock(p, SKY_GLASS) && research(&s, LEAF_LOOKING) == FIELD_NOTE &&
               research(&s, LEAF_GULL) == FIELD_NOTE && s.deep == p->deep && valid(p) &&
               metPet(&s, ANDARNA_PET) && lessonsLearned(&s) == ALL_LESSONS && sideDone(&s, SIDE_SAGE) &&
               s.gold == 190 && s.xp == 759 && s.pets == p->pets;
    if (!strcmp(name, "emberfall")) // From a cold forge to a warm stone in the pocket
        return s.area == OLD_WORKINGS && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp && s.ember == p->ember &&
               s.ember == EMBER_BITS && completed(&s, Q_EMBER) && canWear(&s, SMITH_APRON) && s.outfit == SMITH_APRON &&
               stock(&s, SKY_GLASS) == stock(p, SKY_GLASS) && research(&s, LEAF_COLOSSUS) == FIELD_NOTE &&
               research(&s, LEAF_MOUNTAIN) == FIELD_NOTE && s.choir == p->choir && valid(p);
    if (!strcmp(name, "wardens"))
        return s.area == OWLHOLD && s.weapon == SWORD && s.gold == p->gold && s.xp == p->xp &&
               completed(&s, Q_LIGHT) && s.hold == HOLD_BITS && !s.cleared && !s.tracks &&
               !memcmp(s.jobs, p->jobs, sizeof s.jobs) && !heldJob(&s, DELIVER) &&
               !heldJob(&s, LOOKOUT) && !heldJob(&s, ESCORT) && !heldJob(&s, HUNT) &&
               s.jobs[DELIVER] && s.jobs[LOOKOUT] && s.jobs[ESCORT] && s.jobs[HUNT] && valid(p);
    if (!strcmp(name, "march"))
        return s.area == BELLBOUGH && !s.flags && !s.weapon && !s.gold && s.xp == 160 &&
               s.tracked == Q_KNOCK && completed(&s, Q_WATERBELL) && s.march == p->march &&
               s.march == MARCH_BITS && s.marchSites == MARCH_SIGHTS && s.hold == HOLD_BITS &&
               s.pupDay == p->pupDay && s.pupDay && metBefore(&s, SEDGE) &&
               metBefore(&s, POLLARD) && metBefore(&s, TANSY) && valid(p);
    if (!strcmp(name, "owlhold"))
        return s.area == BELLBOUGH && !s.flags && !s.weapon && !s.gold && s.xp == 64 &&
               s.tracked == Q_LIGHT && completed(&s, Q_LIGHT) && s.hold == p->hold &&
               s.hold == HOLD_BITS && s.knock == ENTERED_BOUGH && metBefore(&s, BROCK) &&
               metBefore(&s, DOT) && !metBefore(&s, TANSY) && (s.boughSites & 1024) && valid(p);
    if (!strcmp(name, "knock"))
        return s.area == BELLBOUGH && !s.flags && !s.weapon && !s.gold && s.xp == 58 &&
               s.tracked == Q_KNOCK && completed(&s, Q_KNOCK) && (s.knock & SENT_SUPPER) &&
               ((s.knock & TRIAL_NOTES) >> TUNE_SHIFT) == 2 && s.knock == p->knock &&
               metBefore(&s, TANSY) && !memcmp(s.valves, p->valves, sizeof s.valves) && valid(p);
    if (!strcmp(name, "nightprint"))
        return s.area == FIELD && !s.flags && !s.weapon && s.xp == 292 && s.outfit == SUN_HERON &&
               s.tracked == Q_PRINTER && s.keeper == (KEEPER_BITS & ~SOUND_HORN) && s.gold == 25 &&
               s.glass == 3 && hasBrace(&s) && findEmpty(&s, HALL_LINING) && findEmpty(&s, SIEVE) &&
               findEmpty(&s, CHIMNEY_SHELF) && findEmpty(&s, FERRY_PURSE) &&
               !memcmp(s.recovered, p->recovered, sizeof s.recovered) && s.printer == 127 &&
               s.printer == p->printer && s.keeper == p->keeper && valid(p);
    if (!strcmp(name, "vesper"))
        return s.area == FIELD && !s.flags && !s.weapon && s.xp == 247 && s.outfit == SUN_HERON &&
               s.tracked == Q_VESPER && s.keeper == (KEEPER_BITS & ~SOUND_HORN) &&
               s.keeper == p->keeper && s.skyworks == p->skyworks && valid(p);
    if (!strcmp(name, "orbits"))
        return s.area == ORRERY && !s.flags && !s.weapon && s.xp == 172 && s.tracked == Q_ORBITS &&
               (s.skyworks & SKY_FIVE) == SKY_FIVE && (s.skyworks & READ_CRADLE) &&
               p->skyworks == s.skyworks && valid(p);
    if (!strcmp(name, "refusal"))
        return s.area == FIELD && !s.flags && !s.weapon && s.xp == 60 && s.watch == WATCH_RECORDS &&
               p->watch == s.watch && s.tracked == Q_SHADOW && s.gold == 9 && hasBrace(&s) &&
               findEmpty(&s, HALL_LINING) && !memcmp(s.recovered, p->recovered, sizeof s.recovered);
    if (!strcmp(name, "sail"))
        return s.area == FIELD && !s.flags && !s.weapon && s.xp == 43 && s.sail == SKY_BITS &&
               s.sail == p->sail && s.tracked == Q_WINGS && seenPlace(&s, FIRST_HIDE) &&
               dist(s.x - sites[LOW_CALL].x, s.z - sites[LOW_CALL].z) < 4 && valid(p);
    if (!strcmp(name, "watch"))
        return s.area == FIELD && !s.flags && s.xp == 24 && valid(p) && s.passRead == 255 &&
               p->passRead == s.passRead && s.flagsOnMap[0].set && s.flagsOnMap[0].x == 425 &&
               s.flagsOnMap[0].z == -34 && !s.followFlag && metBefore(&s, GUARD) &&
               metBefore(&s, SAGE) && metBefore(&s, BESS) && metBefore(&s, TRADER) &&
               !memcmp(s.conversations, p->conversations, sizeof s.conversations) &&
               dist(s.x - sites[KEEPER].x, s.z - sites[KEEPER].z) < 5 &&
               dist(p->x - s.x, p->z - s.z) < .3f;
    if (!strcmp(name, "saltwake"))
        return s.area == FIELD && !s.flags && !s.placesRead && !s.cutRead && s.shore == 511 &&
               p->shore == s.shore && s.xp == 27 && dist(s.x + 3, s.z + 475) < .3f && valid(p);
    if (!strcmp(name, "bellcut"))
        return s.area == FIELD && !s.flags && !s.placesRead && s.cutRead == 63 &&
               p->cutRead == s.cutRead && s.xp == 18 && dist(s.x,s.z+27) < .3f && valid(p);
    if (!strcmp(name, "beforebell"))
        return s.area == HOME && s.seals == BOTH_KEYS && s.puzzle == 3 &&
               !(s.flags & COMPANION) && completed(&s, Q_BELL) && s.gold == 61 &&
               s.xp == 180 && s.weapon == SWORD;
    if (!strcmp(name, "hedges"))
        return s.area == FIELD && s.riding == 1 && completed(&s, Q_RIDE) && s.outfit == POST_RIDER &&
               s.xp == 58 && (s.placesRead & (1 << GOLDEN_MILL)) && s.bestLap &&
               s.bestLap == p->bestLap && dist(s.x - 80, s.z + 63.7f) < .3f;
    if (!strcmp(name, "ride"))
        return s.area == BELLWATER && completed(&s, Q_RIDE) && s.outfit == POST_RIDER &&
               !s.riding && !p->riding && s.bestLap && s.bestLap == p->bestLap &&
               s.flags == (ARMED | PRINTS | WOOD | OPEN | BOSS | HATCH | COMPANION) &&
               rowansChain(&s) && rowansChain(p) && s.seals == BOTH_KEYS && s.gold == 26 && s.xp == 190;
    if (!strcmp(name, "listener"))
        return s.area == FIELD && completed(&s, Q_LISTENER) && !s.weapon && !s.flags && !s.gold &&
               s.listener == p->listener && stagBend(&s) == LAST_STOP && s.xp == 38 &&
               s.outfit == MOSSCLOAK && s.outfit == p->outfit &&
               research(&s, LEAF_LISTENER) == FIELD_NOTE;
    if (!strcmp(name, "nectar"))
        return s.area == BLACKROOT && !s.weapon && research(&s, LEAF_FAN) == FIELD_NOTE &&
               research(&s, LEAF_DARNER) == FIELD_NOTE && research(&s, LEAF_ECHO) == FIELD_NOTE &&
               (s.wings[HUSH_MOTH] & LOCALE_BITS) == ROOT_EDGE && s.latestNote == LEAF_ECHO + 1 &&
               !memcmp(s.wings, p->wings, sizeof s.wings);
    if (!strcmp(name, "leaves"))
        return s.area == FIELD && completed(&s, Q_WILD) && !s.weapon && !(s.flags & WOOD) &&
               research(&s, LEAF_HOUND) == FIELD_NOTE && s.latestNote == LEAF_HOUND + 1 &&
               !memcmp(s.observations, p->observations, sizeof s.observations) && s.xp == 67;
    if (!strcmp(name, "softprints"))
        return s.area == FIELD && completed(&s, Q_WILD) && s.softStep && s.sketches == 15 &&
               !s.weapon && s.xp == 67 && s.gold == 10 && s.jobs[HUNT] == (1u << 19) &&
               !s.followWork && !memcmp(s.jobs, p->jobs, sizeof s.jobs) && valid(p);
    if (!strcmp(name, "wild"))
        return s.area == FIELD && completed(&s, Q_WILD) && s.softStep && s.sketches == 15 &&
               s.sketches == p->sketches && s.xp == 67;
    if (!strcmp(name, "inscribe"))
        return s.area == FIELD && s.sunMark == HEARTHFIRE && s.moonMark == BELL_WARD &&
               p->sunMark == s.sunMark && p->moonMark == s.moonMark && s.flags == (ARMED | WOOD) &&
               s.gold == 8 && s.xp == 70 && s.badges == GRADUATED && s.crafting >= 10 &&
               s.tea == 4 && !s.herbs && p->tea == s.tea && p->hp == s.hp && s.hp == 100;
    if (!strcmp(name, "parade"))
        return s.area == TRAINING && s.hp == 100 && s.gold == 53 && s.xp == 100 &&
               s.badges == GRADUATED && mirrorShield(&s) && p->boltTime == s.boltTime &&
               p->kiteTime == s.kiteTime && p->rookTime == s.rookTime && !g->parade.active &&
               hostile(g, CAPTAIN);
    if (!strcmp(name, "foundry") || !strcmp(name, "beforeGuard")) {
        bool early = !strcmp(name, "beforeGuard");
        return s.area == FIELD && s.maul && p->maul && p->weapon == MAUL && s.weapon == MAUL &&
               (s.flags & (WOOD | REED | BEACON | ARMED)) == (WOOD | REED | BEACON | ARMED) &&
               !s.glass && !s.honey && p->crafting == s.crafting && s.crafting >= 11 &&
               (early ? s.gold == 9 && s.xp == 110 :
                s.gold == 16 && s.xp == 128 && (s.cleared & 1) && p->cleared == s.cleared &&
                s.defense >= 35 && p->defense == s.defense && s.sunMark == BELL_WARD &&
                p->sunMark == s.sunMark);
    }
    if (!strcmp(name, "kite"))
        return s.area == SPINE && !s.altitude && s.firstFire && s.sent == ALL_SENT &&
               s.feathers == ALL_PLUMES && p->firstFire && p->feathers == s.feathers &&
               p->sent == s.sent && s.xp == 169 && s.snow == (MET_YARA | WOKE_RIME | RANG_GONG);
    if (!strcmp(name, "trail"))
        return s.area == FIELD && s.signals == KINGFISHER && s.archery >= 15;
    if (!strcmp(name, "quilt"))
        return s.area == FIELD && s.outfit == PATCHWORK && s.woven && s.crafting == 5 &&
               s.nightTales == p->nightTales && s.dawnTales == p->dawnTales &&
               p->bySun == s.bySun && s.flags == 0 && s.xp == 25 && s.tea == 1;
    if (!strcmp(name, "weave"))
        return s.area == TRAINING && s.weapon == STAFF && s.magic >= 15 && p->magic == s.magic &&
               s.gold == 33 && s.xp == 70 && s.boltTime && s.kiteTime && !s.rookTime &&
               !g->parade.active;
    if (!strcmp(name, "forest"))
        return s.area == BLACKROOT && s.wick && s.secondFire && s.windows == EVERY_DOOR &&
               s.lanterns == EVERY_DOOR && s.gold == 34 && s.xp == 80 && !s.weapon;
    if (!strcmp(name, "glide"))
        return s.area == BLACKROOT && s.secondFire && s.windows == EVERY_DOOR &&
               s.lanterns == EVERY_DOOR && s.gold == 34 && s.xp == 105 && s.petals == SUN_FLOWER &&
               s.skyInk == 1 && s.skyInk == p->skyInk && wingInk(&s)==2 && wingInk(p)==2 &&
               completed(&s,Q_PETALS) && s.tracked==Q_BELL &&
               goal(g)->site==MOSS_ARCH && !g->y && !g->gait.gliding;
    if (!strcmp(name, "kestrel"))
        return s.area == FIELD && s.secondFire &&
               (s.flags & (ARMED | FORGED | WOOD)) == (ARMED | FORGED | WOOD) &&
               s.weapon == SWORD && s.gold == 27 && s.xp == 120 && valid(p);
    if (!strcmp(name, "endurance"))
        return s.area == FIELD && s.placesRead == p->placesRead &&
               __builtin_popcount((unsigned)s.placesRead)==7 && p->xp==21 && p->hp==100 &&
               dist(s.x,s.z+27)<1.f && dist(p->x,p->z+27)<1.f && valid(p);
    if (!strcmp(name, "longroad"))
        return s.area==FIELD && s.placesRead==p->placesRead && (s.placesRead&(1<<SUN_RING)) && dist(s.x,s.z+27)<1.f && valid(p);
    if (!strcmp(name, "ridge"))
        return s.area == FIELD && s.secondFire && (s.placesRead & (1<<SUN_RING)) && s.z < -45 && !g->y && valid(p);
    if (!strcmp(name, "crossing"))
        return s.area == FIELD && s.secondFire && (s.sunhart & COURIER) && improved(&s, SWORD) && !s.riding && s.placesRead==p->placesRead && valid(p);
    if (!strcmp(name, "livingday"))
        return s.area==FIELD && s.sunrises==1 && p->sunrises==1 && s.clock<900 && s.flags==(ARMED|HEARD|FAVOR) && s.gold==10 && s.xp==30 && !s.herbs && s.fish==1 && s.catches==1 && s.longest==p->longest && (s.discoveries&2);
    if (!strcmp(name, "secondchance"))
        return s.area == FIELD && completed(&s,Q_LAMP) && s.tracked == Q_LAMP && s.sunrises == 1 && s.tea == 4 && !s.herbs && s.gold == 36 && (s.flags & WOOD) && !(s.flags & (HEARD|PRINTS|DEED));
    if (!strcmp(name, "unmarked"))
        return s.area == FIELD && completed(&s, Q_VANISHED) && s.tracked == Q_VANISHED &&
               s.towpath == (TOWPATH_LIT | ROAD_PASS) && s.towpath == p->towpath &&
               s.placesRead == p->placesRead && s.xp == 37 && s.gold == 1 && s.tea==1 && s.herbs==1 &&
               dist(s.x - 5, s.z + 8) < 2.6f;
    if (!strcmp(name, "mill"))
        return s.area == FIELD && completed(&s,Q_WORKS) && s.tracked == Q_WORKS &&
               s.works == (UNDER_MILL|DRIFT_LIFTED|BOTH_SEALS|PURL_FREE|ROLL_READ|BRIDGE_STEPS|GANNET_FLOW|BED_PICKED) &&
               s.works==p->works && s.skiff==p->skiff && s.skiff%POOLS==POST_POOL && s.herbs==2 && s.xp==94;
    if (!strcmp(name, "school"))
        return s.area==FIELD && completed(&s,Q_WORKS) && s.tracked==Q_WORKS &&
               s.works==(UNDER_MILL|DRIFT_LIFTED|BOTH_SEALS|PURL_FREE|ROLL_READ|OSIER_FLOW) &&
               s.works==p->works && s.skiff==p->skiff && s.skiff%POOLS==POST_POOL &&
               s.fish==1 && s.catches==1 && s.xp==84 && (s.placesRead & (1<<OSIER));
    if (!strcmp(name, "postmark"))
        return s.area==FIELD && s.secondFire && s.skyInk==2 && s.petals==SUN_FLOWER && s.windows==EVERY_DOOR &&
               s.lanterns==EVERY_DOOR && s.gold==34 && s.xp==105 && s.tracked==Q_BELL && p->skyInk==s.skyInk && completed(&s,Q_PETALS);
    if (!strcmp(name, "homestead")) {
        const int paper[BOATS] = {SWAN, MOTH, SUN_SAIL, SUN_SAIL, SWAN, MOTH, SUN_SAIL};
        for (int i = 0; i < BOATS; i++)
            if (sailFor(s.fleet, i) != paper[i])
                return false;
        return s.area == HOME && (s.works & GANNET_FLOW) && completed(&s, Q_FLEET) &&
               completed(&s, Q_BELL) && s.fleet == p->fleet && s.crafting >= 8 &&
               s.rabbitBond == 1 && following(&s, HARE) && !s.honey && !s.glass &&
               s.fabric == 1 && s.gold == 71 && s.xp == 339;
    }
    if (!strcmp(name, "detour"))
        return s.area == FIELD && completed(&s, Q_LAMP) && following(&s, HARE) &&
               s.tracked == Q_BELL && s.gold == 28 && s.xp == 70 && (s.snow & MET_YARA) && (s.sunhart & MET_AMA) &&
               s.drove == (DROVE_HEARD | DROVE_REED) &&
               (s.mill & MET_ORLA) && s.wick && !s.secondFire && !s.herbs;
    if (!strcmp(name, "kettle"))
        return s.area == FIELD && s.hillside == 8 && s.nightlight == 8 && s.xp == 56 &&
               s.crafting == 13 && !s.sketches && !s.softStep && s.tracked == Q_POTS &&
               s.borrowers == p->borrowers && (s.borrowers & HULL_LIT) && potGlaze(&s) == 2 &&
               valid(&s);
    if (!strcmp(name, "lamps"))
        return s.area == FIELD && s.hillside == 1 && lampKind(&s) == BARLEY_GOOSE &&
               s.nightlight == p->nightlight && !anyPages(s.leads) && s.xp == 20 &&
               s.crafting == 5 && !s.sketches && !s.softStep && s.tracked == Q_TOR &&
               completed(&s, Q_TOR) && !completed(&s, Q_WILD);
    if (!strcmp(name, "naturalist"))
        return s.area==FIELD && s.hillside==7 && s.nightlight==2 && s.xp==36 && s.crafting==5 && !s.sketches && !s.softStep && s.tracked==Q_BELL;
    if (!strcmp(name, "line"))
        return s.area == FIELD && s.line == WIRE_ALL && s.line == p->line && s.xp == 37 &&
               !s.flags && s.tracked == Q_CABLE && s.x < -68 && valid(p);
    if (!strcmp(name, "social"))
        return s.area == INN && completed(&s,Q_SCORE) && completed(&s,Q_TABLE) &&
               s.xp == 83 && !s.gold && s.breakfast == TABLE_DUCK && s.tracked == Q_TABLE &&
               p->breakfast == s.breakfast && !memcmp(s.conversations,p->conversations,sizeof s.conversations);
    if (!strcmp(name, "basket"))
        return s.area == FIELD && !s.partnership && !s.gold && s.xp == 48 &&
               s.tracked == Q_BASKET && completed(&s, Q_BASKET) && completed(&s, Q_AMBER) &&
               s.dispatch == p->dispatch && (p->dispatch & LATE_HOBB) &&
               (p->dispatch & FIRST_BARGE) && valid(&s);
    if (!strcmp(name, "merchant"))
        return s.area == FIELD && s.partnership == 3 && delivered(&s, 0) == 1 &&
               delivered(&s, 1) == 2 && s.gold >= 3 && s.dispatch == p->dispatch &&
               s.till == p->till && s.partnership == p->partnership && completed(&s, Q_AMBER) &&
               !s.weapon && valid(p);
    if (!strcmp(name, "barge"))
        return s.area == FIELD && s.xp == 48 && !s.flags && !s.weapon && completed(&s, Q_AMBER) &&
               s.tracked == Q_AMBER && s.amber == p->amber && s.gold == 5 && s.cordial == 2 &&
               findEmpty(&s, LOCK_BOX) && findEmpty(p, LOCK_BOX) &&
               !(s.amber & (HUB_MARK | READ_RULE | HEARD_IRIS)) && (s.amber & HATCH_FREE) &&
               panGoods(s.amber, 0) == 18 && panGoods(s.amber, 1) == 37 && valid(p);
    if (!strcmp(name, "amber"))
        return s.area == FIELD && s.xp == 48 && !s.flags && !s.gold && completed(&s, Q_AMBER) &&
               s.tracked == Q_AMBER && s.amber == p->amber && (s.amber & READ_RULE) &&
               (s.amber & HATCH_FREE) && panGoods(s.amber, 0) == 33 && panGoods(s.amber, 1) == 22 &&
               valid(&s);
    // The fair walk spans a sunrise. Cinder fetches one more find
    // (5 XP) after the net (25) and before the parade (65). The next
    // dawn in Farstep clears the daily find and brings Sleet to the roost.
    // Cinder finds another present on the way home to supper.
    if (!strcmp(name, "odyssey") || !strcmp(name, "beforeHome")) {
        // Keep the day-21 check at the last letter. Require another
        // overnight change, not either endpoint, for the complete replay.
        bool home = !strcmp(name, "odyssey");
        if (home && (s.snug != p->snug || !(s.snug & FIRE_LIT) || !(s.snug & LIT_ONCE) ||
                     !(s.palace & WATCHED_FIRE) || !(s.palace & DAWN_PLATE)))
            return false;
        return !(s.hop & BROUGHT_ONE) && research(&s, LEAF_VESPER) == FIELD_NOTE && research(&s, LEAF_PENNY) == FIELD_NOTE &&
               s.area == (home ? SNUG : FIELD) && s.roost == p->roost && s.roostRoom == p->roostRoom &&
               completed(&s, Q_ROOST) && (roostStays(&s) & 3) == 3 &&
               roostGuest(&s) == (home ? KIND_RUSTY : KIND_BLUEBELL) &&
               s.sunrises == (home ? 22 : 21) && !roostTray(&s) && completed(&s, Q_PEAK) &&
               s.post == POST_BITS && s.warm == WARM_BITS && s.kinds == KIND_BITS && s.winds == p->winds && s.winds & WINDS_TOLD && s.peak == p->peak && s.peak & PEAK_TOLD &&
               s.loft == p->loft && completed(&s, Q_CROSS) && s.loft & GOLD_THREAD && s.shuttleTime &&
               s.gooseTime && s.gooseTime == p->gooseTime && s.shuttleTime == p->shuttleTime && s.hop == p->hop &&
               // Breakfast once. Nub's news and sky are in the totals below.
               // Three stamps and one serving, then the flock, first serving, cart,
               // a lower course, an upper watch and the oath.
               // Address plate, first fitting and the last delivery.
               // Three cart crossings and the table at the end of the road.
               s.xp == 60 + 3 * 35 + 65 +
                   80 + 30 + 25 + 65 + 3 * 30 + 80 + 70 + 55 + 70 + 55 + 90 + 180 +
                   // Answer, four bells and Malka's key.
                   20 + 60 + 55 +
                   // Model, load and the repair the street will keep.
                   25 + 35 + 75 +
                   // Release the drop, then cancel the bill at the hearing.
                   45 + 90 +
                   // Two couriers, the martens, both lifts and the return.
                   2 * 5 + 65 + 2 * 15 + 60 + 140 + 2956 + 280 + 320 + 320 + 340 + 375 + 480 + 445 + 660 + 525 + 469 + 335 + 405 + 305 + 215 + 390 + 100 + 110 + 170 + 20 + 90 + 5 + 105 + 5 + 155 + 180 + 75 + 25 + 5 + 65 + 20 + 85 + 3 * 10 + 85 + 120 + 45 + 60 + 20 + 3 * 10 + 80 + 45 +
                   3 * 25 + 55 + 25 + 5 + 4 * 5 + 15 + 25 + 60 +
                   // Sign for the covered walk, deliver both menus and stay for tea.
                   80 + 90 + 3 * skiesTold(&s) + 2 * newsHeard(&s) + (s.march & WALKED_ROUND ? 24 : 0) && !memcmp(s.news, p->news, sizeof s.news) && s.amber == p->amber &&
               panGoods(s.amber, 0) == 18 && panGoods(s.amber, 1) == 37 &&
               (s.keeper & SOUND_HORN) && s.keeper == p->keeper && s.carriage == CART_OPEN &&
               s.chimes == CART_SONG && placedAt(&s, BARLEY_BOX) == SILL_FIRST + 1 &&
               s.watch == WATCH_RECORDS && p->watch == s.watch &&
               !memcmp(s.conversations, p->conversations, sizeof s.conversations) &&
               s.sail == SKY_BITS && s.teaSet == CUP_SUN && s.lamps == LAMPS_KEPT &&
               metWriter(&s) && s.line == WIRE_ALL && p->line == s.line && s.gold == 44 + 105 + 105 + 115 + 125 + 140 + 80 + 90 + 100 + 60 - FIT_COST + 25 - SPOOL_PRICE + 30 + 20 - 5 - 3 + 10 - 6 && s.gold == p->gold &&
               s.partnership == RUNS && freightRate(&s, RUNS) == 29 && s.cordial == 1 &&
               s.till == p->till && s.till >= DAY_TICKS && s.dispatch == p->dispatch &&
               s.stitching.sign == SIGN_KETTLE && p->stitching.sign == SIGN_KETTLE &&
               s.stitching.cut == CLASSIC && s.stitching.trim == 1 &&
               s.stitching.streak == THREAD_DYES - 1 && s.skyInk == 2 &&
               s.room.read == BEDTIME_BITS && hasLenToy(&s) && hasTorTree(&s) &&
               placedAt(&s, TOR_TREE) == WEST_GLASS && displayTurn(&s, TOR_TREE) &&
               placedAt(&s, SHEPHERD_TOY) == SILL_FIRST && s.crafting == 69 + 6 && s.crafting == p->crafting && knowsMoth(&s) &&
               placedAt(&s, TIDE_SHIP) == SILL_FIRST + 2 &&
               placedAt(&s, WRITING_DESK) == BAY_FIRST + 2 &&
               !memcmp(s.room.item, p->room.item, sizeof s.room.item) &&
               p->room.read == s.room.read && s.breakfast == TABLE_DOOR &&
               p->breakfast == s.breakfast && s.lark == p->lark && completed(&s, Q_WINDOW) &&
               s.night == p->night && completed(&s, Q_NIGHT) && mailCount(&s) == MAIL_STOPS &&
               !(s.night & (MAIL_FOUND | MAIL_CLEAR | (MAIL_ALL * MAIL_ESCORT))) &&
               (s.night / MAIL_FLOWN & MAIL_ALL) == 42 &&
               s.riverCase == p->riverCase && completed(&s, Q_CASE) &&
               (s.riverCase & (CASE_TOR | CASE_SEEN)) == (CASE_TOR | CASE_SEEN) &&
               !(s.riverCase & (CASE_STEP | CASE_SPAR | CASE_CART | CASE_SWEET)) &&
               s.minuteCase == p->minuteCase && completed(&s, Q_MINUTE) && !(s.minuteCase & SIGN_BY_NAME) &&
               westGuest(&s) == 3 && (s.minuteCase & TOOK_TEA) && lastWatch(&s, p, true, home) &&
               (s.deep & (READ_UNLIT | ENTERED_UNLIT | BEAT_BIG_DIM)) ==
                   (home ? READ_UNLIT | ENTERED_UNLIT : 0) &&
               s.ashbank == p->ashbank && completed(&s,Q_ASHBANK) &&
               s.ashbank == (FOUND_ASHBANK | MET_WINNOW | MET_LINT | READ_CROWN | OVEN_COLD |
                             FOUND_CUT | MET_SENNET | BASKET_READY | COURAGE_ROAD | BREAD_RISEN |
                             BAKER_RING | ONDRA_RING | FIRST_CRUST | CLEAN_RUN | TRIED_ROAD) &&
               s.pearYard == p->pearYard && completed(&s,Q_SUPPER) &&
               s.pearYard == (PEAR_GATE | PEAR_GUESTS | BREAD_ASHORE | STEW_ASHORE |
                              EXTRA_CHAIR | FIRST_HELPING | 12 * BEST_STEW) &&
               s.sleeve == p->sleeve && completed(&s, Q_SLEEVE) &&
               s.sleeve == SLEEVE_BITS - LOFT_LESSON - 2 * FIRST_BUTTON &&
               s.farstep == p->farstep && completed(&s, Q_FARSTEP) &&
               s.farstep == (FOUND_FARSTEP | FORK_READY | FIRST_LEDGE | NEXT_LEDGE | CALLED_ACROSS |
                             HEEL_TRAIL | HESTER_HOME | PINDA_LEAF | CUT_AGAIN | CLEAR_FORK) &&
               s.quay == p->quay && completed(&s, Q_TRESTLE) &&
               s.quay == (CASE_BEGUN | (CASE_NOTES & ~(1u << EAST_PAPER)) * CASE_NOTE |
                          WEST_PRINT | SHOE_PRINT | FLOOD_UP | HOUSE_THEORY | RED_THREAD | COUNTER_THREAD |
                          NAMES_DRY | NAME_OARS | NETTY_ROUND | PLUM_LOG | PENNANT_SEWN | PENNANT_ON |
                          THREAD_PAID | LINE_HAND | LINE_STAR) &&
               s.sundrift == p->sundrift && completed(&s,Q_SUNDRIFT) &&
               s.sundrift == (FOUND_SANDS | MET_TAVI | TWIN_SHADE | UNDER_SAND | LATCH_ONE | LATCH_TWO | LATCH_FOUR |
                              SPARE_TOOTH | LAMP_GARDEN | TAVI_SAT | LENS_FOUND | LENS_SET | GARDEN_SHOOT |
                              GARDEN_STORY | GARDEN_PLUM | 11u * CUP_LEVEL) &&
               s.passage == p->passage && completed(&s,Q_VOYAGE) && !(s.passage & (BOW_COMPASS | WATCH_STAR)) &&
               (s.passage & WATCH_LINKS) == (SUPPER_BELL | IRON_DRAW) && shipSupper(&s) == 2 && (s.passage & (SAILOR_STORY << 2)) && s.xp == 12852 &&
               s.tracked == Q_POSTSCRIPT && completed(&s, Q_POSTSCRIPT) && s.postscript == p->postscript &&
               s.postscript == (GOOSE_BAG | BOTH_DELIVERED | SHARED_MORNING) &&
               completed(&s, Q_TURN) && s.turn == p->turn &&
               s.turn == (TURN_HERE | TURN_EAST | WITH_OLWEN | SAW_GLASS | SET_GLASS | READ_ENDS | PAIR_PRINT | DRY_WALK) &&
               completed(&s, Q_RUFUS) && s.roadLamps == p->roadLamps &&
               (s.roadLamps & ~LAMP_DAWN) == (NIGHT_RUN | LAMP_AGREED | TIN_DUCK * AT_BELLWATER |
                    (s.palace & STREET_FIRES ? TIN_LOAF : TIN_PAIR) * AT_KETTLE) &&
               completed(&s, Q_LAST_CART) && s.lateCart == p->lateCart &&
               (s.lateCart & ~AVIS_DAWN) == (AVIS_NOTE | AVIS_WOOL | AVIS_SIGN | AVIS_WAIT | AVIS_HERE |
                                               AVIS_HOME | AVIS_RUBBINGS | AVIS_CART * (1 + 4 + 16)) &&
               completed(&s, Q_BUTTON) && s.picnic == p->picnic &&
               s.picnic == (MICE_OVER | 2 * FIRST_SAIL) && completed(&s, Q_ADDRESS) && s.parcels == p->parcels &&
               s.parcels == (BOTH_LABELS | INN_FIRST | NEW_PLATE | BOTH_FITTED | TRADE_SENT | RETURN_BOUGHT) &&
               // The present by the road is sky glass. Going round Len on his way
               // makes it a second later. It was a Starbloom before that. One goes to Talla.
               s.herbs == 3 && s.glass == 10 && s.honey == 1 && !s.fish && s.tea == 1 &&
               s.herbs == p->herbs && s.glass == p->glass && s.honey == p->honey && s.fish == p->fish &&
               s.tea == p->tea && s.convoy == p->convoy && completed(&s, Q_DRIVER) &&
               s.convoy == (DRIVER_NOTE | DRIVER_CUP | FINISHED_ON_GUARD | 7 * RED_ROAD | 7 * RED_SMOOTH |
                            CART_SKILL << BLADES | CART_SKILL << SORCERY) &&
               s.drove == (DROVE_HEARD | DROVE_SILENT | DROVE_OPEN) &&
               s.drove == p->drove && completed(&s, Q_TEETH) &&
               s.lid == (PIP_DESIGN | EXTRA_LID | LID_LEVEL | MARN_FED) &&
               s.lid == p->lid && completed(&s, Q_LID) &&
               s.wheel == p->wheel && completed(&s, Q_WHEEL) &&
               s.wheel == (MET_JEMIMA | BENT_RUSH | RIM_UNIT * LIFT_RIM | ON_AXLE |
                           CART_UNIT * CART_TICKS | GOODS_IN) &&
               (s.tallrain & (TIDE_LESSON | TIDE_KNOT)) == (TIDE_LESSON | FAST_KNOT) &&
               s.tallrain == p->tallrain && completed(&s,Q_TALLRAIN) && !(s.tallrain & CAUGHT_ECHO) &&
               (s.tallrain & (POD_BOUGHT | SHOES_ON | SAW_BEACON | FROST_STONE | VINE_PATH)) ==
                   (POD_BOUGHT | SHOES_ON | SAW_BEACON | FROST_STONE | VINE_PATH) &&
               (s.tallrain & THREE_MUFFLES) == THREE_MUFFLES && (s.tallrain & MAP_POSTED) && (s.tallrain & RETURN_CARGO) &&
               s.thursday == p->thursday && completed(&s, Q_THURSDAY) && (s.calls & KNOT_DONE) &&
               (s.thursday & BOOT_STAR) && !(s.thursday & (KNOT_WAVED | TEA_STAR)) && midwayFirst(&s) == AT_TWILLS &&
               s.hammer == p->hammer && completed(&s, Q_HAMMER) && (s.hammer & BRAKED_HAMMER) &&
               !(s.hammer & CAUGHT_HAMMER) && !s.spare && !p->spare && (s.hammer & TALLA_READ) &&
               newsFrom(&s, SMITH) && !hasNews(&s, SMITH) && skiesTold(&s) == 2 &&
               newsFrom(&s, NUB) && !hasNews(&s,NUB) && (s.ember & MET_NUB) &&
               !memcmp(s.heard, p->heard, sizeof s.heard) &&
               s.school==p->school && completed(&s,Q_SCHOOL) && (s.school&APPLE_TREE) &&
               !(s.school&SHELL_WINS) && cuffHand(s.school)==ICE_HAND &&
               s.curtain==p->curtain && completed(&s,Q_CURTAIN) && (s.curtain&PAID_SPOOL) &&
               !(s.curtain&(TOOK_SEAT|CUT_CHAINS)) &&
               s.thirdCup==p->thirdCup && completed(&s,Q_THIRD) && cupLinks(s.thirdCup)==2 &&
               (s.thirdCup&DAYS_DONE)==DAYS_DONE && !(s.thirdCup&OLD_ABOVE) &&
               s.braid == p->braid && completed(&s, Q_POCKETS) && !foundWith(s.braid) &&
               s.trials == p->trials && completed(&s, Q_TRIALS) &&
               (s.trials & (BRIDGE_MARK * 7 | BOUT_MARK * 7)) == BRIDGE_MARK * 7 && (s.trials & FITTING_PAID) && ((s.trials / FITTING) & 3) == QUICK_GRIP && completed(&s, Q_POST) && s.skyful == p->skyful && s.us[0] == p->us[0] && s.us[1] == p->us[1] && completed(&s, Q_SKYFUL) && s.um == p->um && completed(&s, Q_UM) && s.topsy == p->topsy && completed(&s, Q_TOPSY) && s.playtime == p->playtime && completed(&s, Q_PLAY) && s.wave == p->wave && completed(&s, Q_WAVE) && s.teapot == p->teapot && completed(&s, Q_TEAPOT) && s.isles == LOOKED_UP * 2 - 1 && p->isles == s.isles && completed(&s, Q_STARS) && (s.choir & BELL_CHOSEN) == BELL_STAYS &&
               s.choir == p->choir && s.ember == p->ember && completed(&s, Q_EMBER) && s.deep == p->deep && completed(&s, Q_DEEP) && s.coast == p->coast && completed(&s, Q_COAST) && s.city == p->city && completed(&s, Q_CITY) && s.table == p->table && completed(&s, Q_MEETING) && (s.table & RETURNED_HOURS) && !s.crypt && !p->crypt && s.tracks == p->tracks &&
               s.tracks == (TRACK_BITS & ~HUNG_LOW) && s.march == p->march && (s.march & CARRIED_WORD) &&
               s.marchSites == p->marchSites && s.hold == p->hold && (s.hold & OWL_BADGE) &&
               !(s.hold & SENT_GOODNIGHT) && s.knock == p->knock && (s.knock & RETURN_WIRE) &&
               !(s.knock & SENT_SUPPER) && !memcmp(s.valves, p->valves, sizeof s.valves) &&
               s.listener == p->listener && s.outfit == (home ? WAYFARER : STAR_CAPE) &&
               p->outfit == s.outfit && s.printer == p->printer &&
               favoriteSlide(&s) == 3 && picturesMade(&s) == 2 &&
               placedAt(&s, NIGHT_GLASS) == LEFT_LEDGE && displayTurn(&s, NIGHT_GLASS) &&
               research(&s, LEAF_LISTENER) == FIELD_NOTE &&
               placedAt(&s, PENNY_LAMP) == EAST_GLASS && s.skyworks == p->skyworks &&
               (s.skyworks & STORED_WIND) && lampKind(&s) == KETTLE_CRAB &&
               s.nightlight == p->nightlight && s.borrowers == p->borrowers && potGlaze(&s) == 3 &&
               placedAt(&s, POT_LAMP) == SILL_LAST && s.garland == FAMILY_RING &&
               (s.fold & WOOL_GIFT) && samePages(finishedStories(&s), firstPages(QUEST_COUNT)) &&
               samePages(finishedStories(p), finishedStories(&s)) && (s.ledger & KEYSTONE) &&
               s.firstFire && s.secondFire && s.woven && s.softStep && s.signals == KINGFISHER &&
               (s.fleet & SHARED_LIGHT) && (s.works & GANNET_FLOW);
    }
    if (!strcmp(name, "pasture"))
        return s.area==FIELD && s.xp==38 && !s.gold && !s.flags && completed(&s,Q_SHEEP) &&
               s.tracked==Q_SHEEP && inFold(&s)==ALL_EWES && (s.fold&WOOL_GIFT) &&
               s.fold==p->fold && (s.fold&TURNOUT) && s.sunrises==1 && !s.bran && !s.flax && !s.midge;
    if (!strcmp(name, "wedding"))
        return s.area==FIELD && s.tracked==Q_GARLAND && s.garland==FAMILY_RING &&
               s.wreath==FULL_WREATH && s.hoof==p->hoof && s.xp==49 && s.gold==0 &&
               s.wreath==p->wreath && !s.flags && completed(&s,Q_GARLAND);
    if (!strcmp(name, "visitors"))
        return s.area==FIELD && s.xp==31 && s.sunrises==1 && (s.placesRead & (1<<SHAREHOUSE)) &&
               (s.placesRead & (1<<BLUE_CART)) &&
               s.woven && s.crafting==5 && s.outfit==PATCHWORK &&
               s.nightTales==p->nightTales && s.dawnTales==p->dawnTales && s.bySun==p->bySun &&
               ((s.nightTales & s.dawnTales) & 49152)==49152 && (s.bySun&49152)==16384 &&
               !s.flags && s.tracked==Q_BELL;
    if (!strcmp(name, "lark"))
        return s.area==FIELD && s.tracked==Q_BELL && s.lark==p->lark &&
               completed(&s,Q_WINDOW) && litRings(&s)==SHUTTERS && s.xp==36 &&
               !s.flags && !s.works && s.stored==1 && s.tea==1 && s.gold==0;
    if (!strcmp(name, "roads"))
        return s.area == FIELD && (s.windSites & 30) == 30 && (s.fallsSites & 14) == 14 &&
               s.honey == 1 && s.fish == 1 && s.glass == 1 && s.catches == 1 &&
               s.windSites == p->windSites && s.fallsSites == p->fallsSites;
    if (!strcmp(name, "spar"))
        return s.area == FIELD && s.gold == 12 && s.xp == 35 && s.flags == ARMED && s.hp == 100 &&
               p->hp == 100 && s.outfit == FEATHER_MAIL && p->outfit == s.outfit &&
               s.badges == GRADUATED && s.badges == p->badges && s.bestBout > 0 &&
               s.bestBout == p->bestBout && s.blades == p->blades && rank(&s, BLADES) == 2 &&
               completed(&s, Q_FEN) && !g->bout.running;
    if (!strcmp(name, "snow"))
        return s.area == WINDMERE && s.snow == (MET_YARA | WOKE_RIME | RANG_GONG) &&
               s.outfit == STORMWEAVE && p->outfit == s.outfit && s.suns == SUNS_ALL &&
               s.xp == 64 && s.snow == p->snow && s.suns == p->suns && s.iceStop == p->iceStop &&
               s.snowSites == p->snowSites;
    if (!strcmp(name, "river"))
        return s.area == BELLWATER && s.outfit == GLASSBINDER && p->outfit == s.outfit &&
               s.gold == 12 && s.xp == 125 &&
               s.mill == (MET_ORLA | WEST_FLOW | EAST_FLOW | REVERSED | COUNTED) &&
               s.ledger == (MET_NIM | WEIGHED | KEYSTONE) && weight(&s, 0) == 2 &&
               weight(&s, 1) == 3 && p->mill == s.mill && p->ledger == s.ledger &&
               s.weights == p->weights && s.westPipe == p->westPipe && s.eastPipe == p->eastPipe;
    return false;
}
