#pragma once
#include "game.h"

#if defined(DF_IOS_PORT)
// Bellwater's abutments sit below the middle of the span. Keep the
// ends of the sloping boards buried in both banks, even at the corners.
static inline float bellwaterDeck(float x) {
    return .27f-.065f*fmaxf(0,fabsf(x)-5.64f);
}
#endif
// A visible contact plane only. Movement, reach and projectile tests use
// surface(), including the original collision bounds of the bridge.
static inline float renderedFloor(int area,float x,float z) {
    float y=surface(area,x,z);
#if defined(DF_IOS_PORT)
    if (area==BELLWATER && fabsf(x)<7.52f && fabsf(z-12)<2.16f)
        y=fmaxf(y,bellwaterDeck(x));
#endif
    return y;
}
typedef struct {
    float x, y, z;
    unsigned char r, g, b, a;
} Vertex;
typedef struct {
    float x, y, z;
} V;
typedef struct {
    // Extra observations for --bench. Timers nest inside prepareMs and uploadMs.
    int district, evicted, cancelled, corners, kept, sorts;
    int sortAllocs, movedBytes, paintBytes, vertexBytes;
    float propsMs, groundMs, landmarksMs, sortMs, weldMs, paintMs;
} DistrictWork;
typedef struct {
    DistrictWork district;
    float frame, sim, render, present;
    int rss, tris, calls, cells, actors, streamKiB, geometryKiB;
    int plateBytes, chapterBytes;
    float plateMs, chapterMs;
    int wildDrawn, wildFramed, wildTris;
    int insects, wingsInFrame, nectarTris;
    int stillBytes; // Put on the shelf this frame. See stills.c
    bool census;
    float streamMs, lastStreamMs, prepareMs, uploadMs;
    int uploadBytes, residentKiB, texturesKiB, residentMaps, cacheHits, prepared, evicted;
    int gateCells, gatePending, gateMiss, gateCancelled;
    int coverDraws, coverTris, coverFallback;
    int horizonBytes, wallCuts, ridgeCuts, middleCells, closeTris, horizonTris, townTris, movingTris;
    int nearCells, farCells, cachedCells, cellLoads, cellDrops, waitingCells, cellBytes;
    int terrainKiB, paintKiB, surveyMask;
    float cellCpuMs, cellUploadMs;
    int cachedRows, rowLoads, rowDrops, waitingRows, rowBytes;
    float rowCpuMs, rowUploadMs;
    int inkSheet, inkBytes, inkPending;
    int renderArea;
    int roomSlots, roomBuilt, roomHit, roomDrop, roomBytes;
    float roomCpuMs, roomUploadMs;
    float inkMs;
#if defined(DF_MEASURE_JOURNEY)
    int visorTris;
#endif
} Stats;
// One very large place may crowd out the others. Together they never grow.
enum { ROOM_SLOTS = 4, ROOM_LIMIT = 704 * 1024, ROOM_POOL = 2048 * 1024, ROOM_PARTS = 16 };
extern Stats stats;
enum { PILOT_MID = 199 };
extern V eye;
extern float yaw, pitch, day, lensScale;
#include "touch.h"
// Fractional time is for presentation only. Gameplay events and discrete
// animation selectors continue to use the integer counters.
#if defined(__APPLE__)
typedef float RenderAge;
#define renderStrike(g,f) (forms[f].duration - (g)->attack - appleDisplay.strikeBack)
#define renderLesson(g) ((g)->lesson.time/3.f - appleDisplay.lessonBack)
#define renderPose(g) ((g)->page==MOVES ? (g)->lesson.stageTime/3.f - appleDisplay.lessonBack : \
                       (g)->poseTime - appleDisplay.poseBack)
#define renderTick(g) ((g)->tick - appleDisplay.tickBack)
#define renderTravel(clock) ((clock) - appleDisplay.ride.age)
#define renderRecovery(left) ((left) + appleDisplay.ride.recovery)
#define renderFlash(left) ((left) + appleDisplay.ride.flash)
#else
typedef int RenderAge;
#define renderStrike(g,f) (forms[f].duration - (g)->attack)
#define renderLesson(g) ((g)->lesson.time/3)
#define renderPose(g) ((g)->poseTime)
#define renderTick(g) ((g)->tick)
#define renderTravel(clock) (clock)
#define renderRecovery(left) (left)
#define renderFlash(left) (left)
#endif
extern const Color threads[THREAD_DYES];
extern const Color coats[DYES_COAT], hairDyes[DYES_HAIR], complexions[SKIN_TONES];
extern int resolution[4];
extern Vertex verts[90000];
extern int nv;
bool renderer(const Game *start);
#ifndef TEKKO
bool groupOffscreenFrames(void);
#endif
bool frame(Game *g);
bool proofBook(Game *g);
bool proofWork(void);
bool proofMap(void);
bool proofTracks(void);
void roadLife(const Game *g);
void milestoneScene(const Game *g); // By the long empty stretches
void neighborScene(const Game *g);
void neighborLens(const Game *g);
void ivisFrames(const Game *g);
void cryptBody(const Enemy *e, int kind, V pos, float t);
void briarBody(const Enemy *e, int kind, V pos, float t);
void wildBody(const Enemy *e, int kind, V pos, float t);
void cellarBody(const Enemy *e, int kind, V pos, float t);
void innHouse(void);
void slagBody(const Enemy *e, int kind, V pos, float t);
void dimBody(const Enemy *e, int kind, V pos, float t, bool lit);
void glowRound(const Game *g);
void wayLightsDrawn(const Game *g);
void mirrorBody(const Enemy *e, int kind, V pos, float t);
void armorBody(const Enemy *e, int kind, V pos, float t);
void cordialPail(V grip, bool fine);
void winterBody(const Enemy *e, int kind, V pos, float t, float coldLeft);
void gullyBody(const Enemy *e, int kind, V pos, float t);
void hollowBody(const Enemy *e, int kind, V pos, float t);
void seaBody(const Enemy *e, int kind, V pos, float t); // See sea.c
void hallBody(const Enemy *e, int kind, V pos, float t); // See dawdle.c
void ballBody(const Enemy *e, int kind, V pos, float t); // See topsy.c
void dustBody(const Enemy *e, int kind, V pos, float t); // See um.c
void brassHare(const Enemy *e, V pos, float t);
void tollBody(const Enemy *e, int kind, V pos, float t);
void ironBody(const Enemy *e, int kind, V pos, float t);
void flockSheep(V at, float yaw, float t, float phase);
void hushBody(const Enemy *e, int kind, V pos, float t); // See skyful.c
bool skyfulCamera(const Game *g);
bool heardCamera(const Game *g);
bool hillCamera(const Game *g);
bool postCamera(const Game *g);
bool warmCamera(const Game *g);
bool kindCamera(const Game *g);
bool windCamera(const Game *g);
bool roostCamera(const Game *g);
void hillPanel(const Game *g);
void sortPanel(const Game *g);
void classPanel(const Game *g);
void nestPanel(const Game *g);
void watchPanel(const Game *g);
void roundPanel(const Game *g);
void wingPanel(const Game *g);
void labelPanel(const Game *g);
void usInTheSky(const Save *p, float u, float v, float scale, float t);
void starPage(const Game *g);
void emberGate(void);
void emberGateGlow(const Game *g);
void innYard(const Game *g);
void chillMark(const Enemy *e, float radius, V pos);
void frostFan(int area, V feet, float bearing, RenderAge age);
void osierLanding(const Game *g, float t);
void osierSteps(const Game *g, float t);
void roadLens(const Game *g);
void capture(const char *name);
void shutdownGL(void);
#if defined(__APPLE__)
void dfDiscardTargets(void);
typedef struct { unsigned char away[PAGE_COUNT]; } DFCountryBands;
void dfRememberCountryBands(DFCountryBands *bands);
void dfResumeCountryBands(const DFCountryBands *bands);
bool dfRestoreCountry(const Game *g);
bool dfApproachCountry(const Game *g);
#endif
void scene(Game *g);
Color gemTint(int mark);
void firstArms(const Game *g);
V visorGlass(const Game *g);
void lightThreads(V source, const StarPath *stars, RenderAge age);
static inline bool packView(const Game *g) {
    return g->page == BOOK && g->bookTab == PACK && g->p.weapon;
}
void watchHouse(float x, float y, float z);
void trainingGround(bool small);
void modelAct(const Game *g);
void trainingMotion(const Game *g);
void demonstration(const Game *g);
void divePlume(int area,V root,float bearing,RenderAge age,bool crest);
void halfSwing(int area, V root, float yaw, RenderAge age);
void bellWave(int area, Point center, RenderAge age, bool perfect);
void broadhead(V tail, V tip, float scale, Color plume);
void projectile(const Game *g, float ground, const Missile *b);
static inline bool outfitView(const Game *g) {
    return g->page == BOOK && g->bookTab == OUTFITS;
}
const char *rollText(const Save *p, int row);
void showPortrait(const Game *g);
void portraitFriend(const Game *g);
static inline bool fittingRoom(const Game *g) {
    return g->page == CREATE || g->page == DRESSING || packView(g) || g->page == PORTRAIT_PAGE || outfitView(g) || g->page == FINERY_BOX;
}
void surveyCamera(const Game *g);
void tippet(const Game *g);
void hawkCamera(void);
void schoolRoom(void);
void schoolyard(const Game *g);
void schoolScene(const Game *g);
// A single inlay seen from either side of the hull, both school walls and the glass.
typedef enum { HULL_NEAR, HULL_FAR, WEST_SLATE, EAST_CUPBOARD } LarkSide;
void larkEmblem(V center, float size, LarkSide side, bool key, bool lit);
void schoolDrawing(const Save *p);
void larkWindow(V center, bool key, bool lit, bool complete, bool close);
void schoolLight(const Game *g, bool cottage);
void glassStar(V a, V b, V up, int sides, float gleam, bool fine);
void cartLine(int i, int j);
void schoolJoinery(const Waymark *m, float y, bool small);
void towpathLights(const Game *g);
void fishingScene(const Game *g);
void fishingHud(Game *g);
void startLap(const char *what); // How long each part of starting up takes, for the log
bool portraitCamera(const Game *g);
enum { HEN_FACE = 300, GOAT_FACE, MOLE_FACE, POCKET_FACE, GOOSE_FACE }; // The ones that figure() doesn't draw
void noteFace(const Game *g, int who, V at, bool small);
extern bool heartToHeart; // Somebody in the book has the whole view
bool faceToFace(const Game *g); // Whoever's talking, if they haven't a view of their own
void contact(int area, float x, float z, float w, float d, int density);
void lampPool(int area, float x, float z, float r, int density);
int finishContacts(void);
void umbrella(V feet, float yaw, float tall, Color a, Color b, float t);
bool showery(const Game *g);
void neighborUmbrella(const Game *g, int id, V feet, float yaw, float tall);
void ownUmbrella(const Game *g, V feet, float yaw);
void snowCaps(int first); // Whatever slopes, from here on, is somewhere snow can lie
void weatherStation(const Game *g);
void bandScene(const Game *g); // Everything on the south green. See band.c
void bandCamera(const Game *g);
static inline bool amongBells(const Game *g) {
    return g->page == RAIN_PAGE && (g->rain.mode == RAIN_MARCH ||
           g->rain.mode == RAIN_STOP || g->rain.mode == RAIN_KNOCKED);
}
static inline bool atHelm(const Game *g) {
    return g->page == SHIP_PAGE && g->helm.mode >= SEA_HELM && g->helm.mode <= SEA_RESULT;
}
void rowBoat(V at, float yaw, float lean, Color paint, bool stripe);
bool osierCamera(const Game *g);
bool snowfairCamera(const Game *g);
void stallPanel(const Game *g);
bool teapotCamera(const Game *g); // See teapot.c
bool seaCamera(const Game *g); // See sea.c
bool playCamera(const Game *g); // See dawdle.c
bool topsyCamera(const Game *g); // See topsy.c
bool umCamera(const Game *g); // See um.c
float umColor(const Game *g); // How much of it has come back
void potChoicePanel(const Game *g);
void flightPanel(const Game *g);
void benchPanel(const Game *g);
bool togetherCamera(const Game *g); // A good place for two, or a circus
bool sittingTogether(const Game *g);
void bandPlayer(const Game *g);
void bandPanel(const Game *g);
float bandHop(const Game *g, int who, float x, float z, float *facing);
bool onTheStand(const Game *g, int site);
void winterCoats(bool on); // For hares
void seasonsScene(const Game *g); // The wheel on the green. See seasons.c
void musicBox(const Game *g);
bool roundUp(const Game *g); // Over the top of the cloud. See winds.c
void peakSky(const Game *g); // And the Grumbling Peak. See peak.c
Color peakAir(const Game *g);
Color nightAir(const Game *g);
void nightSky(const Game *g);
void weatherEffects(const Game *g, Weather w);
Color skyColour(Weather w);
float waterline(float x);
void buildLandmarks(int area);
void endLandmark(void);
void forestCell(int x, int z);
void bellboughCell(int x, int z);
void courtCell(int x, int z);
void marchCell(int x, int z);
void marchSoil(int x, int z);
void marchScene(const Game *g);
bool marchCamera(int id);
void beltCup(V at, bool lit);
void glowPool(int area, float x, float z, float r, int density, Color tone);
void owlGate(void);
void nightPosts(int x, int z);
void owlRoad(const Game *g);
void woodTree(Tree t, float height, bool middle);
void livingWood(const Game *g);
void wick(const Game *g);
void wickAt(const Game *g, V at, float face);
void leafScene(const Game *g);
void leafPanel(const Game *g);
void streetMap(const Game *g);
void lilies(const Game *g);
void letterPanel(const Game *g);
void roadArch(int site);
void frostPine(Tree b, float y);
void snowLandmarks(void);
void buildKiteSea(void);
void skyScene(const Game *g);
void iceSheet(void);
void iceMotion(const Game *g);
void winterScene(Game *g);
void rimeView(const Game *g);
void courierDragon(const Game *g);
void countryBuildings(int area);
void cistern(const Game *g, int site);
void boatCamera(const Game *g);
void paperBoats(const Game *g);
void cottageBoats(const Game *g);
void riverCamera(const Game *g);
void countingHouse(void);
void clockwork(Game *g);
void countryMotion(const Game *g);
// How many corners there are at the start of the last cell of grass, of flowers
// and woodland trees for close to, and of both again for far off. A cell draws
// one kind or the other. The first tree is in both lists, or neither.
typedef struct {
    int grass, near, far;
} Meadow;
extern Meadow meadow;
void harvest(int x, int z);
enum { FAR_APPLES = 9 * 3 * 3, NEAR_APPLES = 9 * 26 * 3 }; // Corners, at the start of an apple tree
void farApples(Tree b, float y);
void canopy(Tree b, float y, int area);
// A broad-leaved crown: r is its reach, h its height from the lowest leaf.
void foliage(float x, float y, float z, float r, float h, int n, Color c);
void house(int index);
extern int upClose[2];
void watchtower(void);
void villageDetails(int X, int Z);
#if defined(DF_IOS_PORT)
void dfSunShop(const Game *g);
#endif
void treerange(int i, int start);
void plantRange(int i, int start, int full); // The far version comes first
enum { FAR_TREES = 45 };
void farTree(Tree t, float y, int area);
void terrain(int area, int x, int z, bool middle);
void villageCell(int x, int z);
void middleTree(Tree t, bool village);
void wayside(int i,int j,bool small);
void waybell(const Game *g);
bool behindHouse(int area, V feet, float half, float tall);
void beetleLamp(V p);
void freight(V p, int n, float scale, float angle);
void fingerposts(int i, int j, bool small);
void watchPage(int i, int j, bool small);
void watchMark(int id, float y, bool small);
void watchCamera(int id);
void saltLantern(const Game *g, int id, V foot);
void loftGift(V base, float t);
void ternFlight(const Game *g);
void saltAir(const Game *g);
void potCamera(const Game *g);
void firedClay(const Game *g);
void potHouse(float x, float y, float z, bool small);
void littlePot(V at, int glaze, float size, float time);
void tidePage(int i, int j, bool small);
void shoreSite(int id, float y, bool small);
void bellcutSite(int id,float y,bool small);
void bellWire(int i,int j,bool small);
float eaveHeight(int kind);
void roadworks(const Waymark *m,float y,bool small);
void windMachines(const Game *g);
void cottageWreath(const Save *p);
void procession(const Game *g);
void gannetFlock(const Game *g);
void countryLife(const Game *g);
void bustleScene(const Game *g);
void greywaterBanks(void);
void spray(const Game *g);
void soil(int area, int x, int z);
bool partyCamera(const Game *g);
bool celebrating(const Game *g);
bool inView(float x, float z, float radius);
bool blocksView(const Game *g, V top, float halfWidth);
// Scratch arrays have space for n elements each. Zero requests unindexed submission.
int packRoom(const Vertex *input, int n, Vertex *out, uint16_t *order);
void room(int area);
float airEnds(void);
int leftCount(void); // See leftbehind.c
int leftAt(int i, int *wall, float *along);
void imprint(const Game *g, V at, float angle, int role, float phase, float step, float point);
void glassRoom(const Game *g);
bool glassView(const Game *g);
void shelter(int area);
void serveBreakfast(const Game *g);
void brassGift(V position, float size, int stamp);
void innLadle(int stamp);
void furnishings(const Game *g);
void buildBays(void);
void readerCamera(const Game *g);
void roomCamera(const Game *g);
void nookFurniture(const Game *g);
void shelfPieces(const Game *g);
V shelfCenter(int spot);
void hud(Game *g);
void starCeiling(const Game *g);
void rect(int x, int y, int w, int h, Color c, int alpha);
void label(int x, int y, int size, Color c, const char *fmt, ...)
    __attribute__((format(printf, 5, 6)));
void logo(void);
void sparkle(V pos, float t, float r, Color col);
void coverScene(Game *view);
void coverCamera(const Game *g);
bool coverTraveler(const Game *g);
void coverCompany(const Game *g);
void tri(V a, V b, V c, Color col);
#if defined(__APPLE__)
#include "../../ios/Rendering/DFMaterials.h"
#include "../../ios/Rendering/DFEffects.h"
#include "../../ios/Rendering/DFInterior.h"
static inline void appleMaterial(int first, unsigned char tag) {
    for (int i = first; i < nv; ++i)
        verts[i].a = tag;
}
void appleVillageEffects(int index, float time, float daylight);
float appleRainFloor(int area, float x, float z);
void appleWater(int first);
void appleWaterLevel(int first, float y);
void meadowBlade(V foot, V head, float dx, float dz, Color color);
void meadowFlower(V base, float height, float lift, Color color);
#endif
void quad(V a, V b, V c, V d, Color col);
void wingCamera(const Game *g);
void shepherdHollow(const Game *g);
void copperLine(const Game *g);
void cableCamera(const Game *g);
void lineHud(const Game *g);
void brakeCart(const Game *g, int site);
void cartCamera(const Game *g);
void cartHUD(const Game *g);
void box3(float x, float y, float z, float w, float h, float d, Color c);
// Opaque, moving solids in world coordinates only. Never bake these into a retained mesh.
void viewedBox(float x, float y, float z, float w, float h, float d, Color c);
void taper(float x, float y, float z, float r, float top, float h, int n, Color c);
void limb(V a, V b, float r, float t, int n, Color c);
void linkBeam(V a, V b, float r, float t, int n, Color c);
void dialLights(const Game *g);
Color shade(Color c, float k);
// Something that's drawn the same way every frame. The first time, draw it
// between stillAgain, which says no, and stillKeep. After that the graphics
// chip has it, until the look changes. Anything that alters the shape belongs
// in the look.
typedef struct {
    int start, count, room, from;
    unsigned look, shelf;
    V lo, hi;
#ifdef DF_IOS_PORT
    bool keepShadow; // Offscreen geometry can shade the visible floor.
#endif
} Still;
bool stillAgain(Still *s, unsigned look);
void stillKeep(Still *s);
void clearStills(void);
void freeStills(void);

void recordFrame(void);
bool visiting(const Game *g);
void showSignal(const Game *g);
void showWildlife(const Game *g);
void workScene(const Game *g);
void goalMarker(float x, float y, float z, Color c);
bool faunaFramed(float x, float y, float z);
void showWings(const Game *g);
void listeningWood(const Game *g);
void glassTrail(const Game *g);
void hoofMark(int area, Point at, float angle, float width, Color ink, int toes);
void keepsakePortrait(const Game *g);
void keepsakePanel(const Game *g);
void goldenBand(const Save *p, V at, float size, float spin, bool detailed);
void guidePortrait(Game *g);
void sketchView(const Game *g);
void guidePanel(Game *g);
void sketchMeter(const Game *g);
void portraitPet(Game *g);
void petSitting(const Game *g, int pet);
int showing(const Game *g, int place); // Pretty things on, or being tried on
int rowansPost(const Save *p, int blanket, int antlers);
void fittingScene(const Game *g);
void partyMembers(Game *g);
void friendPanel(Game *g);
void cupPanel(const Game *g);
void braidPanel(const Game *g);
void drawPockets(const Game *g);
bool pocketsCamera(const Game *g);
void foes(Game *g);
void showMarks(const Game *g);
void danger(const Game *g);
void pipes(const Game *g);
