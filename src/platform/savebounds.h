#pragma once

// Readers test one byte past the ceiling. Format 29 used 4096 bytes through
// 1.33. Records on disk have variable length and no padding to this limit.
#define CROWN_BANK_BYTES 8192
int longestSave(void);
int saveRoom(void);
int storyRoom(void);
