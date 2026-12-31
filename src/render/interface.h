#pragma once
#include "render.h"

#define CREAM 0xfff2d6
#define GOLD 0xffcc69
#define INK 0x10182d
#define TEAL 0x81e6d3
#define MUTED 0xb7c6d7
#define SELECTED 0x336468
#define RUST 0xff976c
enum Icon {
    I_BLADE,
    I_BOW,
    I_SPARK,
    I_SHIELD,
    I_COMPASS,
    I_HAMMER,
    I_HEART,
    I_LEAF,
    I_COIN,
    I_TEA,
    I_BLOOM,
    I_FISH,
    I_HOME,
    I_PIN,
    I_BELL,
    I_LAMP,
    I_CROWN,
    I_PACK,
    I_BOOK,
    I_CHECK,
    I_MOON,
    I_SUN,
    I_PEOPLE,
    I_PAW,
    I_RUSH,
    I_FAR,
    I_MEND,
    I_WARD,
    I_UPDRAFT,
    I_STOVE,
    I_BEZEL,
    I_LOCK
};
static inline bool combatBanner(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI && g->bout.running && g->bout.remembers) return true;
#endif
    // Covering the last passenger has no targetable foe. Keep the
    // active defence legible even if the saved quest points outside.
    if (g->p.area == TOLL_CUT && (g->patrol.engaged || g->patrol.regroup))
        return true;
    return g->p.area != TRAINING && g->fight.conflict && frameOpponent(g) >= 0;
}

enum { LEAF_WIDTH = 248, LEAF_HEIGHT = 216 };
void fieldPlate(int id, int x, int y, int stage);
void fieldBookPanel(const Game *g);
void rufusPanel(const Game *g);
void turnPanel(const Game *g);
void breakfastPost(const Game *g);
void tinPrint(int x, int y, int tin, int step, Color light);
void slatePanel(const Game *g);
void gatePanel(const Game *g);
void settingPanel(const Game *g);
// UI coordinates, with z down the screen. Batched with the text atlas.
void inkFace(Point a, Point b, Point c, Color ink, int alpha);
void switchPanel(const Game *g);
void roadPanel(const Game *g);
void marchPanel(const Game *g);
void trackPanel(const Game *g);
void choirPanel(const Game *g);
void printPanel(const Game *g);
void coverPanel(const Game *g);
void playedTime(const Save *p, char *out, int size);
int storiesTold(const Save *p);
void travelsPanel(const Game *g);
void penPanel(const Game *g);
void cordStrip(int x, int y, int w, int rise, int h, Color tint);
void icon(int x, int y, int size, int id, Color tint);
void panel(int x, int y, int w, int h);
void row(Game *g, int i, int x, int y, int w, const char *name);
void farMapPanel(const Game *g);
void fineryPanel(const Game *g);
void tricksPanel(const Game *g);
int textWidth(const char *text, int size);
int paragraph(const char *s, int x, int y, int width, Color c);
int proofParagraph(const char *s, int x, int y, int width, Color c);
bool folkFits(int plate); // Name, place and words, on one page
bool spyFits(int k);
void signBoard(const Game *g);
void waybill(const Game *g);
void haulPanel(const Game *g);
void innPanel(const Game *g);
void sweetPanel(const Game *g);
void moneyPanel(const Game *g);
void stewPanel(const Game *g);
void fishBook(const Game *g);
void showPanel(const Game *g);
void showScene(const Game *g);
void showOff(const Game *g);
int goodsIcon(int id);
Color goodsTint(int id);
void plansPanel(const Game *g);
void questionPanel(const Game *g);
void clubPanel(const Game *g);
void emberPanel(const Game *g);
void deepPanel(const Game *g);
void placeList(const Game *g);
void discoveryDot(int x, int y, bool recorded);
const char *bearing(Point a, Point b);
void rosePanel(const Game *g);
void sailPanel(const Game *g);
void albumPanel(const Game *g);
void questionsPanel(const Game *g);
void talesPanel(const Game *g);
void quiltPreview(const Game *g);
void skyMap(const Game *g);
void mailPanel(const Game *g);
void skyHUD(const Game *g);
void flightControls(void);
enum { RISK_LEFT = 1, RISK_RIGHT = 2, RISK_ABOVE = 4, RISK_BELOW = 8 };
int threatEdges(const Game *g);
void reticle(const Game *g, int weaponId);
int questIcon(int id);
void whatNextPanel(const Game *g);
bool ideaFits(const Game *g, Idea it);
bool proofNotices(const Save *p);
bool proofArmory(void);
bool proofSeeds(void);
const char *questRegion(int id);
void contentsPanel(const Game *g);
void workPanel(const Game *g);
void lookMeter(const Game *g);
void recapPanel(const Game *g);
void tripPanel(Game *g);
void personalGuide(const Game *g);
// Journal prints, three loose drawings and a view of the wood before the word.
enum {
    SLEEPING_MAIL = STORY_PRINTS,
    TREE_PATTERN,
    WHEEL_PATTERN,
    THORN_LAMP_PRINT,
    PRINT_COUNT = FOLD_PRINT + 1,
    PRINT_COLS = 8,
    PRINT_ROWS = (PRINT_COUNT + PRINT_COLS - 1) / PRINT_COLS,
    PRINT_W = 168,
    PRINT_H = 192
};
_Static_assert(THORN_LAMP_PRINT + 1 == STEP_PRINT && PRINT_ROWS == 18, "Check the last row of chapter prints");
void drawChapterAt(int x, int y, int w, int h, int i);
void drawChapter(int x, int y, int i);
void jigsawSheet(int x, int y, int w, int h, int plate, int side, const signed char *order, int gap);
void gamesPanel(const Game *g);
void swatchPanel(const Game *g);
Color choiceInk(int k, int c);
void drawJournal(Game *g);
void surveyPanel(const Game *g);
bool mapTrail(Game *g,int (*mx)(float),int (*my)(float),bool local);
void regionMap(Game *g);
void spotCard(const Game *g, int site, int x, int y, int left, int top);
void nextDeed(const Game *g, int quest, int x, int y, int width);
void lookingAt(Game *g, void (*draw)(Game *));
void atlasView(Game *g);
void atlasWindow(int u, int v, int pixels, float left, float top, float size);
void flagSymbol(int k, int x, int y, int size);
const char *markAction(const Save *p, int k, char *text, size_t n);
void marksPanel(const Game *g);
void showAct(const Game *g);
void paradeHUD(const Game *g);
void lessonPanel(const Game *g);
void armory(Game *g);
void fittingPanel(const Game *g);
void revealPanel(Game *g);
void icePanel(const Game *g);
void sluicePanel(Game *g);
void recitalPanel(Game *g);
void drawShop(Game *g);
void loomPanel(Game *g);
void skyRoadLine(int (*x)(float), int (*y)(float));
void herdPanel(const Game *g);
void potteryPanel(const Game *g);
void bedsidePanel(const Game *g);
void roomPanel(const Game *g);
void pantryPanel(Game *g);
