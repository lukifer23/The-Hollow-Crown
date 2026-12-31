// Read a single copied bank. Write two fresh generations, reload and export again.
// The caller compares both canonical encodings, including optional story fields.
#include "game.h"
#include <stdio.h>
#include <sys/stat.h>

static bool exportPair(const char *dir, int slot, const Save *source) {
    return !mkdir(dir, 0700) && storage(dir) && writeSave(slot, source) &&
           writeSave(slot, source) && timesSaved(slot) == 2;
}

int main(int argc, char **argv) {
    if (argc != 5 || strlen(argv[2]) != 1 || !storage(argv[1])) return 1;
    int slot = argv[2][0] - '0';
    Save p = {0}, q = {0};
    world();
    if (slot < 0 || slot >= 3 || load(slot, &p) <= 0 || !valid(&p)) return 2;
    unsigned revision = timesSaved(slot);
    if (!exportPair(argv[3], slot, &p) || load(slot, &q) <= 0 || !valid(&q)) return 3;
    if (!samePages(finishedStories(&p), finishedStories(&q)) || p.gold != q.gold ||
        p.hp != q.hp || p.xp != q.xp || p.area != q.area || p.x != q.x || p.z != q.z ||
        weaponCount(&p) != weaponCount(&q) || p.weapon != q.weapon || p.rival != q.rival ||
        memcmp(p.name, q.name, sizeof p.name)) return 4;
    if (!exportPair(argv[4], slot, &q)) return 5;
    printf("Slot %d, revision %u, %d stories, %d weapons, %d gold, %d hp, %d xp, area %d\n",
           slot + 1, revision, pageCount(finishedStories(&p)), weaponCount(&p),
           p.gold, p.hp, p.xp, p.area);
    return 0;
}
