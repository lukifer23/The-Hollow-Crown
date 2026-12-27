#include "game.h"

int nearbySign(const Game *g) {
    const Save *p = &g->p;
    if (p->area != FIELD || g->gait.gliding || g->gait.over || g->y > .3f || g->parade.active ||
        runningCourse(p->riding))
        return -1;
    return closestSign(p->x, p->z, 3.78f);
}

bool onSign(const Save *p, int id) {
    if (id == SIGN_BELL)
        return true;
    return (unsigned)id < NMARKS && (p->roads[id / 32] & (1u << (id % 32)));
}

void copySign(Game *g, int sign) {
    const Sign *post = signs + sign;
    for (int k = 0; k < post->count; k++) {
        int id = post->hands[k].destination;
        if (!onSign(&g->p, id)) {
            g->p.roads[id / 32] |= 1u << (id % 32);
            g->save = 1;
        }
    }
}

Point signPoint(const Save *p, int id) {
    return id == SIGN_BELL ? flagPoint(p, HOME_BELL) : (Point){waymarks[id].x, waymarks[id].z};
}

const Finger *itinerary(int key, int id) {
    for (int i = 0; i < nsigns; i++) {
        const Sign *post = signs + i;
        if (post->key != key)
            continue;
        for (int k = 0; k < post->count; k++)
            if (post->hands[k].destination == id)
                return post->hands + k;
        break;
    }
    return NULL;
}

static void followRoad(Game *g, int id, bool map) {
    int key = g->page == SIGNPOST && map ? signs[g->inspected].key : 0;
    pinDirection(g, id == SIGN_BELL ? PERSONAL - HOME_BELL : -1 - id);
    g->viaSign = key;
    g->guide = (GuidePath){0};
    g->desk.mode = ATLAS_CLOSED;
    g->page = PLAY;
    g->sound = CHIME;
    if (map) {
        g->mapChapter = 0;
        g->bookTab = QUESTS;
        g->chartPan = g->row = g->hint = 0;
        g->peopleChart = false;
        g->regionChart = true;
        if (showJourney(g))
            g->page = MAP;
    }
    if (g->page == PLAY)
        note(g, mapGoal(g));
}

void signInput(Game *g, unsigned h) {
    const Sign *post = signs + g->inspected;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        return;
    }
    if ((h & Y) && offerPassage(g))
        return;
    if (h & (UP | LEFT | DOWN | RIGHT)) {
        g->row = (g->row + post->count + ((h & (DOWN | RIGHT)) ? 1 : -1)) % post->count;
        return;
    }
    if (h & (A | X))
        followRoad(g, post->hands[g->row].destination, h & A);
}

static float direct(const Save *p, int id) {
    Point at = signPoint(p, id);
    float x = at.x - p->x, z = at.z - p->z;
    return x * x + z * z;
}

// Just the names in this traveler's notebook and the way home. Sort on entry
// and filter changes only. Don't compute walking paths for a screen of names.
static void arrangeList(Game *g, int filter, int select) {
    const Save *p = &g->p;
    PlaceList *list = &g->desk.stops;
    list->filter = filter;
    list->count = list->row = 0;
    for (int id = SIGN_BELL; id < NMARKS; ++id) {
        bool road = onSign(p, id), visited = visitedPlace(p, id), read = seenPlace(p, id);
        if (filter == ROADS_ONLY     ? !road
            : filter == MISSED_NOTES ? (!visited || read)
            : filter == IN_BOOK      ? !read
                                     : !(visited || road))
            continue;
        int i = list->count++;
        float r = direct(p, id);
        while (i && direct(p, list->id[i - 1]) > r) {
            list->id[i] = list->id[i - 1];
            i--;
        }
        list->id[i] = id;
    }
    for (int k = 0; k < list->count; ++k)
        if (list->id[k] == select)
            list->row = k;
}

void listStops(Game *g) {
    int select = g->regionChart ? markedPlace(&g->p, g->row) : -1;
    if (select < 0)
        select = flagIndex(g) == HOME_BELL ? SIGN_BELL : placeIndex(g) >= 0 ? placeIndex(g) : -2;
    g->desk.mode = PLACE_LIST;
    arrangeList(g, ANY_STOP, select);
}

void stopInput(Game *g, unsigned h) {
    PlaceList *list = &g->desk.stops;
    if (h & B) {
        g->desk.mode = ATLAS_CLOSED;
        return;
    }
    int n = list->count;
    if (h & (L | R)) {
        int id = n ? list->id[list->row] : -2;
        arrangeList(g, (list->filter + (h & R ? 1 : PLACE_FILTERS - 1)) % PLACE_FILTERS, id);
    } else if (n) {
        if (h & (UP | DOWN))
            list->row = (list->row + (h & DOWN ? 1 : n - 1)) % n;
        else if (h & (LEFT | RIGHT)) {
            int pages = (n + PLACE_ROWS - 1) / PLACE_ROWS;
            int page = (list->row / PLACE_ROWS + (h & RIGHT ? 1 : pages - 1)) % pages;
            list->row = page * PLACE_ROWS + list->row % PLACE_ROWS;
            if (list->row >= n)
                list->row = n - 1;
        } else if (h & (A | X))
            followRoad(g, list->id[list->row], h & A);
    }
}
