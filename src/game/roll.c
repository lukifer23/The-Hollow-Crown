#include "game.h"

// Two preparations, one inventory. No copies of licenses, materials, ranks,
// badges, skill points or learned spells. IDs are independent of menu order.
static const int tools[] = {0, SWORD, BOW, STAFF, MAUL};
static const int pins[] = {0, SLIP_EDGE, AMBER_EYE, HEARTHFIRE, BELL_WARD, UPDRAFT, POCKET_STOVE};
_Static_assert(ARMS == 4 && BODKIN == 0 && HOPSCOTCH == 1 && COME_BACK == 2 && NUMBER_NINE == 3,
               "Keep the first four alternate weapon switches in order");
_Static_assert(ROLL_HANDS == 31 * LONG_FROST && FITTINGS == 3 && LIMBS == 3 &&
                   COUNT(pins) == SKILL_COUNT + 1 && SKILL_COUNT == 6,
               "Extend the roll without moving a pin");

bool rollEarned(const Save *p) {
    return (p->flags & ARMED) && (p->xp >= ROLL_XP || yardScores(p->trials) ||
                                  (p->school & OPEN_RUN) || (p->hammer & MEND_HAMMER));
}
static int codeFor(int id, const int *list, int count) {
    for (int i = 0; i < count; ++i)
        if (list[i] == id)
            return i;
    return -1;
}

unsigned tieRoll(const Save *p) {
    int w = codeFor(p->weapon, tools, COUNT(tools));
    int sun = codeFor(p->sunMark, pins, COUNT(pins));
    int moon = codeFor(p->moonMark, pins, COUNT(pins));
    if (w < 1 || sun < 0 || moon < 0)
        return 0;
    return w | (((p->arms / ARM_READY) & 15) << 3) | (sun << 7) | (moon << 10) |
           (((p->trials / FITTING) & 3) << 13) | ((p->hammer & LIMB_MASK) << 15) |
           (!!(p->hammer & ARROW_LIGHT) << 17) | ((p->school & ROLL_HANDS) / LONG_FROST << 18) |
           (longReady(p) ? LONG_ROLL : 0);
}

static bool permit(const Save *p) {
    unsigned k = p->hammer;
    return !(k & ~WORK_BITS) && (!k || (p->flags & ARMED)) && (k & LIMB_MASK) < LIMBS &&
           (!(k & LIMB_MASK) || (k & PAID_LIMBS)) &&
           (!(k & ARROW_GLASS) || (p->school & PAN_LESSON)) &&
           (!(k & ARROW_LIGHT) || (k & ARROW_GLASS));
}
bool layOut(const Save *p, Save *next) {
    unsigned k = p->spare;
    int w = k & 7, sun = (k >> 7) & 7, moon = (k >> 10) & 7;
    if ((k & ~ROLL_MASK) || w < 1 || w >= COUNT(tools) || sun >= COUNT(pins) ||
        moon >= COUNT(pins) || !rollEarned(p))
        return false;
    Save copy = *p;
    copy.weapon = tools[w];
    copy.arms = (p->arms & ~(15u * ARM_READY | LONG_READY)) | ((k >> 3) & 15) * ARM_READY | (k & LONG_ROLL ? LONG_READY : 0);
    copy.sunMark = pins[sun];
    copy.moonMark = pins[moon];
    copy.trials = (p->trials & ~(3u * FITTING)) | ((k >> 13) & 3) * FITTING;
    copy.hammer = (p->hammer & ~(LIMB_MASK | ARROW_LIGHT)) | ((k >> 15) & LIMB_MASK) |
                  (((k >> 17) & 1) * ARROW_LIGHT);
    copy.school = (p->school & ~ROLL_HANDS) | ((k >> 18 & 31) * LONG_FROST);
    if ((copy.weapon == MAUL && !copy.maul) || !permit(&copy) || !validMarks(&copy) ||
        !validSchool(&copy) || !validTrove(&copy) || !validYard(&copy))
        return false;
    copy.spare = tieRoll(p);
    if (!copy.spare)
        return false;
    if (next)
        *next = copy;
    return true;
}

bool validHammer(const Save *p) {
    unsigned k = p->hammer;
    if (!permit(p) || (p->spare && !layOut(p, NULL)))
        return false;
    if ((k & (HEARD_HAMMER | TALLA_SENT)) && !hammerOpen(p))
        return false;
    if ((k & HEARD_HAMMER) && !(p->trials & YARD_ENTERED))
        return false;
    if ((k & MEND_HAMMER) && !(k & HEARD_HAMMER))
        return false;
    if ((k & CLEAN_HAMMER) && !(k & CAUGHT_HAMMER))
        return false;
    if ((k & HAMMER_HOME) && (!(k & MEND_HAMMER) || !(k & TALLA_SENT)))
        return false;
    return !(k & (TALLA_READ | DOT_READ)) || (k & HAMMER_HOME);
}

const char *gearTrouble(const Game *g) {
    const Save *p = &g->p;
    if (!(p->flags & ARMED))
        return "Meet Talla at the forge in Brindlewick";
    if (p->riding || rowing(g) || g->gait.over || g->gait.gliding || g->y > .01f || g->vy)
        return "Stand on firm ground to change gear";
    if (g->fight.conflict || g->attack || g->dodge || g->shield || g->bout.running ||
        g->parade.active || foesNear(g, SIGHT_FOE))
        return "Find a quiet spot away from the fight";
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].left > 0)
            return "Let the last shot land first";
    return NULL;
}

const char *rollTrouble(const Game *g) {
    const Save *p = &g->p;
    if ((p->flags & ARMED) && !rollEarned(p))
        return "Finish a yard trial, free a wheel or earn 2500 XP";
    return gearTrouble(g);
}
bool rememberKit(Game *g, int action) {
    Save *p = &g->p;
    if (g->page != WORKSHOP || g->bench.mode != action || rollTrouble(g))
        return false;
    Save next = *p;
    if (action == BENCH_SWAP) {
        if (!layOut(p, &next) || p->spare == next.spare)
            return false;
    } else if (action == BENCH_WRITE) {
        next.spare = tieRoll(p);
        if (!next.spare || p->spare == next.spare || !validHammer(&next))
            return false;
    } else if (action == BENCH_UNDO && p->spare) {
        next.spare = 0;
    } else {
        return false;
    }
    *p = next;
    g->save = 1;
    g->sound = CHIME;
    return true;
}
