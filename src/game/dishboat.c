#include "game.h"

// One berth per stroke. Even berths are the landing and the three bends.
// Odd berths meet the guests, whose lids go up every fourth stroke.
int boatLid(const DishBoat *b, int port) {
    return (b->ready[port] + 4 - (b->steps & 3)) & 3;
}

static unsigned atLid(const DishBoat *b, int place, int tick) {
    int who = place / 2;
    return (place & 1) && (tick & 3) == b->ready[who] ? b->want & (1u << who) : 0;
}

bool boatHome(const DishBoat *b) {
    return b->place[b->steps] == 0 && b->cargo[b->steps] == b->want;
}

bool boatStep(DishBoat *b, int direction) {
    if (direction < -1 || direction > 1 || b->steps >= b->warm || boatHome(b))
        return false;
    int next = b->steps + 1;
    int at = (b->place[b->steps] + BERTHS + direction) % BERTHS;
    b->place[next] = at;
    b->cargo[next] = b->cargo[b->steps] | atLid(b, at, next);
    b->steps = next;
    b->hint = b->order = 0;
    b->beat = 0;
    return true;
}

// Give the next stroke, never a fixed sequence of answers. The first visit
// to a berth with the same dishes and beat always has at least as much heat
// left. At most eight berths x sixteen trays x four beats. Only on request.
int boatWay(const DishBoat *b, int *length) {
    typedef struct {
        unsigned char at, dishes, tick;
        signed char first;
    } Stop;
    Stop queue[BERTHS * 16 * 4];
    unsigned short seen[BERTHS][4] = {{0}};
    int head = 0, tail = 1, at = b->place[b->steps];
    unsigned cargo = b->cargo[b->steps];
    queue[0] = (Stop){at, cargo, b->steps, 0};
    seen[at][b->steps & 3] = 1u << cargo;
    while (head < tail) {
        Stop s = queue[head++];
        if (!s.at && s.dishes == b->want) {
            *length = s.tick - b->steps;
            return s.first;
        }
        if (s.tick >= b->warm)
            continue;
        int tick = s.tick + 1;
        // Prefer a short wait by the cook to going round in circles.
        static const int oar[] = {0, 1, -1};
        for (int i = 0; i < COUNT(oar); ++i) {
            int berth = (s.at + BERTHS + oar[i]) % BERTHS;
            unsigned tray = s.dishes | atLid(b, berth, tick);
            if (seen[berth][tick & 3] & (1u << tray))
                continue;
            seen[berth][tick & 3] |= 1u << tray;
            queue[tail++] = (Stop){berth, tray, tick, s.tick == b->steps ? oar[i] : s.first};
        }
    }
    *length = -1;
    return 0;
}

void setBoat(DishBoat *b, const Save *p, bool stew) {
    *b = (DishBoat){
        .ready = {1 + !!(p->tallrain & CAUGHT_ECHO), 2 + !!(p->sundrift & SUN_GARDEN),
                  !!(p->quay & NAME_OARS), (p->farstep & STRAPS_CUT) ? 0 : 3},
        .want = stew ? STEW_PORTS : BREAD_PORTS,
        .warm = COURSE_CAP,
    };
    boatWay(b, &b->par);
    b->warm = b->par + (stew ? 4 : 3);
}
