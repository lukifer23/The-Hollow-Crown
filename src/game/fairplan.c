#include "game.h"
#include <math.h>

// The two games on paper. Whatever's in the way is in world.c.
const FairPoint hoopPegs[HOOP_PEGS] = {{-.62f, .2f}, {.58f, .32f}, {0, .52f}, {-.5f, .8f}, {.6f, .86f}};

// Where the tin snowmen have got to. Two at the front, two behind, one at the back.
Point tinMan(const Game *g, int k) {
    static const float speed[TIN_MEN] = {.9f, .7f, 1.1f, .8f, 1.3f}, reach[TIN_MEN] = {.55f, .55f, .6f, .6f, 1.4f}, middle[TIN_MEN] = {-1.1f, 1.1f, -1.05f, 1.05f, 0};
    return (Point){middle[k] + reach[k] * sinf(g->poseTime * DT * speed[k] + 1.7f * k), k < 2 ? -6 : k < 4 ? -4.6f : -3.2f};
}
bool hasLantern(const Save *p, int k) {
    return p->made & (unsigned)HAS_LANTERN << k;
}
bool lanternUp(const Save *p, int k) {
    return p->made & (unsigned)LANTERN_UP << k;
}
int lanternsUp(const Save *p) {
    return __builtin_popcount(p->made / LANTERN_UP & ((1 << TREE_LANTERNS) - 1));
}
int dishesOut(const Save *p) {
    return p->made / DISHES_OUT & 7;
}
Site snowfairSite(const Game *g, Site s, int id) {
    const Save *p = &g->p;
    if (id == GREAT_TREE)
        for (int k = 0; k < TREE_LANTERNS; k++)
            if (hasLantern(p, k) && !lanternUp(p, k))
                s.name = "Hang a lantern up";
    if (id == FEAST_TABLE)
        s.name = g->fair.page ? "Midwinter supper" : dishesOut(p) < FEAST_DISHES ? "Put something on the table" : p->made & FEASTED ? "Have another feast" : lanternsUp(p) == TREE_LANTERNS ? "Ring for supper!" : "The table's ready";
    return s;
}
