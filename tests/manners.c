#include "pilot.h"

// Nobody gets talked over, and nothing anybody's given goes by without a word.
static void quietPlace(int site) {
    const Site *s = sites + site;
    init(&g);
    resume(&g, (Save){.hp = 100, .area = s->area, .x = s->x, .z = s->z + 1.2f, .weapon = SWORD, .flags = HEARD});
    g.notice = 0;
}
void mannersChecks(void) {
    static const char *const line = "And that's why it's always been a spoon.";
    for (int late = 0; late < 2; late++) { // A notice before the line, and one in the middle of it
        quietPlace(QUAVER);
        if (!late)
            note(&g, "A very good spoon");
        g.page = TALK, g.dialog = QUAVER, g.notice = 0;
        snprintf(g.msg, sizeof g.msg, "%s", line);
        if (late)
            note(&g, "A very good spoon");
        for (int i = 0; i < 90; i++) {
            step(&g, (Cmd){0});
            assert(g.page == TALK && !strcmp(g.msg, line));
        }
        press(A);
        assert(g.page == PLAY && !strcmp(g.msg, "A very good spoon") && g.notice > 100);
        for (int i = 0; i < 400; i++) // Once is enough
            step(&g, (Cmd){0});
        assert(!g.notice && !*g.later);
    }
    // The last word can be the notice
    quietPlace(QUAVER);
    note(&g, line);
    g.page = TALK, g.dialog = QUAVER;
    step(&g, (Cmd){0});
    assert(!strcmp(g.msg, line));
    press(A);
    assert(g.page == PLAY && !*g.later);
    // With nobody talking, it's up straight away, and the newest one wins
    quietPlace(QUAVER);
    note(&g, "One");
    note(&g, "Two");
    step(&g, (Cmd){0});
    assert(!strcmp(g.msg, "Two") && g.notice && !*g.later);
    puts("PASS notices wait until everybody's finished talking");
}
