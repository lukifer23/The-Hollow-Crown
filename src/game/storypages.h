#pragma once
#include <stdbool.h>
#include <stdint.h>

// Stable story IDs, independent of journal order. Format 29 reserved
// the high bit of 0x40011 as future data. Keep that bit clear in each
// word. The second word begins with ID 31. Only leads go on the card.
enum { STORIES_PER_WORD = 31, STORY_WORDS = (QUEST_COUNT + 30) / STORIES_PER_WORD };
typedef struct {
    uint32_t words[STORY_WORDS];
} StoryPages;

static inline bool hasPage(StoryPages pages, int id) {
    return (unsigned)id < QUEST_COUNT &&
           (pages.words[id / STORIES_PER_WORD] & (UINT32_C(1) << (id % STORIES_PER_WORD)));
}

static inline void addPage(StoryPages *pages, int id) {
    if ((unsigned)id < QUEST_COUNT)
        pages->words[id / STORIES_PER_WORD] |= UINT32_C(1) << (id % STORIES_PER_WORD);
}

static inline StoryPages onePage(int id) {
    StoryPages p = {0};
    addPage(&p, id);
    return p;
}

// All pages strictly before end.
static inline StoryPages firstPages(int end) {
    StoryPages pages = {0};
    if (end > QUEST_COUNT)
        end = QUEST_COUNT;
    for (int i = 0; i < STORY_WORDS && end > 0; i++, end -= STORIES_PER_WORD) {
        int width = end < STORIES_PER_WORD ? end : STORIES_PER_WORD;
        pages.words[i] = (UINT32_C(1) << width) - 1;
    }
    return pages;
}

static inline StoryPages joinPages(StoryPages a, StoryPages b) {
    for (int i = 0; i < STORY_WORDS; i++)
        a.words[i] |= b.words[i];
    return a;
}

static inline StoryPages withoutPages(StoryPages a, StoryPages b) {
    for (int i = 0; i < STORY_WORDS; i++)
        a.words[i] &= ~b.words[i];
    return a;
}

static inline bool samePages(StoryPages a, StoryPages b) {
    for (int i = 0; i < STORY_WORDS; i++)
        if (a.words[i] != b.words[i])
            return false;
    return true;
}

static inline bool anyPages(StoryPages pages) {
    for (int i = 0; i < STORY_WORDS; i++)
        if (pages.words[i])
            return true;
    return false;
}

static inline int pageCount(StoryPages pages) {
    int n = 0;
    for (int i = 0; i < STORY_WORDS; i++)
        n += __builtin_popcount(pages.words[i]);
    return n;
}

// Select the nth visible story, or find the row of an ID in a sparse book.
static inline int pageAtRow(StoryPages pages, int row) {
    if ((unsigned)row >= QUEST_COUNT)
        return -1;
    for (int i = 0; i < STORY_WORDS; i++) {
        uint32_t bits = pages.words[i];
        int n = __builtin_popcount(bits);
        if (row < n) {
            while (row-- > 0)
                bits &= bits - 1;
            return i * STORIES_PER_WORD + __builtin_ctz(bits);
        }
        row -= n;
    }
    return -1;
}

static inline int pageRow(StoryPages pages, int id) {
    if (!hasPage(pages, id))
        return -1;
    int n = 0;
    for (int i = 0; i < id / STORIES_PER_WORD; i++)
        n += __builtin_popcount(pages.words[i]);
    uint32_t earlier = (UINT32_C(1) << (id % STORIES_PER_WORD)) - 1;
    return n + __builtin_popcount(pages.words[id / STORIES_PER_WORD] & earlier);
}
