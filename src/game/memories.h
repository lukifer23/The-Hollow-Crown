#pragma once
#include "game.h"

enum { EDA_BIT = 1 << 14, JORY_BIT = 1 << 15, GLASS_PAIR = EDA_BIT | JORY_BIT };
enum { ASK = 1, QUOTE, FINISHED_QUILT, QUESTIONS, ANSWERING, SALT_TEA, TABLE_INVITE, AT_TABLE };
enum { PATCHES = 18, ROW_LENGTH = 9, TO_WEAVE = 5, PIP_BIT = 1 };
typedef struct {
    int bit, site;
    const char *name;
    const char *story[2];
} Memory;
extern const Memory memories[PATCHES];
// Two new patches extend the right-hand seam of both rows. The order
// in memories[] is a save identity, independent of the visual grid.
static inline int quiltCell(int i) {
    return i < 8 ? i : i < 16 ? i + 1 : i == 16 ? 8 : 17;
}
static inline int patchAt(int cell) {
    return cell < 8 ? cell : cell == 8 ? 16 : cell < 17 ? cell - 1 : 17;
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
