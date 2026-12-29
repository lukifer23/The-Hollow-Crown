#include "winterview.h"

static const char *inHerHand(const Save *p) {
    switch (veskaAnswer(p->audience)) {
    case SEALED_REPLY:
        return "The red seal lies beside a ledger. Her hand is quite small. 'Sixth night. "
               "Kept the east line open. Took the fire from the loft. The boy can sleep with "
               "his father. There is room on the rope.'";
    case NO_NAME:
        return "You wouldn't give me a name. I have one for you. Sivren. Six nights he slept "
               "on the rope with his boy. I needed his fire for the east line. Two more turns "
               "of the screw and the wall would have split.";
    case ROPE_PROOF:
        return "I know what you saw on the rope. The bell his father made was true. So was the "
               "sound the wall made when the ice got in. I could put Sivren in the bell room. "
               "I couldn't move a street.";
    case WAX_PROOF:
        return "Eleven nights. You read the seals. I kept the east line open. The next week "
               "I shut the loft again. There wasn't a split in the wall then.";
    case PIPE_PROOF:
        return "You looked through the glass both ways. Good. Once I sent the street below "
               "us every fire in the loft. You can still see where the ice nearly parted the wall.";
    case MY_TRIAL:
        return "Four bells. You did very well. On the sixth night of the frost I had two men "
               "as good as you. I had to send them home. One had put his hand through the glass "
               "trying to open it.";
    default:
        return "You held the relay through my order. I have the record here. A box of hot "
               "bricks. How heavy do you suppose a box of hot bricks feels on the sixth night?";
    }
}

static const char *herAccount(const Save *p) {
    if (veskaAnswer(p->audience) == SEALED_REPLY)
        return "Three pages on. 'Thaw. Wall sound. Sivren has asked again who signs my orders. "
               "Keep his shutters down one more night.' Below it in fresh ink. 'The key is under "
               "my glove. You will still need somebody who knows how to turn it.'";
    return "The thaw came on the seventh morning. He asked me, in front of the whole yard, "
           "who had signed my order. I made him wait another night. I wanted them to hear him "
           "ask me for his fire back.";
}

static const char *cartHour(const Save *p) {
    if (tenderHours(p))
        return "The brick cart leaves for the drying room now.";
    switch (chosenRepair(p)) {
    case OLD_FLOAT:
        return "Ride to the drying room at six this evening.";
    case NEW_JAWS:
        return "Ride to the drying room at six in the morning.";
    default:
        return "Ride to the drying room at noon.";
    }
}

static void breakfastOffer(const Game *g) {
    static const char *const menu[] = {"The heel of the loaf", "Toast with a crooked corner",
                                       "Pie with two lids"};
    bool dawn = breakfastHour(&g->p);
    palaceHead("The first ordinary morning");
    panel(14, 207, 612, 211);
    label(35, 221, 0, GOLD, "Winnow saved the best bits.");
    label(35, 256, 0, CREAM, "%s",
          dawn ? "Breakfast is on the table." : "Stay till seven for breakfast. Time will pass.");
    for (int i = 0; i < 3; i++)
        palaceChoice(292 + 38 * i, g->palace.row == i, menu[i]);
    palaceKeys(dawn ? "Move   Choose     A   Eat     B   Back"
                    : "Move   Choose     A   Stay and eat     B   Back");
}

static void after(const Game *g) {
    const char *const line[] = {
        "Malka takes the other heel. It takes her a long time to put the butter on. "
        "The bell rings halfway through. She goes on putting the butter on.",
        "Lint holds the toast up to the light. One corner makes the shadow of a dog. "
        "We take a bite from the other end, very carefully.",
        "A mouse stands up on the handle of my spoon. I turn the pie over for him. "
        "We eat our way down from opposite sides and meet in the middle."};
    int dish = (g->p.palace & DAWN_PLATE) / PLATE_STEP;
    char thanks[96];
    if (g->palace.result)
        snprintf(thanks, sizeof thanks, "+%d XP     Health full     A   Get up", g->palace.result);
    else
        snprintf(thanks, sizeof thanks, "XP full     Health full     A   Get up");
    palaceWords("The first ordinary morning", line[dish - 1], thanks);
}

void morningPanel(const Game *g) {
    const Save *p = &g->p;
    const Palace *w = &g->palace;
    bool sealed = veskaAnswer(p->audience) == SEALED_REPLY;
    bool names = p->debt & ALL_THE_NAMES;
    bool street = p->audience & ON_THE_STREET;
    bool local = p->palace & STREET_FIRES;
    switch (w->mode) {
    case LAST_ORDER:
        palaceWords(sealed ? "The ledger under the seal" : "Veska   /   The speaking pipe",
                    inHerHand(p), "A   More     B   Leave");
        break;
    case QUEENS_ACCOUNT:
        palaceWords(sealed ? "A line in new ink" : "Veska", herAccount(p),
                    "A   Hear the offers     B   Back");
        break;
    case HEAR_STREET:
        palaceWords("Sivren   /   A fire in each street",
                    names
                        ? "You read our names. We'll sign them here. Break the shaft into three. "
                          "Each street keeps its fire. In a cold week we'll send a cart of hot "
                          "bricks to whoever needs it. They'll have to wait for the wheels."
                        : "We settled the bill together. Now let each street hold its fire. Break "
                          "the shaft into three. We'll send hot bricks across in a cold week. "
                          "I wish I could promise how fast a cart goes through snow.",
                    "A   Hear the other offer     B   Back");
        break;
    case HEAR_WATCH:
        palaceWords("Malka   /   A public hearth",
                    street ? "My key's in the street. Give the other one to the watch. Keep the "
                             "shaft whole and we'll send heat across in a breath. Two hands to "
                             "shut a line. Two people out of bed every night."
                           : "I swore I'd have a witness. Fit a second lock. We can send heat "
                             "straight to a broken wall, but we'll need both keys to close a line. "
                             "And two people to sit up with them. Every night.",
                    "A   Consider both     B   Back");
        break;
    case HEAR_BOTH:
        palaceHead("Who holds the fire?");
        panel(14, 220, 612, 200);
        label(36, 235, 0, CREAM, "The Queen has left her key on the table.");
        palaceChoice(270, !w->row, "District fires and a promise of aid");
        palaceChoice(311, w->row, "A public hearth with two stewards");
        label(36, 370, 0, GOLD, "%s",
              w->row ? "Heat moves quickly. The watch never ends."
                     : "No outside shutoff. Help comes by cart.");
        palaceKeys("Move   Choose     A   Read terms     B   Hear again");
        break;
    case SIGN_SETTLEMENT:
        palaceWords(w->row ? "Fit the second lock?" : "Divide the shaft?",
                    w->row ? "The first lamp goes to a steward, the second to a witness. They'll "
                             "mend the watch room. I can ride up with them after breakfast. "
                             "Once the lock goes on, it stays."
                           : "The loft will get a new window. Each district will keep bricks ready "
                             "for the others. I can ride to work with the cart after breakfast. "
                             "I can't join the shaft again.",
                    "A   Sign for good     B   Reconsider");
        break;
    case CARRY_KEYS:
        palaceWords(local ? "Three pieces of iron" : "Two names in the book",
                    local ? "Three sharp blows below the floor. The wheel still turns. On the "
                            "other end of the pipe, a boy asks his father if he can leave the "
                            "window open. Winnow has a stool for me outside her bakery."
                          : "The second lock slides into place. Two signatures. The first name "
                            "starts out rather large. It has to get smaller towards the end to "
                            "leave room. Winnow has a stool for me outside her bakery.",
                    "Lift to the court     A   Back");
        break;
    case FIRST_SEAT:
        palaceWords("A place at the table",
                    local ? "Sivren's boy is having his first breakfast by the new window. Malka "
                            "sent up six bricks. Winnow sent them back with bread on top. They're "
                            "arguing over which end of the cart to put the butter."
                          : "There's a kettle in the mended watch room. Winnow has sent the first "
                            "pot of tea up with the new shift. Malka brings it down again. She "
                            "says it has had long enough to stand.",
                    "A   See what's for breakfast     B   Later");
        break;
    case PASS_BREAD:
        breakfastOffer(g);
        break;
    case AFTER_BREAD:
        after(g);
        break;
    case DAY_SERVICE: {
        static const char *const orders[] = {"One heel, cut thick.", "One dog-shaped corner.",
                                             "One pie with two lids."};
        if (w->site == HOT_SPRING) {
            palaceHead(local ? "The last brick" : "The third lamp");
            panel(14, 218, 612, 198);
            label(35, 232, 0, GOLD, "Feet in. Health, stamina and mana restored.");
            paragraph(local ? "Nub has left a brick by the spring. A wet sock is drying on it."
                            : "Two lamps went to Ashbank. Nub left the third here so the watch "
                              "could find the spring.",
                      35, 269, 566, CREAM);
            paragraph(local ? cartHour(p) : "Ride with the watch to the speaking table.",
                      35, 359, 566, CREAM);
            palaceKeys(local && !tenderHours(p) ? "X   Wait and ride     A or B   Stay"
                                                : "X   Ride along     A or B   Stay");
            break;
        }
        palaceHead("A seat of my own");
        panel(14, 262, 612, 154);
        int dish = (p->palace & DAWN_PLATE) / PLATE_STEP;
        label(35, 276, 0, GOLD, "Winnow knows my order. %s", orders[dish - 1]);
        paragraph(
            local ? cartHour(p)
                  : "The watch is going up. I can ride the lift with them to the speaking table.",
            35, 321, 563, CREAM);
        palaceKeys(local && !tenderHours(p) ? "A   Wait and ride     B   Stay here"
                                            : "A   Ride along     B   Stay here");
        break;
    }
    }
}
