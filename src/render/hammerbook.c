#include "dungeon.h"
#include "interface.h"
#ifdef DF_IOS_PORT
#include "DFYard.h"
#endif
#include <stdio.h>
#include <string.h>

// The bench and the roll use the same names as the pack and the Skills page.
static void keys(const char *s) {
    panel(14, 420, 612, 47);
    label(-320, 431, 0, CREAM, "%s", s);
}
static void title(const char *s, int image) {
    panel(21, 14, 598, 391);
    icon(41, 34, 39, image, GOLD);
    label(94, 35, 1, GOLD, "%s", s);
}
static void option(int i, const char *name, const char *detail, int symbol, int row) {
    int y = 118 + 81 * i;
    rect(42, y, 556, 71, row == i ? SELECTED : 0x192942, 254);
    if (row == i)
        rect(42, y, 4, 71, GOLD, 255);
    icon(59, y + 19, 34, symbol, row == i ? GOLD : TEAL);
    label(112, y + 6, 0, row == i ? GOLD : CREAM, "%s", name);
    label(112, y + 35, 0, MUTED, "%s", detail);
    touchCell(42, y, 556, 71, TOUCH_BENCH_ROW, i, 0);
    touchName(name);
    touchStatus(detail, row == i);
}
static void card(const Game *g) {
    const Workshop *b = &g->bench;
    const Save *p = &g->p;
    title("Talla's bench", I_HAMMER);
    label(48, 80, 0, TEAL, "The forge   /   Brindlewick");
    const char *job = !hammerOpen(p)             ? "Earn the knitted owl at Owlhold first"
                      : p->hammer & HAMMER_HOME  ? "Ask about the new heel"
                      : p->hammer & MEND_HAMMER  ? "Give Talla the bent spring"
                      : p->hammer & HEARD_HAMMER ? "Ask about the inspection walk"
                                                 : "Something knocks under the west yard";
    option(0, "The second hammer", job, I_BELL, b->row);
    option(1, "Fit the bow", "Try a different pull or bind Glow", I_BOW, b->row);
    option(2, "Spare roll", "Keep a second choice of gear handy", I_PACK, b->row);
    if (b->until)
        label(-320, 365, 0, RUST, "Ask Brock at Owlhold about the wardens.");
    keys("Up / Down    Choose        A    Open        B    Forge");
}
static void story(const Game *g) {
    const Workshop *b = &g->bench;
    bool done = b->mode == BENCH_REPLY;
    title(done ? "Half a boot" : "One blow too many", I_BELL);
    if (done) {
        paragraph(
            "Talla unwinds the spring. Out drops a curl of black leather, with half a nail in it.",
            48, 96, 532, CREAM);
        paragraph("'There's only one warden who wears her heels down on the inside. She practises "
                  "every night. Who do you suppose gives her a day off?'",
                  48, 194, 532, CREAM);
        label(48, 308, 0, GOLD, "'Well then. I will.'");
        label(48, 352, 0, TEAL, "%s",
              b->claimed ? "A new heel for Dot. A free day beside a tree."
                         : "The spring holds now. Try either way again.");
    } else {
        paragraph(
            "'When the hammer drops you hear it twice. Once on the floor. Then under your feet.'",
            48, 97, 530, CREAM);
        paragraph("'There's a spring down there. You could catch the arm on the way down. Or stay "
                  "out of its way and take the inspection walk.'",
                  48, 195, 530, CREAM);
        paragraph("Owlhold. The west yard. Find the brass rail beyond the bench on the left.", 48,
                  318, 530, TEAL);
    }
    keys("A    Back to the bench");
}
// A tendon and two limbs. The string follows the same draw limit as
// the field bow. The shaft runs against a ruler of actual field ranges.
static void stroke(float x, float y, float ex, float ey, float w, Color c) {
    float scale = w / fmaxf(.1f, dist(ex - x, ey - y));
    float dx = (ey - y) * scale, dy = (x - ex) * scale;
    Point a = {x - dx, y - dy}, b = {x + dx, y + dy}, d = {ex - dx, ey - dy},
          e = {ex + dx, ey + dy};
    inkFace(a, b, d, c, 255);
    inkFace(d, b, e, c, 255);
}
static int fitting(const Workshop *b, const Save *p) {
    return b->choice == LIMBS ? (int)(p->hammer & LIMB_MASK) : b->choice;
}
#if defined(__APPLE__)
// The string follows the nock up to the brace point. Bend each limb
// around the wrapped grip and keep the two horn tips tied to the cord.
static void practiceBow(float pull, float nock, Color wood, bool lantern) {
    for (int s=-1;s<=1;s+=2) {
        float x=111, y=201+s*9;
        for (int j=1;j<=10;j++) {
            float u=j*.1f;
            float a=111+6*u-(24+16*pull)*u*u+4*u*u*u*u*u;
            float b=201+s*(9+u*(57-10*pull));
            float r=4.6f-2.9f*u;
            stroke(x,y,a,b,r+1,0x502f29);
            stroke(x,y,a,b,r,j==6||j>=9 ? GOLD : wood);
            stroke(x+r*.4f,y,a+r*.4f,b,.74f,CREAM);
            x=a;
            y=b;
        }
        stroke(x,y,nock,201,.85f,CREAM);
        stroke(x-2,y,x+3,y+2*s,1.7f,GOLD);
        if (lantern) icon(98,192+34*s,18,I_SUN,GOLD);
    }
    rect(105,187,13,28,0x77472c,255);
    for (int i=190;i<=211;i+=5)
        stroke(106,i,117,i+2,1.35f,0xd38349);
    rect(104,185,15,4,GOLD,255);
    rect(104,214,15,4,GOLD,255);
}

static void trialShaft(float x) {
    stroke(x,201,x+58,201,2.4f,0xc98747);
    stroke(x,200,x+58,200,.88f,CREAM);
    stroke(x+53,201,x+57,201,3,0xf2c785);
    for (int s=-1;s<=1;s+=2) {
        inkFace((Point){x+4,201+s*9},(Point){x+9,201+s*1},(Point){x+24,201+s*1},TEAL,255);
        inkFace((Point){x+4,201+s*9},(Point){x+15,201+s*9},(Point){x+24,201+s*1},0x49b9ac,255);
        inkFace((Point){x+55,201+s*7},(Point){x+58,201},(Point){x+69,201},s<0?CREAM:GOLD,255);
    }
}

static void practiceLine(const Workshop *b, int limb, bool lantern, int limit) {
    float back=appleDisplay.ride.age;
    float u=clamp((b->draw-NOCKED-(b->arrow ? 0 : back))/pullTime(limb),0,1);
    bool full=b->draw==limit;
    float length=weapon(BOW)->reach+stringExtra(limb)*u;
    float range=156+14*length;
    float flight=b->arrow ? 55-b->arrow-back : 0;
    float start=87-28*u;
    float x=start+(range-69-start)*clamp(flight/17,0,1);
    float nock=fminf(x,87);
    bool arrived=flight>=17;
    Color wood=limb==HORN_BOW ? RUST : limb==WILLOW_BOW ? 0xb5db67 : 0xedc991;
    rect(47,120,548,173,0x142033,244);
    rect(156,241,421,2,0x526280,255);
    for (int i=0;i<=30;i++) {
        int at=156+14*i;
        if (i%5) {
            rect(at,242,1,6,0x667692,255);
            continue;
        }
        rect(at,240,2,15,MUTED,255);
        label(-at,259,0,arrived && length==i ? GOLD : MUTED,"%d",i);
    }
    if (arrived) {
        int end=(int)roundf(range);
        rect(end-1,212,3,31,GOLD,255);
        inkFace((Point){end-5,233},(Point){end+5,233},(Point){end,241},GOLD,255);
        if (full && lantern) icon(end-16,148,32,I_SUN,GOLD);
    }
    practiceBow((87-nock)/28,nock,wood,lantern);
    trialShaft(x);
    char message[96];
    if (arrived) snprintf(message,sizeof message,"Reached %.0f steps",length);
    else snprintf(message,sizeof message,"%s",b->arrow ? "In flight" : full ?
                  "Full pull. Release Shoot." : "Hold Shoot until the bell.");
    label(-320,307,0,full ? GOLD : TEAL,"%s",message);
    label(-320,357,0,MUTED,"%s",b->arrow ? "In the field, hold Draw. Drag to aim and lift to fire." :
                                          "Slide off Shoot to lower the bow.");
    appleDisplay.readingFrame=(DFPrompt){47,82,548,301};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s trial. %s%s Slide off Shoot to cancel.",
             limbName(limb),message,b->arrow ? "." : "");
#ifdef DF_REPLAY_AUDIT
    appleDisplay.range.nock=nock;
    appleDisplay.range.tail=x;
    appleDisplay.range.tip=x+69;
#endif
}
#endif

static void sample(const Game *g) {
    const Workshop *b = &g->bench;
    int limb = fitting(b, &g->p), limit = NOCKED + pullTime(limb);
    bool lantern = b->choice == LIMBS ? !(g->p.hammer & ARROW_LIGHT) : g->p.hammer & ARROW_LIGHT;
    title(lantern ? "Firefly range" : "The practice line", I_BOW);
    label(48, 84, 0, TEAL, "%s   /   Try it free", limbName(limb));
#if defined(__APPLE__)
    if (TOUCH_UI) {
        practiceLine(b,limb,lantern,limit);
        keys("Hold R2    Shoot      B    Back without paying");
        return;
    }
#endif
    float u = clamp((b->draw - NOCKED) / (float)pullTime(limb), 0, 1);
    float tension = b->arrow ? 0 : u;
    bool full = b->draw == limit;
    Color dye = limb == HORN_BOW ? 0xff976c : limb == WILLOW_BOW ? 0xb5db67 : 0xedc991;
    int nock = 90 - 31 * tension;
    rect(47, 120, 548, 173, 0x142033, 244);
    for (int s = -1; s <= 1; s += 2) {
        float end = 94 - 13 * tension;
        int y = 204 + s * (65 - 9 * tension);
        stroke(111, 204, 108, 204 + 29 * s, 5, dye);
        stroke(108, 204 + 29 * s, end, y, 3, dye);
        stroke(end, y, nock, 204, 1, CREAM);
        if (lantern)
            icon(98, 194 + s * 34, 20, I_SUN, full ? CREAM : GOLD);
    }
    for (int i = 0; i <= 30; i += 5) {
        int x = 156 + 14 * i;
        rect(x, 247, 2, 10, MUTED, 255);
        label(-x, 259, 0, MUTED, "%d", i);
    }
    float length = weapon(BOW)->reach + stringExtra(limb) * u;
    float reach = 156 + 14 * length;
    int x = b->arrow ? 89 + (reach - 156) * clamp((55 - b->arrow) / 17.f, 0, 1) : nock;
    rect(x, 202, 60, 4, CREAM, 255);
    inkFace((Point){x + 57, 196}, (Point){x + 69, 204}, (Point){x + 57, 212}, GOLD, 255);
    rect(x + 3, 196, 7, 16, TEAL, 255);
    if (full && lantern && b->arrow && b->arrow < 38)
        icon(reach - 21, 182, 44, I_SUN, GOLD);
    if (b->arrow)
        label(-320, 307, 0, full ? GOLD : CREAM, "Reached %.0f steps", length);
    else
        label(-320, 307, 0, full ? GOLD : TEAL, "%s",
              full ? "Full pull. Release R2." : "Hold R2 until the bell.");
    label(-320,357,0,MUTED,"In the field hold L1 and R2. Let R2 go.");
    keys("R2    Try a shot        B    Back without paying");
}
static const char *limbWords(int limb) {
    return limb == HORN_BOW     ? "Longest shot. Needs room to pull."
           : limb == WILLOW_BOW ? "Quick to draw. Best at close range."
                                : "The old reach and a steady pull.";
}
// Keep both arrows clear of the footer even at 310 safe points.
// An equipment review or confirmation shows only the chosen value.
static void picker(int top, const char *choice) {
    touchButton(45,top,115,69,"Previous",LEFT);
    touchStatus(choice,false);
    rect(165,top+6,307,57,SELECTED,255);
    label(-319,top+22,0,GOLD,"%s",choice);
    touchButton(477,top,116,69,"Next",RIGHT);
    touchStatus(choice,false);
}
static void ordering(const Game *g) {
    const Workshop *b = &g->bench;
    const Save *p = &g->p;
    int limb = fitting(b, p), old = p->hammer & LIMB_MASK;
    bool glass = b->choice == LIMBS, remove = glass && (p->hammer & ARROW_LIGHT);
    bool purchased = glass ? p->hammer & ARROW_GLASS : p->hammer & PAID_LIMBS;
    const char *trouble = bowOrder(p, b->choice);
    title(glass ? "Firefly binding" : "Fit the bow", glass ? I_SUN : I_BOW);
    icon(464, 39, 24, I_COIN, GOLD);
    label(497, 40, 0, GOLD, "%d", p->gold);
    label(48, 92, 0, MUTED, "%s",
          holds(p, BOW) ? "Hopscotch stays in hand. Fit the other bow."
                        : "Pick the limbs and the binding separately.");
    const char *name = remove ? "Lift the glass" : glass ? "Bind Glow" : limbName(limb);
    if (TOUCH_UI && b->mode == BENCH_ORDER) {
        picker(119,name);
    } else {
        rect(45, 130, 548, 48, SELECTED, 255);
        label(-320, 141, 0, GOLD, TOUCH_UI ? "%s" : "<    %s    >", name);
    }
    if (!glass) {
        int reach = weapon(BOW)->reach;
        label(50, 192, 0, MUTED, "Now     %s", limbName(old));
        label(271, 192, 0, MUTED, "%.2f s    /    %d steps", (NOCKED + pullTime(old)) * DT,
              reach + stringExtra(old));
        label(50, 223, 0, TEAL, "Try       %s", limbName(limb));
        label(271, 223, 0, TEAL, "%.2f s    /    %d steps", (NOCKED + pullTime(limb)) * DT,
              reach + stringExtra(limb));
        label(50, 265, 0, CREAM, "%s", limbWords(limb));
    } else {
        paragraph(remove ? "Take the light off your arrows. The glass stays in the socket. "
                           "Switch Glow back on here for free."
                         : "Full shot from five steps away. Leave light and stop nearby small "
                           "attackers mid-swing. Six seconds to recharge.",
                  50, 193, 533, CREAM);
    }
    label(50, 310, 0, GOLD, "Sky glass   %d", stock(p, SKY_GLASS));
    label(245, 310, 0, TEAL, "%s",
          purchased ? "Free to change"
          : glass   ? "Costs one glass once"
                    : "One glass and 8 coins once");
    bool fitted = b->until && b->note == WORK_DONE;
    bool missing = !purchased && !stock(p, SKY_GLASS) && (p->flags & ARMED) &&
                   (glass ? (p->school & PAN_LESSON) != 0 : limb != old);
    if (fitted)
        label(-320, 355, 0, TEAL, "Fitted. Try it in the west yard.");
    else if (missing)
        label(-320, 355, 0, RUST, "%s",
              !inPantry(p, SKY_GLASS) ? "Mine sky glass or buy it from Vico."
              : recipeSource(g, SKY_GLASS) == CLASS_PANTRY ? "Fetch sky glass from Willowwood School."
                                                          : "Fetch sky glass from your pantry.");
    else if (trouble)
        label(-320, 355, 0, RUST, "%s", trouble);
    else if (!purchased && b->mode == BENCH_PAY)
        label(-320, 355, 0, TEAL, "Afterwards    %d sky glass    %d coins",
              stock(p, SKY_GLASS) - 1, p->gold - (glass ? 0 : LIMB_COST));
    else
        label(-320, 355, 0, TEAL, "%s", purchased ? "Try it. Change it back any time."
                                                 : "One payment. Keep the parts.");
    keys(b->mode == BENCH_PAY ? "A    Confirm       B    Cancel"
                              : "Left / Right    X   Try    A   Review    B   Back");
}
static const char *pinName(int id) {
    return id ? marks[markSkill(id)].name : "-";
}
static const char *handText(unsigned k, int i) {
    static const char *const hands[][2] = {
        {"Open hand", "Cold seal"}, {"Beacon", "Flash"}, {"Shelter", "Long roots"}};
    return handLearned(k, i) ? hands[i][!!(k & (LONG_FROST << i))] : "-";
}
static const char *guardText(const Save *p) {
    static const char *const guards[] = {"Plain cuff", "Frost cuff", "Glow cuff", "Root cuff"};
    return guards[cuffHand(p->school) + 1];
}
// Keep both sets readable at once. Even a roll with all four found
// weapons has room for the names the traveler knows from the pack.
const char *rollText(const Save *p, int row) {
    switch (row) {
    case 0:
        return p->weapon ? gearName(p, p->weapon) : "-";
    case 1:
        return gearName(p, SWORD);
    case 2:
        return gearName(p, BOW);
    case 3:
        return gearName(p, STAFF);
    case 4:
        return p->maul ? gearName(p, MAUL) : "-";
    case 5:
        return gripName((p->trials / FITTING) & 3);
    case 6:
        return limbName(p->hammer & LIMB_MASK);
    case 7:
        return pinName(p->sunMark);
    case 8:
        return pinName(p->moonMark);
    case 9:
        return guardText(p);
    case 10:
        return !handLearned(p->school, BRIGHT_HAND) ? "-"
               : !(p->hammer & ARROW_LIGHT)         ? "Off"
               : holds(p, BOW)                      ? "Other bow"
                                                    : "Firefly";
    default:
        return handText(p->school, row - 11);
    }
}
static void roll(const Game *g) {
    const Save *p = &g->p;
    const Workshop *b = &g->bench;
    const char *trouble = rollTrouble(g);
    Save other;
    bool paired = layOut(p, &other);
    static const char *const rows[] = {"In hand",  "Blade",     "Bow",  "Staff",  "Maul",
                                       "Sunsteel", "Bow limbs", "Sun",  "Moon",   "Cuff",
                                       "Arrows",   "Frost",     "Glow", "Growing"};
    title("Spare roll", I_PACK);
    if (TOUCH_UI) touchButton(401,8,188,62,b->page ? "See weapons" : "See magic",X);
    else label(390, 37, 0, MUTED, "X   %s", b->page ? "See weapons" : "See magic");
    label(55, 75, 0, MUTED, "%s", b->page ? "Magic" : "Weapons");
    label(184, 75, 0, GOLD, "Now");
    label(382, 75, 0, TEAL, "%s", paired ? "Remembered" : "Empty");
    for (int i = 0; i < 7; i++) {
        int y = 105 + i * 26, row = b->page * 7 + i;
        const char *current = rollText(p, row);
        const char *saved = paired ? rollText(&other, row) : "";
        bool different = paired && strcmp(current, saved);
        if (i & 1)
            rect(45, y, 549, 26, 0x1f3048, 216);
        if (different)
            rect(44, y + 4, 4, 17, GOLD, 255);
        label(55, y, 0, different ? GOLD : MUTED, "%s", rows[row]);
        label(184, y, 0, CREAM, "%s", current);
        if (paired)
            label(382, y, 0, TEAL, "%s", saved);
    }
    if (!paired)
        paragraph(p->spare ? "Some gear is missing. Nothing changed."
                           : "Keep a list of your choices here. Both sets use the same pack.",
                  382, 106, 200, MUTED);
    const char *actions[] = {"Trade places", "Remember this set", "Forget the spare"};
    int row = paired ? b->row : 1;
    if (trouble) {
        paragraph(trouble, 53, 309, 529, RUST);
        label(53, 362, 0, MUTED, TOUCH_UI ? "To return, tap Roll in Sunmarks." :
              "Back here from Sunmarks with X.");
    } else if (b->mode != BENCH_ROLL) {
        label(-320, 303, 0, GOLD, "%s?", actions[row]);
        label(-320, 346, 0, CREAM, "%s",
              row == 0              ? "Keep today's choices in the other roll."
              : row == 1 && !paired ? "Keep these choices for later."
                                    : "Lose only the old list. All gear stays yours.");
    } else {
        label(-320, 303, 0, GOLD, "%s",
              b->until && b->note == WORK_CHANGED  ? "Swapped. Ready to try."
              : b->until && b->note == WORK_TIED   ? "Saved the list."
              : b->until && b->note == WORK_FORGOT ? "Roll empty. Pack unchanged."
              : b->until && b->note == WORK_SAME   ? "These are the same."
                                                   : "Look over both lists before changing.");
        if (paired && TOUCH_UI) {
            picker(332,actions[row]);
        } else {
            rect(47, 345, 546, 43, SELECTED, 255);
            label(-320, 354, 0, CREAM, paired ? "<    %s    >" : "%s", actions[row]);
        }
    }
    keys(trouble                 ? "B    Back"
         : b->mode != BENCH_ROLL ? "A    Confirm        B    Cancel"
                                 : "Left / Right    Choose       A    Review       B    Back");
}
static void floorRules(const Game *g) {
    const Workshop *b = &g->bench;
    unsigned k = g->p.hammer;
    if (b->mode == FLOOR_CHOICE) {
        title("The second hammer", I_HAMMER);
        label(45, 78, 0, TEAL, "%s",
              k & MEND_HAMMER ? "The floor holds. Dot can set it up again."
                              : "A double knock. A spring kicking back.");
        option(0, "Inspection walk",
               k & BRAKED_HAMMER ? "Spring reset. Try another circuit."
                                 : "Take the weight off the floor.",
               I_MEND, b->row);
        option(1, "Loose hammer",
               k & CLEAN_HAMMER    ? "Caught all three without a hit."
               : k & CAUGHT_HAMMER ? "Caught. Try a clean round."
                                   : "Three catches. No harm outside.",
               I_SHIELD, b->row);
        paragraph(TOUCH_UI ? "Tap Pause to stop the floor. Leave to try the other way." :
                  "You can step off and try the other way. Start stops the floor.", 44, 302, 540,
                  MUTED);
        keys("Up / Down   Choose       A   Look       B   Leave");
    } else if (b->row == 0) {
        title("Inspection walk", I_MEND);
        paragraph(TOUCH_UI ? "Stand at the foot of the middle tread. Hold Brake until it sinks." :
                  "Stand at the foot of the middle tread. Hold A until it sinks. The brake will "
                  "take the weight.",
                  48, 94, 540, CREAM);
        paragraph(TOUCH_UI ? "Walk up to a wheel and tap Turn. Its neighbours move too. Lead the light from left to right." :
                  "Walk up to the wheels. A turns the one in front of you and its neighbours. Lead "
                  "the light from left to right.",
                  48, 192, 540, CREAM);
        paragraph(
            g->p.pets & WALKIES
                ? (TOUCH_UI ? "Tap Call Sasha to let her hold the brake. She knows just where to sit." :
                   "Y calls Sasha to the brake. She knows just where to sit.")
                : "Find the return spring at the foot of the left tread. Nothing here is timed.",
            48, 305, 540, TEAL);
        keys("A    Take the walk        B    Back");
    } else {
        title("Loose hammer", I_SHIELD);
        label(46, 86, 0, TEAL, "Three hits end practice. Keep all three bells.");
        paragraph(TOUCH_UI ? "Move onto the stripes. Hold Guard just before the blow lands to catch it, or tap Dodge to roll clear." :
                  "Move onto the striped wood. Tap L1 just before the blow lands to catch it. B "
                  "dodges away.",
                  46, 131, 539, CREAM);
        paragraph(TOUCH_UI ? "When the pin opens, tap Attack up close. Or line up, hold Shoot until the bell and let go." :
                  "Or step clear. Hit the open pin up close with X or line up with it, hold R2 to "
                  "the bell and release.",
                  46, 227, 539, CREAM);
        const char *tip =
            g->opt.mode == 2           ? "Last pair. Dodge the empty arm. Catch the one with a pin."
            : fireflyBow(&g->p)        ? "Firefly can trip a falling arm. Stand behind the line."
            : g->p.school & TUB_LESSON ? (TOUCH_UI ? "Tap Freeze to hold the falling arm still. Get the pin." :
                                            "L1 + A holds a falling arm still. Get the pin.")
            : g->p.weapon == MAUL      ? (TOUCH_UI ? "Tap Attack with the maul to stop a falling arm." :
                                            "The maul can stop a falling arm with X.")
                                       : "Watch for a second blow on the last catch.";
        paragraph(tip, 46, 331, 540, GOLD);
        keys("A    Begin        B    Back");
    }
}
static const char *guide(const Game *g) {
    const Workshop *b = &g->bench;
    if (!b->fighting) {
        if (!b->brake) {
#ifdef DF_IOS_PORT
            if (TOUCH_UI) {
                if (dfYard.braking && b->note==WORK_LOW) return "Keep holding until the board drops.";
                if (dfYard.braking && b->note==WORK_STEP) return "Move back to the striped brake.";
                return "Hold Brake at the foot of the middle tread.";
            }
#endif
            if (b->until && b->note == WORK_LOW)
                return "Keep holding A until the board drops.";
            return g->p.pets & WALKIES ? "Hold A here or call Sasha with Y."
                                       : "Hold A at the foot of the middle tread.";
        }
        if (!b->cog)
            return "A    Turn the spring at the foot of the left tread";
        if (b->until && b->note == WORK_PAW)
            return "Good girl. Now take the light to the right.";
        if (b->z < .28f)
            return "Walk up to the wheels. Aim every arrow right.";
        for (int i = 0; i < 3; ++i)
            if (treadReady(b, i))
                return i == 0   ? "A   Turn the left and middle wheels"
                       : i == 1 ? "A   Turn the middle and right wheels"
                                : "A   Turn all three wheels";
        return TOUCH_UI ? "Stand below a wheel and tap Turn." : "Stand below any wheel. A turns the pair.";
    }
    if (b->phase == TREAD_LOCK)
        return b->note == WORK_FLASH   ? "Firefly! You caught it on the way down."
               : b->note == WORK_CATCH ? "Caught it with the rim!"
                                       : "The pin slides home!";
    if (b->stop)
        return TOUCH_UI ? "Frozen! Attack the pin or take a full shot." :
                          "Frozen! Hit the pin with X or a full shot.";
    if (b->blank)
        return "No pin! Step clear. Watch the gold stripe.";
    if (b->draw == NOCKED + pullTime(bowLimb(&g->p)) && fireflyWindow(g))
        return TOUCH_UI ? "Firefly! Release Shoot!" : "Firefly    Release R2!";
    if (b->until > 70) {
        switch (b->note) {
        case WORK_AIM:
            return "Line up below the raised pin.";
        case WORK_WAIT:
            return TOUCH_UI ? "Hold Shoot until the bell. Then let go." : "Hold R2 until the bell. Then let go.";
        case WORK_MISSED:
            return "The pin is hidden. Wait for it to open.";
        case WORK_BREAK:
            return "One bell gone. Move off the stripes or guard.";
        case WORK_BLOCK:
            return "Safe. Try guarding a little later.";
        case WORK_CLOSE:
            return "Step up close to the pin for a strike.";
        }
    }
    if (b->phase == TREAD_OPEN)
        return TOUCH_UI ? "Pin open! Attack up close or take a full shot." :
                          "Pin open!   X   Strike close    /    R2   Full shot";
    if (b->phase == TREAD_BACK)
        return "Stand clear or catch it on your guard.";
    if (b->phase == TREAD_FALL) {
        if (TOUCH_UI) {
            if (b->shield && treadHit(b))
                return b->guard>b->clock ? "Hold Guard to catch it!" : "Keep holding Guard to block.";
            if (b->clock<=parryWindow(g) && treadHit(b) && !b->cool && !b->guard &&
                !b->block && !b->draw && !b->recoil && !b->dodge && !b->shield)
                return "Hold Guard now to catch it!";
            return "Hold Guard as it lands or dodge.";
        }
        return b->clock <= parryWindow(g) && treadHit(b) ? "L1   Catch it!"
               : g->p.school & TUB_LESSON && !b->frost
                   ? "L1 + A   Freeze    /    L1   Catch    /    B   Dodge"
                   : "L1   Catch as it lands     B   Dodge";
    }
    return b->step == 0   ? "One hard blow. Read the striped tread."
           : b->step == 1 ? "A sweep across the middle. Watch the bar."
           : b->side      ? "Here comes the second blow!"
                          : "Two quick blows. Watch both treads.";
}
#if defined(DF_IOS_PORT)
// Preserve the full square below the movement thumb. The actions keep
// their positions across warning, contact and recovery, even without Frost.
static int handX(int x,int w) {
    return TOUCH_MOVE_RIGHT ? 640-x-w : x;
}
static void floorControls(const Game *g) {
    const Workshop *b=&g->bench;
    const char *line=guide(g);
    bool armed=b->fighting;
    if (armed) {
        if (g->p.school & TUB_LESSON)
            touchButton(handX(173,86),408,86,62,"Freeze",L|A);
        touchButton(handX(265,86),408,86,62,"Dodge",B);
        touchButton(handX(357,86),408,86,62,"Attack",X);
        touchHoldButton(handX(449,86),408,86,62,"Guard",L);
        touchStatus(b->shield ? "Raised" : "Hold through contact",b->shield);
        touchHoldButton(handX(541,86),408,86,62,"Shoot",SHOT);
        touchStatus(b->draw ? "Lift to fire, slide off to lower" : "Hold to draw",b->draw>0);
    } else if (!b->brake) {
        touchHoldButton(handX(460,158),408,158,62,"Brake",A);
        touchStatus(dfYard.braking ? "Holding" : "Hold as the middle board sinks",dfYard.braking);
        if (g->p.pets & WALKIES)
            touchButton(handX(285,158),408,158,62,"Call Sasha",Y);
    } else {
        if (line[0]=='A' && line[1]==' ') {
            ++line;
            while (*line==' ') ++line;
        }
        touchButton(handX(460,158),408,158,62,"Turn",A);
    }
    // Put the changing line above the far wheels. The player's first
    // position, the brake and the return spring are all near the foot.
    rect(24,71,592,34,INK,230);
    drawText(-320,76,0,CREAM,line,570);
    appleDisplay.readingFrame=(DFPrompt){24,71,592,34};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s",line);
}
#endif

static void floorHud(const Game *g) {
    const Workshop *b = &g->bench;
    panel(12, 9, 616, 49);
    if (b->fighting) {
        label(32, 21, 0, GOLD, "Catch   %d / 3", b->step + 1);
        for (int j = 0; j < 3; ++j)
            icon((TOUCH_UI ? 174 : 226) + 35 * j, 20, 27, I_BELL, j < b->lives ? GOLD : 0x575873);
        if (TOUCH_UI) touchButton(490,6,126,62,"Pause",START);
        else label(431, 21, 0, CREAM, "Start   Pause");
        if (b->draw) {
            int full = NOCKED + pullTime(bowLimb(&g->p));
            int x=TOUCH_UI ? 301 : 199, y=TOUCH_UI ? 14 : 60;
            rect(x, y, 150, 29, INK, 235);
            label(-x-75, y+3, 0, b->draw == full ? TEAL : GOLD, "%s",
                  b->draw == full ? "Full" : "Draw");
            rect(x, y+29, 150, 7, INK, 245);
            rect(x, y+29, 150 * b->draw / full, 7, TEAL, 255);
        }
    } else {
        label(32, 21, 0, GOLD, "%s",
              !b->brake ? "The brake"
              : b->cog  ? "Route the light"
                        : "The spring");
        if (TOUCH_UI) touchButton(490,6,126,62,"Pause",START);
        else label(432, 21, 0, CREAM, "Start   Pause");
    }
#if defined(DF_IOS_PORT)
    if (TOUCH_UI) {
        floorControls(g);
        return;
    }
#endif
    keys(guide(g));
}
static void floorEnd(const Game *g) {
    const Workshop *b = &g->bench;
    bool pause = b->mode == FLOOR_REST;
    panel(65, 91, 510, 279);
    label(-320, 117, 1, GOLD, "%s",
          pause          ? "Both feet safe"
          : !b->won      ? "Three bells"
          : !b->fighting ? "A single knock"
          : b->hit       ? "All three catches!"
                         : "Not a scratch!");
    const char *s = pause
                        ? "Take your time. You can start again from the rail. The floor will wait."
                    : !b->won ? "Dot puts the bells back on. 'Try catching the blow a little "
                                "later. Or stay clear and watch the pins.'"
                    : !b->claimed ? "'There's your single knock. Hear the difference?' says Dot. "
                                    "'I could listen to that all day.'"
                                  : "A nail sticks out of the broken spring. Dot hides one boot "
                                    "behind the other. 'Best show Talla.'";
    paragraph(s, 96, 181, 448, CREAM);
    if (TOUCH_UI) {
        touchButton(105,297,230,62,pause ? "Continue" : "Back to the rail",A);
        touchButton(346,297,186,62,pause ? "Leave" : "Retry",X);
        return;
    }
    label(-320, 311, 0, TEAL, "%s",
          pause ? "A   Continue     X   Leave" : "A   Back to the rail     X   Retry");
}
void hammerPanel(const Game *g) {
    const Workshop *b = &g->bench;
    switch (b->mode) {
    case BENCH_CARD:
        card(g);
        break;
    case BENCH_TALE:
    case BENCH_REPLY:
        story(g);
        break;
    case BENCH_ORDER:
    case BENCH_PAY:
        ordering(g);
        break;
    case BENCH_TRY:
        sample(g);
        break;
    case FLOOR_CHOICE:
    case FLOOR_RULES:
        floorRules(g);
        break;
    case FLOOR_FIGHT:
    case FLOOR_ROUTE:
        floorHud(g);
        break;
    case FLOOR_REST:
    case FLOOR_RESULT:
        floorEnd(g);
        break;
    default:
        roll(g);
    }
#if defined(DF_IOS_PORT)
    // The active drill has its own pause, retry and leave controls.
    // At the rail, Leave already goes straight back to play.
    if (b->mode<FLOOR_FIGHT && b->mode!=FLOOR_CHOICE) touchResumeGame();
#endif
}
