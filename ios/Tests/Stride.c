// Earn the sword and return from the wolf hunt before trying the travel
// stick on the way to the bridge. Only the pilot writes a command file.
#include "../../tests/pilot.h"
#include "platform.h"
#include "DFInput.h"
#include "DFTouchInput.h"
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void moveStick(float x,float z,unsigned held,int ticks) {
    dfTouchSetHeld(held);
    dfTouchSetStick(x,z);
    for (int i=0;i<ticks;i++) cmd(dfInputBuild(&g,1));
    assert(g.page==PLAY && g.p.area==FIELD && g.p.weapon==SWORD && !g.p.riding);
}

static void rest(int ticks) {
    dfTouchCancel();
    for (int i=0;i<ticks;i++) cmd(dfInputBuild(&g,1));
    assert(!g.moving && !g.stride && !g.gait.steps && !g.shield && !g.y);
}

// A staff or a well-timed maul finishes the original road encounters
// before the hound can bite. Keep the paid hunter on the same road,
// hold Guard through contact, then step away during the recovery.
static void stoneHound(void) {
    go(0,33);
    look(4,46,.19f);
    go(1.8f,37.83f);
    const Enemy *hound=g.enemy+ROAD_HOUND;
    assert(hostile(&g,ROAD_HOUND) && !hound->attacks);
    look(hound->x,hound->z,.19f);
    mark("byTheTracks");
    for (int i=0;i<255 && !hound->wind;i++) moveStick(0,0,L,1);
    assert(g.shield && hound->wind && hound->hp>0);
    markHeld("houndBraces",dfInputBuild(&g,1));
    for (int i=0;i<90 && hound->wind;i++) moveStick(0,0,L,1);
    assert(g.shield && hound->attacks==1 && hound->pounce==HOUND_LANDING);
    markHeld("houndBite",dfInputBuild(&g,1));
    moveStick(0,0,L,34);
    assert(!hound->pounce && hound->attacks==1 && g.p.hp>0);
    moveStick(.91f,-.37f,L,56);
    moveStick(0,-.93f,L,80);
    markHeld("houndFollows",dfInputBuild(&g,1));
    dfTouchCancel();
    assert(g.page==PLAY && g.p.area==FIELD && valid(&g.p));
    puts("PASS chase, warning, guarded bite, recovery and sidestep");
}

// Keep the earned post uniform, lap, followers, coins and history. Cross
// the road in both directions after Continue, then qualify the original
// journey again from the other end of the bridge.
static void rideStick(float pressure,unsigned held,int ticks) {
    dfTouchSetStick(0,pressure);
    dfTouchSetHeld(held);
    for (int i=0;i<ticks;i++) cmd(dfInputBuild(&g,1));
    assert(g.p.riding==1 && g.page==PLAY && !g.y && !g.dodge);
}

static void bridle(void) {
    rideWalk();
    assert(verifyRun(&g,"ride"));
    int best=g.p.bestLap, money=g.p.gold, xp=g.p.xp;
    dfInputInit();
    dfTouchSetCameraFollow(1);
    dfTouchSetHeld(UP);
    for (int i=0;i<30;i++) cmd(dfInputBuild(&g,1));
    assert(g.p.riding==1 && g.p.area==BELLWATER);
    rest(30);
    look(-33,12,.19f);
    rideStick(1,0,24);
    markHeld("westBank",dfInputBuild(&g,1));
    rideStick(1,SPRINT,48);
    rest(32);
    go(-21,10);
    go(-47,12);
    use(FALLS_BACK);
    assert(g.p.area==FIELD);
    go(0,12);
    look(-40,12,.20f);
    rest(44);
    mark("firstStep");
    rideStick(.42f,0,84);
    rideStick(.78f,0,62);
    markHeld("underTheSun",dfInputBuild(&g,1));
    rideStick(1,0,58);
    rideStick(1,SPRINT,66);
    assert(g.p.x<-22 && fabsf(g.p.z-12)<.4f);
    markHeld("pullUp",dfInputBuild(&g,1));
    rest(54);
    look(0,12,.20f);
    go(0,12);
    go(46,12);
    use(EAST_ROAD);
    go(-21,10);
    go(-9,12);
    go(0,12);
    press(B);
    assert(g.page==PLAY && !g.p.riding && !g.dodge && valid(&g.p));
    press(START);
    press(UP);
    press(A);
    assert(g.page==TITLE);
    press(A);
    assert(g.page==PLAY && !g.p.riding && best==g.p.bestLap && money==g.p.gold &&
           xp==g.p.xp && verifyRun(&g,"ride"));
    mark("postReturned");
    stopRecording();
    puts("PASS west bank, walk, trot, sun sign, gallop, stop, return and Continue");
}

int main(int argc,char **argv) {
    bool mapmaker=argc==3 && !strcmp(argv[2],"hollis");
    bool hound=argc==3 && !strcmp(argv[2],"hound");
    bool hill=argc==3 && !strcmp(argv[2],"hill");
    bool reins=argc==3 && !strcmp(argv[2],"bridle");
    if ((argc!=2 && !mapmaker && !hound && !hill && !reins) || mkdir(argv[1],0700) || chdir(argv[1]) || !storage(".")) return 1;
    world();
    if (!startRecording("route")) return 2;
    if (reins) {
        bridle();
        return 0;
    }
    wolfWalk();
    if (!verifyRun(&g,"wolfpack")) return 3;
    go(0,4);
    look(0,20,.095f);
    dfInputInit();
    dfTouchSetCameraFollow(1);
    rest(42);
    mark("leavingTheBell");
    moveStick(0,.27f,0,78);
    assert(g.gait.speed>.2f && g.gait.speed<.8f);
    moveStick(0,.42f,0,86);
    assert(g.gait.speed>1 && g.gait.speed<1.6f);
    moveStick(0,.65f,0,64);
    assert(g.gait.speed>2 && g.gait.speed<3);
    moveStick(0,1,0,72);
    assert(g.gait.speed>4 && g.gait.speed<5);
    moveStick(0,1,SPRINT,58);
    assert(g.gait.speed>7 && g.p.z>21 && g.p.z<22);
    rest(30);
    mark("besideTheRoad");
    moveStick(.87f,0,L,50);
    assert(g.shield && g.p.x>1.6f && fabsf(g.face)<.01f);
    moveStick(-.87f,0,L,50);
    assert(g.shield && fabsf(g.p.x)<.1f && fabsf(g.face)<.01f);
    moveStick(0,-.84f,L,74);
    assert(g.shield && g.p.z<20 && fabsf(g.face)<.01f);
    rest(32);
    mark("turnBack");
    moveStick(0,-.92f,0,44);
    assert(fabsf(g.face)>3);
    moveStick(0,.92f,0,48);
    assert(fabsf(g.face)<.01f);
    moveStick(0,1,Y,2);
    assert(g.y>.1f);
    moveStick(0,1,0,86);
    rest(36);
    mark("onTheBank");
    if (!verifyRun(&g,"wolfpack") || g.y || g.page!=PLAY) return 4;
    if (fabsf(g.p.x)>.1f || g.p.z<26 || g.p.z>26.5f) return 5;
    // Hold before moving and again at each stop. Releasing both
    // touches at once on the bell road never exercises this transfer.
    moveStick(0,0,L,22);
    assert(g.shield && !g.moving && g.fight.brace==BRACE_TICKS);
    moveStick(.76f,0,L,26);
    assert(g.shield && g.moving && g.p.x>.5f);
    mark("holdTheLine");
    moveStick(0,0,L,24);
    assert(g.shield && !g.moving && g.fight.brace==BRACE_TICKS);
    moveStick(-.76f,0,L,26);
    assert(g.shield && g.moving && fabsf(g.p.x)<.1f);
    moveStick(0,0,L,24);
    assert(g.shield && !g.moving && g.fight.brace==BRACE_TICKS);
    mark("lowerTheShield");
    rest(32);
    if (!verifyRun(&g,"wolfpack") || fabsf(g.p.x)>.1f || g.p.z<26 || g.p.z>26.5f) return 6;
    if (hill) {
        // Stay on the real saved card long enough to finish the skyline.
        // Return by Continue and keep walking on the same road.
        press(START);
        press(UP);
        press(A);
        assert(g.page==TITLE);
        mark("onTheHill");
        pauseSteps(178);
        press(A);
        assert(g.page==PLAY && g.p.area==FIELD && valid(&g.p));
        rest(36);
        mark("backOnFoot");
        moveStick(0,.68f,0,52);
        rest(18);
        if (!verifyRun(&g,"wolfpack")) return 9;
    }
    if (hound) {
        stoneHound();
        if (!verifyRun(&g,"wolfpack")) return 8;
    }
    if (mapmaker) {
        // Leave time for the mapmaker to finish looking down the road.
        rest(76);
        mark("byTheMapmaker");
        trailTo(18.2f,1.4f);
        look(sites[HOLLIS].x,sites[HOLLIS].z,.1f);
        rest(21);
        assert(nearest(&g)==HOLLIS);
        mark("greetingHollis");
        rest(108);
        press(A);
        assert(g.page==TALK && g.dialog==HOLLIS && strstr(g.msg,"lost since Thursday"));
        pauseSteps(40);
        mark("theLostMap");
        sayGoodbye();
        rest(42);
        mark("mapInPieces");
        if (!verifyRun(&g,"wolfpack") || g.page!=PLAY || !valid(&g.p)) return 7;
    }
    stopRecording();
    puts("PASS stick walk, run, sprint, two sidesteps, backpedal, reversal, jump and guard at rest");
    return 0;
}
