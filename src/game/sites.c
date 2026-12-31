#include "sight.h"
#include "standing.h"
#include "compass.h"
#include "room.h"
#include <assert.h>
const Place places[AREAS] = {[FIELD] = {"Hearthvale", HEARTH_RADIUS, HEARTH_RADIUS, false},
                             [VAULT] = {"Cradle Hall", 8, 14, true},
                             [INN] = {"Copper Kettle", 5, 5, false},
                             [HOME] = {"Hillside cottage", 5, 5, false},
                             [HUSH] = {"The Hush Below", 11, 15, true},
                             [RILL] = {"Singing Rill", 10, 15, true},
                             [ARCHIVE] = {"Lantern Archive", 11, 14, true},
                             [WINDMERE] = {"Windmere", 59, 59, false},
                             [BELLWATER] = {"Bellwater Falls", 59, 59, false},
                             [LEDGER] = {"The Counting House", 15, 15, true},
                             [SPINE] = {"The White Spine", 59, 59, false},
                             [TRAINING] = {"The High Watch", 11, 11, false},
                             [KITE_SEA] = {"The Kite Sea", 97, 97, false},
                             [BLACKROOT] = {"Blackroot", 59, 59, false},
                             [PUMP_HALL] = {"Pump Gallery", 12, 14, true},
                             [RAIN_STAIR] = {"Rain Stair", 10, 14, true},
                             [PAPER_LOCK] = {"Paper Lock", 11, 14, true},
                             [FLOODGATE] = {"The Branch House", 12, 14, true},
                             [SCHOOLROOM] = {"Willowwood School", 6, 7, false},
                             [GREAT_HALL] = {"Hall of the Last Watch", 8.5f, 12.5f, true},
                             [SCRIPTORIUM] = {"The Writing House", 7.2f, 4.8f, true},
                             [SHIELD_FORGE] = {"The Shield Forge", 6, 5, true},
                             [WATCH_MESS] = {"The Twelve Beds", 6.7f, 4.5f, true},
                             [ORRERY] = {"The Hanging Sky", 14.75f, 16.45f, true},
                             [TIDE_GLASS] = {"The Cistern of Stars", 13.6f, 14.8f, true},
                             [EMBER_RISE] = {"The Lamplighter's Run", 13.6f, 16.45f, true},
                             [POST_LOFT] = {"Dead Letter Loft", 11, 13.5f, true},
                             [MERIDIAN] = {"The Noon Cage", 15, 18, true},
                             [HOURWELL] = {"The Well of Hours", 12.5f, 14.75f, true},
                             [UNDERFAIR] = {"The Underfair", 14, 17, true},
                             [NIGHT_ROOM] = {"The Night Printer", 11.5f, 13.5f, true},
                             [BELLBOUGH] = {"Bellbough", 59, 59, false},
                             [OWLHOLD] = {"Owlhold", 10, 13, true},
                             [MARCH] = {"The Drowned March", 59, 59, false},
                             [CHOIR] = {"The Drowned Choir", 14, 17, true},
                             [CRYPT] = {"The Low Crypt", 16, 22, true},
                             [BRIAR] = {"Briar Edge", 18, 24, false},
                             [THORNWILD] = {"The Thornwild", 26, 28, false},
                             [THORN_COURT] = {"The Thorn Court", 15, 18, false},
                             [ROADHOUSE] = {"Your inn", 11, 9, false},
                             [INN_CELLAR] = {"The cellar", 9, 13, false},
                             [EMBERFALL] = {"Emberfall", 17, 18, true},
                             [LISTENING_MINE] = {"The Listening Mine", 13, 18, true},
                             [OLD_WORKINGS] = {"The Old Workings", 17, 22, true},
                             [UNDERDEEP] = {"Hushwater", 18, 18, true},
                             [PILLOW] = {"The Pillow", 13, 16, true},
                             [UNLIT_ROOMS] = {"The Unlit Rooms", 17, 22, true},
                             [GLASS_COAST] = {"The Glass Coast", 22, 24, false},
                             [TIDE_CAVES] = {"The Tide Caves", 12, 16, true},
                             [OBSERVATORY] = {"The Broken Observatory", 10, 11, true},
                             [LOOKING_ROOMS] = {"The Looking Rooms", 15, 20, true},
                             [KINGS_REST] = {"King's Rest", 21, 24, false},
                             [LONG_HALL] = {"The Long Hall", 12, 18, true},
                             [SUN_LOFT] = {"The Sun Loft", 10, 10, true},
                             [ARMORY] = {"The Armory", 15, 19, true},
                             [ROUND_ROOM] = {"The Round Room", 10, 11, true},
                             [SUN_STORE] = {"The Sunlight Store", 13, 13, true},
                             [BAD_WINTER] = {"The Bad Winter", 15, 19, true},
                             [SWEET_SHOP] = {"The Sugar Mouse", 6, 5, true},
                             [TALLA_KITCHEN] = {"Talla's Kitchen", 6, 5, true},
                             [TOR_ROOM] = {"Tor's Room", 6, 5, true},
                             [CAT_HOTEL] = {"The Sleepy Paw", 7, 5, true},
                             [LOST_PROPERTY] = {"Lost Property", 7, 5, true},
                             [CLOCK_ROOM] = {"The Clock House", 6, 5, true},
                             [COTTAGE_LOFT] = {"The loft", 5, 5, true},
                             [SUNROOM] = {"The sunroom", 5, 5, true},
                             [NET_LOFT] = {"The Tangle", 6, 5, true},
                             [CHOWDER_HOUSE] = {"The Second Bowl", 6, 5, true},
                             [CRAB_HOMES] = {"The Right Shell", 6, 5, true},
                             [TIDE_ROOM] = {"The Dry Room", 6, 5, true},
                             [TOP_BAKERY] = {"The Upside-Down Bakery", 6, 5, true},
                             [ECHO_ROOM] = {"The Echo Office", 6, 5, true},
                             [ROPE_ROOM] = {"Twill's Ropes", 6, 5, true},
                             [TOAST_ROOM] = {"The Toast Works", 6, 5, true},
                             [HAT_ROOM] = {"Hats for Chimneys", 6, 5, true},
                             [BUBBLE_ROOM] = {"The Bubble House", 6, 5, true},
                             [QUIET_ROOM] = {"The Midnight Kitchen", 6, 5, true},
                             [NEWT_ROOM] = {"The Newt Nursery", 6, 5, true},
                             [BOOK_ROOM] = {"The Whispering Library", 6, 5, true},
                             [PAINT_ROOM] = {"Dab's Studio", 6, 5, true},
                             [TOY_ROOM] = {"The Toy Mender", 6, 5, true},
                             [COCOA_ROOM] = {"The Chocolate Tap", 6, 5, true},
                             [TOLL_CUT] = {"The Slate Cut", 16, 21, false},
                             [HARES_TURN] = {"Hares' Turn", 18, 17, false},
                             [TOOTH_GAP] = {"The Tooth Gate", 14, 18, false},
                             [GULLY] = {"Snaffle Gully", 20, 24, false},
                             [CROOKED_FIELD] = {"The Crooked Field", HOLLOW_WIDE, HOLLOW_DEEP, false},
                             [DRIPPING_POOL] = {"The Dripping Pool", HOLLOW_WIDE, HOLLOW_DEEP, false},
                             [DRAUGHTY_CORRIE] = {"The Draughty Corrie", HOLLOW_WIDE, HOLLOW_DEEP, false},
                             [HUMMING_HOLLOW] = {"The Humming Hollow", HOLLOW_WIDE, HOLLOW_DEEP, false},
                             [MILL_ROOM] = {"The white windmill", 6, 5, true},
                             [DRUM_ROOM] = {"Bellwater mill", 6, 5, true},
                             [CRUMB_ROOM] = {"Crumb Bakery", 6, 5, true},
                             [LUTE_ROOM] = {"The Lute Maker", 6, 5, true},
                             [COAT_ROOM] = {"Raincoat Row", 6, 5, true},
                             [BINDING_ROOM] = {"The Bookbinder", 6, 5, true},
                             [BUCKET_ROOM] = {"The Three Buckets", 6, 5, true},
                             [KNOCK_ROOM] = {"The Knock-Knock House", 6, 5, true},
                             [OSIER_TOWN] = {"Osier", 24, 25, false},
                             [TIN_ROOM] = {"The Tin House", 6, 5, true},
                             [BOAT_ROOM] = {"The Boat House", 6, 5, true},
                             [GLASS_ROOM] = {"The Glass House", 6, 5, true},
                             [SNOW_FAIR] = {"The Midwinter Fair", 21, 22, false},
                             [SHED_ROOM] = {"The Making Shed", 6, 5, true},
                             [HALFWAY] = {"Halfway Rock", HALF_WIDE, HALF_WIDE, true},
                             [TEAPOT_ROOM] = {"The Flying Teapot", 6, 5, true},
                             [DRIP_END] = {"Drip End", 18, 18, true},
                             [HIGH_TIDE] = {"High Tide", REEF_WIDE, REEF_DEEP, true},
                             [DAWDLE] = {"Dawdle", 18, 18, true},
                             [LONG_HALLWAY] = {"The Long Hallway", HALL_WIDE, HALL_DEEP, true},
                             [TOPSY] = {"Topsy", 18, 18, true},
                             [TOPSIDE] = {"Topsy, the Other Way Up", TOPSIDE_WIDE, TOPSIDE_DEEP, true},
                             [UM] = {"Um", 18, 18, true},
                             [BACK_CUPBOARD] = {"The Back of the Cupboard", CUP_WIDE, CUP_DEEP, true},
                             [SORTING_ROOM] = {"The Sorting Office", OFFICE_WIDE, OFFICE_DEEP, true},
                             [OLD_ROAD] = {"The Old Post Road", ROAD_WIDE, ROAD_DEEP, false},
                             [NURSERY] = {"The willow nursery", 13, 16, true},
                             [SHIP_DECK] = {"The Long Table", 6, 14, true},
                             [WINTER_COURT] = {"The Inverted Court", 14, 16, true},
                             [PLUMB_CELLAR] = {"The plumb vault", 7, 9, true},
                             [LOWER_GEAR] = {"The lower regulator", 10, 13, true},
                             [UPPER_GEAR] = {"The upper regulator", 10, 13, true},
                             [WINTER_TABLE] = {"The House of Winter", 14, 16, true},
                             [RELAY_ROOM] = {"The relay room", 10, 13, true},
                             [HIGH_WALK] = {"The high walk", 9, 14, true},
                             [FIRST_FURNACE] = {"The First Furnace", 11, 16, true},
                             [SUNK_STORE] = {"The sunken store", 9, 11, true},
                             [CROCUS_RUN] = {"Under the crocuses", 10, 12, true},
                             [KILN_YARD] = {"Kiln Yard", 11, 13, false},
                             [GLASS_ABBEY] = {"The Glass Abbey", 10, 12, true},
                             [CHOIR_LOFT] = {"The prism walk", 9, 10, true},
                             [SOUNDING_WELL] = {"The sounding well", 9, 11, true},
                             [ASHBANK] = {"Ashbank", 11.5f, 14, false},
                             [GREY_MILE] = {"The Grey Mile", 11, 21, false},
                             [BELLOWS_HALL] = {"Bellows Under the Wood", 10, 12, true},
                             [BIRCH_LOFT] = {"The upper walk", 10, 12, true},
                             [REED_VAULT] = {"The tuning room", 7, 9, true},
                             [CINDER_CUT] = {"The Cinder Cut", 12, 14, false},
                             [PEAR_YARD] = {"Marn's pear yard", 10, 11, false},
                             [FARSTEP] = {"Farstep", STEP_EAST, STEP_NORTH, false},
                             [TRESTLE] = {"Trestle", PILE_X, PILE_Z, false},
                             [SUNDRIFT] = {"Sundrift", DUNE_W, DUNE_D, false},
                             [UNDERGLASS] = {"Under Glass", WELL_W, WELL_D, true},
                             [TALLRAIN] = {"Tallrain", RAIN_WIDTH, RAIN_DEPTH, false},
                             [GALLEY] = {"The galley", 5, 10, true},
                             [DROWNED_STAGE] = {"The drowned stage", 11, 12, true},
                             [WEIGH_HOUSE] = {"The Weigh House", 9, 9, true},
                             [DRILL_YARD] = {"The West Yard", 9, 9, true},
                             [WEST_ROOM] = {"The West Window", 7, 7, true},
                             [DRAGON_HOUSE] = {"The Dragon House", ROOST_WIDTH, ROOST_DEPTH, true},
                             [REED_LOFT] = {"The Reed Loft", 9, 8, true},
                             [AIRING] = {"The Airing Cupboard", 6, 5, true},
                             [WARM_ROCK] = {"Warm Rock", WARM_WIDE, WARM_DEEP, false},
                             [HOP_HILL] = {"Hop Hill", HILL_WIDE, HILL_DEEP, false},
                             [DARK_BIT] = {"The Dark Bit", DARK_WIDE, DARK_DEEP, true},
                             [TREASURE_HALL] = {"The Treasure Cellar", 13, 12, true},
                             [BIG_ROOM] = {"The big room", BIG_WIDE, BIG_DEEP, true},
                             [BACK_YARD] = {"The back yard", YARD_WIDE, YARD_DEEP, false},
                             [STARLESS] = {"The Starless Isles", ISLE_WIDE, ISLE_DEEP, true},
                             [SNUG] = {"The Snug", SNUG_WIDE, SNUG_DEEP, true}};
const Site sites[SITES] = {
    [LARCH_GATE] = {BLACKROOT, 47, 29, 0xffbc74, "East to Bellbough", ""},
    [BOUGH_GATE] = {BELLBOUGH, -47, 16, 0x85ecd9, "West to Blackroot", ""},
    [TANSY] = {BELLBOUGH, 3, 19, 0xffb663, "Tansy  /  Line mender", ""},
    [COPY_BELL] = {BELLBOUGH, -30, 31, 0xffbf76, "Turn the glass drum", ""},
    [REED_BELL] = {BELLBOUGH, 32, 25, 0x79e8eb, "Free the reed pipe", ""},
    [HIGH_RELAY] = {BELLBOUGH, 0, 68, 0xffc168, "Use the high exchange", ""},
    [JOSS] = {BELLBOUGH, -18, -9, 0x25637b, "Joss  /  Ferryman", ""},
    [EVENING_POT] = {BELLBOUGH, -4, 12, 0xff976c, "Try the evening pot", ""},
    [FERRY_SIGN] = {BELLBOUGH, -22, 61, 0xa3efff, "Read the ferry sign", ""},
    [MENDER_BENCH] = {BELLBOUGH, 5, 12, 0xffbb65, "Read the mending book", ""},
    [FIRST_SPLICE] = {BELLBOUGH, 26, -6, 0xffdd91, "Trace the first splice", ""},
    [SOUNDING_POST] = {BELLBOUGH, -3, 33, 0x80ecd5, "Sound the bridge", ""},
    [RAIN_GAUGE] = {BELLBOUGH, 24, 60, 0x95e9fc, "Measure the rain", ""},
    [HOLD_DOOR] = {BELLBOUGH, 48.3f, 15.5f, 0xffc55e, "Knock at Owlhold", ""},
    [HOLD_OUT] = {OWLHOLD, 0, -12.6f, 0xffc55e, "Out to Bellbough", ""},
    [BROCK] = {OWLHOLD, -3.5f, -.4f, 0x3f6b62, "Brock  /  Nightwarden", ""},
    [DOT] = {OWLHOLD, 4.1f, -4.4f, 0xd8623f, "Dot  /  Nightwarden", ""},
    [ROAD_TABLE] = {OWLHOLD, 0, -1.5f, 0xffd06a, "Set lamps on the map", ""},
    [WATCH_LOG] = {OWLHOLD, 5.6f, 4.5f, 0xffdf9a, "Read the old log", ""},
    [SLEDGE_GROOVE] = {OWLHOLD, -4.8f, 7.6f, 0x9fd3e6, "Feel the grooves", ""},
    [SOCK_PEGS] = {OWLHOLD, 9.3f, -3.55f, 0x7fb8ff, "Look at the little pegs", ""},
    [HOLD_STOVE] = {OWLHOLD, -8.3f, -1.5f, 0xff9a5c, "Have some soup", ""},
    [ROAD_LAMP] = {OWLHOLD, 0, 10.6f, 0xffd06a, "Look at the great lamp", ""},
    [MARCH_DOOR] = {OWLHOLD, 9.4f, 7.6f, 0x7fb8ff, "Open the east doors", ""},
    [SEDGE] = {MARCH, 23, 22.6f, 0x4aa8c9, "Sedge  /  Boat mender", ""},
    [POLLARD] = {MARCH, -9.4f, 20.4f, 0xd98b3f, "Pollard  /  Cook", ""},
    [ROW_ROPES] = {MARCH, -26.6f, 19.2f, 0xffc55e, "Haul the mooring ropes", ""},
    [MARKET_ROPES] = {MARCH, -.7f, 23.2f, 0xffc55e, "Haul the market ropes", ""},
    [STREET_ROPES] = {MARCH, 28.3f, 24.6f, 0xffc55e, "Haul the street ropes", ""},
    [SIGNAL_LAMP] = {MARCH, -.6f, 14, 0x7fcbff, "Answer the blue light", ""},
    [MARCH_BELL] = {MARCH, 25, 52.4f, 0x86e0c0, "Touch the bell", ""},
    [BELL_RUNNERS] = {MARCH, 20.4f, 55.6f, 0xd9a05c, "Look underneath", ""},
    [BELL_HEART] = {MARCH, 29.6f, 55.6f, 0xffe19a, "Look inside", ""},
    [CUP_HOOKS] = {MARCH, -16, 53.4f, 0x7fcbff, "Look at the cups", ""},
    [OLD_YOKES] = {MARCH, -8, -18.6f, 0xd9a05c, "Look at the yokes", ""},
    [RED_STEPS] = {MARCH, 28.6f, -11.2f, 0xe0604a, "Count the red steps", ""},
    [DOTS_LOG] = {OWLHOLD, 8.3f, -8, 0xffdf9a, "Read Dot's lamp log", ""},
    [CHOIR_STEPS] = {MARCH, 31.4f, -11.2f, 0x7fcbff, "Down to Joss's boat", ""},
    [CHOIR_OUT] = {CHOIR, 0, -16.4f, 0x7fcbff, "Back up the red steps", ""},
    [LOW_LOCK] = {CHOIR, -7.6f, -10.6f, 0xffc55e, "Work the low water doors", ""},
    [MIDDLE_LOCK] = {CHOIR, 7.6f, -2.8f, 0xffc55e, "Work the middle water doors", ""},
    [HIGH_LOCK] = {CHOIR, -7.6f, 5, 0xffc55e, "Work the high water doors", ""},
    [RIVER_WARDEN] = {CHOIR, 0, 13, 0x86e0c0, "The River Warden", ""},
    [CHANGE_ROPES_SITE] = {CHOIR, -8.6f, -4, 0xffd06a, "Ring the window ropes", ""},
    [WATER_WALL] = {CHOIR, 11.6f, 4, 0xffe19a, "Turn the lamp to the water", ""},
    [PALACE_PIPE] = {CHOIR, 9.6f, 12.6f, 0xd9a05c, "Listen at the brass pipe", ""},
    [BREATH_GRATE] = {CHOIR, -9.6f, 12.6f, 0x7fcbff, "Put your ear to the grating", ""},
    [OAR_RACK] = {CHOIR, 5.1f, 10.2f, 0xf0c070, "Borrow a padded oar", ""},
    [CRYPT_DOOR] = {CHOIR, -12.6f, 3.2f, 0xe96452, "Low door   /   Danger", ""},
    [CRYPT_OUT] = {CRYPT, 0, -21.2f, 0xffd66e, "Back up to the choir", ""},
    [OSIER_SHELF] = {CRYPT, -10.8f, -5.2f, 0xffdca0, "Look at the shelf", ""},
    [TIDE_BOOK] = {CRYPT, -9.4f, 19.9f, 0xffe3a3, "Read the tide book", ""},
    [SIDE_BOLT] = {CRYPT, -12.9f, -18.25f, 0xffc55e, "The side door", ""},
    [WEST_CHEST] = {CRYPT, -14.6f, 9.3f, 0xffc64a, "Open the chest", ""},
    [EAST_CHEST] = {CRYPT, 13.8f, -7.6f, 0xffc64a, "Open the chest", ""},
    [CLASP_STAND] = {CRYPT, 0, 19.8f, 0x8fe8ff, "Undertow's stand", ""},
    [FROST_TUB] = {BELLBOUGH, -12.3f, -8.7f, 0xa8ecff, "Joss's rain tub", ""},
    [ICE_STONES] = {MARCH, -43.4f, 14.9f, 0xa8ecff, "Rings on the water", ""},
    [COURT_CHEST] = {MARCH, -43.4f, 1.5f, 0xffc64a, "Look under the bench", ""},
    [POND_STONES] = {BRIAR, 4.6f, -18, 0xa8ecff, "Rings on the pond", ""},
    [ISLET_CHEST] = {BRIAR, 13.4f, -18, 0xffc64a, "Open the wax jar", ""},
    [BRIAR_GATE] = {BLACKROOT, -26.6f, 36.4f, 0xe96452, "Red sign   /   Danger", ""},
    [BRIAR_OUT] = {BRIAR, 0, -23, 0xffd66e, "Back to Blackroot", ""},
    [POST_BOOK] = {BRIAR, -5.2f, -20.1f, 0xffe3a3, "Read Brock's book", ""},
    [POST_KETTLE] = {BRIAR, -8.6f, -17.2f, 0xffb663, "Have some tea", ""},
    [HOLLOW_STUMP] = {BRIAR, -15.2f, 4.4f, 0xffc64a, "Look in the stump", ""},
    [LOST_CART] = {BRIAR, 14.8f, 4.4f, 0xffc64a, "Look in the old cart", ""},
    [HEDGE_BED] = {BRIAR, 0, 21.4f, 0xff9fc0, "Where Old Hedge sat down", ""},
    [WILD_GATE] = {BRIAR, 9.6f, 22.2f, 0xe96452, "Into the Thornwild   /   Danger", ""},
    [WILD_OUT] = {THORNWILD, 0, -27, 0xffd66e, "Back to Briar Edge", ""},
    [HUNT_BOOK] = {OWLHOLD, -4.3f, -10.7f, 0xe8a24a, "Open the hunt book", ""},
    [CAMP_KETTLE] = {THORNWILD, -7.8f, -23.8f, 0xffb663, "Have some tea", ""},
    [THISTLE] = {THORNWILD, 5.6f, -23.2f, 0xe8c04a, "Thistle  /  Nearly a warden", ""},
    [OLD_SLED] = {THORNWILD, 21.1f, 9.6f, 0xffc64a, "Look in the old sled", ""},
    [WILD_SIGN] = {THORNWILD, -6.4f, -8.4f, 0xffe3a3, "Look at the flat grass", ""},
    [WILD_SIGN + 1] = {THORNWILD, -12, -4, 0xffe3a3, "Look at the round hole", ""},
    [WILD_SIGN + 2] = {THORNWILD, -13, 1.6f, 0xffe3a3, "Look at the scratches", ""},
    [WILD_SIGN + 3] = {THORNWILD, 7, -7.2f, 0xffe3a3, "Look at the empty post", ""},
    [WILD_SIGN + 4] = {THORNWILD, 11, -2.6f, 0xffe3a3, "Look at the little ring", ""},
    [WILD_SIGN + 5] = {THORNWILD, 13, .8f, 0xffe3a3, "Look at the glow", ""},
    [WILD_SIGN + 6] = {THORNWILD, 1.4f, -.2f, 0xffe3a3, "Look at the round holes", ""},
    [WILD_SIGN + 7] = {THORNWILD, 1.6f, 9, 0xffe3a3, "Look at the nest", ""},
    [WILD_SIGN + 8] = {THORNWILD, -.6f, 15, 0xffe3a3, "Look at the straw", ""},
    [THORN_DOOR] = {THORNWILD, 0, 25.8f, 0xe96452, "Through the crown door   /   Danger", ""},
    [COURT_OUT] = {THORN_COURT, 0, -17, 0xffd66e, "Back to the Thornwild", ""},
    [KEEP_ORDER] = {THORN_COURT, -6, -15.7f, 0xffe3a3, "Read the root", ""},
    [COURT_LAMP] = {THORN_COURT, 6, -15.5f, 0xffb663, "Rest by the lamp", ""},
    [THORN_THRONE] = {THORN_COURT, 0, 13.6f, 0xff9fc0, "Talk to the Briar King", ""},
    [SALE_BOARD] = {BELLWATER, 19, 8.1f, 0xffd66e, "Read the sale board", ""},
    [HETTIE] = {BELLWATER, 14.4f, 8.5f, 0xb86a7c, "Hettie  /  Innkeeper", ""},
    [INN_DOOR] = {BELLWATER, 16.9f, 7.3f, 0xffc55e, "Go inside", ""},
    [MEND_GARDEN_SITE] = {BELLWATER, 10.7f, 4.6f, 0x8fce78, "The kitchen garden", ""},
    [INN_EXIT] = {ROADHOUSE, 0, -8.5f, 0xffc55e, "Out to Bellwater", ""},
    [INN_DESK] = {ROADHOUSE, 4.6f, -4.9f, 0xffdf9a, "Open the inn's ledger", ""},
    [MEND_HEARTH_SITE] = {ROADHOUSE, -9, 0, 0xff9a5c, "The hearth", ""},
    [MEND_KITCHEN_SITE] = {ROADHOUSE, 8.7f, 2.9f, 0xffb663, "The kitchen", ""},
    [MEND_ROOMS_SITE] = {ROADHOUSE, -7.2f, 5.6f, 0x9fc3e8, "The guest beds", ""},
    [MEND_STABLE_SITE] = {ROADHOUSE, 9.6f, -2.4f, 0xc99a5c, "The stable door", ""},
    [BRAM] = {ROADHOUSE, 5.6f, 3.3f, 0xe8a24a, "Bram  /  Cook", ""},
    [FIG] = {ROADHOUSE, -.6f, 7, 0x8fb4e8, "Fig  /  Musician", ""},
    [FIRST_GUEST] = {ROADHOUSE, -5.2f, -2.4f, 0xffd06a, "Say hello", ""},
    [FIRST_GUEST + 1] = {ROADHOUSE, 3.9f, .9f, 0xffd06a, "Say hello", ""},
    [FIRST_GUEST + 2] = {ROADHOUSE, -3.4f, 2.9f, 0xffd06a, "Say hello", ""},
    [INN_HATCH] = {ROADHOUSE, 3, 7.4f, 0xe96452, "The cellar hatch   /   Danger", ""},
    [CELLAR_STAIRS] = {INN_CELLAR, 0, -12, 0xffd66e, "Up to the inn", ""},
    [CELLAR_CASK] = {INN_CELLAR, 7.4f, 9, 0xffc64a, "Knock on the cask", ""},
    [EMBER_GATE] = {SPINE, 38, 24, 0xff9a5c, "Into the warm   /   Emberfall", ""},
    [EMBER_OUT] = {EMBERFALL, 0, -16.8f, 0xbfe6f2, "Out to the White Spine", ""},
    [ONDRA] = {EMBERFALL, -2.4f, 8.8f, 0xff9a5c, "Ondra  /  Smith", ""},
    [NUB] = {EMBERFALL, -8.8f, 9.6f, 0xffd06a, "Nub  /  Lamp carrier", ""},
    [FORGE_BELLOWS] = {EMBERFALL, 5.4f, 10.4f, 0xffb663, "The big bellows", ""},
    [HOT_SPRING] = {EMBERFALL, -7.2f, 1.6f, 0x8fe8ff, "Put your feet in the spring", ""},
    [FIVE_HOOKS] = {EMBERFALL, -5.8f, 13.6f, 0xffe3a3, "Look at the hooks", ""},
    [MINE_LIFT] = {EMBERFALL, 12.4f, 13.8f, 0xffc55e, "The lift   /   Listening Mine", ""},
    [MINE_UP] = {LISTENING_MINE, 0, -16.8f, 0xffc55e, "Up to Emberfall", ""},
    [CART_WEIGHTS] = {LISTENING_MINE, 5.6f, -8.2f, 0xffc55e, "Load the carts", ""},
    [GLASS_SEAM] = {LISTENING_MINE, -11.4f, -9.2f, 0x8fe8ff, "The sky glass seam", ""},
    [SHALE] = {LISTENING_MINE, -5.2f, 3.6f, 0x9fc3e8, "Shale  /  Listener", ""},
    [LISTEN_WALL] = {LISTENING_MINE, -11.6f, 5.6f, 0xffe3a3, "Put a cup to the wall", ""},
    [DRILL_RIG] = {LISTENING_MINE, 7, 4.6f, 0xd9a05c, "Look at the old machine", ""},
    [DRILL_TOOTH] = {LISTENING_MINE, 0, 14.4f, 0xffd06a, "The big brass tooth", ""},
    [WORKINGS_GATE] = {EMBERFALL, -15, 13.4f, 0xe96452, "The old workings   /   Danger", ""},
    [WORKINGS_OUT] = {OLD_WORKINGS, 0, -20.8f, 0xffd66e, "Back to Emberfall", ""},
    [WORK_LAMP] = {OLD_WORKINGS, 5, -18.6f, 0xffd06a, "Rest by Nub's lamp", ""},
    [TALLY_BOARD] = {OLD_WORKINGS, -5.4f, -18.8f, 0xffe3a3, "Read the tally board", ""},
    [CLINKER_CHEST] = {OLD_WORKINGS, -15.2f, -2, 0xffc64a, "Open the lunch box", ""},
    [TOOL_CHEST] = {OLD_WORKINGS, 15.2f, -1.6f, 0xffc64a, "Open the tool chest", ""},
    [COLOSSUS_SEAT] = {OLD_WORKINGS, 0, 14.8f, 0xffb663, "Sit with the Colossus", ""},
    [DEEP_LID] = {LISTENING_MINE, 9.6f, -13.6f, 0x8fc8ff, "Knock on the round lid", ""},
    [DARK_NICHE] = {LISTENING_MINE, 10.3f, 11.2f, 0x9aa6d8, "Look at the dark crystal", ""},
    [DEEP_UP] = {UNDERDEEP, 0, -16.8f, 0xffc55e, "Up to the Listening Mine", ""},
    [NOD] = {UNDERDEEP, -3.4f, -12.2f, 0xffd98a, "Nod  /  On the door", ""},
    [TUCK] = {UNDERDEEP, 5.4f, -6.6f, 0xffb0a0, "Tuck  /  On pans", ""},
    [PAN_SHELF] = {UNDERDEEP, 9, -4.8f, 0xffc55e, "The pan shelf", ""},
    [LAKE_STONE] = {UNDERDEEP, 0, -4.4f, 0x8fe8ff, "The edge of the lake", ""},
    [WARM_BED] = {UNDERDEEP, -8.6f, -5, 0xffb0c8, "Try the guest bed", ""},
    [LETTER_RACK] = {UNDERDEEP, -14.6f, 7.4f, 0xffe3a3, "The letter rack", ""},
    [SEVEN_STEPS] = {UNDERDEEP, -7.6f, 13.4f, 0xffe3a3, "Look at the doorsteps", ""},
    [PILLOW_DOOR] = {UNDERDEEP, 0, 15.4f, 0x9fb8ff, "Through the quiet curtain", ""},
    [PILLOW_OUT] = {PILLOW, 0, -14.8f, 0xffc55e, "Back to Hushwater", ""},
    [EIDER] = {PILLOW, -5, 2.6f, 0xffd98a, "Eider  /  Singer", ""},
    [LOW_SEAT] = {PILLOW, 0, 9.4f, 0xffe3a3, "Sit by the sleeper", ""},
    [SEA_CRACK] = {PILLOW, 11.4f, 1.6f, 0xbfe6f2, "The new gap", ""},
    [UNLIT_GATE] = {UNDERDEEP, 15.6f, 12.4f, 0xe96452, "The unlit rooms   /   Danger", ""},
    [UNLIT_OUT] = {UNLIT_ROOMS, 0, -20.8f, 0xffd66e, "Back to Hushwater", ""},
    [UNLIT_LAMP] = {UNLIT_ROOMS, 5, -18.6f, 0xffd06a, "Rest by the wrapped-up lamp", ""},
    [UNLIT_WALL] = {UNLIT_ROOMS, -5.4f, -19.4f, 0xffe3a3, "Read the chalk", ""},
    [LANTERN_CHEST] = {UNLIT_ROOMS, -15.2f, -2, 0xffc64a, "Open the lantern box", ""},
    [BLANKET_CHEST] = {UNLIT_ROOMS, 15.2f, -1.6f, 0xffc64a, "Open the blanket box", ""},
    [SMALL_DIM] = {UNLIT_ROOMS, 0, 16.4f, 0xffd06a, "Sit with the small dim", ""},
    [COAST_OUT] = {GLASS_COAST, 0, -22.8f, 0xffc55e, "Back through the gap", ""},
    [MARRAM] = {GLASS_COAST, -8.6f, -8.4f, 0xffd98a, "Marram  /  Glass worker", ""},
    [KILN] = {GLASS_COAST, -4.4f, -9.6f, 0xffb663, "Sit by the kiln", ""},
    [BOOM] = {GLASS_COAST, 10, -4, 0xffb0a0, "Uncle Boom  /  Raft captain", ""},
    [BEACH_SHELL] = {GLASS_COAST, 1, -.4f, 0x8fe8ff, "Blow the big shell", ""},
    [ROCK_POOL] = {GLASS_COAST, 8.6f, 6.6f, 0x8fc8ff, "Look in the rock pool", ""},
    [GULL_NEST] = {GLASS_COAST, 13.2f, -10.2f, 0xffffff, "Say hello to the gull", ""},
    [SAFE_NET] = {GLASS_COAST, 18.8f, -2.4f, 0xe98a72, "Look in the net", ""},
    [TIDE_MARKS] = {GLASS_COAST, -13.6f, -5.2f, 0xffe3a3, "Read the marks on the post", ""},
    [CAVE_MOUTH] = {GLASS_COAST, -19.6f, 8.4f, 0xffd66e, "Into the tide caves", ""},
    [RAFT_OUT] = {GLASS_COAST, 13.4f, .6f, 0xffc55e, "Take the raft", ""},
    [RAFT_HOME] = {GLASS_COAST, 2.6f, 14.8f, 0xffc55e, "Take the raft back", ""},
    [ISLE_SHELL] = {GLASS_COAST, -2.2f, 16.6f, 0x8fe8ff, "Blow the big shell", ""},
    [STAR_DOOR] = {GLASS_COAST, 0, 17.8f, 0xffd66e, "Into the observatory", ""},
    [LONG_VIEW] = {GLASS_COAST, 3, 17.4f, 0xffe3a3, "Look through the telescope", ""},
    [CAVE_OUT] = {TIDE_CAVES, 0, -14.8f, 0xffc55e, "Out to the flats", ""},
    [CAVE_LAMP] = {TIDE_CAVES, -5.6f, 11.4f, 0xffd06a, "Look between the rocks", ""},
    [LOOK_GATE] = {TIDE_CAVES, 9.8f, 8.4f, 0xe96452, "The looking rooms   /   Danger", ""},
    [STAR_OUT] = {OBSERVATORY, 0, -9.8f, 0xffc55e, "Out to the island", ""},
    [STAR_WINDOW] = {OBSERVATORY, -4, 9, 0xffd98a, "The round window", ""},
    [SUN_STAND] = {OBSERVATORY, 4.95f, -4.95f, 0xffe3a3, "Turn the mirror", ""},
    [SUN_STAND + 1] = {OBSERVATORY, 4.95f, 4.05f, 0xffe3a3, "Turn the mirror", ""},
    [SUN_STAND + 2] = {OBSERVATORY, -3.05f, 4.05f, 0xffe3a3, "Turn the mirror", ""},
    [OLD_PICTURE] = {OBSERVATORY, 8.4f, 4.6f, 0xffd98a, "Look at the picture", ""},
    [LOOK_OUT] = {LOOKING_ROOMS, 0, -18.8f, 0xffd66e, "Back to the caves", ""},
    [LOOK_LAMP] = {LOOKING_ROOMS, 5, -16.6f, 0xffd06a, "Rest by the jam jar lamp", ""},
    [SHELL_CHEST] = {LOOKING_ROOMS, -13.2f, -4, 0xffc64a, "Open the shell box", ""},
    [FRAME_CHEST] = {LOOKING_ROOMS, 13.2f, -4, 0xffc64a, "Look behind the frame", ""},
    [LAST_MIRROR] = {LOOKING_ROOMS, 0, 16.2f, 0xffd06a, "Say something nice to it", ""},
    [CITY_RAFT] = {GLASS_COAST, 6, .6f, 0xffc55e, "Take the big raft", ""},
    [QUAY_RAFT] = {KINGS_REST, 0, -22.6f, 0xffc55e, "Take the raft home", ""},
    [POSY] = {KINGS_REST, -6.4f, -13.4f, 0xffd98a, "Posy  /  Lamplighter", ""},
    [WARM_PIPE] = {KINGS_REST, -10.6f, -5.4f, 0xffd06a, "Lean on the warm pipe", ""},
    [BETTANY] = {KINGS_REST, 11.4f, -4, 0xffd98a, "Bettany  /  Baker", ""},
    [CITY_CLOCK] = {KINGS_REST, 0, -4.2f, 0xffe3a3, "Read the city clock", ""},
    [YEAR_NOTICE] = {KINGS_REST, 5.4f, 7.2f, 0xffe3a3, "Read the notice", ""},
    [QUAY_CAT] = {KINGS_REST, 6.6f, -18.4f, 0xffffff, "Say hello to the cat", ""},
    [PALACE_DOOR] = {KINGS_REST, 0, 21, 0xffd66e, "Into the palace", ""},
    [ARMORY_GATE] = {KINGS_REST, 18, 16.4f, 0xe96452, "The armory   /   Danger", ""},
    [PALACE_OUT] = {LONG_HALL, 0, -16.8f, 0xffc55e, "Out to the square", ""},
    [QUILL] = {LONG_HALL, -5.4f, -6.2f, 0xffd98a, "Quill  /  Palace clerk", ""},
    [TAKE_NUMBER] = {LONG_HALL, 3.6f, -13, 0xffe3a3, "Take a number", ""},
    [LETTER_HOLES] = {LONG_HALL, -10.2f, .6f, 0xffe3a3, "Look at the letters", ""},
    [VOICE_HORN] = {LONG_HALL, -4, 10.4f, 0xffd06a, "Listen to the horn", ""},
    [LOFT_STAIRS] = {LONG_HALL, 10.2f, 9.4f, 0xffd66e, "Up to the sun loft", ""},
    [GOLD_CHAIR] = {LONG_HALL, 0, 13, 0xffd98a, "Look at the chair", ""},
    [LOFT_DOWN] = {SUN_LOFT, 0, -8.8f, 0xffc55e, "Down to the hall", ""},
    [RING_HANDLE] = {SUN_LOFT, -6.6f, 1, 0xffe3a3, "Turn the big ring", ""},
    [RING_HANDLE + 1] = {SUN_LOFT, 0, 6.8f, 0xffe3a3, "Turn the middle ring", ""},
    [RING_HANDLE + 2] = {SUN_LOFT, 6.6f, 1, 0xffe3a3, "Turn the small ring", ""},
    [LOFT_WINDOW] = {SUN_LOFT, 5.4f, -6.4f, 0xffe3a3, "Look out of the window", ""},
    [ARMORY_OUT] = {ARMORY, 0, -17.8f, 0xffd66e, "Back to the square", ""},
    [ARMORY_LAMP] = {ARMORY, 5, -15.4f, 0xffd06a, "Rest by the lamp", ""},
    [POLISH_CHEST] = {ARMORY, -13.2f, -4, 0xffc64a, "Open the box of dusters", ""},
    [HELMET_CHEST] = {ARMORY, 13.2f, -4, 0xffc64a, "Look inside the helmet", ""},
    [LAST_ARMOR] = {ARMORY, 0, 15.2f, 0xffd06a, "Sit down with it", ""},
    [ROUND_DOOR] = {LONG_HALL, -8.6f, 16.4f, 0xffd66e, "Try the little door", ""},
    [WINTER_DOOR] = {LONG_HALL, 10.4f, 1, 0xe96452, "The bad winter   /   Danger", ""},
    [RIME_QUAY] = {KINGS_REST, -11.4f, -18.2f, 0x98f7ff, "Rime  /  On the quay", ""},
    [SQUARE_GUEST] = {KINGS_REST, 3.4f, -14.6f, 0x5fa8ff, "Sedge  /  For the river", ""},
    [SQUARE_GUEST + 1] = {KINGS_REST, -7.2f, -17.6f, 0xf4fbff, "Yara  /  For the wing", ""},
    [SQUARE_GUEST + 2] = {KINGS_REST, 8, -2.6f, 0x6fd39a, "Marram  /  For the glass", ""},
    [SQUARE_GUEST + 3] = {KINGS_REST, -8.4f, -2, 0xffd25a, "Nod  /  For the lamps", ""},
    [SQUARE_GUEST + 4] = {KINGS_REST, 6.6f, 15.8f, 0xff6f5e, "Ondra  /  For the hammer", ""},
    [ROUND_OUT] = {ROUND_ROOM, 0, -9.8f, 0xffc55e, "Out to the long hall", ""},
    [ROUND_WORDS] = {ROUND_ROOM, -8.4f, 6.4f, 0xffe3a3, "Read the wall", ""},
    [PLACE_SEAT] = {ROUND_ROOM, -4.33f, -1.5f, 0x5fa8ff, "The river's place", ""},
    [PLACE_SEAT + 1] = {ROUND_ROOM, -4.33f, 3.5f, 0xf4fbff, "The wing's place", ""},
    [PLACE_SEAT + 2] = {ROUND_ROOM, 0, 6, 0x6fd39a, "The glass's place", ""},
    [PLACE_SEAT + 3] = {ROUND_ROOM, 4.33f, 3.5f, 0xffd25a, "The lamp's place", ""},
    [PLACE_SEAT + 4] = {ROUND_ROOM, 4.33f, -1.5f, 0xff6f5e, "The hammer's place", ""},
    [SIXTH_PLACE] = {ROUND_ROOM, 0, -4, 0xffe9a8, "The small place", ""},
    [QUILL_STAND] = {ROUND_ROOM, -5.9f, -4.2f, 0xffd98a, "Quill  /  Taking notes", ""},
    [BETTANY_STAND] = {ROUND_ROOM, 5.9f, -4.2f, 0xffd98a, "Bettany  /  With the buns", ""},
    [STORE_STAIRS] = {ROUND_ROOM, 0, 9.4f, 0xffd66e, "Down to the sunlight store", ""},
    [STORE_UP] = {SUN_STORE, 0, -11.4f, 0xffc55e, "Up to the round room", ""},
    [SUN_TANK] = {SUN_STORE, 0, 7.4f, 0xffe9a8, "Look into the tank", ""},
    [SHARED_WHEEL] = {SUN_STORE, -3.4f, .6f, 0xffd06a, "Bettany's wheel   /   Share it", ""},
    [RETURN_WHEEL] = {SUN_STORE, 3.4f, .6f, 0xffd06a, "Nod's wheel   /   Give it back", ""},
    [TOWN_ROPE] = {FIELD, -5.2f, 1.2f, 0xffce8c, "Ring the bell", ""},
    [WINTER_OUT] = {BAD_WINTER, 0, -17.8f, 0xffd66e, "Out to the warm", ""},
    [WINTER_LAMP] = {BAD_WINTER, 5, -15.4f, 0xffd06a, "Rest by the lamp", ""},
    [SLEDGE_CHEST] = {BAD_WINTER, -13.2f, -3.4f, 0xffc64a, "Dig out the sledge", ""},
    [STOVE] = {BAD_WINTER, -8.8f, -6, 0xffa85a, "Light the stove", ""},
    [STOVE + 1] = {BAD_WINTER, 8.8f, -6, 0xffa85a, "Light the stove", ""},
    [STOVE + 2] = {BAD_WINTER, -8.8f, 7, 0xffa85a, "Light the stove", ""},
    [STOVE + 3] = {BAD_WINTER, 8.8f, 7, 0xffa85a, "Light the stove", ""},
    [DAWN_LIGHT] = {FIELD, 3, -21, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 1] = {WINDMERE, 20, 6, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 2] = {BLACKROOT, -39, 13, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 3] = {MARCH, -34, 20, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 4] = {EMBERFALL, 3.4f, -11, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 5] = {UNDERDEEP, 4, -12.4f, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 6] = {GLASS_COAST, 3.4f, -16.6f, 0xffe9a8, "A little light", ""},
    [DAWN_LIGHT + 7] = {KINGS_REST, 3, -18.8f, 0xffe9a8, "A little light", ""},
    [HILL_SEAT] = {FIELD, 39, -57, 0xffd66e, "Sit and watch", ""},
    [HOUSE_DOOR] = {FIELD, -9, -13.9f, 0xff9fc0, "Into the Sugar Mouse", ""},
    [HOUSE_DOOR + 1] = {FIELD, 12, 2.1f, 0xffc55e, "Into Talla's kitchen", ""},
    [HOUSE_DOOR + 2] = {FIELD, -7, 12.3f, 0x8fd4c4, "Up to Tor's room", ""},
    [HOUSE_DOOR + 3] = {FIELD, -23, -5.9f, 0xffc55e, "Into the Sleepy Paw", ""},
    [HOUSE_DOOR + 4] = {FIELD, 26, -9.9f, 0xffc55e, "Into Lost Property", ""},
    [HOUSE_DOOR + 5] = {FIELD, -20, -22.9f, 0x9fc0e8, "Into the clock house", ""},
    [HOUSE_OUT + 0] = {SWEET_SHOP, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [HOUSE_OUT + 1] = {TALLA_KITCHEN, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [HOUSE_OUT + 2] = {TOR_ROOM, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [HOUSE_OUT + 3] = {CAT_HOTEL, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [HOUSE_OUT + 4] = {LOST_PROPERTY, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [HOUSE_OUT + 5] = {CLOCK_ROOM, 0, -4.2f, 0xffc55e, "Out to Brindlewick", ""},
    [KITTEN] = {SWEET_SHOP, -4.7f, 1.6f, 0xffd98a, "That jar is purring", ""},
    [KITTEN + 1] = {TALLA_KITCHEN, 4.6f, -1.8f, 0xffd98a, "Something in the bread bin", ""},
    [KITTEN + 2] = {TOR_ROOM, -4.7f, -1.6f, 0xffd98a, "A shadow with whiskers", ""},
    [KITTEN + 3] = {CAT_HOTEL, 5.4f, 2.6f, 0xffd98a, "On top of the wardrobe", ""},
    [KITTEN + 4] = {LOST_PROPERTY, 5.6f, -1.6f, 0xffd98a, "A hat box, breathing", ""},
    [KITTEN + 5] = {CLOCK_ROOM, -4.6f, -1.6f, 0xffd98a, "A small meow, on the hour", ""},
    [DILLY] = {SWEET_SHOP, 0, 1, 0xff9fc0, "Dilly  /  Sweetmaker", ""},
    [TOFFEE_PULL] = {SWEET_SHOP, 4.7f, 1.2f, 0xe8a24a, "Look at the toffee hook", ""},
    [PIPS_NOTE] = {TALLA_KITCHEN, -4.5f, -1.4f, 0xffdf9a, "Read Pip's note", ""},
    [EGG_LEVER] = {TALLA_KITCHEN, 0, 2.5f, 0xffe9a8, "Pull the egg lever", ""},
    [EGG_LEVER + 1] = {TALLA_KITCHEN, 2, 2.5f, 0xe8a24a, "Pull the toast lever", ""},
    [EGG_LEVER + 2] = {TALLA_KITCHEN, -2, 2.5f, 0xffd66e, "Pull the butter lever", ""},
    [SMITHS_PEGS] = {TALLA_KITCHEN, -4.8f, 1.6f, 0xff9a5c, "Look at the hooks", ""},
    [TOR_SITE] = {TOR_ROOM, .4f, 1.6f, 0x8fd4c4, "Tor  /  Artist", ""},
    [PAPER_SHADE] = {TOR_ROOM, 4.6f, 1.8f, 0xf6ecd2, "The long-necked paper", ""},
    [PAPER_SHADE + 1] = {TOR_ROOM, 4.6f, -.2f, 0xf6ecd2, "The jumpy paper", ""},
    [PAPER_SHADE + 2] = {TOR_ROOM, 4.6f, -2.2f, 0xf6ecd2, "The tall paper", ""},
    [TOR_WINDOW] = {TOR_ROOM, -3.4f, 3.4f, 0xa9d8f0, "Look out of the window", ""},
    [TIBB] = {CAT_HOTEL, 0, 1.2f, 0xe8a24a, "Tibb  /  Cat hotel", ""},
    [CAT_BASKETS] = {CAT_HOTEL, -4.6f, .6f, 0xffd98a, "Look in the baskets", ""},
    [GUEST_BOOK] = {CAT_HOTEL, 2.4f, -3, 0xffdf9a, "Read the guest book", ""},
    [MABEL] = {LOST_PROPERTY, 0, 2, 0xb8a4e0, "Mabel  /  Lost property", ""},
    [LOST_THING] = {LOST_PROPERTY, -2.4f, -.9f, 0x7fc08a, "One enormous sock", ""},
    [LOST_THING + 1] = {LOST_PROPERTY, 0, -.9f, 0xb9c7d6, "A tin whistle", ""},
    [LOST_THING + 2] = {LOST_PROPERTY, 2.4f, -.9f, 0xc4574a, "A tiny book", ""},
    [LOST_SHELF] = {LOST_PROPERTY, -5.6f, 2, 0xffdf9a, "Look along the shelf", ""},
    [COBB] = {CLOCK_ROOM, 0, .8f, 0x9fc0e8, "Cobb  /  Clockmaker", ""},
    [CLOCK_DIAL] = {CLOCK_ROOM, -3, 3.4f, 0xffd66e, "Wind the tall clock", ""},
    [CLOCK_DIAL + 1] = {CLOCK_ROOM, 0, 3.4f, 0xffd66e, "Wind the round clock", ""},
    [CLOCK_DIAL + 2] = {CLOCK_ROOM, 3, 3.4f, 0xffd66e, "Wind the cuckoo clock", ""},
    [SPRING_DRAWERS] = {CLOCK_ROOM, 4.6f, -1, 0xffdf9a, "Look in the tiny drawers", ""},
    [COTTAGE_PLANS] = {HOME, 2.55f, -2.75f, 0xffc55e, "Talla's plans for the cottage", ""},
    [ATTIC_LADDER] = {HOME, 1.75f, 3.2f, 0xffc55e, "Up to the loft", ""},
    [ATTIC_DOWN] = {COTTAGE_LOFT, 0, -3.4f, 0xffc55e, "Down the ladder", ""},
    [ATTIC_GLASS] = {COTTAGE_LOFT, 0, 3, 0xa9d8f0, "Look through the telescope", ""},
    [ATTIC_SHELF] = {COTTAGE_LOFT, 3.6f, .4f, 0xffd66e, "Look along the hooks", ""},
    [ATTIC_BED] = {COTTAGE_LOFT, -2.7f, .7f, 0xff9a7a, "Bounce", ""},
    [ATTIC_WEB] = {COTTAGE_LOFT, -3.4f, -3, 0xc9d3e6, "The spiders' corner", ""},
    [PORCH_SWING] = {FIELD, 7.9f, -16.5f, 0xffd98a, "Sit on the swing", ""},
    [SUN_DOOR] = {FIELD, 14.45f, -14, 0xffc55e, "Into the sunroom", ""},
    [SUN_OUT] = {SUNROOM, 0, -4.2f, 0xffc55e, "Out to the garden", ""},
    [SUN_POT] = {SUNROOM, -3.2f, .2f, 0x8fce78, "Water the first pot", ""},
    [SUN_POT + 1] = {SUNROOM, -1.2f, 2.6f, 0x8fce78, "Water the second pot", ""},
    [SUN_POT + 2] = {SUNROOM, 1.2f, 2.6f, 0x8fce78, "Water the third pot", ""},
    [SUN_POT + 3] = {SUNROOM, 3.2f, .2f, 0x8fce78, "Water the last pot", ""},
    [SUN_NOTE] = {SUNROOM, 2.9f, -2.8f, 0xffdf9a, "Read Tansy's note", ""},
    [JUNIPER] = {FIELD, 7, 12.3f, 0xffb870, "Juniper  /  Pie inventor", ""},
    [HOLLIS] = {FIELD, 19.6f, 1.4f, 0xffb870, "Hollis  /  Lost mapmaker", ""},
    [PERRIN] = {FIELD, -13.6f, 12.6f, 0xffb870, "Perrin  /  Horn player", ""},
    [PIE_PLATE] = {FIELD, 8.4f, 12.1f, 0xffd98a, "The pie with the star", ""},
    [PIE_PLATE + 1] = {FIELD, 9.7f, 12.1f, 0xffd98a, "The steaming pie", ""},
    [PIE_PLATE + 2] = {FIELD, 11, 12.1f, 0xffd98a, "The tall pie", ""},
    [PIN_GOOSE] = {FIELD, 11.6f, 10.9f, 0xf6ecff, "Excuse me, goose", ""},
    [MAP_CORNER] = {FIELD, -30, 11, 0xf6ecff, "Something white, flapping", ""},
    [MAP_CORNER + 1] = {FIELD, 31.5f, 12, 0xf6ecff, "Something white, flapping", ""},
    [MAP_CORNER + 2] = {FIELD, 21.5f, -16.5f, 0xf6ecff, "Something white, flapping", ""},
    [MAP_FLAG] = {FIELD, 2.8f, -12.2f, 0xf07a66, "Read the red flag", ""},
    [MAP_FLAG + 1] = {FIELD, 18.5f, -10, 0x8fb4f0, "Read the blue flag", ""},
    [MAP_FLAG + 2] = {FIELD, -15.6f, -13, 0xffd25a, "Read the yellow flag", ""},
    [HORN_PEDAL] = {FIELD, -17.9f, 11.7f, 0xe2ae4c, "Low pedal", ""},
    [HORN_PEDAL + 1] = {FIELD, -16.6f, 11.7f, 0xe2ae4c, "Middle pedal", ""},
    [HORN_PEDAL + 2] = {FIELD, -15.3f, 11.7f, 0xe2ae4c, "High pedal", ""},
    [GREEN_ARCH] = {FIELD, -22.5f, 11, 0xffc55e, "The arch on the green", ""},
    [GARDEN_MATE] = {FIELD, 3, -14.6f, 0xffb870, "Your housemate", ""},
    [INDOOR_MATE] = {HOME, -2.2f, -.7f, 0xffb870, "Your housemate", ""},
    [HOMELY] = {SWEET_SHOP, -4.2f, -2.8f, 0xff9fc0, "Mix a bag of sweets", ""},
    [HOMELY + 1] = {TALLA_KITCHEN, 2.4f, -3.2f, 0xffa65a, "Taste the stew", ""},
    [HOMELY + 2] = {TOR_ROOM, -2.8f, 1.2f, 0x8fc06a, "The paper village", ""},
    [HOMELY + 3] = {CAT_HOTEL, -1.9f, -3, 0xd99cf0, "Wave the feather", ""},
    [HOMELY + 4] = {LOST_PROPERTY, -2.8f, -3.4f, 0xbfe0ea, "Try on a lost hat", ""},
    [HOMELY + 5] = {CLOCK_ROOM, 2.4f, -2.9f, 0xffdf9a, "Sit down for tea", ""},
    [WAYBELL + MAP_VALE] = {FIELD, .5f, 5.4f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_WINDMERE] = {WINDMERE, 42.5f, 17, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_BELLWATER] = {BELLWATER, -44.5f, 7, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_SPINE] = {SPINE, -2, -17.5f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_BLACKROOT] = {BLACKROOT, -45.5f, 8, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_BELLBOUGH] = {BELLBOUGH, -33.5f, 15.65f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_OWLHOLD] = {OWLHOLD, 5.5f, -11.1f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_MARCH] = {MARCH, -47.2f, 17.65f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_CHOIR] = {CHOIR, -6, -15.9f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_CRYPT] = {CRYPT, -1.68f, -18.2f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_BRIAR] = {BRIAR, -8, -23, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_WILD] = {THORNWILD, 6, -27, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_COURT] = {THORN_COURT, 9.5f, -14, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_INN] = {ROADHOUSE, -6, -8, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_CELLAR] = {INN_CELLAR, 7.5f, -12, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_EMBER] = {EMBERFALL, -6, -16.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_MINE] = {LISTENING_MINE, 6, -16.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_WORKINGS] = {OLD_WORKINGS, 8.5f, -20.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_HUSHWATER] = {UNDERDEEP, -6, -16.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_PILLOW] = {PILLOW, -6, -14.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_UNLIT] = {UNLIT_ROOMS, -9.5f, -20.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_COAST] = {GLASS_COAST, -6, -22.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_LOOKING] = {LOOKING_ROOMS, -6, -18.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_CITY] = {KINGS_REST, -6, -23.1f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_PALACE] = {LONG_HALL, -6, -16.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_ARMORY] = {ARMORY, -6, -17.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_WINTER] = {BAD_WINTER, -6, -17.8f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_GULLY] = {GULLY, -6, -21.4f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_ISLES] = {STARLESS, -2.6f, -21.4f, 0xffd25a, "The waybell", ""},
    [HOMEWARD_LAMP] = {SPINE, 21, 36.4f, 0xffd25a, "Rime's lamp", ""},
    [ISLE_FLIGHT] = {STARLESS, 2.4f, -20.4f, 0x8fd8ff, "Fly home with Rime", ""},
    [NOUGHT] = {STARLESS, -1.4f, 4.6f, 0xd8c8ff, "Nought  /  Keeper of the last star", ""},
    [LAST_STAR] = {STARLESS, 1.4f, 4.8f, 0xffe38a, "The last star", ""},
    [SNEEZY_BUCKET] = {STARLESS, -12.4f, 4.1f, 0xffe38a, "Look under the bucket", ""},
    [HIGH_STAR] = {STARLESS, .6f, 15, 0xffe38a, "Look up", ""},
    [RUNAWAY + 0] = {STARLESS, 12.5f, 4.9f, 0xffe38a, "A star that giggles", ""},
    [RUNAWAY + 1] = {STARLESS, 13.8f, 12.2f, 0xffe38a, "A star that giggles", ""},
    [RUNAWAY + 2] = {STARLESS, 8.2f, 17.2f, 0xffe38a, "Got you!", ""},
    [GAME_SPOT + 0] = {STARLESS, -2.9f, -12, 0xd8c8ff, "Look behind the mushroom", ""},
    [GAME_SPOT + 1] = {STARLESS, 3, -6.6f, 0xd8c8ff, "Look in the boot", ""},
    [GAME_SPOT + 2] = {STARLESS, -3.5f, 3.6f, 0xd8c8ff, "Look under the mat", ""},
    [GAME_SPOT + 3] = {STARLESS, 3.8f, 4, 0xd8c8ff, "Look in the wheelbarrow", ""},
    [GAME_SPOT + 4] = {STARLESS, -12.4f, 4.1f, 0xd8c8ff, "Look under the bucket", ""},
    [GAME_SPOT + 5] = {STARLESS, 8.9f, 18, 0xd8c8ff, "Look through the stone", ""},
    [ISLE_KETTLE] = {STARLESS, 4, -.6f, 0xff9a5c, "Have some floating tea", ""},
    [ISLE_EDGE] = {STARLESS, -4.4f, -.4f, 0x8fd8ff, "Look over the edge", ""},
    [BOOK_STAND_SITE] = {HOME, -4.41f, -1.2075f, 0xffcb77, "The Book of Everybody", ""},
    [VISITOR_CHAIR] = {FIELD, GREEN_TABLE_X + 2.5f, GREEN_TABLE_Z + 1.44f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 1] = {WINDMERE, 7.3f, 15.5f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 2] = {BELLWATER, 15.8f, 16.4f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 3] = {FIELD, 55.6f, -604, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 4] = {SPINE, -4.5f, -10.5f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 5] = {BELLBOUGH, 3.5f, 15.4f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 6] = {OWLHOLD, 1.9f, -6.5f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 7] = {MARCH, -7.9f, 18.9f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 8] = {EMBERFALL, 0.5f, 6.4f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 9] = {UNDERDEEP, 1.5f, -10.6f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 10] = {GLASS_COAST, -6.6f, -10.5f, 0xffd66e, "A spare chair", ""},
    [VISITOR_CHAIR + 11] = {KINGS_REST, -3, -10.4f, 0xffd66e, "A spare chair", ""},
    // Seven more doors, in Saltwake and Bellbough. See callers.c.
    [CALL_DOOR + 0] = {FIELD, 46.2f, -569, 0x59b6a6, "Into the Tangle", ""},
    [CALL_DOOR + 1] = {FIELD, 56.5f, -570, 0xffa65a, "Into the Second Bowl", ""},
    [CALL_DOOR + 2] = {FIELD, 65.9f, -615, 0xff9fc0, "Into the Right Shell", ""},
    [CALL_DOOR + 3] = {FIELD, 41.7f, -616, 0x9fc0e8, "Into the Dry Room", ""},
    [CALL_DOOR + 4] = {BELLBOUGH, 4.83f, 23.30f, 0xffc55e, "Into the Upside-Down Bakery", ""},
    [CALL_DOOR + 5] = {BELLBOUGH, -7.30f, 20.83f, 0xd99cf0, "Into the Echo Office", ""},
    [CALL_DOOR + 6] = {BELLBOUGH, -4.83f, 8.70f, 0x8fce78, "Into Twill's Ropes", ""},
    [CALL_OUT + 0] = {NET_LOFT, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [CALL_OUT + 1] = {CHOWDER_HOUSE, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [CALL_OUT + 2] = {CRAB_HOMES, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [CALL_OUT + 3] = {TIDE_ROOM, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [CALL_OUT + 4] = {TOP_BAKERY, 0, -4.2f, 0xffc55e, "Out to Bellbough", ""},
    [CALL_OUT + 5] = {ECHO_ROOM, 0, -4.2f, 0xffc55e, "Out to Bellbough", ""},
    [CALL_OUT + 6] = {ROPE_ROOM, 0, -4.2f, 0xffc55e, "Out to Bellbough", ""},
    [CALL_AGAIN + 0] = {NET_LOFT, -3.6f, 1.6f, 0xffdf9a, "Mend a bit of net", ""},
    [CALL_AGAIN + 1] = {CHOWDER_HOUSE, 3.4f, 0.6f, 0xffdf9a, "Taste the pot", ""},
    [CALL_AGAIN + 2] = {CRAB_HOMES, 3.9f, -2.6f, 0xffdf9a, "Peek in the smallest house", ""},
    [CALL_AGAIN + 3] = {TIDE_ROOM, 4.6f, -1.2f, 0xffdf9a, "Look at the tide marks", ""},
    [CALL_AGAIN + 4] = {TOP_BAKERY, -3.8f, 1.4f, 0xffdf9a, "Help with the dough", ""},
    [CALL_AGAIN + 5] = {ECHO_ROOM, 4.2f, 0.4f, 0xffdf9a, "Shout into the horn", ""},
    [CALL_AGAIN + 6] = {ROPE_ROOM, 4, -2.4f, 0xffdf9a, "Try the longest rope", ""},
    [NETTLE] = {NET_LOFT, 3.3f, 0.9f, 0x9fc0e8, "Nettle  /  Net mender", ""},
    [NET_ROPE + 0] = {NET_LOFT, -1.7f, 2.2f, 0xe85a42, "Pull the red rope", ""},
    [NET_ROPE + 1] = {NET_LOFT, 0, 2.2f, 0x5f93d8, "Pull the blue rope", ""},
    [NET_ROPE + 2] = {NET_LOFT, 1.7f, 2.2f, 0x6fc06a, "Pull the green rope", ""},
    [BRIM] = {CHOWDER_HOUSE, 0, 1, 0xffa65a, "Brim  /  Chowder cook", ""},
    [WINKLE] = {CRAB_HOMES, 0, 1, 0xff9fc0, "Winkle  /  Houses for crabs", ""},
    [CRAB_HOUSE + 0] = {CRAB_HOMES, -4, -1.6f, 0xffd66e, "Offer the brown teapot", ""},
    [CRAB_HOUSE + 1] = {CRAB_HOMES, -4, 0.4f, 0xffd66e, "Offer the jam jar", ""},
    [CRAB_HOUSE + 2] = {CRAB_HOMES, -4, 2.4f, 0xffd66e, "Offer the mitten", ""},
    [EBB] = {TIDE_ROOM, -3.4f, 1.2f, 0x9fc0e8, "Ebb  /  Damp person", ""},
    [TIDE_LIFT + 0] = {TIDE_ROOM, 2.6f, -2.8f, 0xffd66e, "Lift the chair", ""},
    [TIDE_LIFT + 1] = {TIDE_ROOM, 3, 1.6f, 0xffd66e, "Lift the cushion", ""},
    [TIDE_LIFT + 2] = {TIDE_ROOM, 0, 2.9f, 0xffd66e, "Ask the cat", ""},
    [MADDER] = {TOP_BAKERY, 0, 1, 0xffc55e, "Madder  /  Baker", ""},
    [HARK] = {ECHO_ROOM, 0, 0.6f, 0xd99cf0, "Hark  /  Echo keeper", ""},
    [ECHO_JAR + 0] = {ECHO_ROOM, -4.2f, -1.8f, 0xffd66e, "Listen to the first jar", ""},
    [ECHO_JAR + 1] = {ECHO_ROOM, -4.2f, 0, 0xffd66e, "Listen to the second jar", ""},
    [ECHO_JAR + 2] = {ECHO_ROOM, -4.2f, 1.8f, 0xffd66e, "Listen to the last jar", ""},
    [ECHO_HOLE + 0] = {ECHO_ROOM, -2.2f, 3.5f, 0xffb663, "The hole marked THE BARN", ""},
    [ECHO_HOLE + 1] = {ECHO_ROOM, 0, 3.5f, 0xffb663, "The hole marked THE WELL", ""},
    [ECHO_HOLE + 2] = {ECHO_ROOM, 2.2f, 3.5f, 0xffb663, "The hole marked THE MOUNTAIN", ""},
    [TWILL] = {ROPE_ROOM, -3.6f, 0.2f, 0x8fce78, "Twill  /  Rope maker", ""},
    [SMALL_BELL + 0] = {ROPE_ROOM, -2.1f, 3.6f, 0xe85a42, "Red rope", ""},
    [SMALL_BELL + 1] = {ROPE_ROOM, -0.7f, 3.6f, 0xffc55e, "Gold rope", ""},
    [SMALL_BELL + 2] = {ROPE_ROOM, 0.7f, 3.6f, 0x6fc06a, "Green rope", ""},
    [SMALL_BELL + 3] = {ROPE_ROOM, 2.1f, 3.6f, 0x5f93d8, "Blue rope", ""},
    // And nine more, three each in Emberfall, Hushwater and King's Rest. See visits.c.
    [VISIT_DOOR + 0] = {EMBERFALL, -12.34f, -6.5f, 0xffb663, "Into the Toast Works", ""},
    [VISIT_DOOR + 1] = {EMBERFALL, 9.26f, -6.9f, 0xe8a0c0, "Into Hats for Chimneys", ""},
    [VISIT_DOOR + 2] = {EMBERFALL, 9.9f, 3.94f, 0x8fe8ff, "Into the Bubble House", ""},
    [VISIT_DOOR + 3] = {UNDERDEEP, 9.16f, -7.71f, 0xffd98a, "Into the Midnight Kitchen", ""},
    [VISIT_DOOR + 4] = {UNDERDEEP, 8.61f, 4.48f, 0x9fd6a0, "Into the Newt Nursery", ""},
    [VISIT_DOOR + 5] = {UNDERDEEP, -9.19f, 1.67f, 0xb8b0ff, "Into the Whispering Library", ""},
    [VISIT_DOOR + 6] = {KINGS_REST, -10.3f, 11, 0xffa0b0, "Into Dab's Studio", ""},
    [VISIT_DOOR + 7] = {KINGS_REST, 13.1f, 1.2f, 0x9fd0e8, "Into the Toy Mender", ""},
    [VISIT_DOOR + 8] = {KINGS_REST, 11.3f, 10.2f, 0xffc07a, "Into the Chocolate Tap", ""},
    [VISIT_OUT + 0] = {TOAST_ROOM, 0, -4.2f, 0xffc55e, "Out to Emberfall", ""},
    [VISIT_OUT + 1] = {HAT_ROOM, 0, -4.2f, 0xffc55e, "Out to Emberfall", ""},
    [VISIT_OUT + 2] = {BUBBLE_ROOM, 0, -4.2f, 0xffc55e, "Out to Emberfall", ""},
    [VISIT_OUT + 3] = {QUIET_ROOM, 0, -4.2f, 0xffc55e, "Out to Hushwater", ""},
    [VISIT_OUT + 4] = {NEWT_ROOM, 0, -4.2f, 0xffc55e, "Out to Hushwater", ""},
    [VISIT_OUT + 5] = {BOOK_ROOM, 0, -4.2f, 0xffc55e, "Out to Hushwater", ""},
    [VISIT_OUT + 6] = {PAINT_ROOM, 0, -4.2f, 0xffc55e, "Out to King's Rest", ""},
    [VISIT_OUT + 7] = {TOY_ROOM, 0, -4.2f, 0xffc55e, "Out to King's Rest", ""},
    [VISIT_OUT + 8] = {COCOA_ROOM, 0, -4.2f, 0xffc55e, "Out to King's Rest", ""},
    [VISIT_AGAIN + 0] = {TOAST_ROOM, 3.5f, 0.6f, 0xffdf9a, "The big toaster", ""},
    [VISIT_AGAIN + 1] = {HAT_ROOM, -4.6f, 0.4f, 0xffdf9a, "Try on a chimney hat", ""},
    [VISIT_AGAIN + 2] = {BUBBLE_ROOM, 2.7f, 1.5f, 0xffdf9a, "Blow the big pipe", ""},
    [VISIT_AGAIN + 3] = {QUIET_ROOM, 3.2f, -0.4f, 0xffdf9a, "Eat a carrot, quietly", ""},
    [VISIT_AGAIN + 4] = {NEWT_ROOM, 3.5f, -1, 0xffdf9a, "Hum to Old Moss", ""},
    [VISIT_AGAIN + 5] = {BOOK_ROOM, 3.3f, -1.6f, 0xffdf9a, "Read a quiet book", ""},
    [VISIT_AGAIN + 6] = {PAINT_ROOM, 4.7f, 0.4f, 0xffdf9a, "Look at the paintings", ""},
    [VISIT_AGAIN + 7] = {TOY_ROOM, 3.4f, -2.5f, 0xffdf9a, "Turn the handle", ""},
    [VISIT_AGAIN + 8] = {COCOA_ROOM, 3.4f, 0.8f, 0xffdf9a, "Turn the tap", ""},
    [POP] = {TOAST_ROOM, 0, 1, 0xffb663, "Pop  /  Toast", ""},
    [PURL] = {HAT_ROOM, -2.4f, 1.3f, 0xe8a0c0, "Purl  /  Hat knitter", ""},
    [WOOL_STOP + 0] = {HAT_ROOM, -3.6f, -1.6f, 0xffd66e, "Look under the armchair", ""},
    [WOOL_STOP + 1] = {HAT_ROOM, 0, 3.3f, 0xffd66e, "Look in the tall clock", ""},
    [WOOL_STOP + 2] = {HAT_ROOM, 4.4f, -1.3f, 0xffd66e, "Look in the teapot", ""},
    [WOOL_STOP + 3] = {HAT_ROOM, 4.9f, 0.9f, 0xffd66e, "Look at the window", ""},
    [WOOL_STOP + 4] = {HAT_ROOM, 3.2f, 2.7f, 0xffd66e, "Look at the stove", ""},
    [SUDS] = {BUBBLE_ROOM, -3.4f, 1.6f, 0x8fe8ff, "Suds  /  Bubbles", ""},
    [NIBBLE] = {QUIET_ROOM, 0, 1, 0xffd98a, "Nibble  /  Quiet cook", ""},
    [LULL] = {NEWT_ROOM, 3.4f, 1.5f, 0x9fd6a0, "Lull  /  Newt nurse", ""},
    [BLANKETS] = {NEWT_ROOM, -3.4f, -2.6f, 0xffb0c8, "Take a blanket", ""},
    [COT + 0] = {NEWT_ROOM, -3.2f, 2.5f, 0xffd66e, "The first cot", ""},
    [COT + 1] = {NEWT_ROOM, -0.9f, 2.5f, 0xffd66e, "The middle cot", ""},
    [COT + 2] = {NEWT_ROOM, 1.4f, 2.5f, 0xffd66e, "The last cot", ""},
    [MUMBLE] = {BOOK_ROOM, -3.6f, 0.2f, 0xb8b0ff, "Mumble  /  Librarian", ""},
    [MOON_SWAP + 0] = {BOOK_ROOM, -1.95f, 2.8f, 0xffd66e, "Swap the first two", ""},
    [MOON_SWAP + 1] = {BOOK_ROOM, -0.65f, 2.8f, 0xffd66e, "Swap the second pair", ""},
    [MOON_SWAP + 2] = {BOOK_ROOM, 0.65f, 2.8f, 0xffd66e, "Swap the third pair", ""},
    [MOON_SWAP + 3] = {BOOK_ROOM, 1.95f, 2.8f, 0xffd66e, "Swap the last two", ""},
    [DAB] = {PAINT_ROOM, -3.2f, 1, 0xffa0b0, "Dab  /  Painter", ""},
    [PAINT_SPOT] = {PAINT_ROOM, 0.8f, 0.2f, 0xffd66e, "Stand on the cross", ""},
    [RATCHET] = {TOY_ROOM, 4.4f, 1.6f, 0x9fd0e8, "Ratchet  /  Toy mender", ""},
    [WIND_UP + 0] = {TOY_ROOM, -3.9f, -1.4f, 0xffd66e, "Wind up the snail", ""},
    [WIND_UP + 1] = {TOY_ROOM, -3.9f, 0.3f, 0xffd66e, "Wind up the duck", ""},
    [WIND_UP + 2] = {TOY_ROOM, -3.9f, 2, 0xffd66e, "Wind up the mouse", ""},
    [FUDGE] = {COCOA_ROOM, 0, 1, 0xffc07a, "Fudge  /  Chocolate", ""},
    [IVI_FRAMES] = {FIELD, -2.75f, 15.8f, 0xb7e39a, "Ivi's frames", ""},
    [BOTTOM_DRAWER] = {LOST_PROPERTY, -4.2f, 3.4f, 0xffd98a, "Open the bottom drawer", ""},
    [DADS_HAT] = {THORNWILD, 12.6f, -22.4f, 0xffd98a, "A hat, on a stump", ""},
    [SECOND_BOOK] = {OWLHOLD, -6.2f, -10.7f, 0xd8623f, "Open Dot's book", ""},
    [FIRST_CLUE + 0] = {WINDMERE, -28, 5, 0xf2c86a, "A furrow", ""},
    [FIRST_CLUE + 1] = {WINDMERE, -49, 13, 0xf2c86a, "Forty rows of turnips", ""},
    [FIRST_CLUE + 2] = {WINDMERE, -44, 45, 0xf2c86a, "The gate with a hole in it", ""},
    [HOLLOW_GATE + 0] = {WINDMERE, -55, 38, 0xe96452, "The hole in the gate   /   Danger", ""},
    [HOLLOW_OUT + 0] = {CROOKED_FIELD, 0, -16.4f, 0xffd66e, "Out to Windmere", ""},
    [HOLLOW_LAMP + 0] = {CROOKED_FIELD, 3, -14.4f, 0xffd06a, "Rest by the lamp", ""},
    [HOLLOW_FIND + 0] = {CROOKED_FIELD, -11.6f, -3, 0xffc64a, "Look under the hedge", ""},
    [HOLLOW_REST + 0] = {CROOKED_FIELD, 0, 4.2f, 0xf2c86a, "Old Harrow, stopped", ""},
    [FIRST_CLUE + 3] = {BELLWATER, -11, 49, 0xf2c86a, "A puddle", ""},
    [FIRST_CLUE + 4] = {BELLWATER, -29, 51, 0xf2c86a, "Six full buckets", ""},
    [FIRST_CLUE + 5] = {BELLWATER, -49, 38, 0xf2c86a, "Squelchy grass", ""},
    [HOLLOW_GATE + 1] = {BELLWATER, -47, 50, 0xe96452, "Follow the glugging   /   Danger", ""},
    [HOLLOW_OUT + 1] = {DRIPPING_POOL, 0, -16.4f, 0xffd66e, "Out to Bellwater", ""},
    [HOLLOW_LAMP + 1] = {DRIPPING_POOL, 3, -14.4f, 0xffd06a, "Rest by the lamp", ""},
    [HOLLOW_FIND + 1] = {DRIPPING_POOL, 11.4f, -4, 0xffc64a, "Look in the pool", ""},
    [HOLLOW_REST + 1] = {DRIPPING_POOL, 0, 3.4f, 0xf2c86a, "The Spout and its bucket", ""},
    [FIRST_CLUE + 6] = {SPINE, -29, -1, 0xf2c86a, "A door on its own", ""},
    [FIRST_CLUE + 7] = {SPINE, -43, -8, 0xf2c86a, "Four candles", ""},
    [FIRST_CLUE + 8] = {SPINE, -38, 13, 0xf2c86a, "A long red scarf", ""},
    [HOLLOW_GATE + 2] = {SPINE, -55, 21, 0xe96452, "The cold gap   /   Danger", ""},
    [HOLLOW_OUT + 2] = {DRAUGHTY_CORRIE, 0, -16.4f, 0xffd66e, "Out to the White Spine", ""},
    [HOLLOW_LAMP + 2] = {DRAUGHTY_CORRIE, 3, -14.4f, 0xffd06a, "Rest by the lamp", ""},
    [HOLLOW_FIND + 2] = {DRAUGHTY_CORRIE, -11.4f, 12, 0xffc64a, "Open the picnic basket", ""},
    [HOLLOW_REST + 2] = {DRAUGHTY_CORRIE, 0, 4, 0xf2c86a, "The Draught, asleep", ""},
    [FIRST_CLUE + 9] = {BLACKROOT, 24, 15, 0xf2c86a, "Leaning mushrooms", ""},
    [FIRST_CLUE + 10] = {BLACKROOT, 47, -6, 0xf2c86a, "A web with a tune in it", ""},
    [FIRST_CLUE + 11] = {BLACKROOT, 32, -16, 0xf2c86a, "Plink. Plonk.", ""},
    [HOLLOW_GATE + 3] = {BLACKROOT, 19, -27, 0xe96452, "Follow the plinking   /   Danger", ""},
    [HOLLOW_OUT + 3] = {HUMMING_HOLLOW, 0, -16.4f, 0xffd66e, "Out to Blackroot", ""},
    [HOLLOW_LAMP + 3] = {HUMMING_HOLLOW, 3, -14.4f, 0xffd06a, "Rest by the lamp", ""},
    [HOLLOW_FIND + 3] = {HUMMING_HOLLOW, 11.6f, 12.6f, 0xffc64a, "Look in the stool", ""},
    [HOLLOW_REST + 3] = {HUMMING_HOLLOW, 0, 3.6f, 0xf2c86a, "The harp, humming", ""},
    [HOLLOW_DOOR + 0] = {DRAUGHTY_CORRIE, -6, 1.1f, 0xffe3a3, "Shut the door", ""},
    [HOLLOW_DOOR + 1] = {DRAUGHTY_CORRIE, 6, 1.1f, 0xffe3a3, "Shut the door", ""},
    [HOLLOW_DOOR + 2] = {DRAUGHTY_CORRIE, 0, 8.7f, 0xffe3a3, "Shut the door", ""},
    [HARP_PEG + 0] = {HUMMING_HOLLOW, -5.504f, 1, 0xffe3a3, "Turn the peg", ""},
    [HARP_PEG + 1] = {HUMMING_HOLLOW, 5.504f, 1, 0xffe3a3, "Turn the peg", ""},
    [HARP_PEG + 2] = {HUMMING_HOLLOW, 5.504f, 9.4f, 0xffe3a3, "Turn the peg", ""},
    [HARP_PEG + 3] = {HUMMING_HOLLOW, -5.504f, 9.4f, 0xffe3a3, "Turn the peg", ""},
    [QUAVER] = {FIELD, STAND_X + 1.3f, STAND_Z - 2.9f, 0xffd06a, "Quaver  /  Conductor", ""},
    [BANDSTAND] = {FIELD, STAND_X, STAND_Z - 3.4f, 0xffd06a, "The bandstand", ""},
    [PARLOR_DOOR + 0] = {FIELD, 39.6f, -578, 0xc8a0e0, "Into the Three Buckets", ""},
    [PARLOR_DOOR + 1] = {FIELD, 66.4f, -592, 0xffd070, "Into the Knock-Knock House", ""},
    [PARLOR_OUT + 0] = {MILL_ROOM, 0, -4.2f, 0xffc55e, "Out to Windmere", ""},
    [PARLOR_OUT + 1] = {DRUM_ROOM, 0, -4.2f, 0xffc55e, "Out to Bellwater", ""},
    [PARLOR_OUT + 2] = {CRUMB_ROOM, 0, -4.2f, 0xffc55e, "Out to Blackroot", ""},
    [PARLOR_OUT + 3] = {LUTE_ROOM, 0, -4.2f, 0xffc55e, "Out to Blackroot", ""},
    [PARLOR_OUT + 4] = {COAT_ROOM, 0, -4.2f, 0xffc55e, "Out to Blackroot", ""},
    [PARLOR_OUT + 5] = {BINDING_ROOM, 0, -4.2f, 0xffc55e, "Out to Blackroot", ""},
    [PARLOR_OUT + 6] = {BUCKET_ROOM, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [PARLOR_OUT + 7] = {KNOCK_ROOM, 0, -4.2f, 0xffc55e, "Out to Saltwake", ""},
    [PARLOR_AGAIN + 0] = {MILL_ROOM, 1.9f, 3.1f, 0xffdf9a, "Push the big stone", ""},
    [PARLOR_AGAIN + 1] = {DRUM_ROOM, 3.9f, 1.2f, 0xffdf9a, "Spin the wheel", ""},
    [PARLOR_AGAIN + 2] = {CRUMB_ROOM, -4.1f, 0.4f, 0xffdf9a, "Something from the oven", ""},
    [PARLOR_AGAIN + 3] = {LUTE_ROOM, -4.3f, 0.4f, 0xffdf9a, "The big lute", ""},
    [PARLOR_AGAIN + 4] = {COAT_ROOM, 3.6f, 2.9f, 0xffdf9a, "Brush past the coats", ""},
    [PARLOR_AGAIN + 5] = {BINDING_ROOM, 0, -0.4f, 0xffdf9a, "The press", ""},
    [PARLOR_AGAIN + 6] = {BUCKET_ROOM, -4.3f, -0.2f, 0xffdf9a, "The ship's bell", ""},
    [PARLOR_AGAIN + 7] = {KNOCK_ROOM, 0, 1.4f, 0xffdf9a, "Knock on the door", ""},
    [BARLEY_KEEPER] = {MILL_ROOM, 0, 0.6f, 0xffe2a0, "Barley  /  Miller", ""},
    [TUMBLE] = {DRUM_ROOM, -3.9f, 0.4f, 0x9fdcf0, "Tumble  /  Socks", ""},
    [CRUMB_BAKER] = {CRUMB_ROOM, 4, -0.6f, 0xffb070, "Crumb  /  Baker", ""},
    [FRET] = {LUTE_ROOM, 0.2f, 1.3f, 0x8fe8e0, "Fret  /  Lute maker", ""},
    [GALOSH] = {COAT_ROOM, -3.8f, -0.5f, 0xffa0d0, "Galosh  /  Raincoats", ""},
    [VELLUM] = {BINDING_ROOM, 2.5f, 3.1f, 0xb8e8a0, "Vellum  /  Bookbinder", ""},
    [BOSUN_PLUM] = {BUCKET_ROOM, 3.7f, 0.4f, 0xc8a0e0, "Bosun Plum  /  Buckets", ""},
    [TITTER] = {KNOCK_ROOM, 3.3f, 0.9f, 0xffd070, "Titter  /  Giggler", ""},
    [SACK + 0] = {MILL_ROOM, -4.1f, -2.4f, 0xe85a42, "The red sack", ""},
    [SACK + 1] = {MILL_ROOM, -4.1f, -1, 0xffd23e, "The yellow sack", ""},
    [SACK + 2] = {MILL_ROOM, -4.1f, 0.4f, 0x6fbf6a, "The green sack", ""},
    [SACK + 3] = {MILL_ROOM, -4.1f, 1.8f, 0x5a9fe0, "The blue sack", ""},
    [SOCK_DRUM + 0] = {DRUM_ROOM, -4, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [SOCK_DRUM + 1] = {DRUM_ROOM, -2.4f, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [SOCK_DRUM + 2] = {DRUM_ROOM, -0.8f, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [SOCK_DRUM + 3] = {DRUM_ROOM, 0.8f, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [SOCK_DRUM + 4] = {DRUM_ROOM, 2.4f, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [SOCK_DRUM + 5] = {DRUM_ROOM, 4, 3.2f, 0x9fdcf0, "Look in a drum", ""},
    [MOONCAKE + 0] = {CRUMB_ROOM, -2.8f, 1.3f, 0xffe0a0, "Look at the bite", ""},
    [MOONCAKE + 1] = {CRUMB_ROOM, -1.4f, 1.3f, 0xffe0a0, "Look at the bite", ""},
    [MOONCAKE + 2] = {CRUMB_ROOM, 0, 1.3f, 0xffe0a0, "Look at the bite", ""},
    [MOONCAKE + 3] = {CRUMB_ROOM, 1.4f, 1.3f, 0xffe0a0, "Look at the bite", ""},
    [MOONCAKE + 4] = {CRUMB_ROOM, 2.8f, 1.3f, 0xffe0a0, "Look at the bite", ""},
    [DYE_VAT + 0] = {COAT_ROOM, -2.6f, 2.2f, 0xe85a42, "Dip it in the red", ""},
    [DYE_VAT + 1] = {COAT_ROOM, -0.4f, 2.2f, 0xffd23e, "Dip it in the yellow", ""},
    [DYE_VAT + 2] = {COAT_ROOM, 1.8f, 2.2f, 0x5a9fe0, "Dip it in the blue", ""},
    [STORY_PART + 0] = {BINDING_ROOM, -4, 1.2f, 0xffdf9a, "The WHO shelf", ""},
    [STORY_PART + 1] = {BINDING_ROOM, 0, 3.4f, 0xffdf9a, "The WHERE shelf", ""},
    [STORY_PART + 2] = {BINDING_ROOM, 4, 1.2f, 0xffdf9a, "The END shelf", ""},
    [BUCKET + 0] = {BUCKET_ROOM, -1.6f, 1.3f, 0x9fdcf0, "Look under this one", ""},
    [BUCKET + 1] = {BUCKET_ROOM, 0, 1.3f, 0x9fdcf0, "Look under this one", ""},
    [BUCKET + 2] = {BUCKET_ROOM, 1.6f, 1.3f, 0x9fdcf0, "Look under this one", ""},
    [JOKE_CHAIR] = {KNOCK_ROOM, -3.5f, 1.8f, 0xe8a0c0, "The big soft chair", ""},
    [WALK_HATS] = {FIELD, 11.7f, -16.5f, 0xffb870, "Two hats on a hook", ""},
    [SIX_CHIME] = {FIELD, 12.9f, -17.6f, 0x9fe8ff, "The chime with six hooks", ""},
    [TWO_PLACE + 0] = {FIELD, 25.7f, 19.8f, 0xffd98a, "A good place for two", ""},
    [TWO_PLACE + 1] = {WINDMERE, 35.3f, 8.6f, 0xffd98a, "A good place for two", ""},
    [TWO_PLACE + 2] = {BELLWATER, -32.4f, 14, 0xffd98a, "A good place for two", ""},
    [TWO_PLACE + 3] = {BLACKROOT, -40.7f, 21.2f, 0xffd98a, "A good place for two", ""},
    [TWO_PLACE + 4] = {FIELD, 35, -628, 0xffd98a, "A good place for two", ""},
    [TWO_PLACE + 5] = {SPINE, -6.9f, -30.6f, 0xffd98a, "A good place for two", ""},
    [WALK_MATE] = {FIELD, 9, -18, 0xffb870, "Your housemate", ""},
    [TRICK_TIN + 0] = {BIG_ROOM, -5.4f, 4.1f, 0x5fb4ff, "Stellum's trick tin", ""},
    [TRICK_TIN + 1] = {BIG_ROOM, 2.4f, 1.7f, 0xffb27a, "Claude's trick tin", ""},
    [TRICK_TIN + 2] = {BACK_YARD, 1.6f, -8.2f, 0xe8d0b0, "Sasha's trick tin", ""},
    [BIG_HOOP] = {BACK_YARD, -1.2f, 5.6f, 0xffd25a, "The Very Small Circus", ""},
    [OSIER_STEPS] = {FIELD, -171, 43.4f, 0xffe0a0, "The little boat to Osier", ""},
    [OSIER_OUT] = {OSIER_TOWN, 0, -23.8f, 0xffd66e, "Out to the old landing", ""},
    [WISH_BOARD] = {OSIER_TOWN, 0, 6.9f, 0xffdf9a, "Seven small wishes", ""},
    [LAKE_SIGN + 0] = {OSIER_TOWN, -10.2f, 1.9f, 0xff9a7a, "The Tin House", ""},
    [LAKE_SIGN + 1] = {OSIER_TOWN, 10.2f, 6.1f, 0x8fc8ff, "The Boat House", ""},
    [LAKE_SIGN + 2] = {OSIER_TOWN, 2.6f, 11.2f, 0xa8f0d8, "The Glass House", ""},
    [LAKE_DOOR + 0] = {OSIER_TOWN, -11.1f, 4, 0xffd070, "Into the Tin House", ""},
    [LAKE_DOOR + 1] = {OSIER_TOWN, 11.1f, 4, 0xffd070, "Into the Boat House", ""},
    [LAKE_DOOR + 2] = {OSIER_TOWN, 0, 12.3f, 0xffd070, "Into the Glass House", ""},
    [LAKE_OUT + 0] = {TIN_ROOM, 0, -4.2f, 0xffc55e, "Out to Osier", ""},
    [LAKE_OUT + 1] = {BOAT_ROOM, 0, -4.2f, 0xffc55e, "Out to Osier", ""},
    [LAKE_OUT + 2] = {GLASS_ROOM, 0, -4.2f, 0xffc55e, "Out to Osier", ""},
    [LAKE_AGAIN + 0] = {TIN_ROOM, 0, 1.2f, 0xffdf9a, "The basket on the bench", ""},
    [LAKE_AGAIN + 1] = {BOAT_ROOM, -1.6f, 0.6f, 0xffdf9a, "What's on the slope", ""},
    [LAKE_AGAIN + 2] = {GLASS_ROOM, 0, -0.4f, 0xffdf9a, "Look through the floor", ""},
    [SUN_PLATE + 0] = {OSIER_TOWN, -13, -13.2f, 0xffe27a, "Turn the tin plate", ""},
    [SUN_PLATE + 1] = {OSIER_TOWN, -7.6f, -17.4f, 0xffe27a, "Turn the tin plate", ""},
    [SUN_PLATE + 2] = {OSIER_TOWN, 9.6f, -16.6f, 0xffe27a, "Turn the tin plate", ""},
    [MOTH_LAMP + 0] = {OSIER_TOWN, -0.9f, -8.2f, 0xffd98a, "A lamp, not lit", ""},
    [MOTH_LAMP + 1] = {OSIER_TOWN, 0.9f, -2.4f, 0xffd98a, "A lamp, not lit", ""},
    [MOTH_LAMP + 2] = {OSIER_TOWN, -6, 5, 0xffd98a, "A lamp, not lit", ""},
    [MOTH_LAMP + 3] = {OSIER_TOWN, 6, 5, 0xffd98a, "A lamp, not lit", ""},
    [MOTH_LAMP + 4] = {OSIER_TOWN, -2.8f, 12.6f, 0xffd98a, "A lamp, not lit", ""},
    [SWAN_FEATHER + 0] = {OSIER_TOWN, 18, -5.6f, 0xffffff, "A swan's feather", ""},
    [SWAN_FEATHER + 1] = {OSIER_TOWN, 18.6f, 13.6f, 0xffffff, "A swan's feather", ""},
    [SWAN_FEATHER + 2] = {OSIER_TOWN, -9.4f, 21.2f, 0xffffff, "A swan's feather", ""},
    [SWAN_FEATHER + 3] = {OSIER_TOWN, -19.6f, -3.4f, 0xffffff, "A swan's feather", ""},
    [SUNK_ROOF + 0] = {OSIER_TOWN, 13.6f, 12.6f, 0x8fdcf0, "Look over the side", ""},
    [SUNK_ROOF + 1] = {OSIER_TOWN, -11.6f, 14.8f, 0x8fdcf0, "Look over the side", ""},
    [SUNK_ROOF + 2] = {OSIER_TOWN, -7.6f, -4.4f, 0x8fdcf0, "Look over the side", ""},
    [WILLOW_ROD + 0] = {TIN_ROOM, -3.6f, 1.4f, 0xe85a42, "A red rod", ""},
    [WILLOW_ROD + 1] = {TIN_ROOM, -3.6f, 2.9f, 0xffd23e, "A yellow rod", ""},
    [WILLOW_ROD + 2] = {TIN_ROOM, -2.2f, 3.3f, 0x5a9fe0, "A blue rod", ""},
    [OSIER_GOOSE] = {OSIER_TOWN, 2.5f, 5.6f, 0xffffff, "Trumpet  /  Goose", ""},
    [TIN_ROOF] = {OSIER_TOWN, -10.4f, 6.2f, 0xffe27a, "Listen to the roof", ""},
    [ROW_BOAT] = {OSIER_TOWN, 9, -0.7f, 0x9fdcf0, "Your boat", ""},
    [TEASEL] = {OSIER_TOWN, -7.2f, 3.4f, 0xffc890, "Teasel  /  Baskets", ""},
    [RILL_BUILDER] = {OSIER_TOWN, 7.3f, 3.4f, 0x9fdcf0, "Rill  /  Boats", ""},
    [LITTLE_RUE] = {OSIER_TOWN, -2.5f, 2.4f, 0xffa9c4, "Little Rue  /  Six", ""},
    [HULL_PAINTS] = {BOAT_ROOM, 3.9f, 1.2f, 0xff9a7a, "Eight pots of paint", ""},
    [NAME_BOARD] = {BOAT_ROOM, 3.6f, -1.4f, 0xffdf9a, "The name board", ""},
    [SEVEN_HOOKS] = {GLASS_ROOM, -4.1f, 1, 0xffdf9a, "Seven coat hooks", ""},
    [NELLS_WINDOW] = {GLASS_ROOM, 0, 3.4f, 0x9fdcf0, "The window on the river", ""},
    [WAYBELL + MAP_OSIER] = {OSIER_TOWN, 2.6f, -19.6f, 0xffd25a, "The waybell", ""},
    [LANE_GATE] = {BACK_YARD, 3.1f, 8.7f, 0xdff2ff, "Up the lane to the Midwinter Fair", ""},
    [LANE_OUT] = {SNOW_FAIR, 0, -20.4f, 0xffd66e, "Down the lane, and home", ""},
    [NUTMEG] = {SNOW_FAIR, -3.4f, -13.2f, 0xffb27a, "Nutmeg  /  The Midwinter Fair", ""},
    [BOBBIN] = {SHED_ROOM, 2.9f, .9f, 0xffa9c4, "Bobbin  /  Maker", ""},
    [QUOITS] = {SNOW_FAIR, 12.6f, -10.7f, 0x8fc8ff, "Quoits  /  Hoops", ""},
    [BODGE] = {SNOW_FAIR, 12, 1.6f, 0xffd070, "Bodge  /  Bells and hammers", ""},
    [PARSNIP] = {SNOW_FAIR, 3.4f, -13.2f, 0xffffff, "Parsnip  /  Goat", ""},
    [FAIR_FIRE] = {SNOW_FAIR, 0, -4.1f, 0xff9a5a, "Warm your hands", ""},
    [HOOP_STALL] = {SNOW_FAIR, 10, -9.8f, 0x8fc8ff, "Throw five hoops", ""},
    [BELL_POLE] = {SNOW_FAIR, 10, 2.2f, 0xffd070, "Ring the bell on the pole", ""},
    [SNOW_ALLEY] = {SNOW_FAIR, -10, -9.8f, 0xdff2ff, "Eight snowballs, five snowmen", ""},
    [GREAT_TREE] = {SNOW_FAIR, 0, 8.4f, 0xa8f0b0, "The great tree", ""},
    [FEAST_TABLE] = {SNOW_FAIR, -7.7f, 4, 0xffdf9a, "The table's ready", ""},
    [SNOW_CASTLE] = {SNOW_FAIR, -6.6f, 12.4f, 0xdff2ff, "Knock at the snow castle", ""},
    [SLEDGES] = {SNOW_FAIR, 7, -14.9f, 0xffa66f, "Look at the sledges", ""},
    [SHED_DOOR] = {SNOW_FAIR, 11.5f, 10.3f, 0xffd070, "Into the Making Shed", ""},
    [SHED_OUT] = {SHED_ROOM, 0, -4.2f, 0xffc55e, "Out to the fair", ""},
    [WORK_BENCH] = {SHED_ROOM, 0, .9f, 0xffdf9a, "Make something by hand", ""},
    [SHED_MIRROR] = {SHED_ROOM, -4.1f, 1.6f, 0xcfe8ff, "Look in the long mirror", ""},
    [TEA_BALL + 0] = {STARLESS, 2.2f, -7.6f, 0xe8a25c, "A floating ball of tea", ""},
    [TEA_BALL + 1] = {STARLESS, 11.4f, 4.4f, 0xe8a25c, "A floating ball of tea", ""},
    [TEA_BALL + 2] = {STARLESS, 8.2f, 16.6f, 0xe8a25c, "A floating ball of tea", ""},
    [TEA_LEAF] = {STARLESS, -11.2f, 5.9f, 0x9fe08a, "A very big tea leaf", ""},
    [POT_SPARK] = {STARLESS, .6f, 14.2f, 0xffe38a, "A warm patch, still glowing", ""},
    [POT_STEP] = {STARLESS, -5.1f, 3.6f, 0xffd66e, "The little step", ""},
    [POT_OUT] = {TEAPOT_ROOM, 0, -4.2f, 0xffc55e, "Out by the round door", ""},
    [POT_WHEEL] = {TEAPOT_ROOM, 0, 3.1f, 0xffd66e, "Take the big spoon", ""},
    [STAR_CHART] = {TEAPOT_ROOM, -3, -.2f, 0x9fdcf0, "The map of the sky", ""},
    [POT_STOVE] = {TEAPOT_ROOM, 3.9f, -.6f, 0xff9a5c, "Have a cup of tea", ""},
    [POT_HAMMOCK] = {TEAPOT_ROOM, 3.7f, 2.5f, 0xd8c8ff, "Try the hammock", ""},
    [HALF_POT] = {HALFWAY, 0, -9.4f, 0xffd66e, "Fly the teapot home", ""},
    [MIZZLE] = {HALFWAY, -6, 1, 0xc9d4e8, "Mizzle  /  Shepherd of clouds", ""},
    [RUMBLE] = {HALFWAY, 3.6f, .6f, 0x9fb0e8, "Rumble  /  Sheepdog", ""},
    [FOLD_GAP] = {HALFWAY, 0, 1.6f, 0xffdf9a, "The gap in the fence", ""},
    [FOLD_SHEEP + 0] = {HALFWAY, -2.2f, 6.1f, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 1] = {HALFWAY, -1.6f, 7, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 2] = {HALFWAY, -.8f, 7.7f, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 3] = {HALFWAY, 0, 7.9f, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 4] = {HALFWAY, .8f, 7.7f, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 5] = {HALFWAY, 1.6f, 7, 0xffffff, "Count its legs", ""},
    [FOLD_SHEEP + 6] = {HALFWAY, 2.2f, 6.1f, 0xffffff, "Count its legs", ""},
    [HALF_SIGN] = {HALFWAY, 7.6f, -2.2f, 0xffdf9a, "Read the signpost", ""},
    [HALF_WELL] = {HALFWAY, 7.6f, 5.9f, 0x8fdcf0, "Look in the upside-down well", ""},
    [HALF_HUT] = {HALFWAY, -8.6f, -.2f, 0xffdf9a, "Knock at the hut", ""},
    [SEA_POT] = {DRIP_END, 0, -11.9f, 0xffd66e, "Take the big spoon", ""},
    [DABBLE] = {DRIP_END, -6.4f, 2.4f, 0xffd84a, "Dabble  /  Mender of umbrellas", ""},
    [TIDDLE] = {DRIP_END, 1.9f, -4.6f, 0x8fdcf0, "Tiddle  /  Wet on purpose", ""},
    [MRS_SPOUT] = {DRIP_END, 6.4f, 3, 0xff9a7c, "Mrs. Spout  /  Soup of the day", ""},
    [BILGE] = {DRIP_END, -2.4f, 10.4f, 0x7fa8e8, "Bilge  /  Harbor master", ""},
    [GUTTER + 0] = {DRIP_END, -4.4f, -4, 0x9fdcf0, "Turn the first gutter", ""},
    [GUTTER + 1] = {DRIP_END, 0, -5, 0x9fdcf0, "Turn the middle gutter", ""},
    [GUTTER + 2] = {DRIP_END, 4.4f, -4, 0x9fdcf0, "Turn the last gutter", ""},
    [WATERSPOUT] = {DRIP_END, 0, 1.6f, 0x8fe8ff, "Go up the waterspout", ""},
    [SEA_BOAT] = {DRIP_END, -10.3f, -5, 0xffdf9a, "The resting boat", ""},
    [SPOUT_DOWN] = {HIGH_TIDE, 0, -20, 0x8fe8ff, "Down the waterspout", ""},
    [HARBOR_LIGHT] = {HIGH_TIDE, 11.6f, -14.9f, 0xffe38a, "Look up at the harbor light", ""},
    [TIDE_SIGN] = {HIGH_TIDE, -3, -.4f, 0xffb45e, "Read the sign", ""},
    [KELP_BED + 0] = {HIGH_TIDE, -6, 8, 0x8fe0a0, "Let the kelp go", ""},
    [KELP_BED + 1] = {HIGH_TIDE, 6, 8, 0x8fe0a0, "Let the kelp go", ""},
    [KELP_BED + 2] = {HIGH_TIDE, 0, 14.4f, 0x8fe0a0, "Let the kelp go", ""},
    [PLUG_FRIEND] = {HIGH_TIDE, 0, 9, 0xffc97a, "The Plug  /  Much better, thank you", ""},
    [PLUG_CHEST] = {HIGH_TIDE, 3.4f, 17.4f, 0xffd66e, "The plughole chest", ""},
    [PLAY_POT] = {DAWDLE, 0, -11.9f, 0xffd66e, "Take the big spoon", ""},
    [THIMBLE] = {DAWDLE, -3.1f, 6.2f, 0xc9a7f0, "Miss Thimble  /  On playground duty", ""},
    [GRUB] = {DAWDLE, -9.1f, 3.2f, 0xffb27a, "Grub  /  School dinners", ""},
    [POCKETS] = {DAWDLE, 8.4f, -2.2f, 0x9fc48a, "Mr. Pockets  /  Looks after things", ""},
    [SMALL_CLOUD + 0] = {DAWDLE, 4.4f, -4.2f, 0xffffff, "Puff  /  A small cloud", ""},
    [SMALL_CLOUD + 1] = {DAWDLE, -5.4f, -9.6f, 0xbfe0ff, "Drizzle  /  A small cloud", ""},
    [SMALL_CLOUD + 2] = {DAWDLE, -4.6f, -1.4f, 0xe6f4ff, "Flurry  /  A small cloud", ""},
    [SMALL_CLOUD + 3] = {DAWDLE, 9.6f, 2.4f, 0xc7b8ea, "Rumbly  /  A small cloud", ""},
    [SMALL_CLOUD + 4] = {DAWDLE, -12, -1.8f, 0xe8eef2, "Mist  /  A small cloud", ""},
    [SMALL_CLOUD + 5] = {DAWDLE, 9.2f, -9.4f, 0xffd9e6, "Late  /  A small cloud", ""},
    [SEESAW] = {DAWDLE, 6.2f, 5, 0xffb45e, "Sit on the seesaw", ""},
    [BELL_TOWER] = {DAWDLE, 8.4f, 7.9f, 0xffe38a, "Look up at the bell", ""},
    [CHALK_SQUARES] = {DAWDLE, -3.4f, -5.8f, 0xffb5d0, "Have a go at hopscotch", ""},
    [SCHOOL_DOOR] = {DAWDLE, 1.6f, 9.3f, 0x8fd8ff, "Into the school", ""},
    [HALLWAY_OUT] = {LONG_HALLWAY, 0, -21.4f, 0x8fd8ff, "Out to the playground", ""},
    [COAT_PEGS] = {LONG_HALLWAY, -7, -14, 0xffdf9a, "Six small pegs", ""},
    [WIND_SIGN] = {LONG_HALLWAY, -2.5f, -2, 0xffb45e, "Read the sign", ""},
    [WIND_FRIEND] = {LONG_HALLWAY, 0, 10.3f, 0xbfe0ff, "The Headwind  /  Not cross at all", ""},
    [LOST_CHEST] = {LONG_HALLWAY, 3.2f, 19.4f, 0xffd66e, "The box of blown-away things", ""},
    [TOPSY_POT] = {TOPSY, 0, -11.9f, 0xffd66e, "Take the big spoon", ""},
    [OVERHEAD] = {TOPSY, 0, 4, 0xffb27a, "Mrs. Overhead  /  Mayor, mostly", ""},
    [UPSY] = {TOPSY, -9.2f, 1.7f, 0xb9e39a, "Upsy  /  Shoes for your head", ""},
    [COURSE + SAY_HELLO] = {TOPSY, 7.8f, -7.7f, 0xff8f86, "Say hello", ""},
    [COURSE + SOUP_POT] = {TOPSY, -4.4f, -7.4f, 0xffc08a, "Have some soup", ""},
    [COURSE + PUDDING_TROLLEY] = {TOPSY, 7.4f, 4, 0xffa9c6, "Have some pudding", ""},
    [COURSE + WASHING_UP] = {TOPSY, -5.4f, 8.9f, 0x9fdcff, "Do the washing up", ""},
    [TURN_OVER] = {TOPSY, 0, 12, 0xffe38a, "Hold the rope and turn over", ""},
    [TURN_BACK] = {TOPSIDE, 0, -20, 0xffe38a, "Hold the rope and turn back over", ""},
    [UNCLE_LOFT] = {TOPSIDE, -4.6f, -7.6f, 0x9fc4ff, "Uncle Loft  /  Resting his eyes", ""},
    [TOP_LANTERN + 0] = {TOPSIDE, -4, -15.6f, 0xffd27a, "Look at the lantern", ""},
    [TOP_LANTERN + 1] = {TOPSIDE, 4.4f, -15, 0xffb08a, "Look at the lantern", ""},
    [TOP_LANTERN + 2] = {TOPSIDE, -5, -10.6f, 0x9fe0c0, "Look at the lantern", ""},
    [TOP_LANTERN + 3] = {TOPSIDE, 5, -8, 0xc9b0ff, "Look at the lantern", ""},
    [TOP_LANTERN + 4] = {TOPSIDE, 5.6f, -1.2f, 0xffe38a, "Look at the lantern", ""},
    [TOP_LANTERN + 5] = {TOPSIDE, -5.6f, -2.4f, 0xffa9c6, "Look at the lantern", ""},
    [TOP_LANTERN + 6] = {TOPSIDE, 1.8f, -4.6f, 0x9fdcff, "Look at the lantern", ""},
    [DANCE_SIGN] = {TOPSIDE, -2.6f, 2, 0xffb45e, "Read the sign", ""},
    [CHANDELIER_FRIEND] = {TOPSIDE, 0, 11.4f, 0xffe9a8, "The Chandelier  /  May I have this one?",
                           ""},
    [CLOAK_BOX] = {TOPSIDE, 3.4f, 18.7f, 0xffd66e, "The cloakroom box", ""},
    [UM_POT] = {UM, 0, -11.9f, 0xffd66e, "Take the big spoon", ""},
    [WHATSERNAME] = {UM, -2.3f, -8.6f, 0xffb27a, "Whatsername  /  Keeper of the list", ""},
    [DOOHICKEY] = {UM, 11, .8f, 0xb9e39a, "Doohickey  /  Mends the... you know", ""},
    [SOANDSO] = {UM, -11, .8f, 0x9fc4ff, "Mr. So-and-So  /  Haven't we met?", ""},
    [UM_CARD + 0] = {UM, 1.76f, 4.65f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 1] = {UM, 4.25f, 2.16f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 2] = {UM, 4.25f, -1.36f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 3] = {UM, 1.76f, -3.85f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 4] = {UM, -1.76f, -3.85f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 5] = {UM, -4.25f, -1.36f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 6] = {UM, -4.25f, 2.16f, 0xffe38a, "Turn over the card", ""},
    [UM_CARD + 7] = {UM, -1.76f, 4.65f, 0xffe38a, "Turn over the card", ""},
    [CUPBOARD_DOOR] = {UM, 0, 11.4f, 0xffe38a, "Open the cupboard", ""},
    [CUPBOARD_OUT] = {BACK_CUPBOARD, 0, -20, 0xffe38a, "Out into the light", ""},
    [LOST_BOX + 0] = {BACK_CUPBOARD, -4.9f, -14.8f, 0xffd27a, "Look in the box", ""},
    [LOST_BOX + 1] = {BACK_CUPBOARD, 4.9f, -12.6f, 0xffb08a, "Look in the box", ""},
    [LOST_BOX + 2] = {BACK_CUPBOARD, 0, -10.4f, 0xff9cc0, "Look in the box", ""},
    [LOST_BOX + 3] = {BACK_CUPBOARD, 5.7f, -4.4f, 0xffe38a, "Look in the box", ""},
    [LOST_BOX + 4] = {BACK_CUPBOARD, -5.7f, -6, 0x9fdcff, "Look in the box", ""},
    [DUST_SIGN] = {BACK_CUPBOARD, -2.6f, 2, 0xffb45e, "Read the sign", ""},
    [BUNNY_FRIEND] = {BACK_CUPBOARD, 0, 11.4f, 0xffe9a8, "Flops  /  Somebody's favorite", ""},
    [BUTTON_TIN] = {BACK_CUPBOARD, 3.4f, 18.7f, 0xffd66e, "The button tin", ""},
    [DAY_OUT + 0] = {WINDMERE, -1.7f, 6.5f, 0x8fce78, "Mr. Pockets  /  On an outing", ""},
    [DAY_OUT + 1] = {BELLWATER, 12.8f, 22.4f, 0x7fa8e8, "Mrs. Spout  /  Down for the day", ""},
    [DAY_OUT + 2] = {FIELD, 63.6f, -600, 0x7fa8e8, "Bilge  /  Looking at the sea", ""},
    [DAY_OUT + 3] = {SPINE, -7.5f, -8.5f, 0xc9d4e8, "Mizzle  /  Picking up snow", ""},
    [DAY_OUT + 4] = {BELLBOUGH, 12, 17.4f, 0xd99cf0, "Mrs. Overhead  /  Feels at home", ""},
    [DAY_OUT + 5] = {OWLHOLD, 5.4f, -8.5f, 0xb9e39a, "Doohickey  /  Found an owl", ""},
    [DAY_OUT + 6] = {MARCH, -9.4f, 10.4f, 0xf0c8e0, "Miss Thimble  /  Having a sit", ""},
    [DAY_OUT + 7] = {EMBERFALL, 2.5f, 10.4f, 0xffb27a, "Grub  /  Hot dinners", ""},
    [DAY_OUT + 8] = {KINGS_REST, -6, -10.4f, 0xffb27a, "Whatsername  /  Writing it all down", ""},
    [SUPPER_GUEST] = {FIELD, 13.5f, -7.5f, 0xb9a8ff, "Nought  /  Came for supper", ""},
    [OFFICE_DOOR] = {HOP_HILL, -3.1f, 17.2f, 0xffd66e, "A very small door", ""},
    [KIND_SIT] = {BELLBOUGH, -19.6f, -6.4f, 0xf0b84a, "Parcel  /  Brassback", ""},
    [KIND_SIT + 1] = {BLACKROOT, -22.2f, 17.7f, 0xff9a5a, "Nan Scorch  /  Coalsnout", ""},
    [KIND_SIT + 2] = {WARM_ROCK, 12, 10.6f, 0x7fc4ec, "Bluebell  /  Eggshell", ""},
    [KIND_SIT + 3] = {WINDMERE, 6.9f, 21.3f, 0xd9543f, "Rusty  /  Windfall", ""},
    [KIND_SIT + 4] = {BELLWATER, 13.6f, 13.5f, 0xc3cad9, "Fizz  /  Silverside", ""},
    [KIND_SIT + 5] = {SPINE, -.8f, -6.4f, 0xbfe6f0, "Sleet  /  Frostfern", ""},
    [KIND_HOME] = {WARM_ROCK, -7.8f, -6.6f, 0xd9543f, "Rusty  /  Windfall", ""},
    [KIND_HOME + 1] = {WARM_ROCK, -9.5f, -.4f, 0xc3cad9, "Fizz  /  Silverside", ""},
    [KIND_HOME + 2] = {WARM_ROCK, -7.8f, 7.6f, 0xbfe6f0, "Sleet  /  Frostfern", ""},
    [WIND_BOARD] = {HOP_HILL, 5.9f, 4.6f, 0x9fdcf0, "Ring for a ride", ""},
    [PICNICKERS] = {HOP_HILL, 7.1f, -4.9f, 0xffc8a0, "Prickle and Nettle  /  Picnic", ""},
    [WOBBLE] = {HOP_HILL, 7.6f, .4f, 0xfff6e6, "Wobble  /  Staying down here", ""},
    [COLD_CUP] = {FIELD, 55.12f, -604.95f, 0xffd469, "The third cup", ""},
    [KITE_CRUMB] = {FIELD, 75.7f, -575.6f, 0xfb8959, "Crumbs by the fish", ""},
    [WEIGHT_BOOK] = {FIELD, 50.48f, -584, 0x8ce6db, "The weighing book", ""},
    [SALT_HATCH] = {FIELD, 71.58f, -607.32f, 0xffc554, "Weigh house  /  Listen", ""},
    [SEED_DOOR] = {OSIER_TOWN, 6.04f, -11.88f, 0xa2f7d5, "Into the willow nursery", ""},
    [NURSERY_OUT] = {NURSERY, 0, -15.2f, 0xffdc75, "Back to Osier", ""},
    [CRESS] = {NURSERY, -3.45f, -8.36f, 0xa6f891, "Cress  /  Gardener", ""},
    [PRACTICE_BED] = {NURSERY, -8.24f, -6.5f, 0xaff377, "The practice bed", ""},
    [FROST_RILL] = {BELLBOUGH, -9.47f, -6.69f, 0xa8eeff, "Joss's boat race", ""},
    [TUCK_GLASS] = {UNDERDEEP, 7.34f, -12.34f, 0xffee91, "Tuck's mirrors", ""},
    [BINDING_BENCH] = {NURSERY, 6.33f, -7.6f, 0xf1c9ff, "Cress's binding bench", ""},
    [SLUICE_TABLE] = {NURSERY, -8.55f, 2.82f, 0xffd27a, "Mend the millrace", ""},
    [WHORL] = {NURSERY, 4.72f, 3.81f, 0xff9862, "Spar with Whorl", ""},
    [WILLOW_BANK] = {NURSERY, 0, 11.14f, 0xadfb93, "A bank of bare earth", ""},
    [APPLE_PIP] = {WINDMERE, 8.6f, 29.73f, 0xaffe8d, "A windfall", ""},
    [STEAM_VALVE] = {EMBERFALL, 6.11f, -1.29f, 0xa7f4ff, "The scalding valve", ""},
    [LAMP_STEPS] = {UNDERDEEP, 11.8f, -14.07f, 0xffed92, "Footprints on the wall", ""},
    [DIVER_JETTY] = {OSIER_TOWN, -4.98f, -11.72f, 0xffcf62, "Rill's diving hood", ""},
    [SPOOL_STAND] = {OSIER_TOWN, -9.63f, -11.78f, 0x99f7dc, "Teasel's wire counter", ""},
    [STAGE_OUT] = {DROWNED_STAGE, 0, -11.27f, 0xffce69, "Up the line to Osier", ""},
    [HOUSE_SIGN] = {DROWNED_STAGE, -3.16f, -6.88f, 0x97f5c9, "Tonight only", ""},
    [FOOTLIGHTS] = {DROWNED_STAGE, 0, -3.24f, 0xff8163, "Rattlefin   /   Danger", ""},
    [PROMPT_BOX] = {DROWNED_STAGE, -7.92f, 3.96f, 0x90dffd, "Manage the shutters", ""},
    [TICKET_RAIL] = {DROWNED_STAGE, 7.58f, 3.96f, 0xffcd67, "The ticket rail", ""},
    [FINAL_SEAT] = {DROWNED_STAGE, 0, 8.02f, 0xfece89, "The last seat", ""},
    [SCALE_OUT] = {WEIGH_HOUSE, 0, -8.3f, 0xffbf54, "Out to Saltwake", ""},
    [SCALE_LEFT] = {WEIGH_HOUSE, -6.23f, .38f, 0xff8a66, "The left rope", ""},
    [SCALE_RIGHT] = {WEIGH_HOUSE, 6.23f, .38f, 0x90e4e9, "The right rope", ""},
    [SCALE_DRUM] = {WEIGH_HOUSE, 0, 4.62f, 0xfeda77, "Balance the lift", ""},
    [MAUD] = {WEIGH_HOUSE, 3.94f, 2.92f, 0xffc765, "Maud  /  Weigher", ""},
    [LONG_DOOR] = {WEIGH_HOUSE, -5.12f, 6.22f, 0xffc464, "An old door", ""},
    [BIRTH_TABLE] = {WEIGH_HOUSE, 0, -2.85f, 0x96ebcb, "The birthday table", ""},
    [BRAID_RACK] = {SHED_ROOM, -3.18f, -1.22f, 0xffc568, "Little loom   /   Bobbin's fox", ""},
    [MITTEN_TUFT] = {SNOW_FAIR, 3.36f, -16.52f, 0x8edfea, "Pull the loose wool", ""},
    [FOX_CURL] = {SNOW_FAIR, -5.58f, -6.53f, 0xffa259, "Something caught in the snow", ""},
    [FOX_SOLE] = {SNOW_FAIR, -3.1f, 10.52f, 0xffd76e, "Tiny boot prints", ""},
    [FOX_DEN] = {SNOW_FAIR, -13.78f, 11.26f, 0xffb462, "Something stirring", ""},
    [YARD_GATE] = {OWLHOLD, -8.84f, 7.12f, 0xf7c077, "The west yard   /   Warden trials", ""},
    [DRILL_OUT] = {DRILL_YARD, 0, -8.48f, 0xffc55e, "Back into Owlhold", ""},
    [TOWN_FLAG] = {SHIP_DECK, -3.92f, -10.74f, 0x86deff, "Pennant  /  Sail to Trestle", ""},
    [PILE_PIER] = {TRESTLE, 0, -21.41f, 0xffcf85, "Back to the Long Table", ""},
    [NETTY] = {TRESTLE, -6.6f, -12.42f, 0xff8684, "Netty  /  Post runner", ""},
    [VENN] = {TRESTLE, 6.6f, -12.42f, 0xffdb9b, "Venn  /  Boatbuilder", ""},
    [EBB_SLIP] = {TRESTLE, -11.25f, 0, 0x8de9ff, "West steps  /  Low water", ""},
    [FLOOD_SLIP] = {TRESTLE, 11.25f, 0, 0xfdeba6, "Fish market  /  High water", ""},
    [PAINT_TIN] = {TRESTLE, 16.5f, 12.1f, 0x95ceff, "The painter's tin", ""},
    [TIDE_BELL] = {TRESTLE, 0, 6.5f, 0xffda6d, "Tide bell  /  Change the tide", ""},
    [BUNTING] = {TRESTLE, -16.5f, 12.1f, 0xfb8088, "Red thread  /  Free scraps", ""},
    [SHIP_NAMES] = {TRESTLE, 0, 18.3f, 0xffdea4, "Boat on the stocks", ""},
    [JEMIMA_CART] = {WINDMERE, 35, 15, 0xf9c356, "Jemima  /  Three wheels", ""},
    [BENT_RUT] = {WINDMERE, 28.5f, 12.5f, 0xf8ce82, "Read the split track", ""},
    [MILL_RIM] = {WINDMERE, 22, 10, 0xe38330, "Lift the wheel", ""},
    [HOOP_SIGN] = {WINDMERE, 29, 7, 0xd74036, "Danger  /  Cooper's yard", ""},
    [RAIN_CUPS] = {WINDMERE, 18, 9.6f, 0x6ddfef, "Listen to the rain", ""},
    [BUCKET_STALL] = {FIELD, 1.8f, -7.8f, 0xf9c356, "Jemima's pitch", ""},
    [THREE_BOWLS] = {FIELD, AVIS_CAMP_X, AVIS_CAMP_Z, 0xffd775, "Read the letter by the bowls", ""},
    [SCARLET_MITT] = {FIELD, AVIS_MITT_X, AVIS_MITT_Z, 0xed7865, "Check the red mitten", ""},
    [SLATE_ARCH] = {FIELD, AVIS_GATE_X, AVIS_GATE_Z, 0xff7961, "The Slate Cut   /   Danger", ""},
    [SLATE_EXIT] = {TOLL_CUT, 0, -20.12f, 0xffdf79, "Out to Brindlewick", ""},
    [SLATE_LAMP] = {TOLL_CUT, 3.4f, -17.8f, 0xffd876, "Warm up by the lamp", ""},
    [SLATE_TIP] = {TOLL_CUT, 3.5f, -12.4f, 0xff886c, "Guard the carts", ""},
    [FIRST_MARKER] = {TOLL_CUT, -4, -12.7f, 0x9ff3e4, "Boundary stone   /   I", ""},
    [MIDDLE_MARKER] = {TOLL_CUT, -12, -12.7f, 0x9ff3e4, "Boundary stone   /   II", ""},
    [LAST_MARKER] = {TOLL_CUT, -12, -18.4f, 0x9ff3e4, "Boundary stone   /   III", ""},
    [TURN_WAYSIDE] = {FIELD, WAYSIDE_X, WAYSIDE_Z, 0xffdd96, "Hares' Turn", ""},
    [TURN_RIVERSIDE] = {BELLWATER, RIVERSIDE_X, RIVERSIDE_Z, 0xffdd96, "Hares' Turn", ""},
    [TURN_HOME] = {HARES_TURN, -TURN_GATE_X, TURN_ROAD_Z, 0xffdd96, "West to Brindlewick", ""},
    [TURN_FALLS] = {HARES_TURN, TURN_GATE_X, TURN_ROAD_Z, 0xffdd96, "East to Bellwater", ""},
    [TURN_TABLE] = {HARES_TURN, 0, HARE_TABLE_Z, 0xffd05a, "Ask for a witness", ""},
    [TURN_GLASS] = {HARES_TURN, -3.5f, -3.85f, 0x78e2de, "Set the survey mirrors", ""},
    [TURN_GOOSE] = {HARES_TURN, -TURN_FOOT_X, -4.65f, 0xffd05a, "The goose stone", ""},
    [TURN_BELL] = {HARES_TURN, TURN_FOOT_X, -4.65f, 0xffd05a, "The bell stone", ""},
    [TURN_CHALLENGE] = {HARES_TURN, 3.5f, -3.85f, 0xff9378, "Wake the sentinels", ""},
    [TURN_BARROW] = {HARES_TURN, 6, -11.45f, 0x78e2de, "The handcart", ""},
    [GOOSE_TABLE] = {HARES_TURN, BREAKFAST_X, BREAKFAST_Z, 0xffffad, "The goose's picnic", ""},
    [KETTLE_BOX] = {FIELD, -14.67f, 1.32f, 0xff9b6d, "Marn's letter box", ""},
    [ROADHOUSE_BOX] = {BELLWATER, 21.07f, 7.19f, 0x92deec, "Hettie's letter box", ""},
    [POND_LINE] = {FIELD, POND_X, POND_Z + POND_DEEP + .75f, 0x6cceff, "Fish in your pond", ""},
    [STOP_RICK] = {FIELD, 139.13f, -42.92f, 0xffdd96, "A hayrick", ""},
    [STOP_OAT_REST] = {FIELD, 158.88f, 3.69f, 0xffdd96, "Rest out of the weather", ""},
    [STOP_LOGS] = {FIELD, -95.24f, 41.49f, 0xffdd96, "A woodpile", ""},
    [STOP_WASH] = {FIELD, -97.29f, -135.66f, 0xffdd96, "Somebody's washing", ""},
    [STOP_SKEPS] = {FIELD, 70.81f, -130.96f, 0xffdd96, "Tell the bees", ""},
    [STOP_FORD_WALL] = {FIELD, 105.85f, 62.2f, 0xffdd96, "A dry-stone wall", ""},
    [STOP_WIND_SEAT] = {FIELD, 136.55f, 82.9f, 0xffdd96, "Sit and look", ""},
    [STOP_HIGH_LOGS] = {FIELD, -88.03f, 186.51f, 0xffdd96, "A woodpile", ""},
    [STOP_FALL_REST] = {FIELD, 204.33f, 101.42f, 0xffdd96, "Rest out of the weather", ""},
    [STOP_FALL_NETS] = {FIELD, 225.6f, 81.36f, 0xffdd96, "Nets, drying", ""},
    [STOP_BOAT] = {FIELD, -222.45f, 24.71f, 0xffdd96, "An upside-down boat", ""},
    [STOP_CLAMP] = {FIELD, 124.95f, -123.79f, 0xffdd96, "A charcoal clamp", ""},
    [STOP_RIDGE_WALL] = {FIELD, 151.68f, 129.81f, 0xffdd96, "A dry-stone wall", ""},
    [STOP_PANS] = {FIELD, -9.34f, -324.28f, 0xffdd96, "Salt pans", ""},
    [STOP_WINCH_CART] = {FIELD, -51.9f, -264.54f, 0xffdd96, "A cart by the road", ""},
    [STOP_WICK_REST] = {FIELD, 36.88f, -266.63f, 0xffdd96, "Rest out of the weather", ""},
    [STOP_GULL_NETS] = {FIELD, -27.29f, -670.92f, 0xffdd96, "Nets, drying", ""},
    [STOP_SALT_WASH] = {FIELD, -33.54f, -578.49f, 0xffdd96, "Somebody's washing", ""},
    [STOP_OX_CART] = {FIELD, 235.83f, -49.6f, 0xffdd96, "A cart by the road", ""},
    [STOP_PASS_REST] = {FIELD, 413.72f, -121.62f, 0xffdd96, "Rest out of the weather", ""},
    [STOP_NOTCH_SEAT] = {FIELD, 285.54f, -34.32f, 0xffdd96, "Sit and look", ""},
    [EAST_BARRICADE] = {CHOIR, -11.4f, 13.25f, 0xffd98a, "Look at the barricade", ""},
    [STANDING_BLADE] = {CRYPT, 8.7f, 18.9f, 0xffd98a, "A sword in the floor", ""},
    [BEST_CAP] = {TRAINING, -6.9f, -3.1f, 0xffd257, "The Captain's best cap", ""},
    [ENSIGN_TICK] = {TRAINING, -7.7f, .3f, 0xf2a35c, "Tick", ""},
    [KETTLE_LIGHT] = {FIELD, -9.36f, -3.28f, 0xffd45c, "Marn's night lamp", ""},
    [BELLWATER_LIGHT] = {BELLWATER, 17.77f, 11.36f, 0x9aeafc, "Hettie's night lamp", ""},
    [SLATE_RACK] = {TOLL_CUT, -5.5f, -18.4f, 0xffcd73, "Shelter shutters", ""},
    [DROVE_SIGN] = {FIELD, DROVE_GATE_X, DROVE_GATE_Z, 0xe96344, "The Tooth Gate   /   Danger", ""},
    [DROVE_OUT] = {TOOTH_GAP, 0, -17.35f, 0xffd66e, "Out to Brindlewick", ""},
    [DROVE_LAMP] = {TOOTH_GAP, 3.5f, -14.4f, 0xffdc58, "Rest by the lamp", ""},
    [WATCH_MARK] = {TOOTH_GAP, 6.6f, -11.5f, 0xe96a54, "How to face the watch", ""},
    [WIND_REED] = {TOOTH_GAP, -5.2f, -11.8f, 0x91efe4, "Listen to the wind", ""},
    [HERD_GATE] = {TOOTH_GAP, 0, -11.5f, 0xffd77a, "The striped gate", ""},
    [DUCK_PRESS] = {FIELD, 7.43f, -1.52f, 0xffc354, "Fit the duck handle", ""},
    [ONION_BENCH] = {FIELD, -4.44f, 4.23f, 0xf7b751, "A seat for Marn", ""},
    [WEST_FLUE] = {FIRST_FURNACE, -9.16f, 10.25f, 0xfab16a, "Up the chimney  /  Palace", ""},
    [BRASS_CRADLE] = {RELAY_ROOM, 5.82f, 6.39f, 0xfab16a, "Cradle  /  Palace", ""},
    [FLUE_OUT] = {WINTER_COURT, -5.72f, -14.75f, 0xfab16a, "Down to the works", ""},
    [CRADLE_OUT] = {WINTER_COURT, 5.72f, -14.75f, 0xfab16a, "Down to the relay", ""},
    [GLASS_RING] = {WINTER_COURT, 0, -6.6f, 0xeac691, "Look up through the glass", ""},
    [LOFT_PIPE] = {WINTER_COURT, -9.4f, 1.5f, 0x97d8e2, "Send heat  /  Rope loft", ""},
    [BREAD_PIPE] = {WINTER_COURT, 0, 6.4f, 0xffae65, "Send heat  /  Bakery", ""},
    [LINEN_PIPE] = {WINTER_COURT, 9.4f, 1.5f, 0xe0aeed, "Send heat  /  Linen room", ""},
    [PLUMB_CHAIN] = {WINTER_COURT, 11.8f, -8.2f, 0x97d8e2, "Chain to the plumb vault", ""},
    [COURT_RISE] = {WINTER_COURT, 0, 14.72f, 0xffd381, "Stair to the regulator", ""},
    [PALACE_LIFT] = {WINTER_COURT, -11.8f, -8.2f, 0xffd381, "Lift to the table", ""},
    [BACK_CHAIN] = {PLUMB_CELLAR, 0, -7.8f, 0x97d8e2, "Back up the chain", ""},
    [HANG_WEIGHT] = {PLUMB_CELLAR, 0, 4.3f, 0xffcf80, "The engineer's plummet", ""},
    [LOWER_OUT] = {LOWER_GEAR, 0, -11.82f, 0xffd381, "Down to the court", ""},
    [LOWER_CREW] = {LOWER_GEAR, -5.9f, -.9f, 0x9fdcef, "Work with the crews", ""},
    [LOWER_RAIL] = {LOWER_GEAR, 5.9f, -.9f, 0xff8059, "Red rail  /  Defend valves", ""},
    [LOWER_RISE] = {LOWER_GEAR, 0, 11.82f, 0xffd381, "Up to the second gear", ""},
    [UPPER_OUT] = {UPPER_GEAR, 0, -11.82f, 0xffd381, "Down to the first gear", ""},
    [UPPER_CREW] = {UPPER_GEAR, -5.9f, -.9f, 0x9fdcef, "Work with the crews", ""},
    [UPPER_RAIL] = {UPPER_GEAR, 5.9f, -.9f, 0xff8059, "Red rail  /  Defend valves", ""},
    [UPPER_RISE] = {UPPER_GEAR, 0, 11.82f, 0xffd381, "Up to the speaking table", ""},
    [RING_DESCENT] = {WINTER_TABLE, 0, -14.75f, 0xffd381, "Down to the second gear", ""},
    [SPEAKING_TABLE] = {WINTER_TABLE, 0, -1.7f, 0xfcce7a, "The speaking table", ""},
    [PALACE_DOWN] = {WINTER_TABLE, -11.8f, -8.2f, 0xffd381, "Lift to the court", ""},
    [BREAD_STOOL] = {ASHBANK, -2.26f, -3.48f, 0xffcf7d, "Sit down to breakfast", ""},
    [RELAY_STEPS] = {FIRST_FURNACE, 5.78f, 11.89f, 0xf6ac77, "To the relay room", ""},
    [RELAY_BACK] = {RELAY_ROOM, 0, -11.91f, 0xf8cc8a, "Up to the works", ""},
    [RED_WRIT] = {RELAY_ROOM, -5.77f, -6.82f, 0xff9468, "A letter on a wire", ""},
    [STORED_BRICK] = {RELAY_ROOM, 5.74f, -6.82f, 0xffe887, "Feel the bricks", ""},
    [WATCH_TEST] = {RELAY_ROOM, 0, -.71f, 0x9fdcef, "Run the relay", ""},
    [WALK_LIFT] = {RELAY_ROOM, 0, 11.85f, 0xffcc77, "Lift to the high walk", ""},
    [TWO_KEYS] = {RELAY_ROOM, -5.82f, 6.39f, 0xeebd58, "The key board", ""},
    [WALK_RETURN] = {HIGH_WALK, 0, -12.86f, 0xffd381, "Down to the relay", ""},
    [VESKA] = {HIGH_WALK, 0, 4.28f, 0xe8bc63, "Queen Veska", ""},
    [LOFT_LIGHT] = {HIGH_WALK, -5.36f, 1.1f, 0xffb467, "The rope loft", ""},
    [STEAM_RULE] = {HIGH_WALK, 5.36f, 1.1f, 0x9cccee, "The shutoff", ""},
    [IRON_STAIR] = {KILN_YARD, -9.24f, -.39f, 0xeab467, "Iron stair  /  The works", ""},
    [WASH_LINE] = {KILN_YARD, 9.25f, -.39f, 0xffc296, "The drying room", ""},
    [WORKS_STAIR] = {FIRST_FURNACE, 0, -14.91f, 0xdcaa72, "Back to Kiln Yard", ""},
    [MALKA] = {FIRST_FURNACE, -4.45f, -10.68f, 0xffba6e, "Malka  /  Engineer", ""},
    [THREE_HOUSES] = {FIRST_FURNACE, 4.51f, -10.7f, 0xffecb1, "Malka's little stove", ""},
    [LOAD_TABLE] = {FIRST_FURNACE, -6.21f, -3.77f, 0x95ddfe, "Share the load", ""},
    [HAMMER_RAIL] = {FIRST_FURNACE, 6.21f, -3.77f, 0xff8664, "Red rail  /  Triphammer", ""},
    [FIRE_JIG] = {FIRST_FURNACE, 0, 1.56f, 0xffb779, "Forge a pair of jaws", ""},
    [STORE_LADDER] = {FIRST_FURNACE, -8.1f, 5.7f, 0x95c6f7, "The sunken store", ""},
    [BED_ARCH] = {FIRST_FURNACE, 8.1f, 5.7f, 0xcda7fb, "Under the crocuses", ""},
    [TENDER_WHEEL] = {FIRST_FURNACE, 0, 10.24f, 0xffd591, "East wheel  /  Repair", ""},
    [SHIFT_ROTA] = {FIRST_FURNACE, -5.72f, 11.87f, 0xffefa4, "Shift board", ""},
    [LADDER_TOP] = {SUNK_STORE, 0, -9.83f, 0xf9ca74, "Up to the works", ""},
    [RUSK_PORTER] = {SUNK_STORE, -4.64f, -4.16f, 0xedb490, "Rusk  /  Stores", ""},
    [FLOAT_CRANE] = {SUNK_STORE, 0, .25f, 0xb8eeff, "The drift crane", ""},
    [OLD_RULE] = {SUNK_STORE, 4.69f, -4.16f, 0xc8dedb, "The salvage book", ""},
    [BED_STAIR] = {CROCUS_RUN, 0, -10.88f, 0xd6bb74, "Back to the works", ""},
    [DEEP_SEAM] = {CROCUS_RUN, 0, -5.73f, 0xfccc88, "A warm seam", ""},
    [EAST_PETAL] = {CROCUS_RUN, 5.31f, 1.37f, 0xdea7ff, "East stone", ""},
    [WEST_PETAL] = {CROCUS_RUN, -5.31f, 1.37f, 0xf5edff, "West stone", ""},
    [COOL_ROOT] = {CROCUS_RUN, 0, 7.02f, 0xdabaff, "The cold root", ""},
    [KILN_GATE] = {ASHBANK, 7.03f, 0, 0x8adda9, "Blue door  /  Kiln Yard", ""},
    [YARD_LANE] = {KILN_YARD, 0, -11.89f, 0xfbbb63, "The bakery in Ashbank", ""},
    [SIVREN] = {KILN_YARD, -5.1f, -5.94f, 0xfbc476, "Sivren  /  Bellkeeper", ""},
    [MINCE] = {KILN_YARD, 5.5f, -5.04f, 0xffd195, "Mince  /  Oven mice", ""},
    [SEALED_KILN] = {KILN_YARD, 6.72f, 4.61f, 0xdfafa6, "The sealed kiln", ""},
    [ACCOUNT_BOOK] = {KILN_YARD, -6.81f, 4.88f, 0xf4c489, "Ledger of fires", ""},
    [DEBT_BENCH] = {KILN_YARD, 0, 2.37f, 0xf2d2a9, "The hearing bench", ""},
    [ABBEY_STAIR] = {KILN_YARD, 0, 11.79f, 0xbcdbfb, "Glass Abbey", ""},
    [ABBEY_STREET] = {GLASS_ABBEY, 0, -10.84f, 0xeba983, "Out to Kiln Yard", ""},
    [FROSTED_MAP] = {GLASS_ABBEY, -2.38f, .67f, 0x98dfff, "Light on the floor", ""},
    [BATH_TAP] = {GLASS_ABBEY, -4.96f, 7.24f, 0xeca961, "Warm the window", ""},
    [ROSE_LOCK] = {GLASS_ABBEY, 5.46f, -5.01f, 0xffaa87, "Rose of lead", ""},
    [WINDOW_STAIR] = {GLASS_ABBEY, 5.19f, 8.94f, 0xf4c598, "Up to the prism", ""},
    [ROSE_DOWN] = {GLASS_ABBEY, 8.21f, -.12f, 0xacc9ed, "Short stair to the well", ""},
    [LOFT_RETURN] = {CHOIR_LOFT, -5.33f, -8.17f, 0xf4c598, "Down to the window", ""},
    [LEAD_PRISM] = {CHOIR_LOFT, -.42f, 5.52f, 0xaaddff, "Turn the prism", ""},
    [WET_STAIR] = {CHOIR_LOFT, 5.43f, -8.11f, 0xfac488, "Down to the well", ""},
    [CISTERN_STAIR] = {SOUNDING_WELL, 0, -9.61f, 0xfac488, "Up to the prism", ""},
    [FORK_SLUICE] = {SOUNDING_WELL, -5.91f, -.3f, 0x9cddfe, "Divide the water", ""},
    [WELL_BEAM] = {SOUNDING_WELL, 5.92f, -.3f, 0xf3cd7a, "Glass foot  /  Light", ""},
    [WEIGHING_BELL] = {SOUNDING_WELL, 0, 6.66f, 0xf3cd7a, "The weighing bell", ""},
    [ROSE_UP] = {SOUNDING_WELL, -6.51f, -6.97f, 0xacc9ed, "Short stair to the window", ""},
    [HIGH_MILE] = {CINDER_CUT, -2.29f, 12.65f, 0x8edcc0, "Birch arch  /  The Grey Mile", ""},
    [MILE_OUT] = {GREY_MILE, 0, -19.83f, 0xffc68a, "Back to Sennet", ""},
    [PELLEN] = {GREY_MILE, 1, -14.53f, 0xffd976, "Pellen  /  Last post", ""},
    [LOW_SCREEN] = {GREY_MILE, -5.56f, -10.76f, 0xe3c998, "Near screen  /  One knot", ""},
    [HIGH_SCREEN] = {GREY_MILE, -5.56f, 5.24f, 0xe3c998, "Far screen  /  Two knots", ""},
    [BRAZIER] = {GREY_MILE, -8.03f, -4.85f, 0xe88f62, "The night fire", ""},
    [GHOST_KETTLE] = {GREY_MILE, 7.2f, 7.35f, 0xffcd6b, "Empty shelter  /  Kettle", ""},
    [MARTEN_GATE] = {GREY_MILE, 4.75f, -9.2f, 0xff8874, "Guard the fire  /  Danger", ""},
    [MILE_HATCH] = {GREY_MILE, -2.2f, 19.84f, 0xa3dfc8, "Bellows Under the Wood", ""},
    [WOOD_BACK] = {BELLOWS_HALL, 0, -10.86f, 0xbad7e5, "Back to the road", ""},
    [NERIS] = {BELLOWS_HALL, -2.74f, -6.72f, 0xffd976, "Neris  /  Maker of reeds", ""},
    [VALVE_WEST] = {BELLOWS_HALL, -8.34f, 1.82f, 0xffb57a, "West lift  /  In", ""},
    [VALVE_EAST] = {BELLOWS_HALL, 8.34f, 1.82f, 0x94e0c6, "East lift  /  Out", ""},
    [WOOD_STAIR] = {BELLOWS_HALL, -5.6f, 10.34f, 0xd1e2c4, "Up to the weights", ""},
    [LETTER_LIFT] = {BELLOWS_HALL, 4.94f, -8.3f, 0xffce76, "A little lift", ""},
    [WOOD_DOWN] = {BIRCH_LOFT, -5.6f, 10.34f, 0xd1e2c4, "Stairs down to Neris", ""},
    [MASS_WEST] = {BIRCH_LOFT, -5.57f, -5.94f, 0xffb57a, "West weight  /  In", ""},
    [MASS_EAST] = {BIRCH_LOFT, 5.57f, -5.94f, 0x94e0c6, "East weight  /  Out", ""},
    [BREATH_GLASS] = {BIRCH_LOFT, 0, -5.73f, 0xbddde2, "Two strokes  /  The gauge", ""},
    [HATCH_WEST] = {BIRCH_LOFT, -8.34f, 1.82f, 0xffb57a, "West lift  /  In", ""},
    [HATCH_EAST] = {BIRCH_LOFT, 8.34f, 1.82f, 0x94e0c6, "East lift  /  Out", ""},
    [REED_DROP] = {BIRCH_LOFT, 3.7f, 10.44f, 0xffe5b6, "Spiral to the tuning room", ""},
    [REED_UP] = {REED_VAULT, 0, -7.8f, 0x97d7c6, "Spiral to the upper walk", ""},
    [COUNTER_LETTER] = {REED_VAULT, -2.53f, 6.76f, 0xffdb71, "The brass postbox", ""},
    [CHUTE_HOME] = {REED_VAULT, 4.96f, 2.3f, 0xffcd76, "Little lift to Neris", ""},
    [WHITE_ARCH] = {EMBERFALL, -9.18f, -16.42f, 0xffeed3, "White arch   /   Ashbank", ""},
    [ASH_OUT] = {ASHBANK, 0, -12.84f, 0xffaf67, "Back to Emberfall", ""},
    [WINNOW] = {ASHBANK, -5.15f, .16f, 0xffca6a, "Winnow  /  Baker", ""},
    [LINT] = {ASHBANK, -2.67f, .59f, 0x8adacc, "Lint  /  One warm brick", ""},
    [SOOT_PIPE] = {ASHBANK, 6.56f, -4.35f, 0xd8bcda, "Soot on the sill", ""},
    [TOWER_PLATE] = {ASHBANK, 4.74f, 5.64f, 0xfed369, "The Queen's measure", ""},
    [BREAD_OVEN] = {ASHBANK, -6.08f, 4.94f, 0xff9551, "Winnow's oven", ""},
    [ASH_ROAD] = {ASHBANK, 0, 12.72f, 0xffc962, "Ridge and sheltered gallery", ""},
    [COPPER_JIG] = {ASHBANK, -6.48f, -4.44f, 0x78d4bf, "The ring bender", ""},
    [CUT_OUT] = {CINDER_CUT, 0, -12.8f, 0xffcf70, "Back to Ashbank", ""},
    [SENNET] = {CINDER_CUT, -.37f, -6.88f, 0xffda78, "Sennet  /  Ridge post", ""},
    [WEST_TAP] = {CINDER_CUT, -7.45f, -4.18f, 0x9bdecd, "One notch  /  Wicks", ""},
    [EAST_TAP] = {CINDER_CUT, -7.45f, 2.31f, 0xffbf59, "Two notches  /  Den", ""},
    [STOVE_TAP] = {CINDER_CUT, -6.07f, 8.36f, 0xe7905f, "Brass crossover", ""},
    [DOG_GATE] = {CINDER_CUT, 4.45f, -2.93f, 0xff8770, "Face Turnspit  /  Danger", ""},
    [ASH_WATCH] = {ASHBANK, 3.84f, -7.17f, 0xbae2ed, "Wait for the bell", ""},
    [PEAR_DOOR] = {INN, -3.12f, -4.24f, 0x92cd60, "The green door", ""},
    [PEAR_OUT] = {PEAR_YARD, 0, -9.85f, 0xfbc76f, "Back to the Copper Kettle", ""},
    [SUPPER_HEAD] = {PEAR_YARD, 0, -3.53f, 0xf4bc49, "Pip's little boat", ""},
    [SUPPER_PINDA] = {PEAR_YARD, -5.92f, -3.52f, 0xffd471, "Pinda  /  At the bells", ""},
    [SUPPER_TAVI] = {PEAR_YARD, -5.92f, 4.42f, 0xb2fbff, "Tavi  /  At the clock", ""},
    [SUPPER_NETTY] = {PEAR_YARD, 5.92f, 4.42f, 0xff8684, "Netty  /  At the sign", ""},
    [SUPPER_HESTER] = {PEAR_YARD, 5.92f, -3.52f, 0xff956a, "Hester  /  At the tree", ""},
    [LATE_BENCH] = {PEAR_YARD, 0, 6.35f, 0xffbb81, "The last place", ""},
    [THREAD_TIN] = {NET_LOFT, 3.7f, -2.62f, 0xffc475, "Nettle's button tin", ""},
    [THREAD_BELL] = {GALLEY, -3.18f, 4.6f, 0xffcc71, "The bell rope", ""},
    [STEP_HORN] = {SHIP_DECK, 5.08f, -11.56f, 0xffd187, "Horn  /  Sail to Farstep", ""},
    [STEP_LAND] = {FARSTEP, 0, -27.6f, 0xffcd84, "Back to the Long Table", ""},
    [HESTER] = {FARSTEP, -5.1f, -18.6f, 0xff956a, "Hester  /  Signal keeper", ""},
    [LAST_TREE] = {FARSTEP, 5.1f, -18.6f, 0xadff75, "A very small track", ""},
    [HEEL_ROCK] = {FARSTEP, -18, -1, 0x8dffbd, "A heel in the moss", ""},
    [SPLIT_BOUGH] = {FARSTEP, 0, 21, 0xffeab5, "Fork in the bark", ""},
    [NEST_WALK] = {FARSTEP, 18, -1, 0xadebff, "The walking nest", ""},
    [FOREST_FORK] = {FARSTEP, 0, -8.4f, 0xffb962, "Crossing  /  Two keepers", ""},
    [MERCY_STONE] = {FARSTEP, 0, 15, 0xffca76, "The last stone", ""},
    [PINE_CONE] = {FARSTEP, 22, 22, 0xffe482, "A cone in the stones", ""},
    [SAND_CHART] = {SHIP_DECK, -2.94f, 9.52f, 0xffcd68, "Chart  /  Sail to Sundrift", ""},
    [SAND_PIER] = {SUNDRIFT, 0, -34.39f, 0xffdf89, "Back to the Long Table", ""},
    [TAVI] = {SUNDRIFT, 6.0f, -24.65f, 0xb2fbff, "Tavi  /  Clock mender", ""},
    [DIAL_FIVE] = {SUNDRIFT, -20, .22f, 0xffea87, "The five cup clock", ""},
    [DIAL_THREE] = {SUNDRIFT, 19, 6.22f, 0xbff6fe, "The three cup clock", ""},
    [SHADE_WELL] = {SUNDRIFT, 0, 25.44f, 0xe6b1ff, "The well of two shifts", ""},
    [MARKET_BED] = {SUNDRIFT, -9, -19.69f, 0x8affd4, "The market garden", ""},
    [AWNING_STAIR] = {SUNDRIFT, 13, -23.16f, 0xffcc63, "A hatch by the striped awning", ""},
    [WELL_LADDER] = {UNDERGLASS, 0, -18.34f, 0xffdc77, "Back up to the sand", ""},
    [WATER_HANDLES] = {UNDERGLASS, 0, -6.62f, 0x78f1ff, "Water clocks  /  Two handles", ""},
    [LAMP_STAIR] = {UNDERGLASS, -11, 2, 0xffdc77, "One cup  /  A short stair", ""},
    [TOOTH_BENCH] = {UNDERGLASS, 11, 2, 0xc3ddff, "Two cups  /  Workshop", ""},
    [LONG_MINUTE] = {UNDERGLASS, 0, 14.39f, 0xffb0cd, "Four cups  /  The lost tooth", ""},
    [LAMP_BED] = {UNDERGLASS, -8, 12.26f, 0x8affd4, "The lamp garden", ""},
    [RAIN_PASSAGE] = {SHIP_DECK, 2.94f, 9.52f, 0xdbf987, "Chart  /  Sail to Tallrain", ""},
    [RAIN_JETTY] = {TALLRAIN, 0, -34.43f, 0xffde74, "Back to the Long Table", ""},
    [PINDA] = {TALLRAIN, -5.53f, -27.74f, 0xffd471, "Pinda  /  Map seller", ""},
    [POD_STALL] = {TALLRAIN, -10.71f, -27.7f, 0xa8f369, "The walking bench", ""},
    [TALL_MOTH] = {TALLRAIN, -19, -20.89f, 0xffeca9, "Moth  /  First bend", ""},
    [TALL_FAN] = {TALLRAIN, 18, 1.1f, 0xb8f87d, "Fan  /  Second bend", ""},
    [TALL_IBIS] = {TALLRAIN, -17, 22.79f, 0xff9875, "Ibis  /  Third bend", ""},
    [BELL_GROVE] = {TALLRAIN, 2, 27.65f, 0xffca4d, "The bell grove  /  Danger", ""},
    [RESIN_TREE] = {TALLRAIN, 21.35f, 25.68f, 0xb9ee89, "The amber fig", ""},
    [WATER_STAIR] = {TALLRAIN, -18.88f, -2.15f, 0x89e8f5, "A broken water stair", ""},
    [FERRY_POST] = {TALLRAIN, 7.73f, -28.67f, 0xffefa2, "Ferry steps", ""},
    [RAIN_LEDGE] = {TALLRAIN, 21.07f, -21.7f, 0xfcc790, "A polished stone", ""},
    [SALT_TENDER] = {FIELD, 12.f, -705.f, 0x9bf7fa, "Tender to the Long Table", ""},
    [SHIP_STERN] = {SHIP_DECK, 0, -13.15f, 0xf9c66f, "Return to Saltwake", ""},
    [SHIP_WHEEL] = {SHIP_DECK, 0, -7.85f, 0xffd57c, "Take the wheel", ""},
    [BINNACLE] = {SHIP_DECK, -3.77f, -6.72f, 0xb3f9ee, "The compass", ""},
    [SHIP_LOG] = {SHIP_DECK, 3.91f, -8.4f, 0xffcf7e, "The log  /  Casebook", ""},
    [SHIP_PLUM] = {SHIP_DECK, 3.79f, -2.1f, 0xe6b5fe, "Bosun Plum", ""},
    [SHIP_STAIR] = {SHIP_DECK, -4.16f, -.72f, 0xffce71, "Down to the galley", ""},
    [HALYARDS] = {SHIP_DECK, -2.57f, 5.1f, 0xffbb68, "Raise the sails", ""},
    [FIRST_NIP] = {SHIP_DECK, 4.08f, 6.12f, 0xff9d6f, "Nip  /  First mate", ""},
    [LEADING_LIGHTS] = {SHIP_DECK, 0, 11.42f, 0xcaddff, "Look over the bow", ""},
    [GALLEY_STAIR] = {GALLEY, -3.55f, -.72f, 0xffcf91, "Up to the deck", ""},
    [LIFT_RAIL] = {GALLEY, -3.77f, -6.72f, 0xf8ca75, "The dinner lift", ""},
    [GALLEY_BRIM] = {GALLEY, 3.45f, 4.3f, 0xffb66a, "Brim  /  Cook", ""},
    [STUCK_SPOONS] = {GALLEY, -.18f, -7.63f, 0xbddfff, "Look at the cutlery", ""},
    [MESS_POT] = {GALLEY, .12f, 5.26f, 0xff9963, "Cook at the stove", ""},
    [BUILDERS] = {GALLEY, 1.59f, -3.61f, 0xbff6af, "Supper  /  The ship's roll", ""},
    [TIN_SALT] = {FIELD, 49.5f, -577.f, 0xffad53, "The traveling fair  /  Saltwake", ""},
    [TIN_BUN] = {FIELD, -14.6f, -3.6f, 0xffad53, "The traveling fair  /  Brindlewick", ""},
    [TIN_ECHO] = {BELLBOUGH, -4.f, 17.f, 0xffad53, "The traveling fair  /  Bellbough", ""},
    [HAMMER_TREAD] = {DRILL_YARD, -5.64f, 4.67f, 0xffa174, "The second hammer", ""},
    [ORCHARD_CASE] = {WINDMERE, 11.35f, 22.16f, 0xffc559, "Bee crate  /  Windmere", ""},
    [INN_CASE] = {BELLWATER, 11.48f, 8.91f, 0x85dbfd, "Supper crate  /  Bellwater", ""},
    [BUTTON_TUB] = {FIELD, TUB_X - .39f, TUB_Z - 2.65f, 0xffcd6b, "The Button Ferry", ""},
    [PRESS_CASE] = {FIELD, 4.47f, -2.68f, 0xffcb58, "Address press  /  Orders", ""},
    [SOUP_CART] = {DRILL_YARD, 6.39f, -4.1f, 0xffcb58, "The soup cart   /   Watch walk", ""},
    [YARD_POST] = {DRILL_YARD, 0, -4.35f, 0xffce56, "Dot's trials   /   Start here", ""},
    [YARD_FORGE] = {DRILL_YARD, -6.27f, -.86f, 0x94ddfa, "Fit a guard to Sunsteel", ""},
    [YARD_BELL] = {DRILL_YARD, 0, 6.72f, 0xffbf68, "The two-handled bell", ""},
    [YARD_CARVING] = {DRILL_YARD, 6.51f, 1.84f, 0xc1d6fe, "Names in the wood", ""},
    [WEST_DOOR] = {KINGS_REST, -12.45f, .4f, 0x94caff, "Unlock the blue door", ""},
    [WEST_OUT] = {WEST_ROOM, 0, -6.28f, 0xffc55e, "Out to the square", ""},
    [WEST_DESK] = {WEST_ROOM, 0, 4.4f, 0xffd96c, "The casebook by the window", ""},
    [WEST_BED] = {WEST_ROOM, -3.7f, 2.9f, 0xffdfb7, "Sleep until morning", ""},
    [WEST_HEARTH] = {WEST_ROOM, 4.4f, -2.7f, 0xffaa82, "Invite someone to tea", ""},
    [WEST_QUILT] = {WEST_ROOM, -4.65f, -3.35f, 0xffdfaa, "Choose lamp and linen", ""},
    [WEST_DIAL] = {WEST_ROOM, 4.23f, 3.8f, 0xffdb78, "The little clock", ""},
    [WEST_SEAT] = {WEST_ROOM, 1.8f, -.35f, 0xffd78e, "Sit a moment", ""},
    [MINT_TRAY] = {LONG_HALL, -7.4f, 6.93f, 0xffd04c, "The brass receipts", ""},
    [WEST_CUFF] = {KINGS_REST, -9.8f, -12.24f, 0xffdfba, "The tailor's window", ""},
    [SHIFT_SLATE] = {LONG_HALL, 7.4f, -9.02f, 0x9bf3f7, "The last shift", ""},
    [BALLOON_TAG] = {KINGS_REST, 5.4f, 9.68f, 0xfa9d8c, "A tag on the back", ""},
    [RIVER_CASE] = {FIELD, 8.9f, 21.7f, 0xffcb7e, "The river in a box", ""},
    [DACE] = {FIELD, -7.28f, 21.16f, 0xffae75, "Dace  /  Bridge painter", ""},
    [WET_STEPS] = {FIELD, -1.18f, 23.7f, 0xabe3fc, "Half a moon", ""},
    [DRY_KEY] = {FIELD, -8.9f, 12.49f, 0xffe588, "On the windowsill", ""},
    [SWEET_TRAY] = {FIELD, -7.15f, -13.63f, 0xf6aab3, "The sugar tray", ""},
    [ROOST_DOOR] = {FIELD, 14.84f, ROOST_Z, 0xffc55e, "Talla's drawing", ""},
    [ROOST_OUT] = {DRAGON_HOUSE, 0, -8.6f, 0xffc55e, "Out to the cottage", ""},
    [ROOST_TABLE] = {DRAGON_HOUSE, -3.5f, 6.9f, 0xf19c5c, "Take a tray", ""},
    [ROOST_BASIN] = {DRAGON_HOUSE, 3.5f, 6.9f, 0xa6dee7, "Take a warm brush", ""},
    [ROOST_BOOK] = {DRAGON_HOUSE, 0, 6.3f, 0xffda83, "A bedtime story", ""},
    [ROOST_LAMP] = {DRAGON_HOUSE, -3.4f, -7.6f, 0xffd770, "Change lamps and rugs", ""},
    [ROOST_SEAT] = {DRAGON_HOUSE, -1.8f, -7.6f, 0xffd770, "Arrange the furniture", ""},
    [ROOST_GUESTBOOK] = {DRAGON_HOUSE, 1.9f, -7.6f, 0xf2d295, "Sign for a visitor", ""},
    [ROOST_LAUNCH] = {DRAGON_HOUSE, 3.6f, -7.6f, 0x89eaf0, "Fly the Weather Round", ""},
    [ROOST_BED + 0] = {DRAGON_HOUSE, -5.2f, -5.0f, 0xffdf91, "Parcel's bed", ""},
    [ROOST_BED + 1] = {DRAGON_HOUSE, 5.2f, -5.0f, 0xffdf91, "Nan Scorch's bed", ""},
    [ROOST_BED + 2] = {DRAGON_HOUSE, -5.2f, 0.0f, 0xffdf91, "Bluebell's bed", ""},
    [ROOST_BED + 3] = {DRAGON_HOUSE, 5.2f, 0.0f, 0xffdf91, "Rusty's bed", ""},
    [ROOST_BED + 4] = {DRAGON_HOUSE, -5.2f, 5.0f, 0xffdf91, "Fizz's bed", ""},
    [ROOST_BED + 5] = {DRAGON_HOUSE, 5.2f, 5.0f, 0xffdf91, "Sleet's bed", ""},
    [LOFT_OUT] = {REED_LOFT, 0, -7.1f, 0xffd66e, "Down to Hop Hill", ""},
    [LOFT_WEST] = {REED_LOFT, -6.1f, 1.9f, 0xd9ac6d, "Raise the left reed", ""},
    [LOFT_MIDDLE] = {REED_LOFT, 0, 1.9f, 0x96d0d8, "Raise the middle reed", ""},
    [LOFT_EAST] = {REED_LOFT, 6.1f, 1.9f, 0xd9ac6d, "Raise the right reed", ""},
    [LOFT_FURL] = {REED_LOFT, 4.5f, -3.2f, 0xe88b75, "Furl  /  Kite keeper", ""},
    [LOFT_ECHO] = {REED_LOFT, 0, 6.1f, 0xffdc80, "Under the arch", ""},
    [LOFT_CHUTE] = {REED_LOFT, -7.4f, 6.5f, 0xd7eafa, "Through to Flannel's", ""},
    [CHUTE_BACK] = {AIRING, -3.6f, -3.9f, 0xd7eafa, "Up to the Reed Loft", ""},
    [LOFT_SCORE] = {REED_LOFT, -3.8f, -4.5f, 0xffdeab, "Read the score", ""},
    [AIRING_OUT] = {AIRING, 0, -4.2f, 0xffd66e, "Fly down to Hop Hill", ""},
    [FLANNEL] = {AIRING, -3.4f, -.3f, 0xdfe9ff, "Flannel  /  Mind the drawers", ""},
    [HANKY] = {AIRING, 3.1f, -2.2f, 0xbfe0ff, "Hanky  /  Only a bit of rain", ""},
    [AIR_DRAWER] = {AIRING, -3.6f, 3, 0xd8dce8, "The first drawer", ""},
    [AIR_DRAWER + 1] = {AIRING, -1.2f, 3, 0xffd66e, "The second drawer", ""},
    [AIR_DRAWER + 2] = {AIRING, 1.2f, 3, 0xffffff, "The third drawer", ""},
    [AIR_DRAWER + 3] = {AIRING, 3.6f, 3, 0x7fb8e6, "The fourth drawer", ""},
    [MUTTER_FOLK] = {HOP_HILL, -5.6f, 1.2f, 0xe8c78a, "Read the storm post", ""},
    [BOOM_BOX] = {AIRING, -4.1f, 1.7f, 0x8f86c8, "The storm in the hatbox", ""},
    [ODDS_DRAWER] = {AIRING, 4.3f, .6f, 0xffa0c8, "Odds and ends", ""},
    [KIND_PICTURE] = {HOP_HILL, -.4f, -6.6f, 0xfff0c0, "Ivi's easel", ""},
    [WARM_RIDE] = {OLD_ROAD, 1, 28.9f, 0xffb070, "Down the old road, with Parcel", ""},
    [WARM_HOME] = {WARM_ROCK, 0, -17.6f, 0xffd66e, "Back to the old post road", ""},
    [PARCEL] = {WARM_ROCK, 2.2f, -13, 0xf0b84a, "Parcel  /  Very sorry they're late", ""},
    [SCORCH] = {WARM_ROCK, -4.7f, 8.6f, 0xff9a5a, "Nan Scorch  /  Teacher", ""},
    [LITTLE_ONES] = {WARM_ROCK, 1.2f, 5.2f, 0xf2cf58, "A very small class", ""},
    [POOL_TAP] = {WARM_ROCK, -7.6f, -6.0f, 0x7fd0e6, "Turn the tap", ""},
    [POOL_TAP + 1] = {WARM_ROCK, -9.4f, 0.4f, 0x7fd0e6, "Turn the tap", ""},
    [POOL_TAP + 2] = {WARM_ROCK, -7.6f, 6.8f, 0x7fd0e6, "Turn the tap", ""},
    [SOAK_STEP] = {WARM_ROCK, -9.7f, 3.5f, 0x9ae6df, "Boots off, toes in", ""},
    [NEST_EGG] = {WARM_ROCK, 7.9f, -7.4f, 0xe8c26c, "An egg that hums", ""},
    [NEST_EGG + 1] = {WARM_ROCK, 10.7f, -3.6f, 0xe8c26c, "An egg with cold feet", ""},
    [NEST_EGG + 2] = {WARM_ROCK, 11.7f, 0.7f, 0xe8c26c, "An egg that likes the sun", ""},
    [NEST_EGG + 3] = {WARM_ROCK, 10.8f, 4.9f, 0xe8c26c, "An egg that's listening", ""},
    [NEST_EGG + 4] = {WARM_ROCK, 8.2f, 8.6f, 0xe8c26c, "An egg that likes company", ""},
    [WARM_EDGE] = {WARM_ROCK, 0, 16.2f, 0x9fdcf0, "See what they're looking at", ""},
    [OFFICE_OUT] = {SORTING_ROOM, 0, -5.2f, 0xffd66e, "Out to Hop Hill", ""},
    [EXPRESS] = {SORTING_ROOM, -2.6f, -.6f, 0xffb27a, "Express  /  The fast ones", ""},
    [SORT_TABLE] = {SORTING_ROOM, 2.7f, -.6f, 0xffe38a, "The sorting table", ""},
    [LETTER_WALL] = {SORTING_ROOM, 4.6f, 2.4f, 0xe8d0b0, "Six old pigeonholes", ""},
    [ROUND_MAP] = {SORTING_ROOM, -3, 2.6f, 0x9fdcf0, "A round table with six dents", ""},
    [ROAD_DOOR] = {SORTING_ROOM, 0, 4.8f, 0xffd27a, "The round door", ""},
    [ROAD_BACK] = {OLD_ROAD, 0, -32.6f, 0xffd66e, "Back to the post office", ""},
    [ROAD_END] = {OLD_ROAD, 0, 31.6f, 0x9fdcf0, "Look a long way off", ""},
    [POST_LAMP] = {OLD_ROAD, 2.6f, -26.0f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 1] = {OLD_ROAD, 5.0f, -19.5f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 2] = {OLD_ROAD, 3.6f, -13.0f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 3] = {OLD_ROAD, -0.6f, -6.5f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 4] = {OLD_ROAD, -3.2f, 0.01f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 5] = {OLD_ROAD, -2.0f, 6.5f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 6] = {OLD_ROAD, 2.0f, 13.0f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 7] = {OLD_ROAD, 5.2f, 19.5f, 0xffd27a, "Puff!", ""},
    [POST_LAMP + 8] = {OLD_ROAD, 3.4f, 26.0f, 0xffd27a, "Puff!", ""},
    [HILL_STILE] = {BACK_YARD, -9.3f, 1.5f, 0x9fdcf0, "Over the stile to Hop Hill", ""},
    [HILL_OUT] = {HOP_HILL, 0, -20.2f, 0xffd66e, "Over the stile, and home", ""},
    [BILLOW] = {HOP_HILL, -3.1f, -12.3f, 0xffb27a, "Auntie Billow  /  Flying teacher", ""},
    [TOP_STEP] = {HOP_HILL, 0, 14.3f, 0xffe38a, "Off the top step!", ""},
    [TALL_POST] = {HOP_HILL, 3.1f, -12.3f, 0xffe38a, "The measuring post", ""},
    [HILL_BOARD] = {HOP_HILL, 1.9f, -16.8f, 0xe8d0b0, "Read the old board", ""},
    [HILL_FIND] = {HOP_HILL, 12, -8.7f, 0xff8f7a, "Send her up  /  Something red", ""},
    [HILL_FIND + 1] = {HOP_HILL, 12.1f, -2, 0xffd25a, "Send her up  /  Some glasses", ""},
    [HILL_FIND + 2] = {HOP_HILL, 10.7f, 5, 0xff8f7a, "Send her out  /  A boot", ""},
    [HILL_FIND + 3] = {HOP_HILL, 11.6f, 12.1f, 0xffc0d8, "Send her up  /  Not a flag", ""},
    [HILL_FIND + 4] = {HOP_HILL, 6.4f, -15.2f, 0xffb0c0, "Send her up  /  A lid", ""},
    [HILL_LAMP] = {HOP_HILL, -8.9f, -9.4f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 1] = {HOP_HILL, -11.3f, -6.4f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 2] = {HOP_HILL, -12.8f, -2.8f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 3] = {HOP_HILL, -13.2f, 1.3f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 4] = {HOP_HILL, -12.8f, 5.4f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 5] = {HOP_HILL, -11.3f, 9.1f, 0xffd27a, "Puff!", ""},
    [HILL_LAMP + 6] = {HOP_HILL, -8.9f, 12.2f, 0xffd27a, "Puff!", ""},
    [DARK_GAP] = {STARLESS, -.8f, 8, 0xb9a8ff, "Go into the dark bit", ""},
    [DARK_OUT] = {DARK_BIT, 0, -19.6f, 0xffe38a, "Out to Nought's", ""},
    [READY_STAR] = {DARK_BIT, 0, -12.4f, 0xffe38a, "Say you're ready", ""},
    [COUNT_STOOL] = {STARLESS, 1.4f, 4.8f, 0xffe38a, "Count", ""},
    [JOIN_STOOL] = {STARLESS, 1.4f, 4.8f, 0xffe38a, "Join up the nine stars", ""},
    [HUSH_SIGN] = {DARK_BIT, -3, 3, 0xffb45e, "Read the sign", ""},
    [SHUSH_FRIEND] = {DARK_BIT, 0, 11.4f, 0xb9a8ff, "The Shush  /  Has a lot to say", ""},
    [HUSH_JAR] = {DARK_BIT, 4.4f, 18.2f, 0xffd66e, "A jar with a lid on", ""},
    [WAYBELL + MAP_HALFWAY] = {HALFWAY, 3.4f, -10.4f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_DRIP] = {DRIP_END, 3.6f, -11.6f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_DAWDLE] = {DAWDLE, 3.6f, -11.6f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_TOPSY] = {TOPSY, 3.6f, -11.6f, 0xffd25a, "The waybell", ""},
    [WAYBELL + MAP_UM] = {UM, 3.6f, -11.6f, 0xffd25a, "The waybell", ""},
    [YEAR_WHEEL] = {FIELD, -37, -26.5f, 0xffc55e, "The wheel on the green", ""},
    [YEAR_CHOCK] = {FIELD, -34.8f, -25.6f, 0xffc55e, "The wedge", ""},
    [FIRST_LEAF + 0] = {WINDMERE, -21, 15, 0xffc64a, "The last leaf that never fell", ""},
    [FIRST_LEAF + 1] = {WINDMERE, -15, 12, 0xffc64a, "Catch the leaf", ""},
    [FIRST_LEAF + 2] = {WINDMERE, -22, 11, 0xffc64a, "Catch the leaf", ""},
    [FIRST_FLAKE] = {SPINE, -25, 6, 0xe6f4ff, "Hold out your hand", ""},
    [FIRST_BUD] = {BELLWATER, -19, 20, 0xffa9c4, "A bud, asleep", ""},
    [BUD_WATER] = {BELLWATER, -15, 28, 0x8fdcf0, "Fill your hands", ""},
    [YEAR_SPOT + 0] = {FIELD, -39.8f, -22, 0xffffff, "Blow the dandelion clock", ""},
    [YEAR_SPOT + 1] = {BELLWATER, -17, 33.6f, 0x8fdcf0, "Put your toes in", ""},
    [YEAR_SPOT + 2] = {FIELD, -41, -27.3f, 0xffa23e, "Jump in the leaves", ""},
    [YEAR_SPOT + 3] = {WINDMERE, -24, 24.5f, 0xc9743a, "Shake the conker tree", ""},
    [YEAR_SPOT + 4] = {FIELD, -41, -22, 0xff7a5a, "Hold out some crumbs", ""},
    [YEAR_SPOT + 5] = {WINDMERE, -15, 6.8f, 0xe6f4ff, "Slide on the puddle", ""},
    [YEAR_SPOT + 6] = {BELLWATER, -17, 33.6f, 0xffd23e, "Count the ducklings", ""},
    [YEAR_SPOT + 7] = {FIELD, -41, -27.3f, 0xffa9c4, "Stand under the blossom", ""},
    [GULLY_GATE] = {SPINE, -17, 61, 0xe96452, "Snaffle Gully   /   Danger", ""},
    [GULLY_OUT] = {GULLY, 0, -21.6f, 0xffd66e, "Out to the White Spine", ""},
    [GULLY_LAMP] = {GULLY, 5, -16.2f, 0xffd06a, "Rest by the lamp", ""},
    [POCKET] = {GULLY, -4.5f, -15.1f, 0xf2c86a, "Pocket  /  Lookout", ""},
    [HEAP] = {GULLY, 0, 20.4f, 0xffc64a, "Look in the heap", ""},
    [MA_STAND] = {GULLY, 6.4f, 18.6f, 0xf2c86a, "Ma Snaffle  /  Washing", ""},
    [GULLY_CHEST] = {GULLY, 16.2f, -1.4f, 0xffc64a, "Look in the sock box", ""},
    [PEG] = {GULLY, -6, 15, 0xffe3a3, "Pull the peg out", ""},
    [PEG + 1] = {GULLY, 6, 15, 0xffe3a3, "Pull the peg out", ""},
    [PEG + 2] = {GULLY, -1.2f, 12.3f, 0xffe3a3, "Pull the peg out", ""},
    [ODD_PLACE + 0] = {FIELD, 32.9f, 1.2f, 0xffd98a, "A very smart boot", ""},
    [ODD_PLACE + 1] = {WINDMERE, -19.1f, 43.5f, 0xffd98a, "A springy molehill", ""},
    [ODD_PLACE + 2] = {BELLWATER, -22, 40.6f, 0xffd98a, "A round black pool", ""},
    [ODD_PLACE + 3] = {SPINE, 16.4f, -6.7f, 0xffd98a, "A cracked rock", ""},
    [ODD_PLACE + 4] = {BLACKROOT, -21.5f, -8.8f, 0xffd98a, "A hollow log with eyes", ""},
    [ODD_PLACE + 5] = {BELLBOUGH, -6.6f, 57.9f, 0xffd98a, "A bouncy root", ""},
    [ODD_PLACE + 6] = {OWLHOLD, -7.9f, -6.6f, 0xffd98a, "A bare white stone", ""},
    [ODD_PLACE + 7] = {MARCH, 20.5f, 16.5f, 0xffd98a, "A post, for waiting at", ""},
    [ODD_PLACE + 8] = {EMBERFALL, 8.3f, 0, 0xffd98a, "A cracked rock", ""},
    [ODD_PLACE + 9] = {UNDERDEEP, -7.5f, -10.3f, 0xffd98a, "A bare white stone", ""},
    [ODD_PLACE + 10] = {GLASS_COAST, 8.2f, -13.6f, 0xffd98a, "A round black pool", ""},
    [ODD_PLACE + 11] = {KINGS_REST, 18.5f, -20.4f, 0xffd98a, "A nervous drain", ""},
    [ODD_PLACE + 12] = {BELLWATER, 9, -19.4f, 0xa9d8f0, "A little cold pool", ""},
    [ODD_PLACE + 13] = {SPINE, 48.6f, 19, 0xa9d8f0, "A little cold pool", ""},
    [ODD_PLACE + 14] = {MARCH, -31.3f, 13.5f, 0xa9d8f0, "A little cold pool", ""},
    [ODD_PLACE + 15] = {WINDMERE, 25.3f, 1.3f, 0xffc6d8, "A blank old stone", ""},
    [ODD_PLACE + 16] = {OWLHOLD, -8, 10.4f, 0xffc6d8, "A blank old stone", ""},
    [ODD_PLACE + 17] = {FIELD, -27.3f, 3.3f, 0xffc6d8, "A blank old stone", ""},
    [ODD_PLACE + 18] = {FIELD, -60.7f, 18.3f, 0xffb45c, "A rock that says COLD", ""},
    [ODD_PLACE + 19] = {BLACKROOT, 17.8f, 52.7f, 0xffb45c, "A rock that says WARMER", ""},
    [ODD_PLACE + 20] = {EMBERFALL, 5.3f, -15.3f, 0xffb45c, "A rock that says HOT", ""},
    [ODD_PLACE + 21] = {GLASS_COAST, -10.5f, 2.6f, 0xc9b6ff, "A little cold pool", ""},
    [ODD_PLACE + 22] = {KINGS_REST, -4.6f, -5.6f, 0xc9b6ff, "A blank old stone", ""},
    [ODD_PLACE + 23] = {FIELD, 59.7f, 17.2f, 0xc9b6ff, "A rock with a dent in it", ""},
    [KEEPING + 0] = {FIELD, 13, 22.7f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 1] = {WINDMERE, -16, 1.1f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 2] = {BELLWATER, 44, 24.1f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 3] = {SPINE, -8.5f, 60, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 4] = {BLACKROOT, 23.6f, -12.4f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 5] = {BELLBOUGH, 31.7f, -1.9f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 6] = {MARCH, -5.5f, -5.8f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 7] = {GLASS_COAST, -20, -8.3f, 0xffd25a, "A small lost bell", ""},
    [KEEPING + 8] = {FIELD, -49.5f, -.6f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 9] = {WINDMERE, 43.6f, 28.5f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 10] = {BELLWATER, -32.5f, 3.1f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 11] = {SPINE, -19.7f, 5.9f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 12] = {BELLBOUGH, -27.4f, -1, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 13] = {EMBERFALL, 8.9f, 16.7f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 14] = {UNDERDEEP, 16.2f, -15.8f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 15] = {KINGS_REST, -9, 16.5f, 0xff9a7a, "An odd sock", ""},
    [KEEPING + 16] = {FIELD, 36.4f, 22.7f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 17] = {WINDMERE, 9.6f, 63.2f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 18] = {BLACKROOT, 48.8f, 14.9f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 19] = {OWLHOLD, 4.9f, -.1f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 20] = {MARCH, -14.6f, 39.3f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 21] = {EMBERFALL, -12.3f, -15.4f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 22] = {GLASS_COAST, -9.2f, -15.2f, 0x9be0c8, "A painted stone", ""},
    [KEEPING + 23] = {KINGS_REST, -11.9f, .5f, 0x9be0c8, "A painted stone", ""},
    [CELLAR_HATCH] = {HOME, -2.7f, -2.9f, 0xffc55e, "Down under the rug", ""},
    [CELLAR_OUT] = {TREASURE_HALL, 0, -10.1f, 0xffc55e, "Up to the cottage", ""},
    [ARM_ARCH + 0] = {TREASURE_HALL, -7.5f, 9.2f, 0xffd66e, "The sword arch", ""},
    [ARM_ARCH + 1] = {TREASURE_HALL, -2.5f, 9.2f, 0xffd66e, "The bow arch", ""},
    [ARM_ARCH + 2] = {TREASURE_HALL, 2.5f, 9.2f, 0xffd66e, "The staff arch", ""},
    [ARM_ARCH + 3] = {TREASURE_HALL, 7.5f, 9.2f, 0xffd66e, "The maul arch", ""},
    [PLINTH + 0] = {TREASURE_HALL, -8.6f, -4.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 1] = {TREASURE_HALL, -5.2f, -4.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 2] = {TREASURE_HALL, 5.2f, -4.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 3] = {TREASURE_HALL, 8.6f, -4.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 4] = {TREASURE_HALL, -8.6f, -.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 5] = {TREASURE_HALL, -5.2f, -.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 6] = {TREASURE_HALL, 5.2f, -.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 7] = {TREASURE_HALL, 8.6f, -.2f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 8] = {TREASURE_HALL, -8.6f, 3.8f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 9] = {TREASURE_HALL, -5.2f, 3.8f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 10] = {TREASURE_HALL, 5.2f, 3.8f, 0xffe3a3, "An empty stand", ""},
    [PLINTH + 11] = {TREASURE_HALL, 8.6f, 3.8f, 0xffe3a3, "An empty stand", ""},
    [SET_WALL] = {TREASURE_HALL, -11, -.2f, 0xffd25a, "The bell tree", ""},
    [SET_WALL + 1] = {TREASURE_HALL, 11, -.2f, 0xff9a7a, "The sock line", ""},
    [SET_WALL + 2] = {TREASURE_HALL, 0, -2.7f, 0x9be0c8, "The fountain", ""},
    [VELVET_MOLE] = {TREASURE_HALL, 3.6f, -7.6f, 0xd8b8ff, "Velvet  /  Keeper of the cellar", ""},
    [CELLAR_GUEST] = {TREASURE_HALL, -4, -7.4f, 0xffc8a0, "A visitor", ""},
    [IZZY_BARR] = {FIELD, -37, -30, 0xffd23e, "Izzy Barr  /  Weather", ""},
    [WEATHER_HEN] = {FIELD, -35.1f, -29.5f, 0xffd23e, "Ask Barometer", ""},
    [SNOW_HEAP] = {FIELD, -39.5f, -31.6f, 0xe6f4ff, "Roll a snowball", ""},
    [BIG_DOOR] = {HOME, 4.35f, 3.35f, 0xffc55e, "Into the big room", ""},
    [BIG_OUT] = {BIG_ROOM, -7.2f, -4.2f, 0xffc55e, "Back to the cottage", ""},
    [YARD_DOOR] = {BIG_ROOM, 7.2f, -2.3f, 0xffc55e, "Out to the yard", ""},
    [YARD_OUT] = {BACK_YARD, 0, -9.1f, 0xffc55e, "Back indoors", ""},
    [SNUG_DOOR] = {BIG_ROOM, 0, -5.8f, 0xffc55e, "Pull the red book", ""},
    [SNUG_OUT] = {SNUG, 0, -4.2f, 0xffc55e, "Back to the big room", ""},
    [SNUG_FIRE] = {SNUG, 0, 3.4f, 0xff9a4e, "The fire", ""},
    [SNUG_CHAIR] = {SNUG, 2, 1.7f, 0xffcb77, "Sit by the fire", ""},
    [SNUG_TABLE] = {SNUG, 3.3f, -1.7f, 0x8fdcc8, "Sit at the table and play", ""},
    [SNUG_BOOK] = {SNUG, -3.7f, -2.9f, 0xc9a8ff, "The book of colors", ""},
    [SNUG_GUEST] = {SNUG, -2, 1.7f, 0xffc8a0, "Whoever's come round", ""},
    [STELLUM] = {BIG_ROOM, -2.75f, 2.75f, 0x5fb4ff, "Stellum", ""},
    [NUT_JAR] = {BIG_ROOM, 2.2f, 4.5f, 0xffd25a, "A nut for Stellum", ""},
    [STEP_UP] = {BIG_ROOM, -4.6f, 2.6f, 0x5fb4ff, "Step up, Stellum!", ""},
    [CLAUDE] = {BIG_ROOM, 0, .2f, 0xffb27a, "Claude", ""},
    [CAT_BRUSH] = {BIG_ROOM, 3, -5.2f, 0xffb27a, "Brush Claude", ""},
    [SASHA] = {BACK_YARD, 4, 3.4f, 0xe8d0b0, "Sasha", ""},
    [DOG_BOWL] = {BACK_YARD, 3.8f, -5.2f, 0xffa65a, "Fill Sasha's bowl", ""},
    [DOG_BALL] = {BACK_YARD, -3, -5.2f, 0xff6f5a, "Throw the ball", ""},
    [DOG_LEAD] = {BACK_YARD, -5.6f, -8.6f, 0xe8d0b0, "Walkies, Sasha!", ""},
    [ANDARNA] = {GLASS_COAST, -5.5f, -3, 0xffd23e, "Andarna", ""},
    [STIR_POT] = {BIG_ROOM, -6.2f, 1.9f, 0xff9a4e, "Cook something", ""},
    [SHOW_JUDGE] = {FIELD, -3.1f, -28.3f, 0xffd23e, "The judge  /  Muddy Show", ""},
    [SHOW_BENCH] = {FIELD, -8.4f, -27.65f, 0x8fce78, "Things that grew", ""},
    [SHOW_BENCH + 1] = {FIELD, -6.4f, -27.65f, 0x6cceff, "Things that swim", ""},
    [SHOW_BENCH + 2] = {FIELD, -4.4f, -27.65f, 0xff9a4e, "Things for supper", ""},
    [FATHOM] = {FIELD, -14.4f, 22.6f, 0xffd23e, "Fathom  /  Fishing", ""},
    [FISH_SPOT] = {BELLWATER, 5.6f, -6, 0x6cceff, "Fish below the mill", ""},
    [FISH_SPOT + 1] = {FIELD, 0, -541.6f, 0x6cceff, "Fish off the beach", ""},
    [FISH_SPOT + 2] = {SPINE, -15.4f, 30, 0x6cceff, "Fish through the ice", ""},
    [FISH_SPOT + 3] = {EMBERFALL, -11.2f, 5.6f, 0x6cceff, "Fish in the hot spring", ""},
    [FISH_SPOT + 4] = {UNDERDEEP, -5.9f, 2.4f, 0x6cceff, "Fish in the quiet lake", ""},
    [FISH_SPOT + 5] = {GLASS_COAST, 9.8f, 1.2f, 0x6cceff, "Fish off the Glass Coast", ""},
    [FISH_TANK] = {BIG_ROOM, -2.6f, -5.1f, 0x6cceff, "The fish tank", ""},
    [WEATHER_SEAT] = {FIELD, -37.4f, -34.2f, 0xffd98a, "Sit and wait for weather", ""},
    [MUSIC_BOX] = {TREASURE_HALL, 0, 6.4f, 0xffd25a, "Wind the musical box", ""},
    [BURDOCK] = {FIELD, 21.4f, -33.8f, 0xb8d86a, "Burdock  /  Muddy Knees Club", ""},
    [PLOT] = {FIELD, 18.6f, -38.2f, 0xb8d86a, "An empty bed", ""},
    [PLOT + 1] = {FIELD, 21.2f, -38.2f, 0xb8d86a, "An empty bed", ""},
    [PLOT + 2] = {FIELD, 23.8f, -38.2f, 0xb8d86a, "An empty bed", ""},
    [PLOT + 3] = {FIELD, 26.4f, -38.2f, 0xb8d86a, "An empty bed", ""},
    [SEAM_ROCK] = {FIELD, 28.4f, -34.4f, 0x9fd8e8, "Knock on the rock", ""},
    [SEAM_ROCK + 1] = {FIELD, 14, 34, 0x9fd8e8, "Knock on the rock", ""},
    [SEAM_ROCK + 2] = {WINDMERE, 24, -6, 0x9fd8e8, "Knock on the rock", ""},
    [SEAM_ROCK + 3] = {BELLWATER, 21, 33, 0x9fd8e8, "Knock on the rock", ""},
    [SEAM_ROCK + 4] = {SPINE, -24, 45, 0x9fd8e8, "Knock on the rock", ""},
    [SEAM_ROCK + 5] = {BLACKROOT, 15, 41, 0x9fd8e8, "Knock on the rock", ""},
    [SPOOR] = {FIELD, -12, -28, 0xf3dc9a, "Somebody's feet", ""},
    [SPOOR + 1] = {BELLWATER, -18, -6, 0xf3dc9a, "Somebody's feet", ""},
    [SPOOR + 2] = {WINDMERE, 12, -3, 0xf3dc9a, "Somebody's feet", ""},
    [SPOOR + 3] = {SPINE, -11, -17, 0xf3dc9a, "Somebody's feet", ""},
    [SPOOR + 4] = {BLACKROOT, 8, 21, 0xf3dc9a, "ENORMOUS feet", ""},
    [SNOWDROP] = {BAD_WINTER, 0, 13.6f, 0xd8f4e0, "Look at the snowdrop", ""},
    [WARDEN_BOARD] = {OWLHOLD, -8.8f, 2.8f, 0xffdc72, "Wardens' board   /   Work", ""},
    [TRACK_HALL] = {OWLHOLD, 6.4f, 9.2f, 0xa8d4e8, "Look at the wet prints", ""},
    [TRACK_POST] = {BELLBOUGH, 32.2f, 18.6f, 0xc99a5c, "Look at the prints", ""},
    [TRACK_TURN] = {BELLBOUGH, 45, 17.4f, 0xc99a5c, "Look at the prints", ""},
    [TRACK_ROW] = {MARCH, -38.4f, 17, 0xa8d4e8, "Look at the prints", ""},
    [TRACK_STAIR] = {MARCH, -2.2f, 1, 0xa8d4e8, "Look at the wet prints", ""},
    [HOLT] = {MARCH, -10.4f, -17.8f, 0xffcf72, "Look under the slipway", ""},
    [QUAY_LINE] = {MARCH, -19, 50.6f, 0x7fcbff, "Fish off the quay", ""},
    [STEP_LINE] = {MARCH, 33, -10.6f, 0x7fcbff, "Fish by the red steps", ""},
    [MARCH_OUT] = {MARCH, -50.5f, 16, 0xffc55e, "Back to Owlhold", ""},
    [BIG_WOLF] = {BELLBOUGH, 39.4f, 17.5f, 0xffd66e, "Say hello to the wolf", ""},
    [FORGE_STRAP] = {SHIELD_FORGE, -5.17f, -1.82f, 0xffb74d, "Lift the loose shield", ""},
    [HALL_LINING] = {GREAT_HALL, -7.68f, 5.62f, 0xffcc63, "Search the banner hem", ""},
    [SIEVE] = {TIDE_GLASS, 10.29f, 7.04f, 0x7afffa, "Sift the basin", ""},
    [CHIMNEY_SHELF] = {EMBER_RISE, -5.41f, -15.91f, 0xffb376, "Pull the soot drawer", ""},
    [FERRY_PURSE] = {HOURWELL, 11.48f, 8.31f, 0xffca74, "Unroll the fare pouch", ""},
    [LOCK_BOX] = {UNDERFAIR, -10.61f, 4.27f, 0x75f4cd, "Check the float", ""},
    [NIGHT_SHUTTER] = {HOURWELL, -12.07f, -6, 0xffcd79, "Look behind the shutter", ""},
    [NIGHT_EXIT] = {NIGHT_ROOM, 0, -13.1f, 0xffcc87, "Return to the well", ""},
    [LOST_PLANS] = {NIGHT_ROOM, -6, -4, 0x9cedff, "Read the ribbon book", ""},
    [NIGHT_PRESS] = {NIGHT_ROOM, 0, 6.5f, 0xffcc72, "Visit the night press", ""},
    [WATER_SIGHT] = {TIDE_GLASS, -10, 10, 0x99faff, "Look above the water", ""},
    [FIRE_SIGHT] = {EMBER_RISE, -10, 12.6f, 0xffac75, "Look through the smoke", ""},
    [POST_SIGHT] = {POST_LOFT, 7, 4.8f, 0xe6b1ff, "Look between the shelves", ""},
    [BASS_ROOT] = {BLACKROOT, -24, 23.5f, 0xffce78, "Tap the low root", ""},
    [TREBLE_ROOT] = {BLACKROOT, -19.8f, 23, 0xb6fff9, "Tap the high root", ""},
    [COPPER_BAND] = {BLACKROOT, -15, 41, 0xffab67, "Read the copper band", ""},
    [BREAD_ROOT] = {BLACKROOT, -20, 70, 0xffe297, "Listen to the hollow", ""},
    [HOBB] = {FIELD, -5.84f, -19.85f, 0xc36732, "Hobb  /  Carter", ""},
    [AMBER_WAGON] = {FIELD, -9.02f, -20.79f, 0xffbf60, "Look under the cart", ""},
    [HOOF_CHALK] = {FIELD, -37.3f, -49.6f, 0xffbf60, "A chalk beetle", ""},
    [FERRY_BOOTS] = {FIELD, -95.5f, -25.3f, 0xffbf60, "Boots in the mud", ""},
    [TOLL_STAIR] = {FIELD, -162, -40, 0xffbf60, "West Weighhouse", ""},
    [BARGE_STAIR] = {FIELD, -204.5f, -19.8f, 0xffbf60, "Barge hatch", ""},
    [FAIR_OUT] = {UNDERFAIR, 0, -16.55f, 0xffb34d, "Up to the road", ""},
    [BOAT_OUT] = {UNDERFAIR, -13.56f, -7.25f, 0xffb34d, "Up to the barge", ""},
    [FAIRE_VOICE] = {UNDERFAIR, 0, -4.95f, 0xffcc62, "Call across the water", ""},
    [FREIGHT_1] = {UNDERFAIR, -10, -11, 0xffcc62, "1   Spool", ""},
    [FREIGHT_2] = {UNDERFAIR, -6, -11, 0xffcc62, "2   Tea", ""},
    [FREIGHT_3] = {UNDERFAIR, -2, -11, 0xffcc62, "3   Apples", ""},
    [FREIGHT_4] = {UNDERFAIR, 2, -11, 0xffcc62, "4   Honey", ""},
    [FREIGHT_5] = {UNDERFAIR, 6, -11, 0xffcc62, "5   Cloth", ""},
    [FREIGHT_6] = {UNDERFAIR, 10, -11, 0xffcc62, "6   Gear", ""},
    [SHORT_PAN] = {UNDERFAIR, -5, -4.5f, 0xffbe4d, "West basket", ""},
    [LONG_PAN] = {UNDERFAIR, 5, -4.5f, 0x88ece5, "East basket", ""},
    [IRIS_WAIN] = {FIELD, -11.9f, -16.67f, 0x1c7985, "Iris  /  Rope maker", ""},
    [PENNY] = {UNDERFAIR, -3.7f, 8, 0xffda72, "Penny  /  Lamp beetle", ""},
    [TOLL_RULE] = {UNDERFAIR, 6.8f, 12.4f, 0xffdf87, "Read the brass rule", ""},
    [DIAL_RETURN] = {MERIDIAN, 0, -17.56f, 0xffd86a, "Return to the sky wheel", ""},
    [WING_TRACT] = {MERIDIAN, -5.4f, -13.2f, 0xddffff, "Read the astronomer's notes", ""},
    [MOON_SOCKET] = {MERIDIAN, -8.5f, -3, 0x8cffff, "West moon", ""},
    [STAR_SOCKET] = {MERIDIAN, 8.5f, -3, 0x8cffff, "East star", ""},
    [SUN_SOCKET] = {MERIDIAN, 0, 10.5f, 0x8cffff, "North sun", ""},
    [WELL_GATE] = {MERIDIAN, 0, 17.56f, 0xffda62, "Descend to the well", ""},
    [WELL_RETURN] = {HOURWELL, 0, -14.32f, 0xffd86a, "Back to the Noon Cage", ""},
    [RELIEF_BELL] = {HOURWELL, -6, .5f, 0x78ffed, "Listen at the barley bell", ""},
    [SUMMON_BELL] = {HOURWELL, 6, .5f, 0xff9c76, "Listen at the palace bell", ""},
    [WING_SIGNAL] = {HOURWELL, -4, 10.3f, 0x79efec, "Look at the wing lever", ""},
    [HORN_SIGNAL] = {HOURWELL, 4, 10.3f, 0xffc864, "Look at the horn lever", ""},
    [WELL_LIFT] = {HOURWELL, 12.07f, -6, 0xffd86a, "Lift to the court", ""},
    [COURT_LIFT] = {FIELD, 448, -43, 0xffd86a, "Lift to the well", ""},
    [SKY_STAIRS] = {ORRERY, 0, -16, 0xffda64, "Up to the great hall", ""},
    [SKY_WEST] = {ORRERY, -14.3f, -4, 0x89efff, "To the Cistern of Stars", ""},
    [SKY_EAST] = {ORRERY, 14.3f, -4, 0xff9962, "To the Lamplighter's Run", ""},
    [SKY_DIAL] = {ORRERY, 0, 12.6f, 0xffdd69, "Read the sky wheel", ""},
    [SKY_LOG] = {ORRERY, -5, -10, 0xfef6cb, "Read the star chart", ""},
    [TIDE_OUT] = {TIDE_GLASS, 13.2f, -10.1f, 0xffda64, "To the Hanging Sky", ""},
    [TIDE_HATCH] = {TIDE_GLASS, 0, 14.4f, 0x89efff, "Follow the post chute", ""},
    [TIDE_ROW] = {TIDE_GLASS, -8.4f, 1, 0x89efff, "Slide the west light", ""},
    [TIDE_COLUMN] = {TIDE_GLASS, 0, -7.25f, 0xffcd5c, "Slide the south light", ""},
    [TIDE_TABLE] = {TIDE_GLASS, 6, -9.8f, 0x96ffeb, "Read the tide table", ""},
    [GLASS_STEP] = {TIDE_GLASS, 5, -1.5f, 0xffeda5, "Examine the diamond", ""},
    [WAVE_STEP] = {TIDE_GLASS, -2.5f, 6, 0x93ffff, "Examine the wave", ""},
    [RISE_OUT] = {EMBER_RISE, -13.2f, -11, 0xffda64, "To the Hanging Sky", ""},
    [RISE_HATCH] = {EMBER_RISE, 0, 16, 0x89efff, "Follow the post chute", ""},
    [RISE_ANVIL] = {EMBER_RISE, -6, -7.5f, 0xffbd61, "Press the bellows", ""},
    [RISE_SPARK] = {EMBER_RISE, 6, -7.5f, 0xffda64, "Take a live coal", ""},
    [RISE_WICK] = {EMBER_RISE, 6, 11.8f, 0xffbf61, "Light the great wick", ""},
    [RISE_WIND] = {EMBER_RISE, -6, 11.8f, 0x81faff, "Turn the windlass", ""},
    [LOFT_LEFT] = {POST_LOFT, -10.6f, -6, 0x89efff, "To the Cistern of Stars", ""},
    [LOFT_RIGHT] = {POST_LOFT, 10.6f, -6, 0xff9962, "To the Lamplighter's Run", ""},
    [LOFT_LADDER] = {POST_LOFT, 0, 13.1f, 0xffda64, "Climb the mail ladder", ""},
    [LOFT_CRADLE] = {POST_LOFT, -4, 5, 0xffc06b, "Open a rider's satchel", ""},
    [CART_HIGH] = {FIELD, 452, -70, 0xe89a45, "Brake cart   /   South gate", ""},
    [CART_MID] = {FIELD, 337.74f, -107.4f, 0xe89a45, "Brake cart   /   The birches", ""},
    [CART_LOW] = {FIELD, 83.5f, -72, 0xe89a45, "Brake cart   /   Gannet Farm", ""},
    [NOTICEBOARD] = {FIELD, -1.36f, 1, 0xffdc72, "Bell board   /   Leads + work", ""},
    [KEEPER] = {FIELD, .7, -2, 0x356885, "Orrin  /  Bellkeeper",
                "That bell has no clapper. I buried it myself. Ask Talla for a blade. Something "
                "crossed the north bridge."},
    [SMITH] = {FIELD, 7, 1, 0xa3432d, "Talla  /  Smith",
               "Sword, bow and spark staff. All three fold into that cuff! Tap Left or Right. "
               "Follow the blue prints north."},
    [INNKEEPER] = {FIELD, -8, 0, 0xb7903e, "Marn  /  Innkeeper",
                   "My kettle is always hot. Bring two starblooms inside and brew some tea. Down "
                   "takes a sip."},
    [TRADER] = {FIELD, 5, -8, 0x764c94, "Vico  /  Road merchant",
                "A road grew in the night! Now I can sell fish up north. Bring me a trout and I'll "
                "pay four coins."},
    [SHEPHERD] = {FIELD, -3, 19, 0x558651, "Len  /  Shepherd",
                  "Three lost lambs, all back at dawn. They smell of smoke and honey. Find me a "
                  "starbloom to settle them."},
    [PIP] = {FIELD, -4, -14, 0xd2772e, "Pip  /  Apprentice",
             "I saw blue sparks in the tower! Want a lesson? Open Pause and choose Field notes."},
    [SAGE] = {FIELD, 4, 16, 0x6c5799, "Una  /  Scholar",
              "The old clocks start at night. Moon first, then one last star. Only then does the "
              "sun rise."},
    [GUARD] = {FIELD, 2, 22, 0x406984, "Fen  /  Guard",
               "See the two banners on the red house? Climb the stairs to practice with "
               "the Captain. Her gloves are full of feathers."},
    [HEALER] = {FIELD, -6, 10, 0x358574, "Ivi  /  Healer",
                "There. As good as new. My family kept a lamp lit through three hundred winters. I "
                "planted a pear tree."},
    [STRANGER] = {FIELD, -9, 42, 0x463456, "Veil  /  Wayfarer",
                  "A crown is a circle. A lock is a circle too. Which do you think they left under "
                  "the capital?"},
    [TRACK] = {FIELD, 0, 33, 0x68faff, "Glass tracks",
               "Warm hoofprints under blue glass. A chip out of one toe. A brass link with two little cuts "
               "in it. The trail runs from the watchtower over the bridge."},
    [TOWER] = {FIELD, 8, 63.6f, 0xffdf84, "Descend the watchtower", ""},
    [CHEST] = {FIELD, -15, 48, 0xffb632, "Open river chest", ""},
    [DOOR] = {FIELD, -12, .8f, 0xffcf62, "Enter the Copper Kettle", ""},
    [COTTAGE] = {FIELD, 10, -16, 0x99fadd, "Hillside cottage", ""},
    [FISH] = {FIELD, -6, 23.6, 0x6cceff, "Cast a line", ""},
    [HERB1] = {FIELD, 4, -18, 0x8bffff, "Gather starbloom", ""},
    [HERB2] = {FIELD, -6, -4, 0x8bffff, "Gather starbloom", ""},
    [HERB3] = {FIELD, -14, 17, 0x8bffff, "Gather starbloom", ""},
    [HERB4] = {FIELD, -4, 56, 0x8bffff, "Gather starbloom", ""},
    [GARDEN] = {FIELD, 5, -15, 0xcafb65, "Kitchen garden", ""},
    [SUN] = {VAULT, 4, -3, 0xffa94e, "Sun stone", ""},
    [MOON] = {VAULT, -4, -3, 0xb3c9ff, "Moon stone", ""},
    [STAR] = {VAULT, 0, 0, 0x50ffee, "Star stone", ""},
    [NEST] = {VAULT, 0, 11, 0x62ffee, "The humming nest", ""},
    [EXIT] = {VAULT, 0, -13, 0xffe98a, "Climb to daylight", ""},
    [HEARTH] = {INN, 0, 3, 0xff9955, "Cook at the hearth", ""},
    [BED] = {HOME, -3, 2, 0xffb981, "Sleep until dawn", ""},
    [RETURN] = {INN, 0, -4, 0xffdf99, "Back to Brindlewick", ""},
    [STORE] = {HOME, 3, 2, 0x8beffe, "Cottage pantry", ""},
    [LEAVE] = {HOME, 0, -4, 0xffdf99, "Back to Brindlewick", ""},
    [LOOM] = {HOME, 0, 4, 0xffca55, "Loom   /   Rugs, colors, clothes", ""},
    [BURROW] = {FIELD, -10, 21, 0xe79a55, "Reed the rabbit", ""},
    [LANTERN] = {FIELD, -21, 19, 0xff994e, "The flood lantern", ""},
    [HIVE1] = {FIELD, -16.5f, -7.6f, 0xffc74c, "Collect honeycomb", ""},
    [HIVE2] = {FIELD, 13, 15, 0xffc74c, "Collect honeycomb", ""},
    [GLASS1] = {FIELD, -13, 38, 0x63efff, "Mine sky glass", ""},
    [GLASS2] = {FIELD, 17, 52, 0x63efff, "Mine sky glass", ""},
    [HUSH_UP] = {HUSH, 0, -14, 0xffec91, "Up to Hearthvale", ""},
    [WATER_WAY] = {HUSH, -10, 0, 0x73fffa, "West to Singing Rill", ""},
    [LIGHT_WAY] = {HUSH, 10, 0, 0xffba46, "East to the archive", ""},
    [SEAL] = {HUSH, 0, 14, 0xffffff, "Door to Cradle Hall", ""},
    [WELL] = {HUSH, 0, -3.16f, 0xffdb8e, "The listening well",
              "Water on my left. Light on my right. Turn them both and I shall sing. Beneath my "
              "song, the youngest sleeps."},
    [RILL_BACK] = {RILL, 0, -14, 0xffdd76, "Back to the well", ""},
    [VALVE] = {RILL, 0, 12.5f, 0x8efbee, "Turn the tide wheel", ""},
    [ARCHIVE_BACK] = {ARCHIVE, 0, -13, 0xffdd76, "Back to the well", ""},
    [MIRROR_A] = {ARCHIVE, -6, -6, 0xffcd80, "Turn the heron mirror", ""},
    [MIRROR_B] = {ARCHIVE, -6, 6, 0xffcd80, "Turn the fox mirror", ""},
    [MIRROR_C] = {ARCHIVE, 6, 6, 0xffcd80, "Turn the stag mirror", ""},
    [MIRROR_D] = {ARCHIVE, 6, 0, 0xffcd80, "Turn the hare mirror", ""},
    [MIRROR_E] = {ARCHIVE, 0, 0, 0xffcd80, "Turn the moth mirror", ""},
    [LENS] = {ARCHIVE, 0, 12.3f, 0xffd985, "Wake the amber lens", ""},
    [MEMORY] = {ARCHIVE, 6, -9.9f, 0x7defff, "Last page of a log",
                "Day 1. We took the sun away. By noon the thing under the mountain had stopped "
                "moving. I miss the sound of bees."},
    [TALLY] = {RILL, -6, 11.7f, 0x7defff, "Marks on the wall",
               "A height chart. The name above each mark is Cinder. The last line stands taller "
               "than the door. How big was this child?"},
    [CHIMES] = {FIELD, -3, -.58f, 0xffce8c, "Brindlewick bell",
                "Four empty hooks. Someone has carved little arrows on them. Pip might know what "
                "was here."},
    [WEST_ROAD] = {FIELD, -48, 12, 0xfbe896, "West to Windmere", ""},
    [EAST_ROAD] = {FIELD, 48, 12, 0x9eefff, "East to Bellwater Falls", ""},
    [WIND_BACK] = {WINDMERE, 48, 12, 0xffc066, "East to Brindlewick", ""},
    [FALLS_BACK] = {BELLWATER, -48, 12, 0xffc066, "West to Brindlewick", ""},
    [WHITE_MILL] = {WINDMERE, -16, 16.13f, 0xffd681, "The white windmill",
                    "Grain from a hundred harvests sleeps here, one jar from each. The first loaf "
                    "of summer is always for the birds."},
    [HONEY_ORCHARD] = {WINDMERE, 12, 26, 0xffc674, "Orchard honeycomb", ""},
    [WISH_POOL] = {WINDMERE, -10, -18.38f, 0x89f3ff, "Fish at a wishing pool", ""},
    [HERON_RISE] = {WINDMERE, 0, 62, 0xdefc8f, "A stone heron",
                    "For the first time in three hundred years, the heron casts a shadow. A real "
                    "sundial. Someone on this hill always believed."},
    [PADDLE_HOUSE] = {BELLWATER, 9, 22.94f, 0x9fffee, "Bellwater mill",
                      "A wheel turns on the river. Scratches on the wall show the opposite "
                      "direction. Something once made the water climb."},
    [GLASS_BANK] = {BELLWATER, 15, 49, 0xa2ffe6, "Vein of sky glass", ""},
    [FOAM_SHELF] = {BELLWATER, -8, 58.5f, 0xb5fffa, "Listen to the falls",
                    "The waterfall is louder here. Beneath the rush you hear five voices counting "
                    "backwards. They never say one."},
    [DRY_FORD] = {BELLWATER, -25, -14.5f, 0xa8ffef, "Search a dry streambed", ""},
    [AMA] = {WINDMERE, 5.83f, 17, 0x398463, "Ama the orchard keeper",
             "The sun surprised Rowan on his mail round. He hid in my trees. Bring him one of each "
             "apple, red, gold and green."},
    [ROWAN] = {WINDMERE, -3, 24, 0xcb7845, "Rowan the sunhart",
               "His bag is full of letters. He sniffs your pockets. Hungry? Ask the orchard keeper "
               "by the road."},
    [APPLE_RED] = {WINDMERE, 15, 18.61f, 0xec4739, "Red apple", ""},
    [APPLE_GOLD] = {WINDMERE, 23.42f, 26, 0xffc32e, "Golden apple", ""},
    [APPLE_GREEN] = {WINDMERE, 16.56f, 32, 0x98e72f, "Green apple", ""},
    [ORLA] = {BELLWATER, 14.33f, 19.16f, 0x25658a, "Orla  /  Millwright",
              "Pipes on both banks once fed the wheel from below. Open the two cisterns and meet "
              "me by the mill."},
    [WEST_CISTERN] = {BELLWATER, -8.04f, 27, 0x86ecef, "West cistern",
                      "The copper pipe hums in tune with the waterwheel."},
    [EAST_CISTERN] = {BELLWATER, 15.38f, 39.7f, 0xffc672, "East cistern",
                      "Two streams twist together. The wheel turns a little faster."},
    [TIDE_DOOR] = {BELLWATER, 0, 58.92f, 0x99edff, "The Counting House",
                   "Five dents surround a lock. Someone on the bank is counting."},
    [TIDE_STAIR] = {LEDGER, 0, -13.3f, 0xffc458, "Up to Bellwater", ""},
    [NIM] = {LEDGER, -2.11f, -2.2f, 0x863d79, "Nim  /  Last counter",
             "We owe five hours of dawn. Put five weights on the two bells, one for each hour. The "
             "glass bell gets one more than the iron."},
    [WEST_DOCK] = {LEDGER, -3.8f, 0, 0xffcb5b, "Sail to the iron bell", ""},
    [EAST_DOCK] = {LEDGER, 3.8f, 0, 0x9ae6ff, "Sail to the glass bell", ""},
    [NORTH_DOCK] = {LEDGER, 0, 3.86f, 0xffeda2, "Sail to the crown", ""},
    [IRON_DOCK] = {LEDGER, -8.81f, 0, 0xffcb5b, "Sail to the square", ""},
    [GLASS_DOCK] = {LEDGER, 8.81f, 0, 0x9ae6ff, "Sail to the square", ""},
    [SKY_DOCK] = {LEDGER, 0, 8.81f, 0xffeda2, "Sail to the square", ""},
    [WEST_BELL] = {LEDGER, -12.45f, 0, 0xffcb5b, "Add an iron weight", ""},
    [EAST_BELL] = {LEDGER, 12.45f, 0, 0x9ae6ff, "Add a glass weight", ""},
    [COUNTER] = {LEDGER, 0, .29f, 0xffde83, "Weigh the hours", ""},
    [DIADEM] = {LEDGER, 0, 12.6f, 0xfff297, "The borrowed crown",
                "Five little dents in the velvet. Each kept a different shape."},
    [NORTH_ARCH] = {WINDMERE, 0, 72, 0xadf3ff, "North to the White Spine", ""},
    [SOUTH_ARCH] = {SPINE, 0, -24, 0xffcb87, "South to Windmere", ""},
    [YARA] = {SPINE, -3, -9, 0xda4127, "Yara  /  Rope maker",
              "Rime went to sleep on the east bank. Now her three little suns are stuck out on the "
              "ice. Borrow my skates at the pier."},
    [SKATES] = {SPINE, 0, 11.373f, 0xffc95e, "Yara's skates",
                "Two pairs of bone skates. One small enough for a mouse."},
    [RIME] = {SPINE, 24, 39, 0x98f7ff, "Rime",
              "A long white dragon sleeps here. A bell like Orrin's hangs from her ear. Three "
              "empty cups run down her harness."},
    [AERIE] = {SPINE, 0, 61, 0xffdd81, "Sanctuary of the Wind",
               "Here we kept the first fire. It was a gift. The emperor made it a tax."},
    [GONG] = {SPINE, -33, 30, 0xf8a977, "The signal gong",
              "In a whiteout, ring twice. A dragon will hear."},
    [WIND_SHELTER] = {SPINE, 25, 1, 0xffe0a8, "Rest by the stove",
                      "Someone has left a pair of tiny, knitted wings to dry here."},
    [WATCH_DOOR] = {FIELD, 17, 13.24f, 0xf7c463, "Climb to the High Watch", ""},
    [WATCH_EXIT] = {TRAINING, 0, -9.26f, 0xffd979, "Back to Brindlewick", ""},
    [HOURGLASS] = {TRAINING, -4.4f, -6.1f, 0x6ceced, "Turn the hourglass", ""},
    [PARADE_DRUM] = {TRAINING, 6.72f, -7.66f, 0xff9458, "The Tin Parade", ""},
    [FOREST_ROAD] = {BELLWATER, 48, 12, 0x74edc6, "East to Blackroot", ""},
    [MOSS_ARCH] = {BLACKROOT, -48, 12, 0x9eefff, "West to Bellwater", ""},
    [WICK] = {BLACKROOT, -24, 15, 0xf19b58, "Wick  /  Lamplighter", ""},
    [OLD_TREE] = {BLACKROOT, 0, 54, 0xffec8b, "The Oldest Tree", ""},
    [BAKER] = {BLACKROOT, -34, 5.5f, 0xff9d55, "Crumb Bakery",
               "A row of mooncakes. Each one has a bite missing. A sign reads, 'Tested for quality "
               "by Wick.'"},
    [LUTE] = {BLACKROOT, -13, -7.5f, 0x6eefff, "The Lute Maker",
              "These lutes have no strings. The wood remembers the last tune played in the room."},
    [DYER] = {BLACKROOT, 13, -7.5f, 0xff85c4, "Raincoat Row",
              "A long coat, three short ones and one no bigger than a glove. The buttons are "
              "little silver bells."},
    [BINDERY] =
        {BLACKROOT, 34, 5.5f, 0x99f595, "The Bookbinder",
         "Every book here has a seed pressed into its last page. When a story ends, plant it."},
    [NIGHT_WELL] = {BLACKROOT, 29, 39, 0x9efffd, "The upside-down well",
                    "Rain falls up from the well into the leaves. A damp knot of green thread "
                    "tightens around your wrist. You feel rested."},
    [FOX_PERCH] = {BLACKROOT, -29, 44, 0xffc063, "The fox's letterbox",
                   "To the child who will see the sun. Did it look the way I drew it? Inside the "
                   "envelope is a yellow flower."},
    [MILL_UP] = {PUMP_HALL, 0, -13, 0xffdc83, "Up to the split wheel", ""},
    [LOCK_DOOR] = {PUMP_HALL, -11, 0, 0xffab5a, "West to the Paper Lock", ""},
    [STAIR_DOOR] = {PUMP_HALL, 11, 0, 0x76edff, "East to the Rain Stair", ""},
    [ROYAL_SEAL] = {PUMP_HALL, 0, 13, 0xffe38e, "North to the Branch House", ""},
    [HEART_PUMP] = {PUMP_HALL, 0, -2.59f, 0xffc452, "Founder's pump", ""},
    [STAIR_BACK] = {RAIN_STAIR, 0, -13, 0xffdc83, "Down to the pump", ""},
    [VEIL_UP] = {RAIN_STAIR, 0, 13, 0x6affff, "Behind Greywater Veil", ""},
    [DRIFTWOOD] = {RAIN_STAIR, 5.4f, -4, 0x83f5ef, "Inspect the drift net", ""},
    [EAST_WHEEL] = {RAIN_STAIR, -5.4f, 6, 0xffb55c, "Turn the intake wheel", ""},
    [LOCK_BACK] = {PAPER_LOCK, 0, -13, 0xffdc83, "Return to the pump", ""},
    [HELM] = {PAPER_LOCK, 0, -8.67f, 0xffa35f, "Sail the paper boat", ""},
    [PURL_DEN] = {PAPER_LOCK, 7.6f, 2, 0x97ffe0, "A small paw print", ""},
    [POST_STAMP] = {PAPER_LOCK, 4, 9.1f, 0xffc360, "School post", ""},
    [SEAL_BACK] = {FLOODGATE, 0, -13, 0xffdc83, "South to the pump", ""},
    [SCHOOL_ROLL] = {FLOODGATE, -6, 7, 0xffe476, "Read the school register", ""},
    [CHANNEL_FORK] = {FLOODGATE, 0, 1, 0x68fdff, "The river compass", ""},
    [SPAN_UP] = {FLOODGATE, 11, 0, 0xffdc83, "Stair to the dry bridge", ""},
    [FOLDING_BENCH] = {FIELD, 5.8f, 23.43f, 0xffbc72, "The folding bench",
                       "Seven tiny cleats and seven lengths of thread. A boat once tied up here."},
    [EDA] = {FIELD, -118, 87, 0x368583, "Eda  /  Windowwright",
             "A house can have seven windows and still be dark. Look up at the eaves. The old "
             "school had shutters on the inside, too."},
    [JORY] = {FIELD, -162, 43, 0x7a485c, "Jory  /  Ferryman",
              "Take a seat on the landing. Listen. If you hear an oar knock three times, that's "
              "how we told the teacher we were coming."},
    [CLASS_EXIT] = {SCHOOLROOM, 0, -6.71f, 0xffdf92, "Out to Willowwood", ""},
    [LARK_SLATE] = {SCHOOLROOM, -5.68f, 2.8f, 0x94e7d1, "Miss Lark's blackboard", ""},
    [ROSE_GLASS] = {SCHOOLROOM, 0, 6.23f, 0xffc668, "The eighth window", ""},
    [CLASS_PANTRY] = {SCHOOLROOM, 5.38f, 2.8f, 0xd09d73, "The parcel cupboard", ""},
    [SALT_ROOST] = {FIELD, -7.9f, -495.7f, 0xffdb7e, "Salt tern  /  The high lamp", ""},
    [REED_BEACON] = {FIELD, -3.3f, -524.2f, 0xffce64, "Light the reed lamp", ""},
    [KITE_BEACON] = {FIELD, 31, -546.5f, 0xffa251, "Light the kite lamp", ""},
    [LOFT_BEACON] = {FIELD, 50.6f, -595, 0xffdb7e, "Light the harbor lamp", ""},
    [BESS] = {FIELD, 49, -607, 0x20667c, "Bess  /  Lamp maker",
              "Mind your sleeve. First day we had a sun, I lit my own cuff with the lens. Haven't "
              "charged for that lesson yet."},
    [KIT] = {FIELD, 65, -608.6f, 0xb34532, "Kit  /  Salt runner",
             "Salt in my shoes. Salt in my ears. Mum gave me a cake for the walk and you can guess "
             "what that tasted like."},
    [HALL_DOOR] = {FIELD, 451.93f, -34, 0xffcf71, "Great hall", ""},
    [INK_DOOR] = {FIELD, 442, -20.14f, 0x6dfff1, "Writing House", ""},
    [SHIELD_DOOR] = {FIELD, 421, -46.52f, 0xff8046, "Shield Forge", ""},
    [MESS_DOOR] = {FIELD, 422, -19.85f, 0xffdbb2, "The Twelve Beds", ""},
    [HALL_OUT] = {GREAT_HALL, -8.16f, 0, 0xffce63, "Back to the court", ""},
    [INK_OUT] = {SCRIPTORIUM, 0, -4.51f, 0xffce63, "Back to the court", ""},
    [SHIELD_OUT] = {SHIELD_FORGE, 0, 4.71f, 0xffce63, "Back to the court", ""},
    [MESS_OUT] = {WATCH_MESS, 0, -4.26f, 0xffce63, "Back to the court", ""},
    [HALL_NORTH] = {GREAT_HALL, -3.7f, 12.1f, 0x6dfff1, "Stairs to Writing House", ""},
    [INK_EAST] = {SCRIPTORIUM, 6.89f, 0, 0xffcf71, "Stairs to the hall", ""},
    [INK_WEST] = {SCRIPTORIUM, -6.89f, 0, 0xffdbb2, "Passage to the beds", ""},
    [MESS_EAST] = {WATCH_MESS, 6.4f, 0, 0x6dfff1, "Passage to the scribes", ""},
    [WEST_MAT] = {GREAT_HALL, -4.27f, 0, 0x91f7f7, "Read the guest rule", ""},
    [SUN_DAIS] = {GREAT_HALL, 6.48f, 0, 0xffcd86, "Hear the royal order", ""},
    [WAX_PLATE] = {SCRIPTORIUM, 3.57f, 0, 0xebad5b, "Read the seal", ""},
    [PEN_PLATE] = {SCRIPTORIUM, -3.57f, 0, 0x77e6ee, "Read the quill", ""},
    [STAMP_BLOCK] = {SCRIPTORIUM, 0, 3.82f, 0xffcf85, "Look under the press", ""},
    [TRIP_HAMMER] = {SHIELD_FORGE, 0, -3.74f, 0xff9963, "Pull the hammer", ""},
    [LAST_BOWL] = {WATCH_MESS, -3.83f, -1.84f, 0xffdbb2, "Lift a bowl", ""},
    [TINY_BOOTS] = {WATCH_MESS, 3.62f, 3.37f, 0x6dfff1, "Look under a bed", ""},
    [GILT_KID] = {FIELD, 316, -94, 0xffdc7b, "A cry in the grass", ""},
    [ROPE_DRUM] = {FIELD, 286, -80, 0xffb23a, "The old kite drum", ""},
    [LOW_CALL] = {FIELD, 300, -66, 0xfac457, "Feathers in the grass", ""},
    [HIGH_CALL] = {FIELD, 390, -34, 0xfac457, "The high perch", ""},
    [CLOSET] = {HOME, 4.63f, .91f, 0xffce74, "Open wardrobe", ""},
    [STORY_CHAIR] = {HOME, -4.41f, -1.2075f, 0xffcb77, "Sit and read", ""},
    [BLUE_JUG] = {INN, 1.74f, -.37f, 0x52baae, "Breakfast with Marn", ""}};

static const int townsfolk[] = {KEEPER, SMITH,    INNKEEPER, TRADER,    SHEPHERD, PIP,  SAGE, GUARD,
                                HEALER, STRANGER, AMA,       ORLA,      NIM,      YARA, EDA,  JORY,
                                BESS,   KIT,      HOBB,      IRIS_WAIN, TANSY,    JOSS,
                                BROCK,  DOT,      SEDGE,     POLLARD};
_Static_assert(COUNT(townsfolk) == RESIDENTS, "Mismatch between actors and poses");
// Metres per model unit. A taller stride covers more ground at the
// same animation phase. Both the schedule and skeleton need the scale.
float actorHeight(int id) {
    static const float height[SITES] = {
        [KEEPER] = 1.01f,   [SMITH] = 1.035f,   [INNKEEPER] = .938f, [TRADER] = .95f,
        [SHEPHERD] = .949f, [PIP] = .853f,      [SAGE] = 1.06f,      [GUARD] = 1.116f,
        [HEALER] = 1,       [STRANGER] = 1.09f, [AMA] = 1.014f,      [ORLA] = 1.06f,
        [NIM] = .913f,      [YARA] = 1.034f,    [EDA] = .978f,       [JORY] = 1.029f,
        [BESS] = 1.013f,    [KIT] = .933f,      [HOBB] = .985f,      [IRIS_WAIN] = 1.08f,
        [TANSY] = .974f,    [JOSS] = 1.063f,    [BROCK] = 1.13f,     [DOT] = .802f,
        [SEDGE] = 1.006f,   [POLLARD] = 1.045f};
    return (unsigned)id < SITES && height[id] > 0 ? height[id] : 1;
}

int actorSite(int index) {
    return townsfolk[index];
}
int actorIndex(int site) {
    // The bell village opens the site table in actor order. Most other
    // sites are far past the last resident. Keep the gap cheap as well.
    if ((unsigned)site <= STRANGER)
        return site;
    if (site < AMA || site > POLLARD)
        return -1;
    for (int i = TRACK; i < RESIDENTS; i++)
        if (site == townsfolk[i])
            return i;
    return -1;
}

const Point dumplingBed = {39.4f, 17.5f};
const Point dumplingDen = {41.5f, 19.7f};
int roadsLit(const Save *p) {
    unsigned k = p->hold;
    return !!(k & NEAR_LIT) + !!(k & FORD_LIT) + !!(k & LONG_LIT);
}
Point dumplingAt(const Game *g) {
    return g->dumpling.here ? g->dumpling.at : roadsLit(&g->p) ? dumplingDen : dumplingBed;
}
// Where the goose goes next, when you nearly have her. She doesn't run. She leaves.
const Point gooseStops[GOOSE_HOPS] = {{11.6f, 10.9f}, {2.4f, 13.4f}, {-2.9f, 15.6f}, {-11.2f, 10.4f}, {-25.4f, 10.2f}};
// A trail starts at its site and goes on through these, to wherever somebody sat
const Point clues[SPOORS][CLUES] = {
    {{-12, -28}, {-20, -31}, {-12, -37}, {1.5f, -41}, {7, -38}},
    {{-18, -6}, {-27, 2}, {-20, 14}, {-30, 21}, {-18, 30}},
    {{12, -3}, {21, 3}, {31, 14}, {27, 31}, {12, 39}},
    {{-11, -17}, {-22, -11}, {-31, 6}, {-25, 19}, {-20, 37}},
    {{8, 21}, {-2, 31}, {-14, 27}, {-20, 40}, {-8, 48}}};
const char *const newNames[NEWCOMERS] = {"Juniper", "Hollis", "Perrin"};
int partnerOf(const Save *p) {
    return (p->company / PARTNER & 3) - 1;
}
Point gooseAt(const Game *g) {
    return gooseStops[g->page == TALK && g->dialog == PIN_GOOSE ? GOOSE_HOPS - 1 : g->company.hop % GOOSE_HOPS];
}
// Their names are here so that the maps can be drawn without the rest of the show
static const char *const judgeNames[SHOW_JUDGES] = {"Major Toots", "Miss Tiptoe", "Lady Almost", "Mrs. Puddle", "Grandpa Woolly", "Inch"};
int judgeToday(const Save *p) { // All six in six mornings, and never in an obvious order
    static const unsigned char order[SHOW_JUDGES] = {3, 0, 4, 2, 5, 1};
    return order[p->sunrises % SHOW_JUDGES];
}
// Most places never move. There are hundreds, and somebody asks about all of
// them several times a frame, so rule out the ones in other areas first.
// Anywhere with a sky over it that you can walk about in. They'll wait at the
// door of anything else, and they don't care for heights.
bool goodForTwo(int area) {
    return (outside(area) && area != STARLESS) || area == SNOW_FAIR;
}
bool couldBeIn(int id, int area) {
    return sites[id].area == area || id == DOT || (id == WALK_MATE && goodForTwo(area)) || (id >= HOBB && id <= TOLL_RULE);
}
// Only membership depends on the area alone. In particular, a person
// can move between the forge, the inn and a concert in the same village.
// Keep a single scratch list and preserve site order for tied prompts.
const uint16_t *localSites(int area, int *count) {
    _Static_assert(SITES <= UINT16_MAX, "each site must fit in the local list");
    static uint16_t ids[SITES];
    static int last, n;
    static bool ready;
    if (!ready || area != last) {
        n = 0;
        for (int i = 0; i < SITES; ++i)
            if (couldBeIn(i, area))
                ids[n++] = i;
        last = area;
        ready = true;
    }
    *count = n;
    return ids;
}
// People who keep a daily schedule. Other visitors have their own routes.
static bool keepsHours(int id) {
    return (unsigned)id <= STRANGER || id == EDA || id == JORY || id == BESS || id == KIT ||
           id == TANSY || id == JOSS;
}
// Only these sites can change position or move between areas. The
// assertion in liveSite checks this against the actual resolved position.
// A locked, renamed or temporarily absent fixed site is still a candidate.
static bool movesAbout(int i) {
    return keepsHours(i) || i == MAUD || i == IRIS_WAIN || i == PENNY || i == WALK_MATE || i == DOT ||
           i == STORY_CHAIR || i == BOOK_STAND_SITE || i == ROW_BOAT || i == PIN_GOOSE ||
           i == BIG_WOLF || i == STELLUM || i == CLAUDE || i == SASHA ||
           (i >= SPOOR && i <= SPOOR_LAST) || (i >= SMALL_CLOUD && i < SMALL_CLOUD + SMALL_CLOUDS);
}

// The interaction and drawing passes have separate windows. Keep all
// movers and four extra metres on each side, so a short walk can reuse
// the same IDs. Never cache resolved positions, names or eligibility.
typedef struct {
    int area, count;
    float x, z;
} SiteWindow;

static const uint16_t *around(SiteWindow *w, uint16_t *ids, int limit, int area,
                              float x, float z, float radius, int *count) {
    const float step = 4, reach = radius + step + .001f;
    if (area != w->area || fabsf(x - w->x) > step || fabsf(z - w->z) > step) {
        int n = 0, total;
        const uint16_t *all = localSites(area, &total);
        for (int k = 0; k < total; ++k) {
            int i = all[k];
            if (!movesAbout(i) && (sites[i].area != area || fabsf(sites[i].x - x) > reach ||
                                   fabsf(sites[i].z - z) > reach))
                continue;
            if (n == limit) {
                n = -1;
                break;
            }
            ids[n++] = i;
        }
        *w = (SiteWindow){area, n, x, z};
    }
    if (w->count < 0)
        return localSites(area, count); // Never truncate a crowd.
    *count = w->count;
    return ids;
}

const uint16_t *nearbySites(int area, float x, float z, int *count) {
    static SiteWindow w = {.area = -1};
    static uint16_t ids[96];
    return around(&w, ids, COUNT(ids), area, x, z, TALK_RANGE, count);
}

const uint16_t *sceneSites(int area, float x, float z, int *count) {
    static SiteWindow w = {.area = -1};
    static uint16_t ids[192];
    return around(&w, ids, COUNT(ids), area, x, z, SITE_RADIUS, count);
}
// Five along the back, and three in front of them. Everybody can see the stick.
Point bandStool(int k) {
    float a = k < 5 ? (k - 2) * .62f : (k - 6) * .85f, r = k < 5 ? 1.75f : .62f;
    return (Point){STAND_X + r * sinf(a), STAND_Z + r * cosf(a)};
}
// The others have come from further off, and nobody's looking for them there.
bool onStage(const Game *g, int id) {
    return g->band.concert && g->p.area == FIELD && (id == KEEPER || id == INNKEEPER || id == SMITH || id == SHEPHERD);
}
static Point dailyPosition(const Game *g, int id, int k) {
    if (onStage(g, id))
        return bandStool(id == KEEPER ? 0 : id == INNKEEPER ? 1 : id == SMITH ? 2 : 3);
    assert(k >= 0 && k < RESIDENTS && actorSite(k) == id);
    return g->folk[k].station ? g->folk[k].at : (Point){sites[id].x, sites[id].z};
}
bool residentAtSite(const Game *g, int area, int index, Point *at) {
    int site = actorSite(index);
    if (!couldBeIn(site, area))
        return false;
    // Schedules and the concert change coordinates within the same area.
    // A visitor such as Iris can change area too. Ask for her full site.
    if (g && keepsHours(site)) {
        if (sites[site].area != area)
            return false;
        *at = dailyPosition(g, site, index);
        return true;
    }
    Site actor = liveSite(g, site);
    if (actor.area != area)
        return false;
    *at = (Point){actor.x, actor.z};
    return true;
}
// Never cache a moving position or a decision about who can talk. Distant
// residents can change shift while the traveler stands still. Leave less
// common movers to liveSite and preserve the exact distance and tie checks.
bool mayReachSite(const Game *g, int id) {
    Point at;
    if (keepsHours(id))
        at = dailyPosition(g, id, actorIndex(id));
    else if (movesAbout(id))
        return true;
    else
        at = (Point){sites[id].x, sites[id].z};
    return fabsf(at.x - g->p.x) <= TALK_RANGE + .001f && fabsf(at.z - g->p.z) <= TALK_RANGE + .001f;
}
static Site siteNow(const Game *g, int id) {
    if (g && g->p.night && (id == ROUND_MAP || id == ROAD_END || id == LETTER_WALL)) {
        Site s = sites[id];
        const int replies = mailCount(&g->p);
        if (id == ROUND_MAP)
            s.name = replies < MAIL_STOPS ? "Take the night run" :
                g->p.night & MAIL_WROTE ? "The run and the six replies" : "Read the six replies";
        if (id == ROAD_END && replies == MAIL_STOPS)
            s.name = "Read the riders' log";
        if (id == LETTER_WALL && replies)
            s.name = "Letters and answers";
        return s;
    }
    if (g && id >= ROOST_DOOR && id < RIVER_CASE)
        return roostSite(&g->p, id, sites[id]);
    if (g && keepsHours(id)) {
        Site s = sites[id];
        Point at = dailyPosition(g, id, actorIndex(id));
        s.x = at.x, s.z = at.z;
        return s;
    }
    if (g && id >= HOBB && id <= TOLL_RULE)
        return amberSite(g, id);
    Site s=sites[id];
    if (g && id >= SMALL_CLOUD && id < SMALL_CLOUD + SMALL_CLOUDS && cloudInLine(g, id - SMALL_CLOUD)) { // It's trotted off
        Point at = smallCloudAt(g, id - SMALL_CLOUD);
        s.x = at.x, s.z = at.z;
    }
    if (g && id == WALK_MATE && g->together.area >= 0 && g->together.area == g->p.area && goodForTwo(g->p.area)) {
        s.area = g->p.area;
        s.x = g->together.x, s.z = g->together.z;
    }
    if (g && id >= LANE_GATE && id <= SHED_MIRROR)
        return snowfairSite(g, s, id);
    if (g && id >= OSIER_STEPS && id <= NELLS_WINDOW)
        return lakeSite(g, s, id);
    if (g && id >= GILT_KID && id <= HIGH_CALL) {
        unsigned bits = g->p.sail;
        if ((id == HIGH_CALL && !(bits & WING_CALL)) || (id <= ROPE_DRUM && (bits & CUT_LOOSE)))
            s.area = -1;
    }
    if (g && id == STORY_CHAIR && g->p.area == HOME) {
        int spot = placedAt(&g->p, READING_CHAIR);
        if (spot) {
            Point pt = roomBay(spot);
            s.x = copysignf(4.41f, pt.x);
            s.z = pt.z;
        } else
            s.area = -1;
    }
    if (g && id == BOOK_STAND_SITE && g->p.area == HOME) {
        int spot = placedAt(&g->p, BOOK_STAND);
        if (spot) {
            Point pt = roomBay(spot);
            s.x = copysignf(4.41f, pt.x);
            s.z = pt.z;
        } else
            s.area = -1;
    }
    if (g && (id == GARDEN_MATE || id == INDOOR_MATE || id == WALK_MATE) && partnerOf(&g->p) >= 0)
        s.name = newNames[partnerOf(&g->p)];
    if (g && id == TRACK && g->p.sunhart & FED_ROWAN)
        s.name = "Rowan's glass tracks";
    if (g && id == HOMEWARD_LAMP && g->p.isles & LIT_HOMEWARD)
        s.name = "Fly with Rime";
    if (g && id == SHOW_JUDGE && g->p.show & BEEN_TO_SHOW)
        s.name = judgeNames[judgeToday(&g->p)];
    if (g && id >= PLOT && id < PLOT + PLOTS) {
        static const char *const wet[CROPS + 1] = {"An empty bed", "Water the sunbeans", "Water the gourds", "Water the moon cabbages", "Shy carrots", "Water the marrows", "Water the cloud melons", "Water the grumpy sprouts"};
        static const char *const ripe[CROPS + 1] = {"", "Pick the sunbeans", "Pick the gourds", "Pick the moon cabbages", "Pick the shy carrots", "Pick the marrows", "Untie the cloud melons", "Pick the grumpy sprouts"};
        // The footpath generator links this file without the gardening simulation.
        static const char nights[CROPS + 1] = {0, 1, 2, 2, 3, 3, 2, 1};
        int bed = bedAt(g->p.patch, id - PLOT), crop = bedCrop(bed);
        // Picking already cleared the bed. Keep the result until the traveler puts it away.
        s.name = !crop && g->page == TALK && g->dialog == id ? "Your harvest"
                 : crop && bedNights(bed) >= nights[crop] ? ripe[crop]
                 : crop && bed & WET ? "A nice wet bed"
                                     : wet[crop];
    }
    if (g && id >= SPOOR && id <= SPOOR_LAST && g->club.trail == id - SPOOR + 1) {
        Point at = clues[id - SPOOR][g->club.clue % CLUES];
        s.x = at.x;
        s.z = at.z;
        s.name = g->club.clue == CLUES - 1 ? "Have a look" : "Whose feet are whose?";
    }
    if (g && id >= PLINTH && id < PLINTH + ODDITIES && treasured(&g->p, id - PLINTH))
        s.name = oddities[id - PLINTH].name;
    if (g && id == SNOW_HEAP && g->p.skies >> SNOW_ROLLED & 3)
        s.name = (g->p.skies >> SNOW_ROLLED & 3) == FULL_SNOWMAN ? "Talk to the snowman" : "Roll another";
    if (g && g->pets.seed && g->pets.area == g->p.area) { // Wherever they've got to
        const PetsNow *n = &g->pets;
        if (id == STELLUM)
            s.x = stellumPerches[n->bird.perch].x, s.z = stellumPerches[n->bird.perch].z;
        else if (id == CLAUDE)
            s.x = n->cat.x, s.z = n->cat.z;
        else if (id == SASHA && g->p.area == BACK_YARD)
            s.x = n->dog.x, s.z = n->dog.z;
    }
    if (g && id == STEP_UP && g->p.pets & ON_SHOULDER)
        s.name = "Home, Stellum";
    if (g && id == DOG_LEAD && g->p.pets & WALKIES)
        s.name = "Home, Sasha";
    if (g && id == PIN_GOOSE) {
        Point at = gooseAt(g);
        s.x = at.x;
        s.z = at.z;
    }
    if (g && id == BIG_WOLF) {
        Point at = dumplingAt(g);
        s.x = at.x;
        s.z = at.z;
    }
    if (g && id == DOT && g->nightWalk.active && g->p.area == BELLBOUGH) {
        s.area = BELLBOUGH;
        s.x = g->nightWalk.at.x;
        s.z = g->nightWalk.at.z;
    }
    return s;
}
// Two mills, four shops and two houses. See parlor.c
static const int doors[PARLORS] = {WHITE_MILL, PADDLE_HOUSE, BAKER, LUTE, DYER, BINDERY, PARLOR_DOOR, PARLOR_DOOR + 1};
int parlorDoor(int k) {
    return doors[k];
}
int parlorAt(int site) {
    for (int k = 0; k < PARLORS; k++)
        if (doors[k] == site)
            return k;
    return -1;
}
// Nobody's in at Blackroot until there's a light in the window.
bool parlorOpen(const Save *p, int k) {
    return doors[k] < BAKER || doors[k] > BINDERY || p->windows & 1 << (doors[k] - BAKER);
}
bool sawParlor(const Save *p, int k) {
    return p->parlors >> k & 1;
}
bool supperTime(const Save *p) {
    // Measured from 06.00. The last diner arrives before 18.42.
    return p->clock >= (12 * 60 + 42) * MINUTE_TICKS &&
           p->clock < (13 * 60 + 35) * MINUTE_TICKS;
}

static const char *turnName(const Save *p, int site) {
    unsigned k = p->turn;
    switch (site) {
    case TURN_WAYSIDE:
    case TURN_RIVERSIDE:
        return k & MAIL_COACH ? "Hares' Turn   /   Mail coach" :
               k & DRY_WALK ? "The covered walk" : "The old post road";
    case TURN_TABLE:
        return k & MAIL_COACH ? "The coach ledger" : k & DRY_WALK ? "The footpath book" :
               turnSigned(k) ? "Choose a keeper" : k & TURN_WITNESS ? "Read the old map" : NULL;
    case TURN_BARROW:
        return k & MAIL_COACH ? "Buy sky glass" : "Cook a trout";
    case TURN_CHALLENGE:
        return k & STOPPED_HARES ? "Two quiet hares" : NULL;
    case TURN_GLASS:
        return k & SET_GLASS ? "See the skyline" : NULL;
    default: return NULL;
    }
}

// While visiting, the order belongs to this room. Only the rescued
// cat stays up on her throne between visits.
int drySteps(const Game *g) {
    if (g->p.calls & TIDE_DONE)
        return LIFTS;
    return g->p.area == TIDE_ROOM ? g->call.step : 0;
}
Site liveSite(const Game *g, int id) {
    static const char *const within[PARLORS] = {"Into the white windmill", "Into the Sock Mill", "Into the Crumb Bakery", "Into the lute maker's", "Into Raincoat Row", "Into the bookbinder's",
                                                "Into the Three Buckets", "Into the Knock-Knock House"};
    Site s = siteNow(g, id);
    if (g && id >= SUN_POT && id < SUN_POT + POTS &&
        (g->p.cottage & (unsigned)TENDED << (id - SUN_POT)))
        s.name = "Check pot  /  Watered today";
    if (g && id == STANDING_BLADE && (g->p.arms / LAMP_STEP & 7) >= BLADE_LIFTED)
        s.name = "Two marks in the floor";
    if (g && id == HOLD_STOVE && nextBowl(g->p.convoy))
        s.name = "Set out the spare bowl";
    if (g && id >= GOOSE_TABLE && id <= ROADHOUSE_BOX) {
        unsigned k = g->p.postscript;
        if (id == GOOSE_TABLE) {
            if (k & SHARED_MORNING)
                s.name = "Read the two menus";
            else if ((k & BOTH_DELIVERED) == BOTH_DELIVERED)
                s.name = "Meet for breakfast";
            else if (k & GOOSE_BAG)
                s.name = "Check both labels";
        } else if (k & SHARED_MORNING)
            s.name = k & HOT_PLATE ? "A note on the menu" : "Your place at breakfast";
        else if (k & (id == ROADHOUSE_BOX ? CUSHION_DELIVERED : KNOCKER_DELIVERED))
            s.name = "Read the reply";
    }
    if (g && id >= TURN_WAYSIDE && id <= TURN_BARROW) {
        const char *name = turnName(&g->p, id);
        if (name)
            s.name = name;
    }
    if (g && (id == KETTLE_LIGHT || id == BELLWATER_LIGHT)) {
        unsigned k = g->p.roadLamps;
        s.name = bothSigns(k) ? (k & NIGHT_RUN ? "The night cart" : "Try the night cart")
                 : windowSign(k, id == BELLWATER_LIGHT) ? "Check the sign"
                 : k & LAMP_AGREED ? "Hang a sign" : "A note from Rufus";
    }
    if (g && id >= THREE_BOWLS && id <= SLATE_RACK) {
        unsigned k = g->p.lateCart;
        int n = cartsHome(k);
        if (id == THREE_BOWLS && n > 0)
            s.name = k & AVIS_HOME ? "Sit with Avis" : n == NIGHT_CARTS ? "Welcome Avis home" : "Count the lights";
        if (id == SCARLET_MITT && n)
            s.name = "Read Dinah's flag";
        if (id == SLATE_ARCH && (k & AVIS_SIGN))
            s.name = n == NIGHT_CARTS ? "Into the Slate Cut" : "Go in   /   Danger past gold";
        if (id == SLATE_TIP && n == NIGHT_CARTS)
            s.name = "Three chalk marks";
        if (id == SLATE_RACK && n < NIGHT_CARTS && (k & AVIS_RUBBINGS) == AVIS_RUBBINGS)
            s.name = n == 0 ? "Shutter for Dinah" : n == 1 ? "Shutter for Rufus" : "Shutter for Avis";
    }
    if (g && id == DROVE_SIGN && (g->p.drove & DROVE_HEARD))
        s.name = g->p.drove & DROVE_OPEN ? (g->p.drove & DROVE_LOWER ? "Tooth Gate   /   To the spring" : "Tooth Gate   /   To the ridge")
                 : g->p.drove & (DROVE_PIN | DROVE_SILENT) ? "Go in   /   Swing the gate"
                                                            : "Go in   /   Danger past gold";
    if (g && id == HERD_GATE && (g->p.drove & (DROVE_PIN | DROVE_SILENT)))
        s.name = !(g->p.drove & DROVE_OPEN) ? "Swing the gate" :
                 g->reedWatch.sheep ? "The flock is passing" : "Call the flock";
    if (g && id == WIND_REED && (g->p.drove & DROVE_REED) && !(g->p.drove & (DROVE_PIN | DROVE_SILENT)))
        s.name = "Turn the pipes";
    if (g && id == ONION_BENCH && (g->p.lid & MARN_FED))
        s.name = supperTime(&g->p) ? "Share Marn's supper" : "Read the supper slate";
    if (g && id == JEMIMA_CART && rimFrom(g->p.wheel))
        s.name = "Fit the wheel";
    if (g && id == BUCKET_STALL)
        s.name = cartAge(g->p.wheel) < CART_TICKS ? "Wait for Jemima" :
                 !(g->p.wheel & GOODS_IN) ? "Help Jemima unload" :
                 (g->p.wheel & (WATER_MUSIC | TALLA_ORDER)) == TALLA_ORDER ? "Hang the buckets" :
                 "Jemima  /  Buckets";
    if (g && id == DIVER_JETTY && rillWaiting(&g->p))
        s.name = RILL_TICKET_GOAL;
    if (g && id >= WEST_FLUE && id <= BREAD_STOOL) {
        unsigned k = g->p.palace;
        if (id == BREAD_STOOL && (k & DAWN_PLATE))
            s.name = k & STREET_FIRES ? "Ride with the brick cart" : "Ride with the watch";
        if (id == HANG_WEIGHT && (k & PLUMMET))
            s.name = "The empty hook";
        if (id >= LOFT_PIPE && id <= LINEN_PIPE && (k & FLUE_STATE) == FIRES_EVEN)
            s.name = "Two fires  /  Stair open";
        if (id == COURT_RISE && (k & FLUE_STATE) != FIRES_EVEN)
            s.name = "Raised stair  /  Read rule";
        if (id == PALACE_LIFT && !(k & SEEN_TABLE))
            s.name = "Lift cable  /  Look up";
        if (id == SPEAKING_TABLE && (k & FAMILY_FIRE))
            s.name = "Read the signed terms";
        if ((id == LOWER_RAIL || id == LOWER_CREW || id == UPPER_RAIL || id == UPPER_CREW) &&
            palaceMethod(k, s.area == UPPER_GEAR))
            s.name = "The gear turns";
        if (k & DAWN_PLATE) {
            if (id == LOWER_RAIL || id == UPPER_RAIL)
                s.name = "Red rail  /  Empty armor";
            if (id == LOWER_CREW || id == UPPER_CREW)
                s.name = "Blue bench  /  Sled";
            if ((id == UPPER_CREW || id == UPPER_RAIL) && !(g->p.watchfire & LOWER_STAMP))
                s.name = "Practice downstairs first";
            if (id == HANG_WEIGHT && (k & PLUMMET) && (g->p.watchfire & LOWER_STAMP))
                s.name = "The silent foundry";
        }
        if ((id == LOWER_RISE || id == UPPER_RISE) && !palaceMethod(k, id == UPPER_RISE))
            s.name = "Shut stair  /  Read rule";
    }
    if (g && id==BATH_TAP && (g->p.debt&PANE_CLEAR))
        s.name="Let the window freeze";
    if (g && (id == BRAZIER || id == GHOST_KETTLE) && (g->p.watchfire & NEEDLE_KEPT))
        s.name = g->grey.thread && id != g->grey.spool ? "Catch the flying letter"
                 : id == BRAZIER ? "Night fire  /  Use Needle" : "Kettle  /  Use Needle";
    if (g && id == FIRE_JIG && (g->p.watchfire & UPPER_STAMP))
        s.name = "The orchard frame";
    if (g && id==ROSE_LOCK && (g->p.debt&ROSE_UNLATCHED))
        s.name="The open rose";
    if (g && id==MARTEN_GATE && (g->p.bellows&PASS_FREE))
        s.name="The pack   /   Practice";
    if (g && id==LETTER_LIFT && (g->p.bellows&SHORT_LIFT))
        s.name="Lift to the tuning room";
    if (g && id == HOT_SPRING && (g->p.palace & DAWN_PLATE))
        s.name = g->p.palace & STREET_FIRES ? "Hot spring / Brick cart" : "Hot spring / Watch";
    if (g && id == ASH_WATCH && ((g->p.ashbank & STOOD_WATCH) || (g->p.palace & FAMILY_FIRE)))
        s.name="The evening bench";
    if (g && id==DOG_GATE && (g->p.ashbank&MAIL_THROUGH))
        s.name="Turnspit   /   Practice";
    if (g && id==MAUD && g->maud.station) {
        s.x=g->maud.at.x;
        s.z=g->maud.at.z;
    }
    if (g && id==APPLE_PIP && (g->p.school&APPLE_TREE))
        s.name = g->p.watchfire & APPLE_SHELTER ? "Rest under the apple tree"
               : g->p.watchfire & WINTER_FRAME ? "Shelter the apple tree" : "An apple tree";
    if (g && id==WILLOW_BANK && (g->p.school&WILLOW_ROOTS))
        s.name="A bank of young willows";
    if (g && id==STEAM_VALVE && (g->p.school&VALVE_GLASS))
        s.name="A quiet valve";
    if (g && id==SALT_HATCH && (g->p.thirdCup&FOUND_HOIST))
        s.name="Into the weigh house";
    if (g && id==COLD_CUP && (g->p.thirdCup&MAUD_SAID))
        s.name=g->p.thirdCup&TEA_TOGETHER ? "Our tea stool" : "Wait for Bess and Kit";
    if (g && id == CELLAR_CASK && (g->p.inn & CELLAR_HOARD))
        s.name = "Look in the cask";
    if (g && id >= TIDE_LIFT && id < TIDE_LIFT + LIFTS && id - TIDE_LIFT < drySteps(g)) {
        static const char *const moved[LIFTS] = {"Check the chair", "Check the cushion", "Watch the cat"};
        s.name = moved[id - TIDE_LIFT];
    }
    int parlor = parlorAt(id);
    if (g && parlor >= 0 && parlorOpen(&g->p, parlor) && (sawParlor(&g->p, parlor) || g->knocked == id))
        s.name = within[parlor];
    assert(s.area < 0 || couldBeIn(id, s.area));
    assert(s.area < 0 || (s.area == sites[id].area && s.x == sites[id].x && s.z == sites[id].z) ||
           movesAbout(id));
    return s;
}
bool openAir(int area) {
    return area == KILN_YARD || area == GREY_MILE || area == ASHBANK || area == CINDER_CUT || area == PEAR_YARD || area == FARSTEP || area == TRESTLE || area == SUNDRIFT || area == TALLRAIN || area == SHIP_DECK || area == TRAINING || area == BRIAR || area == THORNWILD || area == GLASS_COAST || area == KINGS_REST || area == GULLY || area == TOOTH_GAP || area == TOLL_CUT || area == HARES_TURN || area == OSIER_TOWN || area == SNOW_FAIR || area == HOP_HILL || area == OLD_ROAD || area == WARM_ROCK || area == BACK_YARD || area == HIGH_TIDE || hollowOf(area) >= 0;
}
