#include "sleeve.h"

// Each eye either lets all four cords run straight (0) or crosses
// one pair. A brass pin fixes the middle of the shore end. A short
// belt links the second and fifth eyes at sea, one notch apart.
int pullCord(const Sleeve *s, int row, int stop) {
    for (int i = 0; i < stop; ++i) {
        int e = s->eye[i];
        if (e && (row == e || row == e - 1))
            row = 2 * e - 1 - row;
    }
    return row;
}

void turnEye(Sleeve *s, int col, int direction) {
    if (s->frame == TIDE_FRAME && col == 2)
        return;
    s->eye[col] = (s->eye[col] + direction + 4) % 4;
    if (s->frame == SHIP_FRAME && (col == 1 || col == 4))
        s->eye[5 - col] = (s->eye[5 - col] + direction + 4) % 4;
}

// Only on opening a frame or asking for help. At most 4^5 positions.
// The signed answer is a one-based column. A negative move is up.
int sleeveMoves(const Sleeve *s, int *hint) {
    int best = 2 * PILOT_EYES + 1;
    Sleeve t = *s;
    *hint = 0;
    for (int bits = 0; bits < (1 << (6 + s->frame * 2)); ++bits) {
        int moves = 0, first = 0, rest = bits;
        for (int i = 0; i < s->count; ++i) {
            if ((s->frame == TIDE_FRAME && i == 2) || (s->frame == SHIP_FRAME && i == 4))
                continue;
            int d = rest & 3;
            rest >>= 2;
            if (!first && d)
                first = d == 3 ? -1 - i : 1 + i;
            moves += d == 3 ? 1 : d;
            t.eye[i] = (s->eye[i] + d) % 4;
        }
        if (moves >= best)
            continue;
        if (s->frame == SHIP_FRAME)
            t.eye[4] = (t.eye[1] + 3) % 4;
        int row = 0;
        while (row < PILOT_ENDS && s->goal[pullCord(&t, row, s->count)] == row)
            ++row;
        if (row == PILOT_ENDS) {
            best = moves;
            *hint = first;
        }
    }
    return best;
}

void threadSleeve(Sleeve *s, int frame, int pattern) {
    static const char *const start[] = {"000", "33233", "000030"};
    // The ends at right, in order from the top. Different answers
    // are welcome if all four come through to the right place.
    static const char *const ends[FRAMES_TO_SEW][4] = {{"2134", "1243", "2134", "1243"},
                                                       {"4312", "3421", "4231", "3241"},
                                                       {"3421", "4312", "4231", "4321"}};
    *s = (Sleeve){.frame = frame};
    for (int i = 0; start[frame][i]; i++)
        s->eye[s->count++] = start[frame][i] - '0';
    for (int i = 0; i < PILOT_ENDS; i++)
        s->goal[i] = ends[frame][pattern][i] - '1';
    int ignored;
    s->best = sleeveMoves(s, &ignored);
}
