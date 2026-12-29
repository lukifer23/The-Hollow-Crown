#pragma once

// The portrait is a lens on the ordinary pack. Only the cursor, the
// chosen view and a pending confirmation belong to this page.
enum { PORTRAIT_SELF, PORTRAIT_GEAR, PORTRAIT_SKILLS, PORTRAIT_MAGIC, PORTRAIT_ROAD, PORTRAIT_TABS };
enum { SITTING_ALONE, SITTING_DOG, SITTING_HARE, SITTING_DRAKE, SITTING_BIRD, SITTING_COUNT };
typedef struct {
    int tab, row;
    bool other, spare, detail, confirm;
    unsigned char study; // Gear, L2. Zero closes the inset. Never an equip request.
    float turn;
} Portrait;
