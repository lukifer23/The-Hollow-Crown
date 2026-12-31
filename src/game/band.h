#pragma once
#include <stdbool.h>

// A song for everyone. There's a bandstand on the green with nobody on it but
// Quaver, who conducts, and can't play a note. Eight people know a tune each.
// Every button is a note that goes with all the others, so nothing's ever wrong.
enum { TUNE_KINDS = 8, INSTRUMENTS = 6, NOTE_KEYS = 8, TUNE_LONGEST = 8, RIFF = 8 };
enum { TIN_WHISTLE, HAND_DRUM, SMALL_HARP, FIDDLE, HAND_BELLS, BRASS_HORN };
enum { // p->band
    BAND_MET = 1,
    TUNE_KNOWN = 1 << 1, // Eight bits
    BAND_CHOICE = 9,     // Three bits: whichever instrument you had last
    BAND_PLAYED = 1 << 12, // The concert's been, so there can be another any time
    BAND_BITS = (1 << 13) - 1
};
enum { STAND_X = 3, STAND_Z = 9 }; // The middle of the green
enum { CONCERT_TICKS = 1500, DANCE_TICKS = 420 };
typedef struct {
    int teacher, length;
    const char *name, *asks, *thanks;
    signed char note[TUNE_LONGEST];
} BandTune;
typedef struct { // None of this is saved
    int lesson, at;    // Which tune somebody's teaching, from one, and how far along it you are
    int last[RIFF], kept; // The latest notes, newest at the end
    int heard;         // Who's just told you theirs. Next time they'll talk about something else
    bool yours;        // Nobody's teaching. You just want to play something
    int note, ring;    // What to play, and how long its light stays on
    int dance, concert, tune; // Whoever's near, for a bit
} Bandstand;
extern const BandTune bandTunes[TUNE_KINDS];
extern const char *const instrumentNames[INSTRUMENTS];
extern const char *const noteKeys[NOTE_KEYS];
