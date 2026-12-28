#include "game.h"

_Static_assert((int)WING_PAGES == (int)SMALL_KINDS && LEAF_ECHO - LEAF_FAN + 1 == SMALL_KINDS,
               "One stable page per visitor");

// Root paths lie in the shadow of the upper canopy. At other flowers
// the night visitors exchange places with the day visitors at twilight.
int insectAt(const Bloom *b, int minute) {
    if (b->host == HUMMING_FERN || minute < 360 || minute >= 1080)
        return HUSH_MOTH;
    return b->host == SILVER_REED ? DARNER : FAN;
}

// Keep this historical list independent of the current population.
#define LOC(n) (1u << (n))
static const unsigned banks = LOC(WEST_MILL_DISTRICT) | LOC(BELL_STREAM) | LOC(GREYWATER);
static const unsigned beds = LOC(BRINDLEWICK_LANES) | LOC(WEST_MILL_DISTRICT) | LOC(BELL_STREAM) |
                             LOC(GOLDEN_DISTRICT) | LOC(GREEN_LEAS) | LOC(OX_ROAD) |
                             LOC(WILLOWS_DISTRICT) | LOC(GREAT_WOOD) | LOC(STONE_WAY) |
                             LOC(DEEP_CUT) | LOC(LAUREL_DISTRICT);
bool validWings(const Save *p) {
    for (int k = 0; k < SMALL_KINDS; k++) {
        unsigned stamp = p->wings[k], d = stamp & LOCALE_BITS;
        if (!stamp)
            continue;
        if (!d || d >= LOCATIONS || (stamp & 0x8000))
            return false;
        bool night = stamp & DUSK_NOTED;
        if (k == HUSH_MOTH) {
            if (d == ROOT_EDGE) {
                if (stamp & RAIN_NOTED)
                    return false;
            } else if (!night || !((beds | banks) & LOC(d)))
                return false;
        } else if (night || !((k == FAN ? beds : banks) & LOC(d)))
            return false;
    }
    return true;
}
#undef LOC

static const Bloom *watch(const Game *g) {
    const Save *p = &g->p;
    if (g->stag.glass || g->moving || g->y || g->fight.conflict || g->attack || p->riding ||
        g->wild.progress || g->dodge || drawing(g) || g->page != PLAY || !outside(p->area))
        return NULL;
    FlowerBed nearby = localFlowers(p);
    const Bloom *match = NULL;
    float near = 6.8f;
    for (int j = 0; j < nearby.count; j++) {
        const Bloom *b = nectarBeds + nearby.ids[j];
        float x = b->at.x - p->x, z = b->at.z - p->z, d = dist(x, z);
        if (d > near || d < .69f || x * sinf(p->yaw) + z * cosf(p->yaw) < .876f * d)
            continue;
        if (!clear(p->area, p->x, p->z, b->at.x, b->at.z))
            continue;
        near = d;
        match = b;
    }
    return match;
}

// One watch is a short, uninterrupted look. No precision cursor, timed
// button press, attack or release of a companion is needed.
void studyWings(Game *g, Cmd c) {
    Wildlife *w = &g->wild;
    Save *p = &g->p;
    // While moving we immediately relax any group that was facing us.
    // Other idle observers look for a new subject four times per second.
    w->glass = 0;
    bool looking = (c.held & L) && !(c.hit & A);
    if (!w->spray && !looking && g->tick % 15)
        return;
    const Bloom *b = watch(g);
    if (!b) {
        w->spray = w->still = 0;
        return;
    }
    int minute = localMinute(p), k = insectAt(b, minute);
    // Start afresh on the minute when the visitors change places.
    int key = b->key * 4 + k;
    if (key != w->spray) {
        w->spray = key;
        w->still = 0;
    }
    if (looking)
        w->glass = (int)(b - nectarBeds) + 1;
    if (w->still >= FLOWER_STUDY)
        return;
    ++w->still;
    if (k == HUSH_MOTH && !g->sound) {
        if (w->still == 59)
            g->sound = WOOD_LOW;
        if (w->still == 82)
            g->sound = WOOD_HIGH;
        if (w->still == 105)
            g->sound = WOOD_HIGH;
    }
    int page = LEAF_FAN + k;
    if (w->still == 26 && !(p->wings[k] & ACTION_NOTED)) {
        if (!p->wings[k]) {
            p->wings[k] = b->district;
            if (minute < 360 || minute >= 1080)
                p->wings[k] |= DUSK_NOTED;
            if (weatherAt(p).rain > .25f)
                p->wings[k] |= RAIN_NOTED;
            p->latestNote = page + 1;
            g->leafStage[page] = PICTURE;
        }
        if (storyGuide(g) && !g->notice && !w->glass)
            note(g, k == FAN      ? "Orchard fan!   Hold L1 for a closer look"
                    : k == DARNER ? "Bell darner!   Hold L1 for a closer look"
                                  : "Hush moth!   Hold L1 for a closer look");
    }
    if (w->still == FLOWER_STUDY && !(p->wings[k] & ACTION_NOTED)) {
        p->wings[k] |= ACTION_NOTED;
        p->latestNote = page + 1;
        g->leafStage[page] = FIELD_NOTE;
        g->save = 1;
        if (!g->sound && k != HUSH_MOTH)
            g->sound = RUSTLE;
        if (!g->notice)
            note(g, "Field note!   Skills / X / Up");
    }
}
