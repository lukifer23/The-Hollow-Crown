#include "game.h"

// Rays use four cardinal directions. A mirror is either / or \ in plan.
// A repeat of the same incoming ray cannot reveal a new receiver.
bool tilted(int mask, int site) {
    return site >= MIRROR_A && site <= MIRROR_E && ((mask ^ 20) & (1 << (site - MIRROR_A)));
}

LightPath traceLight(int mask) {
    static const int dx[] = {1, 0, -1, 0}, dz[] = {0, 1, 0, -1};
    LightPath b = {.count = 1, .target = MIRROR_A, .points = {{-10, -6}}};
    int dir = 0;
    unsigned seen = 0;
    while (b.count < COUNT(b.points)) {
        Point last = b.points[b.count - 1];
        int near = -1;
        float step = dx[dir] ? 10.78f - dx[dir] * last.x : 13.66f - dz[dir] * last.z;
        for (int i = MIRROR_A; i <= MIRROR_E; i++) {
            const Site *s = sites + i;
            float x = s->x - last.x, z = s->z - last.z;
            float d = x * dx[dir] + z * dz[dir];
            if (x * dz[dir] == z * dx[dir] && d > 0 && d < step) {
                step = d;
                near = i;
            }
        }
        if (near < 0 && dir == 1 && !last.x) {
            b.lit = true;
            b.target = LENS;
            step = sites[LENS].z - last.z;
        }
        b.points[b.count++] = (Point){last.x + step * dx[dir], last.z + step * dz[dir]};
        if (near < 0)
            break;
        b.target = near;
        unsigned bit = 1u << ((near - MIRROR_A) * 4 + dir);
        if (seen & bit)
            break;
        seen |= bit;
        dir = tilted(mask, near) ? dir ^ 1 : 3 - dir;
    }
    return b;
}

// Clockwise path from the south bank. Each verse repeats three symbols.
// Already sung stones are safe to retrace, even after leaving the tower.
static const int current[RILL_COUNT] = {1, 2, 5, 4, 3, 6, 9, 10, 13};
int stoneNumber(int tile) {
    for (int j = 0; j < RILL_COUNT; j++)
        if (current[j] == tile)
            return j;
    return -1;
}
Point stoneAt(int index) {
    int tile = current[(unsigned)index < RILL_COUNT ? index : 0];
    return (Point){3 * (tile % 3 - 1), 3 * (tile / 3 - 2)};
}
void walkRill(Game *g) {
    Save *p = &g->p;
    if (p->steps >= RILL_COUNT || g->y > 0)
        return;
    int x = (int)floorf((p->x + 4.5f) / 3.f), z = (int)floorf((p->z + 7.5f) / 3.f);
    int tile = (unsigned)x < 3 && (unsigned)z < 5 ? 3 * z + x : -1;
    if (tile == g->tile)
        return;
    g->tile = tile;
    if (tile < 0)
        return;
    int step = stoneNumber(tile);
    if (step == p->steps) {
        ++p->steps;
        g->sound = p->steps % 3 == 0 ? BELL : CHIME;
        g->save = 1;
        g->notice = 0;
        if (p->steps == RILL_COUNT)
            note(g, "Water runs to the wheel!");
    } else if (step < 0 || step > p->steps) {
        g->sound = SPLASH;
        note(g, "A quiet stone. Follow the song.");
    }
}
bool cradleOpen(const Save *p) {
    // A pre-expansion save may already have started the old clock.
    return p->seals == BOTH_KEYS || p->puzzle > 0 || (p->flags & BOSS);
}
static void returnWell(Game *g, bool east) {
    enter(g, HUSH, east ? 6.89f : -6.89f, 0);
    g->face = g->p.yaw = east ? -.64f : .64f;
    note(g, "The Hush Below");
}

const char *below(Game *g, int i) {
    Save *p = &g->p;
    switch (i) {
    case HUSH_UP:
        enter(g, FIELD, 8, 62);
        break;
    case WATER_WAY:
        enter(g, RILL, 0, -10.58f);
        g->pitch = .4f;
        note(g, "Singing Rill");
        break;
    case LIGHT_WAY:
        enter(g, ARCHIVE, 0, -9.78f);
        note(g, "Lantern Archive");
        break;
    case ARCHIVE_BACK:
    case RILL_BACK:
        returnWell(g, i == ARCHIVE_BACK);
        break;
    case SEAL:
        if (!cradleOpen(p))
            return p->seals == RIVER_KEY
                       ? "The right lock waits for a beam of sun. Find the lamp in the east wing."
                   : p->seals == LIGHT_KEY
                       ? "The left lock needs water from the west wing. Listen to the stones."
                       : "Two locks. A blue wave on the left, an amber sun on the right. Both "
                         "dark.";
        enter(g, VAULT, 0, -10);
        note(g, "Cradle Hall");
        break;
    case WELL:
        if (cradleOpen(p))
            return "Three notes ring out. The door at the north end of the hall swings open.";
        return sites[i].line;
    case VALVE:
        if (p->seals & RIVER_KEY) {
            returnWell(g, false);
            break;
        }
        if (p->steps < RILL_COUNT)
            return "The wheel is dry. From the south bank, walk the moon, star and sun. Three "
                   "times. Your footsteps carry the water.";
        p->seals |= RIVER_KEY;
        g->sound = BELL;
        g->save = 1;
        train(g, EXPLORING, 5);
        return "A river tumbles into the well. The blue lock is shining! Turn the wheel again to "
               "ride the current back.";
    case LENS:
        if (p->seals & LIGHT_KEY) {
            returnWell(g, true);
            break;
        }
        if (!traceLight(p->mirrors).lit)
            return "Dust lies on the lens. Turn the mirrors so the light reaches this end of the "
                   "room. Start by the west wall.";
        p->seals |= LIGHT_KEY;
        g->sound = BELL;
        g->save = 1;
        train(g, EXPLORING, 5);
        return "Sunlight pours through the lens. The amber lock glows! Touch the lens again to "
               "follow the light to the well.";
    case MEMORY:
    case TALLY: {
        int bit = i == MEMORY ? 1 : 2;
        if (!(p->histories & bit)) {
            p->histories |= bit;
            train(g, EXPLORING, 5);
            g->save = 1;
        }
        return sites[i].line;
    }
    default:
        if (i >= MIRROR_A && i <= MIRROR_E) {
            if (p->seals & LIGHT_KEY) {
                note(g, "The mirrors face the waking sun");
                break;
            }
            p->mirrors ^= 1 << (i - MIRROR_A);
            LightPath b = traceLight(p->mirrors);
            if (b.lit)
                note(g, "The lens is ready!");
            else
                g->notice = 0;
            g->save = 1;
            g->sound = b.lit ? BELL : CHIME;
        }
    }
    return NULL;
}

const Task *hushGoal(const Game *g, int quest) {
    static const Task path[] = {{0, HUSH_UP, "Climb to daylight"},
                                {0, WATER_WAY, "Find the water lock"},
                                {0, LIGHT_WAY, "Find the amber lock"},
                                {0, SEAL, "Enter Cradle Hall"},
                                {0, -5, "Walk the stones"},
                                {0, VALVE, "Turn the tide wheel"},
                                {0, VALVE, "Ride back to the well"},
                                {0, LENS, "Follow the light back"},
                                {0, LENS, "Wake the amber lens"},
                                {0, -6, "Turn the mirrors"},
                                {0, RILL_BACK, "Return to the well"},
                                {0, ARCHIVE_BACK, "Return to the well"}};
    const Save *p = &g->p;
    if (quest || p->flags & HATCH)
        return &path[p->area == HUSH ? 0 : p->area == RILL ? 10 : 11];
    if (p->area == HUSH && cradleOpen(p) && !p->weapon && !(p->flags & BOSS)) {
        static const Task equip = {0, HUSH_UP, "Climb up for weapons"};
        return &equip;
    }
    if (p->area == HUSH)
        return &path[cradleOpen(p) ? 3 : p->seals & RIVER_KEY ? 2 : 1];
    if (p->area == RILL)
        return &path[p->seals & RIVER_KEY ? 6 : p->steps == RILL_COUNT ? 5 : 4];
    return &path[p->seals & LIGHT_KEY ? 7 : traceLight(p->mirrors).lit ? 8 : 9];
}

const char *hushHint(const Game *g) {
    const Save *p = &g->p;
    if (p->area == RILL) {
        if (p->seals & RIVER_KEY)
            return "Use the wheel at the north end again for a shortcut back to the well.";
        return p->steps == RILL_COUNT
                   ? "Turn the wheel on the far bank. It will open the blue lock."
                   : "Start in the middle. Move right, up, left twice, up twice, right, then up. "
                     "You can walk back over lit stones.";
    }
    if (p->area == ARCHIVE) {
        if (p->seals & LIGHT_KEY)
            return "Touch the lens at the north end again to travel back to the well.";
        return "Start at the lamp. Point the light north, east, south, west, then north. Check the "
               "map for the beam.";
    }
    if (cradleOpen(p)) {
        if (p->flags & BOSS)
            return "The keeper has fallen quiet. Through the north door, listen for a voice at the far end of the hall.";
        if (!p->weapon)
            return "The gate will stay open. Climb the south stairs and ask Talla in Brindlewick for weapons. Look for the red coat.";
        return "The north gate stands open. Go past the well to Cradle Hall.";
    }
    if (p->seals & RIVER_KEY)
        return "Water is flowing. Take the east door at the well and bring a beam of light to the lens.";
    if (p->seals & LIGHT_KEY)
        return "The light is shining. Take the west door at the well and walk the stones to wake the wheel.";
    return "The west door leads to a water wheel. The east one leads to mirrors. Light both locks "
           "in any order.";
}
