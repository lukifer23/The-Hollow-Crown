#include <stdlib.h>
#include "interface.h"

// Reuse one baked chart at four scales. Metres increase north in the game
// and pixels increase down the display. Project every layer through the
// same transform, including the trail and the crosshair near the edge.
typedef struct {
    float left, top, size, scale;
} Viewport;

static int east(Viewport v, float x) {
    return 28 + (int)roundf((x - v.left) * v.scale);
}
static int north(Viewport v, float z) {
    return 61 + (int)roundf((v.top - z) * v.scale);
}
#if defined(__APPLE__)
static int chartEdge(void) { return appleDisplay.atlas.right; }
#else
#define chartEdge() 380
#endif
static bool inside(int x, int y, int margin) {
    return x >= 28 + margin && x < chartEdge() - margin && y >= 61 + margin && y < 413 - margin;
}
static const Color ink[MAP_FLAGS] = {0xff846c, 0x74dfff, 0xffda68, 0xe4a3ff};

// The four colored pennants also differ in silhouette. Draw the pole
// to the actual location. Let the bright tip stand clear of a road.
void flagSymbol(int k, int x, int y, int r) {
    int h = 2 * r;
    rect(x - 2, y - h, 5, h + 3, INK, 250);
    rect(x - 1, y - h + 1, 2, h, CREAM, 255);
    for (int i = 0; i < r + 2; i++) {
        int tail = abs(r / 2 - i);
        int width = (int)(r * 1.48f);
        if (k == 0)
            width -= tail * 2;
        if (k == 1)
            width -= r / 2 - tail;
        if (k == 2)
            width -= i / 2;
        if (k == 3)
            width -= tail;
        rect(x + 1, y - h + i, width + 2, 1, INK, 255);
        if (i > 0 && i <= r)
            rect(x + 1, y - h + i, width, 1, ink[k], 255);
    }
}
static void ringAt(int x, int y, Color c) {
    for (int d = -1; d <= 1; d += 2) {
        rect(x + 9 * d - 6, y - 2, 13, 5, INK, 237);
        rect(x + 9 * d - 4, y - 1, 9, 2, c, 255);
        rect(x - 2, y + 9 * d - 6, 5, 13, INK, 237);
        rect(x - 1, y + 9 * d - 4, 2, 9, c, 255);
    }
    rect(x - 2, y - 2, 5, 5, INK, 255);
    rect(x - 1, y - 1, 3, 3, c, 255);
}

static bool lineOfTravel(Viewport v, Point start, const GuidePath *trail, float already) {
    if (!trail->found)
        return false;
    bool drawn = false;
    float next = 4, shown = already * v.scale;
    for (int k = trail->next; k < trail->count; ++k) {
        Point end = trail->bends[k];
        float dx = (end.x - start.x) * v.scale, dy = (start.z - end.z) * v.scale;
        float length = dist(dx, dy);
        float x = east(v, start.x), y = north(v, start.z);
        while (next < length) {
            int u = roundf(x + dx * next / length), w = roundf(y + dy * next / length);
            if (inside(u, w, 3)) {
                drawn = true;
                rect(u - 3, w - 3, 6, 6, INK, 211);
                rect(u - 2, w - 2, 4, 4, next < shown ? CREAM : TEAL, 255);
            }
            next += 8;
        }
        next -= length;
        shown -= length;
        start = end;
    }
    return drawn;
}

// Anchor the label to world coordinates as the sheet pans. A region
// name should never sit beside an unrelated valley off the same latitude.
static void mapName(Viewport v, float x, float z, bool left, const char *name, Color tint) {
    int u = east(v, x), y = north(v, z), w = textWidth(name, 0) + 10;
    if (!inside(u, y, 15))
        return;
    if (u - w - 23 < 29)
        left = false;
    if (u + w + 23 > chartEdge()-1)
        left = true;
    int target = left ? u - w - 23 : u + 23;
    if (target < 29 || target + w > chartEdge()-1 || (y < 109 && target < 65))
        return;
    rect(left ? u - 23 : u + 5, y - 1, 18, 3, INK, 235);
    rect(left ? u - 23 : u + 5, y, 18, 1, tint, 235);
    rect(target, y - 12, w, 25, INK, 231);
    label(target + 5, y - 12, 0, tint, "%s", name);
}

// Separate the two east-west anchors from the strip the route occupies.
// At the widest zoom only 125 pixels separate the bell and the watch.
static void nameAtEnd(Viewport v, Point focus, float x, float z, const char *name, Color tint,
                      int side) {
    int a = east(v, x), b = north(v, z), w = textWidth(name, 0) + 10;
    int u = clamp(a - w / 2, 30, chartEdge()-2 - w), y = b + side * 43;
    int cx = east(v, focus.x), cy = north(v, focus.z);
    if (y < 75 || y > 399 || (y < 109 && u < 64))
        return;
    if ((cx >= u - 12 && cx <= u + w + 12 && abs(cy - y) < 24) || !inside(a, b, 16))
        return;
    rect(a - 1, side < 0 ? y + 13 : b + 13, 3, 18, INK, 220);
    rect(a, side < 0 ? y + 13 : b + 13, 1, 18, tint, 255);
    rect(u, y - 12, w, 25, INK, 235);
    label(u + 5, y - 12, 0, tint, "%s", name);
}

static void targetCorners(int x, int y, Color tint) {
    for (int dx = -1; dx <= 1; dx += 2)
        for (int dy = -1; dy <= 1; dy += 2) {
            int a = x + dx * 16, b = y + dy * 16;
            int i = dx < 0 ? 0 : -8, j = dy < 0 ? 0 : -8;
            rect(a + i - 2, b - 2, 13, 5, INK, 244);
            rect(a - 2, b + j - 2, 5, 13, INK, 244);
            rect(a + i - 1, b - 1, 11, 3, tint, 255);
            rect(a - 1, b + j - 1, 3, 11, tint, 255);
        }
}

static void landmarksOnPaper(const Game *g, Viewport v, Point focus) {
    const Save *p = &g->p;
    int bx = east(v, -3), by = north(v, 1);
    if (inside(bx, by, 13)) {
        rect(bx - 12, by - 12, 24, 24, INK, 220);
        icon(bx - 11, by - 11, 22, I_BELL, GOLD);
    }
    for (int i = 0; i < NMARKS; ++i) {
        if (!visitedPlace(p, i))
            continue;
        int x = east(v, waymarks[i].x), y = north(v, waymarks[i].z);
        if (!inside(x, y, 7))
            continue;
        discoveryDot(x, y, seenPlace(p, i));
    }
    if (g->desk.zoom >= 2) {
        for (int i = 0; i < nlandmarks; i++) {
            if (!visibleMark(p, i))
                continue;
            const Site *s = &sites[landmarks[i].site];
            int x = east(v, s->x), y = north(v, s->z);
            if (!inside(x, y, 5))
                continue;
            rect(x - 4, y - 4, 9, 9, INK, 248);
            rect(x - 2, y - 2, 5, 5, GOLD, 255);
        }
    }
    if (g->desk.zoom <= 1) {
        if (!g->desk.zoom || g->desk.mode == JOURNEY_MAP) {
            nameAtEnd(v, focus, -3, 1, "Brindlewick", GOLD, 1);
            nameAtEnd(v, focus, 407, -34, "Last Watch", CREAM, -1);
        } else {
            mapName(v, -3, 1, false, "Brindlewick", GOLD);
            mapName(v, 407, -34, true, "Last Watch", CREAM);
        }
        mapName(v, -5, -336, true, "Bellcut", CREAM);
        mapName(v, waymarks[TIDE_COURT].x, waymarks[TIDE_COURT].z, false, "Saltwake", CREAM);
        if (!g->desk.zoom)
            mapName(v, 16, 159, true, "Ridge", CREAM);
    }
    if (g->desk.mode == MOVE_CURSOR && (showNeedle(g))) {
        Point to;
        if (destination(g, &to)) {
            int x = east(v, to.x), y = north(v, to.z);
            if (inside(x, y - 11, 15) && dist(to.x - p->x, to.z - p->z) * v.scale > 13) {
                icon(x - 14, y - 26, 28, I_PIN, INK);
                icon(x - 12, y - 24, 24, I_PIN, TEAL);
            }
        }
    }
    // Edge diamond points toward the player even on a close-up of
    // the opposite shore. Keep the cursor inside the chart at all times.
    int x = east(v, p->x), y = north(v, p->z);
    bool present = inside(x, y, 10);
    if (!present) {
        float center = (chartEdge()+28)*.5f;
        float dx = x - center, dy = y - 237.f;
        float s = 164.f / fmaxf(fabsf(dx), fabsf(dy));
#if defined(__APPLE__)
        if (chartEdge()>380)
            s = 1.f/fmaxf(fabsf(dx)/(center-40), fabsf(dy)/164.f);
#endif
        x = roundf(center + s * dx);
        y = roundf(237 + s * dy);
    }
    for (int i = -9; i <= 9; ++i) {
        int w = 9 - abs(i);
        rect(x - w, y + i, 2 * w + 1, 1, INK, 255);
        if (w >= 3)
            rect(x - w + 3, y + i, 2 * w - 5, 1, 0xffffff, 255);
    }
    if (!present || (dist(focus.x - p->x, focus.z - p->z) * v.scale > 67 && g->desk.zoom > 1)) {
        int lx = x > (chartEdge()+36)/2 ? x - 46 : x + 11;
        int ty = clamp(y - 12, 63, 385);
        rect(lx, ty, 37, 25, INK, 236);
        label(lx + 1, ty, 0, CREAM, "You");
    }
    for (int i = 0; i < MAP_FLAGS; i++) {
        MapFlag m = p->flagsOnMap[i];
        int u = east(v, m.x), w = north(v, m.z);
        if (m.set && inside(u, w, 18))
            flagSymbol(i, u, w, 8);
    }
    int cx = east(v, focus.x), cy = north(v, focus.z);
    const MapDesk *d = &g->desk;
    if (d->mode == JOURNEY_MAP) {
        if (dist(focus.x - p->x, focus.z - p->z) * v.scale > 11) {
            icon(cx - 15, cy - 29, 30, I_PIN, INK);
            icon(cx - 13, cy - 27, 26, I_PIN, TEAL);
        } else
            targetCorners(cx, cy, TEAL);
        return;
    }
    if (d->mode == TRACE_PATH) {
        Point finish = d->trial.bends[d->trial.count - 1];
        int u = east(v, finish.x), w = north(v, finish.z);
        if (inside(u, w - 12, 15)) {
            if (d->beforeTrace == BELL_ROUTE)
                icon(u - 11, w - 11, 22, I_BELL, GOLD);
            else if (d->beforeTrace == MOVE_CURSOR || d->beforeTrace == JOURNEY_MAP)
                icon(u - 13, w - 24, 26, I_PIN, TEAL);
            else
                flagSymbol(d->slot, u, w, 10);
        }
        if (!d->stop || d->stop == d->lastStop)
            targetCorners(cx, cy, GOLD);
        else
            ringAt(cx, cy, GOLD);
        return;
    }
    Color tint = d->mode == MOVE_CURSOR  ? (d->clear ? GOLD : RUST)
                 : d->mode == BELL_ROUTE ? GOLD
                                         : ink[d->slot];
    if (dist(focus.x - p->x, focus.z - p->z) * v.scale < 8 || d->mode == BELL_ROUTE ||
        d->mode == LIST_FLAGS)
        targetCorners(cx, cy, tint);
    else
        ringAt(cx, cy, tint);
}

const char *bearing(Point a, Point b) {
    static const char *const octants[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int oct = (int)roundf(atan2f(b.x - a.x, b.z - a.z) * 4 / PI);
    return octants[(oct + 8) % 8];
}

static void showTrace(const Game *g, Point at, float passed) {
    const MapDesk *d = &g->desk;
    int k = d->beforeTrace == BELL_ROUTE                                       ? HOME_BELL
            : (d->beforeTrace == MOVE_CURSOR || d->beforeTrace == JOURNEY_MAP) ? flagIndex(g)
                                                                               : d->slot;
    if (k >= 0)
        label(391, 26, 0, TEAL, "To   %s", flagName(k));
    else
        label(391, 26, 0, TEAL, "Your route");
    label(391, 66, 0, GOLD, "%s", valleyName(at.x, at.z));
    label(391, 97, 0, CREAM, "%.0f of %.0f m", passed, d->distance);
    int x = 399 + 197 * d->stop / d->lastStop;
    rect(398, 134, 199, 6, 0x3e516c, 255);
    if (x > 399)
        rect(398, 134, x - 398, 6, TEAL, 255);
    rect(x - 4, 130, 9, 14, GOLD, 255);
    if (d->stop == d->lastStop)
        label(391, 159, 0, GOLD, "End of the path");
    else {
        Point next = tracePoint(g, (int)d->stop + 1);
        label(391, 159, 0, TEAL, "Next stretch   %s", bearing(at, next));
    }
    int sight = -1;
    float best = 28;
    for (int k = 0; k < NMARKS; k++) {
        if (!visitedPlace(&g->p, k))
            continue;
        float q = dist(waymarks[k].x - at.x, waymarks[k].z - at.z);
        if (q < best) {
            best = q;
            sight = k;
        }
    }
    if (sight >= 0) {
        label(391, 198, 0, MUTED, "Near");
        paragraph(waymarks[sight].name, 391, 223, 216, CREAM);
    } else if (!d->stop)
        paragraph("Start here. Follow the blue dots.", 391, 205, 212, CREAM);
    else if (d->stop < d->lastStop)
        paragraph("White dots behind you. Blue dots ahead.", 391, 198, 214, MUTED);
    else
        paragraph((d->beforeTrace == MOVE_CURSOR || d->beforeTrace == JOURNEY_MAP)
                      ? "Your route is still active."
                      : "Go back to choose this route.",
                  391, 205, 214, CREAM);
    rect(391, 293, 217, 1, SELECTED, 255);
    label(391, 309, 0, GOLD, "Left / Right   Step");
    label(391, 341, 0, CREAM, "Up   Start");
    label(391, 373, 0, CREAM, "Down   End");
    label(-320, 427, 0, GOLD, "L1 / R1   Zoom        B   Back to map");
}

static void choices(const Game *g) {
    const MapDesk *d = &g->desk;
    for (int i = 0; i < MAP_FLAGS; ++i) {
        int y = 177 + i * 39;
        if (d->moving < 0) {
            touchCell(390,y-5,217,39,TOUCH_FLAG,i,0);
            touchName(flagName(i));
        }
        bool chosen = d->slot == i;
        if (chosen)
            rect(390, y - 4, 217, 33, SELECTED, 252);
        flagSymbol(i, 399, y + 22, 11);
        label(425, y, 0, chosen ? CREAM : MUTED, "%s", flagName(i));
        if (g->p.flagsOnMap[i].set)
            icon(578, y + 1, 22, flagIndex(g) == i ? I_COMPASS : I_PIN, ink[i]);
    }
}

static void help(const Game *g, Point at, Point here, bool dots) {
    const MapDesk *d = &g->desk;
    int k = d->slot;
    bool saved = g->p.flagsOnMap[k].set;
    float r = dist(here.x - at.x, here.z - at.z);
    const char *area = valleyName(at.x, at.z);
    const char *back = "B   Map";
    const char *action = "A   Place a flag";
    int mode = d->mode;
    const char *length = d->trial.found ? "%.0f m on foot" : "%.0f m direct";
    if (mode == MOVE_CURSOR) {
        label(391, 65, 0, GOLD, "%s", area);
        if (r < 1.5f)
            label(391, 94, 0, CREAM, "You are here");
        else
            label(391, 94, 0, CREAM, "%.0f m %s of you", r, bearing(here, at));
        bool on = d->touching >= 0 && d->touching != d->moving;
        if (on && d->moving >= 0) {
            label(391, 133, 0, RUST, "Flag already here");
            action = "Move a little farther";
        } else if (on) {
            label(391, 133, 0, ink[d->touching], "%s", flagName(d->touching));
            action = "A   View flag";
        } else if (!d->clear) {
            paragraph("Choose a path or open ground.", 391, 133, 215, RUST);
            action = "Move to dry land";
        } else if (d->adjusted) {
            float step = dist(at.x - d->proposed.x, at.z - d->proposed.z);
            label(391, 133, 0, TEAL, "Path %.0f m away", step);
            action = "A   See nearby spot";
        } else
            label(391, 133, 0, TEAL, "Clear ground");
        if (d->moving >= 0) {
            label(391, 189, 0, ink[d->moving], "Moving %s", flagName(d->moving));
            back = "B   Cancel";
        } else {
            const char *near = NULL;
            float best = 10;
            for (int i = 0; i < NMARKS; i++)
                if (visitedPlace(&g->p, i)) {
                    float distance = dist(at.x - waymarks[i].x, at.z - waymarks[i].z);
                    if (distance < best) {
                        best = distance;
                        near = waymarks[i].name;
                    }
                }
            if (d->zoom >= 2) {
                best = fminf(best, 6);
                for (int i = 0; i < nlandmarks; i++) {
                    if (!visibleMark(&g->p, i))
                        continue;
                    const Site *s = &sites[landmarks[i].site];
                    float distance = dist(at.x - s->x, at.z - s->z);
                    if (distance < best) {
                        best = distance;
                        near = landmarks[i].name;
                    }
                }
            }
            if (near)
                paragraph(near, 391, 186, 214, CREAM);
            else if (dots)
                label(391, 193, 0, TEAL, "Dots    Your route");
            else
                label(391, 193, 0, MUTED, "White    You");
        }
        if (TOUCH_UI) {
            label(391,254,0,MUTED,"Tap or drag to place");
            label(391,282,0,MUTED,"Pinch to zoom");
        } else {
            label(391,254,0,CREAM,"Stick    Move");
            label(391,282,0,CREAM,"D-pad    Nudge");
        }
        label(391, 310, 0, CREAM, "X    Find me");
        if (d->moving < 0) {
            label(391, 343, 0, GOLD, "Y    Back to the bell");
            label(391, 375, 0, TEAL, "R2    My flags");
        }
    } else if (mode == BELL_ROUTE) {
        label(391, 66, 0, GOLD, "Brindlewick bell");
        label(391, 103, 0, TEAL, length, d->trial.found ? d->distance : r);
        paragraph("Follow the compass home. Your four flags and your story stay in place.", 391,
                  156, 213, CREAM);
        paragraph("The white diamond shows where you are.", 391, 313, 213, MUTED);
        action = "A   Guide me home";
        back = "B   Cancel";
    } else if (mode == ERASE_FLAG || mode == REPLACE_FLAG) {
        bool erase = mode == ERASE_FLAG;
        MapFlag m = g->p.flagsOnMap[k];
        label(391, 65, 0, ink[k], "%s", flagName(k));
        label(391, 110, 0, GOLD, erase ? "Take it down?" : "Replace this flag?");
        char ask[150];
        if (erase)
            snprintf(ask, sizeof ask, "Remove the flag at %s? You keep all your discoveries.",
                     valleyName(m.x, m.z));
        else
            snprintf(ask, sizeof ask, "Your old spot at %s will be lost. Put the flag at %s?",
                     valleyName(m.x, m.z), area);
        paragraph(ask, 391, 157, 213, CREAM);
        action = erase ? "A   Remove" : "A   Replace";
        back = "B   Keep it";
    } else {
        bool list = mode == LIST_FLAGS;
        if (list && !saved) {
            label(391, 67, 0, TEAL, "Unused flag");
            paragraph("Pick a spot for it on the map.", 391, 101, 212, CREAM);
        } else {
            label(391, 67, 0, GOLD, "%s", area);
            label(391, 97, 0, TEAL, length, d->trial.found ? d->distance : r);
            if (d->moving < 0) {
                MapFlag at = g->p.flagsOnMap[k];
                bool moved = list && saved && (d->proposed.x != at.x || d->proposed.z != at.z);
                label(391, 132, 0, MUTED, "%s",
                      moved ? "Nearest safe path" : "Up / Down    Choose");
            }
        }
        choices(g);
        if (list) {
            if (saved) {
                label(391, 345, 0, CREAM, "X   Move flag");
                label(391, 375, 0, RUST, "Y   Remove flag");
            }
            action = saved ? "A   Guide me there" : "A   Pick a spot";
            back = "B   Cursor";
        } else {
            if (!saved)
                label(391, 351, 0, TEAL, "Unused flag");
            else if (d->moving < 0)
                label(391, 351, 0, RUST, "Already in use");
            else
                label(391, 351, 0, TEAL, "Keep this new spot?");
            action = saved && d->moving < 0 ? "A   Replace..." : "A   Save and follow";
            back = "B   Go back";
        }
    }
    label(-320, 427, 0, GOLD, "%s      L / R   Zoom      %s", action, back);
}

static Viewport routeFrame(const MapDesk *d, Point a) {
    Point b = d->proposed;
    float x0 = fminf(a.x, b.x), x1 = fmaxf(a.x, b.x);
    float z0 = fminf(a.z, b.z), z1 = fmaxf(a.z, b.z);
    if (d->trial.found)
        for (int i = d->trial.next; i < d->trial.count; ++i) {
            Point q = d->trial.bends[i];
            x0 = fminf(q.x, x0);
            x1 = fmaxf(q.x, x1);
            z0 = fminf(q.z, z0);
            z1 = fmaxf(q.z, z1);
        }
    float size = fmaxf(64, 1.32f * fmaxf(x1 - x0, z1 - z0));
    return (Viewport){(x0 + x1 - size) * .5f, (z0 + z1 + size) * .5f, size, 352 / size};
}

static void currentJourney(const Game *g, Point here) {
    const MapDesk *d = &g->desk;
    Point end = d->proposed;
    Viewport v = routeFrame(d, here);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        v.left -= (chartEdge()-380)*.5f/v.scale;
        touchAtlasHeader(g,(chartEdge()-28)/v.scale);
        atlasWindow(28,61,352,v.left,v.top,v.size);
        bool dots = canTrace(g) && lineOfTravel(v,here,&d->trial,0);
        landmarksOnPaper(g,v,end);
        rect(34,68,24,26,INK,224);
        label(39,68,0,CREAM,"N");
        touchAtlasHelp(g,end,dots,0);
        return;
    }
#endif
    panel(15, 11, 610, 456);
    label(33, 19, 1, GOLD, "%s", d->trial.byRoad ? "By road" : "Your route");
    label(207, 27, 0, MUTED, "%.0f m across", v.size);
    bool trace = canTrace(g);
    if (trace)
        label(391, 27, 0, TEAL, "L2   Trace route");
    atlasWindow(28, 61, 352, v.left, v.top, v.size);
    if (trace)
        lineOfTravel(v, here, &d->trial, 0);
    landmarksOnPaper(g, v, end);
    rect(34, 68, 24, 26, INK, 224);
    label(39, 68, 0, CREAM, "N");
    paragraph(mapGoal(g), 391, 68, 217, GOLD);
    const char *district = valleyName(end.x, end.z);
    label(391, 130, 0, TEAL, "%s",
          strcmp(district, mapGoal(g))                           ? district
          : surveyAt(blockX(end.x), blockZ(end.z)) == PASS_SHEET ? "The Laurel Stair"
                                                                 : "Hearthvale");
    float range = dist(end.x - here.x, end.z - here.z);
    label(391, 161, 0, CREAM,
          trace ? (d->trial.byRoad ? "%.0f m by road" : "%.0f m by path") : "%.0f m direct",
          trace ? d->distance : range);
    label(391, 193, 0, MUTED, range < 3 ? "Close by" : "Bearing    %s", bearing(here, end));
    rect(391, 230, 217, 1, SELECTED, 255);
    rect(398, 253, 10, 10, CREAM, 255);
    label(426, 245, 0, CREAM, "You");
    icon(389, 276, 26, I_PIN, TEAL);
    label(426, 276, 0, CREAM, "Your goal");
    discoveryDot(402, 321, true);
    label(416, 309, 0, CREAM, "Read");
    discoveryDot(486, 321, false);
    label(500, 309, 0, CREAM, "Visited");
    label(391, 356, 0, TEAL, "X    Regions");
    label(391, 385, 0, TEAL, "R2   Waypoints");
    label(-320, 427, 0, GOLD, "A    Return to play           B    Journal");
}

void atlasView(Game *g) {
    if (g->desk.mode == PLACE_LIST) {
        placeList(g);
        return;
    }
    if (g->desk.mode == JOURNEY_MAP) {
        currentJourney(g, (Point){g->p.x, g->p.z});
        return;
    }
    const MapDesk *d = &g->desk;
    Point here = {g->p.x, g->p.z};
    bool preview =
        d->mode != MOVE_CURSOR && !(d->mode == LIST_FLAGS && !g->p.flagsOnMap[d->slot].set);
    bool tracing = d->mode == TRACE_PATH;
    Point q = tracing ? tracePoint(g, d->stop) : preview ? d->proposed : d->cursor;
    float passed = tracing ? d->distance * d->stop / d->lastStop : 0;
    const float sizes[] = {1152, 512, 256, 128};
    float span = sizes[d->zoom], margin = span * .068f;
    float west = -COUNTRY_SIDE * FIELD_CELL, top = HEART_Z - west;
    float left =
        span > 512 ? (west + EAST_END * FIELD_CELL - span) * .5f
                   : clamp(q.x - span * .5f, west - margin, EAST_END * FIELD_CELL - span + margin);
    float high = d->zoom ? clamp(q.z + span * .5f, SOUTH_ORIGIN + span - margin, top + margin)
                         : (top + SOUTH_ORIGIN + span) * .5f;
    Viewport v = {left, high, span, 352 / span};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        // Keep metres per pixel constant. Extra safe width reveals land
        // on both sides of the cursor, including around the sheet seam.
        float across = (chartEdge()-28)/v.scale;
        float edge = EAST_END*FIELD_CELL;
        if (chartEdge()>380)
            left = v.left = span>512 || across>edge-west+2*margin ? (west+edge-across)*.5f :
                            clamp(q.x-across*.5f,west-margin,edge-across+margin);
        touchAtlasHeader(g,across);
    } else
#endif
    {
        panel(15, 11, 610, 456);
        label(33, 19, 1, GOLD, "%s", tracing ? "Trace route" : "Waypoints");
        if (d->zoom)
            label(203, 27, 0, CREAM, "%.0f m across", span);
        else
            label(203, 27, 0, CREAM, "All Hearthvale");
        int used = 0;
        for (int i = 0; i < MAP_FLAGS; ++i)
            used += g->p.flagsOnMap[i].set;
        if (canTrace(g))
            label(391, 27, 0, TEAL, "L2   Trace route");
        else if (!tracing)
            label(391, 27, 0, TEAL, "%d / %d flags saved", used, MAP_FLAGS);
    }
    atlasWindow(28, 61, 352, left, high, span);
#if defined(__APPLE__)
    if (TOUCH_UI && (d->mode == MOVE_CURSOR || tracing)) {
        appleDisplay.atlas.left = left;
        appleDisplay.atlas.top = high;
        appleDisplay.atlas.scale = v.scale;
    }
#endif
    int nx = east(v, q.x) < 78 && north(v, q.z) < 122 ? chartEdge()-36 : 34;
    rect(nx, 68, 24, 26, INK, 224);
    label(nx + 5, 68, 0, CREAM, "N");
    bool dots = false;
    if (preview)
        dots = lineOfTravel(v, here, &d->trial, passed);
    else if ((showNeedle(g)) && g->guide.found && g->guide.pin == g->pin)
        dots = lineOfTravel(v, here, &g->guide, 0);
    landmarksOnPaper(g, v, q);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchAtlasHelp(g,q,dots,passed);
        return;
    }
#endif
    if (tracing)
        showTrace(g, q, passed);
    else
        help(g, q, here, dots);
}
