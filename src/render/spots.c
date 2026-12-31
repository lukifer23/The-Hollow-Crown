#include "compass.h"
#include "interface.h"
#include <stdio.h>
#include <string.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// One named place on a local map, wherever that map was opened from.
void spotCard(const Game *g, int site, int x, int y, int left, int top) {
    int width = 588 - left;
    Site s = liveSite(g, site);
    // Palace doors, gears and the bakery stool acquire new uses.
    // Keep their local and remote cards in step with the A prompt.
    bool ticket = site == DIVER_JETTY && rillWaiting(&g->p);
    const char *title = ticket || site >= WEST_FLUE ? s.name : sites[site].name;
    bool danger = strstr(title, "Danger");
    icon(x - 15, y - 29, 30, I_PIN, INK);
    icon(x - 13, y - 27, 26, I_PIN, danger ? RUST : GOLD);
    char name[60];
    snprintf(name, sizeof name, "%s", title);
    char *tail = strstr(name, "   /   "); // The second half is on the line below
    if (tail && (danger || wayTo(site) >= 0))
        *tail = 0;
    const char *kind = ticket ? "Rue's show" : spotKind(site);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfSpotNote(g,site,left,top,name,kind,danger);
        return;
    }
#endif
    int next = paragraph(name, left, top, width, danger ? RUST : GOLD);
    if (*kind)
        next = paragraph(kind, left, next + 8, width, wayTo(site) >= 0 || danger ? TEAL : CREAM);
    if (!g->far.look) {
        label(left, next + 14, 0, CREAM, "%.0f m from here", (double)dist(s.x - g->p.x, s.z - g->p.z));
    }
    label(left, 322, 0, MUTED, "%d of %d", g->row, mapRows(g) - 1);
    label(left, 351, 0, TEAL, "Up / Down   Look");
    label(-320, 418, 0, CREAM, "%s", g->far.look ? "L1 / R1   Places       A   Pin this spot       B   World" : "A   Take me there       B   Journal       START   World");
}
// The local map of somewhere else. Everything on it is the same, except that
// the traveler isn't.
void lookingAt(Game *g, void (*draw)(Game *)) {
    int home = g->p.area;
    if (g->far.look)
        g->p.area = g->far.look - 1;
    draw(g);
    g->p.area = home;
}

// What the story is really waiting for. The needle already says which door.
void nextDeed(const Game *g, int quest, int x, int y, int width) {
    int area = g->p.area;
    const Task *t = journeysEnd(g, quest, &area);
    char line[120];
    if (!t || area == g->p.area || !routed(g->p.area)) {
        label(x, y, 0, TEAL, "%s", questStep(g, quest)->goal);
        return;
    }
    snprintf(line, sizeof line, "%s   /   %s", t->goal, places[area].name);
    label(x, y, 0, TEAL, "%s", textWidth(line, 0) <= width ? line : t->goal);
}
