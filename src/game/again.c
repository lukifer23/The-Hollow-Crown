#include "game.h"
#include <string.h>

// These are saved as bits, so the order is for good. New coats go on the end.
static const int packed[TRUNK_COATS] = {FEATHER_MAIL, POST_RIDER, GLASSBINDER, STORMWEAVE,  PATCHWORK,
                                        SUN_HERON,    MOSSCLOAK,  WARDEN_SASH, FERRY_COAT,  SMITH_APRON,
                                        NIGHTCOAT,    BEACH_COAT, LAMP_CAPE,   DAWN_COAT,   STORY_COAT, STAR_CAPE, WARDEN_PLATE};
static const struct {
    const char *name, *words;
} souvenirs[SOUVENIRS] = {
    {"Wooden spoon", "From the green table. A good scraper."},
    {"Paper boat", "Folded out of a list of chairs."},
    {"Glass button", "The wonky one, off Marram's coat."},
    {"Very small chair", "Nod made it. It would suit a mouse."}};

const char *souvenirName(int id) {
    return souvenirs[id].name;
}
const char *souvenirWords(int id) {
    return souvenirs[id].words;
}
int souvenirOf(const Save *p) {
    return p->again >> KEEPSAKE_SHIFT & 3;
}
int journeysBefore(const Save *p) {
    return p->again >> JOURNEY_SHIFT & MOST_JOURNEYS;
}
bool broughtCoat(const Save *p, int id) {
    for (int i = 0; i < TRUNK_COATS; i++)
        if (packed[i] == id)
            return p->trunk >> (i + 1) & 1;
    return false;
}
bool broughtSign(const Save *p, int sign) {
    return (unsigned)sign < CLOAK_SIGNS && p->trunk >> (TRUNK_SIGNS + sign) & 1;
}
int coatsPacked(const Save *p) {
    int n = 0;
    for (int i = 0; i < TRUNK_COATS; i++)
        n += canWear(p, packed[i]);
    return n;
}
bool journeyDone(const Save *p) {
    return p->table & RANG_HOME;
}
// Everything a traveler takes round again. Whatever isn't named here starts
// from the beginning, which is the point of it.
Save dawnAgain(const Save *p, int souvenir) {
    Save q = {.z = -27, .hp = 100, .tea = 2};
    q.coat = p->coat;
    q.hair = p->hair;
    q.skin = p->skin;
    q.style = p->style;
    q.features = p->features;
    q.stitching = p->stitching;
    // Bring the reading preference, never the old destination. Zero
    // keeps following this handheld and each slot can change separately.
    q.guideChoice = p->guideChoice;
    q.outfit = p->outfit;
    q.finery = p->finery; // They were saved up for
    q.dressed = p->dressed;
    q.made = p->made & (DISHES_OUT - 1) & ~(((1u << 2 * TREE_LANTERNS) - 1) * HAS_LANTERN); // Anything you made yourself is yours for good
    q.made |= q.made ? SAW_SNOWFAIR : 0;
    memcpy(q.name, p->name, sizeof q.name);
    int times = journeysBefore(p) + 1;
    if (times > MOST_JOURNEYS)
        times = MOST_JOURNEYS;
    q.again = SECOND_DAWN | (p->table & SHARED_DAWN ? LAST_SHARED : LAST_RETURNED) |
              (unsigned)souvenir << KEEPSAKE_SHIFT | (unsigned)times << JOURNEY_SHIFT;
    for (int i = 0; i < TRUNK_COATS; i++)
        if (canWear(p, packed[i]))
            q.trunk |= 2u << i;
    // Three of the signs belong to everybody already.
    for (int i = SIGN_SWALLOW + 1; i < CLOAK_SIGNS; i++)
        if (knowsSign(p, i))
            q.trunk |= 1u << (TRUNK_SIGNS + i);
    return q;
}
bool validAgain(const Save *p) {
    unsigned k = p->again;
    _Static_assert(SIGN_HARE == 3 && CLOAK_SIGNS == 6, "the signs somebody has to give you");
    if (!k)
        return !p->trunk;
    if ((k & ~(unsigned)AGAIN_BITS) || !(k & SECOND_DAWN) || (p->trunk & ~TRUNK_BITS))
        return false;
    return !(k & LAST_SHARED) != !(k & LAST_RETURNED) && journeysBefore(p) &&
           (!(k & SAT_DOWN) || (k & ALL_LIGHTS) == ALL_LIGHTS);
}

int lightsFound(const Save *p) {
    int n = 0;
    for (int i = 0; i < LIGHTS; i++)
        n += p->again >> (8 + i) & 1;
    return n;
}
int nextLight(const Save *p) {
    for (int i = 0; p->again && i < LIGHTS; i++)
        if (!(p->again & (unsigned)FOUND_LIGHT << i))
            return i;
    return -1;
}
bool againOpen(const Save *p, int site) {
    if (site >= DAWN_LIGHT && site < DAWN_LIGHT + LIGHTS)
        return p->again && !(p->again & (unsigned)FOUND_LIGHT << (site - DAWN_LIGHT));
    if (site == HILL_SEAT)
        return (p->again & ALL_LIGHTS) == ALL_LIGHTS;
    return true;
}
static const char *const remembered[LIGHTS] = {
    "A little light, just over your head. You've stood here before! You didn't know anybody's name then. It's nice, learning them. You get to do it again.",
    "A little light, bobbing about. You remember this wind. It goes quiet just before it does something clever. Listen for the quiet bit.",
    "A little light in the leaves. The wood looks cross from out here. You know better. It's only waiting to see who says hello first.",
    "A little light on the wet stones. You remember how quiet it was. A place can be under water for ages, and still know its own song.",
    "A little light, nice and warm. You remember the mountain. When something is roaring, find out where it hurts.",
    "A little light, turned right down. You remember this dark. It didn't need fighting. It needed a blanket, and somebody who knew the tune.",
    "A little light with sand on it. You remember this beach. If you find an empty chair, don't guess. Ask who it's for.",
    NULL};
const char *againVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == HILL_SEAT) {
        bool first = !(p->again & SAT_DOWN);
        // It's always just about to come up.
        passTime(p, (p->clock < DAWN_LOOK ? DAWN_LOOK : DAY_TICKS + DAWN_LOOK) - p->clock);
        p->again |= SAT_DOWN;
        if (first) {
            gainExperience(p, 100);
            earnedOutfit(g, STORY_COAT);
        }
        g->save = 1;
        g->sound = CHIME;
        return first ? "All eight of them came. You sit down together and wait for the sun. You know exactly what it's going to do. It's still the best bit."
                     : "The sun comes up. It has done it before. Nobody has ever minded.";
    }
    int i = site - DAWN_LIGHT;
    p->again |= (unsigned)FOUND_LIGHT << i;
    g->save = 1;
    g->sound = TRUE_NOTE;
    if (lightsFound(p) == LIGHTS)
        note(g, "All eight lights   /   They've gone to the hill by Brindlewick");
    else {
        char line[64];
        snprintf(line, sizeof line, "Little lights   /   %d of %d", lightsFound(p), LIGHTS);
        note(g, line);
    }
    if (remembered[i])
        return remembered[i];
    return p->again & LAST_SHARED ? "A little light on the quay. Last time, you shared the dawn. It was a good answer. There are two good answers. You can have another think."
                                  : "A little light on the quay. Last time, you gave the hours back. It was a good answer. There are two good answers. You can have another think.";
}
// Where to look next, for the travels page.
void lightLine(const Save *p, char *out, int size) {
    int i = nextLight(p);
    if (i >= 0)
        snprintf(out, size, "%d of %d lights.  Next: %s", lightsFound(p), LIGHTS, places[sites[DAWN_LIGHT + i].area].name);
    else
        snprintf(out, size, p->again & SAT_DOWN ? "All eight lights, on the hill" : "They're on the hill, south-east");
}
