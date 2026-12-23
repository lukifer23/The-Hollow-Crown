#include "carts.h"
#include <stddef.h>

const CartBoard cartBoards[CART_BOARDS] = {
    {3, {1, 2, 3}, {0, 0}},
    {4, {2, 3, 4, 7}, {0, 2}},
    {5, {1, 3, 4, 6, 8}, {4, 0}}};

int cartPlace(int state, int stone) {
    return state >> (2 * stone) & 3;
}
bool cartValid(const CartBoard *b, int state) {
    if (!b || state < 0 || state >> (2 * b->stones))
        return false;
    for (int i = 0; i < b->stones; i++)
        if (cartPlace(state, i) > RIGHT_CART)
            return false;
    return true;
}
int cartMove(const CartBoard *b, int state, int stone, int place) {
    if (!cartValid(b, state) || stone < 0 || stone >= b->stones || place < ON_GROUND || place > RIGHT_CART)
        return -1;
    return (state & ~(3 << (2 * stone))) | place << (2 * stone);
}
int cartWeight(const CartBoard *b, int state, int side) {
    if (!cartValid(b, state) || side < LEFT_CART || side > RIGHT_CART)
        return -1;
    int sum = b->stuck[side - LEFT_CART];
    for (int i = 0; i < b->stones; i++)
        sum += cartPlace(state, i) == side ? b->weight[i] : 0;
    return sum;
}
bool cartLevel(const CartBoard *b, int state) {
    if (!cartValid(b, state))
        return false;
    for (int i = 0; i < b->stones; i++)
        if (cartPlace(state, i) == ON_GROUND)
            return false;
    return cartWeight(b, state, LEFT_CART) == cartWeight(b, state, RIGHT_CART);
}
int cartHint(const CartBoard *b, int state, int *stone, int *place) {
    if (!cartValid(b, state) || !stone || !place)
        return -1;
    int best = CART_STONES + 1;
    // The nearest level arrangement to what is there already.
    for (int m = 0; m < 1 << b->stones; m++) {
        int goal = 0, moves = 0, first = 0;
        for (int i = b->stones - 1; i >= 0; i--) {
            int side = m >> i & 1 ? RIGHT_CART : LEFT_CART;
            goal |= side << (2 * i);
            if (cartPlace(state, i) != side) {
                moves++;
                first = i;
            }
        }
        if (moves >= best || !cartLevel(b, goal))
            continue;
        best = moves;
        *stone = first;
        *place = cartPlace(goal, first);
    }
    return best > CART_STONES ? -1 : best;
}
