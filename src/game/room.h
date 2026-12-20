#pragma once
#include "game.h"

typedef struct {
    const char *name;
    const char *source;
    Cost material[2];
    bool nook;
} Furnishing;

const Furnishing *pieceInfo(int id);
const char *pieceName(const Save *p, int id);
const char *placeName(int spot);
bool readyToMake(const Save *p, int id);
bool knownDesign(const Save *p, int id);
bool needsSupplies(const Save *p, int id);
bool validLayout(const Save *p);
int placedAt(const Save *p, int id);
int onDisplay(const Save *p, int spot);
int displayTurn(const Save *p, int id);
int previewPiece(const Game *g, int spot);
int previewTurn(const Game *g, int id);
Point roomBay(int spot);
void openRoom(Game *g);
void roomInput(Game *g, unsigned h);

typedef struct {
    const char *title, *text;
    int piece;
    unsigned bit;
    int pages, count;
    bool read;
} StoryLeaf;
bool validBedtime(const Save *p);
StoryLeaf bedtimePage(const Game *g);
void sitDown(Game *g);
void readingInput(Game *g, unsigned hit);
