#include "game.h"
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
    [STORE] = {HOME, 3, 2, 0x8beffe, "Tea cupboard", ""},
    [LEAVE] = {HOME, 0, -4, 0xffdf99, "Back to Brindlewick", ""},
    [LOOM] = {HOME, 0, 4, 0xffca55, "Choose cottage decor", ""},
    [BURROW] = {FIELD, -10, 21, 0xe79a55, "Reed the rabbit", ""},
    [LANTERN] = {FIELD, -21, 19, 0xff994e, "The flood lantern", ""},
    [HIVE1] = {FIELD, -16.5f, -7.6f, 0xffc74c, "Collect honeycomb", ""},
    [HIVE2] = {FIELD, 13, 15, 0xffc74c, "Collect honeycomb", ""},
    [GLASS1] = {FIELD, -13, 38, 0x63efff, "Mine sky glass", ""},
    [GLASS2] = {FIELD, 17, 52, 0x63efff, "Mine sky glass", ""}};
