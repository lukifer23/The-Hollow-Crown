#pragma once
#include "game.h"
#include <SDL.h>
typedef struct {
    float x, y, z;
    unsigned char r, g, b, a;
} Vertex;
typedef struct {
    float x, y, z;
} V;
typedef struct {
    float frame, sim, render, present;
    int rss, tris, calls, cells, actors, streamKiB, geometryKiB;
    float streamMs, lastStreamMs, prepareMs, uploadMs;
    int uploadBytes, residentKiB, texturesKiB, residentMaps, cacheHits, prepared, evicted;
    int gateCells, gatePending, gateMiss, gateCancelled;
    int nearCells, farCells, cachedCells, cellLoads, cellDrops, waitingCells, cellBytes;
    int terrainKiB, paintKiB;
    float cellCpuMs, cellUploadMs;
} Stats;
extern Stats stats;
enum { PILOT_MID = 199 };
extern V eye;
extern float yaw, pitch, day, lensScale;
extern const Color coats[DYES_COAT], hairDyes[DYES_HAIR], complexions[SKIN_TONES];
extern int resolution[4];
extern Vertex verts[90000];
extern int nv;
bool renderer(const Game *start);
bool frame(Game *g);
void capture(const char *name);
void shutdownGL(void);
void scene(Game *g);
Color gemTint(int mark);
void firstArms(const Game *g);
V visorGlass(const Game *g);
void lightThreads(V source, const StarPath *stars, int age);
static inline bool packView(const Game *g) {
    return g->page == BOOK && g->bookTab == PACK && g->p.weapon;
}
void watchHouse(float x, float y, float z);
void trainingGround(bool small);
void modelAct(const Game *g);
void trainingMotion(const Game *g);
void demonstration(const Game *g);
void divePlume(int area,V root,float bearing,int age,bool crest);
void halfSwing(int area, V root, float yaw, int age);
void bellWave(int area, Point center, int age, bool perfect);
void broadhead(V tail, V tip, float scale, Color plume);
void projectile(const Game *g, float ground, const Missile *b);
static inline bool outfitView(const Game *g) {
    return g->page == BOOK && g->bookTab == OUTFITS;
}
static inline bool fittingRoom(const Game *g) {
    return g->page == CREATE || g->page == DRESSING || packView(g) || outfitView(g);
}
void surveyCamera(const Game *g);
void tippet(const Game *g);
void towpathLights(const Game *g);
void fishingScene(const Game *g);
void fishingHud(Game *g);
float actorHeight(int id);
bool portraitCamera(const Game *g);
void contact(int area, float x, float z, float w, float d, int density);
int finishContacts(void);
void weatherEffects(const Game *g, Weather w);
Color skyColour(Weather w);
float waterline(float x);
void buildLandmarks(int area);
void endLandmark(void);
void forestCell(int x, int z);
void woodTree(Tree t, float height);
void livingWood(const Game *g);
void wick(const Game *g);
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
void fieldPlants(int a, int x, int z);
void canopy(Tree b, float y);
void house(int index);
void villageDetails(int X, int Z);
void treerange(int i, int start);
void terrain(int area, int x, int z);
void wayside(int i,int j,bool small);
void roadworks(const Waymark *m,float y,bool small);
void windMachines(const Game *g);
void verge(int i,int j);
void countryLife(const Game *g);
void greywaterBanks(void);
void spray(const Game *g);
void soil(int area, int x, int z);
bool inView(float x, float z, float radius);
void room(int area);
void shelter(int area);
void furnishings(const Game *g);
void hud(Game *g);
void rect(int x, int y, int w, int h, Color c, int alpha);
void label(int x, int y, int size, Color c, const char *fmt, ...)
    __attribute__((format(printf, 5, 6)));
void logo(void);
void tri(V a, V b, V c, Color col);
void quad(V a, V b, V c, V d, Color col);
void box3(float x, float y, float z, float w, float h, float d, Color c);
void taper(float x, float y, float z, float r, float top, float h, int n, Color c);
void limb(V a, V b, float r, float t, int n, Color c);
Color shade(Color c, float k);

void recordFrame(void);
bool visiting(const Game *g);
void showSignal(const Game *g);
void showWildlife(const Game *g);
void keepsakePortrait(const Game *g);
void keepsakePanel(const Game *g);
void goldenBand(const Save *p, V at, float size, float spin, bool detailed);
void guidePortrait(Game *g);
void sketchView(const Game *g);
void guidePanel(Game *g);
void sketchMeter(const Game *g);
void portraitPet(Game *g);
void partyMembers(Game *g);
void friendPanel(Game *g);
void foes(Game *g);
void showMarks(const Game *g);
void danger(const Game *g);
void pipes(const Game *g);
