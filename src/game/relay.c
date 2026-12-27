#include "game.h"

// The small stove showed two fires at a time. A brick here can warm
// a room through the next bell too. At the fourth the tower draws back
// both fires. Only a brick put aside earlier can be sent up then.
int firstEmber(const Save *p) {
    switch (chosenRepair(p)) {
    case NEW_JAWS:
        return BREAD_COAL;
    case OLD_FLOAT:
        return LOFT_COAL;
    case OPEN_SEAM:
        return LINEN_COAL;
    default:
        return 0;
    }
}
static unsigned pullAt(unsigned k, int i) {
    return (k / PULL_STEP >> (i * 4)) & 15u;
}
int relayMove(unsigned k) {
    int i = 0;
    while (i < 4 && pullAt(k, i))
        i++;
    return i;
}
int heldEmbers(const Save *p, int turn) {
    if (turn < 0 || turn > 4)
        return 0;
    return turn ? (int)(pullAt(p->audience, turn - 1) & THREE_ROOMS) : firstEmber(p);
}
int bankedBrick(unsigned k) {
    return relayMove(k) < 4 && (k & (PULL_STEP * 0x888u)) != 0;
}
static int countBricks(int mask) {
    return !!(mask & LOFT_COAL) + !!(mask & BREAD_COAL) + !!(mask & LINEN_COAL) +
           !!(mask & BANK_COAL);
}
// Apply the same limits on the bench and when reading a partial ticket.
static int canFeed(int held, int stored, int turn, int mask) {
    if (turn >= 4 || !mask || (mask & ~15))
        return BAD_DRAFT;
    if ((mask & BANK_COAL) && (stored || turn == 3))
        return CELLAR_SHUT;
    if (turn == 3 && !stored)
        return OUT_OF_FIRE;
    if (countBricks(mask) != (turn == 3 ? 1 : 2))
        return TWO_BRICKS;
    for (int i = 0; i < 3; i++)
        if (!((mask | held) & (1 << i)))
            return COLD_LOFT + i;
    return PULL_OK;
}
int tryRelay(const Save *p, int mask) {
    int turn = relayMove(p->audience);
    return canFeed(heldEmbers(p, turn), bankedBrick(p->audience), turn, mask);
}
int relayHint(const Save *p) {
    int turn = relayMove(p->audience);
    if (turn == 4)
        return 0;
    int need = THREE_ROOMS ^ heldEmbers(p, turn);
    if (turn == 1)
        need |= BANK_COAL;
    // A working second pull can also leave a brick in a house which
    // could have waited. With no spare then, rewind to that pull.
    if ((turn >= 2 && !bankedBrick(p->audience)) || (turn == 3 && countBricks(need) > 1))
        return -1;
    return need;
}
int veskaAnswer(unsigned k) {
    return (int)(k / ANSWER_STEP & 7);
}
int audienceProof(const Save *p, int row) {
    const int marks[] = {DEBT_PEAL, DEBT_FIRE, DEBT_PIPE};
    for (int i = 0; i < 3; i++)
        if ((p->debt & marks[i]) && row-- == 0)
            return ROPE_PROOF + i;
    return STILL_THINKING;
}
bool validAudience(const Save *p) {
    unsigned k = p->audience;
    if (!k)
        return !inAudience(p->area);
    if ((k & ~AUDIENCE_BITS) || !(k & INTO_RELAY) || !audienceOpen(p))
        return false;
    if ((p->area == HIGH_WALK || (k & MET_VESKA)) && !(k & SEEN_WALK))
        return false;
    if ((k & LIT_LOFT) && !(k & MET_VESKA))
        return false;
    int answer = veskaAnswer(k);
    if (answer == SEALED_REPLY &&
        (!(k & READ_WRIT) || (k & LIT_LOFT) || ((k & MET_VESKA) && !(k & OATH_MADE))))
        return false;
    if (answer > SEALED_REPLY && !(k & LIT_LOFT))
        return false;
    if (answer >= ROPE_PROOF && answer <= PIPE_PROOF && answer != audienceProof(p, 0) &&
        answer != audienceProof(p, 1) && answer != audienceProof(p, 2))
        return false;
    if ((k & ALL_PULLS) && !(k & TRIED_BRICK))
        return false;
    int turns = relayMove(k), held = firstEmber(p), stored = 0;
    for (int i = 0; i < 4; i++) {
        int mask = (int)pullAt(k, i);
        if (i >= turns) {
            if (mask)
                return false;
            continue;
        }
        if (canFeed(held, stored, i, mask) != PULL_OK)
            return false;
        held = mask & THREE_ROOMS;
        stored |= mask & BANK_COAL;
    }
    if (answer == MY_TRIAL && turns != 4)
        return false;
    if ((k & OATH_MADE) && (!answer || turns != 4 || !(p->furnace & MET_MALKA)))
        return false;
    return !(k & ON_THE_STREET) || (k & OATH_MADE);
}
