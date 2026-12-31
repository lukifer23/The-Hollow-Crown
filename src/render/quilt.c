#include "interface.h"
#include "memories.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// Copper and blue cloth always carry different silhouettes, even without color.
static const int emblems[] = {I_SPARK, I_COIN,    I_TEA,    I_BELL,   I_HAMMER, I_BLOOM,
                              I_BOOK,  I_PAW,     I_SHIELD, I_MOON,   I_LEAF,   I_FISH,
                              I_CROWN, I_COMPASS, I_BEZEL,  I_HOME,   I_LAMP,   I_RUSH,
                              I_PACK,  I_MEND,    I_HEART,  I_UPDRAFT, I_STOVE,  I_FAR,
                              I_WARD,  I_TEA};
_Static_assert(COUNT(emblems) == PATCHES, "an embroidery for each speaker");

#if defined(__APPLE__)
int dfPatchGlyph(int index) { return emblems[index]; }
#endif

static void ninePatch(int x, int y, int w, Color color) {
    for (int i = 0; i < 4; i++) {
        int u = x + (i & 1 ? w - 9 : 3), v = y + (i & 2 ? w - 9 : 3);
        rect(u, v + 2, 6, 2, color, 211);
        rect(u + 2, v, 2, 6, color, 211);
    }
}

static void cloth(const Save *p, int selected, int y) {
    for (int i = 0; i < PATCHES; ++i) {
        int cell = quiltCell(i);
        int width = 580 / ROW_LENGTH - 2;
        int x = 320 - ROW_LENGTH * (width + 2) / 2 + cell % ROW_LENGTH * (width + 2);
        int v = y + cell / ROW_LENGTH * 68;
        bool sewn = heard(p) & memories[i].bit;
        int side = patchSide(p, i);
        Color paper = !sewn ? 0x233047 : side ? 0x9d4734 : 0x305081;
        Color ink = !sewn ? 0x72849a : side ? 0xffde88 : 0xa3f9f0;
        bool active = i == selected;
        rect(x, v, width, 64, active ? GOLD : 0x513948, 255);
        rect(x + 3, v + 3, width - 6, 58, paper, 255);
        ninePatch(x + 4, v + 32 - (width - 8) / 2, width - 8, ink);
        icon(x + width / 2 - 18, v + 6, 36, emblems[i], ink);
        for (int k = 0; k < 2; k++)
            icon(x + width / 2 - 19 + 21 * k, v + 41, 17, k ? I_SUN : I_MOON,
                 heardStory(p, i, k) ? CREAM : 0x67788e);
    }
}

void quiltPreview(const Game *g) {
    const Save *p = &g->p;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchBox(16,144,608,263,11,INK,245);
        drawText(35,148,1,GOLD,"A Quilt of Voices",248);
        label(303,153,0,TEAL,"%d voices    /    %d of %d stories",storyCount(heard(p)),
              storyCount(p->nightTales)+storyCount(p->dawnTales),2*PATCHES);
    } else
#endif
    {
        panel(25, 91, 590, 369);
        label(-320, 104, 1, GOLD, "A Quilt of Voices");
        label(-320, 147, 0, TEAL, "%d voices    /    %d of %d stories", storyCount(heard(p)),
              storyCount(p->nightTales) + storyCount(p->dawnTales), 2 * PATCHES);
    }
    cloth(p, -1, 188);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchCell(30,188,580,134,TOUCH_ACTION,0,A);
        touchName("Open quilt");
    }
#endif
    const char *task = p->woven      ? "Stitch a different memory to change your coat."
                       : canWeave(p) ? "Pip is ready to sew your coat in Brindlewick."
                                     : TOUCH_UI ? "Tap Stories near Pip and four other friends."
                                     : "Ask Pip and four others for stories with L1 + A.";
    label(-320, 354, 0, CREAM, "%s", task);
    label(-320, 406, 0, GOLD, TOUCH_UI ? "A    Read stories      B    Close" :
          "Up / Down    Pets      A    Read stories      B    Close");
}

void albumPanel(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfAlbum(g);
        return;
    }
#endif
    const Save *p = &g->p;
    int i = g->stories.reader, d = g->stories.question;
    const Memory *m = &memories[i];
    bool known = heardStory(p, i, d);
    rect(0, 0, 640, 480, INK, 242);
    panel(24, 16, 592, 448);
    label(58, 31, 1, GOLD, "A Quilt of Voices");
    label(412, 39, 0, TEAL, "%d / %d stories", storyCount(p->nightTales) + storyCount(p->dawnTales),
          PATCHES * 2);
    cloth(p, i, 87);
    icon(59, 254, 30, d ? I_SUN : I_MOON, d ? GOLD : TEAL);
    label(102, 254, 0, CREAM, "%s    /    %s", m->name, d ? "First morning" : "Long night");
    if (known) {
        if (d == patchSide(p, i)) {
            icon(435, 256, 22, I_CHECK, TEAL);
            label(464, 254, 0, TEAL, "Stitched");
        } else
            label(420, 254, 0, GOLD, "X    Stitch this");
        paragraph(m->story[d], 60, 297, 519, CREAM);
    } else {
        char hint[180];
        if (m->site == IRIS_WAIN && !(p->amber & IN_YARD))
            snprintf(hint, sizeof hint,
                     "Follow The Amber Caravan. Iris is somewhere under the west road. At the "
                     "wagon, look for Hobb.");
        else
            snprintf(hint, sizeof hint, "Find %s in %s. Hold L1 and tap A to ask about the %s.",
                     m->name, places[sites[m->site].area].name, d ? "first sunrise" : "long night");
        paragraph(hint, 60, 297, 519, MUTED);
    }
    rect(51, 401, 538, 1, GOLD, 200);
    const char *visit=albumAction(g);
    label(-320, 418, 0, GOLD, "D-pad  Move     A  Turn     %s%sB  Back",visit?visit:"",visit?"     ":"");
}
void talesPanel(const Game *g) {
    const Save *p = &g->p;
    int i = g->stories.reader, d = g->stories.question, mode = g->stories.mode;
    const Memory *m = &memories[i];
    rect(0, 287, 640, 193, INK, 255);
    rect(0, 287, 640, 2, GOLD, 241);
    icon(37, 301, 30, emblems[i], GOLD);
    label(79, 295, 1, GOLD, "%s", m->name);
    if (mode == ASK) {
        bool ready = m->site == PIP && canWeave(p);
        label(191, 306, 0, TEAL, "R1  Questions");
        label(370, 306, 0, TEAL, "%d / %d voices", storyCount(heard(p)), PATCHES);
        label(532, 306, 0, MUTED, "B  Leave");
        for (int k = 0; k < 2 + ready; ++k) {
            int y = 342 + 43 * k;
            const char *question = k == 2 ? "Sew a coat from our stories."
                                   : k    ? "What did you see at sunrise?"
                                          : "What do you miss about the dark?";
            rect(33, y, 574, 38, d == k ? SELECTED : 0x1d2b43, 255);
            icon(44, y + 6, 25, k == 2 ? I_PEOPLE : k ? I_SUN : I_MOON, k ? GOLD : TEAL);
            label(84, y + 7, 0, d == k ? GOLD : CREAM, "%s", question);
            if (k < 2 && heardStory(p, i, k))
                icon(489, y + 8, 22, I_CHECK, TEAL);
            touchCell(33, y, 574, 42, TOUCH_MEMORY, k, A);
            touchName(question);
            if (d == k && !TOUCH_UI)
                label(540, y + 7, 0, GOLD, "A");
        }
        if (!ready)
            label(-320, 437, 0, MUTED, "%s",
                  p->woven      ? "Friends    /    Read the quilt in your journal"
                  : canWeave(p) ? "Return to Pip to sew your coat."
                                : "Pip needs five voices for a quilt, including Pip's.");
        return;
    }
    label(411, 300, 0, mode == QUOTE && !d ? TEAL : GOLD, "%s",
          mode == FINISHED_QUILT ? "Patchwork"
          : d                    ? "First morning"
                                 : "Long night");
    paragraph(g->msg, 40, 344, 560, CREAM);
    if (mode == FINISHED_QUILT) {
        label(40, 441, 0, GOLD, p->xp == MAX_XP ? "XP full     Quilt finished" : "+25 XP     +5 Crafting");
        label(525, 441, 0, TEAL, "A   OK");
    } else {
        if (d == patchSide(p, i)) {
            icon(40, 441, 23, I_CHECK, TEAL);
            label(74, 441, 0, TEAL, "Stitched");
        } else
            label(40, 441, 0, GOLD, "X   Stitch this");
        label(294, 441, 0, TEAL, "A   Ask again       B   Leave");
    }
}
