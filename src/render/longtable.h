#pragma once
#include "callroom.h"
#include "pelt.h"

// Brindlewick's sailcloth, dark salt-stained elm and the copper roof
// of Brim's stove turn up again in the little ship seen from astern.
enum {
    ELM = 0x753e35,
    END_GRAIN = 0x492c37,
    TAR_LINE = 0x272a41,
    OCHRE = 0xe59b43,
    NAVY_PAINT = 0x1c4261,
    GREEN_PAINT = 0x198683,
    VANILLA = 0xffedbc,
    LIFE_RING = 0xd04231,
    WHITE_CAP = 0xbdfbdf
};
void seaCliffs(float t, bool clear);
void leadingLights(float t);
void shoreLights(float t, float sea, float offset);
void cutSail(const Frame *f, float w, float drop, float time, bool full);
