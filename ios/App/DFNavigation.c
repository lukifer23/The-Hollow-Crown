#include "DFNavigation.h"
#include "conversations.h"
#include <limits.h>

static struct {
    bool tapped, pointing, openMap, enterMap, horizontal;
    TouchRegion region;
    Point point;
    int steps, zoom;
} pending;

int dfNavContext(const Game *g) {
    int mode = 0;
    switch (g->page) {
    case TITLE: mode = g->shelf.mode + 8 * g->visit.showTime; break;
    case CREATE: case DRESSING: mode = g->trims; break;
    case TALK: mode = g->stories.mode; break;
    case BOOK: mode = g->bookTab; break;
    case MAP: mode = g->desk.mode + 16 * (g->peopleChart + 2 * g->regionChart + 4 * g->far.look); break;
    case CONTENTS: mode = g->index.leads + 2 * g->index.work + 4 * g->index.letGo +
                          8 * !!g->index.reply + 16 * g->index.filter; break;
    case WHAT_NEXT: mode = g->next.tab; break;
    case SHOP: mode = g->shop; break;
    }
    return g->page + 256 * (mode + 256 * (g->pen.open + 2 * g->p.area));
}
void dfNavCancel(void) {
    memset(&pending, 0, sizeof pending);
    appleDisplay.list.valid = false;
}

int dfNavHit(double x, double y) {
    int best = -1;
    double nearest = INT_MAX;
    // Overlay commands are drawn last. Use the closest visible marker when
    // several destinations share the same fingertip-sized hit area.
    for (int i = appleDisplay.count - 1; i >= 0; --i) {
        const TouchRegion *r = &appleDisplay.regions[i];
        if (x < r->x || x >= r->x+r->w || y < r->y || y >= r->y+r->h) continue;
        if (r->target != TOUCH_MARK && r->target != TOUCH_FAR && r->target != TOUCH_REGION)
            return i;
        double dx = x-r->x-r->w*.5, dy = y-r->y-r->h*.5;
        if (dx*dx + dy*dy < nearest) {
            nearest = dx*dx + dy*dy;
            best = i;
        }
    }
    return best;
}

int dfNavPress(const Game *g, double x, double y) {
    int i = dfNavHit(x, y);
    if (i < 0) return 0;
    TouchRegion r = appleDisplay.regions[i];
    if (r.target == TOUCH_HOLD && r.value == g->row && g->shelf.armed)
        return r.button;
    return 0;
}
void dfNavQueue(int index, double x) {
    if (index < 0 || index >= appleDisplay.count || pending.tapped) return;
    TouchRegion r = appleDisplay.regions[index];
    if (r.split) r.button = x < r.split ? LEFT : RIGHT;
    pending.steps = 0;
    pending.region = r;
    pending.tapped = true;
}

void dfNavPoint(float x, float z) {
    pending.pointing = true;
    pending.point = (Point){x,z};
}
void dfNavMap(void) { pending.openMap = true; }
void dfNavZoom(int steps) { pending.zoom = (int)clamp(pending.zoom + steps, -3, 3); }
void dfNavScroll(int horizontal, int steps) {
    if (!steps) { pending.steps = 0; return; }
    if (pending.tapped) return;
    if (pending.horizontal != !!horizontal || (pending.steps < 0) != (steps < 0)) pending.steps = 0;
    pending.steps = (int)clamp(pending.steps + steps, -12, 12);
    pending.horizontal = !!horizontal;
}

static unsigned scrollCommand(Game *g) {
    int dir = pending.steps < 0 ? -1 : 1;
    pending.steps -= dir;
    int n = 0, row = g->row;
    if (g->pen.open || g->page == PLAY) return 0;
    if (g->page == HELP || g->page == FAR_MAP) return dir < 0 ? L : R;
    if (g->page == MAP && g->desk.mode == TRACE_PATH) return dir < 0 ? LEFT : RIGHT;
    if (pending.horizontal) {
        if (g->page == WHAT_NEXT || (g->page == MAP && g->regionChart && !g->desk.mode))
            return dir < 0 ? L : R;
        if (g->page == OPTIONS || g->page == CREATE || g->page == DRESSING) dir = -dir;
        return dir < 0 ? LEFT : RIGHT;
    }
    switch (g->page) {
    case TITLE: if (!g->shelf.mode) n = TRAVELERS+1; break;
    case PAUSE: n = 7; break;
    case OPTIONS: n = 15; break;
    case CONTENTS:
        n = g->index.work ? JOB_SLOTS : g->index.count;
        row = g->index.work ? g->index.slip : g->index.cursor;
        break;
    case MY_GUIDE: row = g->guideRow; n = GUIDE_CHOICES; break;
    case WHAT_NEXT: row = g->next.at; n = g->next.count; break;
    case MAP:
        if (g->desk.mode == MOVE_CURSOR) return dir < 0 ? R : L;
        if (g->desk.mode == PLACE_LIST) {
            row = g->desk.stops.row;
            n = g->desk.stops.count;
        }
        break;
    case BOOK:
        if (g->bookTab == QUESTS) {
            n = journalCount(&g->p);
            row = journalRow(&g->p,g->row);
        } else if (g->bookTab == PACK) n = weaponCount(&g->p);
        break;
    }
    if (n && (row+dir < 0 || row+dir >= n)) {
        pending.steps = 0;
        return 0;
    }
    if (appleDisplay.list.valid && appleDisplay.list.count > appleDisplay.list.rows)
        appleDisplay.list.first = (int)clamp(appleDisplay.list.first + dir, 0,
                                              appleDisplay.list.count - appleDisplay.list.rows);
    return dir < 0 ? UP : DOWN;
}

// Only change transient focus here. Accepting, following, spending, saving,
// and every destructive confirmation go through the ordinary game tick.
static unsigned selectTarget(Game *g, TouchRegion r) {
    int i = r.value;
    switch (r.target) {
    case TOUCH_ACTION: break;
    case TOUCH_HOLD:
        g->row = i;
        return 0; // first tap selects, a fresh press must cover the whole hold
    case TOUCH_ROW:
        if (g->page == TITLE && g->shelf.mode == SHELF_SLOTS && (unsigned)i < TRAVELERS &&
            i != g->row && (g->slotState[i] || g->shelf.lost[i])) r.button = 0;
        if (g->page == BOOK && g->row != i) g->hint = 0;
        g->row = i;
        break;
    case TOUCH_LETTER: g->pen.letter = i; break;
    case TOUCH_TAB: journalTab(g,i); break;
    case TOUCH_FILTER: contentsFilter(g,i); break;
    case TOUCH_NOTICE:
        if ((unsigned)i < (unsigned)g->index.count) g->index.cursor = i;
        break;
    case TOUCH_JOB:
        if (g->index.slip != i) {
            g->index.slip = i;
            g->index.letGo = g->index.reply = g->notice = 0;
        }
        break;
    case TOUCH_IDEA: g->next.at = i; g->notice = 0; break;
    case TOUCH_IDEA_TAB:
        if (i != g->next.tab) return i == (g->next.tab+1)%NEXT_TABS ? R : L;
        break;
    case TOUCH_MARK: g->row = i; break;
    case TOUCH_REGION: g->row = i; g->chartPan = 0; break;
    case TOUCH_FLAG: atlasFlag(g,i); break;
    case TOUCH_STOP: g->desk.stops.row = i; break;
    case TOUCH_FAR: g->far.at = i; break;
    case TOUCH_GUIDE: g->guideRow = i; break;
    case TOUCH_STORY: g->stories.topic = i; break;
    }
    return r.button;
}

void dfNavApply(Game *g, Cmd *cmd) {
    if (cmd->hit) {
        dfNavCancel();
        return;
    }
    if (pending.pointing) {
        if (g->page == MAP) atlasPoint(g, pending.point.x, pending.point.z);
        pending.pointing = false;
    }
    unsigned action;
    if (pending.openMap) {
        pending.openMap = false;
        if (g->page != PLAY) return;
        pending.enterMap = true;
        action = SELECT;
    } else if (pending.tapped) {
        action = selectTarget(g, pending.region);
        pending.tapped = false;
        g->visit.idle = 0;
    } else if (pending.zoom && g->page == MAP) {
        action = pending.zoom > 0 ? R : L;
        pending.zoom += pending.zoom > 0 ? -1 : 1;
    } else if (pending.steps) {
        action = scrollCommand(g);
    } else return;
    *cmd = (Cmd){.hit = action, .held = action};
}
void dfNavAfterStep(Game *g) {
    // Enter through the book so the game's existing camera, weapon and
    // journal return-point handling is shared with physical input.
    if (pending.enterMap && g->page == BOOK && g->bookTab == QUESTS)
        journalInput(g, (Cmd){.hit=A, .held=A});
    pending.enterMap = false;
}
