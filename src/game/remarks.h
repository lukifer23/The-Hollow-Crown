#pragma once

// The speaker owns a short cycle of remarks for this visit. Use separate
// cursors before and after a change of circumstances. Only the underlying
// accomplishment belongs in a save.
static inline const char *nextRemark(unsigned char *cursor, const char *const *lines, int count) {
    int index = *cursor < count ? *cursor : 0;
    *cursor = index + 1 == count ? 0 : index + 1;
    return lines[index];
}
#define REMARK(cursor, lines) nextRemark(&(cursor), (lines), COUNT(lines))
