#include "dungeon.h"
#include "interface.h"

static void topLine(int sign, const char *name) {
    panel(19, 10, 602, 53);
    icon(38, 23, 26, sign, GOLD);
    label(-320, 19, 1, CREAM, "%s", name);
    icon(575, 23, 26, sign, TEAL);
}
static void handrail(const char *keys) {
    panel(12, 422, 616, 48);
    label(-320, 432, 0, CREAM, "%s", keys);
}

static void message(int sign, const char *title, const char *text, const char *keys) {
    topLine(sign, title);
    panel(12, 273, 616, 142);
    paragraph(text, 34, 288, 572, CREAM);
    handrail(keys);
}
static void bender(const Game *g) {
    const Save *p = &g->p;
    bool fitted = p->ashbank & BAKER_RING;
    bool confirm = g->bake.mode == ASH_POLISH;
    topLine(I_HAMMER,
            confirm ? (fitted ? "Take the ring off?" : "Fit the copper ring?") : "The ring bender");
    panel(12, 218, 616, 197);
    label(36, 234, 0, GOLD, fitted ? "Now   Copper ring" : "Now   Plain grip");
    label(36, 267, 0, TEAL,
          fitted ? "Change   A quicker return after swinging."
                 : "Change   More time to catch a blow with L.");
    label(36, 300, 0, CREAM,
          fitted ? "A shorter catch on blade and maul."
                 : "Slower to swing again. Blade and maul only.");
    label(36, 334, 0, CREAM, "Spare copper from Sennet. Free to change.");
    label(36, 367, 0, MUTED, "%s", p->watchfire & FORGE_CLEAR
        ? "Spring   /   Perfect L gives longer to reply."
        : "Keeps your fittings and your magic.");
    handrail(confirm ? "A   Yes             B   Leave it"
                     : "A   Try for size             B   Leave it");
}

static void oven(const Game *g) {
    const Bakehouse *b = &g->bake;
    topLine(I_STOVE, "Borrow a little warmth");
    panel(12, 228, 616, 187);
    static const char *const names[] = {"Laundry", "School", "Drain"};
    for (int i = 0; i < 3; i++) {
        int x = 30 + 198 * i;
        if (b->row == i) {
            rect(x, 242, 182, 42, SELECTED, 255);
            icon(x + 7, 252, 22, I_PIN, GOLD);
        }
        label(-(x + 98), 249, 0, b->row == i ? CREAM : MUTED, "%s", names[i]);
    }
    const char *line =
        b->row == 0 ? (b->card ? "A wet sheet grows stiff as a board. Winnow lifts the bend away. "
                                 "There's another way."
                               : "Wool and wet linen. A hundred hands are busy above this pipe.")
        : b->row == 1
            ? (b->card ? "The chalk squeaks to a stop. Winnow puts the bend back in your hands."
                       : "There's a small shoe drying over it. Someone is practising the days of "
                         "the week.")
            : "Only a trickle into the snow. The first crocus in Ashbank grows under its mouth.";
    paragraph(line, 36, 300, 566, CREAM);
    handrail("Left / right   Pipe      A   Try      B   Wait");
}

static void pipeMeasures(const Game *g) {
    const Bakehouse *b = &g->bake;
    unsigned k = (g->p.ashbank & ~(unsigned)FEEDS) | b->preview;
    int i = b->site - WEST_TAP;
    bool lit = k & WICK_LIT;
    bool pass = lit && ashHeat(k, 0) == 0 && ashHeat(k, 2) == 4 && i == 2 &&
                (g->p.ashbank & FEEDS) == b->preview;
    topLine(i == 2 ? I_RUSH : I_STOVE, i == 0   ? "One notch   /   To the wicks"
                                       : i == 1 ? "Two notches   /   To the den"
                                                : "The brass crossover");
    if (b->card) {
        panel(12, 221, 616, 194);
        label(36, 241, 0, GOLD,
              lit ? "The wicks take two. The den needs four."
                  : "Split six into three even shares.");
        paragraph("The first tap takes heat off the road for the wicks. The second feeds the den. "
                  "Open the crossover to move one from the wicks to the den.",
                  36, 286, 562, CREAM);
        handrail("Y   See the taps     A   Set     B   Cancel");
        return;
    }
    panel(12, 224, 616, 191);
    label(-320, 235, 0, GOLD,
          lit ? "Keep two at the wicks. Four to the den."
              : "Light all three. Two measures in each.");
    const char *const names[] = {"Road", "Wicks", "Den"};
    for (int j = 0; j < 3; j++) {
        int x = 43 + j * 196;
        int amount = ashHeat(k, j);
        label(-(x + 78), 272, 0, amount == (lit ? 2 * j : 2) ? TEAL : CREAM, "%s    %d", names[j],
              amount);
        for (int n = 0; n < 6; n++) {
            rect(x + 27 * n, 308, 22, 16, 0x524151, 255);
            if (n < amount)
                rect(x + 27 * n, 308, 22, 16, GOLD, 255);
        }
    }
    label(35, 335, 0, i == 0 ? TEAL : CREAM, "First   %d", k / FEED_LEFT & 3);
    label(207, 335, 0, i == 1 ? TEAL : CREAM, "Second   %d", k / FEED_RIGHT & 3);
    label(392, 335, 0, i == 2 ? TEAL : CREAM, k & LOW_BRIDGE ? "Link   Open" : "Link   Shut");
    label(-320, 374, 0, TEAL,
          pass     ? "Whistle once down the pipe."
          : i == 2 ? "Open   One from wicks to den."
                   : "Turn the tap. Watch where the heat goes.");
    handrail(pass ? "A   Whistle      Y   Pipes      B   Wait"
                  : "Left / right     A   Set     Y   Help     B   Back");
}

static void lesson(const Game *g) {
    bool paused = g->bake.mode == ASH_HOLD;
    bool help = g->bake.card;
    if (!help) {
        bool practice = g->p.ashbank & MAIL_THROUGH;
        topLine(I_SHIELD, practice ? "Practice with Turnspit"
                          : paused ? "On the post road"
                                   : "Guard the post bag");
        panel(12, 202, 616, 212);
        label(32, 219, 0, GOLD, "%s",
              practice ? "Three corks on a scarf. No hot iron."
                       : "Three catches hold a hot iron collar.");
        paragraph("Follow the forks. Stand on his line. Press L just as he meets you, then let go. "
                  "Strike the bare catch with X. Step clear of his tail.",
                  32, 257, 574, CREAM);
    } else {
        topLine(I_BOOK, "A runner's advice");
        panel(12, 122, 616, 293);
        label(34, 136, 0, GOLD, "Keep the tins safe. B to dodge a sweep.");
        label(34, 172, 0, CREAM,
              g->p.weapon == BOW     ? "Hold X. At the chime, let go to shoot."
              : g->p.weapon == MAUL  ? "X during a charge can stop it outright."
              : g->p.weapon == STAFF ? "A staff reaches further. Magic rests less."
                                     : "Step round his shoulder after he stops.");
        const char *const hands[] = {"A   Frost slows his charge.",
                                     "Y   Glow shows a catch through armour.",
                                     "R   Growing guards the bag for one rush."};
        for (int j = 0; j < 3; j++) {
            bool known = handLearned(g->p.school, j);
            label(34, 218 + j * 34, 0, known ? TEAL : MUTED, "%s",
                  known    ? hands[j]
                  : j == 0 ? "A   Frost lesson needed"
                  : j == 1 ? "Y   Glow lesson needed"
                           : "R   Growing lesson needed");
        }
        label(34, 333, 0, CREAM, "Hands need a rest between spells.");
        label(34, 368, 0, CREAM, "%s",
              g->p.ashbank & MAIL_THROUGH ? "Just practice. The post stays safe."
                                          : "Or use the taps under the covered walk.");
    }
    handrail(paused ? "A   Resume      Y   Help      B   Leave"
                    : "A   Begin       Y   Help       B   Leave");
}

static void standGuard(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    panel(12, 9, 616, 47);
    label(28, 19, 0, u->flash ? RUST : CREAM, "Hearts   %d", u->lives);
    label(-320, 19, 0, GOLD, "Catches   %d", u->nails);
    label(491, 19, 0, TEAL, "Tins   %d", u->tins);
    panel(12, 379, 616, 90);
    const char *memo = turnMemo(g);
    if (u->draw)
        memo = u->draw >= pullTime(bowLimb(&g->p)) ? "Ready. Let go at a bare catch."
                                                   : "Hold X to the chime.";
    else if (u->state == HOUND_ARC)
        memo = "Tail sweep!";
    else if (turnBare(g) && !u->guard && turnRest(g) - u->age > 35 && u->notice < 76)
        memo = dist(u->x - u->dogX, u->z - u->dogZ) > turnReach(&g->p)
                   ? "A bare catch! Move closer."
                   : "Bare! X   Take off one catch";
    if (TOUCH_UI) {
        touchDuel(g,memo ? memo : "Guard the rush or dodge.",u->cool,
                  g->p.weapon == STAFF ? 143 : 218,u->frost,u->glow,u->vine);
        return;
    }
    if (!memo)
        memo = "L   Catch      B   Dodge      Start   Pause";
    label(-320, 390, 0, TEAL, "%s", memo);
    label(32, 427, 0, CREAM, g->p.weapon == BOW ? "Hold X   Bow" : "X   Strike");
    unsigned k = g->p.school;
    if (!handLearned(k, 0) && !handLearned(k, 1) && !handLearned(k, 2)) {
        label(183, 427, 0, CREAM, "L   Catch     B   Dodge     Start   Pause");
        return;
    }
    const char *const hands[] = {"A   Frost", "Y   Glow", "R   Growing"};
    for (int i = 0; i < 3; i++)
        if (handLearned(k, i)) {
            int x = 178 + 142 * i;
            int left = i == 0 ? u->frost : i == 1 ? u->glow : u->vine;
            label(x, 427, 0, left ? TEAL : u->cool ? MUTED : GOLD, "%s", hands[i]);
            if (u->cool)
                rect(x, 455, 108 * u->cool / (g->p.weapon == STAFF ? 143 : 218), 4, RUST, 255);
        }
}

void ashPanel(const Game *g) {
    const Save *p = &g->p;
    unsigned k = p->ashbank;
    switch (g->bake.mode) {
    case ASH_WAIT:
        message(I_BELL, "Six in the evening",
                k & BREAD_RISEN ? "There is a floury handprint on the bench. At six the palace "
                                  "will light up, and one oven will stay warm."
                                : "The bench is warm. The baker has set a single brick on a towel. "
                                  "Lint is watching "
                                  "the palace.",
                "A   Wait for the bell      B   Stay here");
        break;
    case ASH_OVEN:
        oven(g);
        break;
    case ASH_MIX:
    case ASH_POLISH:
        bender(g);
        break;
    case ASH_LEVER:
        pipeMeasures(g);
        break;
    case ASH_POST:
        message(I_PACK, "The ridge post",
                "He can smell the wax. See the collar? It gets hotter every time he stops. Stand "
                "with me at the red gate or call him off with the gallery taps.",
                "A   I'll help      B   Leave");
        break;
    case ASH_LESSON:
    case ASH_HOLD:
        lesson(g);
        break;
    case ASH_RUN:
        standGuard(g);
        break;
    case ASH_LOST:
        if (k & MAIL_THROUGH) {
            message(I_PAW, "Behind the gate",
                    "Three corks back on the scarf. The tins are empty and Turnspit is wagging his "
                    "tail.",
                    "A   Try again      B   Leave");
            break;
        }
        message(I_PAW, "A step behind the gate",
                g->bake.dog.tins ? "Safe on this side. He turns late on the second run. Try to "
                                   "catch him as he reaches you, or come round to the gallery."
                                 : "Out of tins. The wax draws him to the bag. Get on his line and "
                                   "stop him before he gets there. The taps can call him off too.",
                "A   Try again      B   Leave");
        break;
    case ASH_RETURN:
        message(I_PAW, "Three corks",
                g->bake.dog.scorch ? "Sennet gathers up the practice tins. Turnspit takes the "
                                     "scarf back for another go."
                                   : "Not a mark on the tins. He brings you the scarf, all three "
                                     "corks, and somebody's slipper.",
                "A   Back to the road");
        break;
    case ASH_WON:
        message(I_PAW, k & COURAGE_ROAD ? "Three little clicks" : "One long whistle",
                k & COURAGE_ROAD ? "He shakes his ears. Then, very carefully, he picks up the bag "
                                   "by the corner without a stamp."
                                 : "The sound goes all the way down. A nose goes up. By the time "
                                   "we reach the warm stones, he's asleep.",
                "A   Back to the road");
        break;
    case ASH_LOAF:
        message(I_STOVE, "A loaf shaped like a lark",
                "Lint sets it on the sill. The wings crack. One crumb falls in the snow. Winnow "
                "opens the window a little wider.",
                "A   Back to Ashbank");
        break;
    }
}
