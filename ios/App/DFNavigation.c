#include "DFNavigation.h"
#include "DFMotion.h"
#include "DFPanels.h"
#include "memories.h"
#include "conversations.h"
#include "room.h"
#include "standing.h"
#include <limits.h>

static struct {
    bool tapped, pointing, openMap, enterMap, horizontal, oneBreath;
    TouchRegion region;
    Point point;
    float turn, relicFrom, relicTo;
    int relicTick;
    int steps, zoom, subject, context;
} pending;

int dfNavContext(const Game *g) {
    int mode = 0;
    switch (g->page) {
    case PLAY: mode = g->cart.active + 2*g->line.active + 4*(g->bout.running && g->bout.rail); break;
    case INN_BOOK: mode = g->lodge.review + 16*g->lodge.tab; break;
    case WAYBILL: mode = g->deskBook.review + 16*g->deskBook.tab; break;
    case GREY_PAGE: mode = g->grey.mode; break;
    case TABLE_GAMES: mode = g->table.at + 32*!!g->table.finished; break;
    case CASE_PAGE: mode = g->file.mode + 64 * !!g->file.pause; break;
    case FIELD_GUIDE: mode = g->folioView; break;
    case ROOT_RUN: mode = g->leaf.state; break;
    case YARD_PAGE: mode = g->yard.mode; break;
    case WORKSHOP: mode = g->bench.mode; break;
    // The next board can have a button in exactly the same place.
    // Release old contacts before the automatic turn of the page.
    case PAN_STACK: mode = g->pans.round + 4*!!g->pans.wait; break;
    case LAKE_LIGHTS: mode = g->lake.round + 4*!!g->lake.wait; break;
    case LOW_SONG: mode = !!g->song.done; break;
    case ESCORT_PAGE: mode = g->escort.mode; break;
    // Pin address and Offer keep their position across different letters.
    case AIRMAIL: mode = g->flight.card*POST_BAG + g->flight.paper; break;
    case ROUND_PAGE: mode = g->winds.night.stage + 16*g->winds.night.help + 32*!!g->winds.peak.here; break;
    case FARSTEP_PAGE: mode = g->foot.mode; break;
    case PORTRAIT_PAGE: mode = g->portrait.tab; break;
    case PALACE_PAGE: mode = g->palace.mode; break;
    case TITLE: mode = g->shelf.mode + 8 * g->visit.showTime; break;
    case CREATE: case DRESSING: mode = g->trims; break;
    case TALK: mode = g->stories.mode + 32 * !!(teaChoice(g) || tableChoice(g)); break;
    case COTTAGE_BOOK: mode = !!g->drawing.sure; break;
    case SAND_PAGE: mode = g->sand.mode; break;
    case GREEN_PAGE:
        mode=g->green.mode;
        // A finger already down on Choose cannot confirm a different
        // choice made by a second finger in the meantime.
        if (mode==STAGE_CHAIR || mode==STAGE_RULES) mode+=64*!!g->green.row;
        break;
    case MILL_PAGE: mode = g->mill.mode; break;
    case LAMP_TABLE: mode = g->road.mode + 2 * g->road.road; break;
    case SLEEVE_PAGE: mode = g->hem.mode + 32 * g->hem.frame.frame; break;
    case SUPPER_PAGE: mode = g->meal.mode + 16 * !!g->meal.boat.clock; break;
    case BUTTON_PAGE: mode = g->tub.mode; break;
    case LOCK_PILOT: mode = g->p.skiff % POOLS; break;
    case ANGLING: mode = (g->rod.mode == SLIPPED || g->rod.mode == LANDED) ? g->rod.mode : 0; break;
    case BOOK: mode = g->bookTab; break;
    case KEEPSAKES: mode = g->row; break;
    case RECAP: mode = g->storyNotes ? STORY_PRINTS : g->row; break;
    case POTTERY: mode = g->clay.mode + 8*g->clay.step + 32*g->clay.row; break;
    case MAP: mode = g->desk.mode + 16 * (g->peopleChart + 2 * g->regionChart + 4 * g->far.look); break;
    case CONTENTS: mode = g->index.choosing ? 88+g->index.answer : g->index.leads + 2 * g->index.work + 4 * g->index.letGo +
                          8 * !!g->index.reply + 16 * g->index.filter; break;
    case WHAT_NEXT: mode = g->next.tab; break;
    case SHOP: mode = g->shop + 16*!!g->shopNeeds; break;
    case FINERY_BOX: mode = g->box.stall + 2*g->box.sure; break;
    case MONEY: mode = g->money.details + 2*(g->money.repair>=0); break;
    case PANTRY: mode = !!g->hamper.count + 2*(g->hamper.count && g->hamper.confirm); break;
    }
    if (onActionFloor(g)) mode |= 128;
    return g->page + 256 * (mode + 256 * (g->pen.open + 2 * g->p.area));
}
void dfNavCancel(void) {
    memset(&pending, 0, sizeof pending);
    appleDisplay.list.valid = false;
    appleDisplay.nearby.count = appleDisplay.nearby.first = 0;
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
    if (r.target == TOUCH_PRESS) return r.button;
    if (r.target == TOUCH_HOLD && r.value == g->row && g->shelf.armed)
        return r.button;
    return 0;
}
// Sort candidates by distance, nearest first. Very dense road maps can
// project a whole village into a circle smaller than a fingertip.
static bool chooseNearby(TouchRegion point, double x, double y) {
    if (point.target != TOUCH_MARK && point.target != TOUCH_REGION && point.target != TOUCH_FAR)
        return false;
    double distance[COUNT(appleDisplay.nearby.points)];
    int n = 0;
    for (int i=0; i<appleDisplay.count; ++i) {
        TouchRegion r = appleDisplay.regions[i];
        if (r.target != point.target || x < r.x || x >= r.x+r.w || y < r.y || y >= r.y+r.h)
            continue;
        double dx = x-r.x-.5*r.w, dy = y-r.y-.5*r.h;
        double d = dx*dx+dy*dy;
        int j = n++;
        while (j && distance[j-1] > d) {
            appleDisplay.nearby.points[j] = appleDisplay.nearby.points[j-1];
            distance[j] = distance[j-1];
            --j;
        }
        appleDisplay.nearby.points[j] = r;
        distance[j] = d;
    }
    if (n < 2) return false;
    appleDisplay.nearby.count = n;
    appleDisplay.nearby.directory = false;
    appleDisplay.nearby.first = 0;
    return true;
}
// Build from this frame's visible stops. Opening the index can neither
// disclose a hidden destination nor execute the selected travel action.
static void worldIndex(int current) {
    TouchRegion *rows = appleDisplay.nearby.points;
    int n = 0;
    for (int i=0; i<appleDisplay.count; ++i) {
        TouchRegion r = appleDisplay.regions[i];
        if (r.target!=TOUCH_FAR) continue;
        int j = n++;
        while (j && strcmp(rows[j-1].name,r.name)>0) {
            rows[j] = rows[j-1];
            --j;
        }
        rows[j] = r;
    }
    int at = 0;
    while (at<n && rows[at].value!=current) ++at;
    appleDisplay.nearby.count = n;
    appleDisplay.nearby.directory = true;
    appleDisplay.nearby.current = current;
    int half = touchNearbyRows()/2;
    appleDisplay.nearby.first = at>half ? at-half : 0;
}
void dfNavQueue(int index, double x, double y) {
    if (index < 0 || index >= appleDisplay.count) return;
    TouchRegion r = appleDisplay.regions[index];
    if (pending.tapped && (pending.region.target != TOUCH_TRACE || r.target != TOUCH_TRACE))
        return;
    pending.relicTick=0;
    if (r.target == TOUCH_TRACE) {
        if (!isfinite(x)) return;
        double t = (x-r.x-r.value)/(r.w-2.*r.value);
        r.value = (int)round(clamp(t,0,1)*65536.);
    }
    pending.steps = 0;
    if (r.target == TOUCH_FAR_LIST) {
        worldIndex(r.value);
        return;
    }
    if (r.target == TOUCH_DISMISS) {
        appleDisplay.nearby.count = 0;
        return;
    }
    if (r.target == TOUCH_CHOICE) {
        if ((unsigned)r.value >= (unsigned)appleDisplay.nearby.count) return;
        r = appleDisplay.nearby.points[r.value];
        appleDisplay.nearby.count = 0;
    } else if (chooseNearby(r,x,y)) return;
    if (r.split) r.button = x < r.split ? LEFT : RIGHT;
    pending.region = r;
    pending.tapped = true;
}

void dfNavPoint(float x, float z) {
    if (!isfinite(x) || !isfinite(z)) return;
    pending.pointing = true;
    pending.point = (Point){x,z};
}
bool dfNavScene(int subject,int context) {
    if (!subject || pending.tapped || pending.openMap || pending.subject) return false;
    pending.subject=subject;
    pending.context=context;
    return true;
}
void dfNavMap(void) { pending.openMap = true; }
void dfNavZoom(int steps) { pending.zoom = (int)clamp(pending.zoom + steps, -3, 3); }
void dfNavScroll(int horizontal, int steps) {
    if (!steps) { pending.steps = 0; return; }
    if (pending.tapped) return;
    pending.relicTick=0;
    if (pending.horizontal != !!horizontal || (pending.steps < 0) != (steps < 0)) pending.steps = 0;
    pending.steps = (int)clamp(pending.steps + steps, -12, 12);
    pending.horizontal = !!horizontal;
}

static unsigned scrollCommand(Game *g) {
    int dir = pending.steps < 0 ? -1 : 1;
    pending.steps -= dir;
    int n = 0, row = g->row;
    if (appleDisplay.nearby.count) {
        int max = appleDisplay.nearby.count-touchNearbyRows();
        if (max > 0) appleDisplay.nearby.first = (int)clamp(appleDisplay.nearby.first+dir,0,max);
        return 0;
    }
    if (g->pen.open || g->page == PLAY || (g->page == COTTAGE_BOOK && g->drawing.sure)) return 0;
    if (g->page == HELP || g->page == FAR_MAP) return dir < 0 ? L : R;
    if (g->page==MAP && g->far.look)
        return pending.horizontal ? (dir<0 ? L : R) : (dir<0 ? UP : DOWN);
    if (g->page == MAP && g->desk.mode == TRACE_PATH) return dir < 0 ? LEFT : RIGHT;
    if (pending.horizontal) {
        if (g->page == PORTRAIT_PAGE || g->page == READING || g->page == KEEPSAKES ||
            g->page == BAND_PAGE) return dir < 0 ? L : R;
        if (g->page == WHAT_NEXT || (g->page == MAP && (g->desk.mode==PLACE_LIST ||
            (g->regionChart && !g->peopleChart && !g->desk.mode))))
            return dir < 0 ? L : R;
        if (g->page == OPTIONS || g->page == CREATE || g->page == DRESSING) dir = -dir;
        return dir < 0 ? LEFT : RIGHT;
    }
    switch (g->page) {
    case TITLE: if (!g->shelf.mode) n = TRAVELERS+1; break;
    case BAND_PAGE:
        if (!g->band.lesson && !appleDisplay.studying)
            appleDisplay.tuneAt=(int)clamp(appleDisplay.tuneAt+dir,0,TUNE_KINDS-1);
        return 0;
    case CASE_PAGE:
        if (g->file.mode==FILE_PAIR || g->file.mode==FILE_NOTES) {
            n=RIVER_NOTES;
            row=g->file.row;
        }
        break;
    case PAUSE: n = 7; break;
    case SUPPLIES: n = bagRows(&g->p); break;
    case FISH_BOOK: n=FISH_KINDS; break;
    case STEWPOT:
        if (g->stew.came) return 0;
        n=g->stew.page ? DISHES : LARDER;
        break;
    case FINERY_BOX: n = FINERY_COUNT; break;
    case INN_BOOK:
        if (g->lodge.review) return 0;
        n=innRows(g->lodge.tab);
        break;
    case WAYBILL:
        if (g->deskBook.review || g->deskBook.tab==ACCOUNTS) return 0;
        n=RUNS;
        break;
    case PANTRY:
        if (g->hamper.count) {
            if (g->hamper.confirm) return 0;
            n = g->p.partnership;
            row = g->hamper.run;
        } else n = bagRows(&g->p);
        break;
    case MONEY:
        if (!g->money.details) n = BUSINESSES;
        else {
            if (g->money.repair<0) return 0;
            // The game's cursor skips finished work. Stop at the last
            // outstanding job, even when the last row is already done.
            int i = g->money.repair + dir;
            while ((unsigned)i<REPAIRS && mended(&g->p,i)) i+=dir;
            if ((unsigned)i>=REPAIRS) { pending.steps=0; return 0; }
        }
        break;
    case SHOP:
        n = stallRows(&g->p,g->shop);
        if (g->shopNeeds) {
            if ((unsigned)row >= (unsigned)n) return 0;
            n = stalls[g->shop].deals[row].needs[1].count ? 2 : 1;
            row = g->shopNeeds-1;
        }
        break;
    case OPTIONS: n = 15; break;
    case CONTENTS:
        if (g->index.choosing) {
            pending.steps=0;
            return 0;
        }
        n = g->index.work ? JOB_SLOTS : g->index.count;
        row = g->index.work ? g->index.slip : g->index.cursor;
        break;
    case FIELD_GUIDE:
        if (g->wild.binding) { n=KINDS-IVI_PAGES; row=g->row-IVI_PAGES; break; }
        if (g->folioView==LEAF_SPY) { n=OUTINGS; row=g->spying; }
        if (g->folioView == LEAF_INDEX) {
            int list[PLATE_COUNT];
            n = leafNumbers(&g->p,folio[g->row].group,list);
            for (row = 0; row < n && list[row] != g->row; row++) {}
        }
        break;
    case COTTAGE_BOOK: n = cottageRows(&g->p); row = g->drawing.row; break;
    case SIGNPOST: n = signs[g->inspected].count; row = g->row; break;
    case WEAVING: n = 3; row = g->row; break;
    case MY_GUIDE: row = g->guideRow; n = GUIDE_CHOICES; break;
    case WHAT_NEXT: row = g->next.at; n = g->next.count; break;
    case MAP:
        if (g->desk.mode == MOVE_CURSOR) return dir < 0 ? R : L;
        if (!g->desk.mode && g->peopleChart) n = townSize(&g->p);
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
        else if (g->bookTab == SKILLS) n = SKILL_COUNT+(g->p.club&IN_CLUB ? TRADES : 0);
        else if (g->bookTab == OUTFITS) n = noutfits+1;
        else if (g->bookTab == FRIENDS) {
            // Reed and Cinder, the four lodgers, then the quilt.
            n = FRIEND_PAGES;
            row = g->row==PETS ? n-1 : g->row>=FIRST_LODGER ? g->row-1 : g->row;
        }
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
static unsigned pedalKey(const Game *g,int site) {
    if (!dfPedalInReach(g,site)) return 0;
    return DF_SITE_TAP|A|(unsigned)(site-HORN_PEDAL+1)*DF_FOE_UNIT;
}

// Turn the displayed object on its own axis. End exactly on either
// face so a player unable to drag can also read the ferryman's mark.
static void turnRelic(Game *g) {
    int ticks=18;
    float t=g->opt.steady || appleDisplay.reduceMotion ? 1.f : pending.relicTick/(float)ticks;
    float eased=t*t*(3-2*t);
    g->spin=pending.relicFrom+(pending.relicTo-pending.relicFrom)*eased;
    if (t>=1) pending.relicTick=0;
    else ++pending.relicTick;
}

static unsigned selectTarget(Game *g, TouchRegion r) {
    int i = r.value;
    switch (r.target) {
    case TOUCH_EVIDENCE: {
        if (g->page!=CASE_PAGE) return 0;
        FileView *f=&g->file;
        // Theory answers use point. The table reuses it for the person
        // whose birthday this is, and the clock for the hour hand.
        int *focus=f->mode==FILE_NAME && (f->kind==BEARING_FILE || f->kind==SLIP_FILE ||
                    f->kind==DEBT_FILE) ? &f->point : &f->row;
        if (*focus!=i) {
            *focus=i;
            if (f->mode==FILE_WHERE || f->mode==FILE_TABLE || f->mode==FILE_DAY) f->text=0;
            g->sound=RUSTLE;
        }
        break;
    }
    case TOUCH_TUNE:
        if (g->page==BAND_PAGE && !g->band.lesson) {
            if (i==0) appleDisplay.studying=0;
            else if ((unsigned)(i-1)<TUNE_KINDS && tuneKnown(&g->p,i-1)) {
                appleDisplay.tuneAt=i-1;
                appleDisplay.studying=i;
            }
        }
        return 0;
    case TOUCH_ACTION: case TOUCH_PRESS:
        if (g->page==CONTENTS && g->index.work && g->index.letGo) {
            if (r.button==B) {
                g->index.letGo = false;
                return 0;
            }
            if (r.button&(SPRINT|SHOT)) g->index.letGo = false;
        }
        break;
    case TOUCH_CHOICE: case TOUCH_DISMISS: case TOUCH_FAR_LIST: case TOUCH_ADJUST: return 0;
    case TOUCH_HOLD:
        g->row = i;
        return 0; // first tap selects, a fresh press must cover the whole hold
    case TOUCH_REPAIR:
        if (g->page==MONEY && g->money.details && g->row==INN_TRADE &&
            (unsigned)i<REPAIRS && !mended(&g->p,i)) {
            g->money.repair = i;
            g->notice = 0;
        }
        return 0;
    case TOUCH_DELIVERY: case TOUCH_QUANTITY:
        if (g->page==PANTRY && g->hamper.count && !g->hamper.confirm && servesCottage(&g->p)) {
            if (r.target==TOUCH_DELIVERY && (unsigned)i<(unsigned)g->p.partnership)
                g->hamper.run = i;
            if (r.target==TOUCH_QUANTITY && i>0 && i<=HAMPER_LIMIT)
                g->hamper.count = i;
            g->notice = 0;
        }
        return 0;
    case TOUCH_INGREDIENT:
        if (g->page==SHOP && g->shopNeeds && (unsigned)i<2 &&
            (unsigned)g->row<(unsigned)stallRows(&g->p,g->shop) &&
            stalls[g->shop].deals[g->row].needs[i].count && g->shopNeeds!=i+1)
            return i ? DOWN : UP;
        return 0;
    case TOUCH_STAGE_WHEEL:
        if (g->page!=GREEN_PAGE || g->green.mode!=STAGE_PIPES || (unsigned)i>=ELBOWS ||
            houseRound(g->p.curtain)>=HOUSE_CATCHES) return 0;
        g->green.row=i;
        return X;
    case TOUCH_ROW:
        if (g->page==GREEN_PAGE && (g->green.mode==STAGE_RULES || g->green.mode==STAGE_CHAIR))
            return (unsigned)i<2 && g->green.row!=i ? (i ? RIGHT : LEFT) : 0;
        // Changing the destination also cancels a pending confirmation.
        if (g->page==WATER_CHOICE) return (unsigned)i<2 && g->row!=i ? (i ? DOWN : UP) : 0;
        if (g->page==STEWPOT && (g->stew.came || (unsigned)i>=(g->stew.page ? DISHES : LARDER))) return 0;
        if ((g->page==STEWPOT || g->page==SHOP || g->page==SUPPLIES || g->page==PANTRY || g->page==MONEY ||
             g->page==WAYBILL || g->page==INN_BOOK || g->page==FISH_BOOK) &&
            g->row!=i) g->notice = 0;
        if (g->page==FINERY_BOX && g->row!=i) {
            g->box.sure = false;
            g->notice = 0;
        }
        if (g->page == TITLE && g->shelf.mode == SHELF_SLOTS && (unsigned)i < TRAVELERS &&
            i != g->row && (g->slotState[i] || g->shelf.lost[i])) r.button = 0;
        if (g->page == BOOK && g->row != i) {
            g->hint = 0;
            if (g->bookTab==FRIENDS) g->notice = g->respond = 0;
        }
        if ((g->page==CREATE || g->page==DRESSING) && g->trims && g->row!=i) {
            g->spin = lookRow(g,i)==CLOAK_SIGN ? PI : 0;
            g->closeUp = lookRow(g,i)==STREAK_DYE;
        }
        g->row = i;
        break;
    case TOUCH_LETTER:
        if (g->page==NAMING) g->letter = i;
        else if (g->pen.open) g->pen.letter = i;
        else return 0;
        break;
    case TOUCH_TAB: journalTab(g,i); break;
    case TOUCH_FILTER: contentsFilter(g,i); break;
    case TOUCH_NOTICE:
        if ((unsigned)i < (unsigned)g->index.count) g->index.cursor = i;
        break;
    case TOUCH_BENCH_ROW: {
        // Preview a choice with a single step. Opening the smith's
        // first row can pay a reward, so keep Open a separate tap.
        const Workshop *b=&g->bench;
        int count=b->mode==BENCH_CARD ? 3 : b->mode==FLOOR_CHOICE ? 2 : 0;
        if (g->page!=WORKSHOP || i<0 || i>=count || i==b->row) return 0;
        return i==(b->row+1)%count ? DOWN : UP;
    }
    case TOUCH_JOB_ANSWER: {
        // All three replies are one move from each other. Keep the
        // board's own answer handler, including its rustle and wrapping.
        _Static_assert(REPLIES==3,"Update one-tap commission choices");
        if (g->page!=CONTENTS || !g->index.work || !g->index.choosing ||
            i<1 || i>REPLIES || i==g->index.answer) return 0;
        return i==1+g->index.answer%REPLIES ? RIGHT : LEFT;
    }
    case TOUCH_JOB:
        if (g->index.choosing) return 0;
        if (g->index.slip != i) {
            g->index.slip = i;
            g->index.letGo = g->index.reply = g->notice = 0;
        }
        break;
    case TOUCH_IDEA: g->next.at = i; g->notice = 0; break;
    case TOUCH_IDEA_TAB:
        if (i != g->next.tab) return i == (g->next.tab+1)%NEXT_TABS ? R : L;
        break;
    case TOUCH_SITE_LIST:
        if (g->page==MAP) lookingAt(g,dfLocalIndex);
        return 0;
    case TOUCH_MARK: g->row = i; break;
    case TOUCH_REGION: g->row = i; g->chartPan = 0; break;
    case TOUCH_SHEET:
        if (g->page == MAP && g->regionChart && i >= 0 && i < SURVEY_COUNT) {
            g->chartPan = i ? i : -1;
            g->row = 0;
        }
        break;
    case TOUCH_PIECE: g->table.spot = i; break;
    case TOUCH_COLUMN: g->table.column = i; break;
    case TOUCH_SWATCH: {
        g->row = i/SNUG_COLORS;
        int delta = i%SNUG_COLORS-snugColor(&g->p,g->row);
        if (!delta) return 0;
        if (delta > SNUG_COLORS/2) delta -= SNUG_COLORS;
        else if (delta < -SNUG_COLORS/2) delta += SNUG_COLORS;
        // Even a direct swatch tap uses the game's existing color changes.
        pending.steps = delta;
        pending.horizontal = true;
        return scrollCommand(g);
    }
    case TOUCH_GATE: g->lock.door = i; break;
    case TOUCH_ROPE: g->ropes.rope = i; break;
    case TOUCH_SPY: g->spying = i; break;
    case TOUCH_ORDER:
        if (g->page==WAYBILL && g->deskBook.review) g->deskBook.agree=i;
        else if (g->page==INN_BOOK && g->lodge.review) g->lodge.agree=i;
        else return 0;
        break;
    case TOUCH_FLAG: atlasFlag(g,i); break;
    case TOUCH_PLACE_FILTER: {
        if (g->page!=MAP || g->desk.mode!=PLACE_LIST || (unsigned)i>=PLACE_FILTERS) return 0;
        int delta = (i+PLACE_FILTERS-g->desk.stops.filter)%PLACE_FILTERS;
        if (!delta) return 0;
        pending.steps = delta>PLACE_FILTERS/2 ? delta-PLACE_FILTERS : delta;
        pending.horizontal = true;
        appleDisplay.list.valid = false;
        return scrollCommand(g);
    }
    case TOUCH_STOP: g->desk.stops.row = i; break;
    case TOUCH_PLAYBACK:
        if (g->page==MOVES) g->lesson.paused = !g->lesson.paused;
        return 0;
    case TOUCH_TRACE:
        if (g->page==MOVES) {
            g->lesson.time = (int)lroundf(i*(touchLessonEnd(g)/65536.f));
            g->lesson.paused = true;
            return 0;
        }
        if (g->page == MAP && !g->far.look && g->desk.mode == TRACE_PATH)
            g->desk.stop = (i/65536.f)*g->desk.lastStop;
        break;
    case TOUCH_FAR:
        if (g->page==FAR_MAP && (unsigned)i<FAR_STOPS) {
            g->far.at = i;
            g->notice = 0;
        }
        return 0;
    case TOUCH_GUIDE: g->guideRow = i; break;
    case TOUCH_STORY: g->stories.topic = i; break;
    case TOUCH_PATCH:
        if (g->page==ALBUM && (unsigned)i<PATCHES) {
            g->stories.reader=i;
            openAlbum(g);
        }
        return 0;
    case TOUCH_MEMORY:
        // The album has two sides. Turn the page through the game so
        // it plays the normal cue. Story conversations also allow Skip.
        if (g->page==ALBUM) return (unsigned)i<2 && i!=g->stories.question ? A : 0;
        g->stories.question=i;
        break;
    case TOUCH_STAMP: g->stories.stamp = i; break;
    case TOUCH_BEATS:
        if (g->page==COUNT_PAGE && !g->winds.peak.right && i>=1 && i<=COUNT_MOST &&
            g->winds.peak.beat>=countLasts(g->winds.peak.go)) g->winds.peak.say=i;
        return 0;
    case TOUCH_RING: g->school.ring = i; break;
    case TOUCH_LAMP:
        if (g->page != LAMP_TABLE || g->road.mode != HANG_LAMPS ||
            (unsigned)g->road.road >= ROADS || (unsigned)i >= (unsigned)nightRoads[g->road.road].posts) return 0;
        g->road.post = i;
        break;
    case TOUCH_BLINK:
        if (g->page != LAMP_TABLE || g->road.mode != CHOOSE_BLINK || (unsigned)i > 1) return 0;
        g->road.goodnight = !i;
        break;
    case TOUCH_BOUGH:
        if (g->page!=ROOT_RUN || g->leaf.state!=LOFT || (unsigned)i>=ROOT_HOUSES) return 0;
        if (g->leaf.door!=i) g->sound=UI;
        g->leaf.door=i;
        return 0;
    case TOUCH_FURNACE: {
        if (g->page!=FURNACE_PAGE) return 0;
        Furnace *w=&g->furnace;
        int count=w->mode==DIVIDE_TRY ? 4 : w->mode==STOVE_TRY ? 3 : 0;
        if ((unsigned)i>=(unsigned)count) return 0;
        w->row=i;
        w->answer=w->advice=false;
        return A;
    }
    case TOUCH_INSCRIPTION:
        if (g->page!=SUNMARKS || g->markGrowth || g->markLesson || (unsigned)i>=SKILL_COUNT) return 0;
        if (g->row!=i) {
            g->row=i;
            if (bears(&g->p,marks[i].id)) g->markSlot=g->p.moonMark==marks[i].id;
            else if (!g->p.sunMark || !g->p.moonMark) g->markSlot=g->p.sunMark!=0;
            g->sound=UI;
        }
        g->notice=0;
        return 0;
    case TOUCH_SOCKET:
        if (g->page!=SUNMARKS || g->markGrowth || g->markLesson || (unsigned)i>=2) return 0;
        return g->markSlot==i ? 0 : DOWN;
    case TOUCH_TURN_RELIC:
        if (g->page!=KEEPSAKES || g->row!=i || !kept(&g->p,i)) return 0;
        pending.relicFrom=g->spin;
        pending.relicTo=fabsf(g->spin)<PI*.5f ? copysignf(PI,g->spin) : 0;
        pending.relicTick=1;
        turnRelic(g);
        return 0;
    case TOUCH_RELIC:
        if (g->page!=KEEPSAKES || (unsigned)i>=KEEPS || !kept(&g->p,i)) return 0;
        if (g->row!=i) {
            g->row=i;
            g->hint=0;
            g->spin=0;
            g->sound=RUSTLE;
        }
        return 0;
    case TOUCH_CLAY:
        if (g->page!=POTTERY || (unsigned)i>=3 || g->clay.step ||
            (g->clay.mode!=THROW_POT && g->clay.mode!=SHARE_POTS)) return 0;
        if (g->clay.row!=i) g->sound=UI;
        g->clay.row=i;
        g->clay.message=0;
        return g->clay.mode==THROW_POT && (r.button==LEFT || r.button==RIGHT) ? r.button : 0;
    case TOUCH_ROAD: {
        if (g->page!=HAUL_PAGE) return 0;
        Haul *w=&g->haul;
        int count;
        switch (w->mode) {
        case TURN_ENTRY: count=(g->p.turn & MAIL_COACH) ? 2 : 0; break;
        case TURN_HELP: case TURN_OFFER: case LIGHT_OFFER: count=2; break;
        case TURN_DISKS: count=GLASSES; break;
        case CART_STOP: count=4; break;
        default: return 0;
        }
        if ((unsigned)i>=(unsigned)count) return 0;
        if (w->row!=i) {
            if (w->mode==TURN_DISKS) w->score=0;
            g->sound=UI;
        }
        w->row=i;
        return 0;
    }
    case TOUCH_SHUTTER:
    case TOUCH_DIAL_HAND:
    case TOUCH_DIAL_MARK: {
        // The dial and shutters preview turns. Only Set or Test seal
        // can alter the saved detents or complete the puzzle.
        if (g->page!=CLOCK_FACE) return 0;
        SkyWork *v=&g->vault;
        int *pos;
        if (r.target==TOUCH_SHUTTER) {
            if ((unsigned)i>=5 || (g->inspected!=TIDE_COLUMN && g->inspected!=TIDE_ROW)) return 0;
            pos=g->inspected==TIDE_ROW ? &v->bite : &v->hand;
        } else {
            if (g->inspected!=SKY_DIAL) return 0;
            if (r.target==TOUCH_DIAL_HAND) {
                if ((unsigned)i>=2) return 0;
                pos=&v->ring;
            } else {
                if ((unsigned)i>=8) return 0;
                pos=v->ring ? &v->bite : &v->hand;
            }
        }
        if (*pos!=i) g->sound=pos==&v->ring ? UI : GLASS_CALL;
        *pos=i;
        v->wrong=0;
        return 0;
    }
    case TOUCH_HOOK: {
        PanPanel *t=&g->pans;
        if (g->page!=PAN_STACK || t->wait || (unsigned)t->round>=PAN_BOARDS ||
            (unsigned)i>=PAN_HOOKS) return 0;
        // An empty hook can take a pan but has nothing to lift.
        if (!t->holding && topPan(panBoards+t->round,t->state,i)<0) return 0;
        t->hook=i;
        return A;
    }
    case TOUCH_CRYSTAL:
        if (g->page!=LAKE_LIGHTS || g->lake.wait || (unsigned)g->lake.round>=LAKE_BOARDS ||
            (unsigned)i>=(unsigned)lakeBoards[g->lake.round].crystals) return 0;
        g->lake.at=i;
        return A;
    case TOUCH_PAN:
        if (g->page!=MILL_PAGE || g->mill.mode!=MILL_PUZZLE || g->mill.hand!=BRIGHT_HAND ||
            (unsigned)i>=(unsigned)mirrorCount(&g->mill) || g->mill.done) return 0;
        g->mill.row=i;
        return A;
    case TOUCH_SCHOOL: {
        if (g->page!=MILL_PAGE) return 0;
        int mode=g->mill.mode;
        int count=mode==MILL_NOTES ? HANDS : mode==MILL_CHOICE ? 2 : mode==MILL_BENCH ? HANDS+1 : 0;
        if ((unsigned)i>=(unsigned)count) return 0;
        if (g->mill.row!=i) g->sound=RUSTLE;
        g->mill.row=i;
        g->mill.message=0;
        return 0;
    }
    case TOUCH_PEDAL: return pedalKey(g,i);
    case TOUCH_BEARING:
        if (g->page==SURVEY_GLASS && !g->survey.hold && (unsigned)i<BEARINGS &&
            !(g->p.towpath&bearings[i].bit) && g->survey.lamp!=i) {
            g->survey.lamp=i;
            g->sound=UI;
        }
        return 0;
    case TOUCH_VALVE: {
        const Switchboard *b=&g->board;
        if (g->page!=SWITCHBOARD || b->mode!=TURN_VALVES || (unsigned)b->station>=STATIONS)
            return 0;
        const Wiring *w=boughLines+b->station;
        if ((unsigned)i>=(unsigned)(w->columns*w->rows) || !w->path[i]) return 0;
        g->board.cell=i;
        return A;
    }
    case TOUCH_REED:
        if (g->page!=CABLE || g->inspected!=HUSH_CAVE || (unsigned)i>=REEDS) return 0;
        g->line.reed=i;
        return A;
    case TOUCH_PANE:
        if (g->page!=CABLE || g->inspected!=LAMP_HOUSE || (g->p.line&WIRE_LIGHT) ||
            (unsigned)i>=3) return 0;
        g->line.pane=i;
        return UP;
    case TOUCH_WINCH:
        if (g->page!=CABLE || g->inspected!=HIGH_WINCH || (g->p.line&WIRE_BRAKE) ||
            (unsigned)i>=2) return 0;
        g->line.block=i;
        return r.button;
    case TOUCH_PIPE:
        if (g->page!=SLUICE || (unsigned)i>=PIPE_COUNT ||
            !canalCode(g->sluice.bank,g->sluice.bank?g->p.eastPipe:g->p.westPipe,i)) return 0;
        if (i!=g->sluice.cursor) g->sluice.clue=false;
        g->sluice.cursor=i;
        return A;
    case TOUCH_HOLE:
        if (g->page!=SORT_PAGE || (unsigned)i>=OLD_LETTERS) return 0;
        if (g->post.hole!=i) g->sound=UI;
        g->post.hole=i;
        g->post.back=0;
        return 0;
    case TOUCH_GROWTH:
        if (g->page!=HILL_TALL || (unsigned)i>1) return 0;
        return (int)g->hill.little==i ? 0 : RIGHT;
    case TOUCH_NEST:
        if (g->page!=NEST_PAGE || (unsigned)i>=WARM_NESTS) return 0;
        if (g->warm.choice!=i) g->sound=UI;
        g->warm.choice=i;
        return 0;
    case TOUCH_FLYER:
        if (g->page!=WING_PAGE || (unsigned)i>=WIND_FLYERS) return 0;
        if (g->winds.pick!=i) g->sound=UI;
        g->winds.pick=i;
        return 0;
    case TOUCH_TAG:
        if (g->page!=LABEL_PAGE || g->winds.hung || !labelInHand(&g->p,i)) return 0;
        if (g->winds.card!=i) g->sound=UI;
        g->winds.card=i;
        g->winds.fell=0;
        return 0;
    case TOUCH_TRIAL:
        if (g->page!=YARD_PAGE || g->yard.mode!=YARD_BOARD || (unsigned)i>=YARD_ROUNDS ||
            i>yardRound(g->p.trials)) return 0;
        if (g->yard.round!=i) g->sound=UI;
        g->yard.round=i;
        return 0;
    case TOUCH_GRIP:
        if (g->page!=YARD_PAGE || g->yard.mode!=YARD_BENCH || (unsigned)i>=FITTINGS) return 0;
        if (g->yard.fit!=i) g->sound=UI;
        g->yard.fit=i;
        g->yard.message=SAY_NONE;
        return 0;
    case TOUCH_PLANK:
        return g->page==YARD_PAGE && touchPlankKey(&g->yard,i)==r.button ? r.button : 0;
    case TOUCH_BELLOWS:
        if (g->page!=FORGE_HEAT || g->heat.wait || (unsigned)i>=HEAT_LEVERS) return 0;
        g->heat.lever=i;
        return A;
    case TOUCH_WEIGHT:
        if (g->page!=CART_SCALES || g->carts.wait ||
            (unsigned)i>=(unsigned)cartBoards[g->carts.round].stones) return 0;
        if (g->carts.stone!=i) g->sound=UI;
        g->carts.stone=i;
        return 0;
    case TOUCH_CART:
        if (g->page!=CART_SCALES || g->carts.wait || (unsigned)i>RIGHT_CART) return 0;
        return touchCartKey(cartPlace(g->carts.state,g->carts.stone),i);
    case TOUCH_DIAL:
        if (g->page != SAND_PAGE || g->sand.mode != SAND_DIAL || (unsigned)i > 1 ||
            (g->p.sundrift & (WEST_SHADE << g->sand.station))) return 0;
        g->sand.pick = i;
        g->sand.note = SAND_CLEAR;
        break;
    case TOUCH_GLASS:
        if (g->page != SAND_PAGE || g->sand.mode != SAND_POUR || (unsigned)i > 1) return 0;
        g->sand.pick = i;
        g->sand.note = SAND_CLEAR;
        break;
    case TOUCH_COTTAGE:
        if (g->page != COTTAGE_BOOK || g->drawing.sure ||
            (unsigned)i >= (unsigned)cottageRows(&g->p)) return 0;
        g->drawing.row = i;
        g->notice = 0;
        break;
    case TOUCH_GARDEN:
        if (g->page != SAND_PAGE || g->sand.mode != SAND_CHOOSE || (unsigned)i > 1) return 0;
        g->sand.pick = i;
        break;
    case TOUCH_LATCH:
        if (g->page != SAND_PAGE || g->sand.mode != SAND_POUR || (unsigned)i > 2) return 0;
        g->sand.station = i;
        g->sand.clue = true;
        g->sand.note = SAND_CLEAR;
        break;
    case TOUCH_EYE:
        if (g->page != SLEEVE_PAGE || g->hem.mode != HEM_TURN ||
            (unsigned)i >= (unsigned)g->hem.frame.count) return 0;
        g->hem.frame.cursor = i;
        break;
    }
    return r.button;
}

void dfNavTurn(const Game *g, double radians) {
    pending.relicTick=0;
    if (g->page==KEEPSAKES && g->row==GOLD_BAND && !g->hint) {
        // Even a fast stroke across the back must show it for one tick.
        // Keep the direction of the drag when several events arrive at once.
        double angle=g->spin+pending.turn+radians;
        pending.turn=(float)fmax(-PI,fmin(PI,angle))-g->spin;
    } else pending.turn=remainderf(pending.turn+(float)remainder(radians,2*PI),2*PI);
}
void dfNavApply(Game *g, Cmd *cmd) {
    if (cmd->hit) {
        dfNavCancel();
        return;
    }
    // A finger holds Hum directly. VoiceOver and Switch Control
    // activate the same element once, with no stream of held bits.
    // A second activation cancels it. Never continue to another line.
    if (pending.oneBreath && (g->page!=LOW_SONG || cmd->held)) pending.oneBreath=false;
    if (g->page==LOW_SONG && !g->song.done) {
        if (pending.tapped && pending.region.target==TOUCH_PRESS && pending.region.button==A) {
            pending.oneBreath=!pending.oneBreath && g->song.hum<humNeeded(&g->song);
            pending.tapped=false;
            g->visit.idle=0;
        }
        if (pending.oneBreath && !pending.tapped) {
            cmd->held|=A;
            return;
        }
    }
    int subject=pending.subject;
    pending.subject=0;
    if (subject && !pending.openMap && !pending.tapped && g->page==PLAY &&
        pending.context==dfNavContext(g)) {
        if (dfHornPedal(subject-1)) {
            cmd->hit=pedalKey(g,subject-1);
            cmd->held|=cmd->hit&A;
        } else if (subject>0 && subject==dfOfferedSite(g)+1) {
            cmd->hit|=DF_SITE_TAP|A;
            cmd->held|=A;
        } else if (subject<0 && subject>=-ENCOUNTERS)
            cmd->hit|=(unsigned)(-subject)*DF_FOE_UNIT;
        g->visit.idle=0;
        return;
    }
    if (pending.relicTick) {
        if (g->page!=KEEPSAKES || g->pen.open || cmd->held || cmd->turn)
            pending.relicTick=0;
        else turnRelic(g);
    }
    if (pending.turn) {
        if (g->page==KEEPSAKES && !g->pen.open) {
            // keepsakeInput handles the reveal and bell as usual.
            g->spin=remainderf(g->spin+pending.turn,2*PI);
            g->visit.idle=0;
        } else if ((fittingRoom(g) || g->page==MOVES || dfFriendPortrait(g)) && !g->pen.open) {
            g->spin = remainderf(g->spin+pending.turn,2*PI);
            appleDisplay.mirror.dragTick = g->poseTime+1;
            g->visit.idle=0;
        }
        pending.turn = 0;
    }
    if (pending.pointing) {
        if (g->page==STAR_SCOPE && g->p.area!=HOME && !pending.tapped) {
            int x=(int)roundf(clamp(pending.point.x,-PLATE_TRAVEL,PLATE_TRAVEL));
            int y=(int)roundf(clamp(pending.point.z,-PLATE_TRAVEL,PLATE_TRAVEL));
            const Scope *s=&g->scope;
            unsigned move=(x<s->x ? LEFT : x>s->x ? RIGHT : 0) |
                          (y<s->y ? UP : y>s->y ? DOWN : 0);
            if (move) {
                cmd->hit|=move;
                cmd->held|=move;
                return;
            }
        }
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
    // The bottom "What next?" offer is queued after input sampling.
    // A live Guard must not change this tap into Growing. Leave an
    // explicit Grow prompt (L|WONDER) and the Guard contact intact.
    if (g->page==PLAY && action==WONDER) cmd->held &= ~L;
    cmd->hit |= action;
    cmd->held |= action&DF_SITE_TAP ? A : action;
}
void dfNavAfterStep(Game *g) {
    if (pending.oneBreath && (g->page!=LOW_SONG || g->song.done ||
        g->song.clock==LONG_OUT || g->song.hum>=humNeeded(&g->song)))
        pending.oneBreath=false;
    // Enter through the book so the game's existing camera, weapon and
    // journal return-point handling is shared with physical input.
    if (pending.enterMap && g->page == BOOK && g->bookTab == QUESTS)
        journalInput(g, (Cmd){.hit=A, .held=A});
    pending.enterMap = false;
}
