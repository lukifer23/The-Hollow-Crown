#include "game.h"
#include <stddef.h>

// clang-format off
static const Later stories[] = {
    [Q_POST - Q_POST] = {postOpen, postChapter, postTask, postHint, handLetter, offsetof(Save, post),
        "A very old envelope. It says 'PLEASE FORWARD', and there's a small hot pawprint on the back. 'Come up to the hill?   - Auntie Billow'"},
    [Q_WARM - Q_POST] = {warmOpen, warmChapter, warmTask, warmHint, warmLetter, offsetof(Save, warm),
        "An inky thumbprint, and under it: 'I've written back! Come to the ferry at Bellbough, and don't squash it.   - Joss'"},
    [Q_KINDS - Q_POST] = {kindsOpen, kindChapter, kindTask, kindHint, kindAsk, offsetof(Save, kinds),
        "A page with one word on it. 'DRAGON.' And on the back: 'There's more to it than that. Come and see me?   - Ivi'"},
    [Q_WINDS - Q_POST] = {windsOpen, windChapter, windTask, windHint, windAsk, offsetof(Save, winds),
        "A forecast, crossed out, and crossed out again. At the bottom it says, 'STUCK. Come and see me. Bring wings.   - Izzy'"},
    [Q_CROSS - Q_POST] = {crossOpen, crossChapter, crossTask, crossHint, crossAsk, offsetof(Save, loft),
        "There's a length of string in the envelope. 'I'm still holding the other end.   - Wobble'"},
    [Q_PEAK - Q_POST] = {peakOpen, peakChapter, peakTask, peakHint, peakAsk, offsetof(Save, peak),
        "A napkin from the inn, a bit damp. 'GRUMBLE,' it says. 'GRUMBLE. (That's what it sounds like.) Please come.   - Marn'"},
};
// clang-format on
_Static_assert(COUNT(stories) == QUEST_COUNT - Q_POST, "Write the row for the new story");

const Later *laterStory(int quest) {
    if (quest < Q_POST || quest >= QUEST_COUNT)
        return NULL;
    return &stories[quest - Q_POST];
}
bool laterBegun(const Save *p, int quest) {
    return *(const unsigned *)((const char *)p + laterStory(quest)->bits) != 0;
}
