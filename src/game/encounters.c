#include "game.h"
#include "roster.h"
#include "hoofbeat.h"
#include "warning.h"

const Encounter encounters[] = {
    [CAPTAIN] = {"Captain Clack", BRASS_OWL, TRAINING, 0, 1.5f, 1, 0, 0, 0, 0},
    [BOLT] = {"Copper Bolt", HOUND, TRAINING, 0, 4, 148, 0, 0, 0, 0},
    [PEAL] = {"Peal", LANTERN_MOTH, TRAINING, -3.4f, 2.55f, 87, 0, 0, 0, 0},
    [CHIME_KITE] = {"Chime", LANTERN_MOTH, TRAINING, 3.4f, 2.55f, 87, 0, 0, 0, 0},
    [VESPER] = {"Vesper", STAR_HERON, MERIDIAN, 0, 1.3f, LOCK_HP, 0, 0, 0, 0},
    [ROOK] = {"Grand Rook", CROWN_ROOK, TRAINING, 0, 3.86f, 382, 0, 0, 0, 0},
    [ROAD_HOUND] = {"Stone hound", HOUND, FIELD, 4, 46, 60, 35, 8, WOOD, 0},
    [BRASS_KEEPER] = {"Brass keeper", WARDEN, VAULT, 0, 7, 145, 60, 18, BOSS, 0},
    [CACHE_STONE] = {"Millstone imp", COBBLE, FIELD, -15, 49, 49, 18, 7, 0, 1},
    [WOOD_MOTH] = {"Glasswing", LANTERN_MOTH, FIELD, 16, 51, 44, 21, 9, 0, 2},
    [ASH_WOLVES] = {"Ash wolf", HOUND, FIELD, 48, -32, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 1] = {"Ash wolf", HOUND, FIELD, 52, -34, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 2] = {"Ash wolf", HOUND, FIELD, -56, -65, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 3] = {"Ash wolf", HOUND, FIELD, -52, -63, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 4] = {"Ash wolf", HOUND, FIELD, 52, -118, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 5] = {"Ash wolf", HOUND, FIELD, 56, -117, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 6] = {"Ash wolf", HOUND, BELLBOUGH, -34, 8, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 7] = {"Ash wolf", HOUND, BELLBOUGH, -37, 10.5f, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 8] = {"Ash wolf", HOUND, BELLBOUGH, 33, 44, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 9] = {"Ash wolf", HOUND, BELLBOUGH, 31, 47, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 10] = {"Ash wolf", HOUND, BELLBOUGH, -30, -17, 46, 0, 0, 0, 0},
    [ASH_WOLVES + 11] = {"Ash wolf", HOUND, BELLBOUGH, -33, -19.5f, 46, 0, 0, 0, 0},
    [CRYPT_FOES] = {"Drowned sentinel", SENTINEL, CRYPT, 0, -6.4f, 66, 0, 0, 0, 0},
    [CRYPT_FOES + 1] = {"Drowned sentinel", SENTINEL, CRYPT, .6f, 1.8f, 66, 0, 0, 0, 0},
    [CRYPT_FOES + 2] = {"Drowned sentinel", SENTINEL, CRYPT, 11.4f, -4.6f, 66, 0, 0, 0, 0},
    [CRYPT_FOES + 3] = {"Lantern wisp", WISP, CRYPT, -8.8f, -5.6f, 26, 0, 0, 0, 0},
    [CRYPT_FOES + 4] = {"Lantern wisp", WISP, CRYPT, 9.4f, 2.6f, 26, 0, 0, 0, 0},
    [CRYPT_FOES + 5] = {"Lantern wisp", WISP, CRYPT, -14.2f, -5, 26, 0, 0, 0, 0},
    [UNDERTOW] = {"Undertow", DROWNED_CAPTAIN, CRYPT, 0, 15.6f, 260, 0, 0, 0, 0},
    [UNDERTOW_WISPS] = {"Lantern wisp", WISP, CRYPT, -4.6f, 14, 26, 0, 0, 0, 0},
    [UNDERTOW_WISPS + 1] = {"Lantern wisp", WISP, CRYPT, 4.6f, 14, 26, 0, 0, 0, 0},
    [BRIAR_FOES] = {"Hedgeback", HEDGEBACK, BRIAR, 12.8f, -7.4f, 54, 0, 0, 0, 0},
    [BRIAR_FOES + 1] = {"Hedgeback", HEDGEBACK, BRIAR, 12.2f, 3.2f, 54, 0, 0, 0, 0},
    [BRIAR_FOES + 2] = {"Gloamcap", GLOAMCAP, BRIAR, -11.6f, -7.8f, 34, 0, 0, 0, 0},
    [BRIAR_FOES + 3] = {"Gloamcap", GLOAMCAP, BRIAR, -14.8f, -1.2f, 34, 0, 0, 0, 0},
    [BRIAR_FOES + 4] = {"Gloamcap", GLOAMCAP, BRIAR, -11.2f, 4.2f, 34, 0, 0, 0, 0},
    [BRIAR_FOES + 5] = {"Straw warden", STRAW, BRIAR, 0, -6.6f, 40, 0, 0, 0, 0},
    [BRIAR_FOES + 6] = {"Straw warden", STRAW, BRIAR, -4, 1.6f, 40, 0, 0, 0, 0},
    [BRIAR_FOES + 7] = {"Straw warden", STRAW, BRIAR, 4, 1.6f, 40, 0, 0, 0, 0},
    [BRIAR_FOES + 8] = {"Straw warden", STRAW, BRIAR, 0, 3.6f, 40, 0, 0, 0, 0},
    [OLD_HEDGE_FOE] = {"Old Hedge", OLD_HEDGE, BRIAR, 0, 16.4f, 240, 0, 0, 0, 0},
    [HEDGE_CAPS] = {"Gloamcap", GLOAMCAP, BRIAR, -9.4f, 14.8f, 34, 0, 0, 0, 0},
    [HEDGE_CAPS + 1] = {"Gloamcap", GLOAMCAP, BRIAR, 9.4f, 14.8f, 34, 0, 0, 0, 0},
    [WILD_FOES] = {"Hedgeback", HEDGEBACK, THORNWILD, 15, -9.4f, 54, 0, 0, 0, 0},
    [WILD_FOES + 1] = {"Hedgeback", HEDGEBACK, THORNWILD, -18, 23.4f, 54, 0, 0, 0, 0},
    [WILD_FOES + 2] = {"Gloamcap", GLOAMCAP, THORNWILD, 3.4f, -3, 34, 0, 0, 0, 0},
    [WILD_FOES + 3] = {"Straw warden", STRAW, THORNWILD, -9.6f, -9, 40, 0, 0, 0, 0},
    [WILD_FOES + 4] = {"Straw warden", STRAW, THORNWILD, 14, 18.4f, 40, 0, 0, 0, 0},
    [QUARRY_FOES] = {"Rattlebriar", RATTLER, THORNWILD, -18, .6f, 150, 0, 0, 0, 0},
    [QUARRY_FOES + 1] = {"Lampwick", BIG_CAP, THORNWILD, 17, 5.4f, 130, 0, 0, 0, 0},
    [QUARRY_FOES + 2] = {"Long Tom", STILTS, THORNWILD, 0, 22, 170, 0, 0, 0, 0},
    [TOM_GANG] = {"Straw warden", STRAW, THORNWILD, -6, 16.6f, 40, 0, 0, 0, 0},
    [TOM_GANG + 1] = {"Straw warden", STRAW, THORNWILD, 6, 22.6f, 40, 0, 0, 0, 0},
    [KING_FOE] = {"Briar King", BRIAR_KING, THORN_COURT, 0, 6, 360, 0, 0, 0, 0},
    [CORD_FOES] = {"Old cord", OLD_CORD, THORN_COURT, -10, 1, 34, 0, 0, 0, 0},
    [CORD_FOES + 1] = {"Old cord", OLD_CORD, THORN_COURT, 10, 1, 34, 0, 0, 0, 0},
    [CORD_FOES + 2] = {"Old cord", OLD_CORD, THORN_COURT, 0, 12.6f, 34, 0, 0, 0, 0},
    [COURT_GANG] = {"Straw guard", STRAW, THORN_COURT, -10, 9, 40, 0, 0, 0, 0},
    [COURT_GANG + 1] = {"Straw guard", STRAW, THORN_COURT, 10, 9, 40, 0, 0, 0, 0},
    [CELLAR_FOES] = {"Potling", POTLING, INN_CELLAR, -5, -4, 26, 0, 0, 0, 0},
    [CELLAR_FOES + 1] = {"Skillet", SKILLET, INN_CELLAR, 4.6f, -3.4f, 32, 0, 0, 0, 0},
    [CELLAR_FOES + 2] = {"Potling", POTLING, INN_CELLAR, 4.4f, 3.4f, 26, 0, 0, 0, 0},
    [CELLAR_FOES + 3] = {"Skillet", SKILLET, INN_CELLAR, -4.6f, 4, 32, 0, 0, 0, 0},
    [COPPER_FOE] = {"The Big Copper", BIG_COPPER, INN_CELLAR, 0, 8.4f, 170, 0, 0, 0, 0},
    [WORK_FOES] = {"Clinker", CLINKER, OLD_WORKINGS, 3.4f, -7.6f, 44, 0, 0, 0, 0},
    [WORK_FOES + 1] = {"Clinker", CLINKER, OLD_WORKINGS, -11.6f, .8f, 44, 0, 0, 0, 0},
    [WORK_FOES + 2] = {"Clinker", CLINKER, OLD_WORKINGS, 11.4f, 1.6f, 44, 0, 0, 0, 0},
    [WORK_FOES + 3] = {"Huffer", HUFFER, OLD_WORKINGS, -3.6f, -3, 48, 0, 0, 0, 0},
    [WORK_FOES + 4] = {"Huffer", HUFFER, OLD_WORKINGS, 0, 4.4f, 48, 0, 0, 0, 0},
    [COLOSSUS_FOE] = {"Ashen Colossus", COLOSSUS, OLD_WORKINGS, 0, 14, 250, 0, 0, 0, 0},
    [SPILLED_FOES] = {"Clinker", CLINKER, OLD_WORKINGS, -12, 10, 44, 0, 0, 0, 0},
    [SPILLED_FOES + 1] = {"Clinker", CLINKER, OLD_WORKINGS, 12, 10, 44, 0, 0, 0, 0},
    [DEEP_FOES] = {"Dimling", DIMLING, UNLIT_ROOMS, 3.2f, -8, 40, 0, 0, 0, 0},
    [DEEP_FOES + 1] = {"Dimling", DIMLING, UNLIT_ROOMS, -11.4f, .4f, 40, 0, 0, 0, 0},
    [DEEP_FOES + 2] = {"Dimling", DIMLING, UNLIT_ROOMS, 11.4f, 2, 40, 0, 0, 0, 0},
    [DEEP_FOES + 3] = {"Dimling", DIMLING, UNLIT_ROOMS, 1.4f, 4.4f, 40, 0, 0, 0, 0},
    [DEEP_FOES + 4] = {"Snuffer", SNUFFER, UNLIT_ROOMS, -3, -3.4f, 42, 0, 0, 0, 0},
    [DEEP_FOES + 5] = {"Snuffer", SNUFFER, UNLIT_ROOMS, 6.8f, -2.4f, 42, 0, 0, 0, 0},
    [BIG_DIM_FOE] = {"The Big Dim", BIG_DIM, UNLIT_ROOMS, 0, 14.4f, 230, 0, 0, 0, 0},
    [SHADE_FOES] = {"The Big Dim", BIG_DIM, UNLIT_ROOMS, -5.6f, 11.6f, 1, 0, 0, 0, 0},
    [SHADE_FOES + 1] = {"The Big Dim", BIG_DIM, UNLIT_ROOMS, 5.6f, 11.6f, 1, 0, 0, 0, 0},
    [CURIOUS_FOES] = {"Dimling", DIMLING, UNLIT_ROOMS, -11, 10.4f, 40, 0, 0, 0, 0},
    [CURIOUS_FOES + 1] = {"Dimling", DIMLING, UNLIT_ROOMS, 11, 10.4f, 40, 0, 0, 0, 0},
    [LOOK_FOES] = {"Bottler", BOTTLER, LOOKING_ROOMS, 0, -7.4f, 46, 0, 0, 0, 0},
    [LOOK_FOES + 1] = {"Bottler", BOTTLER, LOOKING_ROOMS, -10.4f, -1.4f, 46, 0, 0, 0, 0},
    [LOOK_FOES + 2] = {"Bottler", BOTTLER, LOOKING_ROOMS, 10.4f, -1.4f, 46, 0, 0, 0, 0},
    [LOOK_FOES + 3] = {"Glimmer", GLIMMER, LOOKING_ROOMS, -4.6f, -4.6f, 34, 0, 0, 0, 0},
    [LOOK_FOES + 4] = {"Glimmer", GLIMMER, LOOKING_ROOMS, 4.8f, .4f, 34, 0, 0, 0, 0},
    [LOOK_FOES + 5] = {"Glimmer", GLIMMER, LOOKING_ROOMS, 0, 3.6f, 34, 0, 0, 0, 0},
    [LOOKING_FOE] = {"The Tall Mirror", LOOKING, LOOKING_ROOMS, 0, 12.6f, 240, 0, 0, 0, 0},
    [ARMOR_FOES] = {"Tin Guard", TIN_GUARD, ARMORY, -3, -5.4f, 54, 0, 0, 0, 0},
    [ARMOR_FOES + 1] = {"Tin Guard", TIN_GUARD, ARMORY, 3, -5.4f, 54, 0, 0, 0, 0},
    [ARMOR_FOES + 2] = {"Tin Guard", TIN_GUARD, ARMORY, -10.4f, -1.4f, 54, 0, 0, 0, 0},
    [ARMOR_FOES + 3] = {"Tin Guard", TIN_GUARD, ARMORY, 10.4f, -1.4f, 54, 0, 0, 0, 0},
    [ARMOR_FOES + 4] = {"Mothlight", MOTHLIGHT, ARMORY, 0, -1, 28, 0, 0, 0, 0},
    [ARMOR_FOES + 5] = {"Mothlight", MOTHLIGHT, ARMORY, -9, 5, 28, 0, 0, 0, 0},
    [ARMOR_FOES + 6] = {"Mothlight", MOTHLIGHT, ARMORY, 9, 5, 28, 0, 0, 0, 0},
    [EMPTY_FOE] = {"The Empty Armor", EMPTY_ARMOR, ARMORY, 0, 11.4f, 260, 0, 0, 0, 0},
    [WINTER_FOES] = {"Snowling", SNOWLING, BAD_WINTER, -3, -3.4f, 40, 0, 0, 0, 0},
    [WINTER_FOES + 1] = {"Snowling", SNOWLING, BAD_WINTER, 3, -3.4f, 40, 0, 0, 0, 0},
    [WINTER_FOES + 2] = {"Snowling", SNOWLING, BAD_WINTER, -7.4f, 3, 40, 0, 0, 0, 0},
    [WINTER_FOES + 3] = {"Snowling", SNOWLING, BAD_WINTER, 7.4f, 3, 40, 0, 0, 0, 0},
    [WINTER_FOES + 4] = {"Flurry", FLURRY, BAD_WINTER, 0, .6f, 30, 0, 0, 0, 0},
    [WINTER_FOES + 5] = {"Flurry", FLURRY, BAD_WINTER, -11, -2.6f, 30, 0, 0, 0, 0},
    [WINTER_FOES + 6] = {"Flurry", FLURRY, BAD_WINTER, 11, -2.6f, 30, 0, 0, 0, 0},
    [WINTER_FOE] = {"The Bad Winter", BAD_WINTER_FOE, BAD_WINTER, 0, 11.6f, 280, 0, 0, 0, 0},
    [GULLY_FOES] = {"Snaffler", SNAFFLER, GULLY, -2.6f, -2.4f, 38, 0, 0, 0, 0},
    [GULLY_FOES + 1] = {"Snaffler", SNAFFLER, GULLY, 2.6f, .6f, 38, 0, 0, 0, 0},
    [GULLY_FOES + 2] = {"Snaffler", SNAFFLER, GULLY, -2.4f, 6.8f, 38, 0, 0, 0, 0},
    [GULLY_FOES + 3] = {"Snaffler", SNAFFLER, GULLY, 12, -4.6f, 38, 0, 0, 0, 0},
    [GULLY_FOES + 4] = {"Slinger", SLINGER, GULLY, -11.4f, -4.4f, 32, 0, 0, 0, 0},
    [GULLY_FOES + 5] = {"Slinger", SLINGER, GULLY, 9.6f, 8, 32, 0, 0, 0, 0},
    [GULLY_FOES + 6] = {"Grumblestone", GRUMBLE, GULLY, 13, 3.6f, 60, 0, 0, 0, 0},
    [GULLY_FOES + 7] = {"Grumblestone", GRUMBLE, GULLY, -13, 2.6f, 60, 0, 0, 0, 0},
    [GULLY_FOES + 8] = {"Grumblestone", GRUMBLE, GULLY, -15.6f, 6.8f, 60, 0, 0, 0, 0},
    [MA_FOE] = {"Ma Snaffle", MA_SNAFFLE, GULLY, 0, 19, 240, 0, 0, 0, 0},
    [MA_GANG] = {"Snaffler", SNAFFLER, GULLY, -9, 20.4f, 38, 0, 0, 0, 0},
    [MA_GANG + 1] = {"Snaffler", SNAFFLER, GULLY, 10.4f, 20.4f, 38, 0, 0, 0, 0},
    [HOLLOW_FOES] = {"Old Harrow", HARROW, CROOKED_FIELD, 0, 5.4f, 170, 0, 0, 0, 0},
    [HOLLOW_FOES + 1] = {"The Spout", SPOUT, DRIPPING_POOL, 0, 4.6f, 160, 0, 0, 0, 0},
    [HOLLOW_FOES + 2] = {"The Draught", DRAUGHT, DRAUGHTY_CORRIE, 0, 5.6f, 160, 0, 0, 0, 0},
    [HOLLOW_FOES + 3] = {"The Tangle-Harp", HARP, HUMMING_HOLLOW, 0, 5.2f, 150, 0, 0, 0, 0},
    [SEA_FOES] = {"Splot", SPLOT, HIGH_TIDE, -9, 5.4f, 24, 0, 0, 0, 0},
    [SEA_FOES + 1] = {"Splot", SPLOT, HIGH_TIDE, 9, 5.8f, 24, 0, 0, 0, 0},
    [SEA_FOES + 2] = {"Splot", SPLOT, HIGH_TIDE, -8.6f, 14.6f, 24, 0, 0, 0, 0},
    [SEA_FOES + 3] = {"Splot", SPLOT, HIGH_TIDE, 8.6f, 14.8f, 24, 0, 0, 0, 0},
    [PLUG_FOE] = {"The Plug", PLUG, HIGH_TIDE, 0, 11, 230, 0, 0, 0, 0},
    [HALL_FOES] = {"Paper dart", PAPER_DART, LONG_HALLWAY, -3, 6.6f, 20, 0, 0, 0, 0},
    [HALL_FOES + 1] = {"Paper dart", PAPER_DART, LONG_HALLWAY, 3, 6.8f, 20, 0, 0, 0, 0},
    [HALL_FOES + 2] = {"Paper dart", PAPER_DART, LONG_HALLWAY, -5.4f, 17.4f, 20, 0, 0, 0, 0},
    [HALL_FOES + 3] = {"Paper dart", PAPER_DART, LONG_HALLWAY, 5.4f, 17.6f, 20, 0, 0, 0, 0},
    [HEADWIND_FOE] = {"The Headwind", HEADWIND, LONG_HALLWAY, 0, 12.4f, 340, 0, 0, 0, 0},
    [BALL_FOES] = {"Candlewick", CANDLEWICK, TOPSIDE, -5, 9.4f, 14, 0, 0, 0, 0},
    [BALL_FOES + 1] = {"Candlewick", CANDLEWICK, TOPSIDE, 5, 9.4f, 14, 0, 0, 0, 0},
    [BALL_FOES + 2] = {"Candlewick", CANDLEWICK, TOPSIDE, -5.4f, 16.6f, 14, 0, 0, 0, 0},
    [BALL_FOES + 3] = {"Candlewick", CANDLEWICK, TOPSIDE, 5.4f, 16.6f, 14, 0, 0, 0, 0},
    [CHANDELIER_FOE] = {"The Chandelier", CHANDELIER, TOPSIDE, 0, 13.4f, 340, 0, 0, 0, 0},
    [DUST_FOES] = {"Bit of Fluff", DUST_FLUFF, BACK_CUPBOARD, 4.4f, 7.4f, 14, 0, 0, 0, 0},
    [DUST_FOES + 1] = {"Bit of Fluff", DUST_FLUFF, BACK_CUPBOARD, -7, 13, 14, 0, 0, 0, 0},
    [DUST_FOES + 2] = {"Bit of Fluff", DUST_FLUFF, BACK_CUPBOARD, 5, 17, 14, 0, 0, 0, 0},
    [BUNNY_FOE] = {"The Dust Bunny", DUST_BUNNY, BACK_CUPBOARD, 0, 13.4f, 340, 0, 0, 0, 0},
    [HUSH_FOES] = {"Psst", PSST, DARK_BIT, 3.6f, 8, 14, 0, 0, 0, 0},
    [HUSH_FOES + 1] = {"Psst", PSST, DARK_BIT, -9, 13, 14, 0, 0, 0, 0},
    [HUSH_FOES + 2] = {"Psst", PSST, DARK_BIT, 9, 16, 14, 0, 0, 0, 0},
    [SWIFT_FOE] = {"Swift", BRASS_HARE, HARES_TURN, -LANTERN_X, POST_HILL, 46, 0, 0, 0, 0},
    [SURE_FOE] = {"Sure", BRASS_HARE, HARES_TURN, LANTERN_X, POST_HILL, 54, 0, 0, 0, 0},
    [RAM_FOE] = {"Gate ram", TOLL_RAM, TOLL_CUT, -SLATE_POST_X, 6.85f, 82, 0, 0, 0, 0},
    [BELL_FOE] = {"Toll bell", TOLL_BELL, TOLL_CUT, 1.95f, -3.15f, 48, 0, 0, 0, 0},
    [WATTLE_FOE] = {"Wattle", WATTLE, TOOTH_GAP, 0, -.7f, 88, 0, 0, 0, 0},
    [SOWER_FOE] = {"Sower", SOWER, TOOTH_GAP, 0, 2.3f, 54, 0, 0, 0, 0},
    [HOOK_FOE] = {"Hook", BILLHOOK, TOOTH_GAP, 4.1f, 3.3f, 68, 0, 0, 0, 0},
    [SHUSH_FOE] = {"The Shush", SHUSH, DARK_BIT, 0, 12.4f, 350, 0, 0, 0, 0},
};
const Species species[] = {
    // pace, hearing, home radius, body, reach, anticipation, rest, strength
    [BRASS_OWL] = {0, 9, 16, .661f, 3.42f, 64, 98, 0, 0},
    [STAR_HERON] = {0, 36, 36, 1.22f, 39, 91, 101, 21, 0},
    [CROWN_ROOK] = {3.19, 24, 24, .737, 4.73, 53, 46, 0, 0},
    [HOUND] = {3.78, 10.1, 16, .46, 2.61, 38, 51, 13, 0},
    [WARDEN] = {2.41, 23, 26, .693, 3.58, 56, 54, 21, MASSIVE},
    [COBBLE] = {2.86, 8, 11.3, .427, 2.24, 53, 48, 12, 0},
    [LANTERN_MOTH] = {2.51, 9.2, 12, .397, 9.41, 61, 65, 14, 0},
    [SENTINEL] = {1.94, 8.6, 11, .52, 2.94, 58, 78, 15, 0},
    [WISP] = {3.42, 9.6, 12, .34, 7.8, 50, 62, 9, 0},
    [DROWNED_CAPTAIN] = {2.52, 13, 15, .68, 3.62, 54, 58, 18, TALL | LEADER},
    [HEDGEBACK] = {2.1f, 9.5f, 13, .56f, 7.6f, 46, 66, 14, CHARGER},
    [GLOAMCAP] = {1, 8.6f, 12, .42f, 3.4f, 48, 78, 9, 0},
    [STRAW] = {2.4f, 7.6f, 13, .4f, 2.62f, 46, 70, 10, 0},
    [OLD_HEDGE] = {1.75f, 13, 16, 1.02f, 3.9f, 58, 64, 18, MASSIVE | RAMMER},
    [RATTLER] = {2.3f, 11, 15, .78f, 8.6f, 44, 84, 15, CHARGER},
    [BIG_CAP] = {1, 10.5f, 14, .74f, 4.9f, 54, 84, 13, 0},
    [STILTS] = {2.2f, 12, 16, .5f, 3.7f, 56, 66, 15, TALL | ROOTED},
    [BRIAR_KING] = {2, 17, 21, .95f, 3.8f, 54, 62, 16, MASSIVE | RAMMER},
    [POTLING] = {2.8f, 7.6f, 12, .4f, 2.3f, 44, 74, 8, 0},
    [SKILLET] = {2.2f, 7.6f, 12, .4f, 2.9f, 54, 78, 11, 0},
    [BIG_COPPER] = {1.7f, 10.5f, 16, .95f, 3.7f, 58, 70, 14, MASSIVE},
    [CLINKER] = {2.3f, 8.8f, 13, .46f, 6.6f, 46, 74, 12, CHARGER},
    [HUFFER] = {1.8f, 9, 12, .52f, 5, 52, 86, 7, 0},
    [COLOSSUS] = {1.7f, 14, 18, 1.15f, 4.2f, 62, 72, 14, MASSIVE | RAMMER},
    [DIMLING] = {2.6f, 8, 12, .42f, 2.4f, 48, 72, 9, 0},
    [SNUFFER] = {2, 9.4f, 12, .42f, 8.4f, 56, 84, 8, 0},
    [BIG_DIM] = {2, 14, 18, 1, 4, 64, 72, 14, MASSIVE},
    [BOTTLER] = {2.2f, 8.4f, 12, .46f, 6.4f, 48, 80, 11, CHARGER},
    [GLIMMER] = {2.9f, 8.6f, 12, .38f, 2.6f, 46, 66, 9, 0},
    [LOOKING] = {1.9f, 13, 16, .9f, 3.9f, 60, 86, 14, MASSIVE},
    [TIN_GUARD] = {1.9f, 8.4f, 12, .46f, 2.8f, 54, 80, 12, 0},
    [MOTHLIGHT] = {2.4f, 8.6f, 12, .34f, 8.2f, 56, 84, 8, 0},
    [EMPTY_ARMOR] = {1.9f, 12.4f, 16, .86f, 3.9f, 62, 84, 15, MASSIVE},
    [SNOWLING] = {2.3f, 8.4f, 12, .4f, 2.4f, 52, 74, 10, 0},
    [FLURRY] = {2.5f, 8.6f, 12, .4f, 8.2f, 56, 86, 9, 0},
    [BAD_WINTER_FOE] = {1.7f, 13, 16, 1, 4.1f, 66, 80, 15, MASSIVE},
    [SNAFFLER] = {2.9f, 8.2f, 12, .38f, 2.3f, 44, 84, 9, 0}, // A long rest, for showing off in
    [SLINGER] = {2, 9.4f, 12, .38f, 8.6f, 56, 92, 8, 0},
    [GRUMBLE] = {1.9f, 7.6f, 10, .56f, 7, 50, 76, 13, CHARGER},
    [MA_SNAFFLE] = {1.9f, 12.4f, 16, .84f, 3.8f, 64, 80, 13, MASSIVE},
    [HARROW] = {2.1f, 13, 19, .92f, 3.4f, 52, 78, 14, MASSIVE | RAMMER},
    [SPOUT] = {2.5f, 13, 19, .62f, 3.2f, 52, 66, 13, TALL},
    [DRAUGHT] = {2.4f, 13, 19, .56f, 4.3f, 54, 92, 11, TALL},
    [HARP] = {1, 13, 19, 1.05f, 3.6f, 60, 60, 12, TALL | ROOTED},
    [SPLOT] = {1.7f, 7, 9, .45f, 1.6f, 52, 84, 5, 0},
    [PLUG] = {1.8f, 12, 16, 1.2f, 3.7f, 66, 96, 12, MASSIVE},
    [PAPER_DART] = {2.3f, 6, 9, .4f, 1.5f, 46, 78, 4, 0},
    [HEADWIND] = {1.5f, 11, 15, 1.1f, 3.5f, 64, 92, 12, MASSIVE},
    [CANDLEWICK] = {2.1f, 6, 9, .5f, 1.5f, 48, 80, 4, 0},
    [CHANDELIER] = {1.7f, 11, 15, 1.2f, 3.5f, 64, 92, 12, MASSIVE},
    [DUST_FLUFF] = {2.1f, 6, 9, .5f, 1.5f, 48, 80, 4, 0},
    [DUST_BUNNY] = {1.9f, 11, 15, 1.2f, 3.5f, 64, 92, 12, MASSIVE},
    [PSST] = {2.1f, 6, 9, .5f, 1.5f, 48, 80, 4, 0},
    [BRASS_HARE] = {5.6f, 20, 46, .52f, 13, 69, HARE_BREATH, 17, TALL | ROOTED},
    [TOLL_RAM] = {3.4f, 18, 44, .74f, 15, SLATE_WIND, 98, 22, ROOTED | TALL},
    [TOLL_BELL] = {2.1f, 16, 44, .49f, 12, 102, 96, 10, TALL},
    [WATTLE] = {2.86f, 16, 34, .69f, 2.86f, 60, 76, 16, TALL},
    [SOWER] = {3.14f, 16, 34, .48f, 15, 73, 60, 12, TALL},
    [BILLHOOK] = {5.24f, 16, 34, .46f, 2.51f, 43, 67, 13, 0},
    [SHUSH] = {1.8f, 11, 15, 1.2f, 3.5f, 64, 92, 12, MASSIVE},
    [OLD_CORD] = {.1f, 1, 1, .5f, 1, 40, 40, 0, 0},
};

bool throwsBlots(int kind) { // Three at a time, with gaps to stand in. The lines on the ground and the words come from here too
    return kind == BIG_DIM || kind == LOOKING || kind == EMPTY_ARMOR || kind == BAD_WINTER_FOE || kind == MA_SNAFFLE || kind == PLUG || kind == SPOUT || kind == DRAUGHT || kind == HEADWIND || kind == CHANDELIER || kind == DUST_BUNNY || kind == SHUSH;
}
void populate(Game *g) {
    for (int i = 0; i < ASH_WOLVES; i++) {
        const Encounter *e = encounters + i;
        bool lost = (i >= BOLT && i <= ROOK) || (g->p.flags & e->flag) || (e->bit & g->p.cleared);
        g->enemy[i] =
            (Enemy){.x = e->x, .z = e->z, .hp = lost ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
    resetVesper(g);
    callPack(g);
    wakeCrypt(g);
    wakeBriar(g);
    wakeWild(g);
    wakeCourt(g);
    wakeCellar(g);
    wakeWorkings(g);
    wakeUnlit(g);
    wakeLooking(g);
    wakeArmory(g);
    wakeWinter(g);
    wakeGully(g);
    wakeHollow(g);
    wakeSea(g);
    wakeHall(g);
    wakeBall(g);
    wakeDust(g);
    wakeHush(g);
    wakeWatch(g);
    wakePatrol(g);
    windHares(g);
}
bool hostile(const Game *g, int n) {
    return (unsigned)n < ENCOUNTERS && g->enemy[n].hp > 0 && !g->enemy[n].under && encounters[n].area == g->p.area &&
           (n != BRASS_KEEPER || g->p.puzzle == 3) && (n != VESPER || seekingDawn(&g->p)) &&
           !(g->skyful.hiding && hushFoe(n)); // They don't spoil a game
}

void enemyStep(Game *g, int n, Point goal, float pace, float stop) {
    Enemy *e = &g->enemy[n];
    const Species *s = &species[encounters[n].kind];
    Point start = {e->x, e->z}, toward = goal;
    if (dist(goal.x - e->x, goal.z - e->z) <= stop)
        return;
    bool blocked = !walkableLine(g->p.area, start, goal, s->radius);
    if (e->replan && blocked) {
        --e->replan;
        toward = e->path;
    } else if (blocked) {
        if (g->fight.searches)
            return;
        ++g->fight.searches;
        nextStep(g->p.area, start, goal, s->radius, &e->path);
        e->replan = 17;
        toward = e->path;
    }
    float x = toward.x - start.x, z = toward.z - start.z, d = dist(x, z);
    if (d < .078f) {
        e->replan = 0;
        return;
    }
    float step = fminf(pace * DT, d);
    Point next = {e->x + step * x / d, e->z + step * z / d};
    if (dist(g->p.x - next.x, g->p.z - next.z) < s->radius + .306f)
        return;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int j = *local.at;
        if (j == n || !hostile(g, j))
            continue;
        if (dist(g->enemy[j].x - next.x, g->enemy[j].z - next.z) <
            s->radius + species[encounters[j].kind].radius)
            return;
    }
    slide(g->p.area, &e->x, &e->z, step * x / d, step * z / d, s->radius);
    float delta = dist(start.x - e->x, start.z - e->z);
    e->speed = delta / DT;
    if (encounters[n].kind == HOUND)
        e->walk = nextStride(e->walk, delta, legScale(HOUND_STEP),
                             animalEffort(HOUND_STEP, fminf(1, e->speed / s->speed)));
    else
        e->walk = fmodf(e->walk + delta * 3.4f, 2 * PI);
    float turn = remainderf(atan2f(x, z) - e->yaw, 2 * PI);
    e->yaw = remainderf(e->yaw + clamp(turn, -.18f, .18f), 2 * PI);
}

enum {
    END_GUST, END_CHARGE, END_RING, END_PAIR, END_LID, END_THORNS, END_RUBBLE, END_INK, END_SHOT, END_BLOW
};
static int releaseKind(int kind, const Enemy *e) {
    if (windGust(kind, e))
        return END_GUST;
    if (is(kind, CHARGER) || (is(kind, RAMMER) && e->move == CLOCK_RUSH && !e->pulse))
        return END_CHARGE;
    if (e->pulse)
        return END_RING;
    if (kind == WISP)
        return END_PAIR;
    if (kind == BIG_COPPER && e->move == LID_TOSS)
        return END_LID;
    if (kind == BRIAR_KING && e->move == KING_TOSS)
        return END_THORNS;
    if (kind == COLOSSUS && e->move == RUBBLE)
        return END_RUBBLE;
    if (throwsBlots(kind) && e->move == BLOTS)
        return END_INK;
    if (kind == LANTERN_MOTH || kind == SNUFFER || kind == MOTHLIGHT || kind == FLURRY || kind == SLINGER)
        return END_SHOT;
    return END_BLOW;
}

// The painted lanes and the actual volley share the same count,
// direction and reach. A returning lid uses its own swept strip.
ShotPlan shotPlan(int n, const Enemy *e, int mode) {
    int kind = encounters[n].kind;
    const Species *s = species + kind;
    ShotPlan a = {.damage = s->damage};
    if (n >= BOLT && n <= ROOK) {
        if (e->move == CLOCK_VOLLEY) {
            int fan = n == ROOK ? 1 : 0;
            for (int j = -fan; j <= fan; ++j)
                a.angle[a.count++] = e->aim + j * FAN_ANGLE;
            a.reach = 22;
            a.damage = 1;
        }
        return a;
    }
    switch (releaseKind(kind, e)) {
    case END_SHOT:
        a.angle[a.count++] = e->aim;
        a.reach = s->reach + 1.5f;
        break;
    case END_PAIR:
    case END_RUBBLE: {
        bool sparks = kind == WISP;
        for (int k = mode ? -1 : 0; k <= (mode ? 1 : 0); k += 2)
            a.angle[a.count++] = e->aim + (sparks ? .15f : .2f) * k;
        a.reach = sparks ? s->reach + 2 : 14;
        if (!sparks)
            a.damage = s->damage * 2 / 3;
        break;
    }
    case END_THORNS:
    case END_INK:
        for (int k = mode ? -1 : 0; k <= 1; ++k)
            a.angle[a.count++] = e->aim + (mode ? .3f * k : .5f * k - .25f);
        a.reach = kind == BRIAR_KING ? 16 : 14;
        a.damage = s->damage * 2 / 3;
        break;
    }
    return a;
}

void firePlan(Game *g, int n) {
    const Enemy *e = &g->enemy[n];
    ShotPlan a = shotPlan(n, e, g->opt.mode);
    for (int i = 0; i < a.count; ++i)
        fire(g, n, 0, e->x, e->z, a.angle[i], a.reach, a.damage);
}

// The shelter spends its last tick before the hit test. Do not count
// on it if a chilled swing will outlast the roots.
bool rootsInTime(const Game *g, int n) {
    if (g->shield || g->p.area == UNLIT_ROOMS || !keepRoots(g) || !fieldContact(g, n))
        return false;
    const Enemy *e = g->enemy + n;
    int ticks = releaseDelay(e);
    return ticks && releaseKind(encounters[n].kind, e) == END_BLOW &&
           g->magic.roots > ticks && g->magic.shelter > ticks;
}

// On ice the shared clock runs on alternate ticks, starting with
// a pause for an even chill count. Movement spends the first dodge
// tick before contact. The last chance is the last *active* tick.
int glassCue(const Game *g, int n) {
    if (n < 0 || !(g->fight.iceReady & foe(n)) || g->p.area == UNLIT_ROOMS ||
        hareFoe(n) || watchFoe(n) || slateFoe(n) || !fieldContact(g, n))
        return NO_ICE_STEP;
    const Enemy *e = &g->enemy[n];
    int kind = encounters[n].kind;
    if (!e->wind || e->stun || e->drive || !e->chill || releaseKind(kind, e) != END_BLOW ||
        g->dodge || g->attack || g->y || g->energy < rollStamina(g) || !styleReady(&g->p, GLASS_WALKER))
        return NO_ICE_STEP;
    int ticks = releaseDelay(e);
    if (e->chill <= ticks || g->invul > ticks ||
        dist(e->x - g->p.x, e->z - g->p.z) >= species[kind].reach ||
        !clear(g->p.area, g->p.x, g->p.z, e->x, e->z))
        return NO_ICE_STEP;
    return ticks < EVADE_TICKS + ICE_LEAD ? ROLL_ON_ICE : WAIT_FOR_ICE;
}
// Only for the slowed blow the label is about, and only while nothing else
// would land first. Everybody else's roll leaves at once.
bool iceHolds(const Game *g) {
    if (!g->fight.iceReady || !styleReady(&g->p, GLASS_WALKER))
        return false;
    int first = 0;
    bool slowed = false;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        const Enemy *e = g->enemy + *local.at;
        if (!hostile(g, *local.at))
            continue;
        if (e->drive)
            return false;
        int ticks = releaseDelay(e);
        if (ticks && (!first || ticks < first)) {
            first = ticks;
            slowed = glassCue(g, *local.at) == ROLL_ON_ICE;
        }
    }
    return slowed && first >= EVADE_TICKS;
}

static void release(Game *g, int n, bool line, float distance) {
    Enemy *e = &g->enemy[n];
    int kind = encounters[n].kind;
    const Species *s = &species[kind];
    int end = releaseKind(kind, e);
    e->state = RECOVER;
    ++e->attacks;
    if (kind == HOUND)
        e->pounce = HOUND_LANDING;
    e->wait = e->pulse ? 83 : s->rest;
    g->sound = ROAR;
    if (end == END_GUST) {
        e->drive = GUST;
        e->hitWave = e->wait = 0;
        g->sound = WHIRL;
        return;
    }
    if (end == END_CHARGE) {
        e->drive = CHARGE;
        e->hitWave = 0;
        e->wait = 0;
        g->sound = WHIRL;
        return;
    }
    if (end == END_RING) {
        e->wave = PULSE_STEPS;
        e->hitWave = 0;
        impact(g, e->x, e->z, .1f, 0xffbc56, 2);
    } else if (end == END_LID) {
        throwLid(g, n);
    } else if (end != END_BLOW) {
        firePlan(g, n);
    } else {
        float x = g->p.x - e->x, z = g->p.z - e->z;
        float dot = x * sinf(e->aim) + z * cosf(e->aim);
        float height = is(kind, TALL) ? 2.21f : kind == COBBLE ? .94f : 1.33f;
        if (g->y <= height && line && distance < s->reach &&
            (distance < BLOW_NEAR || dot > distance * BLOW_MIN_COS))
            hurt(g, n, false);
        impact(g, e->x + 1.04f * sinf(e->aim), e->z + 1.04f * cosf(e->aim), .19, 0xff886a, 1);
    }
}

// Preserve facing and avoid running pathfinding during the recoil.
// Ten decreasing steps sum to the authored shove, or stop at first contact.
static void recoil(Game *g, int n) {
    Enemy *e = g->enemy + n;
    int left = e->stagger - 1;
    float portion = (2 * e->stagger - 1) * .01f;
    float r = species[encounters[n].kind].radius;
    Point next = {e->x + portion * e->shove.x, e->z + portion * e->shove.z};
    e->stagger = 0;
    // A shove is movement too. In particular a strike from behind
    // must not leave an iron shepherd in the flock's refuge.
    if (hareFoe(n) && next.z < HARE_LINE + r)
        return;
    if (slateFoe(n) && next.z < SLATE_LINE + r)
        return;
    if (watchFoe(n) && next.z < DROVE_LINE + r)
        return;
    if (!walkableLine(g->p.area, (Point){e->x, e->z}, next, r) ||
        occupied(g,g->p.area, next.x, next.z, r) || dist(g->p.x - next.x, g->p.z - next.z) < r + .32f)
        return;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int j = *local.at;
        if (j != n && hostile(g, j) &&
            dist(next.x - g->enemy[j].x, next.z - g->enemy[j].z) <
                r + species[encounters[j].kind].radius)
            return;
    }
    e->x = next.x;
    e->z = next.z;
    e->stagger = left;
}
float ringReach(int kind) {
    return kind == GLOAMCAP ? 3.5f : kind == BIG_CAP ? 5 : 6.5f;
}
static bool shoots(int n) {
    int kind = encounters[n].kind;
    return kind == LANTERN_MOTH || kind == WISP;
}
// One blade at a time, and one shot beside it. Two warnings never begin
// together. Story mode shows a single warning. A captain waits for nobody.
bool waitsTurn(const Game *g, int n) {
    int kind = encounters[n].kind, busy = 0;
    if (is(kind, LEADER))
        return false;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int k = *local.at;
        const Enemy *e = g->enemy + k;
        if (k == n || !hostile(g, k))
            continue;
        if (!e->wind) {
            // Whoever has had fewer goes and is ready steps in first.
            if (shoots(k) == shoots(n) && e->attacks < g->enemy[n].attacks && !e->wait &&
                !e->stun && e->memory > 0 &&
                dist(e->x - g->p.x, e->z - g->p.z) < species[encounters[k].kind].reach + 1.4f &&
                clear(g->p.area, e->x, e->z, g->p.x, g->p.z))
                return true;
            continue;
        }
        if (!g->opt.mode || shoots(k) == shoots(n) || e->windLength - e->wind < TURN_GAP)
            return true;
        busy++;
    }
    return busy > 1;
}
void advanceEnemy(Game *g, int n) {
    if (n == VESPER) {
        advanceVesper(g);
        return;
    }
    if (encounters[n].kind == OLD_CORD) { // Tied at both ends.
        Enemy *cord = g->enemy + n;
        cord->stagger = 0;
        cord->flash -= cord->flash > 0;
        cord->chill -= cord->chill > 0;
        return;
    }
    if (hareFoe(n))
        return; // haresTick moves the pair together
    if (g->enemy[n].stagger)
        recoil(g, n);
    if (slateFoe(n)) {
        advancePatrol(g, n);
        return;
    }
    if (watchFoe(n)) {
        advanceWatch(g, n);
        return;
    }
    if (n >= BOLT && n <= ROOK) {
        paradeEnemy(g, n);
        return;
    }
    if (n == CAPTAIN) {
        coaching(g);
        return;
    }
    Enemy *e = &g->enemy[n];
    const Encounter *spawn = encounters + n;
    const Species *s = species + spawn->kind;
    Save *p = &g->p;
    bool captain = spawn->kind == DROWNED_CAPTAIN, old = spawn->kind == OLD_HEDGE,
         king = spawn->kind == BRIAR_KING,
         copper = spawn->kind == BIG_COPPER,
         colossus = spawn->kind == COLOSSUS,
         dim = spawn->kind == BIG_DIM, mirror = spawn->kind == LOOKING, empty = spawn->kind == EMPTY_ARMOR, cold = spawn->kind == BAD_WINTER_FOE, ma = spawn->kind == MA_SNAFFLE, hollow = hollowFoe(n), plug = spawn->kind == PLUG, headwind = spawn->kind == HEADWIND, chandelier = spawn->kind == CHANDELIER, bunny = spawn->kind == DUST_BUNNY, shush = spawn->kind == SHUSH,
         keeper = spawn->kind == WARDEN || captain || old || king || copper || colossus || dim || mirror || empty || cold || ma || hollow || plug || headwind || chandelier || bunny || shush;
    float dx = p->x - e->x, dz = p->z - e->z, d = dist(dx, dz);
    float pace = e->speed;
    e->speed = 0;
    if (e->pounce)
        --e->pounce;
    if (e->flash)
        --e->flash;
    if (d > 31 && e->state == PATROL) {
        e->memory=0;
        return;
    }
    float away = dist(p->x - spawn->x, p->z - spawn->z);
    // Behind the brass line a visitor is out of sight and out of reach.
    bool overhead = (p->area==FIELD && g->y>=5) || (lairFoe(n) && !inDanger(p));
    bool line = !overhead && d <= s->alert + 4 && clear(p->area, e->x, e->z, p->x, p->z);
    if (e->wave) {
        float r = pulseRadius(spawn->kind, PULSE_STEPS + 1 - e->wave);
        if (!e->hitWave && fabsf(d - r) <= PULSE_EDGE && line) {
            hurt(g, n, true);
            e->hitWave = 1;
        }
        // Lampwick hiccups, and there's always a second one.
        if (!--e->wave && e->toy < echoesOf(g, n)) {
            e->toy++;
            e->wave = PULSE_STEPS;
            e->hitWave = 0;
            impact(g, e->x, e->z, .1f, 0xffbc56, 2);
        }
    }
    if (e->steady)
        --e->steady;
    if (e->stun) {
        --e->stun;
        return;
    }
    // Frost lets every second tick go by. Warnings take twice as long too.
    if (e->chill && --e->chill & 1) {
        e->speed = pace;
        return;
    }
    if (e->drive && (briarFoe(n) || wildFoe(n) || courtFoe(n) || workFoe(n) || lookFoe(n) || gullyFoe(n) || hollow)) {
        if (spawn->kind == HUFFER || spawn->kind == DRAUGHT)
            huff(g, n);
        else
            briarCharge(g, n);
        return;
    }
    if (e->wind) {
        if (e->wind > s->windup - 14 && !e->pulse)
            e->aim = e->yaw = atan2f(dx, dz);
        if (!--e->wind)
            release(g, n, line, d);
        return;
    }
    if (e->wait) {
        // A gloamcap goes under as soon as it has had its breath.
        if (!--e->wait && (spawn->kind == GLOAMCAP || spawn->kind == BIG_CAP) && e->memory > 0 && !overhead)
            gloamDuck(g, n);
        return;
    }
    if (e->memory > 0)
        --e->memory;
    float alert = (!keeper && p->softStep && g->shield && !g->y) ? s->alert * .45f : s->alert;
    if (!keeper && wardenNight(p))
        alert *= .72f;
    if (line && (d < alert || e->memory) && away < s->leash) {
        bool fresh = e->state == PATROL;
        e->memory = 168;
        e->last = (Point){p->x, p->z};
        e->yaw = atan2f(dx, dz);
        if (!keeper && fresh && d > s->reach * .9f) {
            e->state = NOTICE;
            e->wait = 18;
            e->replan = 0;
            return;
        }
    }
    if (!e->memory || away > s->leash || overhead) {
        e->memory=0;
        float home = dist(e->x - spawn->x, e->z - spawn->z);
        if (home > 2.35f || e->state == WITHDRAW) {
            e->state = home < .52f ? PATROL : WITHDRAW;
            e->memory = 0;
            enemyStep(g, n, (Point){spawn->x, spawn->z}, s->speed, .351f);
        } else {
            e->state = PATROL;
            if (d < 22 && !keeper) {
                float a = g->tick * .0097f + 2.12f * n;
                Point wander = {spawn->x + 1.59f * sinf(a), spawn->z + .891f * cosf(a)};
                if (!solid(p->area, wander.x, wander.z, s->radius))
                    enemyStep(g, n, wander, 1.13f, .31f);
            }
        }
        return;
    }
    g->fight.conflict = 175;
    if (old)
        hedgeMood(g, n, d);
    else if (king)
        kingMood(g, n, d);
    else if (copper)
        copperMood(g, n, d);
    else if (colossus)
        colossusMood(g, n, d);
    else if (dim)
        dimMood(g, n, d);
    else if (spawn->kind == LOOKING)
        lookingMood(g, n, d);
    else if (empty)
        emptyMood(g, n, d);
    else if (cold)
        winterMood(g, n, d);
    else if (ma)
        washdayMood(g, n, d);
    else if (hollow)
        nuisanceMood(g, n, d);
    else if (plug)
        plugMood(g, n, d);
    else if (headwind)
        windMood(g, n, d);
    else if (chandelier)
        chandelierMood(g, n, d);
    else if (bunny)
        bunnyMood(g, n, d);
    else if (shush)
        shushMood(g, n, d);
    else
        e->pulse = captain                  ? e->move && e->attacks % 2
                   : spawn->kind == GLOAMCAP || spawn->kind == BIG_CAP ? 1
                                             : keeper && e->hp <= spawn->hp * .56f;
    if (is(spawn->kind, CHARGER))
        e->move = CLOCK_RUSH;
    bool wait = waitsTurn(g, n);
    if (line && !wait && d < (spawn->kind == GLOAMCAP || spawn->kind == BIG_CAP ? s->reach - .3f
                          : e->pulse             ? 6.03f
                          : old && e->move       ? 9.5f
                          : king && e->move      ? 15
                          : copper && e->move    ? 9.5f
                          : colossus && e->move  ? 12
                          : (dim || mirror || empty || cold || ma || hollow) && e->move ? 12
                                                 : s->reach - .38f)) {
        e->state = WARNING;
        e->aim = e->yaw = atan2f(dx, dz);
        e->wind = e->pulse && spawn->kind != GLOAMCAP && spawn->kind != BIG_CAP ? 72 : s->windup;
        if (spawn->kind == RATTLER || spawn->kind == BIG_CAP || spawn->kind == HARP)
            e->toy = 0;
        if (spawn->kind == STRAW)
            e->wind += strawFriends(g, n) ? -6 : 14;
        if (g->opt.mode == 0)
            e->wind += 12;
        e->windLength = e->wind;
        g->sound = ROAR;
        return;
    }
    e->state = CHASE;
    if (spawn->kind == GLOAMCAP || spawn->kind == BIG_CAP) {
        // It never walks. It simply turns up somewhere else.
        if (!wait && !gloamDuck(g, n))
            e->wait = 20;
        return;
    }
    if (spawn->kind == HARP) // It's a harp. It stays where it was put.
        return;
    if (king && kingTied(g, n)) {
        e->yaw = atan2f(dx, dz);
        return;
    }
    if (spawn->kind == STRAW && line) {
        strawStep(g, n);
        return;
    }
    if ((spawn->kind == WISP || spawn->kind == SNUFFER) && line) {
        // Never straight at anyone. It circles, and changes its mind.
        float side = (e->attacks + n) % 2 ? .72f : -.72f, a = atan2f(-dx, -dz) + side;
        float ring = 5 + 1.1f * sinf(g->tick * .021f + 2 * n);
        Point to = {p->x + ring * sinf(a), p->z + ring * cosf(a)};
        if (!solid(p->area, to.x, to.z, s->radius)) {
            enemyStep(g, n, to, s->speed, .3f);
            e->yaw = atan2f(dx, dz);
            return;
        }
    }
    // Everybody else keeps a polite step back and moves around the side.
    // A sentinel holds still behind its shield instead.
    if (wait && line && spawn->kind != SENTINEL && !is(spawn->kind, CHARGER) && d < s->reach + 1.3f) {
        float a = atan2f(-dx, -dz) + (n % 2 ? .46f : -.46f), ring = s->reach + .7f;
        Point to = {p->x + ring * sinf(a), p->z + ring * cosf(a)};
        if (!solid(p->area, to.x, to.z, s->radius))
            enemyStep(g, n, to, s->speed * .62f, .3f);
        e->yaw = atan2f(dx, dz);
        return;
    }
    enemyStep(g, n, e->last, s->speed, .7f);
}
