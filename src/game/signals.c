#include "game.h"

// Fen's old patrol taught the three road vanes to repeat the last
// message they heard. Give each a permanent bit independent of order.
const Signal signals[SIGNALS] = {
    {FIELD, 1, {-30, 12}, {-11.6f, 16.9f}, "A small voice sings   /   I see the river!"},
    {WINDMERE, 2, {8, 26}, {-10.2f, 15.5f}, "A breathless cry   /   Wait by the mill!"},
    {BELLWATER, 4, {-10, 49}, {9.3f, 54.2f}, "A high laugh   /   I'm nearly home!"}};

static const Chapter trail[] = {
    {1,
     {0, SIGNAL_TARGET, "Find the west road sun"},
     "Three brass birds used to call lost children out of the fog. Find a sun set into each road. "
     "A blue arrow can wake the voices inside.",
     "Walk west from Brindlewick toward Windmere. Stand in the gold sun. Face the bird near the "
     "river. Hold L1 and R2. Release R2 when the bar fills."},
    {2,
     {0, SIGNAL_TARGET, "Find the orchard sun"},
     "Somebody scratched a name into the windmill vane. It belongs to Fen's little sister. Her "
     "brother used to race her to the mill.",
     "West in Windmere, take the orchard path north to the honey. Look back toward the mill from "
     "the golden sun. Hold L1 and R2. Release R2 when the bar fills."},
    {4,
     {0, SIGNAL_TARGET, "Find the waterfall sun"},
     "In Bellwater, a brass bird watches over the falls. Fen says his sister rang it every evening "
     "to let him know she was on her way.",
     "East in Bellwater, follow the west bank north. Stand on the gold sun below the falls. Aim "
     "across the river. Hold L1 and R2. Release R2 when the bar fills."},
    {0,
     {0, -1, "The three birds sing"},
     "Children stop on the road to listen. Fen knows every voice. Three blue feathers settle on "
     "your bow. Its new name is Kingfisher.",
     "Full draws now strike two foes in a line. Try the new bow at High Watch, east of "
     "Brindlewick. The birds still ring for practice."},
    {1,
     {0, SMITH, "Get a bow from Talla"},
     "Fen's patrol made three talking birds of brass and glass. Their little clocks stopped when "
     "the fog lifted. Talla knows how to wind them.",
     "Ask Talla at the forge east of the bell for a bow. She always has one to spare."}};

const Signal *signalAt(int area) {
    for (int i = 0; i < SIGNALS; i++)
        if (signals[i].area == area)
            return signals + i;
    return NULL;
}
static bool inside(const Signal *s, float x, float z) {
    return s && dist(x - s->disk.x, z - s->disk.z) <= DISK_RADIUS;
}
const Signal *onDisk(const Save *p) {
    const Signal *s = signalAt(p->area);
    return inside(s, p->x, p->z) ? s : NULL;
}
static int nextSignal(const Save *p) {
    int first = SIGNALS;
    for (int i = 0; i < SIGNALS; i++) {
        const Signal *s = signals + i;
        if (p->signals & s->bit)
            continue;
        if (s->area == p->area)
            return i;
        if (first == SIGNALS)
            first = i;
    }
    return first;
}
const Chapter *signalChapter(const Save *p) {
    return trail + (p->flags & ARMED ? nextSignal(p) : SIGNALS + 1);
}
const Task *signalTask(const Save *p) {
    const Chapter *c = signalChapter(p);
    if (!(p->flags & ARMED))
        return p->area == FIELD ? &c->task : roadTo(p->area, FIELD);
    int i = nextSignal(p);
    if (i == SIGNALS)
        return &c->task;
    if (signals[i].area != p->area)
        return roadTo(p->area, signals[i].area);
    if (onDisk(p)) {
        static const Task shot = {0, SIGNAL_TARGET, "Ring the brass bird"};
        static const Task dismount = {0, SIGNAL_TARGET, "B   Dismount to shoot"};
        return p->riding ? &dismount : &shot;
    }
    return &c->task;
}
bool validSignals(const Save *p) {
    if (!p->signals)
        return true;
    int count = 0;
    for (int i = 0; i < SIGNALS; i++)
        count += !!(p->signals & signals[i].bit);
    return (p->flags & ARMED) && p->archery >= count * 5;
}
const char *gearName(const Save *p, int id) {
    if (id == SWORD && longReady(p))
        return "Longwatch";
    if (holds(p, id))
        return armTrails[armOf(id)].name;
    if (id == BOW && p->signals != KINGFISHER && bowLimb(p) != ASH_BOW)
        return bowLimb(p) == HORN_BOW ? "Horn bow" : "Willow bow";
    return id == BOW && p->signals == KINGFISHER ? "Kingfisher" : weapon(id)->name;
}

// What the other one of the pair is called
const char *pairName(const Save *p, int id) {
    Save other = *p;
    swapArm(&other, id);
    return gearName(&other, id);
}

// This is a shooting lane, not a new kind of enemy. A road vane is
// eligible only from its own disk, and never through cover.
const Signal *signalAim(const Game *g) {
    const Save *p = &g->p;
    const Signal *s = onDisk(p);
    if (!s || !g->opt.assist || p->riding)
        return NULL;
    float dx = s->vane.x - p->x, dz = s->vane.z - p->z;
    float facing = dx * sinf(p->yaw) + dz * cosf(p->yaw);
    return facing > .93f * dist(dx, dz) && missileLine(p->area, p->x, p->z, s->vane.x, s->vane.z)
               ? s
               : NULL;
}
bool signalHit(Game *g, const Missile *b) {
    Save *p = &g->p;
    const Signal *s = signalAt(p->area);
    if (!s || b->owner >= 0 || b->weapon != BOW || !b->charged || !(p->flags & ARMED) ||
        !inside(s, b->origin.x, b->origin.z) || dist(b->x - s->vane.x, b->z - s->vane.z) > VANE_RADIUS ||
        !missileLine(p->area, b->x, b->z, s->vane.x, s->vane.z))
        return false;
    g->fight.newBow = false;
    if (!(p->signals & s->bit)) {
        p->signals |= s->bit;
        g->fight.newBow = p->signals == KINGFISHER;
        train(g, ARCHERY, 5);
        gainExperience(p, 10);
        g->save = 1;
    }
    g->sound = BELL;
    g->fight.ring = REPLY_TICKS;
    impact(g, s->vane.x, s->vane.z, 1.46f, 0xffde78, 3);
    impact(g, s->vane.x, s->vane.z, 1.01f, 0x66f6ff, 2);
    note(g, s->reply);
    return true;
}
