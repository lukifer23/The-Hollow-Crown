#include "game.h"

bool canDive(const Game *g) {
    return g->p.weapon == SWORD && !g->attack && !g->cool && !g->dodge && !g->shield &&
           !g->p.riding && !g->gait.over && g->y >= .42f && g->y <= 6.25f;
}

bool atCrest(const Game *g) {
    return fabsf(g->vy) <= 1.62f || g->gait.gliding;
}

// Use a fixed contact beat across a short hop, Updraft and the high
// forest launches. A little inherited lift eases the turn at the top.
// The control term vanishes at both ends. It never causes a second hop.
float diveHeight(Dive d, float tick) {
    float u = clamp(tick / DIVE_LAND, 0, 1);
    return (1 - u) * (d.start * (1 + u - .55f * u * u) + d.lift * u);
}
float diveReach(float tick) {
    float u = clamp(tick / DIVE_LAND, 0, 1);
    return 1.852f * u * u * (3 - 2 * u);
}
