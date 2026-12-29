#include "roadtime.h"

bool lettersOpen(const Save *p) {
    return p->turn & PUBLIC_WAY;
}
bool validLetters(const Save *p) {
    unsigned k = p->postscript;
    if (p->tracked == Q_POSTSCRIPT && (!lettersOpen(p) || (!k && !hasLead(p, Q_POSTSCRIPT))))
        return false;
    if (!k)
        return true;
    if (!lettersOpen(p) || (k & ~LETTER_BITS) || !(k & GOOSE_BAG))
        return false;
    unsigned delivered = k & BOTH_DELIVERED;
    if (delivered && delivered != BOTH_DELIVERED &&
        delivered != (k & EAST_FIRST ? CUSHION_DELIVERED : KNOCKER_DELIVERED))
        return false;
    if ((k & SHARED_MORNING) && delivered != BOTH_DELIVERED)
        return false;
    return !(k & HOT_PLATE) || (k & SHARED_MORNING);
}

const Chapter *letterChapter(const Save *p) {
    static const Chapter nest = {1, {0, GOOSE_TABLE, "Find the goose's nest"},
        "Two parcels keep coming back. A goose has decided to hatch them.",
        "Walk into Hares' Turn. Press A at the blue cloth west of the survey table."};
    static const Chapter delivery[] = {
        {1, {0, KETTLE_BOX, "Try Marn's letter box"},
         "One parcel for each inn. Either can go first. There's a clue on each label.",
         "Press A at the red box on the west side of the Copper Kettle door in Brindlewick."},
        {1, {0, ROADHOUSE_BOX, "Try Hettie's letter box"},
         "One parcel for each inn. Either can go first. There's a clue on each label.",
         "In Bellwater, press A at the blue box under the inn's far east window."},
        {1, {0, KETTLE_BOX, "Take Hettie's note to Marn"},
         "Hettie wants to meet her oldest friend. Take her letter with the last parcel.",
         "Press A at the red box west of the Copper Kettle door. Marn is in Brindlewick."},
        {1, {0, ROADHOUSE_BOX, "Take Marn's note to Hettie"},
         "Marn wants to meet her oldest friend. Take her letter with the last parcel.",
         "At the Bellwater inn, press A at the blue box under the far east window."}
    };
    static const Chapter seat = {1, {0, GOOSE_TABLE, "Stay for breakfast"},
        "Marn has found someone to mind the Kettle. Hettie has found two spoons.",
        "Press A at the blue cloth in Hares' Turn. You can wait there for morning."};
    static const Chapter done = {0, {0, -1, "A place kept for you"},
        "Two innkeepers had breakfast together. Neither of them had to wash up.",
        "Find a free breakfast at either letter box. One helping between both inns each day."};
    unsigned k = p->postscript;
    if (!(k & GOOSE_BAG))
        return &nest;
    if (k & SHARED_MORNING)
        return &done;
    if ((k & BOTH_DELIVERED) == BOTH_DELIVERED)
        return &seat;
    if (k & BOTH_DELIVERED)
        return delivery + (k & EAST_FIRST ? 2 : 3);
    return delivery + !!(k & EAST_FIRST);
}

const Task *letterTask(const Save *p, int quest) {
    if (quest != Q_POSTSCRIPT || !lettersOpen(p) || (p->postscript & SHARED_MORNING))
        return NULL;
    const Task *next = &letterChapter(p)->task;
    int to = sites[next->site].area;
    if (to == p->area)
        return next;
    // Walk the road that brought the post back. The short coach ride,
    // ordinary roads and the night cart will all deliver it too.
    if ((p->area == FIELD && to == BELLWATER) || (p->area == BELLWATER && to == FIELD))
        return roadTo(p->area, HARES_TURN);
    return roadTo(p->area, to);
}
const char *letterHint(const Save *p, int quest) {
    if (quest != Q_POSTSCRIPT || !lettersOpen(p))
        return NULL;
    const Task *t = letterTask(p, quest);
    if (t) {
        switch (t->site) {
        case TURN_HOME: return "Press A at the west gate for Brindlewick and the Copper Kettle.";
        case TURN_FALLS: return "Press A at the east gate for Bellwater and the inn.";
        case TURN_WAYSIDE: return "Go south of Brindlewick. Press A at the hare post east of the three bowls.";
        case TURN_RIVERSIDE: return "Go west across the bridge in Bellwater. Press A at the hare post.";
        }
    }
    return letterChapter(p)->hint;
}
const char *letterAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (p->tracked != Q_POSTSCRIPT || !lettersOpen(p))
        return NULL;
    if ((site != INNKEEPER && site != HETTIE) ||
        (site == INNKEEPER && needsDawn(p)) ||
        (site == HETTIE && (!(p->inn & INN_OPENED) || dinahVisiting(p))))
        return NULL;
    unsigned k = p->postscript;
    if (!(k & GOOSE_BAG))
        return "The last I saw of the post, a goose was sitting on it. Blue cloth at Hares' Turn, west of the survey table.";
    if (k & SHARED_MORNING)
        return site == INNKEEPER ?
            "I can pick out Hettie's knock now. She taps with the handle of a spoon. Did you look in my red box?" :
            "She said my knees should have a name each. How do you like Bother and Blast? There's a menu in my blue box.";
    if ((k & BOTH_DELIVERED) == BOTH_DELIVERED)
        return "Breakfast at Hares' Turn. Six until ten. You can wait for morning by the blue cloth. There's room for you too.";
    if (site == INNKEEPER)
        return k & KNOCKER_DELIVERED ?
            "My invitation's tucked in with the cushion. Take it to Hettie's blue box under the end window in Bellwater." :
            "My red box is just west of the Kettle door. Leave the post there. You wouldn't like to see my hands just now.";
    return k & CUSHION_DELIVERED ?
        "Don't forget my invitation. There's a red box by the Kettle door in Brindlewick. Marn can hear a letter drop in it." :
        "The blue box, under the far east window. Put the post in there. The last letter I took inside got buttered.";
}

static void cloth(Game *g, int site, int mode) {
    g->page = HAUL_PAGE;
    g->haul = (Haul){.mode = mode, .turn = {site}};
    g->sound = UI;
    g->notice = 0;
}

bool betweenBreakfasts(const Save *p) {
    return !onShift(localMinute(p), (ShiftHours){6 * 60, 10 * 60});
}
const char *letterVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site < GOOSE_TABLE || site > ROADHOUSE_BOX || sites[site].area != p->area || !lettersOpen(p))
        return NULL;
    if (g->timed || runningCourse(p->riding))
        return "Finish your ride first. I'll mind the parcels.";
    unsigned k = p->postscript;
    if (site == GOOSE_TABLE) {
        if (k & SHARED_MORNING) {
            cloth(g, site, GOOSE_GUESTS);
            g->haul.turn[2] = 1; // Read both menus again.
        } else if ((k & BOTH_DELIVERED) == BOTH_DELIVERED)
            cloth(g, site, GOOSE_MEET);
        else {
            cloth(g, site, GOOSE_PICKUP);
            g->haul.row = !!(k & EAST_FIRST);
        }
    } else if (k & SHARED_MORNING)
        cloth(g, site, GOOSE_KITCHEN);
    else if (!(k & GOOSE_BAG))
        return "A webbed print on the lid. The post is nesting at Hares' Turn! Try the blue cloth west of the survey table.   - Rufus";
    else {
        bool east = site == ROADHOUSE_BOX;
        if (k & (east ? CUSHION_DELIVERED : KNOCKER_DELIVERED))
            cloth(g, site, GOOSE_REPLY);
        else {
            cloth(g, site, GOOSE_SORT);
            if (k & BOTH_DELIVERED)
                g->haul.row = east;
        }
    }
    return NULL;
}

// A shared meal is eaten on the spot. Keep it for later if it
// wouldn't help. Neither reselling it nor collecting twice is possible.
static void hotPlate(Game *g) {
    Save *p = &g->p;
    if (p->postscript & HOT_PLATE)
        return;
    bool drink = g->haul.row;
    int h = clamp(p->hp + (drink ? 15 : 45), 0, 100);
    float *gauge = drink ? &g->mana : &g->energy;
    if (h == p->hp && *gauge > 99) {
        g->haul.score = 1;
        return;
    }
    p->hp = h;
    *gauge = 100;
    p->postscript |= HOT_PLATE;
    g->save = 1;
    g->sound = CHIME;
    g->haul.score = 2;
}

void letterInput(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    int site = w->turn[0];
    unsigned k = p->postscript;
    if (!h)
        return;
    // Revisiting the cloth. Turn the menus over without losing
    // the line we were reading or putting an invitation back in play.
    if (w->mode == GOOSE_GUESTS && w->turn[2]) {
        if (w->turn[1]) {
            if (h & B)
                w->turn[1] = 0;
            else if (h == A)
                w->turn[1] = w->turn[1] == 1 ? 2 : 0;
            else if (h & (START | SELECT))
                g->page = PLAY;
            else
                return;
            g->sound = UI;
            return;
        }
        if (h == X) {
            w->turn[1] = 1;
            g->sound = UI;
            return;
        }
    }
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h == X && w->mode == GOOSE_SORT) {
        w->turn[1] = (w->turn[1] + 1) % 3;
        w->score = 0;
        g->sound = UI;
        return;
    }
    if (h == LEFT || h == RIGHT || h == UP || h == DOWN) {
        if ((w->mode == GOOSE_PICKUP && !(k & BOTH_DELIVERED)) ||
            (w->mode == GOOSE_SORT && !(k & BOTH_DELIVERED)) ||
            (w->mode == GOOSE_KITCHEN && !(k & HOT_PLATE))) {
            w->row = !!(h & (RIGHT | DOWN));
            w->score = 0;
            g->sound = UI;
        }
        return;
    }
    if (h != A)
        return;
    g->sound = UI;
    switch (w->mode) {
    case GOOSE_PICKUP:
        if (!(k & BOTH_DELIVERED)) {
            p->postscript = GOOSE_BAG | (w->row ? EAST_FIRST : 0);
            int tracked = p->tracked;
            leadQuest(g, Q_POSTSCRIPT);
            if (p->postscript != k || tracked != p->tracked)
                g->save = 1;
        }
        g->page = PLAY;
        note(g, letterChapter(p)->task.goal);
        break;
    case GOOSE_SORT: {
        bool east = site == ROADHOUSE_BOX;
        unsigned stamp = east ? CUSHION_DELIVERED : KNOCKER_DELIVERED;
        if (w->row != east) {
            w->score = 1;
            return;
        }
        if ((k & GOOSE_BAG) && !(k & stamp)) {
            if (!(k & BOTH_DELIVERED))
                p->postscript = GOOSE_BAG | (east ? EAST_FIRST : 0);
            p->postscript |= stamp;
            cloth(g, site, GOOSE_REPLY);
            g->sound = CHIME;
            g->save = 1;
        }
        break;
    }
    case GOOSE_REPLY:
        g->page = PLAY;
        note(g, letterChapter(p)->task.goal);
        break;
    case GOOSE_MEET:
        if ((k & BOTH_DELIVERED) != BOTH_DELIVERED || (k & SHARED_MORNING))
            return;
        if (betweenBreakfasts(p)) {
            passTime(p, ticksToMinute(p, 6 * 60));
            walkTheLine(g, true);
            g->save = 1;
        }
        cloth(g, site, GOOSE_GUESTS);
        break;
    case GOOSE_GUESTS:
        if (++w->row < MENU_PAGES) {
            if (w->row == MENU_PAGES - 1 && !(k & SHARED_MORNING) &&
                (k & BOTH_DELIVERED) == BOTH_DELIVERED) {
                int before = p->xp;
                p->postscript |= SHARED_MORNING;
                gainExperience(p, 90);
                w->xp = p->xp - before;
                g->sound = CHIME;
                g->save = 1;
            }
            return;
        }
        g->page = PLAY;
        break;
    case GOOSE_KITCHEN:
        if (k & HOT_PLATE)
            g->page = PLAY;
        else
            hotPlate(g);
        break;
    }
}
