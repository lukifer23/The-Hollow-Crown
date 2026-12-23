#pragma once
#include "game.h"

enum { BROCK_BIT = 1 << 22, DOT_BIT = 1 << 23 };
enum { SEDGE_BIT = 1 << 24, POLLARD_BIT = 1 << 25 };
enum { TANSY_BIT = 1 << 20, JOSS_BIT = 1 << 21 };
enum { EDA_BIT = 1 << 14, JORY_BIT = 1 << 15, GLASS_PAIR = EDA_BIT | JORY_BIT };
enum { ASK = 1, QUOTE, FINISHED_QUILT, QUESTIONS, ANSWERING, SALT_TEA, TABLE_INVITE, AT_TABLE };
enum { PATCHES = 26, ROW_LENGTH = PATCHES / 2, TO_WEAVE = 5, PIP_BIT = 1 };
typedef struct {
    int bit, site;
    const char *name;
    const char *story[2];
} Memory;
extern const Memory memories[PATCHES];
// Add pairs down the right-hand seam. The order
// in memories[] is a save identity, independent of the visual grid.
static inline int quiltCell(int i) {
    return i < 16 ? (i % 8) + (i / 8) * ROW_LENGTH : 8 + (i - 16) / 2 + (i % 2) * ROW_LENGTH;
}
static inline int patchAt(int cell) {
    int x = cell % ROW_LENGTH, y = cell / ROW_LENGTH;
    return x < 8 ? y * 8 + x : 16 + (x - 8) * 2 + y;
}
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
