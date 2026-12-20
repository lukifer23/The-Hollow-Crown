#pragma once
#include "game.h"

enum { EDA_BIT = 1 << 14, JORY_BIT = 1 << 15, GLASS_PAIR = EDA_BIT | JORY_BIT };
enum { ASK = 1, QUOTE, FINISHED_QUILT, QUESTIONS, ANSWERING, TABLE_INVITE, AT_TABLE };
enum { PATCHES = 16, ROW_LENGTH = 8, TO_WEAVE = 5, PIP_BIT = 1 };
typedef struct {
    int bit, site;
    const char *name;
    const char *story[2];
} Memory;
extern const Memory memories[PATCHES];
int memoryIndex(int site);
int storyCount(int bits);
bool validQuilt(const Save *p);
bool canWeave(const Save *p);
const Chapter *quiltChapter(const Save *p);
bool askForStory(Game *g, int site);
void openAlbum(Game *g);
const char *albumAction(const Game *g);
void storyInput(Game *g, unsigned hit);

static inline int heard(const Save *p) {
    return p->nightTales | p->dawnTales;
}
static inline bool schoolGlass(const Save *p) {
    return (heard(p) & GLASS_PAIR) == GLASS_PAIR;
}
const char *familyGreeting(const Game *g, int site);
const char *windowStory(const Save *p);
const char *windowSeat(const Save *p, int mark);
void waitOnSteps(Game *g);
static inline bool heardStory(const Save *p, int index, int dawn) {
    return (dawn ? p->dawnTales : p->nightTales) & memories[index].bit;
}
static inline int patchSide(const Save *p, int index) {
    return (p->bySun & memories[index].bit) != 0;
}
