#pragma once
enum { SCORE = 1, PIPES = 2, LETTER = 4, STRIDER = 8 };
typedef struct {
    int condition;
    Task task;
    const char *story, *hint;
} Chapter;
typedef struct {
    int progress, playback, flash, key, error, delay, clock;
    bool show;
} Recital;
enum { VERSES = 3, NOTES = 6 };
typedef struct {
    int count;
    unsigned keys[NOTES];
} Phrase;
extern const Phrase phrases[VERSES];
