#pragma once
#include "textflow.h"
#include <assert.h>
#include <string.h>

// Use the actual typeface, spelling rules and inn signs in both the
// recorded menu review and the separate native conversation pictures.
static char widest(char first, int size) {
    char best = first;
    for (char c = first + 1; c < first + 26; ++c)
        if (advance(c, size) > advance(best, size))
            best = c;
    return best;
}
static void wideNames(int size, int names[2], int *pet, int *sign) {
    char text[NAME_LETTERS + 1] = {0}, shortName[8];
    text[0] = widest('A', size);
    memset(text + 1, widest('a', size), NAME_LETTERS - 1);
    packName(text, names);
    *pet = text[0] - 'A' + 1;
    for (int i = 1; i < 6; ++i)
        *pet = *pet * 26 + text[i] - 'a' + 1;
    nameText(*pet, shortName);
    assert(strlen(shortName) == 6 && !strncmp(text, shortName, 6));
    *sign = 0;
    for (int i = 1; i < SIGNBOARDS; ++i)
        if (lineWidth(signboards[i], size) > lineWidth(signboards[*sign], size))
            *sign = i;
}
