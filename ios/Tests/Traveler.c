// Export a traveler made by the headless homestead journey. Never point
// this program at an app container. The output directory MUST be new.
#include "game.h"
#include <stdio.h>
#include <sys/stat.h>
int main(int argc, char **argv) {
    Save traveler = {0}, readback = {0};
    if (argc != 3 || !storage(argv[1])) return 1;
    world();
    if (load(0, &traveler) <= 0 || !valid(&traveler) ||
        !traveler.weapon || weaponCount(&traveler) < 3 || pageCount(finishedStories(&traveler)) < 2 ||
        !completed(&traveler, Q_BELL)) return 2;
    packName("Scout", traveler.name);
    if (mkdir(argv[2], 0700) || !storage(argv[2])) return 3;
    const int slot = 2;
    if (!writeSave(slot, &traveler) || !writeSave(slot, &traveler) ||
        load(slot, &readback) <= 0 || !valid(&readback) || timesSaved(slot) != 2) return 4;
    char name[NAME_LETTERS + 1];
    travelerName(&readback, name);
    if (strcmp(name, "Scout") || readback.weapon != traveler.weapon ||
        weaponCount(&readback) < 3 || pageCount(finishedStories(&readback)) < 2) return 5;
    printf("%s in slot %d at %s with %d weapons and %d gold\n", name, slot + 1,
           places[readback.area].name, weaponCount(&readback), readback.gold);
    printf("Equipped %d, Blades rank %d, Magic rank %d\n", readback.weapon,
           rank(&readback, BLADES), rank(&readback, SORCERY));
    for (int i = 0; i < QUEST_COUNT; ++i)
        if (completed(&readback, i)) printf("Completed %s\n", questTitle(i));
    return 0;
}
