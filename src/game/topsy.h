#pragma once
#include <stdbool.h>

// The Other Way Up. One of the arrows is upside down, and so is the town. It
// hangs from the bottom of a very big rock, and everybody in it thinks it's
// the rest of us who've got it wrong. They start with goodbye.
enum { TOP_HOUSES = 6, TOP_THINGS = 8, BALL_PILLARS = 4, SUPPERS = 4, TOP_LANTERNS = 7, WICKS = 4 };
enum { // p->topsy
    ASKED_TOPSY = 1,
    SAW_TOPSY = 2,
    MET_OVERHEAD = 4, // Goodbye! She'd like you to stay to supper
    SAID_HELLO = 8,   // Washing up, pudding, soup, hello. Upsy makes you a boot, for your head
    SAW_TOPSIDE = 16, // You turned over. It's quite easy, once you've been shown
    FOUND_EIGHTH = 32,
    HAS_WALTZ = 64, // Uncle Loft's music box
    SAW_CHANDELIER = 128,
    BEAT_CHANDELIER = 256,
    DANCED = 512, // Or this, and nobody has to fight anybody
    CLOAKROOM = 1024,
    EIGHTH_UP = 2048, // Told Nought
    TOPSY_BITS = (1 << 12) - 1
};
enum { SAY_HELLO, SOUP_POT, PUDDING_TROLLEY, WASHING_UP }; // The order it goes in anywhere else
enum { DANCE_LINE = 4, GONE_DARK = 270, NOT_A_LANTERN = 4 };
#define TOPSY_ROUND 16.4f
#define TOPSIDE_WIDE 15
#define TOPSIDE_DEEP 22
#define ROOF_HIGH 7.7f // How far down it is to them, or up it is to us
#define ROOF_ALONG 8   // The town, seen from underneath, is this much further north
typedef struct {
    float x, z, r, h;
} TopThing;
extern const TopThing topHouses[TOP_HOUSES], topThings[TOP_THINGS], ballPillars[BALL_PILLARS];
// None of this is saved, except by finishing it.
typedef struct {
    int supper, tries;  // How many courses you've had, and how many you had too soon
    int clap;           // Everybody claps when somebody gets it wrong. It's only polite
    int dark;           // All the candles are out
    int rising;         // Number eight
    unsigned lit, again; // Which lanterns you've already looked at
    unsigned paid;      // A candle's only worth something the first time
} TopsyTrip;
