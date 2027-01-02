#pragma once
#include "DFTouchInput.h"

// Same two visits in TouchChecks (resolve on-screen centres) and the
// command recorder (enter through the input adapter). Time starts on
// the first active step of each floor. Stop during the result card.
enum { InspectionTicks=320, HammerTicks=400 };
typedef void (*YardButton)(int);

static void inspectionInput(int tick,YardButton press,YardButton tap) {
    switch (tick) {
        case 0: press(A); break;
        case 52:
            dfTouchSetContacts(0,false);
            dfTouchSetMove(-.60f,1);
            break;
        case 102: case 150: case 208: case 304:
            dfTouchSetMove(0,0);
            break;
        case 106: case 152: case 158: case 168: case 212: case 228: case 306:
            tap(A);
            break;
        case 124: case 184: dfTouchSetMove(1,0); break;
        case 240:
            dfTouchSetMove(-1,-.68f);
            break;
    }
}

static void hammerInput(int tick,YardButton press,YardButton tap) {
    switch (tick) {
        case 0: dfTouchSetMove(0,-1); break;
        case 18:
            dfTouchSetMove(0,0);
            press(SHOT);
            break;
        case 66:
            dfTouchSetContacts(0,false);
            break;
        case 90:
            dfTouchSetMove(0,1);
            break;
        case 118: case 290: dfTouchSetMove(0,0); break;
        case 208:
            press(L);
            break;
        case 216:
            dfTouchSetContacts(0,false);
            break;
        case 264: dfTouchSetMove(-1,.415f); break;
        case 328:
            tap(L|A);
            break;
        case 334:
            tap(X);
            break;
    }
}
