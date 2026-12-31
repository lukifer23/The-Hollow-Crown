#include "dungeon.h"
#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// Five cuts across each row. Coalesce solid strokes into rectangles when
// building a near mesh. The far silhouette uses just the painted arrow.
static const uint8_t cut[26][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {15, 16, 16, 16, 16, 16, 15},
    {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
    {15, 16, 16, 23, 17, 17, 14}, {17, 17, 17, 31, 17, 17, 17}, {31, 4, 4, 4, 4, 4, 31},
    {7, 2, 2, 2, 2, 18, 12},      {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
    {17, 27, 21, 21, 17, 17, 17}, {17, 25, 25, 21, 19, 19, 17}, {14, 17, 17, 17, 17, 17, 14},
    {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
    {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},       {17, 17, 17, 17, 17, 17, 14},
    {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 27, 17}, {17, 17, 10, 4, 10, 17, 17},
    {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31}};
static V pointOnBoard(V at, Point axis, float along, float side, float rise) {
    return (V){at.x + axis.x * along + axis.z * side, at.y + rise,
               at.z + axis.z * along - axis.x * side};
}
static Color signPaint(int id) {
    switch (id) {
    case SIGN_BELL:
        return 0x9e393e;
    case WATCH_SEAL:
    case LAUREL_POST:
        return 0x4e397a;
    case GOLDEN_MILL:
    case SUN_RING:
        return 0x98431e;
    case SHAREHOUSE:
    case LAMP_HOUSE:
        return 0x256143;
    default:
        return 0x155265;
    }
}
static void lettering(V at, Point axis, const char *s, int face) {
    int n = (int)strlen(s);
    float step = fminf(.06f, 1.54f / (6 * n - 1)), rake = face * .063f;
    for (int k = 0; k < n; k++) {
        uint8_t rows[7];
        memcpy(rows, cut[s[k] - 'A'], sizeof rows);
        float base = .87f + face * (6 * k - (6 * n - 1) * .5f) * step;
        for (int y = 0; y < 7; y++) {
            for (int x = 0; x < 5;) {
                if (!(rows[y] & (16 >> x))) {
                    x++;
                    continue;
                }
                int a = x, m = 0, last = y;
                while (x < 5 && (rows[y] & (16 >> x))) {
                    m |= 16 >> x;
                    x++;
                }
                while (last < 7 && (rows[last] & m) == m) {
                    rows[last] &= ~m;
                    last++;
                }
                // Long names are often seen nearly end-on. Give the narrow
                // uprights a little more paint but keep the counters open.
                float ink = n > 5 && x == a + 1 ? .12f : 0;
                float l = base + face * step * (a - ink), r = base + face * step * (x + ink);
                float top = .189f - y * .054f, bottom = .189f - last * .054f;
                quad(pointOnBoard(at, axis, l, rake, top), pointOnBoard(at, axis, r, rake, top),
                     pointOnBoard(at, axis, r, rake, bottom),
                     pointOnBoard(at, axis, l, rake, bottom), 0xffeca9);
            }
        }
    }
}
// The same die cuts the makers' names on the road signs and the warning
// on the old market rule. Lay the lettering flat across the brass.
void markCargo(void) {
    int start = nv;
    lettering((V){-.87f, 0, 0}, (Point){1, 0}, "CARGO", 1);
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        v->x = 6.8f + v->x * .9f;
        v->z = 12.46f + v->y * .78f;
        v->y = 1.125f;
        v->r = 79;
        v->g = 45;
        v->b = 39;
    }
    for (int j = -1; j <= 1; j += 2)
        for (int i = 0; i < 3; i++)
            dais(6.8f + j * (.87f + .071f * (i % 2)), 1.125f, 12.343f + .118f * i, .038f, .038f, 5,
                 0x502d23);
}
static void board(V at, const Finger *f, bool small) {
    Color paint = signPaint(f->destination);
    Point axis = f->axis;
    static const Point cutout[5] = {
        {-.17f, .246f}, {1.72f, .246f}, {2.04f, 0}, {1.72f, -.246f}, {-.17f, -.246f}};
    V face[2][5];
    for (int k = 0; k < 2; k++) {
        int side = k ? -1 : 1;
        V *p = face[k];
        for (int i = 0; i < 5; i++)
            p[i] = pointOnBoard(at, axis, cutout[i].x, .056f * side, cutout[i].z);
        quad(p[0], p[1], p[3], p[4], paint);
        tri(p[1], p[2], p[3], 0xffbf4f);
        if (!small) {
            lettering(at, axis, destinations[f->destination + 1].carving, side);
            tri(pointOnBoard(at, axis, 1.75f, .062f * side, .132f),
                pointOnBoard(at, axis, 1.9f, .062f * side, 0),
                pointOnBoard(at, axis, 1.75f, .062f * side, -.132f), paint);
        }
    }
    for (int i = 0; i < 5; i++) {
        int j = (i + 1) % 5;
        quad(face[0][i], face[1][i], face[1][j], face[0][j], i == 0 ? 0xe5ac60 : 0x783f32);
    }
}

void fingerposts(int i, int j, bool small) {
    for (int k = 0; k < nsigns; k++) {
        const Sign *s = signs + k;
        if (blockX(s->x) != i || blockZ(s->z) != j)
            continue;
        float x = s->x, z = s->z, y = ground(x, z);
        taper(x, y - .37f, z, .17f, .109f, 3.64f, 5, 0x693737);
        taper(x, y + 3.27f, z, .23f, 0, .37f, 5, 0xffb946);
        if (!small) {
            taper(x, y - .3f, z, .32f, .26f, .67f, 6, 0x725a56);
            taper(x, y + .36f, z, .208f, .196f, .119f, 6, 0xffaf38);
            taper(x, y + 3.18f, z, .172f, .172f, .12f, 6, 0xfee27a);
        }
        for (int a = 0; a < s->count; a++)
            board((V){x, y + 2.89f - a * .565f, z}, &s->hands[a], small);
    }
}

void signBoard(const Game *g) {
    const Sign *s = signs + g->inspected;
    const Save *p = &g->p;
    int selected = s->hands[g->row].destination;
    const Destination *chosen = destinations + selected + 1;
    rect(0, 0, 640, 480, INK, 112);
    panel(34, 24, 572, 432);
    icon(58, 39, 35, I_COMPASS, GOLD);
    label(106, 37, 1, GOLD, "%s", s->name);
    label(426, 44, 0, MUTED, "Road signs");
    rect(54, 85, 532, 1, GOLD, 160);
    for (int k = 0; k < s->count; k++) {
        int id = s->hands[k].destination;
        Point d = s->hands[k].axis;
        const Destination *stop = destinations + id + 1;
        int y = TOUCH_UI ? 86 + k * 60 : 98 + k * 52;
        if (TOUCH_UI) {
            touchRegion(37, y, 566, 60, k, 0, 0);
            touchName(stop->name);
            y+=7;
        }
        bool hot = k == g->row;
        rect(53, y, 534, 45, hot ? SELECTED : 0x202e45, 255);
        if (hot)
            rect(53, y, 5, 45, GOLD, 255);
        rect(66, y + 5, 107, 35, signPaint(id), 255);
        label(-119, y + 10, 0, CREAM, "%s", stop->carving);
        label(188, y + 10, 0, hot ? GOLD : CREAM, "%s", stop->name);
        label(389, y + 10, 0, MUTED, "%s", bearing((Point){0}, d));
        Point here = signPoint(p, id);
        label(462, y + 10, 0, hot ? GOLD : CREAM, "%.0f m", dist(p->x - here.x, p->z - here.z));
    }
    label(60, TOUCH_UI ? 267 : 260, 0, MUTED, "Road direction    /    Direct distance to center");
    rect(54, 295, 531, 1, TEAL, 165);
    paragraph(chosen->clue, 62, 304, 511, CREAM);
    label(62, 361, 0, TEAL, "%s",
          selected == SIGN_BELL       ? "Return to the bell"
          : seenPlace(p, selected)    ? "Recorded in your book"
          : visitedPlace(p, selected) ? (TOUCH_UI ? "Visited   /   Tap Road + map for details" : "Visited   /   Look closer with A")
                                      : "Added to Places    /    No visit yet");
    label(-320, 406, 0, GOLD, "%s",
          returnRun(p, g->inspected) >= 0
              ? "A  Road + map     X  Walk    Y  Amber cart    B  Back"
              : "Up / Down     A   Road + map     X   Footpath     B   Back");
}

void placeList(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfPlacesPanel(g);
        return;
    }
#endif
    const Save *p = &g->p;
    const PlaceList *list = &g->desk.stops;
    int n = list->count, page = list->row / PLACE_ROWS;
    static const char *const tabs[] = {"Nearest", "Road signs", "Look closer", "Read"};
    panel(15, 11, 610, 456);
    label(35, 19, 1, GOLD, "Places");
    if (TOUCH_UI) {
        touchButton(175, 18, 48, 39, "<", L);
        label(-302, 27, 0, TEAL, "%s", tabs[list->filter]);
        touchButton(381, 18, 48, 39, ">", R);
    } else
        label(-302, 27, 0, TEAL, "L   %s   R", tabs[list->filter]);
    if (n)
        label(454, 27, 0, MUTED, "Page  %d / %d", page + 1, (n + PLACE_ROWS - 1) / PLACE_ROWS);
    rect(35, 61, 570, 1, GOLD, 155);
    if (!n) {
        paragraph(
            list->filter == IN_BOOK
                ? "No notes yet. Press A near a landmark to keep its story."
                : "Nothing missed. Places you reach without stopping to look will appear here.",
            67, 170, 490, CREAM);
        label(-320, 409, 0, TEAL, "L / R    Change list         B    Back");
        return;
    }
    label(65, 70, 0, MUTED, "Landmark");
    label(329, 70, 0, MUTED, "Status");
    label(463, 70, 0, MUTED, "Direct");
    Point here = {p->x, p->z};
    int first = touchList(list->row, n, PLACE_ROWS, page * PLACE_ROWS);
    for (int k = 0; k < PLACE_ROWS; k++) {
        int row = first + k;
        if (row >= n)
            break;
        int id = list->id[row], y = 103 + 37 * k;
        touchCell(33, y, 574, 37, TOUCH_STOP, row, 0);
        bool hot = row == list->row, read = seenPlace(p, id), visit = visitedPlace(p, id);
        const char *name = id == SIGN_BELL ? "Brindlewick bell"
                           : onSign(p, id) ? destinations[id + 1].name
                                           : waymarks[id].name;
        touchName(name);
        rect(33, y, 574, 34, hot ? SELECTED : 0x1e2a41, 255);
        if (hot)
            rect(33, y, 4, 34, GOLD, 255);
        if (visit)
            discoveryDot(50, y + 17, read);
        else
            icon(40, y + 7, 20, I_COMPASS, TEAL);
        label(65, y + 5, 0, hot ? GOLD : CREAM, "%s", name);
        label(328, y + 5, 0,
              read    ? GOLD
              : visit ? CREAM
                      : TEAL,
              "%s",
              id == SIGN_BELL ? "Home"
              : read          ? "Read"
              : visit         ? "Visited"
                              : "Sign");
        Point at = signPoint(p, id);
        float range = dist(at.x - here.x, at.z - here.z);
        label(463, y + 5, 0, CREAM, "%.0f m", range);
        label(551, y + 5, 0, MUTED, "%s", range < 3 ? "Here" : bearing(here, at));
        if (hot) {
            const char *clue = id == SIGN_BELL ? "Return to Brindlewick and the notice board."
                               : read          ? waymarks[id].name
                               : visit         ? "Go back and press A to make a note."
                                               : destinations[id + 1].clue;
            label(36, 337, 0, TEAL, "%s", valleyName(at.x, at.z));
            if (read)
                label(246, 337, 0, GOLD, "%s", clue);
            else
                label(36, 365, 0, CREAM, "%s", clue);
        }
    }
    label(-320, 390, 0, MUTED, "%s",
          n > PLACE_ROWS ? "Up / Down    Choose     Left / Right    Page"
                         : "Up / Down    Choose     L / R    Change list");
    label(-320, 421, 0, GOLD, "A    Follow + map        X    Follow        B    Back");
}
