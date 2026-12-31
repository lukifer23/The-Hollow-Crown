#include "dungeon.h"
#include "interface.h"

static void crest(int sign, const char *title) {
    panel(31, 10, 578, 49);
    icon(47, 21, 26, sign, GOLD);
    label(-320, 18, 1, GOLD, "%s", title);
    icon(562, 21, 26, sign, TEAL);
}
static void legend(const char *keys) {
    panel(14, 421, 612, 48);
    label(-320, 432, 0, CREAM, "%s", keys);
}
static void storyLeaf(int sign, const char *title, const char *text, const char *keys) {
    crest(sign, title);
    panel(14, 276, 612, 139);
    paragraph(text, 36, 291, 566, CREAM);
    legend(keys);
}
static void decision(const Footpath *f) {
    for (int i = 0; i < 2; ++i) {
        int x = 20 + i * 304;
        panel(x, 357, 296, 58);
        if (i == f->row) {
            rect(x + 7, 364, 282, 44, SELECTED, 255);
            icon(x + 18, 372, 24, I_CHECK, GOLD);
        }
        label(-x - 157, 373, 0, i == f->row ? GOLD : CREAM, "%s",
              i ? "Leave a horn" : "Carve tiny feet");
    }
}
static const char *thanks(bool horn) {
    return horn
               ? "A whole forest stops when you try the horn. At a second note they all turn back. "
                 "The little tree has a go. Then it has quite a lot more goes."
               : "You cut a line of small footprints. A longer print appears beside the last one. "
                 "The forest has come back to walk the little tree home.";
}
static void crossingKeys(const Game *g) {
    const Footpath *f = &g->foot;
    panel(13, 8, 614, 47);
    icon(25, 20, 22, I_LEAF, TEAL);
    label(55, 19, 0, GOLD, "Span %d / 3", f->leg + 1);
    label(-320, 19, 0, CREAM, "Calls %d    /    Fewest %d", f->calls, f->row);
    if (TOUCH_UI) touchButton(508,6,111,62,"Help",START);
    else label(492, 19, 0, TEAL, "Start   Help");
    bool cone = g->p.farstep & FOUND_NUT;
    bool meet = f->place < 3 && footTrack(f, f->place) == footTrack(f, f->place + 1);
    panel(14, 374, 612, 95);
    if (cone && !f->move) {
        // The cone remembers a step. Each pair lists the next position
        // of the near and far roots, counting from the left.
        for (int call = 0; call < 2; call++) {
            int x = 48 + call * 541;
            panel(x - 32, 167, 64, 118);
            if (TOUCH_UI) {
                label(-x,179,0,GOLD,"%s",call ? "High" : "Low");
                touchCell(x-32,167,64,118,TOUCH_ACTION,0,call ? Y : X);
                touchName(call ? "High whistle" : "Low whistle");
            } else label(-x, 179, 0, GOLD, "%c", call ? 'Y' : 'X');
            for (int j = 0; j < 2; j++)
                label(-x, 244 - j * 31, 0, j ? TEAL : GOLD, "%d",
                      1 + rootTrack(nextTrack(f->leg, j, call, f->beat[j])));
        }
    }
    const char *hint = f->tip >= 10            ? (f->tip == 10   ? "A   Across now."
                                                  : f->tip == 11 ? "X   Try the low whistle."
                                                                 : "Y   Try the high whistle.")
                       : f->tip == NEW_BANK    ? "Safe on the ledge. The calls have changed."
                       : f->tip == FROM_LEDGE  ? "Back at the start of this span."
                       : meet && !f->move      ? "A   Across now. The boards meet."
                       : f->tip == CANNOT_STEP ? "Still a gap. Call a root over first."
                       : f->leg == 0           ? "X   Near root       Y   Far root"
                       : f->leg == 1           ? "X   Both roots       Y   Far root"
                                               : "X   Both      Y   Near back one, far on two";
    if (TOUCH_UI) {
        const char *detail = f->tip == 10 ? "Across now" :
                             f->tip == 11 ? "Try the low whistle" :
                             f->tip == 12 ? "Try the high whistle" :
                             meet && !f->move ? "The boards meet. Step across." :
                             f->tip == NEW_BANK || f->tip == FROM_LEDGE || f->tip == CANNOT_STEP ? hint :
                             f->leg == 0 ? "Low moves the near root. High moves the far one." :
                             f->leg == 1 ? "Low moves both. High moves the far root." :
                             "Low moves both. High moves near back and far on twice.";
        label(-320,386,0,meet ? TEAL : GOLD,"%s",detail);
        label(-320,427,0,CREAM,"X   Low whistle     Y   High whistle     A   Step     B   Reset     L   Hint");
        return;
    }
    label(-320, 386, 0, meet ? TEAL : GOLD, "%s", hint);
    label(-320, 427, 0, CREAM, "X / Y   Call     A   Step     B   Reset     L   Hint");
}
static void twoKeepers(const Game *g) {
    const HedgeFight *d = &g->hedge;
    panel(12, 8, 616, 51);
    icon(26, 22, 24, I_SHIELD, GOLD);
    label(52, 20, 0, GOLD, "Guard  %d", d->guards);
    icon(470, 22, 24, I_BOW, TEAL);
    label(498, 20, 0, TEAL, "Bow  %d", d->cords);
    for (int i = 0; i < d->lives; i++)
        icon(320 - (d->lives * 15) + i * 30, 21, 24, I_HEART, d->stun ? RUST : CREAM);
    panel(12, 377, 616, 92);
    unsigned k = g->p.school;
    bool magic = handLearned(k, 0) || handLearned(k, 1) || handLearned(k, 2);
    const char *line = forkReply(g);
    if (!line) {
        if (d->draw)
            line = d->draw >= pullTime(bowLimb(&g->p)) ? "Ready. Release X at a bare buckle."
                                                       : "Hold X for the chime.";
        else if (d->guards && d->watch == WATCH_RUN)
            line = "Off the line or L as it reaches you!";
        else if (d->shot)
            line = "Catch the bolt with L as it arrives!";
        else if (d->cords && d->drawTime <= 54)
            line = "Locked on. Step away from the mark.";
        else if (d->guards && d->watch == WATCH_SETTLE)
            line = g->p.weapon == MAUL && d->age >= 24 ? "X   Break the charge with the maul."
                                                       : "Stand clear of the two lines.";
        else if (!d->guards && d->breath && !d->shock)
            line = "Bolt missed? Close in. X at the gold ring.";
        else if (barkOpen(d, 0) || barkOpen(d, 1))
            line = "A gold ring! Get close and strike.";
        else if (!d->guards && handLearned(k, BRIGHT_HAND) && !d->cool && !d->shock)
            line = "Y   Glow opens the bow's last buckles.";
        else if (d->frost)
            line = "Frost holds the root still.";
        else if (d->vine)
            line = "Sheltered against one hit.";
        else
            line = magic ? "L   Guard late     B   Dodge     Start   Pause"
                         : "Watch the lines. Catch the blow as it lands.";
    }
    if (TOUCH_UI) {
        touchDuel(g,line,d->cool,g->p.weapon == STAFF ? 152 : 248,d->frost,d->glow,d->vine);
        return;
    }
    label(-320, 389, 0, TEAL, "%s", line);
    label(32, 427, 0, CREAM, g->p.weapon == BOW ? "Hold X   Bow" : "X   Strike");
    if (!magic) {
        label(184, 427, 0, CREAM, "L   Guard       B   Dodge       Start   Pause");
        return;
    }
    const char *const hands[] = {"A   Frost", "Y   Glow", "R   Growing"};
    for (int i = 0; i < 3; i++) {
        bool learnt = handLearned(g->p.school, i);
        if (!learnt)
            continue;
        int left = i == 0 ? d->frost : i == 1 ? d->glow : d->vine;
        int x = 178 + 142 * i;
        label(x, 427, 0, left ? TEAL : d->cool ? MUTED : GOLD, "%s", hands[i]);
        if (d->cool)
            rect(x, 454, 108 * d->cool / (g->p.weapon == STAFF ? 152 : 248), 4, RUST, 255);
    }
}
static void provisions(const Game *g) {
    const Save *p = &g->p;
    crest(I_BOOK, "What you brought");
    panel(24, 73, 592, 330);
    bool shoes = p->tallrain & SHOES_ON;
    const char *items[] = {p->tallrain & FAST_KNOT ? "Mooring knot    Hold L to stay put on a root."
                           : p->tallrain & SLIP_KNOT
                               ? (shoes ? "Slip knot    Soles stop the quick roll."
                                        : "Slip knot    Roll with the root to act sooner.")
                               : "No knot    The root carries you along.",
                           shoes ? "Resin soles    More grip. Slower on firm ground."
                                 : "Bare soles    Full speed on firm ground.",
                           p->sundrift & LENS_FITTED ? "Lens    More time to guard. Less reach."
                                                     : "No lens    Keep your full reach.",
                           p->quay & PENNANT_ON ? "Pennant    A dotted line as the archer aims."
                                                : "No pennant    Watch the ring at your feet.",
                           p->pets & WALKIES ? "Sasha    A bark when the archer takes aim."
                                             : "No dog    Watch for the raised bow.",
                           "Leave by the posts to change gear."};
    for (int i = 0; i < COUNT(items); i++)
        label(44, 95 + 50 * i, 0, i == 5 ? TEAL : CREAM, "%s", items[i]);
}
static void rootMagic(const Game *g) {
    crest(I_LEAF, "Hands at the fork");
    panel(24, 73, 592, 330);
    const char *hands[] = {"A   Frost", "Y   Glow", "R   Growing"};
    const char *effect[] = {"Halt the root. Slow the bolt.", "See open buckles through bark.",
                            "Take shelter from one blow."};
    unsigned k = g->p.school;
    for (int i = 0; i < HANDS; i++) {
        bool learnt = handLearned(k, i);
        label(44, 95 + i * 58, 0, learnt ? GOLD : MUTED, "%s",
              TOUCH_UI ? hands[i]+4 : hands[i]);
        label(216, 95 + i * 58, 0, learnt ? CREAM : MUTED, "%s",
              learnt ? effect[i] : "Still to learn");
    }
    int rune = cuffHand(k);
    paragraph(
        rune < 0
            ? "No binding. If you know a hand, give it time to rest between casts. A staff helps."
        : rune == ICE_HAND ? "Frost cuff. Catch a blow with L to freeze the root. Let the cuff "
                             "rest before the next catch."
        : rune == GREEN_HAND
            ? "Growing cuff. Catch a blow with L for shelter. Give the cuff time to rest."
            : "Glow cuff. Catch a blow with L to reveal buckles. Give the cuff time to rest.",
        44, 279, 548, TEAL);
}
void farstepPanel(const Game *g) {
    const Footpath *f = &g->foot;
    unsigned k = g->p.farstep;
    static const char *const places[] = {"A heel in the moss", "A fork in the bark",
                                         "The traveling nest"};
    static const char *const readings[] = {
        "Three toes, just like the little tree's. At the first gap one print stands alone. One low "
        "call moves the near foot. A high call moves the far one.",
        "A pair of tracks on the branch. Here the low call moves BOTH roots. The high call still "
        "moves just one.",
        "Inside the nest, a note in very small writing. 'Last gap. A high call. Near foot back "
        "one, far foot ahead two. Don't drop us.'"};
    switch (f->mode) {
    case STEP_OUT:
        storyLeaf(
            I_BELL, "One Tree Behind",
            k ? "The red tent stands on the shore. Behind it, the trees are on their way somewhere."
              : "A voice in the horn. 'Farstep calling. Has anybody seen a very small tree? It had "
                "a yellow leaf this morning.'",
            "A   Sail to Farstep      B   Stay aboard");
        break;
    case STEP_BACK:
        storyLeaf(I_HOME, "The sound",
                  k & STEP_CHART ? "One leaf for Pinda. A new sort of path to put on her chart."
                                 : "Hester will keep your place. Your rubbings and the last ledge "
                                   "you reached are safe.",
                  g->p.sleeve & NETTLE_SAILED ? "A  Ship    X  Other shores    B  Stay" : "A   Back to the Long Table      B   Stay");
        break;
    case STEP_TRACK:
        storyLeaf(I_BOOK, places[f->site - HEEL_ROCK], readings[f->site - HEEL_ROCK],
                  "A   Keep the rubbing");
        break;
    case STEP_NUT:
        storyLeaf(I_LEAF, "A cone that knows",
                  "It hops before the tree does. At a crossing, read the two numbers beside each "
                  "call. Far root above, near root below. Count tracks from the left, one to five.",
                  "A   Watch the next step");
        break;
    case STEP_GATE:
        storyLeaf(I_BELL, k & TREE_ACROSS ? "A practice crossing" : "Two keepers",
                  k & TREE_ACROSS
                      ? "Room for one more little tree. Try all three spans in the fewest calls or "
                        "take on both keepers without a scratch. Your story will stand."
                      : "The big trees can carry you across. Take as long as you like. Or face the "
                        "two watch trees and break their straps. A harder way. Both will get the "
                        "little one home.",
                  "A   Calls    X   Fight    Y   Rubbings    B   Back");
        break;
    case STEP_ATLAS:
        crest(I_BOOK, "Rubbings");
        panel(36, 80, 568, 318);
        for (int i = 0; i < 3; i++) {
            label(61, 97 + 95 * i, 0, GOLD, "%d    %s", 1 + i, places[i]);
            if (TOUCH_UI) {
                label(61,137+95*i,0,CREAM,"%s",
                      i==0 ? "Low moves near. High moves far." :
                      i==1 ? "Low moves both. High moves far." :
                             "Low moves both. High moves near back and far twice.");
                continue;
            }
            label(61, 137 + 95 * i, 0, CREAM, "%s",
                  i == 0   ? "X   Near              Y   Far"
                  : i == 1 ? "X   Both             Y   Far"
                           : "X   Both             Y   Near back, far twice");
        }
        legend("A   Back to the posts");
        break;
    case STEP_SONG:
        crossingKeys(g);
        break;
    case STEP_HELP:
        crest(I_BELL, "Calling the roots");
        panel(30, 72, 580, 330);
        if (TOUCH_UI) {
            paragraph("Line up the next foot with yours, then tap Step. Tap a whistle to ride the root beneath you.",
                      54,91,532,CREAM);
            paragraph(f->leg==0 ? "Low moves the near root. High moves the far one. The arrows turn at each end." :
                      f->leg==1 ? "Low moves both roots. High moves the far one. Follow the arrows." :
                                  "Low moves both roots. High moves the near root back once and the far root ahead twice.",
                      54,200,532,GOLD);
            label(54,347,0,TEAL,"Use Hint or Reset while on the roots.");
            legend("A   Carry on     B   Back to the posts");
            break;
        }
        paragraph("Line up the next foot with yours. A takes a step. Ride a root by calling it "
                  "while you stand on it.",
                  54, 91, 532, CREAM);
        paragraph(
            f->leg == 0 ? "X moves the near root. Y moves the far one. The arrows turn at the ends "
                          "of the tracks."
            : f->leg == 1
                ? "X moves both roots. Y moves the far one alone. See which way the arrows point."
                : "X moves both roots. Y backs the near one up one step and moves the far one "
                  "ahead twice.",
            54, 200, 532, GOLD);
        label(54, 347, 0, TEAL, TOUCH_UI ? "Use Hint or Reset while on the roots." :
                                            "L   Hint     B on the roots   Reset this span");
        legend("A   Carry on     B   Back to the posts");
        break;
    case STEP_RULES:
    case STEP_PAUSE:
        if (f->notes) {
            if (f->notes == 1)
                provisions(g);
            else
                rootMagic(g);
            legend(f->notes == 1 ? "A   Play     Y   Magic     B   Back to posts"
                                 : "A   Play     Y   Rules     B   Back to posts");
            break;
        }
        crest(I_SHIELD, f->mode == STEP_PAUSE ? "A moment to think" : "Cut four straps");
        panel(30, 76, 580, 325);
        paragraph("Step off the marked line. Catch a charge or send a bolt back with L just as it "
                  "lands. B rolls. Try drawing a bolt into the guard.",
                  54, 96, 532, CREAM);
        paragraph(
            g->p.weapon == BOW
                ? "Hold X to the chime. Let go at a gold ring. Get clear of the shield first."
            : g->p.weapon == MAUL
                ? "X at a gold ring. A heavy blow can stop a charge even as the guard leans back."
                : "Press X near a gold ring when a keeper rests. A second ring means you are close "
                  "enough.",
            54, 219, 532, GOLD);
        label(54, 325, 0, TEAL, "A shield slam turns the root back.");
        label(54, 357, 0, CREAM, "Start pauses. Check your kit with Y.");
        legend(f->mode == STEP_PAUSE ? "A   Carry on    Y   Kit    B   Back to posts"
                                     : "A   Try it    Y   Kit    B   Back to posts");
        break;
    case STEP_BOUT:
        twoKeepers(g);
        break;
    case STEP_LOST:
        storyLeaf(I_SHIELD, "Out of the way",
                  "A branch scoops you up and puts you back on the bank. Nothing lost. Watch the "
                  "archer. Once the mark stops moving you can step clear.",
                  "A   Try again       B   Back to the posts");
        break;
    case STEP_WON:
        storyLeaf(I_LEAF, f->practice ? "Across again" : "Forty",
                  f->practice ? (f->row ? (g->hedge.wounds
                                               ? "Every strap open. Can you come through untouched?"
                                               : "Through both keepers without a scratch.")
                                 : f->marked ? "Across three spans. Try the short path next time."
                                             : "A quiet crossing. Not one call to spare.")
                  : f->row ? "The guard looks at his empty hands. He holds one out for the little "
                             "tree. Together they take the last step. Find them by the last stone."
                           : "There is a very small noise and then thirty-nine very big ones. On "
                             "the far side somebody has made a new mark. Go and see.",
                  "A   Back to the posts");
        break;
    case STEP_TRAIL:
        crest(I_PIN, "The next little one");
        panel(14, 276, 612, 75);
        paragraph("Leave a trail in the moss or blow a horn to bring the whole forest back.", 36,
                  287, 566, CREAM);
        legend("Left / right   Choose      A   Look      B   Wait");
        decision(f);
        break;
    case STEP_SIGN:
        storyLeaf(I_PIN, f->row ? "Leave the horn here?" : "Cut a little trail?",
                  f->row ? "One call to ask the big trees to wait. Two to bring them all back. The "
                           "whole wood will learn the sound."
                         : "Make small prints where the path turns. Each family can leave another "
                           "line alongside when they come by.",
                  "A   Leave this mark for good      B   Choose again");
        break;
    case STEP_CODA:
        storyLeaf(I_LEAF, k & HORN_TRAIL ? "Two notes" : "Side by side", thanks(k & HORN_TRAIL),
                  "A   Go and tell Hester");
        break;
    }
}
