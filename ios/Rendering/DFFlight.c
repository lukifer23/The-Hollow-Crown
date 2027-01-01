#include "DFPanels.h"
#include <stdio.h>

// A sailback already knows the way. Leave both sides of the flight
// clear to look around. These actions never steer or advance the clock.
void dfSailbackControls(const Game *g) {
    int h=appleDisplay.minTap>56 ? appleDisplay.minTap : 56;
    int row=470-h;
    if (g->wind.tick<100) {
        touchBox(134,row-47,372,38,13,INK,213);
        label(-320,row-40,0,TEAL,"%s",TOUCH_MOVE_RIGHT ? "Drag on the left to look around" :
                                                      "Drag on the right to look around");
    }
    touchButton(182,row,132,h,"Center",UP);
    touchButton(326,row,132,h,"Land",B);
}

// Flight controls share the pilot's grip. Keep their columns below
// the clocks, landmarks and storm warnings even while racing.
static void skyArrow(int x,int y,int key,const char *name) {
    dfArrowButton(x,y,60,key,name);
}
static void flightMeter(int x,int y,int w,int value,int total) {
    if (value<=0) return;
    rect(x+10,y+49,w-20,4,INK,242);
    rect(x+10,y+49,(w-20)*value/total,4,GOLD,255);
}
void touchFlight(const Game *g,const char *name,int metres) {
    const WindTrip *w=&g->winds;
    bool peak=w->peak.here, kite=!peak && w->near==GO_KITE+1;
    bool right=appleDisplay.overlay.movementRight;
    touchBox(16,9,350,60,16,INK,223);
    skyArrow(16,9,LEFT,"Previous destination");
    skyArrow(306,9,RIGHT,"Next destination");
    drawText(-191,12,0,w->steer ? TEAL : GOLD,name,221);
    label(-191,38,0,CREAM,"%dm",metres);

    int hand=right ? 526 : 16, wing=right ? 16 : 526;
    touchButton(hand,121,98,60,"Land",START);
    touchButton(hand,186,98,60,"Guide",UP);
    touchHoldButton(hand,251,98,60,"Home",DOWN);
    flightMeter(hand,251,98,w->home,HOME_HOLD);
    touchHoldButton(hand,353,98,60,"Boost",SPRINT);
    touchHoldButton(wing,179,98,60,"Rise",Y);
    touchHoldButton(wing,241,98,60,"Dive",B);
    touchButton(wing,303,98,60,"Loop",X);
    flightMeter(wing,303,98,w->loop,LOOP_TICKS);
    touchButton(wing,365,98,60,peak ? "Breathe" : kite ? "Catch" : "Flap",A);
    if (!peak && !kite) flightMeter(wing,365,98,w->flap,FLAP_TICKS);
    if (w->racing) touchButton(right ? 403 : 120,121,117,60,"Practice",L);
    if (w->racing || w->done)
        touchButton(wing,117,98,60,w->racing ? "Restart" : "Again",R);
    else if (!peak && w->goal==GO_LOFT && carryingFurl(&g->p) && w->lee<2)
        touchButton(right ? 382 : 120,121,138,60,w->direct ? "White flags" : "Fly direct",R);
}

void dfWindPost(int post) {
    bool right=appleDisplay.overlay.movementRight;
    int hand=right ? 501 : 13, wing=right ? 13 : 525;
    touchButton(207,10,64,60,"Pause",START);
    touchButton(hand,94,126,60,"Book",SELECT);
    touchButton(hand,158,126,60,"Guide",WONDER);
    skyArrow(hand,222,LEFT,"Previous perch");
    skyArrow(hand+66,222,RIGHT,"Next perch");
    touchButton(hand,286,126,60,"Line up",UP);
    touchHoldButton(hand,350,126,60,"Swift",SPRINT);
    touchHoldButton(hand,414,126,60,"Home",DOWN);
    touchHoldButton(wing,162,102,60,"Climb",Y);
    touchHoldButton(wing,226,102,60,"Dive",B);
    touchButton(wing,290,102,60,"Letters",X);
    if (post<0) touchButton(wing,414,102,60,"Check",A);
}

// The pilot still goes through plan(), which skips unavailable dragons
// and the recipient. Buttons select the route and defense independently.
static void picked(int x,int y,int w,const char *name) {
    touchBox(x,y,w,60,11,TEAL,248);
    touchBox(x+2,y+2,w-4,56,9,0x153f45,255);
    icon(x+10,y+19,22,I_CHECK,GOLD);
    drawText(-x-w/2-13,y+18,0,CREAM,name,w-49);
}
void dfNightPlan(const Game *g) {
    const WindTrip *w=&g->winds;
    const NightRun *n=&w->night;
    const MailLeg *leg=&mailLegs[n->stop];
    panel(16,67,295,180);
    label(32,77,0,MUTED,"For  %s",flyers[leg->dragon].name);
    drawText(32,103,0,GOLD,leg->place,264);
    drawText(32,137,0,MUTED,"Take along",264);
    skyArrow(26,174,L,"Previous dragon");
    skyArrow(241,174,R,"Next dragon");
    drawText(-163,191,0,CREAM,flyers[w->pick].name,143);
    if (g->p.night & MAIL_CLEAR) {
        touchBox(321,210,303,36,13,INK,229);
        drawText(-472,216,0,GOLD,"Six flights, every flame",288);
    }
    if (n->relay) {
        touchButton(16,261,146,60,"Fly",LEFT);
        picked(168,261,143,"Relay");
    } else {
        picked(16,261,146,"Fly");
        touchButton(168,261,143,60,"Relay",RIGHT);
    }
    touchButton(319,261,305,60,n->defend ? "Guard duty on" : "Guard duty off",Y);
    panel(16,327,608,72);
    dfPanelWrap(32,337,576,2,n->relay ?
        "Light the lamps and send a signal. A dragon carries the reply. Take all the time you like." :
        "Steer between the lamps. Pull back to slow down. Hold Rise or Dive to change height.",CREAM);
    bool letters=mailCount(&g->p)>0;
    touchButton(16,407,107,62,"Leave",B);
    touchButton(130,407,109,62,"Help",SELECT);
    if (letters) touchButton(246,407,155,62,"Replies",X);
    touchButton(letters ? 408 : 246,407,letters ? 216 : 378,62,"Set out",A);
}

void dfNightLamps(const NightRun *n) {
    bool echo=n->stage==NIGHT_SIGNAL;
    const char *const direction[]={"Low","Level","High"};
    const MailLeg *leg=mailLegs+n->stop;
    int group=echo ? 0 : leg->link[n->lamp];
    touchButton(20,69,100,60,"Back",X);
    touchButton(520,69,100,60,"Help",SELECT);
    for (int i=0;i<MAIL_LAMPS;++i) {
        bool active=!echo && n->lamp==i, lit=litForMail(n,i);
        int x=44+184*i;
        const char *value=direction[n->hood[i]];
        touchBox(x,256,184-8,76,13,active ? GOLD : 0x4d7186,255);
        touchBox(x+2,258,172,72,11,active ? 0x593d24 : INK,252);
        label(-x-88,265,0,active ? GOLD : CREAM,"%d    %s",i+1,value);
        if (lit) drawText(-x-88,294,0,TEAL,"Lit",158);
        else label(-x-88,294,0,MUTED,"Aim  %s",direction[leg->hood[i]]);
        if (group & (1<<i)) rect(x+17,326,142,5,GOLD,255);
        if (!echo) {
            // On the three-lamp ring either neighbor is a single step.
            int key=active ? A : i==(n->lamp+1)%MAIL_LAMPS ? RIGHT : LEFT;
            char text[80];
            snprintf(text,sizeof text,"%s lamp %d, %s",active ? "Turn" : "Select",i+1,value);
            touchCell(x,142,176,190,TOUCH_ACTION,0,key);
            touchName(text);
        }
    }
    touchBox(23,338,594,58,14,INK,234);
    if (echo) {
        drawText(35,355,0,n->message>22 ? GOLD : CREAM,
                 n->message>22 ? "Try that light again" : n->seen==3 ? "Away it goes!" :
                 "Call the lights in order",301);
        for (int i=0;i<MAIL_LAMPS;++i) {
            int x=374+i*93;
            if (n->seen==i) touchBox(x-35,344,70,45,12,SELECTED,255);
            label(-x,350,1,i<n->seen ? TEAL : CREAM,"%d",signalLamp(n,i)+1);
            touchButton(24+199*i,403,193,64,direction[i],(int[]){B,A,Y}[i]);
        }
    } else {
        drawText(-320,355,0,CREAM,"The lamps with gold bars turn together",565);
        touchButton(157,403,326,64,"Turn up",A);
    }
}
void dfNightControls(const NightRun *n,const char *message) {
    bool fight=n->stage==NIGHT_FIGHT;
    int pilot=TOUCH_MOVE_RIGHT ? 526 : 16, wing=TOUCH_MOVE_RIGHT ? 16 : 526;
    touchButton(pilot,96,98,60,"Back",L);
    touchButton(pilot,162,98,60,"Help",SELECT);
    if (!fight) touchHoldButton(pilot,355,98,62,"Boost",SPRINT);
    int top=fight ? 160 : 274;
    touchHoldButton(wing,top,98,60,"Rise",Y);
    touchHoldButton(wing,top+65,98,60,"Dive",B);
    if (fight) {
        touchButton(wing,290,98,60,"Guard",A);
        touchButton(wing,355,98,60,"Strike",X);
        flightMeter(wing,290,98,n->guard,DEFLECT_REST+DEFLECT_TICKS);
        flightMeter(wing,355,98,n->fire,BOLT_TICKS);
    }
    touchBox(16,424,608,46,13,INK,236);
    drawText(-320,435,0,fight ? GOLD : CREAM,message,580);
}

void dfReplyControls(const NightRun *n) {
    if (n->stage==NIGHT_READ) {
        skyArrow(16,415,LEFT,"Previous reply");
        skyArrow(82,415,RIGHT,"Next reply");
        touchButton(149,415,310,60,"Turn over",A);
        touchButton(466,415,158,60,"Back",B);
    } else if (!n->page) {
        touchButton(16,415,402,60,"Turn over",A);
        touchButton(425,415,199,60,"Leave",B);
    } else {
        touchButton(16,415,157,60,"Read again",LEFT);
        bool last=n->stop==MAIL_STOPS-1;
        touchButton(180,415,last ? 444 : 247,60,last ? "Back to the Sorting Office" : "Next stop",A);
        if (!last) touchButton(434,415,190,60,"Leave",B);
    }
}
void dfSignChoice(bool found) {
    if (found) {
        touchButton(15,407,188,61,"We found them.",LEFT);
        picked(210,407,188,"They found us.");
    } else {
        picked(15,407,188,"We found them.");
        touchButton(210,407,188,61,"They found us.",RIGHT);
    }
    touchButton(405,407,105,61,"Wait",B);
    touchButton(517,407,108,61,"Sign",A);
}

void dfThunder(const PeakTrip *k,bool asking,int thunder) {
    touchButton(416,9,97,60,"Back",B);
    if (asking) {
        drawText(-320,290,0,GOLD,"How many beats?",560);
        for (int i=1;i<=COUNT_MOST;++i) {
            int x=69+84*(i-1);
            bool on=i==k->say;
            char number[10];
            snprintf(number,sizeof number,"%d",i);
            touchBox(x,327,78,69,13,on ? GOLD : 0x608093,245);
            touchBox(x+2,329,74,65,11,on ? 0xfff0d8 : 0x142736,252);
            drawText(-x-39,345,1,on ? INK : CREAM,number,70);
            touchCell(x,327,78,69,TOUCH_BEATS,i,0);
            touchName(number);
        }
        touchButton(196,405,248,64,"Say it",A);
    } else {
        const char *line=k->right ? k->go==COUNTS-1 ? "ONE. It's right overhead, and it's open. UP!" :
                           "That's it. The middle's coming closer" : k->beat<COUNT_FLASH ?
                           k->nearly ? "Not quite. It'll flash again. Count..." : "There! Now count till the thunder..." :
                           k->beat<thunder ? "One elephant... two elephants..." : "THUNDER";
        touchBox(16,404,608,62,14,INK,235);
        drawText(-320,423,0,k->right ? TEAL : GOLD,line,577);
    }
}
