#include "dungeon.h"
#include "interface.h"

static void headFire(const char *line) {
    panel(14, 10, 612, 52);
    label(-320, 19, 1, GOLD, "%s", line);
}
static void keysFire(const char *line) {
    panel(14, 421, 612, 49);
    label(-320, 432, 0, TEAL, "%s", line);
}
static void reportFire(const char *line) {
    panel(14, 276, 612, 138);
    paragraph(line, 35, 287, 570, CREAM);
}
static void readFire(const char *name, const char *line) {
    headFire(name);
    reportFire(line);
    keysFire("A   Back");
}
static void scaleModel(const Game *g) {
    const Furnace *w = &g->furnace;
    bool load = w->mode == DIVIDE_TRY;
    const char *house[] = {"Wash", "Kitchen", "Beds"};
    headFire(load ? "Ten tons   /   Two pipes" : "Six coals   /   Three homes");
    int n = load ? 4 : 3, width = 600 / n;
    panel(14, 246, 612, 170);
    for (int i = 0; i < n; i++) {
        int x = 20 + width * i;
        bool active = w->row == i, open = (w->value >> i) & 1;
        Color c = active ? GOLD : CREAM;
        if (active)
            rect(x + 7, 254, width - 14, 62, 0x5b3d45, 246);
        if (load)
            label(-(x + width / 2), 257, 0, c, "%d", i + 1);
        else
            label(-(x + width / 2), 257, 0, c, "%s", house[i]);
        label(-(x + width / 2), 285, 0, open ? TEAL : MUTED, "%s",
              load ? (open ? "Left" : "Right") : (open ? "Open" : "Shut"));
        if (active)
            rect(x + 12, 314, width - 24, 4, GOLD, 255);
        if (TOUCH_UI) {
            touchCell(x+7,249,width-14,70,TOUCH_FURNACE,i,A);
            char name[32];
            if (load) snprintf(name,sizeof name,"Weight %d",i+1);
            else snprintf(name,sizeof name,"%s",house[i]);
            touchName(name);
            touchStatus(load ? (open ? "Left" : "Right") : (open ? "Open" : "Shut"),active);
        }
    }
    if (load) {
        int l = furnaceLoad(w->value);
        label(-320, 328, 0, GOLD, TOUCH_UI ? "%d left     /     %d right" :
              "Left   %d     /     Right   %d", l, 10 - l);
        label(-320, 368, 0, CREAM, "%s",
              w->advice   ? "Pair the heaviest with the lightest."
              : w->answer ? "Uneven. Try a different pair."
                          : "Share the weight equally.");
    } else {
        int count = __builtin_popcount(w->value);
        label(-320, 328, 0, GOLD, "%d open   /   %d coals each", count, count ? 6 / count : 0);
        bool ready = g->p.furnace & THREE_COLD;
        label(-320, 368, 0, CREAM, "%s",
              w->advice ? "A fire takes three coals."
              : ready   ? "Warm two houses at once."
                        : "Open every tap. Test the stove.");
    }
    if (TOUCH_UI) {
        label(-320,96,0,CREAM,"%s",load ? "Tap a weight to change sides." : "Tap a room to turn its valve.");
        keysFire("X   Test     Y   Hint     B   Leave");
    } else keysFire("Move     A   Turn     X   Test     Y   Hint     B   Leave");
}
static void atWheel(const Game *g) {
    const Furnace *w = &g->furnace;
    static const char *const name[] = {"New jaws", "Old float", "Hot seam"};
    static const char *const rota[] = {"Mornings   /   Six to noon", "Nights   /   Six to six",
                                       "Afternoons   /   Noon to six"};
    static const char *const missing[] = {
        "The forge in the middle of the works can make two new jaws.",
        "Try the ladder on the left. Rusk has a brass float in the store.",
        "Go through the right arch. Find the warm seam under the crocuses."};
    static const char *const value[] = {
        "A firm short pull. Hot towels for the early shift. Somebody must set the jaws at dawn.",
        "The float rises gently. Warm blankets at night. A tank to watch while the street sleeps.",
        "A steady trickle. Hot linen at noon. Leave enough water in the garden for the flowers."};
    static const char *const last[] = {
        "The smaller jaw gives a little nod. At six the drying room will start on a street's worth "
        "of wet stockings.",
        "A knock under the floor, then a second. At six tonight the drying room can take its first "
        "blankets.",
        "A crocus opens at the foot of the wheel. The drying room has a shift from noon till six."};
    int n = w->row;
    bool board = w->mode == WORK_ROTA, ready = repairReady(g->p.furnace, n + 1),
         confirm = w->mode == WHEEL_CONFIRM, done = w->mode == WHEEL_DONE;
    if (done) {
        static const char *const again[] = {
            "A little row of socks on the guard. Each pair has a brass clip.",
            "The float knocks on the half hour. I feel it in my heels.",
            "Somebody has pressed a crocus between the pages of the shift book."};
        readFire(rota[n], w->answer ? last[n] : again[n]);
        return;
    }
    headFire(confirm ? "Set the east wheel?"
             : board ? "Kiln Yard   /   Shifts"
                     : "One repair   /   East wheel");
    panel(14, 205, 612, 211);
    for (int i = 0; i < 3; i++) {
        Color c = n == i ? GOLD : repairReady(g->p.furnace, i + 1) ? TEAL : MUTED;
        label(-120 - 200 * i, 221, 0, c, "%s", name[i]);
    }
    rect(41 + 200 * n, 253, 157, 4, GOLD, 255);
    label(-320, 266, 0, TEAL, "%s", rota[n]);
    const char *line =
        confirm
            ? "This sets the drying room's hours for good. The other two repairs will be set aside."
        : board || ready ? value[n]
                         : missing[n];
    paragraph(line, 37, 302, 568, CREAM);
    keysFire(confirm ? "A   Set for good     B   Choose again"
             : board ? "Move   Read hours     B   Back"
             : ready ? "Move     A   Consider     B   Leave"
                     : "Move     Prepare this first     B   Leave");
}
static void workJig(const Game *g) {
    const Furnace *w = &g->furnace;
    bool frost = handLearned(g->p.school, ICE_HAND);
    headFire(g->p.furnace & FIRST_JAW ? "Second jaw   /   Turn it over" : "The first jaw");
    panel(14, 258, 612, 157);
    int x = 80 + 4 * forgeBand(&g->p), at = 80 + 4 * forgePosition(w->tick);
    rect(80, 302, 481, 22, 0x755665, 255);
    rect(x - 56, 293, 113, 40, GOLD, 255);
    rect(x - 48, 298, 97, 30, 0xc96131, 255);
    rect(at - 4, 276, 9, 72, CREAM, 255);
    label(-320, 363, 0, CREAM, "%s",
          w->value == 2 ? "Frost holds it. Strike now."
          : w->value    ? "Frost ready for the hot band."
          : w->answer   ? (w->prev < 0 ? "Too far left. Try inside the frame."
                                       : "Too far right. Try inside the frame.")
                        : "Strike inside the gold frame.");
    keysFire(frost && TOUCH_UI ? "A   Strike    Hold X   Slow    Y   Frost    B   Leave" :
             frost ? "A   Strike    X   Slow    Y   Frost    B   Leave"
                   : "A   Strike    Hold X   Slow    B   Leave");
}
static void signFire(const Game *g) {
    const Furnace *w = &g->furnace;
    bool pause = w->mode == RAM_PAUSE;
    headFire(pause ? "Rest at the rail" : "Red rail   /   Triphammer");
    panel(14, 69, 612, 345);
    if (w->advice) {
        label(33, 88, 0, GOLD, "Hands and feet");
        paragraph("Cool the wheel on the blue grate. If he hits the grate it shuts. Wait a little. "
                  "A flash and a cross mean he has picked his spot.",
                  33, 131, 567, CREAM);
        const char *keys[] = {"A   Frost cools the wheel.", "Y   Glow shows the last pin early.",
                              "R   Roots catch one blow."};
        for (int i = 0; i < 3; i++)
            label(33, 276 + 36 * i, 0, handLearned(g->p.school, i) ? TEAL : MUTED, "%s", keys[i]);
    } else {
        label(33, 85, 0, GOLD, "%s",
              pause ? "The hammer will wait." : "Optional. The blue table works too.");
        paragraph("One blow. Then two. Then three. Step out of the ring or catch each blow with L "
                  "just as it falls. On the last one, strike the pin with X.",
                  33, 131, 567, CREAM);
        label(33, 281, 0, TEAL, "Stand on the blue grate to cool off.");
        label(33, 322, 0, CREAM, "%s",
              g->p.weapon == BOW ? "Hold X to the chime. Let go to fire."
                                 : "Move close when the pin comes out.");
        label(33,365,0,CREAM,"%s",TOUCH_UI ? "Tap Dodge to step clear. Pause for a break." :
                                             "B   Dodge     Start   Pause");
    }
    keysFire(pause ? "A   Resume     Y   More     B   Retreat"
                   : "A   Begin     Y   More     B   Leave");
}
static void ramWatch(const Game *g) {
    const RailFight *r = &g->furnace.ram;
    panel(12, 7, 616, 51);
    label(29, 19, 0, CREAM, "Hearts   %d", r->lives);
    label(-248, 19, 0, GOLD, "Pins   %d / 3", r->broken);
    int n = r->heat * 166 / RAM_BOIL;
    rect(433, 19, 167, 24, 0x66434c, 255);
    if (n)
        rect(433, 19, n, 24, n > 126 ? RUST : GOLD, 255);
    label(369, 19, 0, CREAM, "Heat");
    panel(12, 382, 616, 88);
    const char *line = hammerCue(g);
    if (r->draw)
        line = r->draw >= pullTime(bowLimb(&g->p)) ? "Release on the pin." : "Draw to the chime.";
    if (TOUCH_UI) {
        touchDuel(g,line ? line : r->steam ? "Grate shut. Keep clear." : "Blue grate cools the wheel.",
                  r->recover,g->p.weapon == STAFF ? 143 : 230,r->chill,r->flare,r->vine);
        return;
    }
    label(-320, 393, 0, GOLD, "%s",
          line       ? line
          : r->steam ? "Grate shut. Keep clear."
                     : "Blue grate cools the wheel.");
    label(-320, 433, 0, TEAL, "L   Catch    X   Strike    B   Dodge    Start   Pause");
}
void furnacePanel(const Game *g) {
    const Furnace *w = &g->furnace;
    switch (w->mode) {
    case STOVE_TRY:
    case DIVIDE_TRY:
        scaleModel(g);
        break;
    case STOVE_COLD:
        headFire("Three cold houses");
        reportFire("Two coals in each grate. It takes three to hold a fire. The lights go out, one "
                   "by one. A little white sock falls off the roof.");
        keysFire("A   Try two houses     B   Leave");
        break;
    case STOVE_DONE:
        readFire("Two warm houses",
                 w->value == 3   ? "Two fires. The little beds in the third house are cold. A key "
                                   "slips from the chimney. I can take the load off the wheel now."
                 : w->value == 5 ? "The beds are warm. In the kitchen a little pan of water has "
                                   "turned to ice. A key falls out. I can unload the wheel."
                                 : "A hot meal and warm beds. The clothes on the line freeze "
                                   "stiff. A key falls out. I can unload the wheel.");
        break;
    case DIVIDE_DONE:
        readFire("Five and five",
                 "The hammer takes one last breath. Then ten tons of iron rise off the wheel. Try "
                 "the forge, the sunken store or the crocus beds.");
        break;
    case RAM_SIGN:
    case RAM_PAUSE:
        signFire(g);
        break;
    case RAM_RUN:
        ramWatch(g);
        break;
    case RAM_LOST:
        headFire("Outside the rail");
        reportFire("The gate swings me out of harm's way. After a blow, step on the blue grate. Or "
                   "visit the table across the floor to unload the wheel.");
        keysFire("A   Try again     B   Out to the works");
        break;
    case RAM_CLEAR:
        readFire(g->p.furnace & TRUE_TEMPER ? "Three clean pins" : "The last pin",
                 "Ten tons of iron come gently to rest. The wheel is clear. Try the forge, the old "
                 "float in the store or the seam under the crocuses.");
        break;
    case JIG_HEAT:
        workJig(g);
        break;
    case JIG_PAUSE:
        headFire("Banked coals");
        reportFire("Your mark will wait. Hold X to slow the stroke. Press A while the white line "
                   "is in the frame.");
        keysFire("A   Resume     B   Leave");
        break;
    case JIG_READY:
        readFire("Two jaws", "I close them on a thread. The thread holds. I can fit them to the "
                             "east wheel, or try the float or the seam first.");
        break;
    case DRIFT_PANEL: {
        int dir = driftHint(driftAt(g->p.furnace));
        panel(10, 7, 620, 49);
        label(-320, 18, 0, GOLD, "%s",
              w->advice   ? (dir == UP     ? "Drift up to the top."
                             : dir == DOWN ? "Drift down."
                                           : "Drift left.")
              : w->answer ? "A post. Try a different side."
                          : "Drift to the gold square");
        keysFire("Move    X   Reset    Y   Hint    B   Leave");
        break;
    }
    case DRIFT_DONE:
        readFire("A noise in the net", "A little brass pea rattles inside the float. I can take it "
                                       "to the wheel or try the forge or the seam first.");
        break;
    case PETAL_DIAL: {
        headFire(w->site == WEST_PETAL ? "West stone" : "East stone");
        const char *cuts[] = {"Shut", "Short cut", "Long cut"};
        panel(14, 283, 612, 131);
        label(-320, 296, 0, GOLD, "<    %s    >", cuts[w->row]);
        label(-320, 353, 0, CREAM, "%s",
              w->answer   ? "Growing finds the living root."
              : w->advice ? (w->site == WEST_PETAL ? "A long root reaches east."
                                                   : "A short root leads to the pipe.")
                          : "Follow the roots. Watch the flowers.");
        keysFire(handLearned(g->p.school, GREEN_HAND) ? "Move   X   Growing   A   Set   B   Leave"
                                                      : "Move    A   Set    Y   Hint    B   Leave");
        break;
    }
    case SEAM_OPEN:
        readFire("Under the flowers",
                 "The stone comes loose. A little water reaches the old return pipe. I can turn it "
                 "into the east wheel, or try the forge or store first.");
        break;
    case WHEEL_PICK:
    case WHEEL_CONFIRM:
    case WHEEL_DONE:
    case WORK_ROTA:
        atWheel(g);
        break;
    }
}
