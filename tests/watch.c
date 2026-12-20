#include "pilot.h"
#include "conversations.h"
#include "memories.h"

static void shareFind(int who, const char *detail, const char *frame) {
    visitReader(who, NULL);
    greetReader(who, NULL);
    askReader(detail, frame);
    assert(questionAt(&g, g.stories.topic).heard);
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY && valid(&g.p));
}

static void scene(float x, float z, float tilt, const char *name) {
    look(x, z, tilt);
    mark(name);
    pauseSteps(91);
}
void watchWalk(void) {
    init(&g);
    pauseSteps(20);
    press(A);
    press(RIGHT);
    press(A);
    eastFlag();
    followLane("oat_road", 1, 10);
    followLane("fall_path", 13, 10);
    scene(441, -34, -.135f, "westFoot");
    followLane("laurel_stair", 1, 2);
    scene(438, -34, -.138f, "laurelWay");
    followLane("laurel_stair", 3, 3);
    stroll(268, 15.62f, 0);
    inspectMark(LAUREL_POST, "goatStone");
    stroll(268, 14, 0);
    scene(274, 17, .244f, "laurelHerd");
    followLane("laurel_stair", 4, 4);
    assert(!beforePass(g.p.x, g.p.z, 0));
    resumeTrip();
    pauseSteps(120);
    scene(307, 24, .066f, "firstWatch");
    followLane("laurel_stair", 5, 6);
    scene(345, 22, -.13f, "highRuin");
    followLane("laurel_stair", 7, 8);
    scene(435, -34, -.247f, "yellowStone");
    followLane("laurel_stair", 9, 9);
    scene(435, -34, -.247f, "northSight");
    stroll(338, -9.5f, 0);
    inspectMark(FAR_LENS, "gateGlass");
    stroll(338, -7, 0);
    followLane("laurel_stair", 10, 10);
    scene(438, -34, -.158f, "lastMist");
    followLane("laurel_stair", 11, 12);
    scene(436, -34, -.226f, "theWayIn");
    scene(243, -53, .334f, "gateView");
    stroll(400, -37.8f, 0);
    inspectMark(WATCH_SEAL, "noBolt");
    stroll(402, -34, 0);
    followLane("laurel_stair", 13, 13);
    assert(!g.pin && g.p.flagsOnMap[0].set);
    pauseSteps(109);
    scene(461, -34, -.246f, "solarHall");
    scene(435, -14, -.102f, "theMess");
    scene(409, -34, -.21f, "roadOut");
    stroll(429.17f, -29, 0);
    scene(432, -29, .45f, "meal");
    inspectMark(HOUR_TABLE, "fiveCups");
    stroll(425, -29, 0);
    stroll(425, -20, SPRINT);
    stroll(449, -20, SPRINT);
    stroll(469, -20, SPRINT);
    inspectMark(KINGSLIT, "eastWall");
    stroll(448, -20, SPRINT);
    stroll(448, -34, SPRINT);
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.regionChart);
    mark("eastPaper");
    pauseSteps(62);
    press(R);
    assert(g.chartPan < 0);
    mark("westPaper");
    pauseSteps(62);
    press(A);
    assert(g.page == PLAY);
    resumeTrip();
    followLane("ox_cart", 19, 19);
    scene(418, -52, -.128f, "storehouse");
    scene(448, -64, -.04f, "lowGate");
    stroll(448, -69, SPRINT);
    stroll(445.5f, -69, 0);
    inspectMark(OX_TOKEN, "cartWay");
    stroll(448, -69, 0);
    followLane("ox_cart", 18, 18);
    scene(419, -112, .276f, "thinAir");
    followLane("ox_cart", 17, 13);
    scene(337, -85, .267f, "drop");
    followLane("ox_cart", 12, 10);
    scene(440, -34, -.244f, "southernWatch");
    followLane("ox_cart", 9, 9);
    stroll(332, -107.5f, 0);
    inspectMark(FIRST_HIDE, "goldShed");
    stroll(336, -104, 0);
    followLane("ox_cart", 8, 8);
    scene(310, -56, -.082f, "antlers");
    followLane("heron_crook", 1, 4);
    stroll(327, -40, 0);
    inspectMark(CROOK_REST, "stoneRoads");
    assert(g.p.passRead == 255 && g.p.xp == 24);
    resumeTrip();
    inspectMark(CROOK_REST, NULL);
    stroll(342, -42, 0);
    followLane("heron_crook", 3, 0);
    followLane("ox_cart", 7, 4);
    scene(159, -62, .148f, "highBirches");
    followLane("ox_cart", 3, 0);
    followLane("charcoal", 0, 0);
    followLane("oat_road", 7, 0);
    resumeTrip();
    assert(g.p.area == FIELD && !g.p.flags && g.p.passRead == 255 && g.p.xp == 24 &&
           g.p.flagsOnMap[0].set);
    mark("watchHome");
    shareFind(GUARD, "aim at", "farBank");
    shareFind(GUARD, "without a bolt", "latch");
    shareFind(TRADER, "cart that wide", "brake");
    shareFind(SAGE, "burn five", "unaPie");
    resumeTrip();
    shareFind(BESS, "bite out", "bessGrind");
    shareFind(BESS, "Una thinks", "coldCup");
    resumeTrip();
    shareFind(BESS, "Una thinks", "shadowGlass");
    assert(strstr(g.msg, "fingers"));
    visitReader(GUARD, NULL);
    assert(metBefore(&g.p, GUARD) && metBefore(&g.p, BESS));
    visitReader(KEEPER, NULL);
    assert(g.target == KEEPER && !g.p.flags && g.p.passRead == 255 && g.p.xp == 24);
    resumeTrip();
    mark("homewardBell");
    pauseSteps(61);
    puts("PASS pass to Saltwake and home, six accounts and a second hearing after reload");
    printf(
        "PASS both sides of the Last Watch, eight discoveries, flag, reloads and the way home\n");
}
