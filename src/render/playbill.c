#include "interface.h"
#include "rig.h"
#if defined(DF_IOS_PORT)
#include "DFWolves.h"
#endif

void modelAct(const Game *g) {
    int id = g->parade.act;
    const Act *a = acts + id;
    float time = g->poseTime * DT;
    day = 1;
    yaw = 0;
    pitch = .087f;
    eye = id == ROOK_ACT    ? (V){0, 2.128f, -8.24f}
          : id == KITES_ACT ? (V){0, 1.638f, -7.25f}
                            : (V){0, 1.201f, -5.492f};
    for (int n = a->first; n <= a->last; n++) {
        float side = n == PEAL ? -1 : n == CHIME_KITE ? 1 : 0;
        Enemy e = {.yaw = PI +
                          (n == BOLT   ? .739f
                           : n == ROOK ? .01f
                                       : -side * .23f) +
                          .229f * sinf(time * .87f),
                   .toy = n};
        V at = {side * .596f, side * .742f, 0};
#if defined(DF_IOS_PORT)
        if (n!=BOLT || !dfDrawHound(g,&e))
#endif
            opponent(&e, encounters[n].kind, at, time + side, (Point){0});
        ++stats.actors;
    }
}
static void ticket(int x, int y, int i, bool won, bool full) {
    Color c = full ? GOLD : won ? TEAL : MUTED;
    rect(x, y, 54, 38, 0x202c44, 235);
    rect(x, y, 54, 2, c, 255);
    if (won)
        icon(x + 13, y + 6, 26, full ? I_SUN : I_CHECK, c);
    else
        label(-(x + 27), y + 6, 0, c, "%d", i + 1);
}
void showAct(const Game *g) {
    const Parade *s = &g->parade;
    const Act *a = acts + s->act;
    int time = bestTime(&g->p, s->act);
    bool won = s->result == PARADE_WON;
    rect(15, 19, 232, 52, INK, 213);
    label(-131, 28, 1, GOLD, "Tin Parade");
    for (int i = 0; i < ACTS; i++)
        ticket(39 + 64 * i, 357, i, bestTime(&g->p, i), g->p.rosettes & (1 << i));
    panel(260, 17, 362, 393);
    label(283, 34, 0, TEAL, "ACT    %d  /  3", s->act + 1);
    if (time)
        label(434, 34, 0, GOLD, "Best   %.2f s", time * DT);
    label(283, 66, 1, CREAM, "%s", a->title);
    rect(284, 109, 311, 2, 0x577372, 238);
    int y = 124;
    if (won) {
        icon(283, y, 29, s->ribbons == s->initial ? I_SUN : I_CHECK, GOLD);
        label(323, y + 2, 0, GOLD, "%s   %.2f s", s->record ? "New best!" : "Act cleared",
              s->ticks * DT);
        if (s->first && g->p.xp == MAX_XP && !s->coins)
            label(284, y + 42, 0, TEAL, "Purse and XP full");
        else if (s->first && g->p.xp == MAX_XP)
            label(284, y + 42, 0, TEAL, "+%d coins     XP full", s->coins);
        else if (s->first && !s->coins)
            label(284, y + 42, 0, TEAL, "Purse full     +%d XP", a->xp);
        else if (s->first)
            label(284, y + 42, 0, TEAL, "+%d coins     +%d XP", s->coins, a->xp);
        else if (s->act == ROOK_ACT && heldJob(&g->p, HUNT) == ROOK_CALL && jobReady(&g->p, HUNT))
            label(284, y + 42, 0, TEAL, "%d/%d   Pay at the bell", s->ribbons, s->initial);
        else
            label(284, y + 42, 0, TEAL, "%d of %d ribbons", s->ribbons, s->initial);
        if (s->ribbons == s->initial)
            label(284, y + 75, 0, GOLD, "Flawless   /   Sun rosette");
        else
            label(284, y + 75, 0, CREAM, "Keep every ribbon for a sun.");
        y = 249;
    } else {
        if (s->result)
            label(283, y, 0, RUST, "%s",
                  s->result == PARADE_LOST ? "Out of ribbons! Try again."
                                           : "The clock has stopped.");
        else
            y = paragraph(a->blurb, 283, y, 315, CREAM) - 25;
        y = paragraph(a->advice, 283, y + 36, 315, TEAL) + 10;
    }
    if (won || mirrorShield(&g->p)) {
        if (mirrorShield(&g->p)) {
            icon(282, y, 29, I_SHIELD, TEAL);
            label(320, y + 3, 0, GOLD, "%sMirror shield", s->newShield ? "Earned   " : "");
            paragraph("Tap L1 just before a shot hits to send it back.", 283, y + 37, 313, CREAM);
        } else
            paragraph("Finish all three acts to earn the mirror shield.", 283, y, 313, CREAM);
    } else {
        label(283, y, 0, GOLD, "%s",
              time ? "Keep all ribbons for a sun." : "Hits cost ribbons. HP is safe.");
        if (!time)
            label(283, y + 29, 0, MUTED, "First win   %d coins   %d XP", a->coins, a->xp);
    }
    rect(24, 426, 592, 38, INK, 235);
    label(-320, 433, 0, CREAM, "Left / Right    Browse        A    %s        B    Back",
          s->result ? "Again" : "Begin");
}

void paradeHUD(const Game *g) {
    const Parade *s = &g->parade;
    rect(437, 12, 190, 46, INK, 219);
    label(446, 22, 0, GOLD, "%.2f s", s->ticks * DT);
    for (int i = 0; i < s->initial; i++) {
        int x = 609 - s->initial * 20 + i * 20;
        Color c = i < s->ribbons ? 0xff6f4f : 0x474563;
        rect(x, 23, 17, 18, c, 255);
        rect(x + 6, 23, 5, 17, i < s->ribbons ? 0xffde7c : 0x6c6582, 255);
        for (int j = 0; j < 6; j++) {
            rect(x, 41 + j, 7 - j, 1, c, 255);
            rect(x + 10 + j, 41 + j, 7 - j, 1, c, 255);
        }
    }
}
