#include "game.h"

int weight(const Save *p, int side) {
    return 1 + ((p->weights >> (2 * side)) & 3);
}
bool dock(int id) {
    return id >= WEST_DOCK && id <= SKY_DOCK;
}
Point landing(int id) {
    const Site *s = &sites[id + (id < IRON_DOCK ? 3 : -3)];
    return (Point){s->x, s->z};
}

static const Chapter count[] = {
    {1,
     {0, NIM, "Meet Nim in the square"},
     "Behind the waterfall a city turns like the inside of a clock. One small figure still keeps "
     "watch.",
     "Walk out on the stone landing below the falls. Inside, the counter with the bright headlamp "
     "waits by the central dial."},
    {2,
     {0, WEST_BELL, "Set the iron bell"},
     "The city borrowed five hours of sunlight. The glass bell took one more hour than iron. How "
     "many did each borrow?",
     "Use the west ferry. Set iron to two weights. Each press of A adds one. Four goes back to "
     "one."},
    {4,
     {0, EAST_BELL, "Set the glass bell"},
     "Five hours in all. The glass bell borrowed one more hour than the iron bell.",
     "Use the east ferry to set glass to three weights. Take the ferry back to the square."},
    {8,
     {0, COUNTER, "Weigh the hours"},
     "Two iron weights. Three glass weights. The city trembles. It's time to settle a very old "
     "debt.",
     "Use the round dial in the middle of the square."},
    {16,
     {0, DIADEM, "Find the hollow band"},
     "Behind five windows, five small fires. Each a piece of the light that held back the "
     "mountain.",
     "Use the north ferry. The last counter kept something for you in the tall tower."},
    {0,
     {0, TIDE_STAIR, "Return to Bellwater"},
     "The first crown was a circle of people. Each kept one piece of the dawn. The last emperor "
     "made them into a prison.",
     "Take the ferry back to the square. Ask Nim about the five lights, then follow the south "
     "walkway to the door."}};
const Chapter *ledgerChapter(const Save *p) {
    if (!(p->mill & COUNTED))
        return riverChapter(p);
    if (!(p->ledger & MET_NIM))
        return count;
    // Either ferry can be the first one. Give a visitor who took the east
    // crossing the local problem before pointing at the return boat.
    if (p->area == LEDGER && p->x > 7 && weight(p, 1) != 3)
        return count + 2;
    if (weight(p, 0) != 2)
        return count + 1;
    if (weight(p, 1) != 3)
        return count + 2;
    if (!(p->ledger & WEIGHED))
        return count + 3;
    if (!(p->ledger & KEYSTONE))
        return count + 4;
    return count + 5;
}
const Task *ledgerGoal(const Save *p, int quest) {
    static const Task enterHouse = {0, TIDE_DOOR, "Enter the Counting House"};
    static const Task back = {0, TIDE_STAIR, "Return to Bellwater"};
    static const Task ferry[] = {
        {0, WEST_DOCK, "Ride the west ferry"},   {0, EAST_DOCK, "Ride the east ferry"},
        {0, NORTH_DOCK, "Ride the north ferry"}, {0, IRON_DOCK, "Back to the square"},
        {0, GLASS_DOCK, "Back to the square"},   {0, SKY_DOCK, "Back to the square"}};
    if (p->area != LEDGER) {
        static const Task done = {0, -1, "The crown is safe"};
        if (p->ledger & KEYSTONE)
            return &done;
        if (p->area != BELLWATER)
            return roadTo(p->area, BELLWATER);
        return (p->mill & COUNTED) ? &enterHouse : &riverChapter(p)->task;
    }
    const Task *seek = quest == Q_LEDGER ? &ledgerChapter(p)->task : &back;
    int island = p->x < -7 ? 1 : p->x > 7 ? 2 : p->z > 7 ? 3 : 0;
    int destination = seek->site == WEST_BELL   ? 1
                      : seek->site == EAST_BELL ? 2
                      : seek->site == DIADEM    ? 3
                                                : 0;
    if (island == destination)
        return seek;
    return island ? &ferry[island + 2] : &ferry[destination - 1];
}
const char *countHours(Game *g, int id) {
    Save *p = &g->p;
    if (id == TIDE_DOOR) {
        if (!(p->mill & REVERSED))
            return "Water pounds against the landing. An old miller's mark points downstream.";
        if (!(p->mill & COUNTED))
            return sites[id].line;
        int guest = visitingSite(g) == NIM || guidedTravel(g) ? g->pin : 0;
        if (!guest && !(p->ledger & KEYSTONE))
            leadQuest(g, Q_LEDGER);
        enter(g, LEDGER, 0, -9.74f);
        g->pin=guest;
        note(g, "The Counting House   /   Underdeep");
        return NULL;
    }
    if (id == TIDE_STAIR) {
        int guest = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
        if (!guest && (p->ledger & KEYSTONE) && p->tracked == Q_LEDGER && !completed(p, Q_BELL))
            trackQuest(g, Q_BELL);
        enter(g, BELLWATER, .02f, 58.28f);
        g->pin=guest;
        p->yaw = g->face = -PI * .5f;
        return NULL;
    }
    if (id == NIM) {
        if ((p->ledger & KEYSTONE) && p->firstFire && p->secondFire && (p->table & RANG_HOME))
            return "Two lights in five here. The other three are burning in their own valleys, where they "
                   "belong. I counted twice. At last the ledger adds up.";
        if ((p->ledger & KEYSTONE) && p->firstFire && p->secondFire)
            return "Two lights in five! My sister copied the third mark off an old ferry ticket. It says "
                   "Drowned March. One copper, dogs ride free.";
        if ((p->ledger & KEYSTONE) && p->secondFire)
            return "One light in five. That little leaf is Wick's. See the snowflake beside it? "
                   "There's a dragon in the White Spine who'd like to see you.";
        if ((p->ledger & KEYSTONE) && p->firstFire)
            return "Look at the snowflake on your crown. One light in five. My sister traced the "
                   "second to a tree so large a village grew inside it.";
        if (p->ledger & KEYSTONE)
            return "Five lights. One in the snow, one in the wood, one in the marsh, one in the "
                   "fire and one where the sea turns to glass.";
        if (p->ledger & WEIGHED)
            return "The emperor set every clock to midnight. We kept counting. Take the north "
                   "ferry and see what our city saved.";
        p->ledger |= MET_NIM;
        if (visitingSite(g) != NIM)
            trackQuest(g, Q_LEDGER);
        g->save = 1;
        if (weight(p, 0) == 2 && weight(p, 1) == 3)
            return "You've counted them already! Two iron. Three glass. Use the dial in the center "
                   "and I'll listen for the bells.";
        return sites[id].line;
    }
    if (dock(id)) {
        if (id == NORTH_DOCK && !(p->ledger & WEIGHED))
            return "The ferry sleeps. Five weights must strike the right hour.";
        g->boat = id;
        g->passage = landing(id);
        g->crossing = 0;
        g->notice = g->skillTimer = g->foundTimer = 0;
        g->sound = CHIME;
        g->page = FERRY;
        g->y = g->vy = 0;
        g->dodge = g->attack = 0;
        g->stride = 0;
        return NULL;
    }
    if (id == WEST_BELL || id == EAST_BELL) {
        if (p->ledger & WEIGHED)
            return "The bell rings day and night now. Listen closely. It almost sounds like "
                   "laughter.";
        int side = id == EAST_BELL;
        int shift = side * 2;
        p->weights = (p->weights & ~(3 << shift)) | ((weight(p, side) & 3) << shift);
        int k = weight(p, side);
        g->sound = TONE_LOW + k - 1;
        char line[64];
        snprintf(line, sizeof line, "%s   /   %d %s", side ? "Glass" : "Iron", k,
                 k == 1 ? "weight" : "weights");
        note(g, line);
        g->save = 1;
        return NULL;
    }
    if (id == COUNTER) {
        if (p->ledger & WEIGHED)
            return "The counter stops at the fifth hour. Somewhere high above you, a child sees "
                   "the sun.";
        if (!(p->ledger & MET_NIM))
            return "A scratch on the dial reads 'Ask Nim. Always ask Nim.'";
        if (weight(p, 0) + weight(p, 1) != 5)
            return "A little voice inside the dial calls for five hours. Iron and glass together "
                   "must weigh five.";
        if (weight(p, 1) != 3)
            return "The total is right. But glass must weigh exactly one more than iron.";
        p->ledger |= WEIGHED;
        gainExperience(p, 25);
        g->sound = BELL;
        g->save = 1;
        return "Five bells sound as one. In the city below, a thousand windows open. The north "
               "ferry comes to life.";
    }
    if (p->ledger & KEYSTONE)
        return sites[id].line;
    if (!(p->ledger & WEIGHED))
        return "There is no light here.";
    p->ledger |= KEYSTONE;
    earnedOutfit(g, GLASSBINDER);
    gainExperience(p, 30);
    g->sound = CHIME;
    g->save = 1;
    if (p->firstFire && p->secondFire)
        return "Rime's snowflake and Wick's leaf settle into the gold. Two windows shine. "
               "On the back, a tiny boat points to a bell beneath the water.";
    if (p->secondFire)
        return "Wick's fire slips into the crown. A green leaf opens in the gold. Beside it, "
               "a cold little window in the shape of a snowflake.";
    if (p->firstFire)
        return "A spark from Rime's hearth leaps into the crown. One snowflake shines. Four dark "
               "windows wait for their fires.";
    return "An empty crown, warm in your hands. Five lights dance above it. One falls like snow "
           "and points to the White Spine.";
}

// Rendering interpolates between docks. The durable character remains
// on solid ground even if the application stops halfway across.
void aboard(Game *g) {
    aboardAt(g, g->crossing);
}
void aboardAt(Game *g, float tick) {
    float t = clamp(tick / CROSSING_TICKS, 0, 1);
    t = t * t * (3 - 2 * t);
    float a = atan2f(g->passage.x - g->p.x, g->passage.z - g->p.z);
    g->p.x += (g->passage.x - g->p.x) * t;
    g->p.z += (g->passage.z - g->p.z) * t;
    g->face = g->p.yaw = a;
    g->pitch = .329f;
    g->y = .86f * sinf(t * PI);
    updateCamera(g, true);
}
void crossingStep(Game *g, Cmd c) {
    if (++g->crossing < CROSSING_TICKS && !(c.hit & (A | B)))
        return;
    float a = atan2f(g->passage.x - g->p.x, g->passage.z - g->p.z);
    g->p.x = g->passage.x;
    g->p.z = g->passage.z;
    g->p.yaw = g->face = a;
    g->pitch = .211f;
    g->sound = CHIME;
    g->target = nearest(g);
    g->page = PLAY;
    g->save = 1;
    g->crossing = 0;
    updateCamera(g, true);
}
