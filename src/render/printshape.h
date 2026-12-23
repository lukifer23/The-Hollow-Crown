#pragma once
#include "game.h"

// One set of footprints for the ground and for Dot's book. Units are a print's
// own half length, x across and z towards the toes.
typedef void (*PrintFace)(Point a, Point b, Point c, int tone, void *to);
enum { PRINT_PAD, PRINT_WEB, PRINT_TOE };
void printShape(int kind, int side, PrintFace face, void *to);
