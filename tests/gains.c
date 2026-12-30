// Follow changes during recorded commands, including practice below the next rank.
// A call alone is not evidence of a gain. Reconcile it against the actual traveler
// after the command and leave slot changes and script setup out of the totals.
#include "game.h"
#include <assert.h>
#include <stdlib.h>

static Game *playing;
static int when;
static FILE *book;
static int applied[SKILL_COUNT + 1];

static void record(const Save *p, int k, int amount, int delta, const char *unit, const char *fn,
                   int line) {
    if (!playing)
        return;
    assert(k >= 0 && k <= SKILL_COUNT);
    const char *field = k == SKILL_COUNT ? "XP" : disciplines[k].name;
    fprintf(book, "%d\t%s\t%s\t%d\t%d\t%s:%d\t%s\n", when,
            p == &playing->p ? "award" : "copy", field, amount, delta, unit, line, fn);
    if (p == &playing->p)
        applied[k] += delta;
}

void awardXP(Save *p, int amount, const char *unit, const char *fn, int line) {
    int before = p->xp;
    gainExperience(p, amount);
    record(p, SKILL_COUNT, amount, p->xp - before, unit, fn, line);
}

void awardPractice(Game *game, int k, int amount, const char *unit, const char *fn, int line) {
    int before = training(&game->p, k);
    train(game, k, amount);
    record(&game->p, k, amount, training(&game->p, k) - before, unit, fn, line);
}

// This award and train share a translation unit. Measure only actual practice gained.
void awardChart(Game *game) {
    int before = training(&game->p, EXPLORING);
    chart(game);
    int delta = training(&game->p, EXPLORING) - before;
    if (delta)
        record(&game->p, EXPLORING, delta, delta, "src/game/progress.c", "chart", 0);
}

static void finish(void) {
    if (ferror(book) || fclose(book))
        abort();
}

void awardStep(Game *game, Cmd c, int tick) {
    if (!book) {
        book = fopen("gains.tsv", "a");
        if (!book || atexit(finish))
            abort();
    }
    assert(!playing);
    playing = game;
    when = tick;
    memset(applied, 0, sizeof applied);
    const Save *p = &game->p;
    int before[SKILL_COUNT + 1], depth[SKILL_COUNT];
    for (int i = 0; i < SKILL_COUNT; ++i) {
        before[i] = training(p, i);
        depth[i] = markDepth(p, i);
    }
    before[SKILL_COUNT] = p->xp;
    step(game, c);
    playing = NULL;
    for (int i = 0; i <= SKILL_COUNT; ++i) {
        int now = i == SKILL_COUNT ? p->xp : training(p, i);
        int after = i == SKILL_COUNT ? 0 : markDepth(p, i);
        int old = i == SKILL_COUNT ? 0 : depth[i];
        if (applied[i] || now != before[i] || old != after)
            fprintf(book, "%d\t%s\t%s\t%d\t%d\t%d\t%d\n", tick,
                    now == before[i] + applied[i] ? "net" : "change",
                    i == SKILL_COUNT ? "XP" : disciplines[i].name, before[i], now, old, after);
    }
}
