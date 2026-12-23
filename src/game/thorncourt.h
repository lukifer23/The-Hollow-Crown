#pragma once

// The Thorn Court, behind the door at the north end of the Thornwild. Long ago the
// roots carried an order down here. Guard, until I send word. Nobody ever did.
enum {
    READ_KEEP_ORDER = 1,
    ENTERED_COURT = 2,
    SAW_KING = 4,
    BEAT_KING = 8,  // He has put the crown down, and he's listening
    SENT_WORD = 16, // The rose crown. A perfect guard gives a little health back.
    PAID_KING = 32, // Captain
    COURT_BITS = 63
};
enum { COURT_LINE = -11, CORD_COUNT = 3, TIRED = 132, KING_TOSS = 9, ROSE_HEALTH = 6 };
extern const CryptWall courtHedges[];
extern const int courtHedgeCount;
extern const Point courtStones[];
extern const int courtStoneCount;
