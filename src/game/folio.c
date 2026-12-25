#include "game.h"
#include <stdlib.h>
#include "folio.inc"

const char *const divisions[DIVISIONS] = {"Wild trails", "Familiar faces", "High country",
                                          "Patrol",      "Clockwork",      "Water",
                                          "Small wings", "Legends",      "The night road",  "Neighbors",
                                          "Brindlewick",  "The shops", "The valley", "The deep woods",
                                          "Under the hill", "The far shore"};
_Static_assert((int)KINDS == (int)FIELD_PAGES && (int)LEAF_REED == (int)KINDS,
               "Preserve old sketch and lamp records");
_Static_assert(PLATE_COUNT <= UINT16_MAX, "Reserve new bookmark space");

static const char *const locations[] = {"",
                                        "Brindlewick",
                                        "Windmere",
                                        "Bellwater",
                                        "Golden Fields",
                                        "Willowwood",
                                        "The Ridge",
                                        "Bellcut",
                                        "Saltwake",
                                        "Laurel Stair",
                                        "Blackroot",
                                        "Ox Road",
                                        "Honey Meadow",
                                        "Salt bluffs",
                                        "Greywater",
                                        "Gannet Farm",
                                        "Root paths",
                                        "South road",
                                        "Willow path",
                                        "Bellbough",
                                        "Owlhold",
                                        "The March",
                                        "Drowned choir",
                                        "White Spine",
                                        "Emberfall",
                                        "Glass Coast",
                                        "King's Rest"};
_Static_assert(COUNT(locations) == LOCATIONS, "Name every sighting place");

// A sighting belongs to the region of the den. Never keep a slot or
// internal den index in a save. Old sketches have no eyewitness place.
unsigned firstStamp(const Save *p, int k) {
    if ((unsigned)k < KINDS)
        return p->observations[k];
    if (k >= LEAF_FAN && k <= LEAF_ECHO)
        return p->wings[k - LEAF_FAN];
    if (k >= LEAF_TOAST && k <= LEAF_PANEFISH)
        return p->roadLife[k - LEAF_TOAST];
    if (k >= LEAF_BADGER && k <= LEAF_PIGEON)
        return p->wildLife[k - LEAF_BADGER];
    return 0;
}
const char *firstPlace(const Save *p, int k) {
    int d = firstStamp(p, k) & LOCALE_BITS;
    return (d > 0 && d < LOCATIONS) ? locations[d] : NULL;
}

enum { WATCH_DOG = 1, WATCH_MILL = 2, WATCH_MOTH = 4, WATCH_KEEPER = 8 };
static const struct {
    int actor, bit, page;
} patrol[] = {{ROAD_HOUND, WATCH_DOG, LEAF_HOUND},
              {CACHE_STONE, WATCH_MILL, LEAF_COBBLE},
              {WOOD_MOTH, WATCH_MOTH, LEAF_GLASSWING},
              {BRASS_KEEPER, WATCH_KEEPER, LEAF_KEEPER}};

static int known(bool met, bool studied) {
    return studied ? FIELD_NOTE : met ? PICTURE : NO_SIGN;
}
int research(const Save *p, int i) {
    if (i >= LEAF_FOLK)
        return i >= PLATE_COUNT ? NO_SIGN : folkKnown(p, i - LEAF_FOLK) ? FIELD_NOTE : folkMet(p, i - LEAF_FOLK) ? PICTURE : NO_SIGN;
    if ((unsigned)i < KINDS) {
        if (!sketched(p, i))
            return p->observations[i] ? GLIMPSE : NO_SIGN;
        return (p->observations[i] & ACTION_NOTED) ? FIELD_NOTE : PICTURE;
    }
    if ((i >= LEAF_FAN && i <= LEAF_ECHO) || (i >= LEAF_TOAST && i <= LEAF_PANEFISH) || (i >= LEAF_BADGER && i <= LEAF_PIGEON)) {
        unsigned v = firstStamp(p, i);
        return known(v != 0, v & ACTION_NOTED);
    }
    switch (i) {
    case LEAF_LISTENER:
        return known(p->listener & WHITE_SKETCH, p->listener & WINTER_WORD);
    case LEAF_DUMPLING: // Her road and her family were known before her page.
        return known(roadsLit(p), p->hold & OWL_BADGE);
    case LEAF_WARDEN:
        return known(p->choir & MET_WARDEN, p->choir & BELL_CHOSEN);
    case LEAF_SENTINEL:
        return known(p->crypt & SAW_SENTINEL, p->crypt & BEAT_SENTINEL);
    case LEAF_WISP:
        return known(p->crypt & SAW_WISP, p->crypt & BEAT_WISP);
    case LEAF_UNDERTOW:
        return known(p->crypt & SAW_UNDERTOW, p->crypt & BEAT_UNDERTOW);
    case LEAF_HEDGEBACK:
        return known(p->briar & SAW_HEDGEBACK, p->briar & BEAT_HEDGEBACK);
    case LEAF_GLOAMCAP:
        return known(p->briar & SAW_GLOAMCAP, p->briar & BEAT_GLOAMCAP);
    case LEAF_STRAW:
        return known(p->briar & SAW_STRAW, p->briar & BEAT_STRAW);
    case LEAF_OLD_HEDGE:
        return known(p->briar & SAW_OLD_HEDGE, p->briar & BEAT_OLD_HEDGE);
    case LEAF_SNAFFLER:
    case LEAF_SLINGER:
    case LEAF_GRUMBLE:
    case LEAF_MA: // Supper counts as well as the other thing.
        return known(p->gully & (SAW_SNAFFLER << (i - LEAF_SNAFFLER)),
                     p->gully & (BEAT_SNAFFLER << (i - LEAF_SNAFFLER)) || (i != LEAF_GRUMBLE && p->gully & HAD_SUPPER));
    case LEAF_HARROW:
    case LEAF_SPOUT:
    case LEAF_DRAUGHT:
    case LEAF_HARP:
        return known(p->second & ((unsigned)SAW_NUISANCE << (i - LEAF_HARROW)), settledIt(p, i - LEAF_HARROW));
    case LEAF_SPLOT:
        return known(p->wave & SAW_HIGH_TIDE, plugSettled(p));
    case LEAF_PLUG:
        return known(p->wave & SAW_PLUG, plugSettled(p));
    case LEAF_DART:
        return known(p->playtime & SAW_DAWDLE, windSettled(p));
    case LEAF_HEADWIND:
        return known(p->playtime & SAW_HEADWIND, windSettled(p));
    case LEAF_WICK:
        return known(p->topsy & SAW_TOPSIDE, chandelierSettled(p));
    case LEAF_CHANDELIER:
        return known(p->topsy & SAW_CHANDELIER, chandelierSettled(p));
    case LEAF_FLUFF:
        return known(p->um & SAW_CUPBOARD, bunnySettled(p));
    case LEAF_BUNNY:
        return known(p->um & SAW_BUNNY, bunnySettled(p));
    case LEAF_PSST:
        return known(p->skyful & SAW_DARK, shushSettled(p));
    case LEAF_SHUSH:
        return known(p->skyful & SAW_SHUSH, shushSettled(p));
    case LEAF_RATTLEBRIAR:
    case LEAF_LAMPWICK:
    case LEAF_LONG_TOM:
        return known(p->wild & (SAW_QUARRY << (i - LEAF_RATTLEBRIAR)), p->wild & (BEAT_QUARRY << (i - LEAF_RATTLEBRIAR)));
    case LEAF_POTLING:
        return known(p->inn & SAW_POTLING, p->inn & BEAT_POTLING);
    case LEAF_SKILLET:
        return known(p->inn & SAW_SKILLET, p->inn & BEAT_SKILLET);
    case LEAF_COPPER:
        return known(p->inn & SAW_COPPER, p->inn & BEAT_COPPER);
    case LEAF_CLINKER:
        return known(p->ember & SAW_CLINKER, p->ember & BEAT_CLINKER);
    case LEAF_HUFFER:
        return known(p->ember & SAW_HUFFER, p->ember & BEAT_HUFFER);
    case LEAF_COLOSSUS:
        return known(p->ember & SAW_COLOSSUS, p->ember & BEAT_COLOSSUS);
    case LEAF_MOUNTAIN:
        return known(p->ember & HEARD_MOUNTAIN, p->ember & PULLED_SPLINTER);
    case LEAF_DIMLING:
        return known(p->deep & SAW_DIMLING, p->deep & BEAT_DIMLING);
    case LEAF_SNUFFER:
        return known(p->deep & SAW_SNUFFER, p->deep & BEAT_SNUFFER);
    case LEAF_BIG_DIM:
        return known(p->deep & SAW_BIG_DIM, p->deep & BEAT_BIG_DIM);
    case LEAF_NEWT:
        return known(p->deep & LIT_LAKE, p->deep & SANG_LOW);
    case LEAF_BOTTLER:
        return known(p->coast & SAW_BOTTLER, p->coast & BEAT_BOTTLER);
    case LEAF_GLIMMER:
        return known(p->coast & SAW_GLIMMER, p->coast & BEAT_GLIMMER);
    case LEAF_LOOKING:
        return known(p->coast & SAW_LOOKING, p->coast & BEAT_LOOKING);
    case LEAF_GULL:
        return known(p->coast & ENTERED_COAST, p->coast & PIECE_WING);
    case LEAF_TINGUARD:
        return known(p->city & SAW_GUARD, p->city & BEAT_GUARD);
    case LEAF_MOTHLIGHT:
        return known(p->city & SAW_MOTHLIGHT, p->city & BEAT_MOTH);
    case LEAF_EMPTY:
        return known(p->city & SAW_EMPTY, p->city & BEAT_ARMOR);
    case LEAF_SNOWLING:
        return known(p->table & SAW_SNOWLING, p->table & BEAT_SNOWLING);
    case LEAF_FLURRY:
        return known(p->table & SAW_FLURRY, p->table & BEAT_FLURRY);
    case LEAF_WINTER:
        return known(p->table & SAW_WINTER, p->table & BEAT_WINTER);
    case LEAF_SWIFT:
        return known(p->table & DAWN_CAME, p->table & RANG_HOME);
    case LEAF_QUAYCAT:
        return known(p->city & ENTERED_CITY, p->city & MET_CAT);
    case LEAF_BRIAR_KING:
        return known(p->court & SAW_KING, p->court & SENT_WORD);
    case LEAF_REED:
        return known(adopted(p, HARE), adopted(p, HARE) && p->rabbitBond >= 2);
    case LEAF_CINDER:
        return known(adopted(p, BELLWING), adopted(p, BELLWING) && p->drakeBond >= 2);
    case LEAF_ROWAN:
        return known(p->sunhart & FED_ROWAN, p->sunhart & COURIER);
    case LEAF_MALLOW:
        return known(p->garland != HONEY_REST, p->garland >= VOWS_ALIGHT);
    case LEAF_RIME:
        return known(p->snow & WOKE_RIME, p->sent);
    case LEAF_BRASS:
        return known(p->lamps >= TERN_SENT, p->lamps >= LAMPS_KEPT);
    case LEAF_PENNY:
        return known(p->amber & COAXED, p->dispatch & PENNY_REST);
    case LEAF_SAILBACK:
        return known(p->sail & CUT_LOOSE, p->sail & WING_CALL);
    case LEAF_HOUND:
        return known(p->watched & WATCH_DOG, (p->flags & WOOD) || (p->watched & (WATCH_DOG << 4)));
    case LEAF_COBBLE:
        return known(p->watched & WATCH_MILL, (p->cleared & 1) || (p->watched & (WATCH_MILL << 4)));
    case LEAF_GLASSWING:
        return known(p->watched & WATCH_MOTH, (p->cleared & 2) || (p->watched & (WATCH_MOTH << 4)));
    case LEAF_KEEPER:
        return known(p->watched & WATCH_KEEPER,
                     (p->flags & BOSS) || (p->watched & (WATCH_KEEPER << 4)));
    case LEAF_CLACK:
        return known(p->badges, p->badges == GRADUATED);
    case LEAF_ROOK:
        return known(p->rosettes & 4, p->rosettes == 7);
    case LEAF_VESPER:
        return known(p->keeper & SAW_HERON, unbound(p) == FREE_WINGS);
    case LEAF_TROUT:
        return known(p->catches, p->longest >= 40);
    default:
        return NO_SIGN;
    }
}
bool bookHas(const Save *p, int i) {
    return (unsigned)i < KINDS || (i >= LEAF_FOLK && i < PLATE_COUNT && folkNear(p, i - LEAF_FOLK)) || research(p, i) != NO_SIGN;
}

#define AT(place) (1u << (place))
static const unsigned range[KINDS] = {
    [MEADOW_HARE] = AT(BRINDLEWICK_LANES) | AT(WEST_MILL_DISTRICT) | AT(DEEP_CUT) |
                    AT(LAUREL_DISTRICT) | AT(OX_ROAD) | AT(GREEN_LEAS) | AT(SALT_BANK) |
                    AT(GREYWATER) | AT(UPPER_FIELDS) | AT(ROOT_EDGE) | AT(STONE_WAY) |
                    AT(GREAT_WOOD) | AT(WHITE_SPINE) | AT(BELL_STREAM),
    [FOLD_LAMB] = AT(BRINDLEWICK_LANES) | AT(GREEN_LEAS) | AT(STONE_WAY) | AT(UPPER_FIELDS),
    [WIND_FAWN] = AT(WEST_MILL_DISTRICT) | AT(ROOT_EDGE),
    [SKIMMER] = AT(BELL_STREAM),
    [BARLEY_GOOSE] = AT(GOLDEN_DISTRICT) | AT(GREYWATER) | AT(BELL_STREAM) | AT(WEST_MILL_DISTRICT),
    [LOCKET_OWL] = AT(WILLOWS_DISTRICT) | AT(DEEP_CUT) | AT(LAUREL_DISTRICT) | AT(OX_ROAD) |
                   AT(STONE_WAY) | AT(SALT_BANK) | AT(ROOT_EDGE),
    [FLINT_IBEX] = AT(RIDGE_TRAIL) | AT(DEEP_CUT) | AT(LAUREL_DISTRICT) | AT(WHITE_SPINE),
    [KETTLE_CRAB] = AT(TIDAL)};
_Static_assert(LOCATIONS <= 32, "Extend the list of historical districts");
#undef AT

bool validNotes(const Save *p) {
    if ((p->watched & ~255u) || ((p->watched >> 4) & ~p->watched) ||
        ((p->watched & WATCH_KEEPER) && p->puzzle != 3))
        return false;
    for (int k = 0; k < KINDS; k++) {
        unsigned v = p->observations[k];
        if (!v)
            continue;
        int place = v & LOCALE_BITS;
        if ((v & 0x8000u) || place >= LOCATIONS)
            return false;
        if (!place && (v != ACTION_NOTED || !sketched(p, k)))
            return false;
        // Historical locations stay valid even after a den moves.
        if (place && !(range[k] & (1u << place)))
            return false;
    }
    if (!validWings(p) || !validListener(p))
        return false;
    return !p->latestNote || research(p, (int)p->latestNote - 1) != NO_SIGN;
}

// The cache only notices events for the bookmark. Neither research nor page
// ownership depends on it. Compare at a checkpoint or opening the book,
// never scan the catalogue in the simulation loop. Old profiles don't
// suddenly learn a room full of "new" subjects.
// People don't take the bookmark. You know who you've just been talking to.
void indexBook(Game *g, bool opening) {
    for (int i = 0; i < LEAF_FOLK; i++) {
        int stage = research(&g->p, i);
        if (!opening && stage > g->leafStage[i])
            g->p.latestNote = (uint16_t)(i + 1);
        g->leafStage[i] = stage;
    }
}

// A glimpse rides with the next normal checkpoint. Several birds in the
// same flock, or a glimpse followed by a sketch, need only one card write.
void bookmark(Game *g, int i) {
    if ((unsigned)i >= LEAF_FOLK)
        return;
    g->p.latestNote = (uint16_t)(i + 1);
    g->leafStage[i] = research(&g->p, i);
}
void sighting(Game *g, int n, bool sketch) {
    Save *p = &g->p;
    const Habitat *h = homeOf(&g->wild, n);
    const Animal *a = g->wild.animal + n;
    int k = h->kind;
    uint16_t old = p->observations[k], v = old;
    bool behaviour;
    switch (k) {
    case MEADOW_HARE:
        behaviour = a->flee > 18 && a->pace > .38f;
        break;
    case SKIMMER:
        behaviour = a->lift > 2.3f;
        break;
    case KETTLE_CRAB:
        behaviour = a->flight > .63f;
        break;
    case LOCKET_OWL:
        behaviour = a->flight > .75f;
        break;
    default:
        behaviour = a->forage > .72f;
        break;
    }
    bool first = !old && !sketched(p, k);
    if (!sketch) {
        if (!first && !behaviour)
            return;
        if (!clear(p->area, p->x, p->z, a->at.x, a->at.z))
            return;
    }
    if (first) {
        v = h->district;
        int m = localMinute(p);
        if (m >= 1080 || m < 360)
            v |= DUSK_NOTED;
        if (weatherAt(p).rain > .25f)
            v |= RAIN_NOTED;
    }
    if (behaviour)
        v |= ACTION_NOTED;
    if (v != old || sketch) {
        p->observations[k] = v;
        bookmark(g, k);
        if (!sketch && sketched(p, k) && !g->notice && !g->wild.progress)
            note(g, "New note!   Skills / X / Up");
    }
}

void observePatrol(Game *g) {
    Save *p = &g->p;
    for (int i = 0; i < COUNT(patrol); i++) {
        int n = patrol[i].actor;
        if (!hostile(g, n))
            continue;
        const Enemy *e = g->enemy + n;
        unsigned observation = patrol[i].bit;
        if (e->state == WARNING)
            observation |= observation << 4;
        if (!(observation & ~p->watched))
            continue;
        float x = e->x - p->x, z = e->z - p->z, d = dist(x, z);
        if (d > 14 || x * sinf(p->yaw) + z * cosf(p->yaw) < .80f * d ||
            !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        p->watched |= observation;
        bookmark(g, patrol[i].page);
    }
}

const char *plateName(const Save *p, int i, char *buffer) {
    if ((unsigned)i < KINDS)
        return kinds[i].name;
    if (i >= LEAF_FOLK && !folkMet(p, i - LEAF_FOLK))
        return "Somebody new";
    if (i == LEAF_REED || i == LEAF_CINDER) {
        int name = petName(p, i == LEAF_REED ? HARE : BELLWING);
        if (name) {
            nameText(name, buffer);
            return buffer;
        }
    }
    return folio[i].name;
}

// Build only the selected shelf and only while the book is open. A
// missing page is no evidence that a particular boss or friend exists.
int leafNumbers(const Save *p, int group, int *list) {
    int n = 0;
    for (int i = 0; i < PLATE_COUNT; i++)
        if (folio[i].group == group && bookHas(p, i))
            list[n++] = i;
    return n;
}

void openEverybody(Game *g) {
    g->wild.binding = false;
    g->page = FIELD_GUIDE;
    indexBook(g, false);
    g->folioView = LEAF_SECTIONS;
    g->row = LEAF_FOLK;
    g->sound = RUSTLE;
}
bool turnLeaf(Game *g, unsigned hit) {
    int k = g->row, mode = g->folioView;
    if (!hit)
        return true;
    if (mode == LEAF_SPY) {
        if (!spyInput(g, hit)) {
            g->folioView = LEAF_SECTIONS;
            g->sound = RUSTLE;
        }
        return true;
    }
    if (hit & B) {
        if (mode == LEAF_PAGE)
            return false;
        g->folioView = LEAF_PAGE;
    } else if (mode == LEAF_SECTIONS) {
        // Creatures on the left, people on the right. See allSections
        int from = folio[k].group, at = from, list[PLATE_COUNT];
        if (hit & A)
            g->folioView = LEAF_INDEX;
        else if (hit & X)
            g->folioView = LEAF_SPY;
        else if (hit & (LEFT | RIGHT)) {
            int near = DIVISIONS, line = from % BELL_FOLK;
            for (int s = from < BELL_FOLK ? BELL_FOLK : 0; s < (from < BELL_FOLK ? DIVISIONS : BELL_FOLK); s++)
                if (abs(s % BELL_FOLK - line) < near && leafNumbers(&g->p, s, list))
                    near = abs(s % BELL_FOLK - line), at = s;
            leafNumbers(&g->p, at, list);
        } else if (hit & (UP | DOWN | L | R))
            do
                at = (at + (hit & (UP | L) ? DIVISIONS - 1 : 1)) % DIVISIONS;
            while (!leafNumbers(&g->p, at, list)); // The first eight animals are always there
        if (at != folio[k].group)
            g->row = list[0];
    } else if ((hit & Y) && !(mode == LEAF_PAGE && k >= IVI_PAGES && k < KINDS && sketched(&g->p, k))) {
        g->folioView = LEAF_SECTIONS;
    } else if (hit & (R | L)) {
        int group = folio[k].group, list[PLATE_COUNT];
        do {
            group = (group + ((hit & R) ? 1 : DIVISIONS - 1)) % DIVISIONS;
        } while (!leafNumbers(&g->p, group, list));
        g->row = list[0];
        if (mode != LEAF_INDEX)
            g->folioView = LEAF_PAGE;
    } else if (mode == LEAF_INDEX && (hit & A)) {
        g->folioView = LEAF_PAGE;
    } else if ((hit & (RIGHT | LEFT)) || (mode == LEAF_INDEX && (hit & (UP | DOWN)))) {
        int list[PLATE_COUNT];
        int n = leafNumbers(&g->p, folio[k].group, list);
        int pos = 0;
        while (pos < n && list[pos] != k)
            pos++;
        if (n)
            g->row = list[(pos + ((hit & (LEFT | UP)) ? n - 1 : 1)) % n];
        if (mode == LEAF_MODEL && !sketched(&g->p, g->row))
            g->folioView = LEAF_PAGE;
    } else if (hit & DOWN) {
        g->folioView = LEAF_INDEX;
    } else if (hit & UP) {
        if (!g->p.latestNote) {
            g->folioView = LEAF_INDEX;
        } else {
            g->row = g->p.latestNote - 1;
            g->folioView = LEAF_PAGE;
        }
    } else if (hit & SHOT) {
        g->folioView = (mode == LEAF_DETAIL) ? LEAF_PAGE : LEAF_DETAIL;
    } else if ((hit & SPRINT) && k < KINDS && sketched(&g->p, k)) {
        g->folioView = (mode == LEAF_MODEL) ? LEAF_PAGE : LEAF_MODEL;
    } else if (k >= KINDS && k < LEAF_FOLK && (hit & A)) {
        g->folioView = (mode == LEAF_DETAIL) ? LEAF_PAGE : LEAF_DETAIL;
    } else
        return mode == LEAF_INDEX;
    g->sound = RUSTLE;
    return true;
}
