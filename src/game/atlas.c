#include "game.h"

// The notebook belongs to a character. The cursor, route preview, zoom
// and unconfirmed changes belong to this visit to the map.
const char *valleyName(float x, float z) {
    static const char *const names[] = {
        "Brindlewick",    "Golden Fields",   "Willowwood",       "Greywater Valley",
        "The Ridge",      "Old King's Road", "Sunken Orchard",   "Blackroot Approach",
        "Copper Heights", "The Bellcut",     "Wickwood",         "Gull's Back",
        "The Salt Reach", "Saltwake",        "The Laurel Stair", "The Molt",
        "Last Watch"};
    if (!inCountry(x, z, 0))
        return "Beyond the hills";
    return names[districtAt(x, z)];
}
const char *flagName(int k) {
    static const char *const name[] = {"Red kite", "Blue shell", "Amber sun", "Lilac leaf",
                                       "Brindlewick bell"};
    return name[k];
}
Point flagPoint(const Save *p, int k) {
    // Aim just south of the clapper, clear of the tower's stone base.
    if (k == HOME_BELL)
        return (Point){sites[CHIMES].x, -2};
    MapFlag m = p->flagsOnMap[k];
    // A newer cottage or kiln can stand over a saved waypoint. Keep
    // its original coordinates on paper. Aim for a reachable edge
    // using the same mounted-width landing as the map preview.
    Point want = {m.x, m.z}, approach;
    return flagLanding(want, &approach) ? approach : want;
}

static int firstFree(const Save *p) {
    for (int i = 0; i < MAP_FLAGS; i++)
        if (!p->flagsOnMap[i].set)
            return i;
    return 0;
}
static int closeFlag(const Save *p, Point q) {
    int nearest = -1;
    float r = 3.5f;
    for (int i = 0; i < MAP_FLAGS; ++i) {
        MapFlag m = p->flagsOnMap[i];
        if (!m.set)
            continue;
        float d = dist(q.x - m.x, q.z - m.z);
        if (d < r) {
            r = d;
            nearest = i;
        }
    }
    return nearest;
}

static void locateCursor(Game *g) {
    MapDesk *d = &g->desk;
    d->clear = flagLanding(d->cursor, &d->proposed);
    d->touching = closeFlag(&g->p, d->cursor);
    if (d->touching < 0 && d->clear)
        d->touching = closeFlag(&g->p, d->proposed);
    d->adjusted = d->clear && dist(d->cursor.x - d->proposed.x, d->cursor.z - d->proposed.z) > .82f;
}
void atlasOpen(Game *g) {
    MapDesk *d = &g->desk;
    int seen = g->regionChart ? markedPlace(&g->p, g->row) : -1;
    *d = (MapDesk){.mode = MOVE_CURSOR,
                   .zoom = 1,
                   .slot = firstFree(&g->p),
                   .moving = -1,
                   .cursor = {g->p.x, g->p.z}};
    if (seen >= 0)
        d->cursor = (Point){waymarks[seen].x, waymarks[seen].z};
    locateCursor(g);
    // Menus can be opened before the first HUD frame after a reload.
    // Synchronize the walking line even if the player skipped the inset.
    Point next;
    float remaining;
    if (showNeedle(g))
        guideTurn(g, &next, &remaining);
}
static void measureRoute(Game *g) {
    MapDesk *d = &g->desk;
    d->distance = 0;
    Point last = {g->p.x, g->p.z};
    if (d->trial.found)
        for (int i = d->trial.next; i < d->trial.count; i++) {
            Point q = d->trial.bends[i];
            d->distance += dist(q.x - last.x, q.z - last.z);
            last = q;
        }
}
static void preview(Game *g, Point target) {
    MapDesk *d = &g->desk;
    d->proposed = target;
    previewTrail(g, &d->trial, target);
    measureRoute(g);
}

// Frame the current destination even when it is beyond the village inset.
// This is a map read. No personal flag is created or consumed.
bool showJourney(Game *g) {
    Point target;
    if (g->p.area != FIELD || g->peopleChart || !destination(g, &target))
        return false;
    atlasOpen(g);
    MapDesk *d = &g->desk;
    d->mode = JOURNEY_MAP;
    d->zoom = dist(target.x - g->p.x, target.z - g->p.z) < 164 ? 2 : 1;
    d->proposed = target;
    if (showNeedle(g)) {
        d->trial = g->guide;
        measureRoute(g);
    }
    return true;
}

// Inspect a trip without ever moving the cursor, placing a flag, changing
// the tracked story or walking the player. Only known places can be named.
bool canTrace(const Game *g) {
    const MapDesk *d = &g->desk;
    if (d->mode == MOVE_CURSOR)
        return d->moving < 0 && (showNeedle(g)) && g->guide.found &&
               g->guide.pin == g->pin;
    bool marked = d->mode == LIST_FLAGS && g->p.flagsOnMap[d->slot].set;
    return (d->mode == SET_FLAG || d->mode == JOURNEY_MAP || d->mode == BELL_ROUTE || marked) &&
           d->trial.found;
}

static void beginTrace(Game *g) {
    MapDesk *d = &g->desk;
    if (d->mode == MOVE_CURSOR) {
        d->trial = g->guide;
        measureRoute(g);
    }
    d->beforeTrace = d->mode;
    d->oldZoom = d->zoom;
    d->mode = TRACE_PATH;
    d->zoom = 2;
    d->stop = 0;
    d->lastStop = 1 + (int)(d->distance / 64);
}

// Equally spaced pages along the real polyline, including the precise
// start and destination. This also handles a flag at our own feet.
Point tracePoint(const Game *g, TraceStep stop) {
    const MapDesk *d = &g->desk;
    Point a = {g->p.x, g->p.z};
    if (stop <= 0 || !d->lastStop)
        return a;
    float left = d->distance * stop / d->lastStop;
    for (int i = d->trial.next; i < d->trial.count; i++) {
        Point b = d->trial.bends[i];
        float dx = b.x - a.x, dz = b.z - a.z;
        float length = dist(dx, dz);
        if (length > 0 && left <= length && stop < d->lastStop) {
            float t = clamp(left / length, 0, 1);
            return (Point){a.x + t * dx, a.z + t * dz};
        }
        left -= length;
        a = b;
    }
    return a;
}

static void browse(Game *g, int slot) {
    MapDesk *d = &g->desk;
    d->mode = LIST_FLAGS;
    d->slot = slot;
    d->moving = -1;
    if (g->p.flagsOnMap[slot].set) {
        d->cursor = flagPoint(&g->p, slot);
        preview(g, d->cursor);
    }
}
// Quest, animal and resident markers are transient. When one takes
// the place of a persistent route, clear its saved needle as well.
void pinDirection(Game *g, int pin) {
    bool previous = guidedTravel(g) || g->p.followFriend;
    g->p.followFriend = 0;
    g->pin = pin;
    g->arrived = g->noticeRoute = 0;
    g->viaSign = 0;
    if ((previous || guidedTravel(g)) && !g->save)
        g->save = 1;
}
static void choose(Game *g, int k, bool place) {
    MapDesk *d = &g->desk;
    if (place) {
        Point q = d->proposed;
        g->p.flagsOnMap[k] = (MapFlag){q.x, q.z, true};
    }
    pinDirection(g, PERSONAL - k);
    g->guide = (GuidePath){0};
    g->page = PLAY;
    d->mode = ATLAS_CLOSED;
    g->sound = CHIME;
    note(g, flagName(k));
}
void reachFlag(Game *g) {
    int k = flagIndex(g);
    if (k < 0 || g->p.area != FIELD || g->gait.over || g->y > .4f)
        return;
    Point q = flagPoint(&g->p, k);
    if (dist(q.x - g->p.x, q.z - g->p.z) > 2.25f)
        return;
    pinDirection(g, 0);
    if (!g->notice)
        note(g, k == HOME_BELL ? "Back at the bell" : "Here! Your flag stays on the map.");
    if (!g->sound)
        g->sound = CHIME;
}

// Left stick is continuous. Use the D-pad for single-metre nudges.
// Ignore synthetic D-pad hits from the platform's analog menu repeat.
static void moveCursor(Game *g, Cmd c) {
    MapDesk *d = &g->desk;
    int dir = c.hit;
    float x = c.x, z = c.z;
    if (fabsf(x) + fabsf(z) < .12f) {
        int pad = c.held & (UP | DOWN | LEFT | RIGHT);
        if (!pad)
            d->steps = 0;
        else if (d->steps < 120)
            ++d->steps;
        if (d->steps > 13)
            dir |= pad;
        x = !!(dir & RIGHT) - !!(dir & LEFT);
        z = !!(dir & UP) - !!(dir & DOWN);
        if (!x && !z)
            return;
        if (d->steps > 30 && d->zoom < 2) {
            x *= 3;
            z *= 3;
        }
    } else {
        if (d->steps < 40)
            d->steps++;
        float speed = (d->zoom == 0 ? 6.f : d->zoom == 1 ? 3.3f : d->zoom == 2 ? 1.65f : .92f);
        speed *= clamp(d->steps / 19.f, .17f, 1);
        float a = clamp(dist(x, z), .1f, 1);
        x *= speed * a;
        z *= speed * a;
    }
    atlasPoint(g, d->cursor.x + x, d->cursor.z + z);
}

#if defined(__APPLE__)
// The touch inspector can land between the original 64-metre steps.
// Project onto the polyline, which can turn many times between stops.
static void followTrace(Game *g, float x, float z) {
    MapDesk *d = &g->desk;
    if (d->lastStop <= 0 || d->distance <= 0) return;
    Point a = {g->p.x,g->p.z};
    float travelled = 0, best = INFINITY, along = 0;
    for (int i=d->trial.next; i<d->trial.count; ++i) {
        Point b = d->trial.bends[i];
        float dx=b.x-a.x, dz=b.z-a.z, length2=dx*dx+dz*dz;
        if (length2 > 0) {
            float t=clamp(((x-a.x)*dx+(z-a.z)*dz)/length2,0,1);
            float gapX=a.x+t*dx-x, gapZ=a.z+t*dz-z;
            float gap=gapX*gapX+gapZ*gapZ, length=sqrtf(length2);
            if (gap < best) {
                best=gap;
                along=travelled+t*length;
            }
            travelled+=length;
        }
        a=b;
    }
    d->stop = d->lastStop*clamp(along/d->distance,0,1);
}
#endif

void atlasPoint(Game *g, float x, float z) {
#if defined(__APPLE__)
    if (g->desk.mode == TRACE_PATH && isfinite(x) && isfinite(z)) {
        followTrace(g,x,z);
        return;
    }
#endif
    if (g->desk.mode != MOVE_CURSOR || !isfinite(x) || !isfinite(z)) return;
    float half = COUNTRY_SIDE * FIELD_CELL;
    g->desk.cursor.x = clamp(x, -half, EAST_END * FIELD_CELL);
    g->desk.cursor.z = clamp(z, SOUTH_ORIGIN, HEART_Z + COUNTRY_SIDE * FIELD_CELL);
    locateCursor(g);
}

void atlasFlag(Game *g, int slot) {
    if ((unsigned)slot >= MAP_FLAGS || g->desk.moving >= 0) return;
    if (g->desk.mode == LIST_FLAGS) browse(g, slot);
    else if (g->desk.mode == SET_FLAG) g->desk.slot = slot;
}

void atlasInput(Game *g, Cmd c) {
    MapDesk *d = &g->desk;
    Save *p = &g->p;
    unsigned h = c.hit;
    int k = d->slot;
    int delta = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (d->mode == PLACE_LIST) {
        stopInput(g, h);
        return;
    }
    if (d->mode == TRACE_PATH) {
        if (h & (B | SPRINT)) {
            d->zoom = d->oldZoom;
            d->mode = d->beforeTrace;
        } else if (h & UP)
            d->stop = 0;
        else if (h & DOWN)
            d->stop = d->lastStop;
        else if (h & LEFT && d->stop > 0)
#if defined(__APPLE__)
            d->stop = ceilf(d->stop)-1;
        else if (h & RIGHT && d->stop < d->lastStop)
            d->stop = floorf(d->stop)+1;
#else
            d->stop--;
        else if (h & RIGHT && d->stop < d->lastStop)
            d->stop++;
#endif
        else if (h & L && d->zoom)
            d->zoom--;
        else if (h & R && d->zoom < 3)
            d->zoom++;
        return;
    }
    if ((h & SPRINT) && !(h & B) && canTrace(g)) {
        beginTrace(g);
        return;
    }
    if (d->mode == JOURNEY_MAP) {
        if (h & B) {
            d->mode = ATLAS_CLOSED;
            backToChapter(g);
        } else if (h & A) {
            d->mode = ATLAS_CLOSED;
            g->page = PLAY;
        } else if (h & SHOT) {
            atlasOpen(g);
        } else if (h & X) {
            d->mode = ATLAS_CLOSED;
            g->regionChart = true;
            g->chartPan = g->row = 0;
        }
        return;
    }
    if (h & B) {
        if (d->mode == MOVE_CURSOR && d->moving < 0)
            d->mode = ATLAS_CLOSED;
        else if (d->mode == ERASE_FLAG || (d->mode == MOVE_CURSOR && d->moving >= 0))
            browse(g, k);
        else if (d->mode == REPLACE_FLAG)
            d->mode = SET_FLAG;
        else {
            d->mode = MOVE_CURSOR;
            d->steps = 0;
            locateCursor(g);
        }
        return;
    }
    if (h & L)
        d->zoom = d->zoom > 0 ? d->zoom - 1 : 0;
    if (h & R)
        d->zoom = d->zoom < 3 ? d->zoom + 1 : 3;
    if (d->mode == BELL_ROUTE) {
        if (h & A)
            choose(g, HOME_BELL, false);
        return;
    }
    if (d->mode == ERASE_FLAG) {
        if (h & A) {
            p->flagsOnMap[k] = (MapFlag){0};
            if (flagIndex(g) == k)
                g->pin = 0;
            g->save = 1;
            browse(g, k);
        }
        return;
    }
    if (d->mode == REPLACE_FLAG) {
        if (h & A)
            choose(g, k, true);
        return;
    }
    if (d->mode == LIST_FLAGS) {
        if (delta)
            browse(g, (k + MAP_FLAGS + delta) % MAP_FLAGS);
        else if (h & SHOT) {
            d->mode = MOVE_CURSOR;
            locateCursor(g);
        } else if ((h & Y) && p->flagsOnMap[k].set)
            d->mode = ERASE_FLAG;
        else if (h & X || ((h & A) && !p->flagsOnMap[k].set)) {
            d->mode = MOVE_CURSOR;
            d->moving = k;
            d->steps = 0;
            locateCursor(g);
        } else if (h & A)
            choose(g, k, false);
        return;
    }
    if (d->mode == SET_FLAG) {
        if (delta && d->moving < 0)
            d->slot = (k + MAP_FLAGS + delta) % MAP_FLAGS;
        else if (h & A) {
            if (p->flagsOnMap[k].set && d->moving < 0)
                d->mode = REPLACE_FLAG;
            else
                choose(g, k, true);
        }
        return;
    }
    if ((h & SHOT) && d->moving < 0) {
        int start = flagIndex(g);
        if (start < 0 || start >= MAP_FLAGS) {
            start = 0;
            for (int i = 0; i < MAP_FLAGS; i++)
                if (p->flagsOnMap[i].set) {
                    start = i;
                    break;
                }
        }
        browse(g, start);
    } else if ((h & Y) && d->moving < 0) {
        d->mode = BELL_ROUTE;
        preview(g, flagPoint(p, HOME_BELL));
    } else if (h & X) {
        d->cursor = (Point){p->x, p->z};
        d->steps = 0;
        locateCursor(g);
    } else if (h & A) {
        int on = d->touching;
        if (d->moving < 0 && on >= 0)
            browse(g, on);
        else if (!d->clear || (on >= 0 && on != d->moving)) {
            g->sound = UI;
        } else {
            d->mode = SET_FLAG;
            d->slot = d->moving >= 0 ? d->moving : firstFree(p);
            preview(g, d->proposed);
        }
    } else
        moveCursor(g, c);
}
