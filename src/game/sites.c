#include "room.h"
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
                             [BRIAR] = {"Briar Edge", 18, 24, false}};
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
               "Warm hoofprints under blue glass. Something dragged a brass chain toward the "
               "watchtower."},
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
             "We borrowed five hours of dawn. The glass bell took one more than the iron bell. Set "
             "their weights to pay it back."},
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
    for (int i = 0; i < RESIDENTS; i++)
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
Site liveSite(const Game *g, int id) {
    if (g && id >= HOBB && id <= TOLL_RULE)
        return amberSite(g, id);
    Site s=sites[id];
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
    int k = (unsigned)id <= STRANGER ? id
            : id == EDA || id == JORY || id == BESS || id == KIT || id == TANSY || id == JOSS
                ? actorIndex(id)
                : -1;
    if (g && k >= 0 && g->folk[k].station) {
        s.x=g->folk[k].at.x;
        s.z=g->folk[k].at.z;
    }
    return s;
}
