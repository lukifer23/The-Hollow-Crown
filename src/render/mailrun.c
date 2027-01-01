#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static void heading(const char *text, int number, int total) {
    panel(16,12,608,47);
    label(32,20,1,GOLD,"%s",text);
    label(-563,24,0,CREAM,"%d of %d",number,total);
}
static void lower(const char *text) {
    panel(16,424,608,44);
    label(-320,434,0,CREAM,"%s",text);
}
static void briefing(const Game *g) {
    const WindTrip *w = &g->winds;
    const NightRun *n = &w->night;
    const MailLeg *leg = mailLegs + n->stop;
    heading(n->replay ? "The old run again" : "Six replies",n->stop+1,MAIL_STOPS);
#if defined(__APPLE__)
    if (TOUCH_UI) { dfNightPlan(g); return; }
#endif
    panel(16,68,283,190);
    label(32,79,0,MUTED,"For  %s",flyers[leg->dragon].name);
    label(32,110,0,GOLD,"%s",leg->place);
    rect(32,146,251,2,TEAL,135);
    label(32,158,0,MUTED,"Take along");
    label(32,186,1,CREAM,"%s",flyers[w->pick].name);
    label(32,222,0,TEAL,"L / R   Change dragon");
    if (g->p.night & MAIL_CLEAR) {
        rect(318,243,306,37,INK,225);
        label(-471,249,0,GOLD,"Six flights, every flame");
    }
    panel(16,291,608,125);
    label(32,302,0,GOLD,"<   %s   >",n->relay ? "Relay by lamplight" : "Fly in the dark");
    label(339,302,0,n->defend ? GOLD : MUTED,"Y   %s",n->defend ? "Guard against Snaplock" : "No guard duty");
    paragraph(n->relay ?
        "Aim the lamps and send the signal. A dragon will carry your reply. Take all the time you like." :
        "Steer between the lamps. Pull back to slow down. Y climbs and B dives. Each light is a place to try again.",
        32,333,575,CREAM);
    lower(mailCount(&g->p) ? "A  Set out      X  Replies      Select  Help      B  Leave"
                            : "A  Set out         Select  Help         B  Leave");
}
static const char *aimed(int direction) {
    return (const char *[]){"Low","Level","High"}[direction];
}
static void lightPanel(const NightRun *n) {
    const MailLeg *leg = mailLegs + n->stop;
    bool signal = n->stage != NIGHT_RELAY;
    int count = signal ? n->seen : 0;
    for (int i = 0; !signal && i < MAIL_LAMPS; ++i)
        count += litForMail(n,i);
    heading(signal ? "Echo the three lights" : "Light all three",count,MAIL_LAMPS);
#if defined(__APPLE__)
    if (TOUCH_UI) { dfNightLamps(n); return; }
#endif
    const int x[3] = {145,320,495};
    const int turn = signal ? 0 : leg->link[n->lamp];
    for (int i = 0; i < MAIL_LAMPS; ++i) {
        bool here = !signal && i == n->lamp;
        bool lit = litForMail(n,i);
        rect(x[i]-73,281,146,71,here ? 0x713f29 : INK,235);
        label(-x[i],290,0,lit ? GOLD : CREAM,"%s%d   %s%s",here ? "< " : "",i+1,
              aimed(n->hood[i]),here ? " >" : "");
        if (lit)
            label(-x[i],318,0,TEAL,"Lit");
        else
            label(-x[i],318,0,MUTED,"Aim  %s",aimed(leg->hood[i]));
        if (turn & (1 << i))
            rect(x[i]-73,349,146,4,GOLD,255);
    }
    panel(16,364,608,52);
    if (signal) {
        label(34,378,0,n->message > 22 ? GOLD : CREAM,"%s",
              n->message > 22 ? "Try that light again" : count == 3 ? "Away it goes!" : "Call the lights in order");
        for (int i = 0; i < MAIL_LAMPS; ++i) {
            const int q = 365+i*91;
            if (count == i)
                rect(q-32,371,64,37,0x93522d,255);
            label(-q,373,1,i < count ? TEAL : CREAM,"%d",signalLamp(n,i)+1);
        }
        lower("B  Low        A  Level        Y  High        X  Back");
    } else {
        label(-320,378,0,CREAM,"The lamps with gold bars turn together");
        lower("<  >   Choose        A   Turn up        X   Back");
    }
}
static void steering(const WindTrip *w) {
    const NightRun *n = &w->night;
    WindSpot to = nightMark(n->stop,n->span);
    float dx = to.x-w->x, dy = to.y-w->y, wind = nightWind(n);
    bool through = dist(dx,dy) <= nightWidth(n);
    int inset=touchInset();
    panel(16+inset,12,608,43);
    label(29+inset,21,0,GOLD,"Lamp  %d / %d      %dm",n->span+1,MAIL_SPANS,(int)ceilf(to.z-w->z));
    label(-320-inset,21,0,MUTED,"%s",wind < -.5f ? "Wind  <" : wind > .5f ? "Wind  >" : "Still");
    if (TOUCH_UI) {
        char course[80];
        snprintf(course,sizeof course,"%s%s",through ? "On course" :
                 fabsf(dx)<1.7f ? "" : dx<0 ? "Go left   " : "Go right   ",
                 through || fabsf(dy)<1.7f ? "" : dy<0 ? "Dive" : "Rise");
        drawText(-511-inset,21,0,through ? TEAL : CREAM,course,203);
    } else label(-511,21,0,through ? TEAL : CREAM,"%s%s",through ? "On course" :
                 fabsf(dx) < 1.7f ? "" : dx < 0 ? "<  Left  " : "Right  >  ",
                 through || fabsf(dy) < 1.7f ? "" : dy < 0 ? "B  Dive" : "Y  Up");
    // A view straight down the line of flight. The dot follows the
    // dragon, so steering right on the stick moves it right even when
    // the rider banks or the far post leaves the view.
    const int cx = TOUCH_UI && TOUCH_MOVE_RIGHT ? 92 : 548+2*inset, cy = TOUCH_UI ? 156 : 351;
    rect(cx-65,cy-65,130,130,INK,204);
    int r = nightWidth(n)*4;
    rect(cx-58,cy,116,1,CREAM,118);
    rect(cx,cy-58,1,116,CREAM,118);
    for (int i = 0; i < 32; ++i) {
        float a = PI*i/16;
        rect(cx+r*sinf(a)-1,cy+r*cosf(a)-1,3,3,GOLD,255);
    }
    int x = cx-clamp(dx*4,-56,56), y = cy+clamp(dy*4,-56,56);
    rect(x-10,y-2,21,5,through ? TEAL : CREAM,255);
    rect(x-3,y-6,7,12,through ? TEAL : CREAM,255);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfNightControls(n,"Drag to steer. Pull back to hover between the lamps.");
        return;
    }
#endif
    lower("Pull back  Slow       Y  Rise       B  Dive       L  Back");
}
static void defending(const WindTrip *w) {
    const NightRun *n = &w->night;
    const int move = nightAttack(n);
    const int before = nightWarning(n)-n->age;
    const bool guard = move == LANTERN_DIVE || move == BRASS_FEINT;
    const bool open = -before >= HAWK_LIFT && -before < HAWK_LIFT + counterFor(n);
    static const char *const attacks[] = {
        "Sweep    B  Dive beneath", "Dive at the lamp", "Left hook    Steer right",
        "Right hook    Steer left", "False dive    Y  Rise"
    };
    int inset=touchInset();
    panel(16+inset,12,608,71);
    label(32+inset,21,0,GOLD,"Snaplock     %d / %d",n->passed,nightMoves(n));
    label(32+inset,49,0,n->hurt ? RUST : CREAM,"Flame    %d / 3",n->flame);
    if (TOUCH_UI) drawText(-405-inset,21,0,CREAM,
            move==LOW_SWEEP ? "Sweep    Dive beneath" : move==BRASS_FEINT ? "False dive    Rise" :
            attacks[move],364);
    else label(-405,21,0,CREAM,"%s",attacks[move]);
    if (before > 0) {
        const int width = 343, x = 234+inset;
        rect(x,56,width,9,MUTED,116);
        int last = width * DEFLECT_TICKS / nightWarning(n);
        rect(x+width-last,52,last,17,TEAL,180);
        int at = x + width - width*before/nightWarning(n);
        rect(at-3,48,7,25,CREAM,255);
    } else
        label(-405-inset,49,0,n->braced ? TEAL : RUST,"%s",n->hit ? "Catch undone!" :
            !n->braced ? "Lost a flame" : open ? "Strike the spring" :
            -before < HAWK_LIFT ? "Watch the spring" : "He'll try again");
    const char *tip;
    if (before > 0)
        tip = !guard ? "Hold your course till he passes" :
              n->guard > DEFLECT_REST ? "Guard up" :
              n->guard ? "Guard coming back" :
              before <= DEFLECT_TICKS ? "A   Guard now!" : "Wait for the bar at the end, then A to guard";
    else
        tip = n->hit ? "Hit!    One less catch" :
            !n->braced ? "Take a breath and try again" :
            -before < HAWK_LIFT ? "Wait for him to rise" :
            !open ? "You can have another go" :
            n->fire ? "Winding back" : "X   Ring the spring!";
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (before>DEFLECT_TICKS && guard && !n->guard) tip="Tap Guard as the line enters the teal block.";
        else if (tip[0]=='A' && tip[1]==' ') tip="Tap Guard now!";
        else if (tip[0]=='X' && tip[1]==' ') tip="Tap Strike to ring the spring!";
        dfNightControls(n,tip);
        return;
    }
#endif
    panel(16,397,608,71);
    label(-320,405,0,GOLD,"%s",tip);
    label(-320,435,0,CREAM,"Y  Up    B  Down    A  Guard    X  Strike    L  Back");
}
static void reply(const Game *g) {
    const NightRun *n = &g->winds.night;
    const bool reading = n->stage == NIGHT_READ;
    const int k = reading ? n->seen : n->stop;
    const MailLeg *l = mailLegs + k;
    heading(l->place,k+1,reading ? mailCount(&g->p) : MAIL_STOPS);
    if (reading) {
        rect(16,240,608,39,INK,221);
        label(-320,247,0,TEAL,"First delivery    /    %s    /    %s",
              g->p.night & (MAIL_FLOWN<<k) ? "Night flight" : "Relay",
              g->p.night & (MAIL_ESCORT<<k) ? "Guarded" : "Quiet");
    }
    panel(16,285,608,131);
    if (!n->page) {
        label(32,296,0,GOLD,"A reply for %s",flyers[l->dragon].name);
        paragraph(l->reply,32,327,572,CREAM);
    } else {
        int y = paragraph(l->received,32,295,574,GOLD);
        paragraph(l->trace,32,y+6,574,CREAM);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) { dfReplyControls(n); return; }
#endif
    if (reading)
        lower("<  >   Choose reply        A   Turn over        B   Back");
    else if (!n->page)
        lower("A   Turn over                   B   Leave");
    else if (k == MAIL_STOPS-1)
        lower(n->replay ? "A   Home to the Sorting Office" : "A   Back to the office. Take the old road to the book");
    else
        lower("<   Read again        A   Next stop        B   Leave");
}
static void logBook(const Game *g) {
    const NightRun *n = &g->winds.night;
    static const char *const entry[] = {
        "Six out. None in. The lamps went out all along the high road. We lit them again, but by then the dragons were out of sight.",
        "A little boy at the ferry asked me to bring my lamp down so he could see the step. The water was up over it.",
        "I walked him to his door. When I came back the others had taken theirs down too. We went on foot, two at a time, till everybody was home.",
        "No answer from the air. We will look again in the morning."
    };
    bool reading=TOUCH_UI && n->stage==NIGHT_LOG;
    panel(16,reading ? 284:301,608,reading ? 184:167);
    if (n->stage == NIGHT_LOG) {
        label(32,reading ? 295:312,0,GOLD,"The first evening    /    %d of 4",n->page+1);
        paragraph(entry[n->page],32,reading ? 327:344,572,CREAM);
        if (TOUCH_UI && n->page) touchButton(55,411,155,62,"Previous",LEFT);
        if (TOUCH_UI) {
            touchButton(217,411,191,62,"Next",A);
            touchButton(415,411,159,62,"Close",B);
        } else label(-320,431,0,TEAL,"%s",n->page ? "<   Previous        A   Next        B   Close" :
                                                  "A   Next                 B   Close");
    } else if (n->stage == NIGHT_SIGN) {
        label(32,312,0,GOLD,"One line left");
        paragraph("The ink has been dry for three hundred years. You've got all six replies. What would you like to put?",32,343,570,CREAM);
#if defined(__APPLE__)
        if (TOUCH_UI) { dfSignChoice(n->found); return; }
#endif
        label(32,421,1,TEAL,"<  %s  >",n->found ? "They found us." : "We found them.");
        label(409,426,0,CREAM,"A  Sign     B  Wait");
    } else {
        label(32,312,1,GOLD,"All the Post Delivered");
        paragraph(n->found ? "They found us.   /   Signed this morning" : "We found them.   /   Signed this morning",32,358,572,CREAM);
        label(32,392,0,CREAM,"Across the valley there's a light in every window.");
        if (TOUCH_UI) touchButton(174,417,292,60,"Close the book",A);
        else label(-320,432,0,TEAL,"A   Close the book");
    }
}
static void instructions(const NightRun *n) {
    bool fight = n->stage == NIGHT_FIGHT || (n->stage == NIGHT_RETRY && n->fault == LIGHT_OUT);
    bool relay = n->stage == NIGHT_RELAY || n->stage == NIGHT_SIGNAL;
    panel(26,31,588,418);
    label(49,50,1,GOLD,"%s",fight ? "Guard duty" : relay ? "The relay" : "The night run");
    const char *body = fight ?
        "Snaplock is the riders' practice hawk. He tries to put out the lamp. You get three flames.\n\nDuck below a sweep with B. Steer away from a hook. A false dive means rise with Y.\n\nOn either dive, press A once as the line reaches the block. Wait for the hawk to rise. Press X when you see a circle round him." :
        relay ?
        "Under each lamp is the way its handle points, then the way it needs to point. A turns from low to level to high and back to low.\n\nWatch the bars. One handle may turn two lamps. Light all three.\n\nNow read the numbers from left to right. Call out where each of those lamps points. Your dragon will do the rest." :
        "Fly for the circle between the two lamps. Keep your wings in the little circle on the right. Pull back to hover. Mind the wind!\n\nOr use the relay. Either way you can take guard duty and try the riders' brass hawk.\n\nEach reply you deliver stays delivered. Come back after signing the book to try guarding all six without losing a flame.";
    if (TOUCH_UI) {
        if (fight) body="Snaplock tries to put out the lamp. You get three flames.\n\nDive below a sweep. Steer away from a hook. Rise on a false dive.\n\nOn either dive, tap Guard as the line reaches the teal block. Wait for the hawk to rise. Tap Strike when you see a circle around him.";
        else if (relay) body="Tap a lamp to select it, then tap Turn up. Low turns to level, then high and back to low.\n\nThe gold bars show which lamps turn together. Light all three.\n\nRead the numbers in order. Tap Low, Level or High to match each lamp. Your dragon does the rest.";
        else body="Fly between the lamps. Keep your wings in the little circle. Pull back to hover. Mind the wind!\n\nYou can also use the relay. Either way, try guard duty against the riders' brass hawk.\n\nEach reply you deliver stays delivered. After signing the book, try guarding all six without losing a flame.";
        paragraph(body,50,97,536,CREAM);
        touchButton(52,380,252,62,"Leave the run",START);
        touchButton(311,380,277,62,"Carry on",A);
        return;
    }
    paragraph(body,50,101,536,CREAM);
    label(-320,402,0,TEAL,"A   Carry on             Start   Leave the run");
}
void mailRunPanel(const Game *g) {
    const WindTrip *w = &g->winds;
    const NightRun *n = &w->night;
    if (n->help) {
        instructions(n);
        return;
    }
    switch (n->stage) {
    case NIGHT_PLAN: briefing(g); break;
    case NIGHT_FLY: steering(w); break;
    case NIGHT_RELAY:
    case NIGHT_SIGNAL: lightPanel(n); break;
    case NIGHT_PERCH: lower(n->defend ? "Listen for the brass hawk" : "Here comes the post"); break;
    case NIGHT_FIGHT: defending(w); break;
    case NIGHT_LETTER:
    case NIGHT_READ: reply(g); break;
    case NIGHT_LOG:
    case NIGHT_SIGN:
    case NIGHT_MORNING: logBook(g); break;
    case NIGHT_RETRY:
        panel(16,309,608,159);
        label(32,319,1,GOLD,"%s",n->fault == LIGHT_OUT ? "The lamp went out" : "Missed the light");
        paragraph(n->fault == LIGHT_OUT ?
                  (TOUCH_UI ? "Try the guard again, or open the map and turn off guard duty." :
             "Snaplock will start this guard again. Or go back to the map and use Y to turn off guard duty.") :
                  "Go back just one light. Pull back to slow down. You can also change over to the relay at the map.",
                  32,360,571,CREAM);
        if (TOUCH_UI) {
            touchButton(61,415,231,60,"Map",B);
            touchButton(300,415,279,60,"Try again",A);
        } else label(-320,431,0,TEAL,"A   Try again           B   Map");
        break;
    case NIGHT_OFF: break;
    }
}
