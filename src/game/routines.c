#include "conversations.h"

// The first ten sites are also Brindlewick's actor indices. Locations in
// the schedule are static. Each simulation owns its residents' progress.
typedef struct {
    int tick;
    Point at;
    float yaw;
    const char *caption;
    bool moving, home;
    unsigned char activity;
} Stop;
typedef struct {
    int start, count;
} Plan;
#include "routines.inc"

const char *stationName(const Game *g, int id) {
    static const char *const work[STRANGER + 1] = {
        [KEEPER] = "By the bell",   [INNKEEPER] = "The Copper Kettle",
        [SAGE] = "Clockmaker hill", [HEALER] = "Pear tree yard",
        [TRADER] = "Market cross",  [STRANGER] = "Veil's hollow"};
    if (id == HOBB)
        return "South wagon";
    if (id == IRIS_WAIN)
        return g->p.partnership         ? "At the counter"
               : (g->p.amber & IN_YARD) ? "Mending the wagon"
                                        : "Under the west road";
    if (id == BROCK)
        return "By the road table";
    if (id == DOT)
        return "Filling the lamps";
    if (id == SEDGE)
        return "Mending a hull";
    if (id == POLLARD)
        return "At the soup boat";
    if (id == EDA || id == JORY || id == BESS || id == KIT || id == TANSY || id == JOSS)
        return g->folk[actorIndex(id)].station;
    if ((unsigned)id > STRANGER)
        return NULL;
    return g->folk[id].station ? g->folk[id].station : work[id];
}

bool onDuty(const Game *g, int id) {
    return (unsigned)id > STRANGER || !g->folk[id].away;
}

static const Stop *findStop(Plan plan, int time) {
    int lo = plan.start, hi = lo + plan.count;
    while (hi - lo > 1) {
        int mid = lo + (hi - lo) / 2;
        if (stops[mid].tick <= time)
            lo = mid;
        else
            hi = mid;
    }
    return stops + lo;
}

static Point pointAt(const Stop *a, int time) {
    if (!a->moving)
        return a->at;
    const Stop *b = a + 1;
    float f = (float)(time - a->tick) / (b->tick - a->tick);
    return (Point){a->at.x + f * (b->at.x - a->at.x), a->at.z + f * (b->at.z - a->at.z)};
}

static float range(const Save *p, Point at) {
    float x = p->x - at.x, z = p->z - at.z;
    return x * x + z * z;
}

// A resident can be late because the player held a conversation, and
// saves only store the clock. At reload (or after a wait) the scheduled
// destination may be occupied by the traveler. Let the resident arrive
// a few steps late on the same path. No player displacement or new save
// field. A seated stop can span hours, so step across it in one go.
static int arrivalTime(Plan plan, const Save *p, int now) {
    int at = now;
    for (int i = 0; i < plan.count + 64; ++i) {
        const Stop *s = findStop(plan, at);
        if (s->moving && range(p, pointAt(s, at)) >= 1.08f * 1.08f)
            return at;
        int earlier = s->moving && at - s->tick >= 6 ? at - 6 : s->tick - 1;
        at = earlier < 0 ? DAY_TICKS - 1 : earlier;
    }
    return now;
}

void walkResident(Neighbor *n, int id, Point pt, bool remote) {
    float step = remote ? 0 : dist(pt.x - n->at.x, pt.z - n->at.z);
    // Distance in the walker's bind space. The destination, clock and
    // interaction radius always use physical metres.
    step /= actorHeight(id);
    n->speed = step / DT;
    n->moving = step > .0001f;
    n->stride = remote ? 0 : n->stride + clamp(n->speed * .176f - n->stride, -.076f, .081f);
    if (n->moving) {
        WalkCycle cycle = walkCycle(n->speed, n->stride, 0, 1);
        n->walk = fmodf(n->walk + step * 2 * PI / fmaxf(.04f, cycle.distance), 2 * PI);
    }
    n->at = pt;
}

void routine(Game *g, int id, Neighbor *n, bool place, float direction) {
    Plan plan = plans[id];
    if (!plan.count)
        return;
    const Save *p = &g->p;
    int now = p->clock;
    if (id == INNKEEPER || id == PIP) {
        // A late walker finishes yesterday's route even through a sunrise.
        // The compiled alternatives have an identical working day.
        if (place || !n->station || n->moment < 12 * 60 * MINUTE_TICKS)
            n->sheltered = supperShower(p);
        if (n->sheltered)
            plan = porch[id];
    }
    const Stop *stop = findStop(plan, now);
    Point pt = pointAt(stop, now);
    if (place && range(p, pt) < (p->riding ? .82f * .82f : .65f * .65f)) {
        now = arrivalTime(plan, p, now);
        stop = findStop(plan, now);
        pt = pointAt(stop, now);
    }
    bool remote = place || !n->station || (range(p, n->at) > 40 * 40 && range(p, pt) > 40 * 40);
    if (!remote) {
        // Absorb late arrivals by shortening a rest, never by skipping a
        // corner or walking faster. Pause in conversational range.
        const Stop *last = findStop(plan, n->moment);
        if (last != stop || last->moving) {
            int next = (n->moment + 1) % DAY_TICKS;
            // If a visitor held us through the *whole* next rest, it
            // cannot catch up by matching 'stop'. Drop just that wait.
            // The first point of the next walk is the same place. At
            // daybreak both plans start and finish at the home station.
            if (!last->moving)
                next = last + 1 < stops + plan.start + plan.count ? last[1].tick : 0;
            // Hold the whole interaction radius while the player turns.
            if (g->y < 1.92f && range(p, n->at) < TALK_RANGE * TALK_RANGE &&
                (last->moving || findStop(plan, next)->moving) && visibleSite(g, p->x, p->z, id))
                next = n->moment;
            if (now != next) {
                now = next;
                stop = findStop(plan, now);
                pt = pointAt(stop, now);
            }
        }
    }
    walkResident(n, id, pt, remote);
    n->moment = now;
    // An interrupted walker can stand still between two stations. Do not
    // advertise the destination as their location before they get there.
    n->station = stop->moving ? "On the move" : stop->caption;
    n->heading = stop->home ? direction : stop->yaw;
    n->away = !stop->home;
    n->activity = stop->activity;
    if (remote) {
        n->facing = n->heading;
        n->nearby = false;
        n->welcome = 0;
        n->attention = n->glance = 0;
    }
}

const Task *findResident(int id) {
    static const Task visits[] = {{0, KEEPER, "Find Orrin"},   {0, SMITH, "Find Talla"},
                                  {0, INNKEEPER, "Find Marn"}, {0, TRADER, "Find Vico"},
                                  {0, SHEPHERD, "Find Len"},   {0, PIP, "Find Pip"},
                                  {0, SAGE, "Find Una"},       {0, GUARD, "Find Fen"},
                                  {0, HEALER, "Find Ivi"},     {0, STRANGER, "Find Veil"}};
    _Static_assert(COUNT(visits) == STRANGER + 1, "Add a name for each villager");
    static const Task remote[] = {
        {0, AMA, "Find Ama"},        {0, ORLA, "Find Orla"},   {0, NIM, "Find Nim"},
        {0, YARA, "Find Yara"},      {0, EDA, "Find Eda"},     {0, JORY, "Find Jory"},
        {0, BESS, "Find Bess"},      {0, KIT, "Find Kit"},     {0, HOBB, "Find Hobb"},
        {0, IRIS_WAIN, "Find Iris"}, {0, TANSY, "Find Tansy"}, {0, JOSS, "Find Joss"},
        {0, BROCK, "Find Brock"},    {0, DOT, "Find Dot"},
        {0, SEDGE, "Find Sedge"},    {0, POLLARD, "Find Pollard"}};
    for (int i = 0; i < COUNT(remote); i++)
        if (remote[i].site == id)
            return remote + i;
    return (unsigned)id <= STRANGER ? visits + id : NULL;
}

static int villageCount(const Save *p) {
    // Keep Veil's hollow secret until the first visit.
    for (int i = 0; i < nlandmarks; ++i)
        if (landmarks[i].site == STRANGER && visibleMark(p, i))
            return STRANGER + 1;
    return STRANGER;
}

// Map rows are not site IDs. Veil's hidden row can appear between
// visits to the same field worker. The pin keeps the original site.
int townSize(const Save *p) {
    return villageCount(p) + 2 + metBefore(p, BESS) + metBefore(p, KIT) + !!p->amber +
           !!(p->amber & IN_YARD);
}
int residentAt(const Save *p, int row) {
    int n = villageCount(p);
    if (row < n + 2)
        return row < n ? row : row == n ? EDA : JORY;
    row -= n + 2;
    if (metBefore(p, BESS) && row-- == 0)
        return BESS;
    if (metBefore(p, KIT) && row-- == 0)
        return KIT;
    return row == 0 ? HOBB : IRIS_WAIN;
}
int residentRow(const Save *p, int site) {
    for (int i = 0; i < townSize(p); ++i)
        if (residentAt(p, i) == site)
            return i;
    return 0;
}

int visitingSite(const Game *g) {
    if (g->pin <= nlandmarks)
        return -1;
    int id = g->pin - nlandmarks - 1;
    return actorIndex(id) >= 0 ? id : -1;
}

// The Counting House has three disconnected landings. Route visitors
// via the return ferry before sending them across the central square.
const Task *visitGoal(const Save *p, int id) {
    if (p->area == LEDGER) {
        const Task *back = ledgerGoal(p, Q_QUILT);
        return id == NIM && back->site == TIDE_STAIR ? findResident(id) : back;
    }
    if (p->area == BRIAR)
        return roadTo(BRIAR, FIELD);
    if (p->area == THORNWILD)
        return roadTo(THORNWILD, FIELD);
    if (p->area == SNOW_FAIR || p->area == SHED_ROOM)
        return roadTo(p->area, HOME);
    if (p->area == GULLY || p->area == OSIER_TOWN || hollowOf(p->area) >= 0)
        return roadTo(p->area, FIELD);
    if ((p->area == ROADHOUSE || p->area == INN_CELLAR) && sites[id].area != p->area)
        return roadTo(p->area, FIELD);
    if (p->area == THORN_COURT)
        return roadTo(THORN_COURT, FIELD);
    if ((houseOf(p->area) >= 0 || callOf(p->area) >= 0 || ownRoom(p->area)) && sites[id].area != p->area)
        return roadTo(p->area, FIELD);
    if (atTable(p) && (id == QUILL || id == BETTANY)) { // Gone in with the others
        static const Task standing[] = {{0, QUILL_STAND, "Find Quill"}, {0, BETTANY_STAND, "Find Bettany"}};
        return p->area == ROUND_ROOM ? standing + (id == BETTANY) : roadTo(p->area, ROUND_ROOM);
    }
    if (p->area >= EMBERFALL && p->area <= BAD_WINTER && sites[id].area != p->area)
        return roadTo(p->area, sites[id].area >= EMBERFALL ? sites[id].area : FIELD);
    // Out through the fort first, whoever it is and however they are found.
    if (p->area == MARCH && sites[id].area != MARCH)
        return roadTo(MARCH, FIELD);
    if (p->area == OWLHOLD && sites[id].area != OWLHOLD && sites[id].area != MARCH)
        return holdTask(p, Q_BELL);
    if (id == NIM) {
        static const Task door = {0, TIDE_DOOR, "Under the falls"};
        return p->area == BELLWATER ? &door : roadTo(p->area, BELLWATER);
    }
    if (id == SEDGE || id == POLLARD) {
        static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
        static const Task east = {0, MARCH_DOOR, "Through the east doors"};
        if (p->area == MARCH)
            return findResident(id);
        return p->area == OWLHOLD     ? &east
               : p->area == BELLBOUGH ? &fort
                                      : roadTo(p->area, BELLBOUGH);
    }
    if (id == BROCK || id == DOT) {
        // Everyone else in the forest lives outside the wardens' door.
        static const Task door = {0, HOLD_DOOR, "East to Owlhold"};
        if (p->area == BELLBOUGH)
            return &door;
        if (p->area != OWLHOLD)
            return roadTo(p->area, BELLBOUGH);
    }
    return sites[id].area == p->area ? findResident(id) : roadTo(p->area, sites[id].area);
}
