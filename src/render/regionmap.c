#include "interface.h"
#include <stdlib.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static int scroll, shift;
static int paperX(float x) {
    return 204 - shift + (int)roundf(x * .6875f);
}
static int paperY(float z) {
    return 237 - scroll - (int)roundf((z - HEART_Z) * .6875f);
}

static bool onPaper(int x, int y) {
    return x >= 35 && x < 373 && y >= 66 && y < 408;
}

// Keep out-of-view destinations on the correct edge. The straight line
// from the center of the sheet points toward the real coordinates.
static void edge(int x, int y, Color paint) {
    float dx = x - 204, dy = y - 237;
    bool side = fabsf(dx) > fabsf(dy);
    float scale = 164 / fmaxf(fabsf(dx), fabsf(dy));
    x = 204 + roundf(dx * scale);
    y = 237 + roundf(dy * scale);
    for (int i = 0; i < 7; ++i)
        if (side)
            rect(x + (dx < 0 ? i : -i), y - i, 1, 1 + i * 2, paint, 255);
        else
            rect(x - i, y + (dy < 0 ? i : -i), 1 + i * 2, 1, paint, 255);
}

void skyRoadLine(int (*x)(float), int (*y)(float)) {
    for (int k = 2; k < 20; k++) {
        SkyPose p = wingPath(SKY_UP, (k / 21.f) * CROSS_TICKS);
        int u = x(p.x), v = y(p.z);
        rect(u - 2, v - 2, 5, 5, INK, 221);
        rect(u - 1, v - 1, 3, 3, 0xffb54e, 255);
    }
    for (int id = LOW_CALL; id <= HIGH_CALL; ++id) {
        int u = x(sites[id].x), v = y(sites[id].z);
        rect(u - 8, v - 8, 17, 17, INK, 241);
        icon(u - 8, v - 8, 16, I_UPDRAFT, GOLD);
    }
}
void discoveryDot(int x, int y, bool recorded) {
    rect(x - 6, y - 6, 13, 13, INK, 243);
    if (recorded)
        rect(x - 3, y - 3, 7, 7, GOLD, 255);
    else {
        for (int i = -4; i <= 4; i++) {
            int dx = 4 - abs(i);
            rect(x - dx - 1, y + i, 2, 1, CREAM, 255);
            rect(x + dx, y + i, 2, 1, CREAM, 255);
        }
    }
}
void regionMap(Game *g) {
    const Save *p = &g->p;
    int selected = markedPlace(p, g->row);
#if defined(__APPLE__)
    if (TOUCH_UI) dfPanelPaper(640);
    else
#endif
    panel(15, 11, 610, 456);
    float focus = selected < 0 ? p->z : waymarks[selected].z;
    float at = selected < 0 ? p->x : waymarks[selected].x;
    int sheet =
        g->chartPan ? (g->chartPan < 0 ? 0 : g->chartPan) : surveyAt(blockX(at), blockZ(focus));
    bool east = sheet == PASS_SHEET || (!g->chartPan && at > 238);
    shift = east ? 176 : 0;
    scroll = east          ? 44
             : g->chartPan ? (g->chartPan > 0 ? g->chartPan * 176 : 0)
                           : (int)clamp(roundf((-focus - 103) * .6875f), 0, PAPER_HEIGHT - 352);
    atlasWindow(28, 61, 352, east ? 0 : -256, 280 - scroll / .6875f, 512);
    if (TOUCH_UI) drawText(26,15,1,GOLD,"Hearthvale",144);
    else label(34, 19, 1, GOLD, "Hearthvale");
    discoveryDot(394, 39, false);
    label(407, 27, 0, CREAM, "%d visited", visitCount(p));
    discoveryDot(502, 39, true);
    label(515, 27, 0, GOLD, "%d read", readCount(p));
    label(41, 72, 0, CREAM, "N");
    static const char *const sheets[] = {"Valley", "Bellcut", "Saltwake", "Pass"};
    if (TOUCH_UI) {
        touchButton(175, 3, 61, 61, "<", L);
        touchName("Previous sheet");
        drawText(-280,21,0,CREAM,sheets[east ? PASS_SHEET : sheet],85);
        touchButton(324, 3, 61, 61, ">", R);
        touchName("Next sheet");
    } else
        label(200, 29, 0, CREAM, "L   %s   R", sheets[east ? PASS_SHEET : sheet]);
    if (roadOpen(p)) {
        for (int i = 0; i < nlanes; i++) {
            if (!relitLane(i))
                continue;
            for (int j = 1; j < lanes[i].count; ++j) {
                Point a = lanes[i].path[j - 1], b = lanes[i].path[j];
                int n = (int)ceilf(dist(b.x - a.x, b.z - a.z) / 6.f);
                for (int t = 0; t < n; ++t) {
                    int x = paperX(a.x + (b.x - a.x) * t / n),
                        y = paperY(a.z + (b.z - a.z) * t / n);
                    if (onPaper(x, y))
                        rect(x - 1, y - 1, 3, 3, TEAL, 255);
                }
            }
        }
    }
    if (p->garland >= VOWS_ALIGHT) {
        for (int leg = 0; leg < 2; leg++)
            for (int at = 0; at < SOUTH_FRACTION; at += 1280) {
                Point q = mailPoint(leg, at);
                if (!onPaper(paperX(q.x), paperY(q.z)))
                    continue;
                rect(paperX(q.x) - 3, paperY(q.z) - 3, 6, 6, INK, 225);
                rect(paperX(q.x) - 2, paperY(q.z) - 2, 4, 4, 0xff92af, 255);
            }
    }
    bool sky = east && (p->sail & WING_CALL);
    if (sky)
        skyRoadLine(paperX, paperY);
    if (selected < 0)
        mapTrail(g, paperX, paperY, false);
    // Match markedPlace's order, including discoveries outside the viewport.
    int row = 0;
    bool inscriptions = TOUCH_UI && readCount(p) != 0;
    for (int i = 0; i < NMARKS; ++i) {
        if (!visitedPlace(p, i))
            continue;
        bool recorded = seenPlace(p, i);
        bool selectable = TOUCH_UI && (!inscriptions || recorded);
        if (selectable) ++row;
        int x = paperX(waymarks[i].x), y = paperY(waymarks[i].z);
        if (!onPaper(x, y))
            continue;
        discoveryDot(x, y, recorded);
        if (selectable) {
            touchMapCell(x,y,TOUCH_REGION,row);
            touchName(waymarks[i].name);
        }
    }
    if (p->garland >= VOWS_ALIGHT) {
        int x = paperX(g->hart.at.x), y = paperY(g->hart.at.z);
        if (x >= 40 && x < 369 && y >= 87 && y < 412) {
            icon(x - 12, y - 26, 24, I_BLOOM, INK);
            icon(x - 10, y - 24, 20, I_BLOOM, 0xff92af);
        }
    }
    if (voyageOpen(p)) {
        int x = paperX(sites[SALT_TENDER].x), y = paperY(sites[SALT_TENDER].z);
        if (x >= 40 && x < 369 && y >= 87 && y < 412) {
            icon(x - 12, y - 26, 24, I_COMPASS, INK);
            icon(x - 10, y - 24, 20, I_COMPASS, GOLD);
        }
    }
    int fair = TIN_SALT + midwayTown(p);
    if (thursdaySite(p, fair) && sites[fair].area == FIELD) {
        int x = paperX(sites[fair].x), y = paperY(sites[fair].z);
        if (x >= 40 && x < 369 && y >= 87 && y < 412) {
            icon(x - 12, y - 26, 24, I_FISH, INK);
            icon(x - 10, y - 24, 20, I_FISH, GOLD);
        }
    }
    for (int i = 0; i < MAP_FLAGS; ++i) {
        MapFlag m = p->flagsOnMap[i];
        if (!m.set)
            continue;
        int x = paperX(m.x), y = paperY(m.z);
        if (x >= 39 && x < 361 && y >= 78 && y < 410)
            flagSymbol(i, x, y, 8);
    }
    int x = paperX(p->x), y = paperY(p->z);
    if (!onPaper(x, y))
        edge(x, y, 0xffffff);
    else {
        float s = sinf(p->yaw), c = cosf(p->yaw);
        for (int pass = 0; pass < 2; pass++) {
            Color color = pass ? 0xffffff : INK;
            for (int j = 0; j <= 16 - 2 * pass; j++) {
                int u = x + roundf(s * j), v = y - roundf(c * j);
                int w = (j < 9 ? 6 : j < 13 ? 5 : 3) - 2 * pass;
                if (u - w >= 28 && u + w < 380 && v - w >= 61 && v + w < 413)
                    rect(u - w, v - w, 2 * w + 1, 2 * w + 1, color, 255);
            }
            int w = pass ? 7 : 10;
            for (int a = -w; a <= w; a++) {
                int b = w - abs(a);
                if (y + a >= 61 && y + a < 413)
                    rect(fmaxf(28, x - b), y + a, fminf(380, x + b + 1) - fmaxf(28, x - b), 1,
                         color, 255);
            }
        }
        rect(x - 2, y - 2, 5, 5, INK, 255);
        touchLocation(x,y,TOUCH_REGION);
    }
    if (selected >= 0) {
        const Waymark *m = waymarks + selected;
        icon(paperX(m->x) - 14, fmaxf(61, paperY(m->z) - 26), 28, I_PIN, GOLD);
        const char *line = seenPlace(p, selected)
                               ? inscription(p, selected)
                               : "Visited. Return and press A to record what you find.";
        if (selected == LINTEL && seenPlace(p, selected) && roadOpen(p))
            line = p->towpath & ROAD_PASS
                       ? "Ride the market cart to Brindlewick. Tippet trades on the farm road."
                       : "The lamps led to an order from the palace. Why seal a river?";
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfRegionCard(g,m->name,line,dist(m->x-p->x,m->z-p->z));
            return;
        }
#endif
        int last = paragraph(m->name, 391, 66, 218, GOLD);
        last = paragraph(line, 391, last + 8, 218, CREAM);
        if (last <= 282)
            label(391, 284, 0, TEAL, "%.0f m from here", dist(m->x - p->x, m->z - p->z));
    } else {
        Point to;
        bool routed = (showNeedle(g)) && destination(g, &to);
        bool off = false;
        if (routed) {
            int u = paperX(to.x), v = paperY(to.z);
            if (onPaper(u, v)) {
                if (dist(to.x - p->x, to.z - p->z) > 14)
                    icon(clamp(u - 14, 28, 352), fmaxf(61, v - 26), 28, I_PIN, TEAL);
            } else {
                edge(u, v, TEAL);
                off = true;
            }
        }
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int dest = off ? surveyAt(blockX(to.x),blockZ(to.z)) : -1;
            dfRegionGuide(g,routed,sky,off ? sheets[dest] : NULL,dest,off ? to : (Point){0});
            return;
        }
#endif
        if (routed)
            paragraph(mapGoal(g), 391, 69, 216, GOLD);
        else
            paragraph(valleyName(p->x, p->z), 391, 69, 216, GOLD);
        if (off) {
            int dest = surveyAt(blockX(to.x), blockZ(to.z));
            int steps = (dest + SURVEY_COUNT - sheet) % SURVEY_COUNT;
            label(391, 132, 0, TEAL, "%s   %s",
                  steps == 3   ? "L"
                  : steps == 2 ? "R R"
                  : steps      ? "R"
                               : "See",
                  sheets[dest]);
            paragraph(valleyName(to.x, to.z), 391, 160, 216, CREAM);
            label(391, 207, 0, MUTED, "%.0f m direct", dist(to.x - p->x, to.z - p->z));
            label(391, 248, 0, GOLD, "L2   Show route");
        } else {
            int last = paragraph(
                sky ? "Gold wings mark both sailback perches. Press X, then Up once for the high "
                      "perch or twice for the low one."
                : p->garland >= VOWS_ALIGHT
                    ? (roadOpen(p) ? "Pink dots show the wedding post. Green dots show the "
                                     "towpath. Look for Mallow's flower."
                                   : "Pink dots show the wedding post. Mallow's flower visits each "
                                     "stop every six hours.")
                : roadOpen(p) ? "Green dots trace the towpath past the Toll House, farm and mill."
                              : "White arrow    You\nGold dots    Route\nR2 then Y for a path home "
                                "to the bell.",
                391, 132, 215, CREAM);
            if (last <= 282) {
                if (routed)
                    label(391, 284, 0, GOLD, "L2    Show route");
                else
                    label(391, 284, 0, TEAL, "%.0f m from the bell", dist(p->x + 3, p->z - 1));
            }
        }
    }
    label(391, 311, 0, TEAL, "X  Village    Y  People");
    label(391, 337, 0, CREAM, "R2    Waypoints");
    if (readCount(p) || visitCount(p))
        label(391, 363, 0, CREAM, "Up / Down    %s", readCount(p) ? "Notes" : "Visits");
    label(391, 389, 0, GOLD, "Left / Right   Places");
    label(-320, 426, 0, GOLD, "%s",
          selected >= 0 ? "A  Guide me there      B  Journal      START  World" : mapAction(g));
}
