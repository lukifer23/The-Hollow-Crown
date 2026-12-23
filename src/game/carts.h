#pragma once
#include <stdbool.h>

// Two carts on one rope over a wheel. The bridge sits level when both weigh the
// same and no stone is left on the ground.
enum { CART_BOARDS = 3, CART_STONES = 5, ON_GROUND = 0, LEFT_CART, RIGHT_CART };
typedef struct {
    int stones;
    unsigned char weight[CART_STONES];
    unsigned char stuck[2]; // Already in each cart, and not coming out
} CartBoard;
extern const CartBoard cartBoards[CART_BOARDS];
// Two bits for each stone.
bool cartValid(const CartBoard *b, int state);
int cartPlace(int state, int stone);
int cartMove(const CartBoard *b, int state, int stone, int place); // -1 for nonsense
int cartWeight(const CartBoard *b, int state, int side);           // LEFT_CART or RIGHT_CART
bool cartLevel(const CartBoard *b, int state);
// Stones still to move, zero when it is level and -1 for a bad state.
int cartHint(const CartBoard *b, int state, int *stone, int *place);
