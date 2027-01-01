#include "DFPanels.h"
#include "DFWorldTap.h"
#include <stdio.h>
#include <string.h>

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
// Shorter ink leaves more of the wings visible. Hit frames still span
// the whole key and grow with the point minimum on short displays.
enum { WingWidth=98, WingMargin=8 };
static int wingHeight(void) {
    return appleDisplay.minTap>56 ? appleDisplay.minTap : 56;
}
static int pilotSide(bool wing) {
    return TOUCH_MOVE_RIGHT!=wing ? touchWidth()-WingMargin-WingWidth : WingMargin;
}
static void wingKey(int x,int y,int w,const char *name,int key) {
    bool held=key==DOWN || key==SPRINT;
    int h=wingHeight(), mid=y+h/2;
    Color face=key==A ? 0x084640 : 0x10283b;
    touchBox(x+3,mid-22,w-6,44,17,face,221);
    if (key==SPRINT || key==A)
        touchBox(x+w/2-14,mid-20,28,2,1,key==A ? TEAL : GOLD,238);
    drawText(-x-w/2,mid-12,0,key==A ? GOLD : CREAM,name,w-15);
    touchCell(x,y,w,h,held ? TOUCH_PRESS : TOUCH_ACTION,0,key);
    touchName(name);
    if (held) touchStatus(key==DOWN ? "Hold to return" : "Hold and drag to steer",false);
}
static void wingMeter(int x,int y,int value,int total) {
    if (value<=0) return;
    int width=WingWidth-36, top=y+wingHeight()/2+14;
    touchBox(x+18,top,width,4,2,INK,255);
    touchBox(x+18,top,width*value/total,4,2,GOLD,255);
}
// A joined track with two discrete directions. There is no dead area
// between them. dfHostAltitude allows a thumb to rest on the seam.
static void altitudeTrack(int x,int y,const char *rise,int height) {
    int h=wingHeight(), cx=x+WingWidth/2, mid=y+h;
    touchBox(x+3,y+3,WingWidth-6,2*h-6,22,0x10283b,220);
    if (height>0) {
        touchBox(x+10,mid-12,WingWidth-20,24,12,0x081e31,236);
        label(-cx,mid-12,0,GOLD,"%d m",height);
    } else touchBox(x+15,mid-1,WingWidth-30,2,1,0x709da4,210);
    for (int side=-1;side<=1;side+=2) {
        int head=mid+side*(h-9);
        inkFace((Point){cx,head},(Point){cx+7,head-6*side},(Point){cx-7,head-6*side},TEAL,242);
        const char *name=side<0 ? rise : "Dive";
        drawText(-cx,mid+side*(h/2+(height>0 ? 1 : -4))-12,0,CREAM,name,WingWidth-14);
        touchCell(x,side<0 ? y : mid,WingWidth,h,TOUCH_PRESS,0,side<0 ? Y : B);
        touchName(name);
        touchStatus(side<0 ? "Hold to climb, slide down to dive" : "Hold to dive, slide up to climb",false);
    }
}
static void courseTabs(int x,int w,const char *name,const char *detail,bool guide,bool perch) {
    int h=wingHeight(),cx=x+w/2;
    touchBox(x,7,w,h,18,INK,221);
    for (int i=0;i<2;i++) {
        int at=i ? x+w-h : x;
        directionArrow(at+h/2,7+h/2,i ? 1 : -1,0,CREAM);
        touchCell(at,7,h,h,TOUCH_ACTION,0,i ? RIGHT : LEFT);
        touchName(perch ? (i ? "Next perch" : "Previous perch") :
                          (i ? "Next destination" : "Previous destination"));
    }
    drawText(-cx,7+h/2-(detail ? 25 : 12),0,guide ? TEAL : GOLD,name,w-2*h-8);
    if (detail) drawText(-cx,7+h/2,0,CREAM,detail,w-2*h-8);
}
void touchFlight(const Game *g,const char *name,int metres) {
    const WindTrip *w=&g->winds;
    bool peak=w->peak.here, kite=!peak && w->near==GO_KITE+1;
    char distance[48];
    snprintf(distance,sizeof distance,"%dm",metres);
    courseTabs(12,354,name,distance,w->steer,false);
    char *read=appleDisplay.reading;
    size_t size=sizeof appleDisplay.reading;
    snprintf(read,size,"%s. %d metres.%s",name,metres,w->steer ? " Guide on." : "");
    if (!peak) {
        const char *const labels[]={"Sun","Rain","Snow","Fog"};
        _Static_assert(COUNT(labels)==WIND_LABELS,"weather labels");
        for (int i=0;i<WIND_LABELS;i++) if (g->p.winds & (unsigned)LABEL_GOT<<i) {
            size_t at=strlen(read);
            if (at<size) snprintf(read+at,size-at," %s collected.",labels[i]);
        }
    }
    appleDisplay.readingFrame=(DFPrompt){12+wingHeight(),7,354-2*wingHeight(),wingHeight()};
    int hand=pilotSide(false),wing=pilotSide(true);
    int h=wingHeight(),step=h+2, foot=422-h;
    wingKey(hand,119,WingWidth,"Land",START);
    wingKey(hand,119+step,WingWidth,"Guide",UP);
    wingKey(hand,119+2*step,WingWidth,"Home",DOWN);
    wingMeter(hand,119+2*step,w->home,HOME_HOLD);
    wingKey(hand,foot,WingWidth,"Boost",SPRINT);
    altitudeTrack(wing,foot-step-2*h-2,"Rise",0);
    wingKey(wing,foot-step,WingWidth,"Loop",X);
    wingMeter(wing,foot-step,w->loop,LOOP_TICKS);
    wingKey(wing,foot,WingWidth,peak ? "Breathe" : kite ? "Catch" : "Flap",A);
    if (!peak && !kite) wingMeter(wing,foot,w->flap,FLAP_TICKS);
    int next=TOUCH_MOVE_RIGHT ? hand-116 : hand+WingWidth+2;
    if (w->racing) wingKey(next,119,114,"Practice",L);
    if (w->racing || w->done) {
        // Five tall targets leave no room below the race clock on a
        // very short screen. Move the restart beside practice only then.
        bool shortView=foot-step-2*h-step-2<115;
        int at=next+(TOUCH_MOVE_RIGHT ? -100 : 116);
        wingKey(shortView ? at : wing,shortView ? 119 : foot-step-2*h-step-2,
                WingWidth,w->racing ? "Restart" : "Again",R);
    } else if (!peak && w->goal==GO_LOFT && carryingFurl(&g->p) && w->lee<2)
        wingKey(TOUCH_MOVE_RIGHT ? hand-140 : next,119,138,w->direct ? "White flags" : "Fly direct",R);
}

// ROUND_PAGE has its own footer. General notices normally appear
// only in PLAY, losing the message from the rescued passengers.
void touchWindReport(const Game *g,const char *hint) {
    const WindTrip *w=&g->winds;
    bool urgent=w->home>6 || w->boing || (w->near && (w->hold || w->rushed || w->near==GO_KITE+1))
                || (w->missed && w->racing);
    bool notice=!urgent && g->notice && *g->msg;
    char line[256];
    touchWording(notice ? g->msg : hint,line,sizeof line);
    drawText(-320-touchInset(),435,0,notice || urgent || w->near ? GOLD : CREAM,line,582);
    char *read=appleDisplay.reading;
    size_t n=strlen(read),size=sizeof appleDisplay.reading;
    if (n<size) snprintf(read+n,size-n," %s",line);
}

// The book, ideas and pause menu don't steer Rime. Dock them above the
// score instead of stacking them over the incoming stream of feathers.
static void courierScore(int y,int delivered,int feathers,int burst) {
    touchBox(12,y,173,33,12,INK,193);
    // A folded envelope for deliveries. The book opens the actual journal.
    rect(23,y+10,21,14,GOLD,255);
    inkFace((Point){23,y+10},(Point){44,y+10},(Point){33,y+20},0x9a5735,255);
    inkFace((Point){23,y+10},(Point){44,y+10},(Point){33,y+17},CREAM,255);
    label(51,y+4,0,CREAM,"%d/3",delivered);
    icon(94,y+5,23,I_UPDRAFT,TEAL);
    label(122,y+4,0,CREAM,"%d/12",feathers);
    if (burst) {
        touchBox(20,y+31,157,4,2,INK,221);
        touchBox(20,y+31,157*burst/105,4,2,TEAL,255);
    }
}

void dfWindPost(const Game *g,int post,int symbol,const char *turn,float distance,int delivered) {
    int hand=pilotSide(false),wing=pilotSide(true),h=wingHeight(),step=h+2;
    const Flight *f=&g->flight;
    const Perch *to=perches+f->goal;
    wingKey(8,7,88,"Book",SELECT);
    wingKey(98,7,90,"Ideas",WONDER);
    wingKey(190,7,92,"Pause",START);
    courierScore(8+h,delivered,blueFeathers(&g->p),f->burst);
    const char *face=!strcmp(turn,"<<") ? "Left" : !strcmp(turn,">>") ? "Right" :
                     distance<13 ? "At the post" : "Ahead";
    bool dive=post<0 && distance<13;
    if (storyGuide(g)) {
        char line[80];
        if (dive) snprintf(line,sizeof line,"Dive to land");
        else if (post==f->goal) snprintf(line,sizeof line,"In reach");
        else snprintf(line,sizeof line,"%s   %.0f m",face,distance);
        courseTabs(290,touchWidth()-300,to->name,line,f->steer,true);
        int x=290+h+3;
        if (x+28+textWidth(to->name,0)/2<290+(touchWidth()-300)/2)
            icon(x,7+h/2-12,24,symbol,to->paint);
    } else courseTabs(290,touchWidth()-300,"Perches",NULL,f->steer,true);
    char *read=appleDisplay.reading;
    size_t size=sizeof appleDisplay.reading;
    if (storyGuide(g))
        snprintf(read,size,"%s. %s, %.0f metres.%s",to->name,face,distance,dive ? " Dive to land." : "");
    else snprintf(read,size,"Perches.");
    size_t used=strlen(read);
    snprintf(read+used,size-used," Height %d metres. %d of 3 deliveries. %d of 12 blue feathers.%s",
             (int)f->altitude,delivered,blueFeathers(&g->p),f->steer ? " Steering to the perch." : "");
    appleDisplay.readingFrame=(DFPrompt){290+h,7,touchWidth()-300-2*h,h};
    wingKey(hand,47+h,WingWidth,"Line up",UP);
    if (f->steer) touchBox(hand+26,47+h+h/2+16,WingWidth-52,3,1,TEAL,240);
    touchStatus(f->steer ? "Steering to the selected perch" : "Turn toward the selected perch",f->steer);
    wingKey(hand,474-h-step,WingWidth,"Swift",SPRINT);
    wingKey(hand,474-h,WingWidth,"Home",DOWN);
    wingMeter(hand,474-h,f->recall,CALL_HOME);
    altitudeTrack(wing,349-3*h,"Climb",(int)f->altitude);
    // Away from a post, Check and Letters used to open the same bag.
    // The landing action lives only on the named post below the rider.
    wingKey(wing,351-h,WingWidth,"Letters",X);
}

// Printed on the same stock as the bag. Keep the seal in the margin
// and reserve a separate row for the player's decision on every height.
static void letterPaper(int x,int top,int bottom) {
    int w=640-2*x, h=bottom-top;
    touchBox(x+2,top+6,w,h,14,INK,96);
    touchBox(x-2,top-2,w+4,h+4,14,0xb77848,255);
    touchBox(x,top,w,h,12,0xffedc0,255);
    for (int i=x+15;i+19<=640-x-12;i+=23) {
        rect(i,top+8,9,3,0xbf6145,255);
        rect(i+10,top+8,9,3,0x418199,255);
    }
}

void dfFlightMessage(const Game *g,const char *title,const char *body,int symbol) {
    const int card=g->flight.card;
    bool home=card==GATE_RETURN, fire=card==FIRST_LIGHT;
    const char *reward=(g->p.ledger&KEYSTONE) ? "First fire set in the crown" : "First fire collected";
    const char *answer=home ? "Return to the pass" : fire ? "Fly on" :
                       card==MAIL_REPLY ? "Fold the reply" : "Fly with Rime";
    char prose[512];
    touchWording(body,prose,sizeof prose);
    int height=wingHeight(), y=469-height;
    // The reply arrives while the lamp or fire is coming to life.
    // Use the actual number of lines and give the prize a place in
    // the heading so the center of the island stays in view.
    bool reply=fire || card==MAIL_REPLY;
    int edge=reply ? 17 : 40;
    int w=640-2*(edge+21);
    int lines=reply ? (int)clamp(dfPanelLines(prose,w),1,3) : 3;
    int depth=reply ? 59+25*lines : 155;
    int top=y-13-depth;
    if (reply && g->p.area==KITE_SEA) {
        // The post can sit below the saddle when the player stops
        // directly over it. Move the paper, never the choice or camera.
        SkyPoint post=perches[fire ? SKY_HEARTH : letters[g->flight.paper].to].sky;
        Point uv;
        int pin=appleDisplay.air.replySide;
        if (pin>0 || (!pin && dfWorldToHUD((V){post.x,post.y-8.54f,post.z},&uv) && uv.z>240))
            top=11;
    }
    letterPaper(edge,top,top+depth);
    int cx=edge+(reply ? 35 : 40),cy=top+(reply ? 33 : 45);
    int r=reply ? 17 : 21,mark=reply ? 12 : 14;
    touchBox(cx-r,cy+2-r,2*r,2*r,r,0x843321,255);
    touchBox(cx+1-r,cy-r,2*r-2,2*r-2,r-1,0xb73e30,255);
    icon(cx-mark,cy-mark-1,2*mark,symbol,0xffedaf);
    int rewardWidth=fire ? (int)fminf(308,textWidth(reward,0)) : 0;
    int start=cx+(reply ? 29 : 35),end=640-edge-21;
    drawText(start,cy-17,1,0x492d38,title,end-start-rewardWidth-12);
    if (fire) drawText(end-rewardWidth,cy-12,0,0x185b53,reward,rewardWidth);
    dfPanelWrap(edge+21,top+(reply ? 52 : 70),w,lines,prose,0x472b37);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s%s%s",
             card==WIND_READY ? "Rime in the Kite Sea" : title,prose,
             fire ? " " : "",fire ? reward : "");
    appleDisplay.readingFrame=(DFPrompt){edge,top,640-2*edge,depth};
    if (home || card==WIND_READY) {
        touchButton(38,y,232,height,home ? "Keep flying" : "Stay here",B);
        touchButton(280,y,322,height,answer,A);
    } else touchButton(edge-2,y,644-2*edge,height,answer,A);
}

// Put both paging arrows above the letter so a second finger can never
// turn a page by touching Offer. The destination stays a puzzle until
// the player asks to read it or has already delivered this letter.
void dfPostBag(const Game *g,int post,int symbol) {
    const Flight *f=&g->flight;
    const Letter *l=&letters[f->paper];
    const char *address=perches[l->to].name;
    bool give=f->card==MAIL_CHOOSER && post>=0;
    bool sent=g->p.sent & (1u<<l->to);
    const char *title=give ? perches[post].name : "Letters from the Night";
    int h=wingHeight(), w=h<62 ? 62 : h;
    touchBox(36,13,568,85,22,INK,232);
    dfArrowButton(44,55-w/2,w,LEFT,"Previous letter");
    dfArrowButton(596-w,55-w/2,w,RIGHT,"Next letter");
    drawText(-320,22,1,GOLD,title,464-2*w);
    label(-320,61,0,CREAM,"Letter %d of %d",f->paper+1,POST_BAG);

    const Color brown=0x472b37;
    letterPaper(40,115,376);
    icon(60,139,40,symbol,0xb94933);
    drawText(116,141,1,brown,l->seal,454);
    paragraph(l->letter,64,195,512,brown);
    rect(64,320,512,1,0xb47652,255);
    char note[112]="";
    if (f->wrong) snprintf(note,sizeof note,"The bell stays quiet. Try another letter.");
    else if (sent || f->reveal) snprintf(note,sizeof note,"%s   /   %s",sent ? "Delivered" : "For",address);
    if (*note) drawText(-320,334,0,f->wrong ? 0x992923 : 0x185b53,note,512);
    else drawText(-320,334,0,0x7d4937,"The address has faded.",512);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. Letter %d of %d. %s. %s %s",
             title,f->paper+1,POST_BAG,l->seal,l->letter,note);
    appleDisplay.readingFrame=(DFPrompt){40,115,560,261};

    int y=469-h;
    touchButton(38,y,119,h,"Close",B);
    if (!sent && !f->wrong)
        touchButton(165,y,210,h,f->reveal ? "Hide address" : "Read address",Y);
    touchButton(383,y,219,h,give ? "Offer" : "Pin address",A);
}

void dfFlightNotes(void) {
    static const char *const lines[]={
        "Steer on the left. Drag on the right to look around.",
        "Push forward to fly. Lift to hover. Pull back to reverse.",
        "Push forward past the rim, or drag from Swift.",
        "Slide between Climb and Dive to change height.",
        "Choose a perch with the arrows. Tap Line up to face it.",
        "Drag forward to fly there. Dive to reach the post.",
        "Open Letters to read or pin an address.",
        "Tap the post name to deliver a letter or land.",
        "Drag the sky to look around while reading a reply.",
        "Hold Home to return to the White Spine."
    };
    dfPanelPaper(640);
    icon(38,30,36,I_UPDRAFT,GOLD);
    drawText(88,30,1,GOLD,"Rime's flight notes",516);
    char *read=appleDisplay.reading;
    size_t size=sizeof appleDisplay.reading;
    snprintf(read,size,"Rime's flight notes.");
    for (int i=0;i<COUNT(lines);++i) {
        const char *line=i==0 && TOUCH_MOVE_RIGHT ? "Steer on the right. Drag on the left to look around." : lines[i];
        drawText(38,86+31*i,0,i==COUNT(lines)-1 ? GOLD : CREAM,line,564);
        size_t n=strlen(read);
        if (n<size) snprintf(read+n,size-n," %s",line);
    }
    appleDisplay.readingFrame=(DFPrompt){30,22,580,370};
    touchButton(34,406,572,wingHeight(),"Back to pause",B);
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
    bool mail=mailCount(&g->p)>0;
    touchButton(16,407,107,62,"Leave",B);
    touchButton(130,407,109,62,"Help",SELECT);
    if (mail) touchButton(246,407,155,62,"Replies",X);
    touchButton(mail ? 408 : 246,407,mail ? 216 : 378,62,"Set out",A);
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
    int pilot=pilotSide(false),wing=pilotSide(true);
    int h=wingHeight(),step=h+2,foot=418-h;
    wingKey(pilot,96,WingWidth,"Back",L);
    wingKey(pilot,96+step,WingWidth,"Help",SELECT);
    if (!fight) wingKey(pilot,foot,WingWidth,"Boost",SPRINT);
    altitudeTrack(wing,fight ? foot-step-2*h-2 : 418-2*h,"Rise",0);
    if (fight) {
        wingKey(wing,foot-step,WingWidth,"Guard",A);
        wingKey(wing,foot,WingWidth,"Strike",X);
        wingMeter(wing,foot-step,n->guard,DEFLECT_REST+DEFLECT_TICKS);
        wingMeter(wing,foot,n->fire,BOLT_TICKS);
    }
    int cx=touchWidth()/2;
    touchBox(cx-304,424,608,46,13,INK,224);
    drawText(-cx,435,0,fight ? GOLD : CREAM,message,580);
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
