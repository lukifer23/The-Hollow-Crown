#pragma once
#include "game.h"

uint32_t contactMask(unsigned id);
bool validConversations(const Save *p);
int counterOffer(const Game *g);
const char *counterPrompt(const Game *g, int waiting);

// Help given at another door of the same town. Both speakers and
// the moving shop front read the same day's work.
typedef struct {
    const char *neighbor, *counter;
    bool night;
} ShopWork;
const ShopWork *shopWork(const Save *p, int trade);

// Nine seconds between visits of the basket. It rings as it turns
// at the bottom, on the same pose clock as the wheel and clapper.
enum { BASKET_TICKS = 540, BASKET_LOW = BASKET_TICKS * 3 / 4 };
void basketBell(Game *g);

// Unfinished invitations on the local noticeboard.
int visitHost(int call);
bool farVisitDue(const Save *p, int call);
bool visitAvailable(const Save *p, int call);

// IDs live in the book. The UI holds only a transient row while the game is paused.
enum { TABLE_DUCK = 1, TABLE_DOOR = 2 };
typedef struct {
    const char *question;
    bool heard;
} Question;

bool canDiscuss(const Save *p, int site);
bool metBefore(const Save *p, int site);
int storiesAsked(const Save *p, int site);
void introduce(Game *g, int site);
int questionCount(const Game *g);
Question questionAt(const Game *g, int row);
const char *speakerName(int site);
const char *snugName(const Save *p);
const char *talkHeading(const Game *g);
bool talkReceipt(const Game *g, char *text, size_t size);
void askAround(Game *g, int site);
void converse(Game *g, unsigned hit);
const char *rememberLadle(const Save *p, int site);
bool basketKnown(const Save *p);
bool linedBasket(const Save *p);
bool spareWool(const Save *p);
bool needsWool(const Save *p);
bool orrinEnding(const Save *p);
bool hasLenToy(const Save *p);
bool hasTorTree(const Save *p);
bool knowsMoth(const Save *p);
bool coastalTea(const Game *g);
bool canTakeTea(const Game *g);
void gatherForTea(Game *g);
void waitForTea(Game *g);
void teaInput(Game *g, unsigned hit);
bool teaChoice(const Game *g);
bool knowsTheShoes(const Save *p);
bool rescuedBirds(const Save *p);
bool listenerKnown(const Save *p);
StoryPages savedLeads(const Save *p);
bool tableKnown(const Save *p);
bool invitedInside(const Save *p);
int tableSteps(const Save *p);
const Chapter *tableChapter(const Save *p);
void pullUpChair(Game *g);
void tableInput(Game *g, unsigned hit);
bool tableChoice(const Game *g);
