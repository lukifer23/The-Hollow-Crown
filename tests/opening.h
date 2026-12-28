#pragma once
#include <stdio.h>
#include <string.h>

// Compare complete command lines ourselves before reusing a single branch.
static int sameOpening(FILE *in, const char *other) {
    FILE *peer = fopen(other, "r");
    if (!peer)
        return -1;
    int count = 0;
    char a[144], b[144];
    while (fgets(a, sizeof a, in) && fgets(b, sizeof b, peer) && strchr(a, '\n') && !strcmp(a, b))
        count++;
    if (ferror(in) || ferror(peer))
        count = -1;
    rewind(in);
    fclose(peer);
    return count;
}
