#pragma once
// Eight ways to have coins come in by themselves, on one page. Each keeps its
// own books where it always has. This only reads them out.
enum { WAGON_TRADE, INN_TRADE, FIRST_SHOP, BUSINESSES = FIRST_SHOP + TRADES_OPEN };
typedef struct {
    const char *name, *place, *next; // What the next coins would buy
    int steps, all;                  // How much of it has been paid for
    int rate, waiting, most;         // Coins a day, coins in the jar, and where it stops
    int cost, more;                  // The next step, and what it adds each day. Nothing, when it's finished.
    int site;                        // Who to see about it
    bool known, owned;
} Business;

// A quote for the repairs still needed to open, or one more improvement.
// Coins include buying the building if the traveler does not own it.
typedef struct {
    int first, jobs, coins, more;
} InnPlan;
