// Does anybody have to fight? Plays recordings back and prints every step of a
// story that moved on because somebody was beaten. What isn't printed for a
// story never needed a fight on any road we've recorded. See peace.py.
//
//   peace FOLDER RECORDING...
#define main mashing
#include "mash.c"
#undef main

const Task *valleyStep(const Save *p, int quest);
static const Task *stepOf(const Save *p, int q) {
    const Chapter *c = chapter(p, q);
    return c ? &c->task : valleyStep(p, q);
}
static int beaten(const Game *was, const Game *now) {
    int n = 0;
    if (was->p.area == now->p.area)
        for (int i = 0; i < ENCOUNTERS; i++)
            n += was->enemy[i].hp > 0 && now->enemy[i].hp <= 0;
    return n;
}
int main(int argc, char **argv) {
    static Game was;
    static int fought[QUEST_COUNT], moved[QUEST_COUNT];
    world();
    for (int i = 2; i < argc; i++) {
        char room[900];
        snprintf(room, sizeof room, "%s/%d", argv[1], i);
        FILE *in = fopen(argv[i], "r");
        if (!in || mkdir(room, 0700) || !storage(room))
            return 2;
        route = argv[i], tick_ = 0, seed = 17;
        init(&g);
        for (Cmd c; readCommand(in, &c);) {
            was = g;
            press(c);
            if (was.page <= CREATE || g.page <= CREATE)
                continue;
            int down = beaten(&was, &g);
            for (int q = 0; q < QUEST_COUNT; q++) {
                const Task *t = stepOf(&was.p, q);
                if (completed(&was.p, q) || (stepOf(&g.p, q) == t && !completed(&g.p, q)))
                    continue;
                moved[q]++;
                if (down && ++fought[q])
                    printf("fight\t%d\t%s\t%s\t%s\n", q, questTitle(q), t->goal, argv[i]);
            }
        }
        fclose(in);
    }
    for (int q = 0; q < QUEST_COUNT; q++)
        printf("story\t%d\t%s\t%d\t%d\n", q, questTitle(q), moved[q], fought[q]);
    return 0;
}
