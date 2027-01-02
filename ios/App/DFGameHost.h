#pragma once
// Shared game host used by the iOS view controller (and testable from host
// tools). Owns the canonical Game, fixed-step accumulator and Metal surface.
#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>
#include <stdint.h>

// dataDir is the writable Application Support directory; resourcesDir holds
// manifest.txt and the generated blobs. Returns 1 on success.
int dfHostStart(const char *dataDir, const char *resourcesDir);
void dfHostStop(void);
#ifdef DF_MEASURE_JOURNEY
// Measurement builds only. Begin with a fresh, isolated profile.
void dfHostBeginJourney(void);
const char *dfHostJourneyName(void);
int dfHostJourneyTicks(void);
int dfHostJourneyTotal(void);
// Byte counts for interpreting file-backed memory, never an address.
typedef struct { unsigned step, page, first; } DFJourneyLayout;
DFJourneyLayout dfHostJourneyLayout(void);
const char *dfHostJourneyError(void);
#endif
// Advance simulation/render and present into a CAMetalLayer (may be NULL for
// offline frame runs). dt is seconds between display targets.
void dfHostFrame(double dt, void *metalLayer, void *drawable, double budgetMs);
void dfHostNoteTouch(bool active);
void dfHostNoteGripBuild(void);
// Requests made to UIKit since the previous frame, for profile runs.
enum DFTouchCue {
    DFStickCue=1, DFSkillCue=2, DFGearCue=4, DFLowerCue=8,
    DFDrawCue=16, DFTollCue=32, DFEnableCue=64, DFCallCue=128, DFSceneCue=256, DFEyeCue=512
};
void dfHostNoteCue(enum DFTouchCue cue);
// Lifecycle: safe to call repeatedly. Pauses simulation/audio and clears
// pending input; resume resets timing so no backlog is simulated.
int dfHostStartAudio(void);
#ifdef DF_REPLAY_AUDIT
uint32_t dfHostMusicPosition(void);
#endif
void dfHostPause(void);
void dfHostReleaseFrames(void);
int dfHostGraphicsPressure(void);
int dfHostGraphicsInterrupted(void);
// Release and rebuild only the renderer on the display thread.
// No simulation advances while graphics are unavailable.
void dfHostReleaseRenderer(void);
int dfHostRestoreRenderer(void);
void dfHostResume(void);
// Current logical presentation area (640x480) and drawable geometry for
// overlays/layout. Updated by the view controller.
void dfHostSetSurfaceSize(double pointW, double pointH, double drawableW,
                          double drawableH, double scale, double safeLeft,
                          double safeRight, double safeTop, double safeBottom);
// The requested display rate and quality limit never change saved settings.
typedef struct { int hz, qualityCap; } DFDisplayPlan;
DFDisplayPlan dfHostDisplayPlan(int maxHz, int thermal, bool lowPower);
void dfHostConfigureDisplay(int hz, int qualityCap);
bool dfHostFastMotion(void);
// Diagnostics / tests.
const void *dfHostGame(void);
int dfHostReady(void);
const char *dfHostError(void);
int dfHostPage(void);
enum DFFlightInput { DFNoFlight, DFCruiseFlight, DFGuardFlight };
enum DFScreen { DFMenu, DFPlay, DFTalk, DFPause, DFOptions, DFReel, DFBand, DFSkate };
typedef struct {
    // target is the offered site plus one, or zero when nothing is in reach.
    int screen, context, row, target, flight;
    int armed, home, titleSettings, zoom, analog, rotatable, preview, portrait, lesson, scrollable;
    double x, y, scale;
    // Full bounds for controls that can use the space beside a corner camera.
    double screenWidth, screenHeight;
    double atlasX, atlasZ, atlasScale, atlasRight, rowPitch;
    double plateX, plateY, plateStep;
} DFTouchLayout;
DFTouchLayout dfHostLayout(void);
// Named centers are in safe UIKit points. The view and the host checks
// share the exact geometry, including the optional equipment palette.
enum DFControl {
    DFGuide, DFGear, DFBook, DFPauseButton, DFMapButton, DFUse, DFDodge,
    DFJump, DFRun, DFGuard, DFRoom, DFAttack, DFCast, DFShoot,
    DFFace, DFItem, DFBladeSlot, DFBowSlot, DFDraw, DFStaffSlot, DFMaulSlot,
    DFJoystick, DFControlCount
};
typedef struct { double x, y, size; } DFControlFrame;
enum DFHandTool { DFNoTool, DFBladeTool, DFBowTool, DFStaffTool, DFMaulTool };
enum DFChargeCue { DFNoChargeCue, DFBowReady, DFMaulReady };
enum DFSignal { DFUnlit, DFCharge, DFCharged, DFTimingWindow, DFRecover, DFBlocked, DFCalling, DFAwaitCall };
typedef struct { int signal; float progress; } DFActionMeter;
enum DFGuardSkill {
    DFGuardNone, DFGuardWheel, DFGuardWeave, DFGuardReply, DFGuardHeal,
    DFGuardFrost, DFGuardLull, DFGuardGlow, DFGuardGrow
};
typedef struct {
    DFActionMeter meter[DFControlCount];
    int skill[DFControlCount];
    int tool, bowDrop, chargeCue;
    bool walkButton, toggleRun, stickRun, steady, maul, rail, canLook;
    bool riding, callRowan, settledHollow;
} DFPlayState;
DFPlayState dfHostPlayState(void);
typedef struct {
    DFControlFrame controls[DFControlCount];
    // Lower context actions use game coordinates inside the HUD.
    int promptX, promptY, promptWidth, promptHeight;
    bool movementRight;
} DFControlPlan;
DFControlPlan dfPlayLayout(DFTouchLayout hud, double left, double top, double width,
                           double height, bool expanded);

// The editor and live overlay use the same safe frame, control centers,
// reserved HUD rectangles and touch boundaries. Edit the fully armed plan,
// then hide unused controls without moving the remaining buttons.
typedef struct { DFTouchLayout hud; double left, top, width, height; } DFControlSpace;
// Use the unclamped travel in points to distinguish a full walk from a run.
bool dfControlSprint(double distance,double radius,bool wasRunning);
// Only a forward throw requests speed. Turning and braking still use the full disc.
bool dfControlBoost(double x,double forward,double radius,bool boosted);
// A Run contact can drive the stick until the movement thumb joins.
// Its camera role then lasts through release, even if the stick lifts.
typedef struct {
    double x, y, turn, tilt; // origin in points, camera rates per simulation tick
    bool camera, dragging;
} DFRunDrag;
DFRunDrag dfControlRunDrag(DFRunDrag contact,double x,double y,bool stick);
// Horizontal displacement after the contact's seven-point slop.
typedef struct { double travel, turn; } DFBowSweep;
DFBowSweep dfControlBowSweep(DFBowSweep contact,double dx,double elapsed,bool drawn);
DFControlPlan dfControlDefaults(DFControlSpace space);
DFControlPlan dfControlPreset(DFControlSpace space, bool movementRight);
bool dfControlSwitchSides(DFControlSpace space, DFControlPlan *plan);
int dfControlWeapon(int slot);
bool dfControlAddGear(DFControlSpace space, DFControlPlan *plan);
bool dfControlAddRowan(DFControlSpace space, DFControlPlan *profile);
DFControlPlan dfControlVisible(DFControlPlan plan, DFTouchLayout hud, bool expanded);
// The equipped weapon can already shoot or cast on the center control.
void dfControlEquipment(DFControlPlan *plan, const DFPlayState *state, bool expanded);
bool dfControlValid(DFControlSpace space, const DFControlPlan *plan);
bool dfControlSquare(int slot);
bool dfHostTakeLayoutRequest(void);
bool dfHostFeedback(void);
void dfHostSetFeedback(bool on);
void dfHostSetControlFrames(const DFControlPlan *visible);
int dfControlHit(const DFControlPlan *plan, double x, double y);
// Slide destinations follow the active grip, including swapped buttons.
typedef struct { int slot, skill; bool expired; } DFGuardAim;
int dfBowTarget(const DFControlPlan *plan,const DFPlayState *state,int selected,double x,double y);
DFGuardAim dfGuardAim(const DFControlPlan *plan,const DFPlayState *state,DFGuardAim aim,double x,double y);
int dfGuardButton(int skill);

typedef struct { double x, y, w, h; const char *name,*status; bool selected; } DFMenuItem;
int dfHostMenuItem(int index, DFMenuItem *item);
enum { DFVitals, DFObjective, DFReading, DFChart, DFAlert, DFReadoutCount=DFAlert+8 };
int dfHostReadout(int kind, DFMenuItem *item);
// Region slots can be reused while a finger is down. Keep a copy of the
// interaction, including the current site, without keeping a pointer into a frame.
typedef struct {
    int hit, context, site, kind, value, button;
    // A fixed action can apply to a different purchase or pack entry.
    int row, choice, variant;
    bool rotates;
    char name[96];
} DFTapTarget;
DFTapTarget dfHostTapTarget(int hit);
bool dfHostTapCurrent(DFTapTarget start);
bool dfHostLift(DFTapTarget target, double x, double y);
int dfHostTap(double x, double y);
int dfHostHit(double x, double y);
// The scene follows the rendered camera, independent of the HUD safe area.
typedef struct { int subject, context; char action[96]; } DFSceneTarget;
DFSceneTarget dfHostSceneHit(double x,double y);
bool dfHostSceneLift(DFSceneTarget start,double x,double y);
int dfHostSceneCount(void);
bool dfHostSceneItem(int index,const DFControlPlan *plan,DFSceneTarget *target,DFMenuItem *item);
int dfHostReadingTap(double x, double y);
bool dfHostPostLook(double x,double y);
int dfHostPress(double x, double y);
bool dfHostKeepPress(int button,double x,double y,double distance);
int dfHostAltitude(int held,double x,double y);
int dfHostKey(int prior, double x, double y);
int dfHostScrub(int hit, double x);
int dfHostSliderPercent(int hit);
void dfHostAdjustSlider(int hit, int direction);
int dfHostReelStart(int hit, double x, double *cursor, double *span);
void dfHostScroll(int horizontal, int steps);
void dfHostZoom(int steps);
void dfHostPoint(float x, float z);
void dfHostSlide(double x,double y,double span,double dx,double dy);
void dfHostSetReduceMotion(bool enabled);
void dfHostTurn(double radians);
void dfHostMap(void);
void dfHostCancel(void);
int dfHostSelectScout(void);
// Optional performance capture. Consists only of counters, no player data.
int dfHostProfile(const char *path);
void dfHostSetController(int active, unsigned buttons, float lx, float ly, float rx, float ry,
                         float lt, float rt);
#ifdef __cplusplus
}
#endif
