#pragma once
#include <stdbool.h>
// ObjC-safe bridge to the input model. Deliberately avoids including game.h
// (whose Point typedef collides with Apple's MacTypes.h in ObjC++ files).
#ifdef __cplusplus
extern "C" {
#endif

enum {
    DF_BIT_A = 1 << 0, DF_BIT_B = 1 << 1, DF_BIT_X = 1 << 2, DF_BIT_Y = 1 << 3,
    DF_BIT_L = 1 << 4, DF_BIT_R = 1 << 5, DF_BIT_SPRINT = 1 << 6, DF_BIT_SHOT = 1 << 7,
    DF_BIT_UP = 1 << 8, DF_BIT_DOWN = 1 << 9, DF_BIT_LEFT = 1 << 10, DF_BIT_RIGHT = 1 << 11,
    DF_BIT_START = 1 << 12, DF_BIT_SELECT = 1 << 13, DF_BIT_WONDER = 1 << 14,
    DF_BIT_BLADE = 1 << 15, DF_BIT_BOW = 1 << 16, DF_BIT_STAFF = 1 << 17, DF_BIT_MAUL = 1 << 18
};

// A single finger can hold the original Guard and Shoot chord.
enum { DF_DRAW_CHORD = DF_BIT_L | DF_BIT_SHOT };
enum DFBowDrop { DFBowNoDrop, DFBowRoll, DFBowLower };
void dfTouchRowan(bool dismount);
void dfTouchStopWhistle(void);
void dfTouchBowHover(int choice);
int dfTouchBowTarget(void);
void dfTouchBowRelease(int choice);
// Only the dedicated travel stick can ask the camera to follow.
// Analog activities and secondary button drags keep their own axes.
void dfTouchSetStick(float x,float z);
void dfTouchSetStickLook(float x,float y);
void dfTouchSetLooking(int active);
void dfTouchSetCameraFollow(int follow);
int dfTouchCameraFollow(void);
void dfTouchSetMove(float x, float z);
void dfTouchSetHeld(unsigned buttons);
// Pass only the other fingers in buttons. Draw owns its own chord.
void dfTouchSetContacts(unsigned buttons,int draw);
void dfTouchSetReel(int active, float cursor);
void dfTouchTap(unsigned bit);
void dfTouchGuardRelease(unsigned action);
void dfTouchAddLook(float turn, float tilt);
void dfTouchSetRunLook(float turn,float tilt);
void dfTouchCancelShot(void);
void dfTouchCancel(void);
void dfControllerSetActive(int active);
void dfControllerSetMove(float x, float z);
void dfControllerSetHeld(unsigned buttons);
void dfControllerAddLook(float turn, float tilt);
void dfControllerCancel(void);
int dfHostPage(void);

#ifdef __cplusplus
}
#endif
