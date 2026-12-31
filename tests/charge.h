#pragma once
#include "pilot.h"

void palaceChecks(void);
void gloveChecks(void);
void whiteChecks(void);
void practiceChecks(void);
void fieldcraftChecks(void);
void palaceWalk(bool old);
void practiceWalk(bool old);
void distantBell(void);
void wheelChecks(void);
void settingChecks(void);
void wheelWalk(bool old);
void whistleWalk(void);
void patrolWalk(bool old);
void watchChecks(void);
void driverChecks(void);
void driverWalk(bool old);
void scullWalk(void);
void sameHandles(void);
void parcelWalk(bool old, bool inn);
void parcelChecks(void);
void buttonChecks(void);
void slateChecks(void);
void lampChecks(void);
void postRoadChecks(void);
void lastPostChecks(Game *t);
void surveyWalk(bool old);
void haresWalk(void);
void lettersWalk(bool east, bool mature);
void lampsWalk(bool old);
void lateLamps(void);
void dinahWalk(void);
void keysWalk(void);
void buttonWalk(bool old);
void waysideWalk(void);
void goodHandsWalk(void);
void captainsRoundWalk(void);
void oneLampWalk(void);
void shelterWalk(bool old);
void tollWalk(void);
void cloudWalk(void);
void newPupils(void);
void oldPortrait(void);
void portraitChoices(Save p);
void fittingWalk(void);
void settingWalk(bool old);

// A quiet answer after the jaws repair. The bakery has the first fire,
// so the first pull lights the other two houses.
static inline void keepKey(Save *p) {
    p->ember |= ENTERED_EMBER;
    p->ashbank = BREAD_DELIVERED;
    p->bellows = GREY_DELIVERED;
    p->debt = HEARING_SETTLED;
    p->furnace = DAWN_JAWS | MET_MALKA;
    p->audience = INTO_RELAY | READ_WRIT | TRIED_BRICK | OATH_MADE | SEALED_REPLY * ANSWER_STEP |
                  0x25a5u * PULL_STEP;
    assert(validAudience(p) && palaceOpen(p));
}

static inline void upTheTower(Save *p) {
    keepKey(p);
    p->palace = INTO_COURT | FIRES_EVEN | DOWN_PLUMB | FIRST_GEAR | LAST_GEAR |
                BY_CREWS * LOW_STEP | BY_CREWS * HIGH_STEP | SEEN_TABLE | STREET_FIRES;
    assert(validPalace(p));
}
