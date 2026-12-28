#pragma once
#include "width.h"

// The renderer and the journey checks break at exactly the same glyph.
static inline int advance(unsigned char ch, int size) {
    return ch >= 32 && ch < 128 ? widths[96 * size + ch - 32] : 0;
}
static inline int lineWidth(const char *s, int size) {
    int w = 0;
    while (*s)
        w += advance(*s++, size);
    return w;
}
static inline int lineSpan(const char *s, int width) {
    int n = 0, w = 0, space = 0;
    while (s[n] && s[n] != '\n' && n < 240) {
        w += advance(s[n], 0);
        if (w > width && n)
            break;
        if (s[n] == ' ')
            space = n;
        n++;
    }
    if (s[n] && s[n] != '\n' && space)
        n = space;
    return n;
}
static inline const char *nextLine(const char *s, int n) {
    s += n;
    while (*s == ' ')
        s++;
    if (*s == '\n')
        s++;
    return s;
}
