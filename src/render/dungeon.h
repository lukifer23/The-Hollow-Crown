#pragma once
#include "render.h"

enum {
    BASALT = 0x252543,
    SLATE = 0x504a71,
    SLAB = 0x686084,
    COPPER = 0xb76a3d,
    BRONZE = 0x845149,
    SUNLIT = 0xffc25b,
    MOONLIT = 0x8cffe7,
    PEARL = 0xfff1ba
};
void plaque(float x, float y, float z, float r, Color c);
void wheel(V center, float r, float width, int segments, Color c);
void dais(float x, float y, float z, float r, float w, int n, Color c);
void rune(int kind, V center, float radius, bool upright, Color c);
void depths(int area);
void growthChart(void);
void keepersLog(void);
void recordCamera(int site);
void devices(Game *g);
void aqueduct(int area);
void watchStone(int area);
void lastShift(int area, int start);
void vaultWorks(int area);
void showFind(const Game *g, int site, V pos);
void vaultWall(int area, int side, float w, float d, float top, Color high);
void skyPlate(const Game *g);
void skyRoom(int area);
void nightPress(void);
void nightScene(const Game *g);
bool nightCamera(int id);
void owlHall(void);
void choirHall(void);
void choirScene(const Game *g);
void cryptHall(void);
void cryptScene(const Game *g);
void cryptDoor(void);
void briarWood(void);
void briarScene(const Game *g);
void thornWood(void);
void thornScene(const Game *g);
void thornHall(void);
void courtScene(const Game *g);
void huntStand(const Game *g);
void homeRoom(int area);
void homeScene(const Game *g);
void cottageCat(const Game *g);

extern Color cottagePaint[3];
Color doorInk(const Save *p);
void towerOutside(const Save *p, Color wall, Color roof);
void towerSmoke(const Game *g);
void snugRoom(void);
void snugScene(const Game *g);
void winterParcel(const Save *p, float x, float y, float z, float scale);
void house(int index);
void cottageOutside(const Save *p);
void duckling(V c, float yaw, float t, int k);
void pondLife(const Game *g);
void cottageFittings(const Save *p);
void annexRoom(int area);
void callRoom(int area);
void callScene(const Game *g);
void callFront(int call);
void annexScene(const Game *g);
void bigRoom(void);
void backYard(void);
void bigRoomScene(const Game *g);
void backYardScene(const Game *g);
void roadside(const Game *g);
void petsAlong(const Game *g, float face, bool riding); // Straight after you are drawn
void warmRock(const Game *g);
bool petCamera(const Game *g);
void newcomersScene(const Game *g);
void clubScene(const Game *g);
void innRoom(void);
void innScene(const Game *g);
void innCellar(void);
void cellarScene(const Game *g);
// Somebody on the traveler's own bones, who looks round when you come close.
typedef struct {
    int hair, skin, style, coat, features, outfit;
} Guest;
#ifdef DF_IOS_PORT
void dfKeepGuest(int carry, Guest who, float home, float reach, int habit);
void dfGuestPose(const Game *g, Guest who, V at, float home, float reach, int seed, int habit, bool draw);
void dfGuestBones(const Game *g, V feet, float angle);
void dfFinishGuestPoses(const Game *g);
#endif
extern const Guest nightDrivers[NIGHT_CARTS];
extern const Guest hettieLook;
extern float guestHeight;
extern V shoulderNow, handsNow[2];
void longwatchStanding(V hilt, float turn);
void standingBlade(const Game *g);
void keptLamp(const Game *g);
void carefulLoad(const Game *g, V left, V right);
struct Manners;
extern const struct Manners *guestManners;
extern bool guestOilskin; // The weigher wears yellow waxed cloth in place of leather
extern bool guestTalking; // Whoever's face is being drawn is the one speaking
extern int guestFar, guestHabit; // A habit, or -1 for whatever they like
enum { STILL_SMALL = 0x400, SITTING_DOWN = 0x200, DOZING_OFF = 0x100 }; // Along with an outfit, for somebody asleep on their feet
void figure(const Game *g, Guest who, V at, float home, float reach, int seed);
void afoot(const Game *g, Guest who, V at, float yaw, float phase, float pace, int seed); // Where their legs have got to, for anybody who changes speed
void keepingUp(const Game *g, Guest who, V at, float yaw, float gone, float pace, int seed); // On their feet, and on their way
extern const Guest mateLooks[]; // Juniper, Hollis and Perrin
void togetherScene(const Game *g); // See together.c
void skyStone(const Islet *s, int i, bool (*blocked)(float, float, float, float)); // See isles.c
void fifthStar(V m, float size, float face, float lean, int mood, float t);
void isleTeapot(const Game *g, float t); // See teapot.c
bool cozyOn(const Game *g);
void flyingTeapot(V at, float size, float face, float bank, float t, int detail);
void halfwayGround(void);
void halfwayScene(const Game *g);
void dripGround(void); // See sea.c
void dawdleGround(void); // See dawdle.c
void dawdleScene(const Game *g);
void hallRoom(void);
void topsyGround(void); // See topsy.c
void topsyScene(const Game *g);
void topsideGround(void);
void topsideScene(const Game *g);
void darkRoom(void); // See skyful.c
void darkScene(const Game *g);
void skyCrowd(const Game *g, float t);
void umGround(void); // See um.c
void umScene(const Game *g);
void cupboardRoom(void);
void cupboardScene(const Game *g);
void longHallScene(const Game *g);
void dripScene(const Game *g);
void reefGround(void);
void tideScene(const Game *g);
void teapotRoom(void);
void teapotScene(const Game *g);
void frontRow(const Game *g, float x, float z, float yaw); // Tor, in the chair with the wheels
void emberTown(void);
void emberScene(const Game *g);
void listeningMine(void);
void mineScene(const Game *g);
void oldWorkings(void);
void workingsScene(const Game *g);
void colossusSeated(V pos, float yaw, float t);
void cavern(int area, float w, float d, float high, Color stone, Color roof, int seed);
void flagstones(float w, float d, float size, Color c, int seed, float gap0, float gap1);
void boulder(float x, float y, float z, float r, float h, Color c, int seed);
void steam(float x, float y, float z, float t, float r);
void hushwater(void);
void hushScene(const Game *g);
void pillowRoom(void);
void pillowScene(const Game *g);
void unlitRooms(void);
void unlitScene(const Game *g);
void deepLid(const Game *g);
void smallDim(V pos, float t);
void glassCoast(void);
void coastScene(const Game *g);
void coastGull(V at, float yaw, float t, float scale, bool sitting);
void partnerWindows(const Game *g);
void tideCaves(void);
void caveScene(const Game *g);
void starRoom(void);
void starScene(const Game *g);
void lookingRooms(void);
void lookingScene(const Game *g);
void tallMirror(const Enemy *e, V pos, float yaw, float t); // With nobody in it, once it has settled down
void kingsRest(void);
void cityScene(const Game *g);
void bigRaft(const Game *g, float z);
void longHall(void);
void hallScene(const Game *g);
void sunLoft(void);
void loftScene(const Game *g);
void armoryRoom(void);
void armoryScene(const Game *g);
void emptyArmor(const Enemy *e, V pos, float yaw, float t, bool sitting);
void roundRoom(void);
void roundScene(const Game *g);
void sunStore(void);
void storeScene(const Game *g);
void badWinterRoom(void);
void snowfairGround(void);
void snowfairScene(const Game *g);
void shedRoom(void);
void shedScene(const Game *g);
void paperLantern(int kind, V m, float s, float t, bool lit);
void berryRocker(float t);
void hiveLamp(float t);
void wingScreen(void);
void laneGate(void);
void hillGround(void); // Hop Hill. See hophill.c
void hillStile(void);
void lampBreath(V from, V to, float u); // Hardly a flame at all
void hillCinder(const Game *g, float t);
void officeRoom(void); // The old post roads. See postroads.c
void officeScene(const Game *g);
void oldRoadGround(void);
void oldRoadScene(const Game *g);
void warmGround(void); // Warm Rock. See warmrock.c
float batherFacing(int kind);
void warmScene(const Game *g);
void peakScene(const Game *g, float t); // The Grumbling Peak. See peak.c
bool peakCamera(const Game *g);
void peakPanel(const Game *g);
void mailScene(const Game *g, float time);
void mailCamera(const Game *g);
void filePanel(const Game *g);
void yardPanel(const Game *g);
void parcelScene(const Game *g);
void buttonPanel(const Game *g);
void buttonScene(const Game *g);
bool buttonCamera(const Game *g);
void parcelPanel(const Game *g);
void escortPanel(const Game *g);
float cartPosition(const Escort *e);
void escortScene(const Game *g);
void escortPerson(const Game *g, V pos, float face);
void supperCart(float x, float z, float turn, float depth);
void hammerPanel(const Game *g);
void relayRoom(int area);
void relayLife(const Game *g);
void audiencePanel(const Game *g);
void palacePanel(const Game *g);
void palaceRoom(int area);
void palaceLife(const Game *g);
bool palaceCamera(const Game *g);
void firstMorning(const Game *g);
bool audienceCamera(const Game *g);
void furnaceRoom(int area);
void furnaceLife(const Game *g);
void furnacePanel(const Game *g);
bool furnaceCamera(const Game *g);
void dryingWall(void);
void dryingHour(const Game *g);
void abbeyRoom(int area);
void abbeyLife(const Game *g);
void abbeyPanel(const Game *g);
bool abbeyCamera(const Game *g);
void greyRoom(int area);
void greyLife(const Game *g);
bool greyCamera(const Game *g);
void greyPanel(const Game *g);
void greyHUD(const Game *g);
void birchArch(void);
void birchThread(const Game *g);
void whiteArch(void);
void ashRoom(int area);
void ashLife(const Game *g);
bool ashCamera(const Game *g);
void ashPanel(const Game *g);
void pearRoom(void);
void pearLife(const Game *g);
void pearDoor(void);
bool supperCamera(const Game *g);
void supperPanel(const Game *g);
void farstepRoom(void);
void farstepLife(const Game *g);
void signalHorn(bool close);
bool farstepCamera(const Game *g);
bool sleeveSupper(const Game *g);
void sleevePanel(const Game *g);
void farstepPanel(const Game *g);
void trestleRoom(void);
void trestleLife(const Game *g);
void townFlag(const Game *g);
bool trestleCamera(const Game *g);
void quayPanel(const Game *g);
void desertRoom(int area);
void desertLife(const Game *g);
bool sandCamera(const Game *g);
void sandPanel(const Game *g);
void westChart(const Game *g);
void tallrainRoom(void);
void riverLife(const Game *g);
bool rainCamera(const Game *g);
void bellFloor(const Game *g);
void rainPanel(const Game *g);
void eastwardChart(const Game *g);
void ferryOrange(V at, V leaf);
void shipPanel(const Game *g);
void tender(const Game *g, V at);
void shipRoom(int area);
bool shipCamera(const Game *g);
void helmScene(const Game *g);
void shipScene(const Game *g);
void ticketPanel(const Game *g);
void ticketStage(const Game *g);
void midwayCord(const Game *g, int site, V at);
void littleParade(const Save *p);
bool workCamera(const Game *g);
void hammerRail(const Game *g);
void drillRoom(void);
void heldRope(int side, V hand, int age);
bool drillCamera(const Game *g);
bool cressTalk(const Game *g);
void cressNow(const Game *g);
void nurseryRoom(void);
void millPanel(const Game *g);
void schoolProps(const Game *g);
void handLights(const Game *g);
bool greenCamera(const Game *g);
void greenHall(const Game *g);
void greenRoom(void);
void shoreHood(const Game *g);
void lakeBelow(const Game *g);
void greenPanel(const Game *g);
void weighRoom(void);
void weighScene(const Game *g);
bool cupCamera(const Game *g);
void cupScene(const Game *g);
void drillHall(const Game *g);
void drillDoor(void);
void bankDetails(const Game *g);
bool caseScene(const Game *g);
void setSightline(void);
void mailRunPanel(const Game *g);
void countPanel(const Game *g);
void grumblingHeap(const Game *g, float t);
void stormPost(const Game *g, float t);
void hatbox(const Game *g, float t);
void weatherRound(const Game *g);
void windHillScene(const Game *g, float t);
void roostOutside(const Save *p);
void cottageKeys(const Save *p);
void westRoom(void);
void westScene(const Game *g);
bool westCamera(const Game *g);
void westSquare(const Game *g);
void westHall(const Game *g);
void roostRoom(void);
void roostScene(const Game *g);
void roostVisitor(const Game *g, int i, V pillow, float t);
void roostCarry(int what, V left, V right);
void reedRoom(void);
void reedScene(const Game *g);
void crossSky(const Game *g, float t);
void chuteLight(float x, float z);
void airingRoom(void);
void airingScene(const Game *g);
void warmFerry(const Game *g);
const Color *postCoat(int i); // Six colors for each of them
void kindScene(const Game *g, float t); // Whoever's visiting. See kinds.c
void kindMinder(const Game *g, float t);
void kindRowScene(const Game *g, float t);
void hillScene(const Game *g);
void setAlong(const Game *g, V feet, float face);
void osierRoom(void);
void osierScene(const Game *g);
void postHills(void);
void turnScene(const Game *g);
void turnRoad(const Game *g);
void slateRoom(void);
void slateScene(const Game *g);
void slateRoad(const Game *g);
void droveRoom(void);
void droveSheep(V at, float angle, float t, float stride, bool grazing, int id);
void droveScene(const Game *g);
void droveArch(const Game *g);
void gullyRoom(void);
void gullyScene(const Game *g);
void treasureHall(void);
void treasureScene(const Game *g);
void cellarHatch(const Game *g);
void troveOutdoors(const Game *g);
Color rowanSock(const Save *p, int leg, int band);
void armOnShow(int k, V at, float turn);
void gullyGate(const Game *g);
void hollowRoom(int area);
void hollowScene(const Game *g);
void hollowTrail(const Game *g);
void lullNotes(const Game *g);
void dotsBook(const Game *g);
void islesRoom(void);
void islesScene(const Game *g);
void homewardLamp(const Game *g);
void badWinterScene(const Game *g);
void companyScene(const Game *g);
void greenTable(const Game *g);
float behindCounter(int site, float z); // staging.c
void visitorsChair(void); // At the origin, for the cottage
void heardScene(const Game *g, float t); // A paper star by every chair, and whoever's down for the day
void newsBubble(V at, float t);
void noughtAt(const Game *g, int site, float t);
void chairScene(const Game *g, bool portrait); // The spare chairs, and who has something to tell you
void spareChair(int k, V at, float face, bool tried, bool taken);
void quayRime(const Game *g);
void townRope(const Game *g);
void dawnLights(const Game *g);
void dawnPanel(const Game *g);
void finalePanel(const Game *g);
void thornArch(float x, float y, float z, bool crown);
void frostScene(const Game *g);
enum { BRIAR_GATE_X = 2 };
void holdScene(const Game *g);
bool holdCamera(int id);
void skyDoor(int id, bool inner);
void skySlot(int side, float x, float y, float z, Color light);
void watchSkyEngine(const Game *g);
void hangingSky(void);
void lampHouse(void);
void cisternVault(void);
void postLoft(void);
void waterSign(V p, float radius, bool water, Color c);
void tideGlyph(int x, int y, int size, int id, Color c);
void skyDesk(int site);
void skyStrip(int area, float x, float w, float z0, float z1, float lift, Color c);
void skyEngine(const Game *g);
void meridianRoom(void);
void wellRoom(void);
void vesperModel(const Game *g);
void vesperRoom(const Game *g);
void lastBells(const Game *g);
void courtSignal(const Game *g);
bool wellView(const Game *g);
bool instrumentView(const Game *g);
void runningWorks(const Game *g, float t);
void lockWaters(const Game *g,float t);
void irrigation(const Game *g,float t);
void pilotView(void);
void pilotPanel(const Game *g);
void chooseRiver(Game *g);
void markCargo(void);
void amberCart(const Game *g);
void amberPage(int i, int j, bool small);
void lampBeetle(const Game *g);
void underfairHall(void);
void fairScene(const Game *g);
void underMap(Game *g);
void lockPanel(Game *g);
