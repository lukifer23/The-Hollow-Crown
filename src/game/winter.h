#pragma once

enum { ICE_EDGE = 9, ICE_CELLS = 81, ICE_START = 4, SUNS_ALL = 7 };
enum { MET_YARA = 1, WOKE_RIME = 2, RANG_GONG = 4 };
typedef struct {
    int from, dest, turn, timer, duration, lit, blink, help;
    float facing;
    unsigned pending;
} Skater;

bool icePillar(int k);
Point iceCenter(int k);
int sunAt(int k);
int iceMove(int start, int button, int *suns);
int iceAdvice(int start, int suns);
bool winterValid(const Save *p);
const Chapter *winterChapter(const Save *p);
