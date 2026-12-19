#include "game.h"
const Place places[AREAS] = {
    [FIELD] = {"Hearthvale", 59, 59, false},         [VAULT] = {"Cradle Hall", 8, 14, true},
    [INN] = {"Copper Kettle", 5, 5, false},          [HOME] = {"Hillside cottage", 5, 5, false},
    [HUSH] = {"The Hush Below", 11, 15, true},       [RILL] = {"Singing Rill", 10, 15, true},
    [ARCHIVE] = {"Lantern Archive", 11, 14, true},   [WINDMERE] = {"Windmere", 59, 59, false},
    [BELLWATER] = {"Bellwater Falls", 59, 59, false}};
const Site sites[SITES] = {
    [KEEPER] = {FIELD, .7, -2, 0x356885, "Orrin  /  Bellkeeper",
                "That bell has no clapper. I buried it myself. Ask Talla for a blade. Something "
                "crossed the north bridge."},
    [SMITH] = {FIELD, 7, 1, 0xa3432d, "Talla  /  Smith",
               "Take my old sword, bow and spark staff. Switch with Left or Right. Follow the blue "
               "prints by the river."},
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
               "When stone turns red, move! Hold L1 to guard or dodge sideways. Your staff can "
               "reach across a clearing."},
    [HEALER] = {FIELD, -6, 10, 0x358574, "Ivi  /  Healer",
                "There. As good as new. I kept a lamp lit for three hundred winters. Today I "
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
    [LOOM] = {HOME, 0, 4, 0xffca55, "Decor and clothes", ""},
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
    [APPLE_GREEN] = {WINDMERE, 16.56f, 32, 0x98e72f, "Green apple", ""}};
