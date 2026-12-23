#include <sys/wait.h>
#include <unistd.h>
#include "pilot.h"
#include "memories.h"

static void rest(int n) {
    while (n--)
        cmd((Cmd){0});
}

static void recall(void) {
    Save p = g.p;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_QUILT && p.xp == g.p.xp && p.outfit == g.p.outfit &&
           p.woven == g.p.woven && p.nightTales == g.p.nightTales && p.dawnTales == g.p.dawnTales &&
           p.bySun == g.p.bySun && g.stories.mode == 0);
}

static void ask(int site, int side, const char *name, int peak) {
    assert(nearest(&g) == site);
    int i = memoryIndex(site);
    if (site == PIP || site == TRADER) {
        press(A);
        assert(g.page == TALK && !g.stories.mode);
        if (site == PIP) {
            rest(55);
            mark("request");
            rest(34);
        }
        press(X);
    } else
        press(A | L);
    if (g.page != TALK || g.dialog != site || g.stories.mode != ASK)
        fprintf(
            stderr,
            "Failed story %s page %d dialog %d mode %d target %d wildlife %d position %.2f %.2f\n",
            name, g.page, g.dialog, g.stories.mode, g.target, g.wild.progress, g.p.x, g.p.z);
    assert(g.page == TALK && g.dialog == site && g.stories.mode == ASK);
    if (site == PIP) {
        mark("questions");
        rest(75);
    }
    if (side != g.stories.question)
        press(DOWN);
    press(A);
    assert(g.stories.mode == QUOTE && g.stories.reader == i && g.stories.question == side);
    assert(heardStory(&g.p, i, side) && patchSide(&g.p, i) == side &&
           !strcmp(g.msg, memories[i].story[side]));
    rest(peak);
    mark(name);
    rest(230 - peak);
    if (site == PIP) {
        press(A);
        assert(g.stories.mode == ASK && g.stories.question != side);
        press(A);
        assert(g.stories.mode == QUOTE && heardStory(&g.p, i, !side) && patchSide(&g.p, i) == side);
        rest(44);
        mark("bucket");
        press(X);
        assert(g.save == 0 && patchSide(&g.p, i) != side && storyCount(heard(&g.p)) == 1);
        rest(100);
    }
    press(B);
    assert(g.page == PLAY && !g.stories.mode && !g.dodge && g.p.flags == 0 && !g.p.weapon);
}

static void quiltQuarter(int from, int step, int all) {
    for (int i = from; i <= all; i += step) {
        Save p = {.nightTales = i, .crafting = TO_WEAVE};
        bool ready = (i & PIP_BIT) && storyCount(i) >= TO_WEAVE;
        assert(canWeave(&p) == ready && validQuilt(&p));
        assert(!completed(&p, Q_QUILT));
        p.woven = 1;
        assert(validQuilt(&p) == ready);
        p.woven = 0;
        p.dawnTales = i;
        p.nightTales = 0;
        assert(validQuilt(&p) == !i);
        p.bySun = i;
        assert(canWeave(&p) == ready && validQuilt(&p));
        if (!ready) {
            int target = quiltChapter(&p)->task.site;
            int k = memoryIndex(target);
            assert(k >= 0 && !(memories[k].bit & i));
        }
    }
}
static void checkStorybook(void) {
    int all = 0;
    for (int i = 0; i < PATCHES; i++) {
        const Memory *m = memories + i;
        assert(actorIndex(m->site) >= 0 && i == memoryIndex(m->site));
        assert(storyCount(m->bit) == 1 && !(all & m->bit));
        all |= m->bit;
        assert(strcmp(m->story[0], m->story[1]));
        for (int k = 0; k < 2; k++)
            assert(strlen(m->story[k]) < sizeof g.msg);
    }
    assert(all == (1 << PATCHES) - 1);
    for (int i = 0; i < PATCHES; i++)
        assert(patchAt(quiltCell(i)) == i);
    for (int i = 0; i < RESIDENTS; i++)
        assert(memoryIndex(actorSite(i)) >= 0);
    // Every choice of 26 patches. Four processes take a quarter each.
    pid_t part[4];
    fflush(NULL);
    for (int k = 0; k < COUNT(part); k++) {
        part[k] = fork();
        assert(part[k] >= 0);
        if (!part[k]) {
            quiltQuarter(k, COUNT(part), all);
            _exit(0);
        }
    }
    for (int k = 0; k < COUNT(part); k++) {
        int status;
        assert(waitpid(part[k], &status, 0) == part[k] && !status);
    }
    puts("PASS 26 voices, 52 memories, 67108864 selections, no duplicate rewards");
}

void quiltWalk(void) {
    checkStorybook();
    init(&g);
    press(A);
    press(RIGHT);
    press(A);
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_QUILT; i++)
        press(UP);
    assert(g.row == Q_QUILT);
    mark("quiltbook");
    press(Y);
    mark("quilthint");
    press(X);
    assert(goal(&g)->site == PIP && !canWear(&g.p, PATCHWORK));
    go(-2.5, -15);
    mark("byPip");
    ask(PIP, 1, "sunspot", 42);
    assert(goal(&g)->site == TRADER);
    go(0, -10);
    go(3.7f, -8);
    ask(TRADER, 1, "shadow", 74);
    recall();
    go(0, -6);
    go(-4, -4);
    go(-7, -1);
    ask(INNKEEPER, 0, "knock", 44);
    go(-6, -2.3f);
    go(0, -3);
    ask(KEEPER, 1, "socks", 87);
    assert(!canWeave(&g.p));
    go(6, 0);
    ask(SMITH, 0, "spoon", 62);
    assert(canWeave(&g.p) && goal(&g)->site == PIP && !canWear(&g.p, PATCHWORK));
    go(0, 4);
    go(-5, 9.5f);
    ask(HEALER, 1, "seed", 69);
    go(0, 11);
    go(3, 15.8f);
    ask(SAGE, 0, "elsewhere", 91);
    go(-2, 19);
    ask(SHEPHERD, 1, "sheep", 81);
    go(1, 22);
    ask(GUARD, 0, "whistle", 57);
    press(A | L);
    press(A);
    assert(g.stories.mode == QUOTE && g.stories.question == 1 &&
           !patchSide(&g.p, memoryIndex(GUARD)));
    rest(81);
    mark("bird");
    rest(185);
    press(B);
    go(0, 17);
    go(0, -10);
    go(-2.5, -15);
    press(L | A);
    assert(g.stories.question == 2 && g.stories.mode == ASK);
    mark("ready");
    rest(70);
    press(A);
    rest(46);
    mark("pocket");
    rest(165);
    assert(g.p.woven && g.p.crafting == 5 && g.p.xp == 25 && g.stories.mode == FINISHED_QUILT);
    press(B);
    assert(g.page == PLAY && !canWeave(&g.p));
    press(L | A);
    press(UP);
    assert(g.stories.question < 2);
    press(A);
    press(B);
    assert(g.p.xp == 25 && g.p.crafting == 5 && completed(&g.p, Q_QUILT));
    wearReward(PATCHWORK, "patchwork", "diamonds");
    press(SELECT);
    press(LEFT);
    mark("pets");
    press(UP);
    assert(g.page == BOOK && g.bookTab == FRIENDS && g.row == PETS);
    mark("quilt");
    rest(68);
    press(A);
    assert(g.page == ALBUM && g.stories.reader == 0);
    mark("album");
    rest(60);
    press(UP);
    assert(g.stories.reader == memoryIndex(GUARD));
    mark("tune");
    rest(66);
    press(A);
    mark("review");
    rest(53);
    press(X);
    assert(patchSide(&g.p, memoryIndex(GUARD)));
    mark("thread");
    rest(61);
    press(RIGHT);
    int chosen = g.p.bySun;
    press(A);
    press(X);
    assert(chosen == g.p.bySun);
    mark("unknown");
    press(B);
    press(B);
    assert(g.page == PLAY && !g.dodge);
    press(SELECT);
    press(LEFT);
    press(LEFT);
    assert(g.page == BOOK && outfits[g.row].id == PATCHWORK);
    rest(80);
    for (int n = 0; n < 148; ++n)
        cmd((Cmd){.turn = .577f});
    mark("refitted");
    rest(90);
    press(B);
    go(0, -11);
    look(0, 10, .187f);
    go(0, 0);
    mark("passOrrin");
    go(0, 6);
    mark("tail");
    assert(g.energy < 97 && g.p.hp == 100);
    press(DOWN);
    assert(g.p.tea == 1 && g.mana == 100 && g.energy == 100);
    mark("tea");
    rest(124);
    recall();
    assert(g.p.outfit == PATCHWORK && !g.p.flags && g.p.tea == 1 && g.p.bySun == chosen);
    mark("stitched");
}
