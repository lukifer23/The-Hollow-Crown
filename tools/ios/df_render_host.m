// Replay actual pilot commands in a disposable save directory. Use the app's
// renderer for every named picture and for changed touch panels in the audit.
#include "platform.h"
#include "render.h"
#include "room.h"
#include "memories.h"
#include "conversations.h"
#include "DFGameHost.h"
#include "../../ios/Tests/ReturnShot.h"
#include "DFMetalGL.h"
#include "DFFigures.h"
#include "DFClockwork.h"
#include "DFUndertow.h"
#include "DFPatrol.h"
#include "DFUnlit.h"
#include "DFHarrow.h"
#include "DFSpout.h"
#include "DFHollows.h"
#include "DFWarden.h"
#include "DFWolves.h"
#include "DFShepherd.h"
#include "DFRime.h"
#include "DFRowan.h"
#include "DFLighting.h"
#include "DFNavigation.h"
#include "DFMotion.h"
#include "DFPoseClock.h"
#include "DFCoffer.h"
#include "DFJoinery.h"
#include "DFHearth.h"
#include "PilotTouch.h"
#include "DFTracks.h"
#include "DFMeadow.h"
#include "DFInput.h"
#include "DFTouchInput.h"
#include <limits.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[128];
    int index, area, page;
    float x, z;
} Marker;

static int width, height, reviewed, snapped, quality = -1;
static const char *directory, *selection;
// Keep the story palette independent of quality and daytime weather.
static const unsigned islandSkies[AREAS]={
    [STARLESS]=DFStarlessSky, [HALFWAY]=DFStarlessSky, [DARK_BIT]=DFStarlessSky,
    [DRIP_END]=DFSeaCeiling, [HIGH_TIDE]=DFUndersea, [DAWDLE]=DFPlaytimeSky,
    [UM]=DFPaperSky, [BACK_CUPBOARD]=DFCupboardSky, [TOPSY]=DFDuskSky,
    [TOPSIDE]=DFInvertedDusk, [KITE_SEA]=DFKiteSky
};
static bool sawIsland[AREAS];
static FILE *report;
static bool shots, audit, checkedPlaces, interiors, arrivals, visitedRoom[AREAS];
static size_t peakMetal;
static double leftEdge,topEdge,rightEdge,bottomEdge;
static int repetitions, repeatCheck, fixedPictures;
enum { SettleFrames = 40, BenchWarmup = 10 };
static unsigned char *baseline;
static double elapsedMilliseconds(void) {
    struct timespec stamp;
    clock_gettime(CLOCK_MONOTONIC,&stamp);
    return stamp.tv_sec*1000. + stamp.tv_nsec*.000001;
}
static unsigned char *pixels;

bool writeFrame(const char *directory, const char *name, unsigned char *pixels, int width, int height);

// Validate the transformed center used by UIKit. Taps use the menu queue and
// sustained actions use the same latched input as the device. Probing an
// action ends before step(), so no purchase, save or story branch is fired.
static bool checkAction(Game *view, const TouchRegion *r, double x, double y) {
    if (r->target == TOUCH_PRESS) {
        unsigned key = dfHostPress(x,y);
        dfTouchSetHeld(key);
        Cmd first = dfInputBuild(view,1);
        Cmd held = dfInputBuild(view,1);
        dfTouchSetHeld(0);
        Cmd up = dfInputBuild(view,1);
        return key == (unsigned)r->button && first.hit == key && first.held == key &&
               !held.hit && held.held == key && !up.held && !up.hit;
    }
    if (!dfHostTap(x,y)) return false;
    Cmd tap = dfInputBuild(view,1);
    dfNavApply(view,&tap);
    return tap.hit == (unsigned)r->button && tap.held == tap.hit;
}

// Probe the *displayed* hook or crystal, including non-solution taps.
// Run only the active puzzle handler on a private copy. The final
// countdown (which grants the quest fact) is never stepped here.
static bool checkLakeBoard(const Game *view,const TouchRegion *r,double x,double y) {
    static Game probe;
    probe=*view;
    int i=r->value;
    if (r->button!=A || !checkAction(&probe,r,x,y)) return false;
    Cmd touch={.hit=A,.held=A};
    if (r->target==TOUCH_CRYSTAL) {
        const LakePanel *p=&view->lake, *t=&probe.lake;
        if (view->page!=LAKE_LIGHTS || p->wait || (unsigned)p->round>=LAKE_BOARDS ||
            t->at!=i) return false;
        const LakeBoard *b=lakeBoards+p->round;
        if ((unsigned)i>=(unsigned)b->crystals) return false;
        int next=lakeTouch(b,p->state,i);
        wakeLake(&probe,touch);
        return t->state==next && t->touches==p->touches+1 &&
               t->wait==(lakeAwake(b,next) ? 80 : 0);
    }
    const PanPanel *p=&view->pans, *t=&probe.pans;
    if (view->page!=PAN_STACK || p->wait || (unsigned)p->round>=PAN_BOARDS ||
        (unsigned)i>=PAN_HOOKS || t->hook!=i) return false;
    const PanBoard *b=panBoards+p->round;
    panShelf(&probe,touch);
    bool unchanged=t->moves==p->moves && t->state==p->state && !t->wait;
    if (!p->holding)
        return unchanged && t->from==i && t->holding && t->holding==topPan(b,p->state,i)+1;
    if (i==p->from) return unchanged && !t->holding;
    int next=panMove(b,p->state,p->from,i);
    if (next<0) return unchanged && t->holding==p->holding && t->clang==80;
    int from,to;
    return !t->holding && t->state==next && t->moves==p->moves+1 &&
           t->wait==(panHint(b,next,&from,&to) ? 0 : 80);
}

static bool captureMarker(const char *name);

// Exercise an actual crowded map at the first opportunity in each run.
// Render its picker, scroll, then choose a name in the displayed viewport.
// The original card and command stream stay in charge of progression.
static bool checkPlaces(const Game *g) {
    if (checkedPlaces || g->page != MAP || g->desk.mode) return true;
    for (int k=0; k<appleDisplay.count; ++k) {
        TouchRegion r = appleDisplay.regions[k];
        if (r.target != TOUCH_MARK) continue;
        DFMenuItem item;
        if (!dfHostMenuItem(k,&item)) return false;
        if (!dfHostTap(item.x+item.w*.5,item.y+item.h*.5)) return false;
        int n = appleDisplay.nearby.count;
        if (n <= touchNearbyRows()) {
            dfHostCancel();
            continue;
        }
        Game picked = *g;
        Cmd cmd = {0};
        dfHostScroll(0,1);
        dfNavApply(&picked,&cmd);
        if (cmd.hit || appleDisplay.nearby.first != 1 || !dfGLBeginFrame(width,height,NULL) ||
            !frame(&picked)) return false;
        dfGLDrain();
        if (*dfGLLastError() || !dfHostLayout().scrollable) return false;
        if (captureMarker("nearbyPlaces")) {
            if (!writeFrame(directory,"nearbyPlaces",pixels,width,height)) return false;
            snapped++;
        }
        int index = touchNearbyRows();
        int row = appleDisplay.nearby.points[index].value;
        if (!dfHostMenuItem(index,&item) ||
            appleDisplay.regions[index].target != TOUCH_CHOICE ||
            !dfHostTap(item.x+item.w*.5,item.y+item.h*.5)) return false;
        dfNavApply(&picked,&cmd);
        if (picked.row != row || picked.page != MAP || cmd.hit || appleDisplay.nearby.count) return false;
        printf("PASS crowded map, %d nearby places, scrolled to row %d\n",n,row);
        checkedPlaces = true;
        return true;
    }
    return true;
}

// Branch from the first live puzzle and fishing screens reached by the
// pilot. Finish each on a second Game using hit tests and ordinary game
// ticks. Never write out this branch or consume the pilot's next command.
static bool checkedLock, checkedGlass, checkedFish[WATERS];
static bool checkedTricks[HOUSE_PETS], readWall, checkedKeys, checkedSong[TUNE_KINDS];
static bool checkedPost[ROADS], checkedBlink, checkedSleeve[FRAMES_TO_SEW];
static bool checkedSupper[2], checkedButton[2];
static bool checkedDial[2], checkedWater, checkedGarden, checkedWire, checkedPaint, checkedPlans;
static bool renderTurn(Game *play) {
    if (!dfGLBeginFrame(width,height,NULL) || !frame(play)) return false;
    dfGLDrain();
    return !*dfGLLastError();
}
static bool puzzleTap(Game *play, enum TouchTarget kind, int value, int key) {
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = &appleDisplay.regions[i];
        if (r->target != kind || r->button != key || r->value != value) continue;
        DFMenuItem item;
        if (!dfHostMenuItem(i,&item) || !dfHostTap(item.x+.5*item.w,item.y+.5*item.h)) return false;
        Cmd tap = dfInputBuild(play,1);
        dfNavApply(play,&tap);
        if (tap.hit != (kind==TOUCH_HOLD?0:(unsigned)key)) return false;
        step(play,tap);
        return true;
    }
    return false;
}
static bool activityControls(const char *name);
static bool deliverLetter(Game *play) {
    int moves = 0;
    while (play->p.skiff % POOLS != POST_POOL) {
        for (int i=0;i<14;++i) step(play,(Cmd){0});
        int start = play->p.skiff, key = lockHint(start), motion;
        int next = tryLock(start,key,&motion);
        if (++moves > PILOT_STATES || next == start || !renderTurn(play) || !activityControls("lock") ||
            !puzzleTap(play,TOUCH_ACTION,next%POOLS,key) || play->p.skiff != next) return false;
    }
    if (!(play->p.works & POST_DELIVERED) || !renderTurn(play) ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || play->page != PLAY) return false;
    printf("PASS Paper Lock, %d basin taps, letter delivered and exited\n",moves);
    return true;
}
static bool lightWindow(Game *play) {
    int moves = 0;
    while (!(play->p.lark & EIGHTH_LIGHT)) {
        if (!renderTurn(play) || !activityControls("window") || ++moves > SHUTTERS*PANES+1) return false;
        int ring = litRings(&play->p);
        if (ring == SHUTTERS) {
            if (!puzzleTap(play,TOUCH_ACTION,0,A)) return false;
        } else {
            int key = nextTurn(&play->p,ring) > 0 ? RIGHT : LEFT;
            if (!puzzleTap(play,TOUCH_RING,ring,key)) return false;
        }
        for (int i=0; i<10; ++i) step(play,(Cmd){0});
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || play->page != PLAY) return false;
    printf("PASS Eighth Window, %d ring and light taps, lit and exited\n",moves);
    return true;
}
static bool hookAndLand(Game *play) {
    int water = play->rod.water;
    // Hook from the center of the actual float's drag region.
    bool hook = false;
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = &appleDisplay.regions[i];
        if (r->target != TOUCH_PRESS || r->value != REEL_FLOAT) continue;
        DFMenuItem item;
        double start,span;
        if (!dfHostMenuItem(i,&item)) return false;
        double x = item.x+.5*item.w, y=item.y+.5*item.h;
        if (dfHostPress(x,y) != A || !dfHostReelStart(dfHostHit(x,y),x,&start,&span)) return false;
        dfTouchSetReel(1,start);
        dfTouchSetHeld(A);
        step(play,dfInputBuild(play,1));
        hook = play->rod.mode == REEL;
        break;
    }
    if (!hook || !renderTurn(play)) return false;
    // Lift, then steer by dragging the gold band. Use the visible fish
    // position from the preceding tick. There is no aim assist in the app.
    dfTouchSetReel(0,0);
    dfTouchSetHeld(0);
    Cmd released = dfInputBuild(play,1);
    if (released.held || released.hit) return false;
    step(play,released);
    bool band = false;
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = &appleDisplay.regions[i];
        if (r->target != TOUCH_PRESS || r->value != REEL_BAND) continue;
        DFMenuItem item;
        if (!dfHostMenuItem(i,&item)) return false;
        double x = item.x+.5*item.w, y=item.y+.5*item.h;
        dfTouchSetHeld(dfHostPress(x,y));
        for (int j=0;j<350 && play->rod.mode==REEL;++j) {
            double target = x + play->rod.trout*188*dfHostLayout().scale;
            double cursor,span;
            if (!dfHostReelStart(dfHostHit(target,y),target,&cursor,&span) ||
                fabs(cursor-play->rod.trout) > .001) return false;
            dfTouchSetReel(1,cursor);
            float before = play->rod.cursor;
            Cmd cmd = dfInputBuild(play,1);
            if (!(cmd.held & A) || fabsf(cmd.x) > 1) return false;
            step(play,cmd);
            if (fabsf(before-play->rod.cursor) > .0371f) return false;
        }
        band = true;
        break;
    }
    dfTouchCancel();
    if (!band || play->rod.mode != LANDED || !renderTurn(play) ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || play->page != PLAY) return false;
    printf("PASS fishing water %d, hooked, released, dragged, landed and exited\n",water);
    return true;
}
static bool lightPosts(Game *play) {
    int index = play->road.road;
    const NightRoad *r = nightRoads+index;
    int answer = roadAnswer(r), taps = 0;
    // Take down any misplaced lamps before reaching for the next one.
    for (int put=0; put<2; ++put) {
        for (int i=0; i<r->posts; ++i) {
            int bit = 1<<i;
            if (!(bit & (answer ^ play->road.lamps)) || !!(answer&bit) != put) continue;
            int before = play->road.lamps;
            if (!renderTurn(play) || !puzzleTap(play,TOUCH_LAMP,i,A) ||
                play->road.lamps != (before^bit)) return false;
            ++taps;
        }
    }
    if (!roadReady(r,play->road.lamps) || !renderTurn(play) ||
        !puzzleTap(play,TOUCH_ACTION,0,X) || play->page == LAMP_TABLE ||
        !(play->p.hold & (NEAR_LIT << index))) return false;
    printf("PASS night road %d, %d post taps and light the road\n",index,taps);
    return true;
}
static bool blinkRoad(Game *play) {
    unsigned before = play->p.hold;
    for (int row=1; row>=0; --row) {
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_BLINK,row,0) ||
            play->road.goodnight != !row || play->page != LAMP_TABLE ||
            play->p.hold != before) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || play->page == LAMP_TABLE ||
        !(play->p.hold & SENT_GOODNIGHT)) return false;
    puts("PASS both great lamp replies and a separate Blink");
    return true;
}
static bool sewFrame(Game *play) {
    Sleeve *s = &play->hem.frame;
    int index = s->frame, hint = 0, turns = 0;
    while (sleeveMoves(s,&hint)) {
        int before = s->turns;
        if (!hint || ++turns > 2*PILOT_EYES || !renderTurn(play) ||
            !puzzleTap(play,TOUCH_EYE,abs(hint)-1,hint<0 ? UP : DOWN) ||
            s->turns != before+1) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) ||
        play->hem.mode == HEM_TURN || !(play->p.sleeve & (HOME_SLEEVE << index))) return false;
    printf("PASS sleeve %d, %d eye taps and test\n",index,turns);
    return true;
}
static bool serveBoat(Game *play) {
    DishBoat *b = &play->meal.boat;
    unsigned goal = b->want == BREAD_PORTS ? BREAD_ASHORE : STEW_ASHORE;
    int taps = 0;
    while (play->meal.mode == ABOARD_FERRY) {
        int length, direction = boatWay(b,&length);
        int key = direction > 0 ? LEFT : direction ? RIGHT : A;
        int next = (b->place[b->steps]+direction+BERTHS)%BERTHS;
        // Exercise both the arrows and the artwork on the canal.
        int target = direction && (taps&1) ? next+1 : 0;
        if (length < 0 || ++taps > COURSE_CAP || !renderTurn(play) ||
            !puzzleTap(play,TOUCH_ACTION,target,key)) return false;
    }
    if (play->meal.mode != SERVED || !(play->p.pearYard & goal)) return false;
    printf("PASS %s boat, %d taps to serve\n",goal == BREAD_ASHORE ? "bread" : "stew",taps);
    return true;
}
static bool sailButton(Game *play) {
    ButtonBoat *b = &play->tub;
    int before = seatsTaken(buttonLog(play));
    if (before < MICE-1) {
        // Change guests in both directions and take a second passenger.
        int initial = b->guest;
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,DOWN) || b->guest == initial ||
            !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,UP) || b->guest != initial)
            return false;
        if (b->guest == MICE && (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,DOWN)))
            return false;
    }
    int count = b->guest == MICE ? 1 : 2, taps = 0;
    while (listToRight(b)) {
        int key = listToRight(b)>0 ? LEFT : RIGHT;
        if (++taps>6 || !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,key)) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || b->mode != CAST_OFF) return false;
    for (int t=0; t<ALL_ASHORE && b->mode == CAST_OFF; ++t) step(play,(Cmd){0});
    if (b->mode != AT_FAR_BANK || seatsTaken(buttonLog(play)) != before+count) return false;
    printf("PASS %s button boat, %d passengers ashore after %d spool taps\n",
           b->wet ? "wet" : "dry",count,taps);
    return true;
}
static bool turnDial(Game *play) {
    Sandbook *s = &play->sand;
    int hand, d, taps = 0;
    while ((d = shadeHint(s->hand,s->station,play->p.tallrain,&hand))) {
        if (++taps > 2*SHADE_HOURS || !renderTurn(play) || !activityControls("clock") ||
            !puzzleTap(play,TOUCH_DIAL,hand,d<0 ? LEFT : RIGHT) || s->pick != hand) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) ||
        !(play->p.sundrift & (WEST_SHADE << s->station))) return false;
    printf("PASS Sundrift clock %d, %d turns and Test shadow\n",s->station,taps);
    return true;
}
static bool pourGlasses(Game *play) {
    Sandbook *s = &play->sand;
    int taps = 0;
    const unsigned locks[] = {LATCH_FOUR,LATCH_TWO,LATCH_ONE};
    const int keys[] = {UP,DOWN,A};
    for (int i=0; i<3; ++i) {
        if (!renderTurn(play) || !activityControls("water") || !puzzleTap(play,TOUCH_LATCH,i,0) || !s->clue || s->station != i)
            return false;
        int move;
        while ((move = glassHint(s->glass,locks[i])) >= 0) {
            if (++taps > 48 || !renderTurn(play) || !puzzleTap(play,TOUCH_GLASS,move/GLASS_MOVES,0) ||
                s->pick != move/GLASS_MOVES || !renderTurn(play) ||
                !puzzleTap(play,TOUCH_ACTION,0,keys[move%GLASS_MOVES])) return false;
        }
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X) ||
            !(play->p.sundrift & locks[i])) return false;
    }
    printf("PASS water clock, %d moves and all three latches\n",taps);
    return true;
}
static bool chooseGarden(Game *play) {
    for (int i=0; i<2; ++i) {
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_GARDEN,i,0) || play->sand.pick != i ||
            !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || play->sand.mode != SAND_CHECK ||
            (play->p.sundrift & GARDEN_FLOW) || !renderTurn(play) ||
            !puzzleTap(play,TOUCH_ACTION,0,i ? A : B)) return false;
    }
    if (!(play->p.sundrift & LAMP_GARDEN) || play->sand.mode != SAND_WOKEN) return false;
    puts("PASS both garden previews, choose again, and send the water");
    return true;
}
static bool threadWire(Game *play) {
    while (play->green.turn < 4) {
        int turn = play->green.turn;
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,lacingTurn(turn)) ||
            play->green.turn != turn+1) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || !(play->p.curtain & LIFELINE))
        return false;
    puts("PASS all four wire eyes and the lifeline");
    return true;
}
static bool cottagePlans(Game *play) {
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_COTTAGE,WORK_PAINT,0)) return false;
    int cost = cottageWorks[WORK_PAINT].price, before = play->p.gold;
    if (play->drawing.row != WORK_PAINT || play->drawing.sure ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || !play->drawing.sure ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,B) || play->drawing.sure ||
        play->p.gold != before || built(&play->p,WORK_PAINT)) return false;
    for (int i=0; i<2; ++i) if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A)) return false;
    if (!built(&play->p,WORK_PAINT) || play->p.gold != before-cost) return false;
    puts("PASS cottage plans, decline then buy paint at the quoted price");
    return true;
}
static bool paintHouse(Game *play) {
    int gold = play->p.gold;
    for (int i=0; i<cottageRows(&play->p); ++i) {
        if (!renderTurn(play)) return false;
        dfHostScroll(0,1);
        Cmd swipe = {0};
        dfNavApply(play,&swipe);
        step(play,swipe);
    }
    if (play->drawing.row != COTTAGE_WORKS+1) return false;
    for (int i=0; i<2; ++i) {
        unsigned paint = play->p.cottage;
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_COTTAGE,COTTAGE_WORKS+i,LEFT) ||
            paint == play->p.cottage || !renderTurn(play) ||
            !puzzleTap(play,TOUCH_COTTAGE,COTTAGE_WORKS+i,RIGHT) ||
            play->p.cottage != paint || play->p.gold != gold) return false;
    }
    puts("PASS scroll to wall and roof paint and change both ways");
    return true;
}
// Work from earned licenses, full pockets and actual inn repairs. Keep
// both transfers off the pilot's branch and exercise the real command
// path, including taking a different line and backing out of the bill.
static bool salePhotos(const char *name) {
    if (!captureMarker(name)) return true;
    if (!writeFrame(directory,name,pixels,width,height)) return false;
    ++snapped;
    return true;
}
static bool tryBasket(Game *play,int run,int count,bool wagon) {
    int purse = play->p.gold, till = play->p.till;
    int id = runs[run].offer.item, shelf = inPantry(&play->p,id), packed = stock(&play->p,id);
    int amount = count*unitCost(&play->p,run)+DROP_FEE;
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,SHOT) ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_DELIVERY,run,0) ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_QUANTITY,count,0) ||
        play->hamper.count!=count || play->hamper.run!=run || play->hamper.confirm ||
        !renderTurn(play) || !salePhotos("basketChoices") ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || !play->hamper.confirm) return false;
    if (!renderTurn(play) || appleDisplay.count!=2 || !puzzleTap(play,TOUCH_ACTION,0,B) ||
        play->hamper.confirm || play->p.gold!=purse || play->p.till!=till ||
        inPantry(&play->p,id)!=shelf || play->hamper.count!=count) return false;
    if (wagon && (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X))) return false;
    if (play->hamper.wagon!=wagon || !renderTurn(play) ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || !play->hamper.confirm ||
        !renderTurn(play) || !salePhotos(wagon ? "wagonInvoice" : "purseInvoice") ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || play->hamper.count || play->hamper.confirm ||
        play->p.gold!=purse-(wagon ? 0 : amount) || play->p.till!=till-(wagon ? amount*DAY_TICKS : 0) ||
        inPantry(&play->p,id)!=shelf+count || stock(&play->p,id)!=packed ||
        !renderTurn(play) || !salePhotos(wagon ? "wagonDrop" : "purseDrop")) return false;
    printf("PASS delivery, %d %s, %d coins from %s, shelf %d -> %d\n",
           count,item(id)->name,amount,wagon ? "wagon" : "purse",shelf,shelf+count);
    return true;
}
static bool selectJob(Game *play) {
    int pin = play->pin, purse = play->p.gold;
    int job = play->money.repair;
    for (int i=0; i<REPAIRS; ++i) {
        if (mended(&play->p,i)) continue;
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_REPAIR,i,0) || play->money.repair!=i ||
            play->pin!=pin || play->p.gold!=purse) return false;
        job = i;
    }
    if (job<0 || !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) ||
        play->page!=PLAY || play->pin!=SITE_PIN-repairs[job].site || play->p.gold!=purse) return false;
    printf("PASS repair quotes, guided to %s with %d coins intact\n",repairs[job].name,purse);
    return true;
}
static bool separate(DFMenuItem a,DFMenuItem b) {
    return a.x+a.w<=b.x+.001 || b.x+b.w<=a.x+.001 || a.y+a.h<=b.y+.001 || b.y+b.h<=a.y+.001;
}
static bool inSafeArea(DFMenuItem r) {
    return r.name && *r.name && r.x+.001>=leftEdge && r.x+r.w<=rightEdge+.001 &&
           r.y+.001>=topEdge && r.y+r.h<=bottomEdge+.001;
}
static bool checkReadingPage(const Game *g) {
    DFMenuItem text;
    if (!dfHostReadout(DFReading,&text) || !inSafeArea(text) || !appleDisplay.count) return false;
    if (dfHostReadingTap(text.x+text.w*.5,text.y+text.h*.5)!=appleDisplay.tapReading) return false;
    if (g->page==TALK && (g->stories.mode==TABLE_INVITE || teaChoice(g) || tableChoice(g) ||
         (!g->stories.mode && (g->dialog==TRADER || g->dialog==INNKEEPER ||
                               (g->dialog==WICK && g->p.secondFire)))) &&
         appleDisplay.tapReading) return false;
    for (int k=0;k<appleDisplay.count;k++) {
        DFMenuItem item;
        if (!dfHostMenuItem(k,&item) || !inSafeArea(item) || !separate(text,item) ||
            item.w<43.99 || item.h<43.99 ||
            dfHostHit(item.x+.5*item.w,item.y+.5*item.h)!=k+1) return false;
        for (int j=0;j<k;j++) {
            DFMenuItem other;
            if (!dfHostMenuItem(j,&other) || !separate(item,other)) return false;
        }
    }
    return true;
}

// Input from a sampled pilot scene runs on its own copy of Game. A
// successful choice must change the real conversation and save fields.
static bool asked, stitched, stamped, painted;
static bool askSpeaker(Game *play) {
    int slot=appleDisplay.list.first+appleDisplay.list.rows-1;
    if (!puzzleTap(play,TOUCH_STORY,slot,A) || play->stories.mode!=ANSWERING ||
        !play->msg[0] || !renderTurn(play)) return false;
    if (!puzzleTap(play,TOUCH_ACTION,0,A) || play->stories.mode!=QUESTIONS ||
        !renderTurn(play) || !questionAt(play,slot).heard) return false;
    if (!puzzleTap(play,TOUCH_ACTION,0,B) || play->page!=PLAY) return false;
    puts("PASS question row, answer, heard mark and leave");
    return true;
}
static bool stitchStory(Game *play) {
    int i=play->stories.reader;
    int first=patchSide(&play->p,i);
    if (!puzzleTap(play,TOUCH_MEMORY,first,A) || play->stories.mode!=QUOTE ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,A) || play->stories.mode!=ASK ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_MEMORY,1-first,A) || play->stories.mode!=QUOTE ||
        !heardStory(&play->p,i,0) || !heardStory(&play->p,i,1) ||
        patchSide(&play->p,i)!=first || !renderTurn(play)) return false;
    if (!puzzleTap(play,TOUCH_ACTION,0,X) || patchSide(&play->p,i)==first || !play->save ||
        !renderTurn(play) || !strstr(appleDisplay.reading,"Stitched")) return false;
    puts("PASS both story cards, return and stitch the other side");
    return true;
}
static bool chooseStamp(Game *play,bool tea) {
    int pick=3-play->stories.stamp;
    if (!puzzleTap(play,TOUCH_STAMP,pick,0) || play->stories.stamp!=pick ||
        (tea ? play->p.teaSet : play->p.breakfast) || !renderTurn(play) || appleDisplay.tapReading ||
        !puzzleTap(play,TOUCH_ACTION,0,A) || !play->save ||
        (tea ? play->p.teaSet : play->p.breakfast)!=pick) return false;
    puts(tea ? "PASS cup choice, preview and paint" : "PASS table choice, preview and stamp");
    return true;
}
static bool worldLayout(const Game *g) {
    DFMenuItem card;
    if (!dfHostReadout(DFReading,&card) || !inSafeArea(card) || !appleDisplay.count) return false;
    bool reached[FAR_STOPS] = {0};
    int states[FAR_STOPS];
    farStates(&g->p,states);
    for (int k=0; k<appleDisplay.count; ++k) {
        TouchRegion r = appleDisplay.regions[k];
        DFMenuItem b;
        if (!dfHostMenuItem(k,&b) || !inSafeArea(b) || !separate(card,b) ||
            b.w<43.99 || b.h<43.99 || dfHostHit(b.x+b.w*.5,b.y+b.h*.5)!=k+1) return false;
        if (r.target==TOUCH_FAR) {
            if ((unsigned)r.value>=FAR_STOPS || reached[r.value]) return false;
            reached[r.value] = true;
        }
        for (int j=0; j<k; ++j) {
            if (r.target==TOUCH_FAR && appleDisplay.regions[j].target==TOUCH_FAR) continue;
            DFMenuItem other;
            if (!dfHostMenuItem(j,&other) || !separate(b,other)) return false;
        }
    }
    for (int i=0; i<FAR_STOPS; ++i)
        if (reached[i]!=(states[i]!=PLACE_HIDDEN)) return false;
    return true;
}

static bool rangBell, readWorld;
static bool travelByName(Game *play) {
    int home = play->p.area, at = play->far.at, pin = play->pin;
    int n = 0;
    for (int i=0; i<appleDisplay.count; ++i) n+=appleDisplay.regions[i].target==TOUCH_FAR;
    if (!salePhotos("waybells") || !puzzleTap(play,TOUCH_FAR_LIST,at,0) ||
        !renderTurn(play) || appleDisplay.nearby.count!=n || !dfHostLayout().scrollable) return false;
    DFMenuItem card;
    if (dfHostReadout(DFReading,&card)) return false;
    int start = appleDisplay.nearby.first, rows = touchNearbyRows();
    dfHostScroll(0,start==n-rows ? -1 : 1);
    Cmd scroll = {0};
    dfNavApply(play,&scroll);
    if (scroll.hit || appleDisplay.nearby.first==start || !renderTurn(play) ||
        !salePhotos("waybellIndex")) return false;
    int target = -1, row = -1;
    for (int j=0; j<n; ++j) {
        TouchRegion r = appleDisplay.nearby.points[j];
        if (j && strcmp(appleDisplay.nearby.points[j-1].name,r.name)>0) return false;
        if (j<appleDisplay.nearby.first || j>=appleDisplay.nearby.first+rows) continue;
        if (r.value!=at && r.value!=farStopOf(home) && bellReady(&play->p,r.value)) {
            target = r.value;
            row = j;
        }
    }
    if (target<0 || !puzzleTap(play,TOUCH_CHOICE,row,0) || appleDisplay.nearby.count ||
        play->p.area!=home || play->pin!=pin || play->far.at!=target || play->page!=FAR_MAP ||
        !renderTurn(play) || !worldLayout(play) || !salePhotos("chosenBell")) return false;
    if (!puzzleTap(play,TOUCH_ACTION,0,A) || play->page!=PLAY ||
        play->p.area!=farStops[target].area || play->far.ring || !play->far.peal) return false;
    printf("PASS %d world stops, scroll and inspect, ring from %s to %s\n",
           n,places[home].name,places[play->p.area].name);
    return true;
}
// Put down the bell and open the chart through Pause. Visit every
// sheet this character has earned, choose a real site and step to
// the next sheet by gesture. No destination should change on the way.
static bool readLocalMaps(Game *play) {
    int home=play->p.area, pin=play->pin, count=farFound(&play->p);
    if (!puzzleTap(play,TOUCH_ACTION,0,B) || play->page!=PLAY || !renderTurn(play)) return false;
    // Pause is a UIKit play control and uses the input queue directly.
    dfTouchTap(START);
    Cmd pause=dfInputBuild(play,1);
    if (pause.hit!=START) return false;
    step(play,pause);
    if (play->page!=PAUSE || !renderTurn(play) ||
        !puzzleTap(play,TOUCH_ACTION,0,L) || play->page!=FAR_MAP || play->far.ring) return false;
    for (int i=0; i<FAR_STOPS && !bellReady(&play->p,play->far.at); ++i)
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,R)) return false;
    int first=play->far.at, stops=0;
    bool seen[FAR_STOPS]={false};
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X) || play->page!=MAP) return false;
    for (int stepIndex=0; stepIndex<count; ++stepIndex) {
        int stop=play->far.at, area=farStops[stop].area;
        if (play->far.look!=area+1 || seen[stop] || play->row ||
            play->p.area!=home || play->pin!=pin || !renderTurn(play)) return false;
        seen[stop]=true;
        for (int j=0; j<appleDisplay.count; ++j) {
            DFMenuItem b;
            if (!dfHostMenuItem(j,&b) || !inSafeArea(b) || b.w<43.99 || b.h<43.99) return false;
            int hit=dfHostHit(b.x+b.w*.5,b.y+b.h*.5);
            if (!hit || appleDisplay.regions[j].target!=appleDisplay.regions[hit-1].target) return false;
        }
        if (stop==MAP_EMBER && !salePhotos("forgePlan")) return false;
        if (stop==MAP_MARCH && !salePhotos("marshChart")) return false;
        if (!puzzleTap(play,TOUCH_SITE_LIST,0,0) || !renderTurn(play)) return false;
        play->p.area=area;
        int expected=mapRows(play);
        play->p.area=home;
        if (appleDisplay.nearby.count!=expected || appleDisplay.nearby.first!=0) return false;
        for (int j=0; j<expected; ++j) {
            const TouchRegion *r=appleDisplay.nearby.points+j;
            if (r->target!=TOUCH_MARK || r->value!=j || !*r->name) return false;
        }
        stops+=expected-1;
        int row=(expected<touchNearbyRows() ? expected : touchNearbyRows())-1;
        if (!puzzleTap(play,TOUCH_CHOICE,row,0) || play->row!=row || play->page!=MAP ||
            play->p.area!=home || play->pin!=pin || !renderTurn(play)) return false;
        if (stop==MAP_EMBER && !salePhotos("forgeStop")) return false;
        dfHostScroll(1,1);
        Cmd next={0};
        dfNavApply(play,&next);
        if (next.hit!=R) return false;
        step(play,next);
    }
    if (play->far.at!=first || !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,B) ||
        play->page!=FAR_MAP || play->p.area!=home || play->pin!=pin || play->far.look) return false;
    printf("PASS %d chart sheets, %d local entries, named stops and horizontal swipes, unchanged pin and area\n",count,stops);
    return true;
}
static bool checkedRepairs, checkedTransfer;
static bool activityControls(const char *name) {
    for (int i=0;i<appleDisplay.count;++i) {
        DFMenuItem b={0};
        if (!dfHostMenuItem(i,&b) || !inSafeArea(b) || b.w<43.99 || b.h<43.99 ||
            dfHostHit(b.x+b.w*.5,b.y+b.h*.5)!=i+1) {
            fprintf(stderr,"Invalid touch control %d on %s, %s at %.1f %.1f, %.1f x %.1f pt\n",
                    i,name,b.name ?: "(unnamed)",b.x,b.y,b.w,b.h);
            return false;
        }
        for (int j=0;j<i;++j) {
            DFMenuItem other;
            if (!dfHostMenuItem(j,&other)) return false;
            if (!separate(other,b)) {
                fprintf(stderr,"Overlapping controls %s and %s on %s\n",other.name,b.name,name);
                return false;
            }
        }
    }
    return appleDisplay.count>0;
}

static bool teachCompanion(Game *play,int pet) {
    Together *s=&play->together;
    int taps=0;
    for (int j=0;j<TRICKS_EACH;++j) {
        int pick=(s->row+1)%TRICKS_EACH;
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,R) || s->row!=pick ||
            s->at || s->tried) return false;
        int key=pet*TRICKS_EACH+pick;
        int attempts=knowsTrick(&play->p,key) ? 1 : 2;
        for (int attempt=0;attempt<attempts;++attempt) {
            for (int i=0;i<HAND_SIGNS;++i) {
                int signal=petTricks[key].signal[i];
                if (!renderTurn(play) || !checkReadingPage(play) ||
                    !puzzleTap(play,TOUCH_ACTION,i+1,signal) || s->at!=(i+1)%HAND_SIGNS) return false;
                ++taps;
            }
            if (!s->showing || !renderTurn(play) || !*appleDisplay.reading ||
                knowsTrick(&play->p,key)!=(attempt==attempts-1)) return false;
        }
    }
    if (!puzzleTap(play,TOUCH_ACTION,0,B) || play->page!=PLAY) return false;
    printf("PASS pet %d, three tricks, %d sign taps, exit\n",pet,taps);
    return true;
}

static bool solveLights(Game *play) {
    static const int keys[]={LEFT,RIGHT,DOWN,UP,L,R};
    LightPanel *s=&play->light;
    int taps=0;
    for (int b=0;b<GLIMMER_BOARDS;++b) {
        const GlimmerBoard *board=glimmerBoards+b;
        if (play->page!=WATER_LIGHT || s->round!=b || s->help || !renderTurn(play) ||
            !activityControls("light controls") || !puzzleTap(play,TOUCH_ACTION,0,Y) || !s->help)
            return false;
        bool reset=false;
        while (!s->wait) {
            int move=-1;
            if (++taps>72 || glimmerHint(board,s->state,&move)<=0 ||
                (unsigned)move>=GLIMMER_MOVES || !renderTurn(play) ||
                !activityControls("reflected light")) return false;
            int expect=glimmerMove(board,s->state,move);
            if (!puzzleTap(play,TOUCH_ACTION,0,keys[move]) || s->state!=expect) return false;
            if (!reset) {
                if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X) ||
                    s->state!=board->start || s->moves) return false;
                reset=true;
            }
        }
        if (!glimmerRead(s->state) || !renderTurn(play) || appleDisplay.count) return false;
        for (int t=0;t<90 && s->wait;++t) step(play,(Cmd){0});
    }
    if (play->page!=TALK || !(play->p.choir&READ_WATERLIGHT) || !play->save) return false;
    printf("PASS reflected light, all %d boards, hints, resets and %d moves, inscription read\n",
           GLIMMER_BOARDS,taps);
    return true;
}

static bool keyboard(DFMenuItem *keys) {
    int k=0;
    for (int i=0;i<appleDisplay.count;++i)
        if (appleDisplay.regions[i].target==TOUCH_PRESS &&
            (k>=NOTE_KEYS || !dfHostMenuItem(i,&keys[k++]))) return false;
    return k==NOTE_KEYS && activityControls("instrument keys");
}

static int playKey(int prior,const DFMenuItem *keys,int key) {
    DFMenuItem b=keys[key];
    return dfHostKey(prior,b.x+b.w*.5,b.y+b.h*.5);
}

static bool expectKey(Game *play,int k) {
    Cmd c=dfInputBuild(play,1);
    dfNavApply(play,&c);
    if (!c.hit || c.held!=c.hit) return false;
    step(play,c);
    return play->band.note==k && play->band.ring;
}

static bool learnSong(Game *play,int tune) {
    // Use the actual lesson cursor and game score, including its tolerance
    // for an extra note. Never edit the player's song or instrument flags.
    const BandTune *t=bandTunes+tune;
    DFMenuItem keys[NOTE_KEYS];
    if (!renderTurn(play) || !keyboard(keys)) return false;
    int next=play->band.at, other=(t->note[next]+1)%NOTE_KEYS;
    if (!playKey(0,keys,other) || !expectKey(play,other) || play->band.at!=next) return false;
    for (int i=next;i<t->length;++i)
        if (!playKey(0,keys,t->note[i]) || !expectKey(play,t->note[i])) return false;
    if (play->page!=TALK || !tuneKnown(&play->p,tune) || !play->save) return false;
    printf("PASS instrument lesson %d, extra key and %d lesson taps\n",tune,t->length-next);
    return true;
}

static bool tryBandstand(Game *play) {
    DFMenuItem keys[NOTE_KEYS];
    if (!renderTurn(play) || !keyboard(keys)) return false;
    int initial=instrumentNow(&play->p);
    if (!puzzleTap(play,TOUCH_ACTION,0,R) || instrumentNow(&play->p)==initial ||
        !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,L) || instrumentNow(&play->p)!=initial)
        return false;
    // A single change of touch location can span every intermediate key.
    int prior=playKey(0,keys,0);
    if (!prior || !(prior=playKey(prior,keys,NOTE_KEYS-1)) || !playKey(prior,keys,0)) return false;
    for (int i=0;i<NOTE_KEYS;++i) if (!expectKey(play,i)) return false;
    for (int i=NOTE_KEYS-2;i>=0;--i) if (!expectKey(play,i)) return false;
    if (dfInputBuild(play,1).hit || !playKey(0,keys,1) || !playKey(0,keys,1) ||
        !expectKey(play,1) || !expectKey(play,1)) return false;
    prior=playKey(0,keys,1);
    if (!prior || !playKey(prior,keys,5)) return false;
    dfTouchCancel();
    if (dfInputBuild(play,1).hit) return false;
    for (int tune=0;tune<TUNE_KINDS;++tune) {
        if (tune) {
            dfNavScroll(0,1);
            Cmd move={0};
            dfNavApply(play,&move);
            if (move.hit || appleDisplay.tuneAt!=tune) return false;
        }
        if (!renderTurn(play) || !keyboard(keys) || !puzzleTap(play,TOUCH_TUNE,tune+1,0) ||
            appleDisplay.studying!=tune+1 || !renderTurn(play) || !keyboard(keys)) return false;
        const BandTune *t=bandTunes+tune;
        for (int i=0;i<t->length;++i)
            if (!playKey(0,keys,t->note[i]) || !expectKey(play,t->note[i])) return false;
        if (!play->band.dance || play->band.tune!=tune+1 || !renderTurn(play) ||
            !puzzleTap(play,TOUCH_TUNE,0,0) || appleDisplay.studying) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,START) || play->page!=PLAY) return false;
    dfNavCancel();
    appleDisplay.tuneAt=0;
    printf("PASS all %d tune cards, two sweeps, repeat, cancel, change instruments, dance and leave\n",TUNE_KINDS);
    return true;
}

static bool checkedMail, checkedThunder;
static bool skyTap(Game *play,int key) {
    return renderTurn(play) && activityControls("sky") && puzzleTap(play,TOUCH_ACTION,0,key);
}
static bool countStorm(Game *play) {
    PeakTrip *k=&play->winds.peak;
    for (int i=1;i<=COUNT_MOST;++i)
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_BEATS,i,0) || k->say!=i || k->right) return false;
    int number=countFor(k->go);
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_BEATS,number,0) ||
        !skyTap(play,A) || !k->right) return false;
    puts("PASS thunder, choose all six numbers before committing an answer");
    return true;
}

// Try the actual plate linkages. Each hood has three positions. A tap
// on the indicated lamp selects it. Tapping the lit selection turns it.
static bool turnNightLamps(Game *play) {
    const NightRun *n=&play->winds.night;
    const MailLeg *leg=&mailLegs[n->stop];
    int turns=0;
    for (;turns<27;++turns) {
        int state[]={n->hood[0],n->hood[1],n->hood[2]};
        int taps=turns;
        for (int i=0;i<MAIL_LAMPS;++i,taps/=3)
            for (int j=0;j<MAIL_LAMPS;++j)
                if (leg->link[i] & 1<<j) state[j]=(state[j]+taps%3)%3;
        if (!memcmp(state,leg->hood,sizeof state)) break;
    }
    if (turns>=27) return false;
    for (int i=0;i<MAIL_LAMPS && n->stage==NIGHT_RELAY;++i,turns/=3) {
        if (i!=n->lamp && (!skyTap(play,RIGHT) || n->lamp!=i)) return false;
        for (int t=turns%3;t>0 && n->stage==NIGHT_RELAY;--t)
            if (!skyTap(play,A)) return false;
    }
    if (n->stage!=NIGHT_SIGNAL) return false;
    for (int i=0;i<MAIL_LAMPS;++i)
        if (n->seen!=i || !skyTap(play,(int[]){B,A,Y}[nightSignal(n,i)])) return false;
    return n->stage==NIGHT_PERCH;
}

static bool checkEscort(Game *play) {
    const NightRun *n=&play->winds.night;
    if (!renderTurn(play) || n->stage!=NIGHT_FIGHT) return false;
    unsigned climb=0,dive=0;
    for (int i=0;i<appleDisplay.count;++i) {
        DFMenuItem b;
        if (!dfHostMenuItem(i,&b)) return false;
        unsigned held=dfHostPress(b.x+b.w*.5,b.y+b.h*.5);
        if (held==Y) climb=held;
        if (held==B) dive=held;
    }
    if (!climb || !dive) return false;
    for (int i=0;i<1600 && n->stage==NIGHT_FIGHT;++i) {
        int action=nightAttack(n), left=nightWarning(n)-n->age;
        bool block=action==LANTERN_DIVE || action==BRASS_FEINT;
        dfTouchSetMove(left>0 ? (action==HOOK_LEFT)-(action==HOOK_RIGHT) : 0,0);
        dfTouchSetHeld(left<=0 ? 0 : action==LOW_SWEEP ? dive : action==BRASS_FEINT ? climb : 0);
        if (block && left==17) {
            if (!skyTap(play,A) || !n->guard) return false;
        } else if (left==-(HAWK_LIFT+11)) {
            if (!skyTap(play,X) || !n->fire) return false;
        } else {
            Cmd c=dfInputBuild(play,1);
            if (c.hit&(LEFT|RIGHT|UP|DOWN)) return false;
            step(play,c);
        }
    }
    dfTouchCancel();
    return n->stage==NIGHT_LETTER && n->flame==3;
}

static bool nightRelay(Game *play) {
    const WindTrip *w=&play->winds;
    const NightRun *n=&w->night;
    int first=w->pick;
    if (!skyTap(play,R) || w->pick==first || w->pick==mailLegs[0].dragon ||
        !skyTap(play,L) || w->pick!=first || !skyTap(play,SELECT) || !n->help ||
        !skyTap(play,A) || n->help || !skyTap(play,RIGHT) || !n->relay ||
        !skyTap(play,LEFT) || n->relay || !skyTap(play,RIGHT) || !skyTap(play,Y) || !n->defend) return false;
    for (int i=0;i<MAIL_STOPS;++i) {
        if (n->stage!=NIGHT_PLAN || n->stop!=i || !skyTap(play,A) ||
            n->stage!=NIGHT_RELAY || !turnNightLamps(play)) {
            fprintf(stderr,"Failed relay %d, stage %d lamp %d seen %d\n",i,n->stage,n->lamp,n->seen);
            return false;
        }
        for (int j=0;j<=50 && n->stage==NIGHT_PERCH;++j) step(play,dfInputBuild(play,1));
        if (!checkEscort(play) || mailCount(&play->p)!=i+1 ||
            !skyTap(play,A) || !n->page || !skyTap(play,LEFT) || n->page ||
            !skyTap(play,A) || !skyTap(play,A)) {
            fprintf(stderr,"Failed escort %d, stage %d passes %d flame %d age %d\n",
                    i,n->stage,n->passed,n->flame,n->age);
            return false;
        }
    }
    dfNavCancel();
    if (play->page!=PLAY || !(play->p.night&MAIL_CLEAR)) return false;
    printf("PASS %d night relays and escorts, dragon selection, route switch, guard, strikes, all flames, reread and leave\n",MAIL_STOPS);
    return true;
}

static float travel3(V a,V b) {
    return hypotf(hypotf(a.x-b.x,a.y-b.y),a.z-b.z);
}
static bool checkFlap(Game *play) {
    // Tap the live control, then watch both spars and the boom for the
    // entire power stroke, through release and back into the glide.
    if (play->winds.flap || play->winds.peak.here || !renderTurn(play)) {
        fprintf(stderr,"No fresh flap available at %d\n",play->poseTime);
        return false;
    }
    V tips[2]={appleDisplay.flight.wing[0],appleDisplay.flight.wing[1]}, last=eye;
    float travel=0, slew=0, jump=0;
    for (int i=0;i<FLAP_TICKS+4;++i) {
        dfMotionBeforeStep(play);
        if (!i) {
            if (!puzzleTap(play,TOUCH_ACTION,0,A) || play->winds.flap!=FLAP_TICKS ||
                play->sound!=DOWNSTROKE) {
                fprintf(stderr,"Flap %d, sound %d expected %d, destination %d, near %d\n",
                    play->winds.flap,play->sound,DOWNSTROKE,play->winds.goal,play->winds.near);
                return false;
            }
        } else step(play,(Cmd){0});
        for (int k=1;k<=2;++k) {
            Game *sample=dfMotionSample(play,.5f*k);
            float phase=i ? fmaxf(0,FLAP_TICKS+1-i-.5f*k) : FLAP_TICKS;
            appleDisplay.flight.type=0;
            if (!dfMotionFlight(sample) || sample->winds.flap+appleDisplay.air.flap!=phase ||
                !renderTurn(sample) || appleDisplay.flight.type!=1) {
                fprintf(stderr,"Flap frame %d.%d, page %d, expected %.2f saw %.2f, mount %d\n",
                    i,k,sample->page,phase,sample->winds.flap+appleDisplay.air.flap,appleDisplay.flight.type);
                return false;
            }
            jump=fmaxf(jump,travel3(eye,last));
            last=eye;
            for (int j=0;j<2;++j) {
                V tip=appleDisplay.flight.wing[j];
                float step=travel3(tip,tips[j]);
                travel+=step;
                slew=fmaxf(slew,step);
                tips[j]=tip;
            }
        }
    }
    dfMotionReset();
    printf("Power stroke, tips travelled %.4f m, steps %.4f m tip, %.4f m camera\n",
           travel,slew,jump);
    return travel>3 && slew<.49f && jump<.32f && !play->winds.flap;
}
// Start from an earned, rendered flight, then keep a second thumb on
// altitude through the boost, turn, reversal and loss of touch ownership.
static unsigned checkedFlights;
static bool flyByTouch(Game *p,int route) {
    const bool sea=route==DFRimeWings,guard=route==DFGuardWings;
    DFTouchLayout hud=dfHostLayout();
    if (!hud.analog || hud.screen==DFPlay ||
        hud.flight!=(guard ? DFGuardFlight : DFCruiseFlight)) return false;
    DFMenuItem rise={0},dive={0};
    bool boost=false;
    for (int i=0;i<appleDisplay.count;++i) {
        DFMenuItem b;
        if (!dfHostMenuItem(i,&b)) return false;
        int button=dfHostPress(b.x+b.w*.5,b.y+b.h*.5);
        if (button==Y) rise=b;
        if (button==B) dive=b;
        if (button==SPRINT) boost=true;
    }
    if (!rise.w || !dive.w || boost==guard || rise.y+rise.h>dive.y+.001) return false;
    double x=rise.x+.5*rise.w,high=rise.y+.5*rise.h,low=dive.y+.5*dive.h;
    double seam=.5*(rise.y+rise.h+dive.y);
    if (dfHostAltitude(Y,x,seam+2)!=Y || dfHostAltitude(B,x,seam-2)!=B ||
        dfHostAltitude(Y,x,dive.y+dive.h+3) || dfHostAltitude(B,x,rise.y-3) ||
        dfHostAltitude(Y,rise.x-8,high) || dfHostAltitude(B,x,NAN) ||
        dfHostAltitude(SPRINT,x,low)) return false;
    dfNavCancel();
    dfTouchCancel();
    dfInputContextChanged();
    dfInputBuild(p,1);
    int button=Y;
    bool fast=false;
    float up=0;
    for (int t=0;t<42;++t) {
        bool rising=t<17;
        button=dfHostAltitude(button,x,rising ? high : low);
        fast=!guard && dfControlBoost(18,t<24 ? 70 : 23,44,fast);
        unsigned held=button|(fast ? SPRINT : 0);
        dfTouchSetMove(.26f,t<24 ? .94f : -.72f);
        dfTouchSetContacts(held,false);
        Cmd c=dfInputBuild(p,1);
        if (c.held!=(unsigned)((rising ? Y : B) | (!guard && t<24 ? SPRINT : 0)) ||
            (c.hit&~c.held) || c.x<=0 || (t<24 ? c.z<.7f : c.z>-.4f)) return false;
        step(p,c);
        if (t==16) up=sea ? p->flight.climb : p->winds.climb;
    }
    dfTouchCancel();
    Cmd clear=dfInputBuild(p,1);
    float down=sea ? p->flight.climb : p->winds.climb;
    if (clear.held || clear.hit || clear.x || clear.z || !(up>0 && down<0)) return false;
    printf("PASS %s, altitude slide %.2f to %.2f m/s, bank, %s and clean release\n",
           (const char *[]){"","Weather Round","Kite Sea","night mail","guard duty"}[route],
           up,down,guard ? "no boost" : "boost to brake");
    return true;
}
static bool checkedSteering;
static bool steerRace(Game *play) {
    dfNavCancel();
    dfTouchCancel();
    dfInputContextChanged();
    dfInputBuild(play,1);
    int route=play->winds.goal, race=play->winds.racing;
    dfTouchSetMove(1,0);
    Cmd c=dfInputBuild(play,1);
    step(play,c);
    dfTouchSetMove(0,0);
    if (c.x<=.8f || c.hit || play->winds.goal!=route || play->winds.racing!=race) {
        fprintf(stderr,"Steering %.2f fired 0x%x, goal %d->%d race %d->%d\n",
                c.x,c.hit,route,play->winds.goal,race,play->winds.racing);
        return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,RIGHT) ||
        play->winds.racing || play->winds.goal==route || !play->winds.steer) return false;
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,LEFT) || play->winds.goal!=route) return false;
    dfTouchCancel();
    dfNavCancel();
    if (!checkFlap(play)) return false;
    puts("PASS full steering during a race, then deliberate next and previous destination taps and a power stroke");
    return true;
}

static bool checkedSlide[SIGHT_COUNT];
static bool printByTouch(Game *play) {
    dfNavCancel();
    const int which=play->scope.image;
    const Slide *slide=slides+which;
    const Scope *s=&play->scope;
    unsigned evidence=play->p.printer;
    if (!renderTurn(play) || !activityControls("night glass")) return false;
    if (!s->help && (!puzzleTap(play,TOUCH_ACTION,0,A) || play->page!=STAR_SCOPE ||
                     play->p.printer!=evidence || !s->mistakes)) return false;
    if (!s->help && (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,Y) || !s->help))
        return false;
    for (int turns=0;s->turn!=slide->turn;turns++) {
        if (turns>=3 || !renderTurn(play) || !activityControls("glass hint") ||
            !puzzleTap(play,TOUCH_ACTION,0,X)) return false;
    }
    // Freeze the same starting coordinates as UIKit. Send one diagonal
    // swipe, finishing one column short. Complete it with one arrow tap.
    DFTouchLayout start=dfHostLayout();
    int sign=slide->x>0 ? 1 : -1, goal=slide->x-sign;
    if (start.plateStep<=0 || start.plateX!=s->x || start.plateY!=s->y) return false;
    dfHostSlide(start.plateX,start.plateY,start.plateStep,(goal-s->x)*start.plateStep,
                (slide->y-s->y)*start.plateStep);
    for (int j=0;j<PLATE_TRAVEL*2+1;++j) {
        Cmd c={0};
        dfNavApply(play,&c);
        if (c.hit & ~(LEFT|RIGHT|UP|DOWN)) return false;
        step(play,c);
    }
    if (s->x!=goal || s->y!=slide->y || !renderTurn(play) || !activityControls("slide") ||
        !puzzleTap(play,TOUCH_ACTION,0,sign>0 ? RIGHT : LEFT) || !alignedSlide(s) ||
        !renderTurn(play) || !activityControls("print") || !puzzleTap(play,TOUCH_ACTION,0,A) ||
        play->page!=TALK || play->dialog!=WATER_SIGHT+which || !(play->p.printer&(TIDE_PRINT<<which)))
        return false;
    printf("PASS night glass %d, retry, turn, diagonal drag, final nudge and print\n",which);
    dfNavCancel();
    return true;
}

static bool innTouch[4], freightTouch[LOAD_TOOLS+1];
static bool confirmByTouch(const Game *g,Game *play,bool inn,int review) {
    *play=*g;
    int gold=g->p.gold;
    dfNavCancel();
    if (!puzzleTap(play,TOUCH_ACTION,0,B) || play->p.gold!=gold ||
        play->p.inn!=g->p.inn || play->p.partnership!=g->p.partnership) return false;
    *play=*g;
    if (inn && review==INN_MEND) {
        if (!renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X) ||
            play->lodge.barter==g->lodge.barter || play->p.gold!=gold ||
            !renderTurn(play) || !puzzleTap(play,TOUCH_ACTION,0,X) ||
            play->lodge.barter!=g->lodge.barter) return false;
    }
    if (!renderTurn(play) || !puzzleTap(play,TOUCH_ORDER,1,A) || !valid(&play->p)) return false;
    if (inn) {
        int id=g->lodge.repair;
        if (review==INN_BUY && (!(play->p.inn&OWN_INN) || play->p.gold!=gold-INN_PRICE)) return false;
        if (review==INN_MEND && (!(play->p.inn&(MENDED<<id)) ||
            play->p.gold!=gold-(g->lodge.barter ? 0 : repairs[id].coins))) return false;
        if (review==INN_HIRE && !(play->p.inn&(id ? HIRED_FIG : HIRED_BRAM))) return false;
    } else {
        int row=g->row;
        if (review==BACK_RUN && (play->p.partnership!=g->p.partnership+1 ||
            play->p.gold!=gold-runs[g->p.partnership].cost)) return false;
        if (review==BUY_GOODS && (play->p.gold!=gold-unitCost(&g->p,row) ||
            stock(&play->p,runs[row].offer.item)<=stock(&g->p,runs[row].offer.item))) return false;
        if (review>=LOAD_MEAL && delivered(&play->p,row)!=(review==LOAD_MEAL ? 1 : 2)) return false;
    }
    printf("PASS touch cancel and confirm, %s review %d, gold %d to %d\n",
           inn ? "inn" : "caravan",review,gold,play->p.gold);
    dfNavCancel();
    return true;
}

static bool checkedTable, checkedSwatches;
static bool panelTap(Game *g,enum TouchTarget kind,int value,int key) {
    return renderTurn(g) && activityControls("panel") && puzzleTap(g,kind,value,key);
}

static bool playAtTable(Game *g) {
    dfNavCancel();
    TableTop *t=&g->table;
    int swaps=0;
    for (int mode=0;mode<MENU_LINES;++mode) {
        if (t->at!=TABLE_MENU || !panelTap(g,TOUCH_ROW,mode,0) || g->row!=mode ||
            !panelTap(g,TOUCH_ACTION,0,A)) return false;
        if (mode==MENU_JIGSAW) {
            int picture=0;
            while (picture<JIGSAWS && !jigsawKnown(&g->p,picture)) ++picture;
            if (t->at!=TABLE_PICTURES || !panelTap(g,TOUCH_ROW,picture,0) ||
                !panelTap(g,TOUCH_ACTION,0,A) || t->at!=TABLE_JIGSAW) return false;
            for (int i=0;i<JIGSAW_PIECES;++i) if (t->order[i]!=i) {
                int target=t->order[i];
                if (!panelTap(g,TOUCH_PIECE,i,A) || t->held!=i ||
                    !panelTap(g,TOUCH_PIECE,target,A) || t->order[target]!=target ||
                    ++swaps>JIGSAW_PIECES) return false;
                --i;
            }
            if (!t->finished || !panelTap(g,TOUCH_ACTION,0,B) || t->at!=TABLE_PICTURES) return false;
        } else if (mode==MENU_APPLES) {
            if (t->at!=TABLE_PLAYERS || !panelTap(g,TOUCH_ROW,PIP_PLAYS,0) ||
                !panelTap(g,TOUCH_ACTION,0,A) || t->at!=TABLE_APPLES || t->rival!=PIP_PLAYS) return false;
            int turns=0;
            for (int tick=0;tick<4000 && !t->finished;++tick) {
                if (t->turn==THEIRS || t->fall) { step(g,(Cmd){0}); continue; }
                int col=turns++%APPLES_WIDE;
                for (int j=0;j<APPLES_WIDE && t->crate[col+APPLES_WIDE*(APPLES_HIGH-1)];++j)
                    col=(col+1)%APPLES_WIDE;
                if (!panelTap(g,TOUCH_COLUMN,col,A) || t->landed%APPLES_WIDE!=col || !t->fall)
                    return false;
            }
            if (!t->finished || !t->over || !panelTap(g,TOUCH_ACTION,0,B) ||
                t->at!=TABLE_PLAYERS) return false;
        } else {
            if (t->at!=TABLE_PAIRS || t->cards!=(mode==MENU_PAIRS ? FEW_CARDS : MANY_CARDS))
                return false;
            for (int i=0;i<t->cards;++i) if (!t->faceUp[i]) {
                int pair=i+1;
                while (pair<t->cards && t->card[pair]!=t->card[i]) ++pair;
                if (pair==t->cards || !panelTap(g,TOUCH_PIECE,i,A) || t->first!=i ||
                    !panelTap(g,TOUCH_PIECE,pair,A) || !t->faceUp[i] || !t->faceUp[pair])
                    return false;
            }
            if (!t->finished || t->found!=t->cards) return false;
        }
        if (!panelTap(g,TOUCH_ACTION,0,B) || t->at!=TABLE_MENU || !valid(&g->p)) return false;
    }
    printf("PASS round table, %d swaps, 12 and 20 cards, %d apple drops\n",swaps,t->line);
    return panelTap(g,TOUCH_ACTION,0,B) && g->page==PLAY;
}

static bool colorRoom(Game *g) {
    dfNavCancel();
    for (int k=0;k<SNUG_CHOICES;++k) {
        if (!panelTap(g,TOUCH_ROW,k,0) || g->row!=k) return false;
        int old=snugColor(&g->p,k);
        int offsets[]={3,1,5,2,4,0};
        for (int j=0;j<SNUG_COLORS;++j) {
            int c=(old+offsets[j])%SNUG_COLORS;
            // Changing a color is still a sequence of legal adjustments.
            if (!renderTurn(g) || !activityControls("color book")) return false;
            dfNavCancel();
            bool found=false;
            for (int i=0;i<appleDisplay.count;++i) {
                TouchRegion *r=&appleDisplay.regions[i];
                if (r->target!=TOUCH_SWATCH || r->value!=k*SNUG_COLORS+c) continue;
                DFMenuItem item;
                found=dfHostMenuItem(i,&item) && dfHostTap(item.x+.5*item.w,item.y+.5*item.h);
                break;
            }
            if (!found) return false;
            for (int i=0;i<3;++i) {
                Cmd cmd={0};
                dfNavApply(g,&cmd);
                if (cmd.hit&~(LEFT|RIGHT)) return false;
                step(g,cmd);
            }
            if (snugColor(&g->p,k)!=c || !valid(&g->p)) return false;
        }
    }
    puts("PASS room colors, six swatches per furnishing and five original colors restored");
    return panelTap(g,TOUCH_ACTION,0,B) && g->page==PLAY;
}

static bool innTabs, caravanTabs;
static bool readInnLedger(Game *play) {
    const unsigned inn=play->p.inn;
    const int gold=play->p.gold;
    dfNavCancel();
    for (int i=0;i<3;++i) {
        if (!panelTap(play,TOUCH_ROW,i,RIGHT) || play->row!=i ||
            (i<2 && play->p.inn==inn) || !panelTap(play,TOUCH_ROW,i,LEFT) ||
            play->p.inn!=inn) return false;
    }
    if (!panelTap(play,TOUCH_ACTION,0,L) || play->lodge.tab!=INN_WORK || play->row) return false;
    // A long swipe stops at the end instead of wrapping to the top.
    dfNavScroll(0,10);
    for (int i=0;i<10;++i) {
        Cmd cmd={0};
        dfNavApply(play,&cmd);
        step(play,cmd);
    }
    if (play->row!=REPAIRS+1 || !panelTap(play,TOUCH_ROW,REPAIRS,0) || play->row!=REPAIRS ||
        !panelTap(play,TOUCH_ACTION,0,L) || play->lodge.tab!=INN_ACCOUNT || play->row ||
        !panelTap(play,TOUCH_ROW,LARDER_GOODS,0) || play->row!=LARDER_GOODS ||
        !panelTap(play,TOUCH_ROW,0,0) || play->row || !panelTap(play,TOUCH_ACTION,0,L) ||
        play->lodge.tab!=INN_LOOKS || !panelTap(play,TOUCH_ACTION,0,R) ||
        play->lodge.tab!=INN_ACCOUNT || !panelTap(play,TOUCH_ACTION,0,B) || play->page!=PLAY ||
        play->p.gold!=gold || play->p.inn!=inn || !valid(&play->p)) return false;
    printf("PASS inn tabs, three reversible decorations, bounded hiring scroll, larder and till\n");
    return true;
}
static bool readCaravanLedger(Game *play) {
    static Game order;
    dfNavCancel();
    if (!panelTap(play,TOUCH_ACTION,0,L) || play->deskBook.tab!=COACHES ||
        !panelTap(play,TOUCH_ROW,RUNS-1,0) || play->row!=RUNS-1 ||
        !panelTap(play,TOUCH_ROW,0,0) || play->row ||
        !panelTap(play,TOUCH_ACTION,0,R) || play->deskBook.tab!=ACCOUNTS ||
        !panelTap(play,TOUCH_ACTION,0,R) || play->deskBook.tab!=STOCKROOM ||
        !panelTap(play,TOUCH_ROW,0,0) || play->row || !panelTap(play,TOUCH_ACTION,0,A) ||
        play->deskBook.review!=BUY_GOODS || !renderTurn(play) || !activityControls("price") ||
        !confirmByTouch(play,&order,false,BUY_GOODS)) return false;
    printf("PASS caravan tabs, select the last route, buy one good at the quoted price\n");
    return true;
}
static bool compared[CASE_KINDS], choseTheory[CASE_KINDS], clockHands, liftMaud, allBirthdays;
static unsigned casePages(const Game *g) {
    const unsigned pages[]={g->p.riverCase,g->p.minuteCase,g->p.thirdCup,
        g->p.passage,g->p.quay,g->p.debt};
    _Static_assert(COUNT(pages)==CASE_KINDS,"Each file owns its evidence");
    return pages[g->file.kind];
}
static bool selectEvidence(Game *play,int row) {
    int delta=row-play->file.row;
    if (!renderTurn(play)) return false;
    if (row<appleDisplay.list.first || row>=appleDisplay.list.first+appleDisplay.list.rows) {
        dfNavScroll(0,delta);
        for (int i=0;i<abs(delta);++i) {
            Cmd swipe={0};
            dfNavApply(play,&swipe);
            step(play,swipe);
        }
    }
    return panelTap(play,TOUCH_EVIDENCE,row,0) && play->file.row==row;
}
static bool compareEvidence(const Game *g,Game *play) {
    static int (*const match[])(int,int)={riverMatch,minuteMatch,cupMatch,bearingMatch,quayMatch,debtMatch};
    int k=g->file.kind;
    unsigned bits=casePages(g);
    for (int i=0;i<RIVER_NOTES;++i) if (bits&(CASE_NOTE<<i))
        for (int j=i+1;j<RIVER_NOTES;++j) if (bits&(CASE_NOTE<<j)) {
            int proof=match[k](i,j);
            if (!proof || (bits&proof)) continue;
            *play=*g;
            dfNavCancel();
            if (!selectEvidence(play,RIVER_NOTES-1) || !selectEvidence(play,0) ||
                !selectEvidence(play,i) || !panelTap(play,TOUCH_ACTION,0,A) ||
                play->file.mode!=FILE_PAIR || play->file.first!=i ||
                !panelTap(play,TOUCH_ACTION,0,B) || play->file.row!=i ||
                play->file.mode!=FILE_NOTES || !panelTap(play,TOUCH_ACTION,0,A) ||
                !selectEvidence(play,j) || casePages(play)!=bits ||
                !panelTap(play,TOUCH_ACTION,0,A) || play->file.mode!=FILE_PROOF ||
                casePages(play)!=(bits|proof) || !valid(&play->p)) return false;
            printf("PASS casebook %d, scroll ends, pin, unpin, match %d with %d, proof %d\n",k,i,j,proof);
            compared[k]=true;
            return true;
        }
    return true;
}
static bool chooseTheory(Game *play) {
    FileView *f=&play->file;
    int k=f->kind;
    static const int answer[CASE_KINDS]={2,1,1,1,2,1};
    bool point=k==BEARING_FILE || k==SLIP_FILE || k==DEBT_FILE;
    int original=point ? f->row : f->point;
    unsigned prior=casePages(play);
    dfNavCancel();
    for (int i=0;i<3;++i) {
        int choice=(answer[k]+i+1)%3;
        if (!panelTap(play,TOUCH_EVIDENCE,choice,0) || prior!=casePages(play) ||
            (point ? f->point : f->row)!=choice || (point ? f->row : f->point)!=original)
            return false;
    }
    if (!panelTap(play,TOUCH_ACTION,0,A) || !valid(&play->p) ||
        (f->mode==FILE_NAME || f->mode==FILE_WHERE) || prior==casePages(play)) return false;
    printf("PASS casebook %d, changed answer twice, confirmed theory %d\n",k,answer[k]);
    return true;
}
static bool setClock(Game *play) {
    FileView *f=&play->file;
    dfNavCancel();
    if (!panelTap(play,TOUCH_ACTION,0,Y) || f->text!=2) return false;
    for (int i=1;i>=0;--i) {
        int *hand=i ? &f->step : &f->point;
        int before=*hand;
        if (!panelTap(play,TOUCH_EVIDENCE,i,RIGHT) || *hand!=(before+1)%12 || f->row!=i)
            return false;
        while (*hand!=11) {
            int was=*hand;
            if (!panelTap(play,TOUCH_EVIDENCE,i,LEFT) || *hand!=(was+11)%12) return false;
        }
    }
    if (!panelTap(play,TOUCH_ACTION,0,A) || !(play->p.minuteCase&(CASE_NOTE<<BRASS_STAR)) ||
        f->mode!=FILE_SHOW || !valid(&play->p)) return false;
    puts("PASS shadow clock, both hands, hint, winding key and brass star");
    return true;
}
static bool tryHoist(Game *play) {
    dfNavCancel();
    if (!panelTap(play,TOUCH_ACTION,0,LEFT) || !panelTap(play,TOUCH_ACTION,0,X) ||
        !panelTap(play,TOUCH_ACTION,0,Y) || play->file.text!=1) return false;
    int taps=0;
    while (play->file.mode==FILE_PANS) {
        int key=hoistHint(play->p.thirdCup);
        if (++taps>16 || !panelTap(play,TOUCH_ACTION,0,key)) return false;
    }
    if (!(play->p.thirdCup&MAUD_SAFE) || !valid(&play->p)) return false;
    printf("PASS hoist, reset, hint, both ropes, safety pin and floor in %d moves\n",taps);
    return true;
}
static bool celebrate(Game *play) {
    dfNavCancel();
    for (int i=0;i<CELEBRANTS;++i) {
        FileView *f=&play->file;
        if (!panelTap(play,TOUCH_EVIDENCE,i,0) || !panelTap(play,TOUCH_ACTION,0,A) ||
            f->mode!=FILE_DAY || f->point!=i ||
            !panelTap(play,TOUCH_EVIDENCE,birthdayAnswer(i),0) || !panelTap(play,TOUCH_ACTION,0,A) ||
            f->mode!=FILE_HELP || !panelTap(play,TOUCH_ACTION,0,Y) || !f->text ||
            !panelTap(play,TOUCH_ACTION,0,X)) return false;
        for (int j=0;f->mode==FILE_HELP;++j)
            if (j>15 || !panelTap(play,TOUCH_ACTION,0,birthdayHint(play))) return false;
        if (f->mode!=FILE_GIFT || !(play->p.thirdCup&(BESS_DAY<<i)) ||
            !valid(&play->p) || !panelTap(play,TOUCH_ACTION,0,A) || f->mode!=FILE_TABLE) return false;
    }
    puts("PASS all three birthdays, pencil marks, wind, both boat weights and gifts");
    return true;
}
static bool fishRead, redecorated, leafRides, giftPreview, guideRead;
static bool scrollSteps(Game *p,int rows) {
    if (!renderTurn(p) || !activityControls("scroll") || !dfHostLayout().scrollable) return false;
    while (rows) {
        int count=rows<0?-1:1;
        dfNavScroll(0,count);
        Cmd c={0};
        dfNavApply(p,&c);
        step(p,c);
        rows-=count;
    }
    return true;
}
static bool fishList(Game *p) {
    dfNavCancel();
    if (!scrollSteps(p,-p->row) || p->row) return false;
    for (int i=0;i<FISH_KINDS;++i) {
        if (i && !scrollSteps(p,1)) return false;
        int j=i+1<FISH_KINDS?i+1:i-1;
        if (!panelTap(p,TOUCH_ROW,j,0) || p->row!=j ||
            !panelTap(p,TOUCH_ROW,i,0) || p->row!=i) return false;
    }
    if (!panelTap(p,TOUCH_ACTION,0,R) || p->row!=FISH_KINDS/2-1 ||
        !panelTap(p,TOUCH_ACTION,0,B) || p->page!=PLAY) return false;
    puts("PASS fish book, swiped and selected every entry and changed pages");
    return true;
}
static bool previewRoom(Game *p) {
    dfNavCancel();
    if (!panelTap(p,TOUCH_ACTION,0,R) || !panelTap(p,TOUCH_ACTION,0,R)) return false;
    for (int pass=0;pass<2;++pass) {
        int first=p->room.spot;
        if (!panelTap(p,TOUCH_ACTION,0,RIGHT) || p->room.spot==first ||
            !panelTap(p,TOUCH_ACTION,0,LEFT) || p->room.spot!=first) return false;
        int piece=p->room.choice;
        if (!panelTap(p,TOUCH_ACTION,0,DOWN) || p->room.choice==piece ||
            !panelTap(p,TOUCH_ACTION,0,UP) || p->room.choice!=piece ||
            !panelTap(p,TOUCH_ACTION,0,R) || (p->room.spot>=BAY_FIRST)==(first>=BAY_FIRST)) return false;
    }
    puts("PASS previewed two spots and changed furniture both ways on shelves and in nooks");
    return true;
}
static bool tryLeaves(Game *p) {
    dfNavCancel();
    for (int i=0;i<ROOT_HOUSES;++i)
        if (!panelTap(p,TOUCH_BOUGH,i,0) || p->leaf.door!=i || p->leaf.state!=LOFT) return false;
    if (!panelTap(p,TOUCH_ACTION,0,A) || p->leaf.state!=CARVING ||
        !panelTap(p,TOUCH_ACTION,0,Y) || p->leaf.vertical<=0 ||
        !panelTap(p,TOUCH_ACTION,0,START) || p->leaf.state!=FOLDED ||
        !panelTap(p,TOUCH_ACTION,0,A) || p->leaf.state!=CARVING ||
        !panelTap(p,TOUCH_ACTION,0,START) || !panelTap(p,TOUCH_ACTION,0,B) || p->page!=PLAY)
        return false;
    puts("PASS four branches, ride, jump, pause, resume and return to the tree");
    return true;
}
static bool dawnPreview(Game *p) {
    dfNavCancel();
    int first=p->shelf.souvenir, slot=p->slot;
    for (int i=1;i<=SOUVENIRS;++i)
        if (!panelTap(p,TOUCH_ROW,0,RIGHT) || p->shelf.souvenir!=(first+i)%SOUVENIRS) return false;
    if (!panelTap(p,TOUCH_ROW,0,LEFT) || !panelTap(p,TOUCH_ROW,0,A) || p->shelf.souvenir!=first ||
        !panelTap(p,TOUCH_ROW,1,A) || p->shelf.mode!=SHELF_SURE ||
        !panelTap(p,TOUCH_HOLD,1,A) || p->shelf.mode!=SHELF_SURE || p->shelf.hold ||
        !panelTap(p,TOUCH_ROW,0,A) || p->shelf.mode!=SHELF_DAWN ||
        !panelTap(p,TOUCH_ROW,2,A) || p->shelf.mode!=SHELF_TRAVELS || p->slot!=slot) return false;
    puts("PASS Another dawn, all four gifts, selection alone cannot start, canceled both confirmations");
    return true;
}
static bool readGuide(Game *p) {
    dfNavCancel();
    int group=folio[p->row].group;
    if (!panelTap(p,TOUCH_ACTION,0,R) || folio[p->row].group==group ||
        !panelTap(p,TOUCH_ACTION,0,L) || folio[p->row].group!=group ||
        !panelTap(p,TOUCH_ROW,p->row,A) || p->folioView!=LEAF_PAGE ||
        !panelTap(p,TOUCH_ACTION,0,DOWN) || p->folioView!=LEAF_INDEX ||
        !panelTap(p,TOUCH_ACTION,0,Y) || p->folioView!=LEAF_SECTIONS ||
        !panelTap(p,TOUCH_ACTION,0,X) || p->folioView!=LEAF_SPY ||
        !scrollSteps(p,OUTINGS-1) || p->spying!=OUTINGS-1 ||
        !panelTap(p,TOUCH_SPY,OUTINGS-2,0) || p->spying!=OUTINGS-2 ||
        !panelTap(p,TOUCH_ACTION,0,B) || p->folioView!=LEAF_SECTIONS) return false;
    puts("PASS field guide, both page turns, read, return to index, sections, I spy, last outing and back");
    return true;
}
static bool flowed[2], sortedPost, sizedCinder, skated;
static bool runCistern(const Game *start,Game *p) {
    int side=start->sluice.bank, flag=side ? EAST_FLOW : WEST_FLOW;
    int *code=side ? &p->p.eastPipe : &p->p.westPipe;
    *p=*start;
    dfNavCancel();
    int tile=advice(side,*code), first=turnPipe(*code,tile);
    if (!panelTap(p,TOUCH_PIPE,tile,A) || *code!=first || p->sluice.cursor!=tile ||
        !panelTap(p,TOUCH_ACTION,0,B) || *code!=first || p->page!=PLAY || !p->save ||
        !valid(&p->p)) return false;
    *p=*start;
    dfNavCancel();
    if (!panelTap(p,TOUCH_ACTION,0,Y) || !p->sluice.clue) return false;
    int turns=0;
    while (p->page==SLUICE) {
        tile=p->sluice.cursor;
        int next=turnPipe(*code,tile);
        if (++turns>3*PIPE_COUNT || !panelTap(p,TOUCH_PIPE,tile,A) || *code!=next) return false;
    }
    if (p->page!=PLAY || !(p->p.mill&flag) || !p->save || !valid(&p->p) ||
        !sendWater(side,*code).opens || p->p.xp!=start->p.xp+15) return false;
    printf("PASS %s cistern, keep, hint, %d turns, flowing and rewarded\n",side?"east":"west",turns);
    return true;
}
static bool runLetters(Game *p) {
    dfNavCancel();
    int wrong=holeOrder[1] ? 1 : 2;
    if (!panelTap(p,TOUCH_HOLE,wrong,0) || p->post.hole!=wrong ||
        !panelTap(p,TOUCH_ACTION,0,A) || !p->post.back || p->post.sorted) return false;
    for (int i=0;i<OLD_LETTERS;++i) {
        int slot=0;
        while (slot<OLD_LETTERS && holeOrder[slot]!=i) ++slot;
        if (!panelTap(p,TOUCH_HOLE,slot,0) || p->post.hole!=slot || p->post.back ||
            p->post.letter!=i || !panelTap(p,TOUCH_ACTION,0,A) ||
            p->post.letter!=i+1 || !(p->post.sorted&(1u<<i))) return false;
    }
    if (p->page!=PLAY || !(p->p.post&SORTED_POST) || !valid(&p->p)) return false;
    printf("PASS returned misfiled letter, tapped and posted all six in order\n");
    return true;
}
static bool runGrowth(const Game *start,Game *p) {
    for (int i=0;i<=2;++i) {
        *p=*start;
        dfNavCancel();
        int small=i<2 ? i : !p->hill.little;
        if (!panelTap(p,TOUCH_GROWTH,small,p->hill.little==small?0:RIGHT) ||
            p->hill.little!=small || !panelTap(p,TOUCH_GROWTH,small,0) ||
            p->hill.little!=small || cinderGrown(&p->p)!=cinderGrown(&start->p) ||
            !panelTap(p,TOUCH_ACTION,0,i==2?B:A)) return false;
        if (i==2) {
            if (p->page!=PLAY || p->p.hop!=start->p.hop) return false;
        } else if (p->page!=TALK || cinderGrown(&p->p)==small || !valid(&p->p)) return false;
    }
    printf("PASS Cinder, previewed and confirmed both sizes and canceled a change\n");
    return true;
}
static bool runLake(const Game *start,Game *p) {
    *p=*start;
    dfNavCancel();
    int moves=0;
    while (p->page==SKATING) {
        if (++moves>ICE_CELLS || !panelTap(p,TOUCH_ACTION,0,Y)) return false;
        int key=p->skater.help, mask=p->p.suns;
        if (!key || key!=iceAdvice(p->skater.from,mask)) return false;
        int to=key==X ? ICE_START : iceMove(p->skater.from,key,&mask);
        if (!panelTap(p,TOUCH_ACTION,0,key) || p->skater.dest!=to) return false;
        for (int t=0;t<64 && p->skater.duration;++t) step(p,(Cmd){0});
        if (p->skater.duration || p->p.suns!=mask || p->skater.from!=to || !valid(&p->p)) return false;
        if (moves==1) {
            if (!panelTap(p,TOUCH_ACTION,0,X) || p->skater.from!=ICE_START ||
                !panelTap(p,TOUCH_ACTION,0,B) || p->page!=PLAY) return false;
            *p=*start;
            dfNavCancel();
        }
    }
    if (p->page!=PLAY || p->p.suns!=SUNS_ALL || p->p.xp!=start->p.xp+32 || !p->save) return false;
    printf("PASS Mirror Lake, pier, exit, %d glides and all three suns\n",moves-1);
    return true;
}

static bool potLanded[AREAS];
static int potTrips;
static bool checkTeapot(const Game *g,Game *play) {
    int area[POT_PLACES],count=potPlaces(&g->p,area);
    dfNavCancel();
    for (int i=0;i<count;++i) {
        if (potLanded[area[i]]) continue;
        *play=*g;
        if (!panelTap(play,TOUCH_ACTION,0,B) || play->page!=PLAY || play->p.area!=g->p.area)
            return false;
        *play=*g;
        if (!panelTap(play,TOUCH_ROW,i,A) || !potFlying(play) || play->teapot.to!=area[i]) return false;
        dfTouchSetMove(.62f,.55f);
        for (int n=0;n<8;++n) step(play,dfInputBuild(play,1));
        dfTouchSetMove(0,0);
        if (play->teapot.x<=0 || play->teapot.y<=0 || !panelTap(play,TOUCH_ACTION,0,B) ||
            play->page!=PLAY || play->p.area!=area[i] || !valid(&play->p)) return false;
        potLanded[area[i]]=true;
        ++potTrips;
        printf("PASS teapot cancel, steer and land at %s\n",potPlaceName(area[i]));
    }
    return true;
}
static bool seenNest[WARM_NESTS],taught[WARM_CLASSES],tagged[WIND_LABELS],pickedFlyer;
static bool comfortEgg(Game *g) {
    dfNavCancel();
    int egg=g->warm.egg,wrong=(egg+1)%WARM_NESTS;
    if (!panelTap(g,TOUCH_NEST,wrong,0) || g->warm.choice!=wrong ||
        !panelTap(g,TOUCH_ACTION,0,A) || !g->warm.rolled || g->page!=NEST_PAGE ||
        !panelTap(g,TOUCH_NEST,egg,0) || g->warm.choice!=egg ||
        !panelTap(g,TOUCH_ACTION,0,A) || g->page!=TALK || g->dialog!=NEST_EGG+egg ||
        !(g->p.warm&(unsigned)NEST_COZY<<egg) || !valid(&g->p)) return false;
    printf("PASS nest %d, selected item, wrong answer, comfort and reward\n",egg+1);
    return true;
}
static bool teachMoves(Game *g) {
    dfNavCancel();
    static const int moves[]={UP,LEFT,RIGHT,DOWN};
    WarmTrip *w=&g->warm;
    int n=w->class_;
    if (!panelTap(g,TOUCH_ACTION,0,moves[(classMoves[n][0]+1)%WARM_MOVES]) ||
        w->wait || w->move) return false;
    for (int i=0;i<LONGEST_CLASS && classMoves[n][i]>=0;++i) {
        int move=classMoves[n][i];
        if (!panelTap(g,TOUCH_ACTION,0,moves[move]) || w->copy!=move || w->move!=i+1 || w->wait!=46 ||
            !renderTurn(g) || !activityControls("class copying") || appleDisplay.count!=1) return false;
        for (int j=0;j<46;++j) step(g,(Cmd){0});
    }
    if (g->page!=PLAY || warmTaught(&g->p)!=n+1 || !valid(&g->p)) return false;
    printf("PASS lesson %d, incorrect move and full sequence with copy delays\n",n+1);
    return true;
}
static bool tagDrawer(Game *g) {
    dfNavCancel();
    WindTrip *w=&g->winds;
    int drawer=w->drawer,answer=labelFor(drawer);
    unsigned winds=g->p.winds;
    for (int i=0;i<WIND_LABELS;++i) if (labelInHand(&g->p,i) && i!=answer) {
        if (!panelTap(g,TOUCH_TAG,i,0) || w->card!=i || !panelTap(g,TOUCH_ACTION,0,A) ||
            !w->fell || w->hung || g->p.winds!=winds) return false;
        break;
    }
    if (!panelTap(g,TOUCH_TAG,answer,0) || w->card!=answer || w->fell ||
        !panelTap(g,TOUCH_ACTION,0,A) || !w->hung ||
        !(g->p.winds&((unsigned)LABEL_HUNG<<drawer)) || labelInHand(&g->p,answer)) return false;
    for (int i=0;i<60;++i) step(g,(Cmd){0});
    if ((g->page!=TALK && g->page!=PLAY) || !valid(&g->p)) return false;
    printf("PASS drawer %d, choose and hang tag, wait for result\n",drawer+1);
    return true;
}
static bool chooseFlyer(Game *g) {
    dfNavCancel();
    unsigned before=g->p.winds;
    for (int i=0;i<WIND_FLYERS;++i) {
        if (!panelTap(g,TOUCH_FLYER,i,0) || g->winds.pick!=i || g->p.winds!=before ||
            !renderTurn(g) || !activityControls("wing list")) return false;
        int enabled=0;
        for (int j=0;j<appleDisplay.count;++j) enabled+=appleDisplay.regions[j].button==A;
        if (enabled!=flyerAsks(&g->p,i)) return false;
    }
    int who=flyerAsks(&g->p,ON_CINDER) ? ON_CINDER : KIND_PARCEL;
    if (!panelTap(g,TOUCH_FLYER,who,0) || !panelTap(g,TOUCH_ACTION,0,A) ||
        g->page!=ROUND_PAGE || lastFlyer(&g->p)!=who || !valid(&g->p)) return false;
    printf("PASS all seven flyer cards, availability and takeoff with %s\n",flyers[who].name);
    return true;
}
static bool checkedGrips,checkedBridge[YARD_ROUNDS],carriedLamp;
static bool previewGrips(Game *g) {
    dfNavCancel();
    unsigned trials=g->p.trials;
    int gold=g->p.gold;
    for (int i=0;i<FITTINGS;++i) {
        if (!panelTap(g,TOUCH_GRIP,i,0) || g->yard.fit!=i || g->yard.mode!=YARD_BENCH ||
            g->p.gold!=gold || g->p.trials!=trials) return false;
    }
    if (!panelTap(g,TOUCH_ACTION,0,X) || !g->yard.sample || !g->yard.bout ||
        g->yard.mode!=YARD_BRIEF || !panelTap(g,TOUCH_ACTION,0,B) || g->yard.mode!=YARD_BENCH)
        return false;
    puts("PASS selected all grips, tried a fitting and returned without payment");
    return true;
}
static bool crossOnGlass(Game *g,int round,bool lit) {
    // The same routes as tests/yard.c, starting from a real trial board.
    // Here every step must hit a projected 3D plank through the iOS menu.
    static const char *const routes[]={"UYULUURYRUUULYU","ULYUUURYRRRUUULLYLU","YRYUULYLUULLUULYRRRUUYR"};
    dfNavCancel();
    Yard *y=&g->yard;
    if (!panelTap(g,TOUCH_TRIAL,0,0) || y->round ||
        !panelTap(g,TOUCH_TRIAL,round,0) || y->round!=round ||
        !panelTap(g,TOUCH_ACTION,0,A) || y->mode!=YARD_BRIEF) return false;
    if (lit && (!panelTap(g,TOUCH_ACTION,0,Y) || !y->lit)) return false;
    if (!panelTap(g,TOUCH_ACTION,0,A) || y->mode!=YARD_FLOOR ||
        !panelTap(g,TOUCH_ACTION,0,B) || y->mode!=YARD_PAUSE ||
        !panelTap(g,TOUCH_ACTION,0,A) || y->mode!=YARD_FLOOR ||
        !panelTap(g,TOUCH_ACTION,0,X) || y->turns) return false;
    int switches=0,assists=0;
    const char *path=lit ? "YRYUUALYLUYRRYURYRUAUYLYLLALYUYRYU" : routes[round];
    for (;*path;++path) {
        int who=y->active,turn=y->turns;
        if (*path=='Y') {
            if (!panelTap(g,TOUCH_ACTION,0,Y) || who==y->active || turn!=y->turns) return false;
            ++switches;
        } else if (*path=='A') {
            if (!needsHand(y) || !panelTap(g,TOUCH_ACTION,0,A) || !y->brace || turn!=y->turns) return false;
            ++assists;
        } else {
            int key=*path=='L' ? LEFT : *path=='R' ? RIGHT : UP;
            int tile=y->tile[who]+(key==LEFT ? -1 : key==RIGHT ? 1 : 5);
            if (!panelTap(g,TOUCH_PLANK,tile,key) || turn+1!=y->turns ||
                y->tile[who]!=tile || !y->stepping) return false;
        }
        for (int i=0;i<11;++i) step(g,(Cmd){0});
    }
    if (y->mode!=YARD_RESULT || !y->won || y->helped!=lit ||
        !(g->p.trials&(BRIDGE_MARK<<round)) || !valid(&g->p)) return false;
    printf("PASS bridge %d, %d planks, %d switches, %d braces, both walkers home\n",
           round+1,y->turns,switches,assists);
    return true;
}
static bool checkedFurnace,checkedCarts;
static bool workBellows(Game *g) {
    dfNavCancel();
    HeatPanel *s=&g->heat;
    if (!panelTap(g,TOUCH_ACTION,0,X) || s->heat!=heatBoards[s->round].start ||
        !panelTap(g,TOUCH_ACTION,0,Y)) return false;
    int pulls=0, boards=0;
    while (g->page==FORGE_HEAT) {
        int lever=-1;
        const HeatBoard *b=heatBoards+s->round;
        if (s->wait) {
            if (s->heat!=b->want || ++boards>HEAT_BOARDS) return false;
            while (s->wait) step(g,(Cmd){0});
            continue;
        }
        if (++pulls>40 || heatHint(b,s->heat,&lever)<=0) return false;
        int next=heatPull(b,s->heat,lever);
        if (!panelTap(g,TOUCH_BELLOWS,lever,A) || s->lever!=lever || s->heat!=next) return false;
    }
    if (g->page!=TALK || !(g->p.ember&LIT_FORGE) || !valid(&g->p)) return false;
    printf("PASS tapped bellows and flue, %d pulls over %d jobs\n",pulls,boards);
    return true;
}
static bool loadStone(Game *g,int stone,int to) {
    CartPanel *s=&g->carts;
    int from=cartPlace(s->state,stone);
    int next=cartMove(cartBoards+s->round,s->state,stone,to),moves=s->moves;
    return panelTap(g,TOUCH_WEIGHT,stone,0) && s->stone==stone && s->moves==moves &&
           panelTap(g,TOUCH_CART,to,touchCartKey(from,to)) && s->state==next && s->moves==moves+1;
}
static bool loadWeights(Game *g) {
    dfNavCancel();
    CartPanel *s=&g->carts;
    if (!panelTap(g,TOUCH_ACTION,0,X) || s->state || !panelTap(g,TOUCH_ACTION,0,Y) ||
        !loadStone(g,1,RIGHT_CART) || !loadStone(g,1,LEFT_CART) ||
        !loadStone(g,1,ON_GROUND) || s->state) return false;
    int moves=0, boards=0;
    while (g->page==CART_SCALES) {
        const CartBoard *b=cartBoards+s->round;
        if (s->wait) {
            if (!cartLevel(b,s->state) || ++boards>CART_BOARDS) return false;
            while (s->wait) step(g,(Cmd){0});
            continue;
        }
        int stone=-1,to=-1;
        if (++moves>60 || cartHint(b,s->state,&stone,&to)<=0 ||
            !loadStone(g,stone,to)) return false;
    }
    if (g->page!=TALK || !(g->p.ember&SET_CARTS) || !valid(&g->p)) return false;
    printf("PASS tapped stones, carts and ground, %d moves over %d boards\n",moves,boards);
    return true;
}
static bool schoolTested[2][HANDS],readSchool,chosenWay,triedCuffs;

static bool lessonTable(Game *p) {
    Millrace *m=&p->mill;
    int hand=m->hand, race=m->race, steps=0;
    dfNavCancel();
    if (!panelTap(p,TOUCH_ACTION,0,Y) || m->hint!=millHint(m) ||
        !panelTap(p,TOUCH_ACTION,0,R) || m->step || m->row || m->hint) return false;
    while (p->page==MILL_PAGE && m->mode==MILL_PUZZLE) {
        if (++steps>16 || !panelTap(p,TOUCH_ACTION,0,Y) || m->hint!=millHint(m)) return false;
        if (hand==BRIGHT_HAND) {
            int pan=mirrorHint(m), mask=m->mirrors^(1<<pan);
            if (!panelTap(p,TOUCH_PAN,pan,A)) return false;
            if (p->page==MILL_PAGE && m->mode==MILL_PUZZLE && m->mirrors!=mask) return false;
        } else {
            int key=m->hint, old=m->step, at=m->at;
            int next=rillAim(m,old,at,key);
            if (key==UP || !panelTap(p,TOUCH_ACTION,0,key)) return false;
            if (p->page!=MILL_PAGE || m->mode!=MILL_PUZZLE) break;
            if (m->step!=old+1 || m->at!=next || m->message) return false;
            if (steps==1 && (!panelTap(p,TOUCH_ACTION,0,UP) || m->step!=old || m->at!=at)) return false;
        }
    }
    if (!steps || !valid(&p->p) || (!race && !handLearned(p->p.school,hand))) return false;
    printf("PASS mill %s %s, hints, reset and %d steps through the board\n",
           race ? "race" : "lesson",handName(hand),steps);
    return true;
}

static bool trySchools(Game *p,int rows) {
    dfNavCancel();
    unsigned school=p->p.school;
    for (int i=rows-1;i>=0;--i)
        if (!panelTap(p,TOUCH_SCHOOL,i,0) || p->mill.row!=i || p->p.school!=school) return false;
    if (!panelTap(p,TOUCH_ACTION,0,B) || p->p.school!=school) return false;
    printf("PASS school choices, all %d rows and back without committing changes\n",rows);
    return true;
}

// Work from the actual first visit. Changes before the player commits
// should affect only the preview, even when crossing from one hand to the other.
static bool shutterTested[2],sealTested,cranksTested,nightSigns,roadOffer,wheelOrder;
static bool checkShutter(Game *p) {
    bool column=p->inspected==TIDE_COLUMN;
    unsigned old=p->p.skyworks;
    for (int i=0;i<5;++i)
        if (!panelTap(p,TOUCH_SHUTTER,i,0) || (column ? p->vault.hand : p->vault.bite)!=i ||
            p->p.skyworks!=old) return false;
    if (!panelTap(p,TOUCH_ACTION,0,Y) || !p->vault.help ||
        !panelTap(p,TOUCH_ACTION,0,B) || p->page!=PLAY || p->p.skyworks!=old) return false;
    return true;
}
static bool checkSeal(Game *p) {
    unsigned old=p->p.skyworks;
    if (!panelTap(p,TOUCH_DIAL_HAND,1,0) || !panelTap(p,TOUCH_DIAL_MARK,4,0) ||
        p->vault.bite!=4 || p->p.skyworks!=old ||
        !panelTap(p,TOUCH_ACTION,0,A) || !p->vault.wrong || p->page!=CLOCK_FACE) return false;
    old=p->p.skyworks;
    if (!panelTap(p,TOUCH_ACTION,0,Y) || !p->vault.help ||
        !panelTap(p,TOUCH_DIAL_HAND,0,0) || !panelTap(p,TOUCH_DIAL_MARK,2,0) ||
        !panelTap(p,TOUCH_DIAL_HAND,1,0) || !panelTap(p,TOUCH_DIAL_MARK,7,0) ||
        p->vault.hand!=2 || p->vault.bite!=7 || p->p.skyworks!=old) return false;
    return panelTap(p,TOUCH_ACTION,0,A) && p->page==TALK && (p->p.skyworks & FIRED_POST);
}
static bool checkCranks(Game *p) {
    unsigned old=p->p.turn;
    for (int i=0;i<GLASSES;++i) {
        int turn=turnMoves(&p->haul,i);
        if (!panelTap(p,TOUCH_ROAD,i,0) || p->haul.row!=i) return false;
        if (turn && !panelTap(p,TOUCH_ACTION,0,turn>0 ? RIGHT : LEFT)) return false;
        if (turnMoves(&p->haul,i) || p->p.turn!=old) return false;
    }
    return panelTap(p,TOUCH_ACTION,0,Y) && p->haul.score==4 &&
           panelTap(p,TOUCH_ACTION,0,A) && p->page==PLAY && (p->p.turn & SET_GLASS);
}
static bool rescued[2];
static bool rescueByTouch(Game *p,bool high) {
    // Wren routes from tests/white.c. Test the rendered destinations,
    // confirm the fee and read back the game's actual tape at each stop.
    const char *path=high ? "UUURRDURRDDDL" : "UURRRDURDDD";
    const char *letters="ULRD";
    const int keys[]={UP,LEFT,RIGHT,DOWN};
    const WhiteMap *map=whiteChart(high);
    RailLesson *board=&p->palace.lesson;
    Sleigh *sled=&board->sled;
    unsigned *tape=high ? &p->p.lastTrip : &p->p.whiteTrip;
    for (int i=0;path[i];++i) {
        int d=(int)(strchr(letters,path[i])-letters);
        unsigned old=*tape;
        Sleigh before=*sled,after=before;
        int result=sledStep(map,&after,d);
        if (!panelTap(p,TOUCH_ACTION,0,keys[d]) || board->face!=d ||
            *tape!=old || sled->coal!=before.coal || sled->spot!=before.spot ||
            !panelTap(p,TOUCH_ACTION,0,A)) return false;
        if (!path[i+1]) {
            if (result!=SLED_HOME || *tape || p->palace.mode==WHITE_RUN ||
                after.aboard!=(ROAD_PAIR|SLED_WREN)) return false;
            fprintf(stderr,"PASS %s sled rescue through touch with both passengers and wren\n",
                    high ? "upper" : "lower");
            return true;
        }
        Sleigh back;
        if (result!=SLED_GO || sled->spot!=after.spot || sled->coal!=after.coal ||
            !readTrip(high,*tape,&back) || back.spot!=sled->spot || back.coal!=sled->coal ||
            back.taken!=sled->taken || back.aboard!=sled->aboard) return false;
        if (!i || before.taken!=after.taken) {
            if (!panelTap(p,TOUCH_ACTION,0,X) || *tape!=old ||
                sled->spot!=before.spot || sled->coal!=before.coal || sled->taken!=before.taken ||
                !panelTap(p,TOUCH_ACTION,0,keys[d]) || !panelTap(p,TOUCH_ACTION,0,A) ||
                sled->spot!=after.spot || sled->coal!=after.coal) return false;
        }
    }
    return false;
}
static bool thrownPot,sharedPots,inspectedMarks,inspectedKeeps,valves[2];
static bool makeOldBell(Game *p) {
    Pottery *pot=&p->clay;
    int initial=pot->glaze;
    int before=p->p.borrowers;
    if (!panelTap(p,TOUCH_ACTION,0,Y) || !panelTap(p,TOUCH_ACTION,0,R) ||
        pot->glaze==initial || !panelTap(p,TOUCH_ACTION,0,L) || pot->glaze!=initial) return false;
    for (int i=2;i>=0;--i) {
        if (!panelTap(p,TOUCH_CLAY,i,0) || pot->row!=i) return false;
        for (int count=0;pot->size[i]!=clayForm[i];++count) {
            if (count>=4 || !panelTap(p,TOUCH_CLAY,i,pot->size[i]<clayForm[i] ? RIGHT : LEFT))
                return false;
        }
    }
    return p->p.borrowers==before && panelTap(p,TOUCH_ACTION,0,A) && pot->step &&
           potGlaze(&p->p)==initial;
}
static bool givePots(Game *p) {
    for (int i=0;i<3;++i) {
        int pick=nextBorrower(&p->p);
        if (pick<0 || !panelTap(p,TOUCH_CLAY,(pick+1)%3,0) || !panelTap(p,TOUCH_ACTION,0,A) ||
            !p->clay.message || tradedPots(&p->p)!=i || !panelTap(p,TOUCH_CLAY,pick,0) ||
            p->clay.row!=pick || !panelTap(p,TOUCH_ACTION,0,A) || tradedPots(&p->p)!=i+1 ||
            !panelTap(p,TOUCH_ACTION,0,A)) return false;
    }
    return p->clay.mode==LIGHT_FEAST;
}
static bool chooseMarks(Game *p) {
    int sun=p->p.sunMark,moon=p->p.moonMark;
    for (int i=0;i<SKILL_COUNT;++i) {
        if (!panelTap(p,TOUCH_INSCRIPTION,i,0) || p->row!=i) return false;
        for (int j=0;j<2;++j)
            if (!panelTap(p,TOUCH_SOCKET,j,p->markSlot==j ? 0 : DOWN) || p->markSlot!=j) return false;
    }
    return panelTap(p,TOUCH_ACTION,0,SHOT) && p->markGrowth &&
           panelTap(p,TOUCH_ACTION,0,B) && !p->markGrowth &&
           p->p.sunMark==sun && p->p.moonMark==moon;
}
static bool directValves(Game *p,bool load) {
    Furnace *w=&p->furnace;
    int n=load ? 4 : 3;
    unsigned before=p->p.furnace;
    for (int i=0;i<n;++i) {
        int current=w->value;
        if (!panelTap(p,TOUCH_FURNACE,i,A) || w->value!=(current^(1<<i)) ||
            !panelTap(p,TOUCH_FURNACE,i,A) || w->value!=current) return false;
    }
    int answer=load ? 9 : (before&THREE_COLD) ? 3 : 7;
    for (int i=0;i<n;++i)
        if (((w->value^answer)&(1<<i)) && !panelTap(p,TOUCH_FURNACE,i,A)) return false;
    if (p->p.furnace!=before || !panelTap(p,TOUCH_ACTION,0,X)) return false;
    return w->mode==(load ? DIVIDE_DONE : (before&THREE_COLD) ? STOVE_DONE : STOVE_COLD);
}
static bool connectedByHand[STATIONS],signedReceipt,workedLine[3],testedPot;

static bool joinByTouch(Game *p) {
    int station=p->board.station;
    if (!panelTap(p,TOUCH_ACTION,0,X) || !p->board.wait) return false;
    int turns=0;
    for (int cell;(cell=nextBend(&p->p,station))>=0; ) {
        int n=valveTurns(&p->p,station,cell);
        if (!n || (turns+=n)>48) return false;
        for (int j=n;j>0;--j)
            if (!panelTap(p,TOUCH_VALVE,cell,A) || p->board.cell!=cell ||
                valveTurns(&p->p,station,cell)!=j-1) return false;
    }
    if (!turns || !panelTap(p,TOUCH_ACTION,0,X)) return false;
    fprintf(stderr,"PASS exchange %d through %d direct pipe turns and Listen\n",station,turns);
    return station==ON_CROWN ? p->page==SWITCHBOARD && p->board.mode==CHOOSE_CALL : p->page==TALK;
}

static bool directCable(Game *p,int task) {
    Cable *line=&p->line;
    if (task==0) {
        for (int i=REEDS-1;i>=0;--i)
            if (!panelTap(p,TOUCH_REED,i,A) || line->reed!=i || !line->soundTime) return false;
        if ((p->p.line&GLASS_WORDS)!=GLASS_WORDS) return false;
    } else if (task==1) {
        if (!panelTap(p,TOUCH_ACTION,0,A) || !line->tested ||
            !panelTap(p,TOUCH_ACTION,0,Y) || !line->hint ||
            !panelTap(p,TOUCH_WINCH,1,RIGHT) || line->hint ||
            !panelTap(p,TOUCH_WINCH,0,RIGHT) || !panelTap(p,TOUCH_WINCH,0,RIGHT) ||
            wirePull(line)!=7 || !panelTap(p,TOUCH_ACTION,0,A) || !(p->p.line&WIRE_BRAKE)) return false;
    } else {
        if (!panelTap(p,TOUCH_ACTION,0,A) || !line->tested) return false;
        for (int i=0;i<3;++i)
            for (int n=0;n<=i;++n)
                if (!panelTap(p,TOUCH_PANE,i,UP) || line->pane!=i || line->glass[i]!=n)
                    return false;
        if (!panelTap(p,TOUCH_ACTION,0,A) || !(p->p.line&WIRE_LIGHT)) return false;
    }
    fprintf(stderr,"PASS cable puzzle %d through painted targets\n",task);
    return true;
}

static bool makeJam(Game *p) {
    dfNavCancel();
    int herbs=p->p.herbs,honey=p->p.honey,gold=p->p.gold;
    if (!scrollSteps(p,LARDER-1) || p->row!=LARDER-1 || !scrollSteps(p,1-LARDER) || p->row)
        return false;
    if (!panelTap(p,TOUCH_ROW,1,0) || p->row!=1 || p->stew.count ||
        !panelTap(p,TOUCH_ACTION,0,A) || p->stew.count!=1 ||
        !panelTap(p,TOUCH_ROW,0,0) || p->row ||
        !panelTap(p,TOUCH_ACTION,0,A) || !panelTap(p,TOUCH_ACTION,0,A) ||
        !panelTap(p,TOUCH_ACTION,0,Y) || p->stew.which!=STAR_JAM ||
        p->p.honey!=honey || p->p.herbs!=herbs) return false;
    if (!panelTap(p,TOUCH_ACTION,0,X) || p->p.gold!=gold+dishes[STAR_JAM].coins ||
        p->p.honey!=honey-1 || p->p.herbs!=herbs-2) return false;
    if (!panelTap(p,TOUCH_ACTION,0,R) || !p->stew.page ||
        !scrollSteps(p,DISHES-1) || p->row!=DISHES-1 || !scrollSteps(p,1-DISHES) ||
        !panelTap(p,TOUCH_ROW,STAR_JAM-1,0) || !panelTap(p,TOUCH_ACTION,0,A) ||
        p->stew.count || !p->notice || !panelTap(p,TOUCH_ACTION,0,SPRINT) ||
        p->stew.count!=3 || !p->stew.pantry || p->p.honey!=honey-1 || p->p.herbs!=herbs-2)
        return false;
    fprintf(stderr,"PASS scrolled the larder and cookbook, served jam and filled a second pot from the pantry\n");
    return true;
}

static bool checkedRiverFork,checkedTower;

static bool branchRiver(Game *p,int destination) {
    int before=p->p.works;
    if (p->pilot.confirm || !panelTap(p,TOUCH_ACTION,0,A) || !p->pilot.confirm ||
        p->p.works!=before) return false;
    int other=1-p->row;
    if (!panelTap(p,TOUCH_ROW,other,other ? DOWN : UP) || p->row!=other ||
        p->pilot.confirm || p->p.works!=before) return false;
    if (!panelTap(p,TOUCH_ACTION,0,A) || !p->pilot.confirm ||
        !panelTap(p,TOUCH_ACTION,0,B) || p->pilot.confirm || p->p.works!=before) return false;
    int key=p->row==destination ? 0 : destination ? DOWN : UP;
    return panelTap(p,TOUCH_ROW,destination,key) && p->row==destination &&
        panelTap(p,TOUCH_ACTION,0,A) && p->pilot.confirm && p->p.works==before &&
        panelTap(p,TOUCH_ACTION,0,A) && p->page==PLAY &&
        (p->p.works&MILL_FLOW)==(destination ? OSIER_FLOW : GANNET_FLOW);
}

static bool turnGlass(Game *p) {
    if (!renderTurn(p) || !activityControls("tower")) return false;
    int key=bearingError(&p->survey)<0 ? LEFT : RIGHT;
    for (int i=0;i<appleDisplay.count;++i) {
        const TouchRegion *r=appleDisplay.regions+i;
        if (r->target!=TOUCH_PRESS || r->button!=key) continue;
        DFMenuItem b;
        if (!dfHostMenuItem(i,&b) || dfHostPress(b.x+.5*b.w,b.y+.5*b.h)!=key) return false;
        dfTouchSetHeld(key);
        for (int t=0;t<128 && !linedUp(&p->survey);++t)
            step(p,dfInputBuild(p,1));
        dfTouchSetHeld(0);
        float yaw=p->survey.yaw;
        step(p,dfInputBuild(p,1));
        return p->survey.yaw==yaw && linedUp(&p->survey);
    }
    return false;
}

static bool followLamps(Game *p) {
    int clock=p->p.clock;
    for (int i=BEARINGS-1;i>=0;--i) {
        if (!panelTap(p,TOUCH_BEARING,i,0) || p->survey.lamp!=i) return false;
        if (i==BEARINGS-1 && !linedUp(&p->survey)) {
            int mask=p->p.towpath;
            if (!panelTap(p,TOUCH_ACTION,0,A) || p->survey.result!=-1) return false;
            for (int t=0;t<60 && p->survey.hold;++t) step(p,(Cmd){0});
            if (p->p.towpath!=mask || p->survey.hold) return false;
        }
        if (!turnGlass(p) || !panelTap(p,TOUCH_ACTION,0,A) || p->survey.result!=1 ||
            !(p->p.towpath&bearings[i].bit)) return false;
        for (int t=0;t<60 && p->survey.hold;++t) step(p,(Cmd){0});
        if (p->survey.hold || p->p.clock!=clock) return false;
    }
    return roadOpen(&p->p) && p->page==WAYSIDE;
}

// An input-free interlude has to finish on a bounded game timer. Play
// through the actual remaining ticks without editing the pilot's save.
static int automaticTicks(const Game *g) {
    static Game p;
    int remaining;
    if (g->page==WATER_LIGHT && g->light.wait>0) {
        remaining=g->light.wait;
        if (remaining>80) return 0;
    } else if (g->page==PAN_STACK) {
        const PanPanel *t=&g->pans;
        int from,to;
        if (t->wait<1 || t->wait>80 || t->holding || (unsigned)t->round>=PAN_BOARDS ||
            !panValid(panBoards+t->round,t->state) || panHint(panBoards+t->round,t->state,&from,&to))
            return 0;
        remaining=t->wait;
    } else if (g->page==LAKE_LIGHTS) {
        const LakePanel *t=&g->lake;
        if (t->wait<1 || t->wait>80 || (unsigned)t->round>=LAKE_BOARDS ||
            !lakeAwake(lakeBoards+t->round,t->state)) return 0;
        remaining=t->wait;
    } else if (g->page==LOW_SONG) {
        if (g->song.line!=LOW_LINES || g->song.done<1 || g->song.done>260) return 0;
        remaining=g->song.done;
    } else if (g->page==ROUND_PAGE && g->winds.night.stage==NIGHT_PERCH) {
        remaining=50-g->winds.night.age;
        if (remaining<1 || remaining>50) return 0;
    } else return 0;
    p=*g;
    for (int i=1;i<=remaining;++i) {
        step(&p,(Cmd){0});
        // A finished board has no live buttons. Require each tick of
        // its transition and the actual next board or earned dialogue.
        if (g->page==PAN_STACK) {
            int round=g->pans.round+1;
            if (i==remaining)
                return (round==PAN_BOARDS ? p.page==TALK && p.dialog==PAN_SHELF && (p.p.deep&HUNG_PANS) :
                        p.page==PAN_STACK && p.pans.round==round && !p.pans.wait &&
                        p.pans.state==panBoards[round].start) ? i : 0;
            if (p.page!=PAN_STACK || p.pans.wait!=remaining-i || p.pans.round!=g->pans.round) return 0;
            continue;
        }
        if (g->page==LAKE_LIGHTS) {
            int round=g->lake.round+1;
            if (i==remaining)
                return (round==LAKE_BOARDS ? p.page==TALK && p.dialog==LAKE_STONE && (p.p.deep&LIT_LAKE) :
                        p.page==LAKE_LIGHTS && p.lake.round==round && !p.lake.wait &&
                        p.lake.state==lakeBoards[round].start) ? i : 0;
            if (p.page!=LAKE_LIGHTS || p.lake.wait!=remaining-i || p.lake.round!=g->lake.round) return 0;
            continue;
        }
        if (g->page==LOW_SONG) {
            if (i==remaining) return p.page==TALK && p.dialog==LOW_SEAT && (p.p.deep&SANG_LOW) ? i : 0;
            if (p.page!=LOW_SONG || p.song.done!=remaining-i) return 0;
            continue;
        }
        bool next=g->page==WATER_LIGHT ?
            ((p.page==WATER_LIGHT && !p.light.wait && p.light.round==g->light.round+1) ||
             (p.page==TALK && (p.p.choir&READ_WATERLIGHT))) :
            p.winds.night.stage==NIGHT_FIGHT || p.winds.night.stage==NIGHT_LETTER;
        if (next) return i==remaining ? i : 0;
    }
    return 0;
}

static bool checkPuzzles(const Game *g) {
    static Game play;
    int course=dfWingMode(g);
    if (course && !(checkedFlights & (1u<<course))) {
        play=*g;
        if (!flyByTouch(&play,course)) {
            fprintf(stderr,"Invalid flight controls on course %d\n",course);
            return false;
        }
        checkedFlights|=1u<<course;
    }
    if (!checkedRiverFork && g->page==WATER_CHOICE && !g->pilot.confirm) {
        for (int i=0;i<2;++i) {
            play=*g;
            if (!branchRiver(&play,i)) return false;
        }
        fprintf(stderr,"PASS review, change destination, go back and confirm both river paths\n");
        return checkedRiverFork=true;
    }
    if (!checkedTower && g->page==SURVEY_GLASS && !g->survey.hold) {
        for (int i=0;i<BEARINGS;++i) if (g->p.towpath&bearings[i].bit) return true;
        play=*g;
        if (!followLamps(&play)) return false;
        fprintf(stderr,"PASS three lamps through tower tabs, held turns and release\n");
        return checkedTower=true;
    }
    if (g->page==SWITCHBOARD && g->board.mode==TURN_VALVES) {
        int i=g->board.station;
        if (!connectedByHand[i] && nextBend(&g->p,i)>=0) {
            play=*g;
            return connectedByHand[i]=joinByTouch(&play);
        }
    }
    if (g->page==SWITCHBOARD && g->board.mode==KNOCK_THREE && !g->board.length && !signedReceipt) {
        play=*g;
        return signedReceipt=panelTap(&play,TOUCH_ACTION,0,RIGHT) && play.board.length==1 &&
            panelTap(&play,TOUCH_ACTION,0,X) && !play.board.length &&
            panelTap(&play,TOUCH_ACTION,0,LEFT) && panelTap(&play,TOUCH_ACTION,0,RIGHT) &&
            panelTap(&play,TOUCH_ACTION,0,LEFT) && panelTap(&play,TOUCH_ACTION,0,A) &&
            play.board.mode==PUNCHED && play.board.tune==2 && (play.p.knock&FALSE_RECEIPT);
    }
    if (g->page==CABLE && !g->line.active && !g->line.letter) {
        int task=g->inspected==HUSH_CAVE ? 0 :
            g->inspected==HIGH_WINCH && !(g->p.line&WIRE_BRAKE) && wirePull(&g->line)==3 ? 1 :
            g->inspected==LAMP_HOUSE && !(g->p.line&WIRE_LIGHT) &&
            (g->p.line&GLASS_WORDS)==GLASS_WORDS && g->line.glass[0]==2 &&
            g->line.glass[1]==2 && g->line.glass[2]==2 ? 2 : -1;
        if (task>=0 && !workedLine[task]) {
            play=*g;
            return workedLine[task]=directCable(&play,task);
        }
    }
    if (g->page==STEWPOT && !testedPot && !g->row && !g->stew.page && !g->stew.came &&
        !g->stew.count && homePot(&g->p) && g->p.herbs==3 && g->p.honey>=2 &&
        g->p.storedHerbs && wantedNow(&g->p,STAR_JAM)) {
        play=*g;
        return testedPot=makeJam(&play);
    }
    if (g->page==POTTERY && !g->clay.step) {
        if (g->clay.mode==THROW_POT && !thrownPot) {
            play=*g;
            return thrownPot=makeOldBell(&play);
        }
        if (g->clay.mode==SHARE_POTS && !sharedPots && !tradedPots(&g->p)) {
            play=*g;
            return sharedPots=givePots(&play);
        }
    }
    if (g->page==SUNMARKS && !g->markGrowth && !g->markLesson && !inspectedMarks) {
        play=*g;
        return inspectedMarks=chooseMarks(&play);
    }
    if (g->page==KEEPSAKES && !inspectedKeeps && keepsakes(&g->p)>=3) {
        play=*g;
        for (int i=0;i<KEEPS;++i) if (kept(&g->p,i))
            if (!panelTap(&play,TOUCH_RELIC,i,0) || play.row!=i || play.page!=KEEPSAKES)
                return false;
        return inspectedKeeps=panelTap(&play,TOUCH_ACTION,0,B) && play.page==BOOK;
    }
    if (g->page==FURNACE_PAGE && (g->furnace.mode==DIVIDE_TRY || g->furnace.mode==STOVE_TRY)) {
        bool load=g->furnace.mode==DIVIDE_TRY;
        if (!valves[load]) {
            play=*g;
            return valves[load]=directValves(&play,load);
        }
    }
    if (g->page==PALACE_PAGE && g->palace.mode==WHITE_RUN && !g->palace.lesson.sled.moves) {
        bool high=g->p.area==UPPER_GEAR;
        if (!rescued[high]) {
            play=*g;
            return rescued[high]=rescueByTouch(&play,high);
        }
    }
    if (g->page==CLOCK_FACE) {
        if (g->inspected==SKY_DIAL && !sealTested) {
            play=*g;
            return sealTested=checkSeal(&play);
        }
        if (g->inspected!=SKY_DIAL && !shutterTested[g->inspected==TIDE_COLUMN]) {
            play=*g;
            return shutterTested[g->inspected==TIDE_COLUMN]=checkShutter(&play);
        }
    }
    if (g->page==HAUL_PAGE) {
        const Haul *w=&g->haul;
        if (w->mode==TURN_DISKS && !cranksTested) {
            play=*g;
            return cranksTested=checkCranks(&play);
        }
        if (w->mode==LIGHT_CALL && !nightSigns) {
            play=*g;
            return nightSigns=panelTap(&play,TOUCH_ACTION,0,RIGHT) && play.haul.row!=w->row &&
                    panelTap(&play,TOUCH_ACTION,0,LEFT) && play.haul.row==w->row &&
                    panelTap(&play,TOUCH_ACTION,0,Y) && play.haul.turn[0]!=w->turn[0] &&
                    play.p.roadLamps==g->p.roadLamps;
        }
        if (w->mode==LIGHT_OFFER && !roadOffer) {
            play=*g;
            return roadOffer=panelTap(&play,TOUCH_ROAD,1,0) && play.haul.row==1 &&
                    panelTap(&play,TOUCH_ROAD,0,0) && play.haul.row==0 &&
                    play.p.roadLamps==g->p.roadLamps && panelTap(&play,TOUCH_ACTION,0,A) &&
                    play.haul.mode==LIGHT_CUT;
        }
        if (w->mode==CART_STOP && !wheelOrder) {
            play=*g;
            for (int i=0;i<4;++i)
                if (!panelTap(&play,TOUCH_ROAD,i,0) || play.haul.row!=i ||
                    play.p.gold!=g->p.gold || play.haul.mode!=CART_STOP) return false;
            return wheelOrder=true;
        }
    }
    if (g->page==MILL_PAGE) {
        const Millrace *m=&g->mill;
        if (m->mode==MILL_PUZZLE && !m->step && !m->hint && !m->done &&
            !schoolTested[m->race][m->hand]) {
            play=*g;
            return schoolTested[m->race][m->hand]=lessonTable(&play);
        }
        if (m->mode==MILL_NOTES && !readSchool) {
            play=*g;
            return readSchool=trySchools(&play,HANDS);
        }
        if (m->mode==MILL_BENCH && !triedCuffs) {
            play=*g;
            return triedCuffs=trySchools(&play,HANDS+1);
        }
        if (m->mode==MILL_CHOICE && !chosenWay) {
            play=*g;
            return chosenWay=trySchools(&play,2);
        }
    }
    if (g->page==FISH_BOOK && !fishRead) {
        play=*g;
        return fishRead=fishList(&play);
    }
    if (g->page==FIELD_GUIDE && !g->wild.binding && g->folioView==LEAF_INDEX && !guideRead) {
        play=*g;
        return guideRead=readGuide(&play);
    }
    if (g->page==ARRANGE && !g->room.confirm && !redecorated) {
        play=*g;
        return redecorated=previewRoom(&play);
    }
    if (g->page==ROOT_RUN && g->leaf.state==LOFT && !leafRides) {
        play=*g;
        return leafRides=tryLeaves(&play);
    }
    if (g->page==TITLE && g->shelf.mode==SHELF_DAWN && !giftPreview) {
        play=*g;
        return giftPreview=dawnPreview(&play);
    }
    if (g->page==SLUICE && !flowed[g->sluice.bank])
        return flowed[g->sluice.bank]=runCistern(g,&play);
    if (g->page==SORT_PAGE && !g->post.letter && !sortedPost) {
        play=*g;
        return sortedPost=runLetters(&play);
    }
    if (g->page==HILL_TALL && !sizedCinder) return sizedCinder=runGrowth(g,&play);
    if (g->page==SKATING && !g->skater.duration && !g->p.suns && !skated)
        return skated=runLake(g,&play);
    if (g->page==POT_CHOICE) return checkTeapot(g,&play);
    if (g->page==CLASS_PAGE && !g->warm.wait && !g->warm.move && !taught[g->warm.class_]) {
        play=*g;
        return taught[g->warm.class_]=teachMoves(&play);
    }
    if (g->page==NEST_PAGE && !seenNest[g->warm.egg]) {
        play=*g;
        return seenNest[g->warm.egg]=comfortEgg(&play);
    }
    if (g->page==LABEL_PAGE && !g->winds.hung && !tagged[g->winds.drawer]) {
        play=*g;
        return tagged[g->winds.drawer]=tagDrawer(&play);
    }
    if (g->page==WING_PAGE && !pickedFlyer) {
        play=*g;
        return pickedFlyer=chooseFlyer(&play);
    }
    if (g->page==YARD_PAGE) {
        if (g->yard.mode==YARD_BENCH && !checkedGrips) {
            play=*g;
            return checkedGrips=previewGrips(&play);
        }
        if (g->yard.mode==YARD_BOARD) {
            int n=yardRound(g->p.trials);
            for (int i=0;i<=n && i<YARD_ROUNDS;++i) if (!checkedBridge[i]) {
                play=*g;
                if (!(checkedBridge[i]=crossOnGlass(&play,i,false))) return false;
            }
            if (n>=2 && !carriedLamp) {
                play=*g;
                return carriedLamp=crossOnGlass(&play,2,true);
            }
        }
    }
    if (!checkedFurnace && g->page==FORGE_HEAT && !g->heat.wait) {
        play=*g;
        return checkedFurnace=workBellows(&play);
    }
    if (!checkedCarts && g->page==CART_SCALES && !g->carts.wait) {
        play=*g;
        return checkedCarts=loadWeights(&play);
    }
    if (g->page==CASE_PAGE) {
        int mode=g->file.mode,k=g->file.kind;
        if (!activityControls("casebook")) return false;
        if (mode==FILE_NOTES && !compared[k]) return compareEvidence(g,&play);
        if ((mode==FILE_NAME || mode==FILE_WHERE) && !choseTheory[k]) {
            play=*g;
            return choseTheory[k]=chooseTheory(&play);
        }
        if (mode==FILE_DIAL && !clockHands && !(g->p.minuteCase&(CASE_NOTE<<BRASS_STAR))) {
            play=*g;
            return clockHands=setClock(&play);
        }
        if (mode==FILE_PANS && !liftMaud && !(g->p.thirdCup&LOWER_PIN)) {
            play=*g;
            return liftMaud=tryHoist(&play);
        }
        if (mode==FILE_TABLE && !allBirthdays) {
            play=*g;
            return allBirthdays=celebrate(&play);
        }
    }
    if (g->page==TABLE_GAMES) {
        if (!activityControls("round table")) return false;
        if (!checkedTable && g->table.at==TABLE_MENU && jigsawsKnown(&g->p)) {
            play=*g;
            checkedTable=playAtTable(&play);
            return checkedTable;
        }
    }
    if (g->page==SWATCHES) {
        if (!activityControls("room colors")) return false;
        if (!checkedSwatches) {
            play=*g;
            checkedSwatches=colorRoom(&play);
            return checkedSwatches;
        }
    }
    if (g->page==STAR_SCOPE) {
        if (!activityControls("night glass")) return false;
        int n=g->scope.image;
        if (g->p.area!=HOME && !checkedSlide[n] && !g->scope.mistakes &&
            !g->scope.x && !g->scope.y && !g->scope.turn && !alignedSlide(&g->scope)) {
            play=*g;
            checkedSlide[n]=printByTouch(&play);
            return checkedSlide[n];
        }
    }
    if (g->page==INN_BOOK && !g->lodge.review) {
        if (!activityControls("inn desk")) return false;
        if (!innTabs && g->lodge.tab==INN_LOOKS) {
            play=*g;
            return innTabs=readInnLedger(&play);
        }
    }
    if (g->page==WAYBILL && !g->deskBook.review) {
        if (!activityControls("caravan desk")) return false;
        if (!caravanTabs && g->deskBook.tab==ACCOUNTS && !g->row && !freightProblem(g,BUY_GOODS)) {
            play=*g;
            return caravanTabs=readCaravanLedger(&play);
        }
    }
    if (g->page==INN_BOOK && g->lodge.review) {
        int review=g->lodge.review;
        if (!activityControls("inn review")) return false;
        if (!innTouch[review] && !innProblem(g,review))
            return innTouch[review]=confirmByTouch(g,&play,true,review);
    }
    if (g->page==WAYBILL && g->deskBook.review) {
        int review=g->deskBook.review;
        if (!activityControls("caravan review")) return false;
        if (review!=OUTBOUND && review!=HOMEWARD && !freightTouch[review] && !freightProblem(g,review))
            return freightTouch[review]=confirmByTouch(g,&play,false,review);
    }
    if (g->page==ROUND_PAGE) {
        const NightRun *n=&g->winds.night;
        if ((n->stage!=NIGHT_PERCH || n->help) && !activityControls("flight")) return false;
        if (!checkedMail && n->stage==NIGHT_PLAN && !n->replay && !n->stop &&
            !n->help && !n->relay && !n->defend) {
            play=*g;
            checkedMail=nightRelay(&play);
            return checkedMail;
        }
        if (!checkedSteering && g->winds.racing) {
            play=*g;
            checkedSteering=steerRace(&play);
            return checkedSteering;
        }
    }
    if (g->page==COUNT_PAGE) {
        const PeakTrip *k=&g->winds.peak;
        if (!activityControls("thunder")) return false;
        if (!checkedThunder && !k->right && k->beat>=countLasts(k->go)) {
            play=*g;
            checkedThunder=countStorm(&play);
            return checkedThunder;
        }
    }
    if (g->page==BAND_PAGE) {
        int tune=g->band.lesson-1;
        if (!activityControls("bandstand")) return false;
        if (tune>=0 && !checkedSong[tune]) {
            play=*g;
            checkedSong[tune]=learnSong(&play,tune);
            return checkedSong[tune];
        }
        if (tune<0 && !checkedKeys && tunesKnown(&g->p)==TUNE_KINDS) {
            play=*g;
            checkedKeys=tryBandstand(&play);
            return checkedKeys;
        }
        return true;
    }
    if (g->page==WATER_LIGHT) {
        if (!g->light.wait && !activityControls("water light")) return false;
        if (readWall || g->light.round || g->light.moves || g->light.help) return true;
        play=*g;
        readWall=solveLights(&play);
        return readWall;
    }
    if (g->page==LAMP_TABLE && !activityControls("night road")) return false;
    if (g->page==TRICKS_PAGE) {
        int pet=trickPet(g);
        if ((unsigned)pet>=HOUSE_PETS || !checkReadingPage(g)) return false;
        if (checkedTricks[pet]) return true;
        play=*g;
        if (!teachCompanion(&play,pet)) return false;
        checkedTricks[pet]=true;
        return true;
    }
    if (g->page==FAR_MAP) {
        if (!worldLayout(g)) return false;
        if (g->far.ring && !rangBell && farFound(&g->p)>=23 && appleDisplay.count>=37) {
            play=*g;
            if (!travelByName(&play)) return false;
            play=*g;
            if (!renderTurn(&play) || !readLocalMaps(&play)) {
                fprintf(stderr,"Local chart failure on page %d, stop %d, row %d, look %d, entries %d\n",
                        play.page,play.far.at,play.row,play.far.look,appleDisplay.nearby.count);
                return false;
            }
            rangBell=true;
        } else if (!readWorld && !g->far.ring && g->far.at==MAP_VALE) {
            play=*g;
            if (!puzzleTap(&play,TOUCH_ACTION,0,X) || play.page!=MAP || play.far.look!=FIELD+1 ||
                !renderTurn(&play) || !salePhotos("insideVale") ||
                !puzzleTap(&play,TOUCH_ACTION,0,B) || play.page!=FAR_MAP || play.far.look ||
                !renderTurn(&play) || !worldLayout(&play)) return false;
            readWorld=true;
            puts("PASS world map, closer, return to the same chart");
        }
        return true;
    }
    if (g->page==ALBUM) {
        if (!checkReadingPage(g)) return false;
        const Memory *m=memories+g->stories.reader;
        bool known=heardStory(&g->p,g->stories.reader,g->stories.question);
        if (known && !strstr(appleDisplay.reading,m->story[g->stories.question])) return false;
        static bool changed;
        if (!changed && known && patchSide(&g->p,g->stories.reader)!=g->stories.question) {
            play=*g;
            if (!salePhotos("nightAndDawn") || !puzzleTap(&play,TOUCH_ACTION,0,X) ||
                !play.save || (play.p.bySun^g->p.bySun)!=m->bit ||
                !renderTurn(&play) || !checkReadingPage(&play) ||
                !strstr(appleDisplay.reading,"Stitched.")) return false;
            changed=true;
            puts("PASS quilt, stitch a heard story and change only the selected patch");
        }
        return true;
    }
    if (g->page==TALK) {
        if (!checkReadingPage(g)) {
            fprintf(stderr,"Invalid dialogue layout in mode %d for %s\n",g->stories.mode,talkHeading(g));
            return false;
        }
        if (!asked && g->stories.mode==QUESTIONS && appleDisplay.list.count>=3) {
            play=*g;
            if (!askSpeaker(&play)) return false;
            asked=true;
        } else if (!stitched && g->stories.mode==ASK) {
            play=*g;
            if (!stitchStory(&play)) return false;
            stitched=true;
        } else if (!stamped && tableChoice(g) && !g->p.breakfast) {
            play=*g;
            if (!chooseStamp(&play,false)) return false;
            stamped=true;
        } else if (!painted && teaChoice(g) && !g->p.teaSet) {
            play=*g;
            if (!chooseStamp(&play,true)) return false;
            painted=true;
        }
    }
    if (!checkedRepairs && g->page==MONEY && g->row==INN_TRADE && g->money.details &&
        (g->p.inn&OWN_INN) && !(g->p.inn&INN_OPENED) && g->money.repair>=0) {
        play = *g;
        if (!selectJob(&play)) return false;
        checkedRepairs = true;
    }
    if (!checkedTransfer && g->page==PANTRY && servesCottage(&g->p) && !g->hamper.count) {
        for (int i=g->p.partnership-1; i>=0; --i) {
            int cost = 2*unitCost(&g->p,i)+DROP_FEE;
            if (inPantry(&g->p,runs[i].offer.item)>97 || g->p.gold<cost || g->p.till<cost*DAY_TICKS)
                continue;
            play = *g;
            if (!tryBasket(&play,i,2,false)) return false;
            play = *g;
            if (!tryBasket(&play,i,2,true)) return false;
            checkedTransfer = true;
            break;
        }
    }
    if (!checkedLock && g->page == LOCK_PILOT && !g->p.skiff) {
        play = *g;
        if (!deliverLetter(&play)) return false;
        checkedLock = true;
    } else if (!checkedGlass && g->page == ROSE_WINDOW && !(g->p.lark & EIGHTH_LIGHT)) {
        play = *g;
        if (!lightWindow(&play)) return false;
        checkedGlass = true;
    } else if (g->page == COTTAGE_BOOK && !g->drawing.sure &&
               !built(&g->p,WORK_PAINT) && g->p.gold >= cottageWorks[WORK_PAINT].price &&
               !checkedPlans && g->drawing.row < 3) {
        play = *g;
        if (!cottagePlans(&play) || !paintHouse(&play)) return false;
        checkedPlans = checkedPaint = true;
    } else if (g->page == COTTAGE_BOOK && !g->drawing.sure &&
               built(&g->p,WORK_PAINT) && !checkedPaint) {
        play = *g;
        if (!paintHouse(&play)) return false;
        checkedPaint = true;
    } else if (g->page == GREEN_PAGE && g->green.mode == THREAD_LINE && !checkedWire) {
        play = *g;
        if (!threadWire(&play)) return false;
        checkedWire = true;
    } else if (g->page == SAND_PAGE && g->sand.mode == SAND_DIAL &&
               !(g->p.sundrift & (WEST_SHADE<<g->sand.station)) && !checkedDial[g->sand.station]) {
        play = *g;
        if (!turnDial(&play)) return false;
        checkedDial[g->sand.station] = true;
    } else if (g->page == SAND_PAGE && g->sand.mode == SAND_POUR && !checkedWater) {
        play = *g;
        if (!pourGlasses(&play)) return false;
        checkedWater = true;
    } else if (g->page == SAND_PAGE && g->sand.mode == SAND_CHOOSE && !checkedGarden) {
        play = *g;
        if (!chooseGarden(&play)) return false;
        checkedGarden = true;
    } else if (g->page == LAMP_TABLE && g->road.mode == HANG_LAMPS && !checkedPost[g->road.road]) {
        play = *g;
        if (!lightPosts(&play)) return false;
        checkedPost[g->road.road] = true;
    } else if (g->page == LAMP_TABLE && g->road.mode == CHOOSE_BLINK && !checkedBlink) {
        play = *g;
        if (!blinkRoad(&play)) return false;
        checkedBlink = true;
    } else if (g->page == SLEEVE_PAGE && g->hem.mode == HEM_TURN && !checkedSleeve[g->hem.frame.frame]) {
        play = *g;
        if (!sewFrame(&play)) return false;
        checkedSleeve[g->hem.frame.frame] = true;
    } else if (g->page == SUPPER_PAGE && g->meal.mode == ABOARD_FERRY && !g->meal.boat.clock &&
               !g->meal.boat.steps && !checkedSupper[g->meal.boat.want == STEW_PORTS]) {
        play = *g;
        if (!serveBoat(&play)) return false;
        checkedSupper[g->meal.boat.want == STEW_PORTS] = true;
    } else if (g->page == BUTTON_PAGE && g->tub.mode == AT_THE_QUAY && !checkedButton[g->tub.wet]) {
        play = *g;
        if (!sailButton(&play)) return false;
        checkedButton[g->tub.wet] = true;
    } else if (g->page == ANGLING && g->rod.mode == BITE && !checkedFish[g->rod.water]) {
        play = *g;
        if (!hookAndLand(&play)) return false;
        checkedFish[g->rod.water] = true;
    }
    return true;
}

// Try the same headroom on each earned arrival, including the first
// load before the room has ever been built. Leave the pilot untouched.
static bool belowRafters(const Game *arrival) {
    static Game room;
    int a=arrival->p.area;
    if (!dfHasRafters(a)) return true;
    int shots=0,shorter=0;
    float peak=0;
    for (int steady=0;steady<2;++steady) {
        room=*arrival;
        room.opt.steady=steady;
        room.opt.firstPerson=false;
        for (int i=0;i<24;++i) {
            room.p.yaw=PI*i/12;
            for (int tilt=0;tilt<=10;++tilt) {
                room.pitch=-.45f+.13f*tilt;
                updateCamera(&room,true);
                V raw={room.view.x,room.view.y,room.view.z},v=raw;
                dfRafterEye(&room,&v);
                ++shots;
                shorter+=raw.y>v.y+.001f;
                peak=fmaxf(peak,raw.y);
                // Independent dimensions from the rafter and diagonal
                // brace in paneledWalls, with a clear near plane.
                float wall=places[a].width-fabsf(v.x);
                if (!(isfinite(v.z) && v.y<=4.55f && v.y<=3.67f+wall &&
                      v.y<=raw.y+.0001f && (raw.y>3.5f || v.y==raw.y))) {
                    fprintf(stderr,"Rafter %s yaw %d tilt %d, eye %.3f %.3f %.3f at wall %.3f\n",
                            places[a].name,i,tilt,v.x,v.y,v.z,wall);
                    return false;
                }
            }
        }
    }
    printf("Rafters %03d samples %d shortened %d original %.3f m\n",a,shots,shorter,peak);
    return true;
}

// Check the actual apertures picked from the room mesh. Generic warm
// fixtures or a nearby corridor's arch cannot stand in for these openings.
static bool checkApertures(int area,const DFInterior *h) {
    bool pointed=false;
    switch (area) {
        case GLASS_ABBEY: case CHOIR_LOFT: case SOUNDING_WELL:
        case FIRST_FURNACE: case SUNK_STORE: case CROCUS_RUN: case RELAY_ROOM:
        case WINTER_COURT: case WINTER_TABLE: case PLUMB_CELLAR:
        case UPPER_GEAR: case LOWER_GEAR:
            if (!h || h->windows!=(area==PLUMB_CELLAR ? 3 : 4)) return false;
            if ((area==WINTER_COURT || area==WINTER_TABLE) && h->lamps<44) return false;
            if ((area==LOWER_GEAR || area==UPPER_GEAR) && h->lamps<28) return false;
            if (area==PLUMB_CELLAR && h->lamps<20) return false;
            pointed=true;
            break;
        case SWEET_SHOP: case TALLA_KITCHEN: case TOR_ROOM:
        case CAT_HOTEL: case LOST_PROPERTY: case CLOCK_ROOM:
            // A little light through the door must leave the key and the
            // direct shadow footprint with the larger household window.
            return h && h->windows==1 && h->lamps>=2 && h->tz<=0 &&
                   fabsf(h->glass[0].radius-.62f)<.001f && h->glass[0].arch==1;
        case SORTING_ROOM: case AIRING: return h && h->lamps>0;
        case BINDING_ROOM: return h && h->lamps>=2;
        case CHOIR: case GALLEY: case REED_LOFT: case NURSERY:
            if (!h || h->windows!=(area==REED_LOFT ? 2 : area==NURSERY ? 4 : 3)) return false;
            break;
        case WEST_ROOM: case BACK_CUPBOARD:
            if (!h || h->windows!=1) return false;
            break;
        default: return true;
    }
    for (int i=0;i<h->windows;++i) {
        const DFArch *w=h->glass+i;
        if (!(w->radius>0 && w->height>0 && w->color[0])) return false;
        if (area==CHOIR) {
            if (!w->color[1] || !w->color[2] || w->color[1]==w->color[0] ||
                w->color[2]==w->color[0] || w->color[2]==w->color[1]) return false;
        } else if (w->color[1] || w->color[2]) return false;
        if (area==GALLEY) {
            if (w->arch>=0 || fabsf(2*w->radius-w->height)>.001f) return false;
        } else if (w->arch!=(pointed ? 1.3f : area==REED_LOFT ? 1.f : 0.f)) return false;
    }
    return true;
}

// Exercise the existing save's day cycle at entry or just before leaving. A
// second room copy keeps the pilot and all of its milestones untouched.
static bool windowReview(const Game *g,bool leaving) {
    switch (g->p.area) {
        case SWEET_SHOP: case TALLA_KITCHEN: case TOR_ROOM:
        case CAT_HOTEL: case LOST_PROPERTY: case CLOCK_ROOM:
            if (!leaving) return true;
            break;
        case CHOIR: case GALLEY: case REED_LOFT: case NURSERY:
        case WEST_ROOM: case BACK_CUPBOARD: break;
        case GLASS_ABBEY: case CHOIR_LOFT: case SOUNDING_WELL:
        case FIRST_FURNACE: case SUNK_STORE: case CROCUS_RUN: case RELAY_ROOM:
        case WINTER_COURT: case WINTER_TABLE: case PLUMB_CELLAR:
        case UPPER_GEAR: case LOWER_GEAR:
            if (!getenv("REVIEW_CASEMENTS")) return true;
            break;
        default: return true;
    }
    static Game room;
    const int hours[]={9,12,16,23};
    for (int i=0;i<COUNT(hours);++i) @autoreleasepool {
        room=*g;
        if (quality>=0) room.opt.res=quality;
        int time=(hours[i]-6)*60*MINUTE_TICKS;
        passTime(&room.p,(time+DAY_TICKS-room.p.clock)%DAY_TICKS);
        if (localMinute(&room.p)!=hours[i]*60 || !dfGLBeginFrame(width,height,NULL) ||
            !frame(&room)) return false;
        dfGLDrain();
        if (*dfGLLastError() || !dfMetalReadBGRA(pixels,width,height)) return false;
        char name[40];
        DFMetalMetrics frameStats=dfMetalMetrics();
        unsigned count=frameStats.windowDust;
        if (count>frameStats.particles || count>DFEffectCapacity ||
            ((hours[i]==23 || appleDisplay.quality<2) && count)) {
            fprintf(stderr,"Unexpected window dust in room %d, hour %d, quality %d, %u particles\n",
                    room.p.area,hours[i],appleDisplay.quality,count);
            return false;
        }
        fprintf(report,"DUST\t%d\t%u\n",hours[i],count);
        snprintf(name,sizeof name,"%s%03d-%02d",leaving ? "door" : "glass",room.p.area,hours[i]);
        if (!writeFrame(directory,name,pixels,width,height)) return false;
        snapped++;
    }
    return true;
}

// Check the actual per-rig counts, not just an aggregate. A reduced
// sunhart can share a view with the pack, or a fawn with the Listener.
static bool compactCountry(const Game *g,DFMetalMetrics m) {
    int area=g->p.area;
    if (area==KITE_SEA) {
        // Rime is the only mount here. Her head and rider use the CPU
        // on the first two profiles. Keep the full coat out of this path.
        unsigned shape;
        return m.figureRigs==1 && m.figureTriangles==6028 &&
               !m.figureCarvedLinear && !m.figurePeltLinear &&
               dfLinearRigFaces(0,&shape)==6028 && shape==DFWing;
    }
    unsigned fawns=0,hart=0,white=0,bride=0,dragon=0,dogs=0,hound=0,imp=0,moth=0,kites=0,total=0;
    for (unsigned i=0;i<m.figureRigs;i++) {
        unsigned shape;
        int n=dfLinearRigFaces(i,&shape);
        if (n<=0) return false;
        total+=n;
        if (shape==DFCarved && n==3268) hound++;
        else if (shape==DFCarved && n==3544) imp++;
        else if (shape==DFWing && n==4718) dragon++;
        else if (shape==DFWing && n==3964) moth++;
        else if (shape==DFWing && n==2639) kites++;
        else if (shape!=DFPelt) return false;
        else if (n==2354) dogs++;
        else if (n==4896) hart++;
        else if (n==3698) fawns++;
        else if (n==3612) bride++;
        else if (n==4208) white++;
        else return false;
    }
    unsigned carved=3268*hound+3544*imp;
    if (total!=m.figureTriangles || m.figureCarvedLinear!=carved ||
        m.figurePeltLinear+carved+4718*dragon+3964*moth+2639*kites!=total) return false;
    if (moth && (area!=FIELD || moth!=1 ||
        !(g->enemy[WOOD_MOTH].hp>0 || g->enemy[WOOD_MOTH].fading))) return false;
    if (kites) {
        if (area!=TRAINING || g->parade.act!=KITES_ACT) return false;
        unsigned present=0;
        for (int id=PEAL;id<=CHIME_KITE;id++)
            if (g->page==PLAYBILL || g->enemy[id].hp>0 || g->enemy[id].fading) present++;
        if (kites>present || (g->page==PLAYBILL && kites!=2)) return false;
    }
    if (imp && (area!=FIELD || imp!=1 ||
        !(g->enemy[CACHE_STONE].hp>0 || g->enemy[CACHE_STONE].fading))) return false;
    if (hound && (area!=FIELD || hound!=1 ||
        !(g->enemy[ROAD_HOUND].hp>0 || g->enemy[ROAD_HOUND].fading))) return false;
    if (dogs>(area==FIELD ? 2u : area==BELLBOUGH ? 7u : 0u)) return false;
    if (hart && (hart!=1 || !(area==WINDMERE || (outside(area) && g->p.riding) ||
            g->page==FINERY_BOX || g->page==TITLE))) return false;
    if (dragon+bride && (area!=FIELD || dragon>1 || bride>1)) return false;
    if (white && (area!=BLACKROOT || white!=1)) return false;
    bool model=g->page==FIELD_GUIDE && g->row==WIND_FAWN && g->folioView==LEAF_MODEL;
    return fawns<=(model ? 1u : area==WINDMERE ? 8u : area==BLACKROOT ? 2u : 0u);
}

static bool show(Game *g, int tick, const char *name, bool save) {
    static Game view;
    view = *g;
    view.target=dfOfferedSite(g);
    if (quality >= 0) view.opt.res = quality;
    fprintf(report,"F\t%d\t%d\t%d\t%d\t%d\t%s\n",tick,g->page,g->p.area,g->row,dfNavContext(g),name);
    // Warm the scene and all cache rows before measuring a fixed, named
    // view. Report CPU submission, full wall and Metal timestamps separately.
    const char *clean=getenv("REVIEW_SCENE_ONLY");
    bool sceneOnly=save && clean && !strcmp(clean,"1");
    int passes = save ? BenchWarmup + repetitions : 1;
    const char *arrival=getenv("REVIEW_COUNTRY_FRAMES");
    bool sequence=save && arrival && view.p.area==FIELD && !strcmp(arrival,name);
    bool residency=save && getenv("REVIEW_RESIDENCY");
    bool countryLog=sequence || (residency && view.p.area==FIELD);
    size_t variants = 0, changedBytes = 0, worst = 0;
    int maxChange = 0, changedX = -1, changedY = -1;
    for (int i=1; i<=passes; i++) @autoreleasepool {
        appleDisplay.trace = i == passes ? report : NULL;
        double begin = i>BenchWarmup ? elapsedMilliseconds() : 0;
        appleDisplay.sceneOnly=sceneOnly;
        bool rendered=dfGLBeginFrame(width,height,NULL) && frame(&view);
        appleDisplay.sceneOnly=false;
        if (!rendered) return false;
        if (stats.roomBuilt && stats.roomBytes>0) {
            if (stats.roomBytes>ROOM_LIMIT) {
                fprintf(stderr,"Room %d, %d bytes exceed %d\n",view.p.area,stats.roomBytes,ROOM_LIMIT);
                return false;
            }
            if (getenv("DF_REPORT_ROOMS"))
                fprintf(stderr,"Room cache %d, %d of %d bytes, %.2f ms build, %.2f ms upload\n",
                        view.p.area,stats.roomBytes,ROOM_LIMIT,stats.roomCpuMs,stats.roomUploadMs);
        }
        double encoded = i>BenchWarmup ? elapsedMilliseconds() : 0;
        dfGLDrain();
        if (i > BenchWarmup) {
            double end = elapsedMilliseconds();
            DFMetalMetrics sample = dfMetalMetrics();
            fprintf(report,"P\t%d\t%.4f\t%.4f\t%.4f\t%u\n",
                    i-BenchWarmup,encoded-begin,end-begin,sample.gpuMs,sample.allocatedKiB);
        }
        if (residency && i==passes && view.page==PLAY)
            fprintf(stderr,"Survey %s %d %d %d %d %a %a %a %a %a\n",name,tick,view.p.area,
                    view.p.clock,view.poseTime,eye.x,eye.y,eye.z,yaw,pitch);
        if (countryLog) {
            // Separate actual pose changes from a still settling after
            // a map jump. Keep the diagnostic out of the timing sample.
            DFMetalMetrics m=dfMetalMetrics();
            fprintf(stderr,"Country %s %d cells %d+%d waiting %d rows %d+%d waiting %d "
                           "ink %d+%d waiting %d draws %u geometry %u shadows %u\n",
                    name,i,stats.cachedCells,stats.cellLoads,stats.waitingCells,
                    stats.cachedRows,stats.rowLoads,stats.waitingRows,
                    stats.inkSheet,stats.inkBytes,stats.inkPending,
                    m.residentDraws,m.triangles,m.shadowTriangles);
            if (sequence) {
                char still[64];
                snprintf(still,sizeof still,"country-%d-%04d",tick,i);
                if (!writeFrame(directory,still,pixels,width,height)) return false;
            }
        }
        if (repeatCheck && save && i>=SettleFrames) {
            size_t size = (size_t)width*height*4;
            if (!dfMetalReadBGRA(pixels,width,height)) return false;
            if (i==SettleFrames) memcpy(baseline,pixels,size);
            else if (memcmp(pixels,baseline,size)) {
                size_t changed = 0;
                for (size_t j=0; j<size; ++j) {
                    int diff = abs((int)pixels[j]-baseline[j]);
                    if (diff) ++changed;
                    if (diff>maxChange) {
                        maxChange = diff;
                        changedX = j/4%width;
                        changedY = j/4/width;
                    }
                }
                changedBytes += changed;
                if (changed>worst) worst = changed;
                variants++;
            }
        }
        size_t metal = dfMetalMetrics().allocatedKiB;
        if (metal > peakMetal) peakMetal = metal;
        if (*dfGLLastError()) {
            fprintf(stderr, "Failed %s tick %d page %d. Metal allocated %zu KiB\n",
                    name,tick,g->page,metal);
            return false;
        }
    }
    if (save && repeatCheck) {
        fixedPictures++;
        fprintf(stderr,"Same tick %d %s, %zu/%d changed frames, %zu differing channels total, max %zu/frame, peak delta %d at %d %d\n",
                tick,name,variants,passes-SettleFrames,changedBytes,worst,maxChange,changedX,changedY);
        if (variants) return false;
    }
    appleDisplay.trace = NULL;
    if (view.page==PLAY && dfHostLayout().screen==DFPlay) {
        // Include optional Gear controls. Their outer rectangles are a
        // stricter test than the rounded hit silhouettes. Don't apply them
        // to the dedicated cart, brake-line or flying interfaces.
        const DFPlayOverlay *overlay=&appleDisplay.overlay;
        for (int i=0;i<overlay->controls;++i) {
            DFPrompt p=overlay->occupied[i];
            fprintf(report,"B\t%d\t%d\t%d\t%d\n",p.x,p.y,p.w,p.h);
        }
    }
    // This is the same point conversion used by the UIKit overlay.
    fprintf(report,"U\t%d\n",appleDisplay.minTap);
    if (!appleDisplay.count && view.page!=PLAY && view.page!=CREATE &&
        view.page!=DRESSING && view.page!=TALK) {
        int delay=automaticTicks(&view);
        if (!delay) {
            fprintf(stderr,"No targets or timed exit on page %d at %s tick %d\n",view.page,name,tick);
            return false;
        }
        fprintf(report,"WAIT\t%d\n",delay);
    }
    int tested = 0, holds = 0;
    for (int k=0; k<appleDisplay.count; k++) {
        TouchRegion *r = &appleDisplay.regions[k];
        fprintf(report,"H\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n",r->x,r->y,r->w,r->h,
                r->target,r->value,r->button,r->name);
        DFMenuItem item;
        if (!dfHostMenuItem(k,&item)) return false;
        double x = item.x+item.w*.5, y = item.y+item.h*.5;
        int pick = dfHostHit(x,y)-1;
        if (pick != k) {
            fprintf(report,"O\t%d\t%d\n",k,pick);
        } else if (r->target == TOUCH_ACTION || r->target == TOUCH_PRESS ||
                   r->target == TOUCH_HOOK || r->target == TOUCH_CRYSTAL) {
            bool board=r->target==TOUCH_HOOK || r->target==TOUCH_CRYSTAL;
            if (!(board ? checkLakeBoard(&view,r,x,y) : checkAction(&view,r,x,y))) {
                fprintf(stderr,"Bad touch at %s tick %d page %d target %d %s\n",name,tick,g->page,k,r->name);
                return false;
            }
            tested++;
            holds += r->target == TOUCH_PRESS;
        }
    }
    DFMetalMetrics m = dfMetalMetrics();
    bool rich = appleDisplay.quality >= 2;
    if (g->page==PLAY || g->page==POT_FLIGHT) {
        int a=stats.renderArea;
        if ((unsigned)a>=AREAS || m.islandSky!=islandSkies[a] ||
            (m.islandSky && (m.skyDraws || m.skyTextures!=((rich || a==KITE_SEA)?2:0)))) {
            fprintf(stderr,"Sky mismatch at %s tick %d area %d sky %u\n",name,tick,a,m.islandSky);
            return false;
        }
        if (m.islandSky) sawIsland[a]=true;
    }
    if (m.islandSky)
        fprintf(report,"K\t%u\t%u\t%d\n",m.islandSky,m.skyTextures,appleDisplay.quality);
    // A room can remain visible behind dialogue or a pause page.
    const DFInterior *activeHall = (unsigned)g->p.area<AREAS ? dfInteriorInfo(g->p.area) : NULL;
    if (m.windowDust && (!activeHall || !activeHall->windows || appleDisplay.quality<2 ||
                         m.windowDust>(appleDisplay.quality>2 ? 248u : 156u))) {
        fprintf(stderr,"Window dust outside a glazed hall at %s tick %d, area %d page %d quality %d count %u\n",
                name,tick,g->p.area,g->page,appleDisplay.quality,m.windowDust);
        return false;
    }
    if (m.impressions>DFPrintCapacity || m.scuffs>DFEffectCapacity || m.scuffs+m.precipitation+m.windowDust>m.particles ||
        ((!rich || (g->page!=PLAY && g->page!=ANGLING)) && (m.impressions || m.scuffs))) {
        fprintf(stderr,"Unexpected ground effects at %s tick %d, cap %d, %u marks, %u particles\n",
                name,tick,appleDisplay.quality,m.impressions,m.scuffs);
        return false;
    }
    if (m.boughs > (DFPlantForms-DFMeadowForms)*DFPlantBatch ||
        m.boughTriangles<36*m.boughs || m.boughTriangles>56*m.boughs ||
        (m.boughs && (!rich || g->p.area!=FIELD))) {
        fprintf(stderr,"Unexpected tree detail at %s tick %d, cap %d, %u sprays, %u triangles\n",
                name,tick,appleDisplay.quality,m.boughs,m.boughTriangles);
        return false;
    }
    if (m.precipitation > DFWeatherCapacity || m.precipitation > m.particles ||
        (!rich && (m.plants || (m.skyTextures && (stats.renderArea!=KITE_SEA || m.skyTextures!=2)) ||
                   m.skyDraws || m.precipitation)) ||
        (m.precipitation && g->page != PLAY && g->page != ANGLING)) {
        fprintf(stderr,"Unexpected weather batch at %s tick %d, cap %d, %u precipitation, %u sprites\n",
                name,tick,appleDisplay.quality,m.precipitation,m.particles);
        return false;
    }
    if ((!strcmp(name,"inTheRain") || !strcmp(name,"snowman")) && g->page == PLAY && g->p.area == FIELD) {
        Weather actual = weatherAt(&g->p);
        if (actual.snow+actual.rain>.4f && rich && (!m.precipitation || !m.skyDraws)) {
            fprintf(stderr,"Missing storm at %s tick %d\n",name,tick);
            return false;
        }
    }
    fprintf(report,"M\t%d\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\t%d\n",
            appleDisplay.sceneWidth,appleDisplay.sceneHeight,
            m.triangles,m.draws,m.uploadBytes,m.residentDraws,m.passes,
            m.shadowSize,m.shadowTriangles,m.shadowDraws,m.localLights,m.particles,
            m.plants,m.plantDraws,m.precipitation,tested,holds,appleDisplay.count);
    if (interiors && !strncmp(name,"room",4)) {
        const DFInterior *h=dfInteriorInfo(g->p.area);
        if (!checkApertures(g->p.area,h)) {
            fprintf(stderr,"Room %d lost a window or light fixture\n",g->p.area);
            return false;
        }
        fprintf(report,"D\t%d\t%d\t%d\t%.3f\t%.3f\n",
                h ? h->textured : 0,h ? h->windows : 0,h ? h->lamps : 0,
                h ? h->roof : 0,h ? h->extent : 0);
        DFRoomShade field=dfActiveRoomShade(g->p.area);
        int floor=field.bytes-field.blockerBytes;
        if (!field.texture || !field.blockers || floor<=0 || field.blockerBytes<=0 ||
            field.bytes>DFRoomFieldLimit || field.bytes%256 ||
            m.floorBytes!=(appleDisplay.quality ? (unsigned)floor : 0u) ||
            m.blockerBytes!=(rich ? (unsigned)field.blockerBytes : 0u)) {
            fprintf(stderr,"Room %d has an invalid visibility field, %u of %d bytes\n",
                    g->p.area,m.floorBytes,field.bytes);
            return false;
        }
        fprintf(report,"V\t%u\t%d\n",m.floorBytes,floor);
        fprintf(report,"WALL\t%u\t%d\n",m.blockerBytes,field.blockerBytes);
    }
    if (m.figureRigs) {
        // Restrict each low-cost batch to the exact room, rig and
        // reduced mesh. The ford can share a view with an ash pack.
        unsigned budget=g->p.area==CRYPT ? 10000 : g->p.area==CHOIR ? 6600 : 0;
        bool carved=m.figureTriangles==m.figureCarvedLinear && m.figureTriangles<=budget;
        bool toy=g->p.area==TRAINING && g->parade.act==BOLT_ACT &&
                 (g->page==PLAYBILL || g->enemy[BOLT].hp>0 || g->enemy[BOLT].fading) &&
                 m.figureRigs==1 && m.figureCarvedLinear==3959 && m.figureTriangles==3959;
        bool compact=!rich && !m.figureRounded && (carved || toy || compactCountry(g,m));
        if ((!rich && !compact) || !m.figureTriangles || m.figureTriangles!=m.figureLinear+4*m.figureRounded ||
            m.figureStoreKiB>16384 || m.figureUploadBytes>m.uploadBytes || m.figureTriangles>m.triangles) {
            fprintf(stderr,"Invalid figure batch at %s tick %d, %u flat + 4 x %u curved, %u total\n",
                    name,tick,m.figureLinear,m.figureRounded,m.figureTriangles);
            return false;
        }
        fprintf(report,"J\t%u\t%u\t%u\t%u\n",m.figureRigs,m.figureTriangles,m.figureStoreKiB,m.figureUploadBytes);
    }
    if (m.impressions || m.scuffs)
        fprintf(report,"G\t%u\t%u\n",m.impressions,m.scuffs);
    if (save) {
        if (!writeFrame(directory,name,pixels,width,height)) return false;
        snapped++;
    }
    // The branches below can render additional panels on private
    // travelers. Probe pilot commands against the exact H rows above.
    static AppleDisplay shown;
    if (audit) shown=appleDisplay;
    if (!checkPuzzles(g)) {
        fprintf(stderr,"Touch play failed at tick %d, marker %s, page %d\n",tick,name,g->page);
        return false;
    }
    if (!checkPlaces(g)) {
        fprintf(stderr,"Map choice failed at tick %d, marker %s\n",tick,name);
        return false;
    }
    if (audit) appleDisplay=shown;
    reviewed++;
    return true;
}

static void recordLens(const Game *g,const char *mode) {
    Weather sky=weatherAt(&g->p);
    fprintf(report,"%s\t%d\t%d\t%.5f\t%.5f\t%.5f\t%.6f\t%.6f\t%.6f\t%.6f\t%d"
                   "\t%d\t%d\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",
            mode,localMinute(&g->p),appleDisplay.quality,eye.x,eye.y,eye.z,yaw,pitch,
            lensScale,day,stats.actors,g->p.weapon,g->p.coat,sky.sun,sky.mist,
            sky.cloud,sky.rain,sky.snow,sky.wind,sky.fog,sky.rumble,sky.lying,sky.bow);
}

// Path, threshold, roof and evening views of the same traveler and
// village. These are review cameras on isolated copies, never a way
// of moving the pilot or writing to its save. The named marker is
// still captured with the actual player camera.
static bool reviewHouses(const Game *g, int tick) {
    if (g->page!=PLAY || g->p.area!=FIELD || g->p.riding || g->cart.active ||
        g->line.active || !shots || !getenv("REVIEW_SCENE_ONLY") ||
        strcmp(getenv("REVIEW_SCENE_ONLY"),"1")) {
        fprintf(stderr,"REVIEW_HOUSES expects a clean on-foot Hearthvale marker.\n");
        return false;
    }
    static const struct {
        const char *name;
        float across,forward,height,target;
        int hour;
    } poses[]={
        {"threshold",-.42f,3.644f,1.573f,1.589f,9},
        {"lane",3.63f,6.121f,1.622f,2.596f,9},
        {"ridge",-4.21f,5.732f,8.643f,3.984f,9},
        {"lamp",1.483f,3.638f,1.588f,1.723f,22},
        {"armed",.54f,2.713f,1.683f,1.576f,9}
    };
    static Game photo;
    int count=0;
    for (int i=0;i<nhouses;++i) for (int n=0;n<COUNT(poses)+(i==COTTAGE_HOUSE ? 2*SNUG_COLORS : 0);++n)
    @autoreleasepool {
        int extra=n-COUNT(poses), j=extra<0 ? n : extra%2;
        photo=*g;
        House b=houses[i];
        float dx=poses[j].across, dz=poses[j].forward;
        // Take the other approach where the default lens would be in
        // a pine, a boulder or the roof of the next house.
        if (j==1 && i>=6) { dx=-2.8f; dz=4.94f; }
        if (j==1 && i==8) { dx=-.34f; dz=4.15f; }
        if (j==2 && (i==4 || i>=7)) { dx=3.97f; dz=4.52f; }
        if (j==3 && i==4) dx=-dx;
        float h=ground(b.x,b.z);
        int time=(poses[j].hour-6)*60*MINUTE_TICKS;
        passTime(&photo.p,(time+DAY_TICKS-photo.p.clock)%DAY_TICKS);
        if (localMinute(&photo.p)!=poses[j].hour*60) return false;
        // Rotate through the six purchased paints, with and without
        // the porch, on copies only. Keep the real weapon on the last
        // street-level angle and use a close camera for the other views.
        if (extra>=0) {
            unsigned bit=CHOICES+3*FRONT_DOOR;
            photo.p.snug=(photo.p.snug & ~(7u<<bit)) | (unsigned)(extra/2)<<bit;
            photo.p.cottage&=~((1u<<WORK_BOXES)|(1u<<WORK_PORCH));
            if (extra%2) photo.p.cottage|=(1u<<WORK_BOXES)|(1u<<WORK_PORCH);
            if (snugColor(&photo.p,FRONT_DOOR)!=extra/2 || built(&photo.p,WORK_PORCH)!=extra%2)
                return false;
        }
        photo.opt.firstPerson=j==4;
        photo.p.x=b.x+dx;
        photo.p.z=b.z-b.d-dz;
        photo.p.yaw=atan2f(-dx,dz+(j==2 ? b.d : 0));
        photo.y=0;
        photo.face=photo.p.yaw;
        photo.pitch=atan2f(poses[j].height-poses[j].target,hypotf(dx,dz+(j==2 ? b.d : 0)));
        photo.view=(Camera){.x=photo.p.x,.y=h+poses[j].height,.z=photo.p.z,.pitch=photo.pitch};
        char name[48];
        if (extra>=0) snprintf(name,sizeof name,"house-%d-paint%d-%s",i,extra/2,extra%2 ? "porch" : "bare");
        else snprintf(name,sizeof name,"house-%d-%s",i,poses[j].name);
        ++count;
        if (!show(&photo,tick,name,true)) return false;
        recordLens(&photo,"HOUSE");
    }
    printf("PASS %d Hearthvale views on review copies at tick %d\n",count,tick);
    return true;
}

// The live return frame includes the whole doorway. Two inspection
// lenses on copies of that same tick catch an open rim, paper-thin
// leaves or flowers coming through the wall when seen from above.
static bool reviewPlanter(const Game *g,int tick) {
    int a=g->p.area;
    if (a!=SWEET_SHOP && a!=TOR_ROOM && a!=CAT_HOTEL) return true;
    if (!getenv("REVIEW_SCENE_ONLY")) return false;
    static Game photo;
    for (int high=0;high<2;high++) @autoreleasepool {
        photo=*g;
        float dx=high ? -.73f : .58f, dz=high ? 1.08f : 1.63f, y=high ? 2.14f : 1.06f;
        photo.opt.firstPerson=0;
        photo.p.yaw=atan2f(-dx,-dz);
        photo.pitch=atan2f(y-.669f,hypotf(dx,dz));
        photo.view=(Camera){.x=-1.55f+dx,.y=y,.z=.5f-places[a].depth+dz,.pitch=photo.pitch};
        char name[48];
        snprintf(name,sizeof name,"house-%s-%d",high ? "rim" : "pot",a);
        if (!show(&photo,tick,name,true)) return false;
        recordLens(&photo,"HOUSE");
    }
    return true;
}

static bool captureMarker(const char *name) {
    if (!shots || !selection || !*selection) return shots;
    for (const char *p = selection; *p;) {
        size_t len = strcspn(p,",");
        if (len == strlen(name) && !strncmp(name,p,len)) return true;
        p += len;
        if (*p) p++;
    }
    return false;
}

static int nextMarker(FILE *index, Marker *mark) {
    int n = fscanf(index,"%127[a-zA-Z0-9_] %d %f %f %d %d ",
                   mark->name,&mark->index,&mark->x,&mark->z,&mark->area,&mark->page);
    if (n == EOF && feof(index)) return 0;
    if (n != 6 || mark->index < 0) return -1;
    return 1;
}

// Optional capture around one actual marker. The shell supplies pipes
// for BGRA frames and measurements. Encoder backpressure cannot change
// the simulation, and only the untouched pilot game reaches verifyRun.
static struct {
    FILE *stream, *measure, *actors, *shots, *warden, *wolves, *walk;
    bool eyes, steady, sceneOnly, threads, sailback, rime, unlit, shades, coldShades, dropped;
    int first, warm, stop, stride, subframes, written;
    unsigned char *picture[2];
} motion;
static bool beginMotion(FILE *index) {
    dfMotionReset();
    const char *spec = getenv("REVIEW_MOTION");
    if (!spec) return true;
    char label[128], extra;
    int before, after, hz;
    if (sscanf(spec,"%127[a-zA-Z0-9_],%d,%d,%d%c",label,&before,&after,&hz,&extra)!=4 ||
        before<0 || after<=0 || before>36000 || after>36000 || (hz!=30 && hz!=60 && hz!=120))
        return false;
    Marker m;
    int rc, found = 0, anchor = 0;
    while ((rc=nextMarker(index,&m))>0)
        if (!strcmp(m.name,label)) {
            if (m.index > (INT_MAX-72004)/2) return false;
            anchor = (m.index+1)*2;
            ++found;
        }
    rewind(index);
    if (rc<0 || found!=1 || anchor<=before) {
        fprintf(stderr,"Need a unique marker and enough recorded ticks before %s\n",label);
        return false;
    }
    // Give streaming cells and gait history time to settle at the requested cadence.
    // Zero preserves a cold jump from the previous marker for diagnostics.
    const char *warm = getenv("REVIEW_WARMUP");
    motion.warm = 30;
    if (warm && (sscanf(warm,"%d%c",&motion.warm,&extra)!=1 || motion.warm<0 || motion.warm>3600))
        return false;
    motion.first = anchor-before;
    if (motion.warm>=motion.first) motion.warm=motion.first-1;
    motion.stop = anchor+after;
    // At 30 Hz still simulate and advance animation on every tick.
    // Sample the first requested tick and every other tick thereafter.
    motion.stride = hz==30 ? 2 : 1;
    motion.subframes = hz*motion.stride/60;
    motion.stream = fdopen(3,"wb");
    motion.measure = fdopen(4,"w");
    const char *lens=getenv("REVIEW_FIRST_PERSON");
    if (lens && strcmp(lens,"1") && strcmp(lens,"0")) return false;
    motion.eyes=lens && *lens=='1';
    const char *steady=getenv("REVIEW_STEADY");
    if (steady && strcmp(steady,"0") && strcmp(steady,"1")) return false;
    motion.steady=steady && *steady=='1';
    const char *stick=getenv("REVIEW_STICK");
    if (stick && strcmp(stick,"left") && strcmp(stick,"right")) return false;
    appleDisplay.overlay.movementRight=stick && !strcmp(stick,"right");
    if (stick || steady)
        printf("Camera test, movement %s, steady %d, first person %d\n",
               appleDisplay.overlay.movementRight ? "right" : "left",motion.steady,motion.eyes);
    const char *clean=getenv("REVIEW_SCENE_ONLY");
    if (clean && strcmp(clean,"0") && strcmp(clean,"1")) return false;
    motion.sceneOnly=clean && *clean=='1';
    if (motion.sceneOnly) puts("Scene only during play, flight and airborne letters. HUD logic and interaction regions remain active.");
    const char *hollow=getenv("REVIEW_HOLLOW");
    if (hollow) {
        if (!motion.sceneOnly || motion.eyes || getenv("REVIEW_SIGNAL") || getenv("REVIEW_WALK") ||
            getenv("REVIEW_GUEST_VIEW") || getenv("REVIEW_HOUNDS") || getenv("REVIEW_RIME") ||
            getenv("REVIEW_ROWAN") || getenv("REVIEW_SAILBACK")) return false;
        const char *names[]={"front","rear","side","left"};
        for (int i=0;i<COUNT(names);i++)
            if (!strcmp(hollow,names[i])) appleDisplay.hollowView=DFSignalFront+i;
        if (!appleDisplay.hollowView) return false;
        printf("Hollow review, fixed %s bearing, host only\n",hollow);
    }
    const char *signal=getenv("REVIEW_SIGNAL");
    if (signal) {
        if (getenv("REVIEW_HOUNDS") || getenv("REVIEW_GUEST_VIEW") || getenv("REVIEW_WALK") ||
            getenv("REVIEW_RIME") || getenv("REVIEW_ROWAN") || getenv("REVIEW_SAILBACK")) return false;
        const char *subjects[]={"imp","glass","peal","chime"};
        const int ids[]={CACHE_STONE,WOOD_MOTH,PEAL,CHIME_KITE};
        const char *views[]={"front","rear","side","left"};
        if (!strcmp(signal,"play") || !strcmp(signal,"wings")) {
            appleDisplay.signalView=DFSignalPlay;
            appleDisplay.signalFoe=!strcmp(signal,"play") ? CACHE_STONE : WOOD_MOTH;
        }
        for (int i=0;i<COUNT(ids);i++) for (int k=0;k<COUNT(views);k++) {
            char name[32];
            snprintf(name,sizeof name,"%s-%s",subjects[i],views[k]);
            if (!strcmp(signal,name)) {
                appleDisplay.signalFoe=ids[i];
                appleDisplay.signalView=DFSignalFront+k;
            }
        }
        if (!appleDisplay.signalView || (motion.eyes && appleDisplay.signalView!=DFSignalPlay)) return false;
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        if (appleDisplay.signalFoe!=CACHE_STONE) {
            fputs("frame,tick,id,wind,wait,stun,attacks,fading,faces,coverage,charge,kick,drift,heading,"
                  "slope,opening,aim,clearance0,clearance1,length0,length1,origin_x,origin_y,origin_z,core_x,core_y,core_z,head_x,head_y,head_z,"
                  "tail_x,tail_y,tail_z",motion.walk);
            const char *points[]={"fore","wrist","wing","cape","heel","lower","feeler","leg","silk"};
            for (int i=0;i<2;i++) for (int j=0;j<COUNT(points);j++)
                fprintf(motion.walk,",%s%d_x,%s%d_y,%s%d_z",points[j],i,points[j],i,points[j],i);
        } else {
            fputs("frame,tick,id,wind,wait,stun,attacks,fading,faces,coverage,lift,impact,stagger,weight,heading,"
                  "root_x,root_y,root_z,spark_x,spark_y,spark_z",motion.walk);
            const char *points[]={"eye","hip","knee","ankle","heel","toe","shoulder","elbow","fist","shoot"};
            for (int i=0;i<2;i++) {
                fprintf(motion.walk,",contact%d,step%d",i,i);
                for (int j=0;j<COUNT(points);j++)
                    fprintf(motion.walk,",%s%d_x,%s%d_y,%s%d_z",points[j],i,points[j],i,points[j],i);
            }
        }
        fputc('\n',motion.walk);
    }
    const char *hound=getenv("REVIEW_HOUNDS");
    if (hound) {
        const char *views[]={"play","profile","front","rear","side"};
        for (int k=0;k<COUNT(views);k++) if (!strcmp(hound,views[k])) appleDisplay.houndView=k+1;
        if (!appleDisplay.houndView || getenv("REVIEW_GUEST_VIEW") || getenv("REVIEW_WALK") ||
            (motion.eyes && appleDisplay.houndView!=DFHoundPlay)) return false;
    }
    const char *guest=getenv("REVIEW_GUEST_VIEW");
    const char *reins=getenv("REVIEW_ROWAN");
    dfReinsView=0;
    if (reins) {
        const char *views[]={"play","side","front","rear","close"};
        for (int k=0;k<COUNT(views);k++) if (!strcmp(reins,views[k])) dfReinsView=k+1;
        if (!dfReinsView || guest || hound || getenv("REVIEW_WALK") ||
            getenv("REVIEW_SAILBACK") || getenv("REVIEW_RIME") || motion.eyes) return false;
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        fputs("frame,tick,age,riding,held,faces,effort,speed,phase,y,land,blink,splits,sun_sign",motion.walk);
        for (int k=0;k<4;k++) fprintf(motion.walk,",gap%d,seam%d,floor%d",k,k,k);
        const char *names[]={"chest","saddle","withers","nose","tail","ear0","ear1","stifle0","stifle1",
                            "socket0","socket1","socket2","socket3","knee0","knee1","knee2","knee3",
                            "ankle0","ankle1","ankle2","ankle3","foot0","foot1","foot2","foot3",
                            "toe0","toe1","toe2","toe3","waist","rider_knee0","rider_knee1","boot0","boot1",
                            "hand0","hand1","hem0","hem1","dock","tuft","tip","pin0","pin1",
                            "bell0","bell1","stud0","stud1","grip0","grip1","stirrup0","stirrup1",
                            "seal","scroll","tailcoat0","tailcoat1","clasp0","clasp1"};
        for (int j=0;j<COUNT(names);j++)
            fprintf(motion.walk,",%s_x,%s_y,%s_z",names[j],names[j],names[j]);
        fputs(",post,slack0,slack1,catch0,catch1,heel_gap0,heel_gap1\n",motion.walk);
    } else if (getenv("REVIEW_RIME")) {
        if (guest || hound || getenv("REVIEW_WALK") || getenv("REVIEW_SAILBACK") || motion.eyes) return false;
        motion.rime=true;
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        fputs("frame,tick,faces,beat,speed,climb,tuck",motion.walk);
        const char *legs[]={"hip","knee","ankle","foot","claw"};
        const char *sails[]={"shoulder","elbow","wrist","tip","primary","fan"};
        for (int i=0;i<4;i++) for (int j=0;j<COUNT(legs);j++)
            fprintf(motion.walk,",%s%d_x,%s%d_y,%s%d_z",legs[j],i,legs[j],i,legs[j],i);
        for (int i=0;i<2;i++) for (int j=0;j<COUNT(sails);j++)
            fprintf(motion.walk,",%s%d_x,%s%d_y,%s%d_z",sails[j],i,sails[j],i,sails[j],i);
        const char *seat[]={"tail","pad","waist","rider_hip0","rider_hip1","rider_knee0","rider_knee1",
                            "shin0","shin1","boot0","boot1","stirrup0","stirrup1","grip0","grip1",
                            "hand0","hand1","socket0","socket1","hem0","hem1"};
        for (int j=0;j<COUNT(seat);j++)
            fprintf(motion.walk,",%s_x,%s_y,%s_z",seat[j],seat[j],seat[j]);
        fputs(",slack0,slack1,catch0,catch1,splits,outfit,boost,pressure\n",motion.walk);
    } else if (getenv("REVIEW_SAILBACK")) {
        if (guest || getenv("REVIEW_WALK")) return false;
        motion.sailback=true;
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        fputs("frame,tick,age,faces,sail_faces,blink,jaw,fold,splits",motion.walk);
        for (int j=0;j<4;j++) fprintf(motion.walk,",contact%d,gap%d",j,j);
        const char *names[]={"muzzle","tail","elbow0","elbow1","wrist0","wrist1",
                             "knee0","knee1","knee2","knee3","foot0","foot1","foot2","foot3",
                             "clasp0","clasp1","hem0","hem1"};
        for (int j=0;j<COUNT(names);j++)
            fprintf(motion.walk,",%s_x,%s_y,%s_z",names[j],names[j],names[j]);
        fputc('\n',motion.walk);
    } else if (guest) {
        if (getenv("REVIEW_WALK") || motion.eyes) return false;
        const char *views[]={"front","left","right","back","field"};
        for (int k=0;k<COUNT(views);k++) if (!strcmp(guest,views[k])) appleDisplay.guestView=k+1;
        if (!appleDisplay.guestView) return false;
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        fprintf(motion.walk,"frame,tick,habit,weight,open,detailed,lift0,lift1");
        const char *names[]={"shoulder","elbow","forearm","wrist","knuckle","finger","palm",
                             "sleeve","cuff","across","along","eye","waist",
                             "hip0","knee0","shin0","boot0","heel0","ball0","toe0",
                             "hip1","knee1","shin1","boot1","heel1","ball1","toe1"};
        for (int j=0;j<COUNT(names);j++)
            fprintf(motion.walk,",%s_x,%s_y,%s_z",names[j],names[j],names[j]);
        fputs(",heel0_y0,ball0_y0,toe0_y0,heel1_y0,ball1_y0,toe1_y0\n",motion.walk);
    } else if (getenv("REVIEW_WALK")) {
        motion.threads=getenv("REVIEW_THREADS")!=NULL;
        const char *angle=getenv("REVIEW_WALK_VIEW");
        if (angle) {
            const char *views[]={"rear","right","front","left","shoulder","profile"};
            for (int k=0;k<COUNT(views);k++) if (!strcmp(angle,views[k])) appleDisplay.walkView=k+1;
            if (!appleDisplay.walkView || motion.eyes) return false;
        }
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        fprintf(motion.walk,"frame,tick,leg,airborne,seated,height,breadth,speed,phase,dir,"
                "grade_x,grade_z,pivot,land,plant,lift,pitch,turn,heel_y0,ball_y0,toe_y0");
        const char *names[]={"waist","hip","knee","shin","ankle","heel","ball","toe",
                             "shoulder","elbow","wrist"};
        for (int j=0;j<COUNT(names);j++)
            fprintf(motion.walk,",%s_x,%s_y,%s_z",names[j],names[j],names[j]);
        if (motion.threads) {
            fputs(",splits",motion.walk);
            const char *extra[]={"hem","local_hem","clasp","tip","local_tip","middle","local_middle"};
            for (int j=0;j<COUNT(extra);j++)
                fprintf(motion.walk,",%s_x,%s_y,%s_z",extra[j],extra[j],extra[j]);
        }
        fputc('\n',motion.walk);
    }
    const char *unlit=getenv("REVIEW_UNLIT");
    motion.unlit=unlit!=NULL;
    if (motion.unlit) {
        if (motion.walk || hollow || hound) return false;
        if (strcmp(unlit,"1")) {
            // Observe a single resident along a fixed bearing. Leave
            // combat, navigation and the recorded camera alone.
            if (!motion.sceneOnly || motion.eyes) return false;
            const char *views[]={"front","rear","side","left"};
            for (int i=DEEP_FOES;i<DEEP_END;i++) for (int k=0;k<COUNT(views);k++) {
                char name[32];
                snprintf(name,sizeof name,"%d-%s",i,views[k]);
                if (!strcmp(name,unlit)) {
                    appleDisplay.signalFoe=i;
                    appleDisplay.signalView=DFSignalFront+k;
                }
            }
            if (!appleDisplay.signalView) return false;
        }
        motion.walk=fdopen(9,"w");
        if (!motion.walk) return false;
        const char *shades=getenv("REVIEW_SHADES");
        motion.shades=shades!=NULL;
        motion.coldShades=shades && !strcmp(shades,"restart");
        if (motion.shades)
            fputs("frame,tick,id,hp,wind,wait,wave,attacks,fade,split,faces,state,pose,flash,shown,lit,"
                  "gather,x,z,at_x,at_z,yaw,heading,back,focus,health,live,impact,announced,dropped\n",motion.walk);
        else fputs("frame,tick,id,cap,curious,faces,windup,wait,attacks,stagger,fade,"
              "x,z,speed,heading,wind,release,lift,ground,other_ground,gap,back,low,heel,rim,warning,glow,broken,"
              "foot_x,foot_y,foot_z,other_x,other_y,other_z,hinge_x,hinge_y,hinge_z,"
              "tip_x,tip_y,tip_z\n",motion.walk);
    }
    if (hound || getenv("REVIEW_WOLVES")) {
        motion.wolves=fdopen(8,"w");
        if (!motion.wolves) return false;
        fprintf(motion.wolves,"frame,tick,page,id,triangles,crest,attacks,windup,pounce,retreat,scale,yaw,"
                "phase,drive,trot,bound,leap,wind,lie,sit,awake,joy,blink,chin_floor,tail_floor");
        const char *body[]={"root","neck","nose","chin","tail","eye0","eye1","ear0","ear1"};
        for (int i=0;i<COUNT(body);i++)
            fprintf(motion.wolves,",%s_x,%s_y,%s_z",body[i],body[i],body[i]);
        for (int i=0;i<4;i++) {
            fprintf(motion.wolves,",lift%d,ground%d,toe_floor%d",i,i,i);
            const char *leg[]={"socket","hip","knee","hock","ankle","pad","toe"};
            for (int k=0;k<COUNT(leg);k++)
                fprintf(motion.wolves,",%s%d_x,%s%d_y,%s%d_z",leg[k],i,leg[k],i,leg[k],i);
        }
        fputs(",rush,stun,spring,fold,impact,key_angle,jaw_closed,sparks\n",motion.wolves);
    }
    if (getenv("REVIEW_WARDEN")) {
        motion.warden=fdopen(7,"w");
        if (!motion.warden) return false;
        fprintf(motion.warden,"frame,tick,page,turn,dir,guard,blocked,missed,land,age,lift,talk,"
                "triangles,eyes,voice,brow_x,brow_y,brow_z,lip_x,lip_y,lip_z,reed_x,reed_y,reed_z,"
                "cup_x,cup_y,cup_z,rim_x,rim_y,rim_z,shoulder0_x,shoulder0_y,shoulder0_z,"
                "elbow0_x,elbow0_y,elbow0_z,hand0_x,hand0_y,hand0_z,shoulder1_x,shoulder1_y,shoulder1_z,"
                "elbow1_x,elbow1_y,elbow1_z,hand1_x,hand1_y,hand1_z,shaft_x,shaft_y,shaft_z,"
                "tip_x,tip_y,tip_z,loan_x,loan_y,loan_z,spare_x,spare_y,spare_z\n");
    }
    if (getenv("REVIEW_SHOTS")) {
        motion.shots=fdopen(6,"w");
        if (!motion.shots) return false;
        fprintf(motion.shots,"frame,tick,slot,owner,weapon,reflected,hops,home,charged,pierce,damage,free,"
                "x,y,z,dx,gradient,dz,left,origin_x,origin_z,drawn,"
                "tip_x,tip_y,tip_z,tail_x,tail_y,tail_z,sim_x,sim_y,sim_z,sim_left\n");
    }
    if (getenv("REVIEW_ACTORS")) {
        motion.actors=fdopen(5,"w");
        if (!motion.actors) return false;
        fprintf(motion.actors,"frame,tick,id,kind,wind,wait,stun,pulse,attacks,wave,fading,triangles,lit,"
            "raise,drop,shield,ring,summon,helm_x,helm_y,helm_z,hand_x,hand_y,hand_z,tip_x,tip_y,tip_z,"
            "grip_x,grip_y,grip_z,bell_x,bell_y,bell_z,at_x,at_y,at_z,speed,yaw,scale,"
            "hip0_x,hip0_y,hip0_z,knee0_x,knee0_y,knee0_z,ankle0_x,ankle0_y,ankle0_z,"
            "heel0_x,heel0_y,heel0_z,toe0_x,toe0_y,toe0_z,"
            "shoulder0_x,shoulder0_y,shoulder0_z,elbow0_x,elbow0_y,elbow0_z,"
            "hip1_x,hip1_y,hip1_z,knee1_x,knee1_y,knee1_z,ankle1_x,ankle1_y,ankle1_z,"
            "heel1_x,heel1_y,heel1_z,toe1_x,toe1_y,toe1_z,"
            "shoulder1_x,shoulder1_y,shoulder1_z,elbow1_x,elbow1_y,elbow1_z\n");
    }
    for (int k=0; k<2; ++k)
        motion.picture[k] = malloc((size_t)width*height*4);
    if (!motion.stream || !motion.measure || !motion.picture[0] || !motion.picture[1]) return false;
    fprintf(motion.measure,"frame,tick,phase,page,area,pose,x,z,eye_x,eye_y,eye_z,yaw,pitch,triangles,plants,precipitation,gpu_ms,changed_pixels,mean_rgb_delta,moving,town,close,horizon,actors,particles,still_bytes,cell_loads,shadow_triangles,impressions,scuffs,crossing_triangles,crossing_faces,"
            "character,tool,form,attack,strike,guard,fold,tension,recover,dodge,"
            "left_x,left_y,left_z,right_x,right_y,right_z,head_x,head_y,head_z,facing,aim,contact,stride,air,struck,arrows,charged,through,"
            "mount,seat_x,seat_y,seat_z,port_x,port_y,port_z,starboard_x,starboard_y,starboard_z,"
            "root_x,root_y,root_z,roll,tilt,flap,loop,mail,stage_age,spin,keepsake,reveal,"
            "hair_style,hair_corners,hair_fixed,hair_tips,hair_x,hair_y,hair_z,hair_peak,"
            "brass,gear,iris,stroke,lift,blow,core,wind,pulse,attacks,fist0_x,fist0_y,fist0_z,fist1_x,fist1_y,fist1_z,arm,aside,lens_x,lens_y,lens_z,lens_pitch,row_loads,row_backlog,"
            "first_person,lens_scale,grip_kind,grip_visor,grip_guard,grip_age,draw,nocked,blade,"
            "hand_x,hand_y,hand_z,bow_x,bow_y,bow_z,point_x,point_y,point_z,reflection,hit_foe,hit_time,"
            "maul,azure,note,support_x,support_y,support_z,skirt_x,skirt_y,skirt_z,shoe_height,bell_x,bell_z,"
            "voyage,wing_age,wing_beat,wing_fold,glance,look_tilt,disk_brace,disk_x,disk_y,disk_z,"
            "rimX_x,rimX_y,rimX_z,rimY_x,rimY_y,rimY_z,focus,eligible,sight,sight_x,sight_y,sight_z,"
            "tree_calls,tree_faces,tree_overflow,boughs,"
            "river,claimed,coins,tea,xp,lid,lip_x,lip_y,lip_z,chest_faces,offered,"
            "door_left,door_target,door_offered,draught_stun,door_faces,door_coverage,door_angle,"
            "pivot_x,pivot_y,pivot_z,knob_x,knob_y,knob_z,"
            "harrow_hp,harrow_fade,harrow_drive,harrow_stun,harrow_pulse,harrow_wind,harrow_wave,"
            "harrow_ice,harrow_walk,harrow_x,harrow_z,harrow_yaw,harrow_aim,"
            "plow_faces,plow_heading,plow_rest,rim_a,rim_b,axle_x,axle_y,axle_z,"
            "hub_a_x,hub_a_y,hub_a_z,hub_b_x,hub_b_y,hub_b_z,pin_a_x,pin_a_y,pin_a_z,pin_b_x,pin_b_y,pin_b_z,"
            "tine_x,tine_y,tine_z,brim_x,brim_y,brim_z,hay_west,hay_east,hay_north,"
            "find_dialog,find_paid,find_open,find_honey,find_glass,find_cordial,find_faces,find_edge_x,find_edge_y,find_edge_z,"
            "pump_hp,pump_return,pump_state,pump_attacks,pump_pulse,pump_move,pump_wind,pump_length,pump_wait,pump_wave,"
            "pump_stun,pump_steady,pump_chill,pump_flash,pump_walk,pump_speed,pump_x,pump_z,pump_yaw,pump_aim,"
            "pump_faces,pump_pail,pump_heading,pump_stroke,pump_tilt,pump_dry,pump_sleep,"
            "pump_flow,pump_tip,pump_water,pump_spill,pump_bottom,pump_shadow_x,pump_shadow_z,"
            "pump_shoe_x,pump_shoe_y,pump_shoe_z,pump_sleeve_x,pump_sleeve_y,pump_sleeve_z,"
            "pump_cap_x,pump_cap_y,pump_cap_z,pump_pivot_x,pump_pivot_y,pump_pivot_z,"
            "pump_grip_x,pump_grip_y,pump_grip_z,pump_mouth_x,pump_mouth_y,pump_mouth_z,"
            "pump_lip_x,pump_lip_y,pump_lip_z\n");
    return true;
}

// Keep the pilot's preferences, pitch, missile gradients and saves intact.
// This optional view uses the ordinary first-person camera on a separate
// picture at each fixed step, with its own warm-up and aim history.
static Game eyes;
static void alternateCamera(const Game *g, bool cut) {
    Camera before=eyes.view;
    cut |= eyes.p.area!=g->p.area || eyes.page!=PLAY;
    eyes=*g;
    eyes.opt.firstPerson=motion.eyes;
    if (motion.steady) eyes.opt.steady=1;
    if (!cut) eyes.view=before;
    if (eyes.page==PLAY) updateCamera(&eyes,cut);
}

static float missileY(int area,const Missile *b) {
    return surface(area,b->x,b->z)+MISSILE_HEIGHT+b->rise;
}
static void captureShots(const Game *view,const Game *g,int tick) {
    if (!motion.shots) return;
    for (int i=0;i<PROJECTILES;++i) {
        const Missile *b=view->fight.shots+i,*s=g->fight.shots+i;
        const DFShotTrace *p=appleDisplay.shots+i;
        if (b->left<=0 && s->left<=0 && !p->drawn) continue;
        V tip=p->tip,tail=p->tail;
        fprintf(motion.shots,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
                "%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%d,"
                "%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f\n",
                motion.written,tick,i,b->owner,b->weapon,b->reflected,b->hops,b->home,
                b->charged,b->pierce,b->damage,b->freeFlight,b->x,missileY(view->p.area,b),b->z,
                b->dx,b->gradient,b->dz,b->left,b->origin.x,b->origin.z,p->drawn,
                tip.x,tip.y,tip.z,tail.x,tail.y,tail.z,
                s->x,missileY(g->p.area,s),s->z,s->left);
    }
}

static void saveJoint(FILE *stream,V v) {
    fprintf(stream,",%.6f,%.6f,%.6f",v.x,v.y,v.z);
}

static void saveFlare(FILE *stream,const Game *g,int tick) {
    if (g->page==PLAYBILL) return;
    const int ids[]={WOOD_MOTH,PEAL,CHIME_KITE};
    for (int n=0;n<COUNT(ids);n++) {
        const DFFlareTrace *p=dfFlareTrace+n;
        int id=ids[n];
        const Enemy *e=g->enemy+id;
        if (!p->faces || g->p.area!=encounters[id].area) continue;
        fprintf(stream,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                motion.written,tick,id,e->wind,e->wait,e->stun,e->attacks,e->fading,p->faces,p->coverage,
                p->charge,p->kick,p->drift,p->heading,p->slope,p->opening,e->aim);
        fprintf(stream,",%.6f,%.6f,%.6f,%.6f",p->clearance[0],p->clearance[1],p->length[0],p->length[1]);
        saveJoint(stream,(V){e->x,surface(g->p.area,e->x,e->z)+MISSILE_HEIGHT,e->z});
        saveJoint(stream,p->core);
        saveJoint(stream,p->head);
        saveJoint(stream,p->tail);
        for (int i=0;i<2;i++) {
            V points[]={p->fore[i],p->wrist[i],p->wing[i],p->cape[i],p->heel[i],
                        p->lower[i],p->feeler[i],p->leg[i],p->silk[i]};
            for (int j=0;j<COUNT(points);j++) saveJoint(stream,points[j]);
        }
        fputc('\n',stream);
    }
}

static void captureUnlit(const Game *g,int tick) {
    FILE *stream=motion.walk;
    if (g->p.area!=UNLIT_ROOMS) return;
    for (int id=DEEP_FOES;id<DEEP_END;id++) {
        const Enemy *e=g->enemy+id;
        if (motion.shades) {
            if (id<BIG_DIM_FOE || id>=CURIOUS_FOES) continue;
            const DFDimTrace *a=&dfDimTrace[id-BIG_DIM_FOE];
            if (!a->faces && !a->health) continue;
            int announced=0;
            if (a->health && sscanf(appleDisplay.objective,"The Big Dim, %d%% health",&announced)!=1)
                announced=-1;
            fprintf(stream,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%d,%d,%d,%d,%d,%d\n",
                    motion.written,tick,id,e->hp,e->wind,e->wait,e->wave,e->attacks,e->fading,
                    g->enemy[BIG_DIM_FOE].toy,a->faces,e->state,a->state,e->flash,a->flash,a->lit,a->gather,
                    g->p.x,g->p.z,e->x,e->z,e->yaw,a->heading,appleDisplay.poseBack,
                    frameOpponent(g),a->health,a->live,a->impact,announced,motion.dropped);
            continue;
        }
        const DFUnlitTrace *p=&dfUnlitTrace[id-DEEP_FOES];
        if (!p->faces) continue;
        fprintf(stream,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                motion.written,tick,id,encounters[id].kind==SNUFFER,id>=CURIOUS_FOES,
                p->faces,e->wind,e->wait,e->attacks,e->stagger,e->fading,
                e->x,e->z,e->speed,p->heading,p->wind,p->release,p->lift,
                surface(g->p.area,p->foot.x,p->foot.z),surface(g->p.area,p->other.x,p->other.z),
                p->gap,appleDisplay.poseBack);
        fprintf(stream,",%.6f,%.6f,%.6f",p->low,p->heel,p->rim);
        fprintf(stream,",%d,%d,%d",p->warning,g->fight.glow,g->fight.broken);
        saveJoint(stream,p->foot);
        saveJoint(stream,p->other);
        saveJoint(stream,p->hinge);
        saveJoint(stream,p->tip);
        fputc('\n',stream);
    }
}

static void captureWalk(const Game *g,int tick,const DFHairTrace *hair) {
    if (motion.unlit) return captureUnlit(g,tick);
    FILE *stream=motion.walk;
    if (!stream) return;
    if (appleDisplay.signalView) {
        if (appleDisplay.signalFoe!=CACHE_STONE) {
            saveFlare(stream,g,tick);
            return;
        }
        const DFPatrolTrace *p=&dfMillTrace;
        const Enemy *e=g->enemy+CACHE_STONE;
        if (!p->faces || g->p.area!=FIELD) return;
        fprintf(stream,"%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%.6f,%.6f,%.6f,%.6f,%.6f",
                motion.written,tick,CACHE_STONE,e->wind,e->wait,e->stun,e->attacks,e->fading,
                p->faces,p->coverage,p->wind,p->impact,p->stagger,p->weight,p->heading);
        saveJoint(stream,p->root);
        saveJoint(stream,p->spark);
        for (int i=0;i<2;i++) {
            fprintf(stream,",%.6f,%.6f",p->contact[i],p->lift[i]);
            V points[]={p->eye[i],p->hip[i],p->knee[i],p->ankle[i],p->heel[i],p->toe[i],
                        p->shoulder[i],p->elbow[i],p->fist[i],p->shoot[i]};
            for (int j=0;j<COUNT(points);j++) saveJoint(stream,points[j]);
        }
        fputc('\n',stream);
        return;
    }
    if (dfReinsView) {
        const DFRowanTrace *p=&dfRowanTrace;
        const DFWalkTrace *w=&appleDisplay.walk;
        fprintf(stream,"%d,%d,%.4f,%d,%u,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d",
                motion.written,tick,renderPose(g),g->p.riding,p->held,p->faces,
                g->stride,g->gait.speed,g->walk,g->y,g->gait.landing-appleDisplay.landBack,p->blink,w->clothSplits);
        fprintf(stream,",%d",p->sign);
        for (int k=0;k<4;k++) fprintf(stream,",%.6f,%.6f,%.6f",p->gap[k],p->seam[k],
            p->faces ? p->foot[k].y-renderedFloor(g->p.area,p->foot[k].x,p->foot[k].z) : 0);
        V joints[]={p->chest,p->saddle,p->withers,p->muzzle,p->tail,p->ears[0],p->ears[1],
                    p->stifle[0],p->stifle[1],p->shoulder[0],p->shoulder[1],p->shoulder[2],p->shoulder[3],
                    p->knee[0],p->knee[1],p->knee[2],p->knee[3],
                    p->ankle[0],p->ankle[1],p->ankle[2],p->ankle[3],
                    p->foot[0],p->foot[1],p->foot[2],p->foot[3],p->toe[0],p->toe[1],p->toe[2],p->toe[3],
                    w->waist,w->leg[0].knee,w->leg[1].knee,w->leg[0].ankle,w->leg[1].ankle,
                    appleDisplay.pose.left,appleDisplay.pose.right,w->localHem[0],w->localHem[1],
                    p->dock,p->tuft,p->tip,p->brass[0],p->brass[1],p->clapper[0],p->clapper[1],
                    p->stud[0],p->stud[1],p->hand[0],p->hand[1],p->tread[0],p->tread[1],p->mail,p->roll,
                    w->hem[0],w->hem[1],w->clasp[0],w->clasp[1]};
        for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        fprintf(stream,",%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",g->p.outfit==POST_RIDER,
                p->slack[0],p->slack[1],p->collar[0],p->collar[1],p->ankleGap[0],p->ankleGap[1]);
        fputc('\n',stream);
        return;
    }
    if (motion.rime) {
        const DFRimeTrace *p=&dfRimeTrace;
        fprintf(stream,"%d,%d,%d,%.6f,%.6f,%.6f,%.6f",motion.written,tick,p->faces,
                p->stroke,p->speed,p->climb,p->tuck);
        for (int i=0;i<4;i++) {
            V joints[]={p->hip[i],p->knee[i],p->ankle[i],p->foot[i],p->claw[i]};
            for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        }
        for (int i=0;i<2;i++) {
            V joints[]={p->shoulder[i],p->elbow[i],p->wrist[i],p->tip[i],p->primary[i],p->fan[i]};
            for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        }
        const DFWalkTrace *w=&appleDisplay.walk;
        V seat[]={p->tail,p->pad,w->waist,w->leg[0].hip,w->leg[1].hip,w->leg[0].knee,w->leg[1].knee,
                  w->leg[0].shin,w->leg[1].shin,w->leg[0].ankle,w->leg[1].ankle,p->tread[0],p->tread[1],
                  p->hand[0],p->hand[1],appleDisplay.pose.left,appleDisplay.pose.right,p->socket[0],p->socket[1],
                  w->localHem[0],w->localHem[1]};
        for (int j=0;j<COUNT(seat);j++) saveJoint(stream,seat[j]);
        fprintf(stream,",%.6f,%.6f,%.6f,%.6f,%d,%d,%d,%.6f\n",p->slack[0],p->slack[1],p->collar[0],p->collar[1],
                w->clothSplits,g->p.outfit,g->flight.burst,
                dfRimeThrust(g->flight.burst+appleDisplay.air.burst,appleDisplay.air.carriedThrust));
        return;
    }
    if (motion.sailback) {
        const DFSailTrace *p=&dfSailTrace;
        fprintf(stream,"%d,%d,%.4f,%d,%d,%.6f,%.6f,%.6f,%d",motion.written,tick,
                renderTravel(g->wind.tick),p->faces,p->wingFaces,p->blink,p->jaw,p->fold,
                appleDisplay.walk.clothSplits);
        for (int j=0;j<4;j++) fprintf(stream,",%.6f,%.6f",p->contact[j],p->clear[j]);
        V joints[]={p->muzzle,p->tail,p->elbow[0],p->elbow[1],p->wrist[0],p->wrist[1],
                    p->knees[0],p->knees[1],p->knees[2],p->knees[3],
                    p->feet[0],p->feet[1],p->feet[2],p->feet[3],
                    appleDisplay.walk.clasp[0],appleDisplay.walk.clasp[1],
                    appleDisplay.walk.localHem[0],appleDisplay.walk.localHem[1]};
        for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        fputc('\n',stream);
        return;
    }
    if (appleDisplay.guestView) {
        const DFGuestTrace *p=&appleDisplay.guest;
        if (!p->drawn) return;
        fprintf(stream,"%d,%d,%d,%.6f,%d,%d",motion.written,tick,p->habit,p->weight,p->open,p->detailed);
        fprintf(stream,",%.6f,%.6f",p->lift[0],p->lift[1]);
        V joints[]={p->shoulder,p->elbow,p->forearm,p->wrist,p->knuckle,p->finger,p->palm,
                    p->sleeve,p->cuff,p->across,p->along,p->eye,p->waist,
                    p->hip[0],p->knee[0],p->shin[0],p->boot[0],p->heel[0],p->ball[0],p->toe[0],
                    p->hip[1],p->knee[1],p->shin[1],p->boot[1],p->heel[1],p->ball[1],p->toe[1]};
        for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        for (int k=0;k<2;k++) {
            V rim[]={p->heel[k],p->ball[k],p->toe[k]};
            for (int j=0;j<COUNT(rim);j++)
                fprintf(stream,",%.6f",surface(g->p.area,rim[j].x,rim[j].z));
        }
        fputc('\n',stream);
        return;
    }
    if (!appleDisplay.pose.drawn) return;
    const DFWalkTrace *w=&appleDisplay.walk;
    int area=g->p.area;
    for (int k=0;k<2;k++) {
        const DFStepTrace *p=w->leg+k;
        fprintf(stream,"%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                motion.written,tick,k,w->airborne,w->seated,w->height,w->breadth,w->speed,w->phase,
                w->direction,w->gradeX,w->gradeZ,w->pivot,w->landing,w->plant,p->lift,p->pitch,p->turn,
                renderedFloor(area,p->heel.x,p->heel.z),renderedFloor(area,p->ball.x,p->ball.z),
                renderedFloor(area,p->toe.x,p->toe.z));
        V joints[]={w->waist,p->hip,p->knee,p->shin,p->ankle,p->heel,p->ball,p->toe,
                    p->shoulder,p->elbow,p->wrist};
        for (int j=0;j<COUNT(joints);j++) saveJoint(stream,joints[j]);
        if (motion.threads) {
            fprintf(stream,",%d",w->clothSplits);
            V extra[]={w->hem[k],w->localHem[k],w->clasp[k],hair->ends[2*k],hair->local[2*k],
                       hair->ends[1],hair->local[1]};
            for (int j=0;j<COUNT(extra);j++) saveJoint(stream,extra[j]);
        }
        fputc('\n',stream);
    }
}

static void captureWolves(const Game *g,int tick) {
    FILE *stream=motion.wolves;
    if (!stream) return;
    int first=appleDisplay.houndView ? DFPackSlots : 0;
    int stop=first ? DFWolfSlots : DFPackSlots;
    for (int i=first;i<stop;i++) {
        const DFWolfTrace *p=dfWolfTrace+i;
        if (!p->faces) continue;
        fprintf(stream,"%d,%d,%d,%d,%u,%u,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",motion.written,tick,g->page,
                i,p->faces,p->crest,p->attacks,p->windup,p->pounce,p->retreat,p->scale,p->yaw,
                p->phase,p->drive,p->trot,p->bound,p->leap,p->wind,p->lie,p->sit,p->awake,p->joy,p->blink);
        fprintf(stream,",%.6f,%.6f",surface(g->p.area,p->chin.x,p->chin.z),
                surface(g->p.area,p->tail.x,p->tail.z));
        const V body[]={p->center,p->neck,p->nose,p->chin,p->tail,
                        p->eyes[0],p->eyes[1],p->ears[0],p->ears[1]};
        for (int k=0;k<COUNT(body);k++) saveJoint(stream,body[k]);
        for (int j=0;j<4;j++) {
            V pad=p->paw[j],toe=p->toe[j];
            fprintf(stream,",%.6f,%.6f,%.6f",p->lift[j],surface(g->p.area,pad.x,pad.z),
                    surface(g->p.area,toe.x,toe.z));
            saveJoint(stream,p->socket[j]);
            saveJoint(stream,p->hip[j]);
            saveJoint(stream,p->knee[j]);
            saveJoint(stream,p->hock[j]);
            saveJoint(stream,p->ankle[j]);
            saveJoint(stream,pad);
            saveJoint(stream,toe);
        }
        fprintf(stream,",%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%u\n",p->rush,p->stun,
                p->spring,p->fold,p->impact,p->key,p->shut,p->sparks);
    }
}

static void captureWarden(const Game *g,int tick) {
    if (!motion.warden || g->p.area!=CHOIR) return;
    const DFWardenTrace *p=&dfWardenTrace;
    const OarBout *b=&g->oars;
    fprintf(motion.warden,"%d,%d,%d,%d,%d,%.0f,%d,%d,%d,%.2f,%.7f,%d,%u,%.7f,%.7f",
            motion.written,tick,g->page,b->turn,oarSide(b->turn),b->guard,b->blocked,b->missed,
            b->land,p->age,b->swing,g->page==TALK && g->dialog==RIVER_WARDEN,
            p->triangles,p->openness,p->voice);
    const V marks[]={p->brow,p->lip,p->reed,p->cup,p->rim,p->shoulder[0],p->elbow[0],p->wrist[0],
                     p->shoulder[1],p->elbow[1],p->wrist[1],p->shaft,p->tip,p->loan,p->spare};
    for (int i=0;i<COUNT(marks);++i)
        fprintf(motion.warden,",%.6f,%.6f,%.6f",marks[i].x,marks[i].y,marks[i].z);
    fputc('\n',motion.warden);
}

static bool captureMotion(Game *g, int tick) {
    if ((tick-motion.first)%motion.stride) return true;
    static Game view;
    size_t size = (size_t)width*height;
    for (int k=1; k<=motion.subframes; ++k) @autoreleasepool {
        float phase = (float)k/motion.subframes;
        dfKeeperTrace=(DFKeeperTrace){0};
        dfCofferTrace=(struct DFCofferTrace){0};
        dfFindTrace=(struct DFFindTrace){0};
        dfDoorTrace=(struct DFDoorTrace){0};
        memset(dfCryptTrace,0,sizeof dfCryptTrace);
        dfMillTrace=(DFPatrolTrace){0};
        dfHarrowTrace=(DFHarrowTrace){0};
        dfSpoutTrace=(DFSpoutTrace){0};
        memset(dfHayCoverage,0,sizeof dfHayCoverage);
        memset(dfFlareTrace,0,sizeof dfFlareTrace);
        dfWardenTrace=(DFWardenTrace){0};
        dfSailTrace=(DFSailTrace){0};
        dfRimeTrace=(DFRimeTrace){0};
        dfRowanTrace=(DFRowanTrace){.sign=-1};
        if (motion.sailback || motion.rime || dfReinsView) appleDisplay.walk=(DFWalkTrace){0};
        memset(dfWolfTrace,0,sizeof dfWolfTrace);
        if (motion.unlit) {
            memset(dfUnlitTrace,0,sizeof dfUnlitTrace);
            memset(dfDimTrace,0,sizeof dfDimTrace);
        }
        appleDisplay.pose=(DFPoseTrace){0};
        appleDisplay.guest=(DFGuestTrace){0};
        appleDisplay.grip=(DFGripTrace){0};
        memset(appleDisplay.shots,0,sizeof appleDisplay.shots);
        appleDisplay.flight.type=0;
        appleDisplay.flight.seat=(V){NAN,NAN,NAN};
        view = *dfMotionSample(g,phase);
        if (quality>=0) view.opt.res = quality;
        appleDisplay.sceneOnly=motion.sceneOnly;
        bool rendered=dfGLBeginFrame(width,height,NULL) && dfMotionDraw(&view,g);
        appleDisplay.sceneOnly=false;
        if (!rendered) return false;
        if (tick<motion.first) {
            dfGLDrain();
            if (*dfGLLastError()) return false;
            continue;
        }
        unsigned char *data = motion.picture[motion.written%2];
        unsigned char *last = motion.picture[1-motion.written%2];
        if (!dfMetalReadBGRA(data,width,height) || fwrite(data,4,size,motion.stream)!=size) return false;
        DFMetalMetrics m = dfMetalMetrics();
        size_t pixelsChanged = 0, sum = 0;
        if (motion.written) {
            for (size_t j=0; j<4*size; j+=4) {
                int d = abs(data[j]-last[j]) + abs(data[j+1]-last[j+1]) + abs(data[j+2]-last[j+2]);
                pixelsChanged += d>0;
                sum += d;
            }
        }
        fprintf(motion.measure,"%d,%d,%.2f,%d,%d,%.2f,%.5f,%.5f,%.5f,%.5f,%.5f,%.6f,%.6f,%u,%u,%u,%.4f,%zu,%.6f,%d,%d,%d,%d,%d,%u,%d,%d,%u,%u,%u,%u,%u,",
                motion.written,tick,phase,view.page,view.p.area,(double)renderPose(&view),view.p.x,view.p.z,
                eye.x,eye.y,eye.z,yaw,pitch,m.triangles,m.plants,m.precipitation,m.gpuMs,pixelsChanged,sum/(3.*size),
                stats.movingTris,stats.townTris,stats.closeTris,stats.horizonTris,stats.actors,m.particles,
                stats.stillBytes,stats.cellLoads,m.shadowTriangles,m.impressions,m.scuffs,
                m.crossingTriangles,m.crossingFaces);
        DFPoseTrace p=appleDisplay.pose;
        int arrows=0,charged=0;
        for (int i=0;i<PROJECTILES;++i) {
            const Missile *shot=&g->fight.shots[i];
            if (shot->left>0 && shot->owner<0 && shot->weapon==BOW) {
                ++arrows;
                if (shot->charged) ++charged;
            }
        }
        fprintf(motion.measure,"%d,%d,%d,%d,%.4f,%.5f,%.5f,%.5f,%.5f,%d,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%.5f,%.5f,%llu,%d,%d,%d,",
                p.drawn,p.weapon,view.fight.action.form,view.attack,p.age,p.brace,p.fold,
                p.tension,p.recovery,view.dodge,p.left.x,p.left.y,p.left.z,
                p.right.x,p.right.y,p.right.z,p.neck.x,p.neck.y,p.neck.z,p.facing,
                g->face,forms[g->fight.action.form].contact,view.stride,view.y,
                g->fight.action.struck,arrows,charged,forms[g->fight.action.form].through);
        int mount=appleDisplay.flight.type;
        V seat=mount ? appleDisplay.flight.seat : (V){0};
        V port=mount ? appleDisplay.flight.wing[0] : (V){0};
        V star=mount ? appleDisplay.flight.wing[1] : (V){0};
        WindTrip *w=&view.winds;
        SkyPose bird=appleDisplay.flight.shepherd;
        V root=mount==3 ? (V){bird.x,bird.y,bird.z} :
               mount==2 ? (V){view.p.x,view.flight.altitude,view.p.z} : (V){w->x,w->y,w->z};
        fprintf(motion.measure,"%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.3f,%.3f,%d,%.3f,%.7f,%d,%d,",mount,
                seat.x,seat.y,seat.z,port.x,port.y,port.z,star.x,star.y,star.z,
                root.x,root.y,root.z,mount==3 ? bird.roll : mount==2 ? view.flight.bank : w->bank,
                mount==3 ? bird.pitch : mount==2 ? view.flight.angle : w->dive,
                w->flap+appleDisplay.air.flap,w->loop+appleDisplay.air.loop,
                w->night.stage,w->night.age-appleDisplay.air.night,
                view.spin,view.page==KEEPSAKES ? view.row : -1,view.page==KEEPSAKES && view.hint);
        DFHairTrace hair=dfReadHair();
        fprintf(motion.measure,"%d,%d,%d,%d,%.7f,%.7f,%.7f,%.7f,",
                view.p.style,hair.corners,hair.pinned,hair.tips,
                hair.excursion.x,hair.excursion.y,hair.excursion.z,hair.peak);
        const Enemy *e=&view.enemy[BRASS_KEEPER];
        const DFKeeperTrace *trace=&dfKeeperTrace;
        V l=trace->fist[0],r=trace->fist[1];
        fprintf(motion.measure,"%d,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%d,%d,%d,"
                "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,",trace->detailed,trace->wheel,trace->iris,
                trace->stroke,trace->windup,trace->impact,trace->light,e->wind,e->pulse,e->attacks,
                l.x,l.y,l.z,r.x,r.y,r.z);
        const Camera *lens=&view.view;
        fprintf(motion.measure,"%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,",lens->arm,lens->aside,lens->x,lens->y,lens->z,lens->pitch,stats.rowLoads,stats.waitingRows);
        const DFGripTrace *grip=&appleDisplay.grip;
        fprintf(motion.measure,"%d,%.7f,%d,%d,%d,%.5f,%.5f,%d,%d,"
                "%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%d,%d,%d,",
                view.opt.firstPerson,lensScale,grip->weapon,grip->first,grip->guard,grip->age,grip->draw,
                grip->nocked,grip->blade,grip->hand.x,grip->hand.y,grip->hand.z,
                grip->bow.x,grip->bow.y,grip->bow.z,grip->point.x,grip->point.y,grip->point.z,
                g->fight.reflected,g->fight.lastTarget,g->fight.impactTime);
        fprintf(motion.measure,"%d,%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,",
                grip->maul,grip->azure,grip->note,grip->support.x,grip->support.y,
                grip->support.z,grip->skirt.x,grip->skirt.y,grip->skirt.z);
        float shoe=grip->shoe.y;
        if (grip->maul==1 && !grip->first)
            shoe-=renderedFloor(view.p.area,grip->shoe.x,grip->shoe.z);
        fprintf(motion.measure,"%.7f,%.7f,%.7f,",shoe,g->fight.action.bell.x,g->fight.action.bell.z);
        fprintf(motion.measure,"%d,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f",view.wind.voyage,
                mount==3 ? renderTravel(view.wind.tick) : 0,mount==3 ? bird.beat : 0,
                mount==3 ? bird.fold : 0,view.wind.glance,view.wind.tilt,grip->brace);
        saveJoint(motion.measure,grip->disk);
        saveJoint(motion.measure,grip->diskX);
        saveJoint(motion.measure,grip->diskY);
        V center={0};
        float strength=dfThreatSight(&view,&center);
        fprintf(motion.measure,",%d,%d,%.7f",view.fight.focus,dfCanFocus(g,g->fight.focus),strength);
        saveJoint(motion.measure,center);
        fprintf(motion.measure,",%d,%d,%d,%u",stats.coverDraws,stats.coverTris,stats.coverFallback,m.boughs);
        fprintf(motion.measure,",%d,%d,%d,%d,%d,%.7f",g->target==CHEST,!!(g->p.flags&FOUND),
                g->p.gold,g->p.tea,g->p.xp,dfRiverOpening(&view));
        saveJoint(motion.measure,dfCofferTrace.lip);
        fprintf(motion.measure,",%d,%d",dfCofferTrace.faces,
                g->page==PLAY && dfOfferedSite(g)==CHEST);
        fprintf(motion.measure,",%d,%d,%d,%d,%d,%d,%.7f",g->hollow.door[0],
                g->page==PLAY && g->target==HOLLOW_DOOR,
                g->page==PLAY && dfOfferedSite(g)==HOLLOW_DOOR,
                g->enemy[HOLLOW_FOES+THE_DRAUGHT].stun,dfDoorTrace.faces,dfDoorTrace.coverage,dfDoorTrace.angle);
        saveJoint(motion.measure,dfDoorTrace.pivot);
        saveJoint(motion.measure,dfDoorTrace.knob);
        const Enemy *plow=view.enemy+HOLLOW_FOES+OLD_HARROW;
        fprintf(motion.measure,",%d,%d,%d,%d,%d,%d,%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f",
                plow->hp,plow->fading,plow->drive,plow->stun,plow->pulse,plow->wind,plow->wave,
                plow->chill,plow->walk,plow->x,plow->z,plow->yaw,plow->aim);
        const DFHarrowTrace *rig=&dfHarrowTrace;
        fprintf(motion.measure,",%d,%.7f,%.7f,%.7f,%.7f",rig->faces,rig->yaw,rig->sleep,rig->clearance[0],rig->clearance[1]);
        saveJoint(motion.measure,rig->center);
        for (int side=0;side<2;side++) saveJoint(motion.measure,rig->hub[side]);
        for (int side=0;side<2;side++) saveJoint(motion.measure,rig->pin[side]);
        saveJoint(motion.measure,rig->tooth);
        saveJoint(motion.measure,rig->brim);
        for (int h=0;h<LAIR_PROPS;h++) fprintf(motion.measure,",%d",dfHayCoverage[h]);
        int hollow=hollowOf(view.p.area);
        fprintf(motion.measure,",%d,%d,%.7f,%d,%d,%d",
                view.page==TALK ? view.dialog : -1,
                hollow>=0 && (view.p.thanks & ((unsigned)TUCKED_AWAY<<hollow)),
                dfFindOpening(&view),view.p.honey,view.p.glass,view.p.cordial);
        fprintf(motion.measure,",%d",dfFindTrace.faces);
        saveJoint(motion.measure,dfFindTrace.edge);
        const Enemy *pump=view.enemy+HOLLOW_FOES+THE_SPOUT;
        fprintf(motion.measure,",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f",
                pump->hp,pump->fading,pump->state,pump->attacks,pump->pulse,pump->move,
                pump->wind,pump->windLength,pump->wait,pump->wave,pump->stun,pump->steady,
                pump->chill,pump->flash,pump->walk,pump->speed,pump->x,pump->z,pump->yaw,pump->aim);
        const DFSpoutTrace *piston=&dfSpoutTrace;
        fprintf(motion.measure,",%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f",
                piston->faces,piston->bucket,piston->yaw,piston->stroke,piston->tilt,piston->dry,
                piston->sleep,piston->flow,piston->tip,piston->water,piston->spill,piston->bottom,
                piston->shadow.x,piston->shadow.z);
        saveJoint(motion.measure,piston->shoe);
        saveJoint(motion.measure,piston->sleeve);
        saveJoint(motion.measure,piston->cap);
        saveJoint(motion.measure,piston->pivot);
        saveJoint(motion.measure,piston->grip);
        saveJoint(motion.measure,piston->nozzle);
        saveJoint(motion.measure,piston->lip);
        fputc('\n',motion.measure);
        captureShots(&view,g,tick);
        captureWarden(&view,tick);
        captureWolves(&view,tick);
        captureWalk(&view,tick,&hair);
        if (motion.actors && view.p.area==CRYPT) for (int i=CRYPT_FOES;i<CRYPT_END;++i) {
            const Enemy *foe=view.enemy+i;
            if (foe->hp<=0 && !foe->fading) continue;
            const DFUndertowTrace *p=dfCryptTrace+(i-CRYPT_FOES);
            int kind=encounters[i].kind;
            if (p->triangles && p->kind!=kind) return false;
            const char *name=kind==SENTINEL ? "sentinel" : kind==WISP ? "wisp" : "undertow";
            fprintf(motion.actors,"%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%u,%d,%.7f,%.7f,%.7f,%.7f,%.7f,"
                    "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                    motion.written,tick,i,name,foe->wind,foe->wait,foe->stun,foe->pulse,foe->attacks,
                    foe->wave,foe->fading,p->triangles,p->lit,p->charge,p->release,p->guard,p->ring,p->call,
                    p->head.x,p->head.y,p->head.z,p->hand.x,p->hand.y,p->hand.z,p->tip.x,p->tip.y,
                    p->tip.z,p->grip.x,p->grip.y,p->grip.z,p->bell.x,p->bell.y,p->bell.z);
            fprintf(motion.actors,",%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
                    foe->x,surface(view.p.area,foe->x,foe->z),foe->z,foe->speed,foe->yaw,p->scale);
            for (int side=0;side<2;++side) {
                const V joints[]={p->hip[side],p->knee[side],p->ankle[side],p->heel[side],p->toe[side],
                                  p->shoulder[side],p->elbow[side]};
                for (int j=0;j<COUNT(joints);++j)
                    fprintf(motion.actors,",%.6f,%.6f,%.6f",joints[j].x,joints[j].y,joints[j].z);
            }
            fputc('\n',motion.actors);
        }
        motion.written++;
    }
    return true;
}
static bool endMotion(void) {
    if (!motion.stream) return true;
    int rc = fclose(motion.stream);
    rc |= fclose(motion.measure);
    if (motion.actors) rc |= fclose(motion.actors);
    motion.actors=NULL;
    if (motion.warden) rc |= fclose(motion.warden);
    motion.warden=NULL;
    if (motion.wolves) rc |= fclose(motion.wolves);
    motion.wolves=NULL;
    if (motion.walk) rc |= fclose(motion.walk);
    motion.walk=NULL;
    if (motion.shots) rc |= fclose(motion.shots);
    motion.shots=NULL;
    free(motion.picture[0]);
    free(motion.picture[1]);
    dfMotionReset();
    int wanted = ((motion.stop-motion.first+motion.stride-1)/motion.stride)*motion.subframes;
    if (rc || wanted!=motion.written) {
        fprintf(stderr,"Wrote %d of %d requested frames\n",motion.written,wanted);
        return false;
    }
    printf("PASS %d motion frames at %d Hz from ticks %d to %d\n",
           wanted,motion.subframes*60/motion.stride,motion.first,motion.first+(wanted-1)/motion.subframes*motion.stride);
    return true;
}

static int replay(const char *route, FILE *commands, FILE *index) {
    if (!beginMotion(index)) return 2;
    bool pan=!strcmp(route,"panreturn"),supper=false,landed=false;
    bool thresholds=getenv("REVIEW_HOUSES") && !strcmp(route,"opendoors") && shots;
    unsigned visits[2]={0};
    dfMotionClearAction();
    dfTracksReset();
    Marker mark;
    int pending = nextMarker(index,&mark);
    int tick = 0, milestones = 0, lastDraw = -1;
    unsigned held = 0, continuing = 0;
    bool moving = false, looking = false;
    Game *g = (Game *)dfHostGame();
    if (audit && !show(g,tick,"start",false)) return 3;
    for (;;) @autoreleasepool {
        int ch = fgetc(commands);
        if (ch == EOF) break;
        ungetc(ch,commands);
        Cmd c;
        if (!readCommand(commands,&c)) {
            fprintf(stderr,"Invalid command at %d\n",tick);
            return 3;
        }
        // The opendoors pilot turns and faces each door. Photograph
        // the last live frame before activating it from either side.
        if (thresholds && g->page==PLAY && (c.hit&A) && g->target>=HOUSE_DOOR &&
            g->target<HOUSE_OUT+HOUSEHOLDS) {
            int inside=g->target>=HOUSE_OUT;
            int house=g->target-(inside ? HOUSE_OUT : HOUSE_DOOR);
            if (!(visits[inside]&(1u<<house))) {
                char name[48];
                snprintf(name,sizeof name,"house-%s-%d",inside ? "exit" : "entry",SWEET_SHOP+house);
                if (g->p.area!=(inside ? SWEET_SHOP+house : FIELD) || !show(g,tick,name,true)) return 3;
                recordLens(g,"HOUSE");
                if (inside && (!checkApertures(g->p.area,dfInteriorInfo(g->p.area)) ||
                    (getenv("REVIEW_SUNLIGHT") && !windowReview(g,true)))) {
                    fprintf(stderr,"House %d failed the return light check\n",g->p.area);
                    return 3;
                }
                if (inside && getenv("REVIEW_FLOWERS") && !reviewPlanter(g,tick)) return 3;
                visits[inside]|=1u<<house;
            }
        }
        int previous = dfNavContext(g);
        bool move = c.x || c.z, look = c.turn || c.tilt;
        bool activity = g->page != PLAY || g->cart.active || g->line.active || g->p.area == KITE_SEA;
        unsigned sustained = c.held & held;
        if (audit && activity && (c.hit || (c.held & ~held) || (sustained & ~continuing) ||
                                  (move && !moving) || (look && !looking))) {
            if (tick != lastDraw && !show(g,tick,"action",false)) return 3;
            lastDraw = tick;
            DFTouchLayout layout = dfHostLayout();
            fprintf(report,"I\t%u\t%u\t%d\t%d\t%d\t%u\t%d\n",c.hit,c.held,move,look,
                    layout.analog,sustained & ~continuing,layout.rotatable);
            if (!dfPilotTouch(g,c,sustained & ~continuing,report)) {
                fprintf(stderr,"Pilot touch branch failed at tick %d on page %d\n",tick,g->page);
                return 3;
            }
        }
        continuing = sustained;
        moving = move;
        looking = look;
        held = c.held;
        bool clip = motion.stream && tick+1>=motion.first-motion.warm && tick+1<motion.stop;
        bool alternate=clip && (motion.eyes || motion.steady);
        if (alternate && tick+1==motion.first-motion.warm) alternateCamera(g,true);
        Game *picture=alternate ? &eyes : g;
        if (clip) dfMotionBeforeStep(picture);
        dfMotionStep(g,c);
        if (alternate) alternateCamera(g,false);
        // Lose only the presentation history midway through a carried
        // flash or a new hit. Replay every original combat command.
        if (clip && motion.coldShades) {
            const Enemy *big=picture->enemy+BIG_DIM_FOE;
            motion.dropped=big->toy && big->state==RECOVER && big->flash==4;
            if (motion.dropped) dfUnlitAdvance(NULL);
        }
        dfMotionAdvance(picture);
        dfTracksStep(g);
        if (g->save) finishSave(g);
        tick++;
        if (clip && !captureMotion(picture,tick)) return 3;
        bool changed = previous != dfNavContext(g);
        if (changed) appleDisplay.list.valid = false;
        if (interiors && g->page==PLAY) {
            // Record the same live entry across runs. No test teleports,
            // camera edits or made-up room states. Every pilot marker
            // and final result still has to match.
            int a=g->p.area;
            bool indoor=!outside(a) && !openAir(a) && a!=KITE_SEA;
            if (!visitedRoom[a] && (indoor || arrivals)) {
                char id[32];
                if (indoor && getenv("REVIEW_RAFTERS") && !belowRafters(g)) return 3;
                snprintf(id,sizeof id,"%s%03d",indoor ? "room" : "approach",a);
                if (!show(g,tick,id,true)) return 3;
                if (arrivals) {
                    recordLens(g,"ARRIVE");
                    fprintf(report,"TRAVELER\t%.6f\t%.6f\t%.6f\t%d\t%d\t%d\t%d\n",
                            g->p.x,g->p.z,g->p.yaw,g->p.outfit,g->p.style,g->p.xp,g->p.gold);
                }
                if (indoor && getenv("REVIEW_SUNLIGHT") && !windowReview(g,false)) {
                    fprintf(stderr,"Daylight review failed for room %d\n",a);
                    return 3;
                }
                visitedRoom[a]=true;
                printf("%s %d %s at %s %d from %.2f %.2f %.2f arm %.2f to %.2f %.2f yaw %.2f\n",
                       indoor ? "INTERIOR" : "APPROACH",a,places[a].name,route,tick,g->view.x,g->view.y,g->view.z,
                       g->view.arm,g->p.x,g->p.z,g->p.yaw);
            }
        }
        while (pending == 1 && 2*(mark.index+1) == tick) {
            if (g->page != mark.page || g->p.area != mark.area ||
                fabsf(g->p.x-mark.x) > .001f || fabsf(g->p.z-mark.z) > .001f) {
                fprintf(stderr,"Diverged at %s, tick %d. Expected page %d in %d at %.3f %.3f, got %d in %d at %.3f %.3f\n",
                        mark.name,tick,mark.page,mark.area,mark.x,mark.z,g->page,g->p.area,g->p.x,g->p.z);
                return 4;
            }
            if (pan && !strcmp(mark.name,"beforeWatch"))
                supper=verifyRun(g,"treasures");
            if (pan && !strcmp(mark.name,"panLanding"))
                landed=supper && dfPanLanded(g);
            if ((!interiors || (selection && captureMarker(mark.name))) &&
                !show(g,tick,mark.name,captureMarker(mark.name))) return 3;
            if (getenv("REVIEW_HOUSES") && !strcmp(route,"stride") &&
                !strcmp(mark.name,"leavingTheBell") && !reviewHouses(g,tick)) return 3;
            milestones++;
            lastDraw = tick;
            pending = nextMarker(index,&mark);
        }
        if (audit && changed && lastDraw != tick) {
            if (!show(g,tick,"transition",false)) return 3;
            lastDraw = tick;
        }
    }
    if (thresholds) {
        if (visits[0]!=(1u<<HOUSEHOLDS)-1 || visits[1]!=visits[0]) {
            fprintf(stderr,"Missing first-morning approaches. Entered %x, left %x\n",visits[0],visits[1]);
            return 3;
        }
        printf("PASS %d first-morning door approaches at the live camera\n",2*HOUSEHOLDS);
    }
    if (!endMotion()) return 4;
    const char *check = !strcmp(route,"adventure") ? "story" : !strcmp(route,"visor") ? "inscribe" :
                        !strcmp(route,"stride") ? "wolfpack" : !strcmp(route,"bridle") ? "ride" : route;
    if (!tick || tick%2 || pending || ferror(commands) || ferror(index) ||
        (pan ? !landed || !dfPanLanded(g) : !verifyRun(g,check))) {
        fprintf(stderr,"Incomplete or invalid replay %s at tick %d, pending %d, page %d, area %d\n",
                route,tick,pending,g->page,g->p.area);
        return 5;
    }
    printf("PASS %s, %d ticks, %d verified markers, %d screens, %d captures, peak %zu KiB Metal\n",
           route,tick,milestones,reviewed,snapped,peakMetal);
    return 0;
}

// Start each pilot at the title with its own locked card. Keep a single
// renderer live to exercise cache eviction over the complete campaign.
static int journey(char **args) {
    FILE *commands = fopen(args[1],"r"), *index = fopen(args[2],"r");
    directory = args[4];
    report = fopen(args[5],"w");
    if (!commands || !index || !report) {
        perror(args[0]);
        return 2;
    }
    checkedPlaces = false;
    reviewed = snapped = 0;
    peakMetal = 0;
    dfNavCancel();
    if (!dfHostReady()) {
        if (!dfHostStart(args[3],"ios/Generated/DawnforgeData")) {
            fprintf(stderr,"Cannot start review. %s\n",dfHostError());
            return 2;
        }
        int left=0, top=0, right=0, bottom=0;
        const char *insets = getenv("REVIEW_INSETS");
        if (insets && (sscanf(insets,"%d,%d,%d,%d",&left,&top,&right,&bottom) != 4 ||
                       left < 0 || top < 0 || right < 0 || bottom < 0 ||
                       left >= width-right || top >= height-bottom)) {
            fprintf(stderr,"Expected left,top,right,bottom in drawable pixels.\n");
            return 2;
        }
        const char *density=getenv("REVIEW_SCALE");
        char *end=NULL;
        double scale=density ? strtod(density,&end) : 1;
        if (!(scale>0 && scale<=4) || (end && *end) ||
            (density && (width/scale<480 || height/scale<270))) {
            fprintf(stderr,"Expected drawable pixels per point on a landscape surface.\n");
            return 2;
        }
        leftEdge=left/scale;
        topEdge=top/scale;
        rightEdge=(width-right)/scale;
        bottomEdge=(height-bottom)/scale;
        dfHostSetSurfaceSize(width/scale,height/scale,width,height,scale,
                             leftEdge,right/scale,topEdge,bottom/scale);
        if (getenv("REVIEW_RIGHT_STICK")) {
            DFTouchLayout h=dfHostLayout();
            h.x=(leftEdge+rightEdge-h.scale*640)*.5;
            DFControlSpace space={h,leftEdge,topEdge,rightEdge-leftEdge,bottomEdge-topEdge};
            DFControlPlan plan=dfControlPreset(space,true);
            if (!dfControlValid(space,&plan)) {
                fprintf(stderr,"Invalid right stick arrangement\n");
                return 2;
            }
            // Reserve all actions, including weapons and the open Gear tray.
            dfHostSetControlFrames(&plan);
        }
    } else {
        if (!storage(args[3])) {
            fprintf(stderr,"Cannot open new pilot card %s\n",args[3]);
            return 2;
        }
        init((Game *)dfHostGame());
    }
    int rc = replay(args[0],commands,index);
    if (rc) fprintf(stderr,"Renderer diagnostics %s\n",dfGLLastError());
    appleDisplay.trace = NULL;
    fclose(commands);
    fclose(index);
    if (fclose(report)) return 6;
    fflush(stdout);
    return rc;
}

// A green full sweep also means the pilots actually visited the screens
// where the extra hands-on checks ran. Partial review sets stay independent.
static bool completedTouchChecks(void) {
    for (int a=0;a<AREAS;++a) if (islandSkies[a] && !sawIsland[a]) {
        fprintf(stderr,"No playable sky at %s\n",places[a].name);
        return false;
    }
    for (int i=0;i<CASE_KINDS;++i) if (!compared[i] || !choseTheory[i]) return false;
    if (!fishRead || !guideRead || !redecorated || !leafRides || !giftPreview) return false;
    if (!flowed[0] || !flowed[1] || !skated || !sortedPost || !sizedCinder) return false;
    if (!pickedFlyer || potTrips!=POT_PLACES) return false;
    for (int i=0;i<WARM_NESTS;++i) if (!seenNest[i]) return false;
    for (int i=0;i<WARM_CLASSES;++i) if (!taught[i]) return false;
    for (int i=0;i<WIND_LABELS;++i) if (!tagged[i]) return false;
    if (!checkedFurnace || !checkedCarts || !checkedGrips || !carriedLamp) return false;
    for (int i=0;i<YARD_ROUNDS;++i) if (!checkedBridge[i]) return false;
    if (!allBirthdays || !liftMaud || !clockHands || !rescued[0] || !rescued[1]) return false;
    for (int i=0;i<STATIONS;++i) if (!connectedByHand[i]) return false;
    if (!checkedRiverFork || !checkedTower) return false;
    if (checkedFlights!=((1u<<DFRoundWings)|(1u<<DFRimeWings)|(1u<<DFMailWings)|(1u<<DFGuardWings))) {
        fprintf(stderr,"Missing flight control checks, exercised mask %x\n",checkedFlights);
        return false;
    }
    if (!signedReceipt || !workedLine[0] || !workedLine[1] || !workedLine[2] || !testedPot) {
        fprintf(stderr,"Missing receipt, cable or pot test %d %d %d %d %d\n",
                signedReceipt,workedLine[0],workedLine[1],workedLine[2],testedPot);
        return false;
    }
    if (!inspectedKeeps || !inspectedMarks || !thrownPot || !sharedPots || !valves[0] || !valves[1]) {
        fprintf(stderr,"Missing tray, mark, pottery or furnace checks %d %d %d %d %d %d\n",
                inspectedKeeps,inspectedMarks,thrownPot,sharedPots,valves[0],valves[1]);
        return false;
    }
    if (!shutterTested[0] || !shutterTested[1] || !sealTested || !cranksTested ||
        !nightSigns || !roadOffer || !wheelOrder) {
        fprintf(stderr,"Missing sky or road checks %d %d %d %d %d %d %d\n",
                shutterTested[0],shutterTested[1],sealTested,cranksTested,nightSigns,roadOffer,wheelOrder);
        return false;
    }
    if (!innTabs || !caravanTabs || !checkedTable || !checkedSwatches ||
        !freightTouch[BACK_RUN] || !freightTouch[LOAD_MEAL] || !freightTouch[LOAD_TOOLS]) return false;
    for (int i=INN_BUY;i<=INN_HIRE;++i) if (!innTouch[i]) return false;
    for (int i=0;i<3;++i) if (!checkedSlide[i]) return false;
    for (int i=0;i<TUNE_KINDS;++i) if (!checkedSong[i]) return false;
    if (!checkedSteering || !checkedMail || !checkedThunder) return false;
    if (!checkedKeys || !readWall || !checkedLock || !checkedGlass || !checkedBlink || !checkedGarden ||
        !checkedWater || !checkedWire || !checkedPlans || !checkedPaint ||
        !rangBell || !readWorld || !checkedTransfer || !checkedRepairs || !asked || !stitched || !stamped || !painted) return false;
    for (int i=0; i<ROADS; ++i) if (!checkedPost[i]) return false;
    for (int i=0; i<HOUSE_PETS; ++i) if (!checkedTricks[i]) return false;
    for (int i=0; i<FRAMES_TO_SEW; ++i) if (!checkedSleeve[i]) return false;
    for (int i=0; i<2; ++i) if (!checkedDial[i] || !checkedSupper[i] || !checkedButton[i]) return false;
    for (int i=RIVER; i<=BELL_WATER; ++i) if (!checkedFish[i]) return false;
    return true;
}

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc < 11 || (argc-5)%6 || (getenv("REVIEW_MOTION") && argc!=11)) return 2;
        width = atoi(argv[1]); height = atoi(argv[2]);
        quality = atoi(argv[3]);
        shots = strchr(argv[4],'s') != NULL;
        audit = strchr(argv[4],'a') != NULL;
        interiors = strchr(argv[4],'i') != NULL;
        arrivals = strchr(argv[4],'c') != NULL;
        selection = getenv("REVIEW_MARKS");
        const char *count = getenv("REVIEW_BENCH");
        repetitions = count ? atoi(count) : 0;
        if (count && (!shots || repetitions < 1 || repetitions > 2000)) return 2;
        if (width<480 || width>4096 || height<270 || height>3072 ||
            quality < -1 || quality>3 || (!shots && !audit)) return 2;
        if (shots && !(pixels = malloc((size_t)width*height*4))) return 2;
        repeatCheck = getenv("REVIEW_STABILITY")!=NULL;
        if (repeatCheck && repetitions<=SettleFrames-BenchWarmup) {
            fprintf(stderr,"REVIEW_STABILITY requires REVIEW_BENCH of at least %d\n",SettleFrames-BenchWarmup+1);
            return 2;
        }
        if (repeatCheck && !(baseline=malloc((size_t)width*height*4))) return 2;
        int rc = 0;
        for (int i=5; i<argc && !rc; i+=6) @autoreleasepool {
            rc = journey(argv+i);
        }
        if (!rc && interiors) {
            int n=0,missing=0;
            for (int a=0;a<AREAS;++a) {
                if (!arrivals && (outside(a) || openAir(a) || a==KITE_SEA)) continue;
                if (visitedRoom[a]) ++n;
                else if (strchr(argv[4],'r')) {
                    fprintf(stderr,"No visit to %s (%d)\n",places[a].name,a);
                    ++missing;
                }
            }
            printf("Measured %d %s, %d missing visits\n",n,arrivals ? "areas" : "interiors",missing);
            if (!n || missing) rc=7;
        } else if (!rc && strchr(argv[4],'r')) {
            if (!completedTouchChecks()) {
                fprintf(stderr,"Full replay missed one or more required touch journeys\n");
                rc = 7;
            } else puts("PASS all required touch journeys");
        }
        if (!rc && repeatCheck && !fixedPictures) {
            fprintf(stderr,"No named views reached for the repeat test\n");
            rc = 8;
        }
        dfHostStop();
        free(baseline);
        free(pixels);
        return rc;
    }
}
