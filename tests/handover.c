// Somebody updates the game, changes their mind and goes back. Built from this
// source and from the release it replaces, and run in turns on one folder.
//
//   handover FOLDER new|play|look SEED MINUTES [old/one.hex]
//
// Prints what's in the traveler when it's opened and again when it's put down.
// What one version puts down has to be what the other picks up. See handover.py.
#define HANDOVER
#include "lives.c"

static void facts(const char *when, const Save *p) {
    unsigned done = 2166136261u;
    int n = 0;
    for (int q = 0; q < QUEST_COUNT; q++) {
        n += completed(p, q);
        done = (done ^ (unsigned)completed(p, q)) * 16777619u;
    }
    printf("%s\tgold %d xp %d area %d tracked %d clock %d hp %d stories %d %08x at %.3f %.3f\n", when, p->gold, p->xp, p->area, p->tracked,
           p->clock, p->hp, n, done, p->x, p->z);
}
int main(int argc, char **argv) {
    if (argc < 5)
        return 2;
    char hex[512] = "";
    if (argc > 5 && !realpath(argv[5], hex))
        return 2;
    world();
    int who = atoi(argv[3]) % COUNT(habits);
    if (!born(who, atoi(argv[3]), argv[1]) || (*hex && !oldGame(hex, argv[1])))
        return 2;
    Save p;
    if (!strcmp(argv[2], "new"))
        for (int i = 0; i < 60 && g.page <= CREATE; i++)
            tap(A);
    else {
        if (load(0, &p) <= 0 || !valid(&p))
            return 3;
        facts("opened", &p);
        if (!strcmp(argv[2], "look"))
            return 0;
        resume(&g, p);
    }
    live(atoi(argv[4]) * 3600);
    if (load(0, &p) <= 0 || !valid(&p))
        return 4;
    facts("put down", &p);
    return 0;
}
