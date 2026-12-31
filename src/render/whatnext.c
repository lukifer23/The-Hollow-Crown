#include "conversations.h"
#include "folio.h"
#include "interface.h"

// Big lines, few words, one button. The chosen idea is read out underneath.
static int badge(Idea it) {
    static const int icons[ERRANDS] = {I_HOME, I_MOON, I_STOVE, I_FISH, I_COIN, I_HAMMER, I_HEART, I_PACK, I_BELL, I_PAW, I_SUN, I_LEAF, I_CROWN, I_SPARK};
    switch (it.kind) {
    case IDEA_STORY:
    case IDEA_CHAPTER:
        return questIcon(it.id);
    case IDEA_HELLO:
    case IDEA_PERSON:
        return folkTalker(it.id) ? I_PEOPLE : I_PAW;
    case IDEA_SIDE:
        return I_COMPASS;
    case IDEA_PLACE:
        return I_FAR;
    default:
        return icons[it.id];
    }
}
static const char *kindOf(const Save *p, Idea it) {
    return it.kind == IDEA_STORY     ? "Your story"
           : it.kind == IDEA_CHAPTER ? journalRow(p, it.id) < 0 ? "New" : "Book"
           : it.kind == IDEA_HELLO   ? "Somebody new"
           : it.kind == IDEA_SIDE    ? signedDanger(sideArea(p, it.id)) ? "Only if you want to" : "On the notice board"
           : it.kind == IDEA_PLACE   ? "Somewhere new"
           : it.kind == IDEA_PERSON  ? folio[LEAF_FOLK + it.id].type
                                     : "Whenever you like";
}
void whatNextPanel(const Game *g) {
    const NextUp *u = &g->next;
    static const char *const tabs[NEXT_TABS] = {"What next?", "Where can I...?", "Where's...?"};
    rect(0, 0, 640, 480, INK, 150);
    panel(17, 12, 606, 456);
    int tab=TOUCH_UI ? 60:42;
    for (int i = 0; i < NEXT_TABS; i++) {
        bool on = i == u->tab;
        touchCell(33 + i * 193, 21, 192, tab, TOUCH_IDEA_TAB, i, 0);
        touchName(tabs[i]);
        rect(33 + i * 193, 22, 188, tab-4, on ? SELECTED : 0x1a273e, 255);
        if (on)
            rect(33 + i * 193, 15+tab, 188, 3, GOLD, 255);
        label(-33 - i * 193 - 94, 9+tab/2, 0, on ? GOLD : MUTED, "%s", tabs[i]);
    }
    if (!u->count) {
        icon(293, 142, 54, I_PEOPLE, TEAL);
        label(-320, 220, 1, GOLD, "You haven't met anybody yet");
        label(-320, 262, 0, CREAM, "Say hello to somebody, and they'll be on this page.");
        label(-320, 436, 0, CREAM, "L1 / R1   Turn the page       B   Back");
        return;
    }
    int rows=TOUCH_UI ? 3:IDEAS_SHOWN, pitch=TOUCH_UI ? 67:44;
    int first = u->at / rows * rows;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        first=touchList(u->at,u->count,rows,u->at-1);
        appleDisplay.list.pitch=pitch;
        if (u->count>rows) rect(610,86+first*200/u->count,4,rows*200/u->count,GOLD,220);
    }
#endif
    for (int i = first; i < u->count && i < first + rows; i++) {
        int y = (TOUCH_UI ? 86:70) + (i - first) * pitch;
        touchCell(33, y, 574, pitch, TOUCH_IDEA, i, 0);
        touchName(ideaTitle(g,u->list[i]));
        bool hot = i == u->at;
        rect(33, y, 574, pitch-3, hot ? SELECTED : 0x1a273e, 255);
        if (hot)
            rect(33, y, 5, pitch-3, GOLD, 255);
        y+=(pitch-44)/2;
        icon(47, y + 6, 29, badge(u->list[i]), hot ? GOLD : TEAL);
        label(88, y + 9, 0, hot ? GOLD : CREAM, "%s", ideaTitle(g, u->list[i]));
        const char *where = places[ideaArea(g, u->list[i])].name;
        int right = 595 - textWidth(where, 0);
        int middle = right < 416 ? right - 34 : 382;
        if (u->list[i].kind == IDEA_CHAPTER)
            label(-middle, y + 9, 0, hot ? CREAM : MUTED, "%s", kindOf(&g->p, u->list[i]));
        if (u->list[i].kind == IDEA_STORY)
            icon(middle - 11, y + 9, 22, I_PIN, TEAL);
        label(right, y + 9, 0, TEAL, "%s", where);
    }
    Idea it = u->list[u->at];
    rect(33, 296, 574, 126, 0xf8e0b0, 255);
    rect(33, 296, 5, 126, 0x5aa6a0, 255);
    const char *deed = ideaGoal(g, it);
    label(52, 302, 0, 0x9a3f2c, "%s", *deed ? deed : kindOf(&g->p, it));
    if (u->count > rows) {
        char at[32];
        snprintf(at, sizeof at, "%d / %d", u->at + 1, u->count);
        label(595 - textWidth(at, 0), 303, 0, 0x6a5a5c, "%s", at);
    }
    paragraph(ideaWords(g, it), 52, 326, 540, 0x362738);
    label(-320, 436, 0, CREAM, "%s", TOUCH_UI ? (u->tab == NEXT_IDEAS ? "A   Take me       X   More ideas       B   Back"
                                                                      : "A   Take me       B   Back")
                                                          : u->tab == NEXT_IDEAS ? "A   Take me       X   More ideas       L1 / R1   Turn the page"
                                                          : "A   Take me       L1 / R1   Turn the page       B   Back");
    if (g->notice) {
        rect(33, 296, 574, 126, 0xf8e0b0, 255);
        label(-320, 346, 0, 0x362738, "%s", g->msg);
    }
}
// How wide the longest line is, for the check that nothing runs into anything.
bool ideaFits(const Game *g, Idea it) {
    if (it.kind == IDEA_CHAPTER &&
        (textWidth(ideaTitle(g, it), 0) > 262 ||
         textWidth(ideaTitle(g, it), 0) + textWidth(places[ideaArea(g, it)].name, 0) > 595 - 88 - 66))
        return false;
    return textWidth(ideaTitle(g, it), 0) + textWidth(places[ideaArea(g, it)].name, 0) <= 595 - 88 - 14 &&
           proofParagraph(ideaWords(g, it), 700, 326, 540, 0) <= 426 && textWidth(ideaGoal(g, it), 0) <= 540;
}
// Little lights just off the ground, like a runway. They bob, and a brighter
// one runs along them, the way to go.
void wayLightsDrawn(const Game *g) {
    Point at[12];
    int n = wayLights(g, at, COUNT(at)), a = g->p.area;
    float t = g->poseTime * DT, run = fmodf(t * 7, 17), fade = steadyTrail(g) ? 1 : clamp(g->next.lights / 90.f, 0, 1);
    for (int i = 0; i < n; i++) {
        float bright = clamp(1 - fabsf(run - i) * .55f, 0, 1), r = (.15f + .08f * bright) * fade;
        float y = surface(a, at[i].x, at[i].z) + .42f + .06f * sinf(t * 2.4f + i * 1.3f);
        if (!inView(at[i].x, at[i].z, .4f))
            continue;
        glowPool(a, at[i].x, at[i].z, .6f + .25f * bright, (int)((130 + 90 * bright) * fade), 0xffd25a);
        int first = nv;
        taper(at[i].x, y, at[i].z, r, .004f, r * 1.7f, 4, 0xffffff);
        taper(at[i].x, y - r * 1.4f, at[i].z, .004f, r, r * 1.4f, 4, 0xffffff);
        for (int k = first; k < nv; k++) { // They shine by themselves, a bit deeper underneath
            bool top = k < first + (nv - first) / 2;
            verts[k].r = 255, verts[k].g = (top ? 214 : 184) + (int)(30 * bright), verts[k].b = (top ? 92 : 62) + (int)(120 * bright), verts[k].a = 0;
        }
    }
}
