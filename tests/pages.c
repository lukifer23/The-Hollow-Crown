#ifdef NDEBUG
#undef NDEBUG
#endif
// Compile the same operations beyond the currently authored book. Use an
// independent byte per story as a reference for sparse row/ID translation.
#include <assert.h>
#include <limits.h>
#include <stdio.h>
enum { QUEST_COUNT = 465 };
#include "storypages.h"

static void checkBook(StoryPages pages, const bool present[QUEST_COUNT]) {
    int row = 0;
    for (int id = 0; id < QUEST_COUNT; id++) {
        assert(hasPage(pages, id) == present[id]);
        assert(pageRow(pages, id) == (present[id] ? row : -1));
        if (present[id])
            assert(pageAtRow(pages, row++) == id);
    }
    assert(pageCount(pages) == row && anyPages(pages) == (row > 0));
    assert(pageAtRow(pages, row) == -1);
    assert(pageAtRow(pages, -1) == -1);
    for (int w = 0; w < STORY_WORDS; w++)
        assert(!(pages.words[w] & (UINT32_C(1) << 31)));
}

int main(void) {
    bool present[QUEST_COUNT] = {0};
    StoryPages full = firstPages(QUEST_COUNT), sparse = {0};
    assert(!anyPages(firstPages(INT_MIN)) && samePages(full, firstPages(INT_MAX)));
    int invalid[] = {INT_MIN, -1, QUEST_COUNT, INT_MAX};
    for (unsigned i = 0; i < sizeof invalid / sizeof(int); i++) {
        int id = invalid[i];
        addPage(&sparse, id);
        assert(!hasPage(full, id) && pageRow(full, id) == -1 && pageAtRow(full, id) == -1);
    }
    checkBook(sparse, present);
    for (int id = 0; id < QUEST_COUNT; id++) {
        StoryPages previous = firstPages(id);
        assert(samePages(joinPages(previous, onePage(id)), firstPages(id + 1)));
        assert(samePages(withoutPages(firstPages(id + 1), previous), onePage(id)));
        checkBook(previous, present);
        present[id] = true;
    }
    checkBook(full, present);
    for (int stride = 2; stride <= QUEST_COUNT; stride++) {
        sparse = (StoryPages){0};
        for (int i = QUEST_COUNT - 1; i >= 0; i--) {
            present[i] = i % stride == 1 || i % 31 == 0 || i % 31 == 30;
            if (present[i]) {
                addPage(&sparse, i);
                addPage(&sparse, i);
            }
        }
        checkBook(sparse, present);
        for (int i = 0; i < QUEST_COUNT; i++)
            present[i] = !present[i];
        checkBook(withoutPages(full, sparse), present);
    }
    puts("PASS 465 story IDs, dense and sparse row order, boundaries, gaps and repeats");
    return 0;
}
