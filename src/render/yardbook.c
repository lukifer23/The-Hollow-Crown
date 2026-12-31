#include "interface.h"

static void controls(const char *s) {
    panel(12,424,616,45);
    label(-320,434,0,CREAM,"%s",s);
}
static const char *seals(unsigned k, int i) {
    bool crossed=k & (BRIDGE_MARK<<i), fought=k & (BOUT_MARK<<i);
    return crossed ? fought ? "Both" : "Bridge" : fought ? "Bout" : "Open";
}
static void board(const Game *g, bool log) {
    unsigned k=g->p.trials;
    int n=yardRound(k);
    panel(23,20,594,385);
    label(47,40,1,GOLD,"%s",log?"Names in the wood":"The Warden's Trials");
    label(47,85,0,CREAM,"%s",log?"One name each side of a line, all the way down.":
          "A bridge or a bout on each line. Both earn a stamp.");
    for(int i=0;i<YARD_ROUNDS;i++) {
        int y=TOUCH_UI && !log ? 136+64*i : 135+53*i;
        bool locked=i>n;
        bool chosen=!log && i==g->yard.round;
#if defined(__APPLE__)
        if (TOUCH_UI && !log) {
            touchBox(41,y-18,558,60,9,chosen?SELECTED:INK,255);
            if (!locked) {
                char name[76];
                snprintf(name,sizeof name,"%s, %s%s",yardName(i),seals(k,i),chosen?", selected":"");
                touchCell(41,y-18,558,60,TOUCH_TRIAL,i,0);
                touchName(name);
            }
        } else
#endif
            rect(41,y-10,558,46,chosen?SELECTED:INK,255);
        icon(53,y-2,28,locked?I_LOCK:chosen?I_COMPASS:I_LAMP,locked?MUTED:chosen?GOLD:TEAL);
        label(89,y,0,locked?MUTED:chosen?GOLD:CREAM,"%s",yardName(i));
        label(334,y,0,i<n?TEAL:MUTED,"%s",locked?"Later":seals(k,i));
        if (k & (CLEAN_MARK<<i))
            label(455,y,0,GOLD,"No hits");
    }
    if (log)
        paragraph(k & HALL_SIGNED?
            "Brock and Dot. Dot and you. Room underneath for the next two. A little hollow in the wood where people touch the names.":
            "Brock and Dot. The letters have worn smooth under people's thumbs. Two blank spaces below the last pair.",
            48,303,535,TEAL);
    else {
        label(48,TOUCH_UI?319:307,0,TEAL,"%s",n==3?k & HALL_SIGNED?"Come back for any missing marks.":"All three! Take the bell at the far end.":
              "The bridges have no time limit.");
        label(48,TOUCH_UI?358:350,0,MUTED,TOUCH_UI?"Choose a trial. Tap Rest to pause on the floor.":
              "<  >   Choose       Select   Pause on the floor");
    }
    controls(log?"A   Put it back":"A   Take the bridge       X   Bout       B   Leave");
}
static void firstLook(void) {
    panel(24,30,592,377);
    label(49,47,1,GOLD,"The other end");
    drawChapterAt(52,116,166,192,YARD_PLATE);
    paragraph("Dot is trying to carry a lamp with two very short handles. She can reach either one.",
              247,111,337,CREAM);
    paragraph("'On a dark road, you need one hand free. Take the other end for me?'",
              247,242,337,CREAM);
    label(-320,359,0,TEAL,"Stand on the gold mark to practise with Dot.");
    controls("A   Go with her");
}
static void lesson(const Yard *y) {
    static const char *const bouts[]={
        "The Stag lowers his antlers, fixes his line and charges. Dodge sideways or meet him with your guard. Touch him twice.",
        "The Hare circles. A false start means a second cut. Block twice or catch the first one with a perfect guard. Touch her twice.",
        "Dot can hold one mask. After each touch, press Y to swap. Watch who comes free. Two touches on each mask."};
    static const char *const bridges[]={
        "Stand on a moon to lower the moon bridge. Switch to the other walker. Cross and find a second moon to let your partner over.",
        "The sun opens the sun bridge. The moon opens the moon bridge. Sometimes you have to go back for your partner.",
        "Two bridges each. Stand on a mark for Dot. Once she's on the bridge you can step off. Look for a way around."};
    panel(23,24,594,384);
    label(46,44,1,GOLD,"%s",y->sample?"Try the fitting":yardName(y->round));
    if (y->lit) {
        label(46,96,0,TEAL,"%s",y->bout ? "Guard the wick   /   Three tries" : "Carry the flame   /   No clock");
        paragraph(y->bout ?
                  (TOUCH_UI?"After a touch, step into the lamp ring. Tap Dot to free the next mask. Stay in the ring. Wait for Dot to call Guard!":
                  "After a touch, step into the lamp ring. Y frees the next mask. Stay in the ring. Wait for Dot to call Guard!") :
                  "You're holding one end each. Take up to two steps. Then move the other walker or ask Dot to brace for one more.",
                  46,144,543,CREAM);
        label(46,277,0,TEAL,"%s",y->bout ? "The Hare pretends to go early." : "Put one walker on each white diamond.");
        label(46,313,0,CREAM,"%s",TOUCH_UI ?
              (y->bout ? "Guard on the call, then tap Strike." : "Tap the gold corners or switch walkers.") :
              y->bout ? "L   Guard on the call     X   Counter" : "Y   Swap    A   Brace    X   Restart");
        label(46,350,0,CREAM,"Same stamp either way.");
        controls("A   Begin lit       Y   Put it out       B   List");
        return;
    }
    label(46,96,0,TEAL,"%s",y->bout?"Padded blades   /   Three misses end the bout":"Put one walker on each white diamond.");
    paragraph(TOUCH_UI && y->bout && y->round==2 ?
              "Dot can hold one mask. After each touch, tap Dot to swap. Watch who comes free. Two touches on each mask." :
              y->bout?bouts[y->round]:bridges[y->round],46,144,543,CREAM);
    if (y->bout) {
        label(46,277,0,TEAL,"Move freely. You face the active mask.");
        label(46,313,0,CREAM,TOUCH_UI?"Guard just before a hit or Dodge to evade.":"L   Guard just before a hit      B   Dodge");
        label(46,350,0,CREAM,TOUCH_UI?"Strike up close when the mask rests.":"X   Strike up close when the mask rests");
    } else {
        label(46,278,0,TEAL,"Take as long as you like.");
        label(46,314,0,CREAM,TOUCH_UI?"Tap a plank with gold corners to step onto it.":"One press moves one square.");
        label(46,350,0,CREAM,TOUCH_UI?"Tap Switch to move your partner.":"Y   Switch walkers          X   Start over");
    }
    controls(y->sample?"A   Practise free      B   Back to bench":
             y->round==2?"A   Begin         Y   Light the lamp         B   List":
                         "A   Begin          B   Back to the list");
}
static void gripPanel(const Game *g) {
    const Save *p=&g->p;
    int fit=g->yard.fit, worn=(p->trials/FITTING)&3;
    bool owned=p->trials & FITTING_PAID;
    bool asking=g->yard.mode==YARD_BUY;
#if defined(__APPLE__)
    if (TOUCH_UI && !asking) {
        for (int i=0;i<FITTINGS;++i) {
            int x=16+i*205;
            const char *title=gripName(i);
            char name[80];
            snprintf(name,sizeof name,"%s%s%s",title,i==worn?", equipped":"",fit==i?", selected":"");
            touchBox(x,12,198,60,9,fit==i?GOLD:0x486780,252);
            touchBox(x+2,14,194,56,8,fit==i?SELECTED:INK,248);
            label(-x-99,i==worn?18:30,0,fit==i?GOLD:CREAM,"%s",title);
            if (i==worn) label(-x-99,41,0,TEAL,"On now");
            touchCell(x,12,198,60,TOUCH_GRIP,i,0);
            touchName(name);
        }
    } else
#endif
    {
        panel(16,13,608,60);
        label(36,27,1,GOLD,"%s",gripName(fit));
        label(323,33,0,CREAM,"On now    %s",gripName(worn));
    }
    panel(15,261,610,153);
    // Show the same timings used by the sword and the practice blade.
    label(31,276,0,TEAL,"Recovery    %d  >  %d",yardDelay(worn),yardDelay(fit));
    label(335,276,0,TEAL,"Guard    %d  >  %d",yardParry(worn),yardParry(fit));
    label(31,309,0,CREAM,"%s",fit==HEAVY_GRIP?"Longer perfect guard. Slower to swing again.":
          fit==QUICK_GRIP?"Quicker swings. A shorter perfect guard.":"The plain oak hilt. Even weight.");
    const char *cost=!(p->flags & ARMED)?"Borrow a blade here. Fit yours when you have it.":
                     owned?"Paid in full. Every change is free.":g->yard.message==SAY_SHORT?yardMessage(SAY_SHORT):
                     "Both fittings cost 6 coins and 1 sky glass once.";
    label(31,344,0,GOLD,"%s",cost);
    if (asking)
        label(31,378,0,CREAM,"%s",longReady(p)?"Fit Sunsteel? Longwatch stays in your hand.":holds(p,SWORD)?"Fit Sunsteel? Bodkin stays in your hand.":"Fit this to Sunsteel? You can undo it here.");
    else if (!owned && (p->flags & ARMED))
        label(31,378,0,MUTED,"You have %d coins and %d sky glass.",p->gold,stock(p,SKY_GLASS));
    else
        label(31,378,0,MUTED,"Times in ticks. Sunsteel only. Keeps the ribbon.");
    if (asking)
        controls(owned?"A   Change for free       B   Cancel":"A   Pay and fit       B   Cancel");
    else if (TOUCH_UI)
        controls(worn==fit || !(p->flags & ARMED)?"X   Try it     B   Leave":"X   Try     A   Fit     B   Leave");
    else
        controls(worn==fit || !(p->flags & ARMED)?"<  >   Choose     X   Try it     B   Leave":"<  >   Choose     X   Try     A   Fit     B   Leave");
}
static const char *maskCall(const Yard *y, const YardRival *r) {
    if (y->lit && y->traded && !coversLamp(y))
        return lampSide(y)>0 ? "Right lamp" : "Left lamp";
    if (y->protect) {
        if (!coversLamp(y))
            return "Back to ring!";
        if (catchTheWick(y))
            return y->guard ? "Covered!" : TOUCH_UI ? "Guard!" : "L   Guard!";
        return y->active==HARE_MASK && r->mode==LIFT_SHIELD && r->age>=21 ? "Wait for Dot" : "Wait";
    }
    if (y->traded)
        return TOUCH_UI ? "Swap with Dot" : "Y   Swap with Dot";
    switch (r->mode) {
    case FOLLOW_STEP: return y->guard?"Guard up":"Watch";
    case LIFT_SHIELD:
        if (r->second)
            return "Second cut!";
        if (y->active==STAG_MASK)
            return r->length-r->age<=29?"Line fixed!":"Antlers up";
        if ((r->run&1) && r->age>=10)
            return "Two cuts";
        return "Blade up";
    case YARD_RUSH: return y->active==STAG_MASK?"Charge!":"Cut!";
    case CATCH_BREATH:
    case PINNED_STEP:
        return dist(y->x-r->x,y->z-r->z)>2.12f?"Step closer":TOUCH_UI?"Strike!":"X   Touch!";
    }
    return "Give ground";
}
static const char *floorMessage(int message) {
    switch (message) {
    case SAY_TOGETHER: return "One walker per plank. Tap Switch.";
    case SAY_OTHER: return "Tap Dot to trade places.";
    case SAY_WEIGHT: return "Switch walkers or ask Dot to brace.";
    case SAY_BRIGHT: return "Still alight! Strike the mask.";
    default: return yardMessage(message);
    }
}
static void matPanel(const Yard *y) {
    const YardRival *r=y->rival+y->active;
    bool open=r->mode==CATCH_BREATH || r->mode==PINNED_STEP;
    panel(12,10,616,53);
    label(26,20,0,CREAM,"%s   %d / 2",y->active==STAG_MASK?"Stag":"Hare",r->hits);
    label(-320,20,0,open?TEAL:GOLD,"%s",maskCall(y,r));
    label(489,20,0,RUST,"%d %s",y->lives,y->lives==1?"try":"tries");
    if (open || r->mode==LIFT_SHIELD) {
        rect(204,47,232,5,INK,255);
        rect(204,47,232*(open?r->length-r->age:r->age)/r->length,5,open?TEAL:GOLD,255);
    }
    if (y->round==2 && !y->traded) {
        panel(12,69,137,37);
        label(24,74,0,TEAL,"%s   %d / 2",y->active==STAG_MASK?"Hare":"Stag",y->rival[y->active^1].hits);
    }
    if (TOUCH_UI) {
        if (y->protect || y->timeout || y->traded) {
            const char *cue = y->protect && catchTheWick(y) ? "Guard, then close in and strike" :
                              y->timeout ? floorMessage(y->message) :
                              y->traded ? "Stay in the ring" : "Guard the light";
            rect(90,354,460,41,INK,213);
            label(-320,363,0,TEAL,"%s",cue);
        }
        controls(y->traded ?
                 "Hold L1   Guard     X   Strike     B   Dodge     Y   Dot     Start   Rest" :
                 "Hold L1   Guard     X   Strike     B   Dodge     Start   Rest");
        return;
    }
    if (y->lit && y->traded) {
        controls(coversLamp(y) ? "Y   Ready, Dot!    Stay in the ring" : "Stand in the ring by the lamp.");
        return;
    }
    if (y->protect) {
        controls(y->timeout && (y->message==SAY_EARLY || y->message==SAY_LOST) ? yardMessage(y->message) :
                 !coversLamp(y) ? "Step back inside the ring." :
                 catchTheWick(y) ? "L   Guard now!   Then step close and press X" :
                 y->blocking ? "Let go of L and wait for the call." : "Keep the light safe. Wait for Guard!");
        return;
    }
    controls(y->traded?"Y   Give this one to Dot":y->timeout?yardMessage(y->message):
             "L   Guard    B   Dodge    X   Strike    Select   Rest");
}
static void bridgePanel(const Yard *y) {
    panel(12,10,616,44);
    label(28,20,0,TEAL,"%s",y->active?"Dot":"You");
    if (y->lit) {
        int held = y->active ? -y->load : y->load;
        label(-320,20,0,CREAM,"%s",y->brace ? "One more step" : held<=0 ? "Two steps left" :
              held==1 ? "One step left" : "Take the weight");
    } else
        label(-320,20,0,CREAM,"%s",yardName(y->round));
    label(470,20,0,GOLD,"%d %s",y->turns,y->turns==1?"step":"steps");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchYardPlanks(y);
        bool brace=needsHand(y);
        const char *hint=y->timeout ? floorMessage(y->message) : brace ? "Switch or ask Dot to brace" :
                         y->lit && (y->active ? -y->load : y->load)>=3 ? "Switch walkers" :
                         y->turns ? NULL : "Tap a plank with gold corners";
        if (hint) {
            touchBox(58,60,524,34,8,INK,238);
            drawText(320-(textWidth(hint,0)<504 ? textWidth(hint,0) : 504)/2,65,0,TEAL,hint,504);
        }
        touchButton(32,406,brace?144:282,60,"Switch",Y);
        if (brace) touchButton(182,406,132,60,"Brace",A);
        touchButton(324,406,140,60,"Restart",X);
        touchButton(470,406,138,60,"Rest",B);
        return;
    }
#endif
    controls(needsHand(y) && (!y->timeout || y->message==SAY_WEIGHT) ? "Y   Move the other end    A   Ask Dot to brace" :
             y->timeout?yardMessage(y->message):"Move    Y   Switch    X   Restart    B   Rest");
}
static void resultPanel(const Game *g) {
    const Yard *y = &g->yard;
    panel(18,262,604,148);
    label(40,277,1,GOLD,"%s",!y->won?"A breather":y->sample?"A trial fitting":!y->bout?
          "Both across":y->lives==3?"A clean bout":"A good bout");
    const char *line=!y->won?
        y->protect?"Stay by the lamp. Let go of L. When Dot calls Guard, hold L. Touch the mask with X.":
        y->active==STAG_MASK?"Walk across his line after the marks fill in. Follow him to the wall and strike.":
                            "When she twitches her blade, wait for the second swing. Or tap L as the first cut lands.":
        y->sample?"Nothing spent or stamped. Try another grip or bring Sunsteel here.":
        y->round == 2 && heldJob(&g->p, HUNT) == YARD_CALL && jobReady(&g->p, HUNT) ?
            "'There. Just like that.' Dot signs your slip. 'Take it to the board outside.'" :
        y->lit && !y->newMark ? y->bout ?
            "'Still alight!' Dot cups her hands around the flame. 'I knew you had my side.' Same stamp." :
            y->helped ? "'We almost wore that lamp as a hat.' Dot blows it out. Same stamp." :
                        "'Not a drop of wax on my boots!' Dot holds up a foot for you to see. Same stamp." :
        !y->newMark?"You already have this stamp. The board remembers both ways.":
        y->round==2?"'Now we can ring the bell. You go first.' Look for two ropes on the north wall.":
        y->round==0?"Dot marks your first line. 'Go on then. A little further this time.'":
                    "'I knew you'd come back.' Only one line on the board left now.";
    paragraph(line,40,329,549,CREAM);
    controls(y->sample?"A   Bench     X   Again":"A   Carry on     X   Again     B   List");
}
void yardPanel(const Game *g) {
    const Yard *y=&g->yard;
    switch(y->mode) {
    case YARD_WELCOME: firstLook(); break;
    case YARD_BOARD: board(g,false); break;
    case YARD_LOG: board(g,true); break;
    case YARD_BENCH: case YARD_BUY: gripPanel(g); break;
    case YARD_BRIEF: lesson(y); break;
    case YARD_FLOOR:
        if(y->bout)
            matPanel(y);
        else
            bridgePanel(y);
        break;
    case YARD_RESULT: resultPanel(g); break;
    case YARD_RETURN:
        panel(20,264,600,146);
        paragraph("'When two wardens come in, we ring it.'\n'What if only one comes back?'\n'Then everybody goes out.'",44,278,548,CREAM);
        label(44,373,0,TEAL,"Two more names in the wood.");
        controls("A   Put down the rope");
        break;
    case YARD_PAUSE:
        panel(45,141,550,175);
        label(70,157,1,GOLD,"Off the floor");
        paragraph("You can step back in now or leave. The board keeps your stamps. This round starts over if you leave.",70,203,490,CREAM);
        controls("A   Continue        B   Leave this round");
        break;
    }
}
