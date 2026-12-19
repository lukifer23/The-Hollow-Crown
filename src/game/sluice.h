#pragma once
enum { MET_ORLA = 1, WEST_FLOW = 2, EAST_FLOW = 4, REVERSED = 8, COUNTED = 16 };
enum { FACING_N = 1, FACING_E = 2, FACING_S = 4, FACING_W = 8, PIPE_COUNT = 12 };
typedef struct {
    int connected;
    bool opens;
} Current;
typedef struct {
    int bank, cursor;
    bool clue;
} Sluice;

int canalCode(int side, int packed, int index);
int outletMask(int side);
Current sendWater(int side, int packed);
int turnPipe(int packed, int index);
int advice(int side, int packed);
int neededTurns(int side, int packed, int n);
bool validRiver(const Save *p);
const Chapter *riverChapter(const Save *p);
