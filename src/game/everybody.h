#pragma once
#include <stdbool.h>

// The other half of Ivi's book: a page for everybody. The people are listed in
// content/everybody.txt, in an order that never changes, because who you've met
// is saved as one bit each. New people go on the end.
enum { FOLK_PAGES = 137, FOLK_WORDS = 16, ENOUGH_FOLK = 60, FOLK_SCENE = 40 };
_Static_assert(FOLK_PAGES <= 32 * FOLK_WORDS, "One bit for everybody");
typedef struct {
    short site; // Where you say hello
    signed char judge; // Which morning, for the ones who take turns
    bool pet;
} FolkPage;
extern const FolkPage everybody[FOLK_PAGES];
bool hasFolkPage(int site); // Is there a page for whoever's here?
