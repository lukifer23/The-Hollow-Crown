// The Mac pilot and iOS host link some of the same game objects. A
// port-only member near the top of Game can move the entire save past
// the end of what the pilot sees. Check both sets of compiler flags.
#include "game.h"
#include <stddef.h>
#include <stdio.h>

int main(void) {
    printf("Game %zu, Cmd %zu, Save %zu, gait %zu, pose %zu, wind %zu at %zu, winds %zu, player %zu\n",
           sizeof(Game), sizeof(Cmd), sizeof(Save), offsetof(Game, gait), offsetof(Game, poseTime),
           sizeof(HighWind), offsetof(Game, wind), offsetof(Game, winds), offsetof(Game, p));
    return 0;
}
