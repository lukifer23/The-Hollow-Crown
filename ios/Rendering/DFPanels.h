#pragma once
#include "../../src/render/interface.h"
#include "friends.h"

// The quilt uses its own view. Unmet house pets leave an object in
// their place. Frame the object but reserve dragging for a live sitter.
static inline bool dfFriendPage(const Game *g) {
    return TOUCH_UI && g->page==BOOK && g->bookTab==FRIENDS && g->row!=PETS;
}
static inline bool dfFriendPortrait(const Game *g) {
    return dfFriendPage(g) && (g->row==HARE || g->row==FIRST_LODGER+ANDARNA_PET ||
                               friendKnown(&g->p,g->row));
}

// Shared touch panel geometry, typography and list controls.
// Five stacked rows fit below the crest. Lift the whole shelf together
// on displays with fewer than 341 usable landscape points.
static inline int dfShelfLift(void) { return TOUCH_UI && appleDisplay.minTap>62 ? 26 : 0; }
static inline int dfShelfPitch(void) { return dfShelfLift() ? 69 : 62; }
void dfLowSong(const SongPanel *song,bool out,int need,const char *line);
void dfHushwater(const Game *g);
void dfPanelPadding(void);
void dfPanelPaper(int width);
void dfPanelDivider(int width,int y);
int dfPanelRows(int height,int requested);
void dfPanelTrack(int x,int y,int h,int first,int count,int rows);
int dfPanelLines(const char *text,int width);
int dfPanelWrap(int x,int y,int width,int lines,const char *s,Color tint);
void dfLocalIndex(Game *g);
void dfLocalPoints(const Game *g,int (*x)(float),int (*y)(float));
void dfLocalActions(const Game *g,bool selected);
void dfSpotNote(const Game *g,int site,int left,int top,const char *title,const char *kind,bool danger);
void dfRoadPicture(int x,int y,int w,int h);
void dfWorldPicture(int x,int y,int w,int h);
void dfWorldPanel(const Game *g,const unsigned char badges[FAR_STOPS]);
void dfPeoplePanel(const Game *g);
void dfPlacesPanel(const Game *g);
void dfMapButtons(const Game *g,bool regional,bool selected,bool route);
void dfRegionCard(const Game *g,const char *name,const char *text,float range);
void dfRegionGuide(const Game *g,bool routed,bool sky,const char *sheet,int dest,Point at);
void dfMirror(const Game *g,const char *who,const char *const keys[],const char *const values[],
              const Color picks[]);
void dfNamePanel(const Game *g);
void dfMirrorPose(const Game *g,float *angle,float *zoom);
void dfBookTabs(const Game *g,const char *const names[],const int icons[]);
void dfChapters(Game *g,int slot,int count);
void dfEquipment(Game *g);
void dfOutfits(const Game *g);
float dfFriendZoom(const Game *g);
void dfFriendCamera(const Game *g);
void dfFriendPages(const Game *g);
void dfFriendTitle(const char *name,const char *kind);
void dfPetCommands(const Game *g,const char *beforeTreat);
void dfLodgerCommands(const Game *g,int pet);
void dfPetNotes(const Game *g,int current,int next);
void dfFriendLead(const Game *g,const char *name);
void dfMarket(const Game *g,const char *(*foundNear)(int));
void dfLesson(const Game *g,const char *name);
void dfFinery(const Game *g,const char *const who[],const int marks[]);
void dfFooterButton(int width,int index,int count,const char *text,int command);
void dfMoney(const Game *g);
void dfInnLedger(const Game *g);
void dfCaravan(const Game *g);
void dfPantry(const Game *g);
void dfConversation(const Game *g);
void dfAlbum(const Game *g);
int dfPatchGlyph(int index);
void dfShotMark(V a,V b,float angle,float width,int piece,Color tone);
void dfBlowMark(int area,const Enemy *e,float reach,Color tone);
void dfBattleStrip(const Game *g,int id,const char *equipment,const char *plus);

void dfSaveBadge(int usedWidth);
void dfOpponentBar(const Game *g,int id,const char *message,const char *move);
void dfOpponentCue(const char *cue,Color tint);
void dfBeginMessages(const Game *g);
void dfWelcome(const Game *g);
void dfRivalBar(const Game *g);
bool dfRivalMessageShown(const Game *g);
void dfReserveMessage(int x,int y,int w,int h);
void dfPerchCard(const Game *g,const char *name,const char *story,const char *action,bool flight);
void dfSailbackControls(const Game *g);
void dfGustWarning(const char *message,Color tint,int ticks,int duration);
void dfStudyMeter(const char *name,const char *status,int ticks,int duration,Color tint,bool pulses);
bool dfLinkNumber(int *x,int *y);
void dfFoePointer(int kind,int x,int top,float pixelsPerMeter,Color tint);
void dfPlayMessage(int symbol,Color tint,const char *text,const char *detail,int preferredY);

void directionArrow(int x,int y,int dx,int dy,Color tone);
void dfArrowButton(int x,int y,int side,int key,const char *title);
void dfWindPost(const Game *g,int post,int symbol,const char *turn,float distance,int delivered);
void dfPostBag(const Game *g,int post,int symbol);
void dfFlightMessage(const Game *g,const char *title,const char *body,int symbol);
void dfFlightNotes(void);
void dfNightPlan(const Game *g);
void dfNightLamps(const NightRun *n);
void dfNightControls(const NightRun *n,const char *message);
void dfReplyControls(const NightRun *n);
void dfSignChoice(bool found);
void dfThunder(const PeakTrip *k,bool asking,int thunder);
void dfTricks(const Game *g,int pet,const char *whose);
void dfStageBoard(const Game *g);
void dfStageAfter(const char *title,const char *text,const char *next,const char *action);
void dfStageChoice(const Game *g,const char *title,const char *text,const char *a,const char *b);
void dfRoadPanel(const Game *g);
void dfWaterLight(const Game *g);
void dfBandPanel(const Game *g,const Color *rainbow);

void dfSwatchBook(const Game *g,const char *words);
void dfTableChoices(const Game *g,int rows,const int *icons,const char *const names[],
                    const char *const how[],const char *words,int complete);
void dfCaseNotes(const Game *g,unsigned bits,const char *title,const int symbols[],
                 const char *const links[],const char *action);
void dfCaseChoices(const char *const names[],int n,int row,int y);
void dfCaseRoom(const FileView *f,const char *shade,const char *cloth);
void dfCaseClock(const FileView *f,int hour,int minute,const char *hint);
void dfPanControls(const Game *g,int hint);
void dfBirthday(const Game *g,int next);
