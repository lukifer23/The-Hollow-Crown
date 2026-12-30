#include "game.h"

// Order is near to far from the south door. A rider can choose to
// risk a rut. Only the roof at the far end can take the cart indoors.
enum CartGround shelterLane(int leg, int row, int lane) {
    static const char *const path[WATCH_LEGS][WATCH_TURNS] = {
        {"_#o", ">_x", "wx^"},
        {"ow_", "_#_", "o_>", "^xo"},
        {"_xw", "#__", "ow_", ">_#", "^>w"}
    };
    switch (path[leg][row][lane]) {
    case '^': return LOW_ROOF;
    case '#': return BRIAR_TRACK;
    case 'o': return ROOF_GAP;
    case 'w': return COLD_FORD;
    case '>': return LOOSE_GATE;
    case 'x': return SPLIT_BOARD;
    default: return EASY_TRACK;
    }
}
int watchTurns(int leg) {
    return 3 + leg;
}
int groundSkill(enum CartGround ground) {
    switch (ground) {
    case BRIAR_TRACK: return BLADES;
    case ROOF_GAP: return ARCHERY;
    case COLD_FORD: return SORCERY;
    case LOOSE_GATE: return DEFENSE;
    case SPLIT_BOARD: return CRAFT;
    default: return -1;
    }
}
const char *cartGround(int kind) {
    static const char *const names[] = {
        "Level road", "Shelter", "Thorns", "Open roof", "Ford", "Gust", "Split plank"
    };
    return names[kind];
}

int deckWidth(const Escort *e) {
    return e->lane > e->from ? e->lane - e->from : e->from - e->lane;
}
int cartHand(const Game *g) {
    const Escort *e = &g->escort;
    if (e->turn >= watchTurns(e->leg))
        return -1;
    if (deckWidth(e) > 1)
        return EXPLORING;
    return groundSkill(shelterLane(e->leg, e->turn, e->lane));
}

static void shelterMove(Game *g, bool play) {
    Escort *e = &g->escort;
    int turn = e->turn;
    bool last = turn + 1 == watchTurns(e->leg);
    enum CartGround tile = shelterLane(e->leg, turn, e->lane);
    int skill = cartHand(g);
    if (play && (skill < 0 || !cartReady(&g->p, skill))) {
        cartNote(g, CART_NO_MATCH);
        return;
    }
    if (play && (e->spent & (1u << skill))) {
        cartNote(g, CART_USED);
        return;
    }
    if (!play && deckWidth(e) > 1) {
        cartNote(g, CART_TOO_FAR);
        return;
    }
    if (last && tile != LOW_ROOF && !(tile == ROOF_GAP && play && skill == ARCHERY)) {
        cartNote(g, CART_OUT);
        return;
    }
    bool safe = tile == EASY_TRACK || tile == LOW_ROOF || (play && skill == groundSkill(tile));
    if (!safe && tile == BRIAR_TRACK) {
        cartNote(g, CART_BLOCKED);
        return;
    }
    e->back[turn] = (Footprint){e->from, e->hurts, e->spent};
    if (play)
        e->spent |= 1u << skill;
    e->trick = play ? skill + 1 : 0;
    e->hurts += !safe;
    cartNote(g, !safe ? CART_ROUGH : play ? CART_WORKED : CART_OK);
    g->sound = !safe ? SPLASH : play ? CHIME : FOOT;
    e->moving = 36;
}

// Read a row at rest. While the wheels are moving, ignore any new
// orders except pause. Undo restores the boat as well as the soup.
void underCover(Game *g, unsigned h) {
    Escort *e = &g->escort;
    if (e->moving) {
        if (!--e->moving) {
            e->from = e->lane;
            ++e->turn;
            if (e->hurts >= 3)
                landSupper(g, false);
            else if (e->turn == watchTurns(e->leg))
                landSupper(g, true);
            else
                meetRelief(g);
        }
        return;
    }
    int side = !!(h & RIGHT) - !!(h & LEFT);
    if (h & B) {
        if (!e->turn) {
            e->mode = CART_REST;
            return;
        }
        Footprint f = e->back[--e->turn];
        e->from = e->lane = f.lane;
        e->hurts = f.hurts;
        e->spent = f.spent;
        if (e->turn < watchTurns(e->leg) / 2) {
            // The restored row predates the help and its effect on the pot.
            e->relief = (CartRelief){.together = e->relief.together};
        }
        e->message = e->trick = 0;
        g->sound = RUSTLE;
    } else if (side && (unsigned)(e->lane + side) < 3) {
        e->lane += side;
        e->message = e->trick = 0;
        g->sound = UI;
    } else if (h == Y || h == A)
        shelterMove(g, h == Y);
}
