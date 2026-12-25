#pragma once
#include <stdbool.h>

// Everybody heard. Once there's a skyful, and nine of them are yours, everybody
// has one more thing to say. And nine people from the Isles come down to see
// where you live. See news.h for how the first lot went.
enum { HEARD_FOLK = 75, OUTING = 9, HEARD_WORDS = 3, OUT_BIT = HEARD_FOLK, SUPPER_BIT = OUT_BIT + OUTING, HEARD_LAST = SUPPER_BIT + 1, ENOUGH_HEARD = 40 };
