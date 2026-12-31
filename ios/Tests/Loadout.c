// Earn the treasure weapons and Longwatch in one playthrough. The host
// runner records ordinary game commands. The iOS app loads only a card.
#include "../../tests/beats.h"
#include "../../tests/pilot.h"
#include "../../tests/charge.h"
#include "../../tests/itinerary.h"
#include "platform.h"
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc != 2 || mkdir(argv[1], 0700) || chdir(argv[1]) || !storage(".")) return 1;
    world();
    if (!startRecording("route") || !directTrip("treasures") || !verifyRun(&g, "treasures")) return 2;
    ringFor(farStopOf(FIELD));
    for (int i = 0; i < weaponCount(&g.p) && g.p.weapon != SWORD; ++i) press(RIGHT);
    if (g.p.weapon != SWORD) return 3;
    cryptWalk(false);
    oneLampWalk();
    if (!verifyRun(&g, "onelamp")) return 4;
    Save p;
    if (load(g.slot, &p) != SLOT_READY || !valid(&p) || !holdsLongwatch(&p) ||
        !wardensPlate(&p) || armsOwned(&p) != ARMS || weaponCount(&p) != COUNT(gear)) return 5;
    printf("PASS combined journey, %d stories, %d weapons, %d alternatives plus Longwatch, "
           "%d XP, %d gold, %d health\n", pageCount(finishedStories(&p)),
           weaponCount(&p), armsOwned(&p), p.xp, p.gold, p.hp);
    for (int k = 0; k < weaponCount(&p); ++k)
        printf("Ready %s, alternate %s\n", gearName(&p, gear[k].id), pairName(&p, gear[k].id));
    return 0;
}
