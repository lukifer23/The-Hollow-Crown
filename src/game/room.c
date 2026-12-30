#include "room.h"
#include "memories.h"
#include "conversations.h"

// Each recipe makes one lifetime object. The same piece can be placed,
// moved and put away at no further cost. Gifts use existing ownership.
static const Furnishing catalogue[FURNITURE_IDS] = {
    [NO_PIECE] = {.name = "Empty", .source = "Keep the space clear."},
    [NIGHT_GLASS] = {.name = "Pocket sky",
                     .source = "Try the shutter opposite the lift in the Well of Hours."},
    [PENNY_LAMP] = {.name = "Beetle lantern", .source = "Find a soft bed for a little passenger."},
    [OTTER_PRINT] = {.name = "Four otters",
                     .source = "Find out who has been taking Dot's road lamps."},
    [CHOIR_GLASS] = {.name = "Small window",
                     .source = "Help the River Warden decide about the bell."},
    [EXTRA_STOOL] = {.name = "The extra stool",
                     .source = "Show Ondra the splinter.",
                     .nook = true},
    [NIGHT_LIGHT] = {.name = "Hushwater night light",
                     .source = "Tell Nod how the song went.",
                     .nook = true},
    [GREEN_PANE] = {.name = "Wonky green window",
                    .source = "Find out whose chair it was."},
    [LIT_WINDOW] = {.name = "One lit window",
                    .source = "Put letter forty-two in somebody's hand."},
    [COAT_HOOK] = {.name = "Hook for a visitor's coat",
                   .source = "Come home from the last meeting."},
    [VISITORS_CHAIR] = {.name = "Chair for whoever's next",
                        .source = "Sit in the spare chair in all twelve towns.",
                        .nook = true},
    [BOOK_STAND] = {.name = "Stand for the big book",
                    .source = "Say hello to sixty people.",
                    .nook = true},
    [BERRY_ROCKER] = {.name = "Berry rocking chair", .source = "Make it in the shed at the Midwinter Fair.", .nook = true},
    [HIVE_LAMP] = {.name = "Beehive lamp", .source = "Make it in the shed at the Midwinter Fair."},
    [WING_SCREEN] = {.name = "Moth-wing screen", .source = "Make it in the shed at the Midwinter Fair.", .nook = true},
    [CRACKED_BELL] = {.name = "The Last Bell", .source = "Hear two notes in the palace vault."},
    [LIGHT_NEEDLE] = {.name = "Lamplighter's Needle", .source = "Bring both figures home on a practice sled."},
    [ORCHARD_MODEL] = {.name = "The Orchard in Winter", .source = "Work the old gate in the First Furnace."},
    [SOUVENIR] = {.name = "Something from last time",
                  .source = "Bring one thing along on another dawn."},
    [BARLEY_BOX] = {.name = "Barley music box",
                    .source = "Help Vico. Keep six notes across any rides."},
    [TOR_TREE] = {.name = "Tor's paper tree",
                  .source = "Hang a lamp for Tor. Ask Ivi if he liked it."},
    [SHEPHERD_TOY] = {.name = "Len's sailback",
                      .source = "Ask Len about the whistle of a wild dragon."},
    [POT_LAMP] = {.name = "Borrowers' lamp",
                  .source = "Find a house for every crab west of Saltwake."},
    [OCHRE_JUG] = {.name = "Orchard pitcher",
                   .source = "The first thing you found behind the door."},
    [BRASS_WORK] = {.name = "Brass carving",
                    .source = "Share a meal with Pip at the Copper Kettle."},
    [SALT_LIGHT] = {.name = "Bird lamp", .source = "Light the salt road and visit Bess."},
    [LOFT_CUPS] = {.name = "Two cups", .source = "Paint cups at tea by the lantern loft."},
    [FOX_FRAME] = {.name = "Fox's picture", .source = "Send Fox a picture in Blackroot."},
    [MOTH_SPINNER] = {.name = "Clockwork moth",
                      .source = "Ask Pip for an idea after breakfast.",
                      .material = {{SKY_GLASS, 1}, {COMB, 1}}},
    [BEE_CANDLE] = {.name = "Honey candles",
                    .source = "Wind two long lengths of beeswax.",
                    .material = {{COMB, 2}}},
    [TIDE_SHIP] = {.name = "Lantern ship",
                   .source = "Launch the paper boats for Nell.",
                   .material = {{STARBLOOM, 1}, {SKY_GLASS, 1}}},
    [SEED_CHEST] = {.name = "Seed chest",
                    .source = "Bentwood fastened with copper nails.",
                    .nook = true},
    [READING_CHAIR] = {.name = "Reading chair",
                       .source = "An old quilt made into a cushion.",
                       .nook = true},
    [HARE_BASKET] = {.name = "Hare basket",
                     .source = "Befriend the hare by the flood lantern.",
                     .nook = true},
    [WING_NEST] = {.name = "Dragon roost",
                   .source = "Meet the hatchling under the tower.",
                   .nook = true},
    [WRITING_DESK] = {.name = "Writing desk",
                      .source = "Weave a coat with Pip.",
                      .nook = true,
                      .material = {{STARBLOOM, 2}, {COMB, 1}}},
    [SADDLERY] = {
        .name = "Saddle stand", .source = "Ride the post road with Rowan.", .nook = true}};
static const char *const placesInRoom[] = {
    "Stored",      "West case 1",  "West case 2",  "West case 3",    "East case 1",
    "East case 2", "East case 3",  "Left of loom", "Right of loom",  "West window",
    "East window", "West by door", "West by bed",  "East by pantry", "East by door"};

_Static_assert(COUNT(placesInRoom) == BAY_LAST + 1, "Give every spot a name");
const Furnishing *pieceInfo(int id) {
    return &catalogue[id];
}
const char *pieceName(const Save *p, int id) {
    if (id == BRASS_WORK && p->breakfast)
        return p->breakfast == TABLE_DOOR ? "An open door" : "Talla's duck";
    if (id == LOFT_CUPS && p->teaSet)
        return p->teaSet == CUP_SUN ? "Morning cups" : "Star cups";
    if (id == SOUVENIR && p->again)
        return souvenirName(souvenirOf(p));
    return pieceInfo(id)->name;
}
const char *placeName(int spot) {
    return placesInRoom[spot];
}

bool knownDesign(const Save *p, int id) {
    if (!(p->flags & DEED))
        return false;
    switch (id) {
    case OCHRE_JUG:
    case BEE_CANDLE:
    case SEED_CHEST:
    case READING_CHAIR:
        return true;
    case BRASS_WORK:
        return p->breakfast;
    case SALT_LIGHT:
        return p->lamps == LAMPS_KEPT;
    case LOFT_CUPS:
        return p->teaSet;
    case FOX_FRAME:
        return p->skyInk;
    case CRACKED_BELL:
        return p->watchfire & BELL_KEPT;
    case LIGHT_NEEDLE:
        return p->watchfire & NEEDLE_KEPT;
    case ORCHARD_MODEL:
        return p->watchfire & WINTER_FRAME;
    case NIGHT_GLASS:
        return p->printer & SKY_MODEL;
    case CHOIR_GLASS:
        return p->choir & TOLD_JOSS;
    case EXTRA_STOOL:
        return p->ember & TOLD_ONDRA;
    case NIGHT_LIGHT:
        return p->deep & TOLD_NOD;
    case GREEN_PANE:
        return p->coast & TOLD_MARRAM;
    case LIT_WINDOW:
        return p->city & TOLD_QUILL;
    case COAT_HOOK:
        return p->table & RANG_HOME;
    case VISITORS_CHAIR:
        return chairsTried(p) == CHAIRS;
    case BOOK_STAND:
        return folkCount(p) >= ENOUGH_FOLK;
    case BERRY_ROCKER:
    case HIVE_LAMP:
    case WING_SCREEN:
        return handMade(p, (id - BERRY_ROCKER) * SET_PARTS + MADE_PIECE);
    case SOUVENIR:
        return p->again;
    case OTTER_PRINT:
        return p->tracks & JUNIOR;
    case PENNY_LAMP:
        return p->dispatch & PENNY_REST;
    case BARLEY_BOX:
        return p->carriage == CART_OPEN && p->chimes == CART_SONG;
    case TOR_TREE:
        return hasTorTree(p);
    case SHEPHERD_TOY:
        return hasLenToy(p);
    case POT_LAMP:
        return p->borrowers & HULL_LIT;
    case MOTH_SPINNER:
        return knowsMoth(p);
    case TIDE_SHIP:
        return p->fleet & SHARED_LIGHT;
    case HARE_BASKET:
        return adopted(p, HARE);
    case WING_NEST:
        return adopted(p, BELLWING);
    case WRITING_DESK:
        return p->woven;
    case SADDLERY:
        return p->sunhart & COURIER;
    default:
        return false;
    }
}
static bool fits(int spot, int id) {
    if (spot < SILL_FIRST || spot > BAY_LAST || id <= NO_PIECE || id >= FURNITURE_IDS)
        return false;
    return (spot >= BAY_FIRST) == catalogue[id].nook;
}
_Static_assert(BAY_LAST < 32, "Expand the occupied spot mask");
bool validLayout(const Save *p) {
    unsigned taken = 0;
    if (p->room.item[0] || !validBedtime(p))
        return false;
    for (int id = 1; id < FURNITURE_IDS; ++id) {
        int saved = p->room.item[id];
        if (!saved)
            continue;
        if (!knownDesign(p, id))
            return false;
        if (saved == PUT_AWAY)
            continue;
        int spot = saved & 255, turn = saved >> 8;
        if (!fits(spot, id) || turn > 2 || (turn && spot >= BAY_FIRST))
            return false;
        if (taken & (1u << spot))
            return false;
        taken |= 1u << spot;
    }
    return true;
}

int previewPiece(const Game *g, int spot) {
    if (g->page == ARRANGE && spot == g->room.spot)
        return g->room.choice;
    int id = onDisplay(&g->p, spot);
    return g->page == ARRANGE && id == g->room.choice ? 0 : id;
}
int previewTurn(const Game *g, int id) {
    return g->page == ARRANGE && id == g->room.choice ? g->room.turn : displayTurn(&g->p, id);
}

bool needsSupplies(const Save *p, int id) {
    return catalogue[id].material[0].count && !p->room.item[id];
}
bool readyToMake(const Save *p, int id) {
    if (!knownDesign(p, id))
        return false;
    if (!needsSupplies(p, id))
        return true;
    for (int k = 0; k < 2; k++) {
        Cost c = catalogue[id].material[k];
        if (c.count && stock(p, c.item) + inPantry(p, c.item) < c.count)
            return false;
    }
    return true;
}
static bool arrange(Game *g) {
    RoomEdit e = g->room;
    if (g->p.area != HOME || !(g->p.flags & DEED))
        return false;
    Save next = g->p;
    int old = onDisplay(&next, e.spot), id = e.choice;
    bool made = false;
    if (old)
        next.room.item[old] = PUT_AWAY;
    if (id) {
        if (!fits(e.spot, id) || !readyToMake(&g->p, id))
            return false;
        made = needsSupplies(&g->p, id);
        if (made) {
            for (int i = 0; i < 2; ++i) {
                Cost c = catalogue[id].material[i];
                if (!c.count)
                    continue;
                while (stock(&next, c.item) < c.count)
                    if (!transferStock(&next, c.item, true, false))
                        return false;
                if (!changeStock(&next, c.item, -c.count))
                    return false;
            }
        }
        next.room.item[id] = e.spot | (e.turn << 8);
    } else if (!old)
        return false;
    if (!valid(&next))
        return false;
    g->p = next;
    if (made)
        train(g, CRAFT, 1);
    g->save = 1;
    g->sound = CHIME;
    return true;
}

static void focusSpot(Game *g, int spot) {
    int id = onDisplay(&g->p, spot);
    g->room = (RoomEdit){spot, id, displayTurn(&g->p, id), false, g->room.fromFloor};
    g->notice = 0;
}
void openRoom(Game *g) {
    if (g->p.area != HOME || !(g->p.flags & DEED))
        return;
    g->room.fromFloor = g->page == PLAY;
    if (g->room.fromFloor)
        g->loom = decor(&g->p);
    g->cart.songTime = 0;
    g->page = ARRANGE;
    focusSpot(g, BAY_FIRST);
}
void roomInput(Game *g, unsigned h) {
    g->cart.songTime = 0;
    RoomEdit *e = &g->room;
    int id = e->choice, at = e->spot;
    bool bay = at >= BAY_FIRST;
    if (h & (B | START)) {
        if (e->confirm)
            e->confirm = false;
        else if (id != onDisplay(&g->p, at) || e->turn != displayTurn(&g->p, id))
            focusSpot(g, at);
        else {
            g->page = e->fromFloor ? PLAY : WEAVING;
            if (e->fromFloor) {
                g->target = nearest(g);
                updateCamera(g, true);
            }
        }
        return;
    }
    if (e->confirm) {
        if (h & A) {
            bool ok = arrange(g);
            focusSpot(g, at);
            if (ok)
                note(g, id ? "In place" : "Put away safely");
            else
                note(g, "Couldn't move that");
        }
        return;
    }
    if (h & (R | L)) {
        focusSpot(g, bay ? SILL_FIRST : BAY_FIRST);
        return;
    }
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if (d) {
        int a = bay ? BAY_FIRST : SILL_FIRST, n = bay ? BAY_LAST - BAY_FIRST + 1 : EAST_GLASS;
        focusSpot(g, a + (at - a + d + n) % n);
        return;
    }
    d = !!(h & DOWN) - !!(h & UP);
    if (d) {
        int k = id;
        do {
            k = (k + d + FURNITURE_IDS) % FURNITURE_IDS;
        } while (k && !fits(at, k));
        e->choice = k;
        e->turn = displayTurn(&g->p, k);
        g->notice = 0;
        return;
    }
    if ((h & X) && id && !bay) {
        e->turn = (e->turn + 1) % 3;
        g->notice = 0;
        return;
    }
    int current = onDisplay(&g->p, at);
    if ((h & Y) && current) {
        e->choice = 0;
        e->turn = 0;
        e->confirm = true;
        return;
    }
    if (h & A) {
        if (id == current && e->turn == displayTurn(&g->p, current)) {
            if (id == NIGHT_GLASS) {
                g->scope = (Scope){.image = favoriteSlide(&g->p)};
                g->notice = 0;
                g->page = STAR_SCOPE;
                g->sound = GLASS_CALL;
                return;
            }
            if (id == BARLEY_BOX) {
                g->cart.songTime = 180;
                g->notice = 0;
                g->sound = 0;
            } else
                note(g, "Use Up or Down to choose");
        } else if (!id || readyToMake(&g->p, id))
            e->confirm = true;
        else
            g->sound = RUSTLE;
    }
}
