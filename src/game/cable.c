#include "game.h"

// The numbered mouths run right to left when viewed from the path. The three
// painted tubes, in rising height order, give the old keeper's address.
const char *const glassNames[3] = {"Rain", "Star", "Home"};
const float reedHeight[REEDS] = {6, 8.71f, 10.88f, 7.05f, 8.07f, 5.22f, 3.82f};
const int reedGlass[REEDS] = {-1, -1, 2, 1, -1, 0, -1};

bool lineStation(int mark) {
    return mark == HIGH_WINCH || mark == LAMP_HOUSE || mark == HUSH_CAVE;
}
bool wireReady(const Save *p) {
    return (p->line & WIRE_READY) == WIRE_READY;
}
bool validCable(const Save *p) {
    unsigned v = p->line;
    if (!v)
        return (p->tracked != Q_CABLE || hasLead(p, Q_CABLE));
    if ((v & ~WIRE_ALL) || !(v & WIRE_BOOK))
        return false;
    if ((v & WIRE_BRAKE) && !seenPlace(p, HIGH_WINCH))
        return false;
    if ((v & GLASS_WORDS) && !seenPlace(p, HUSH_CAVE))
        return false;
    if ((v & WIRE_LIGHT) && ((v & GLASS_WORDS) != GLASS_WORDS || !seenPlace(p, LAMP_HOUSE)))
        return false;
    if ((v & WIRE_LETTER) && !wireReady(p))
        return false;
    return seenPlace(p, HIGH_WINCH) || seenPlace(p, LAMP_HOUSE) || seenPlace(p, HUSH_CAVE);
}

int lineLead(const Save *p) {
    if ((p->line & GLASS_WORDS) != GLASS_WORDS)
        return HUSH_CAVE;
    if (!(p->line & WIRE_BRAKE))
        return HIGH_WINCH;
    if (!(p->line & WIRE_LIGHT))
        return LAMP_HOUSE;
    // Either end can call an empty cradle. A visit never strands the rider.
    const Waymark *a = waymarks + HIGH_WINCH, *b = waymarks + LAMP_HOUSE;
    return dist(p->x - a->x, p->z - a->z) < dist(p->x - b->x, p->z - b->z) ? HIGH_WINCH
                                                                           : LAMP_HOUSE;
}
const Chapter *lineChapter(const Save *p) {
    static const Chapter pipes = {
        1,
        {0, LINE_TARGET, "Sound the painted pipes"},
        "Someone used to send letters by wire. A child's hand has added a rule. 'When the fog "
        "comes, let the valley tell you my address.'",
        "Look for the singers' hollow southwest of the wire. Press A then Y. Sound the three pipes "
        "with bright collars. You can also balance the west brake first."};
    static const Chapter brake = {2,
                                  {0, LINE_TARGET, "Balance the west brake"},
                                  "The address is a tune. A smaller hand adds, 'Put a stone in the "
                                  "post when you send it back. It weighs less without me.'",
                                  "At the west windlass, A then Y. Slide the weights along the "
                                  "arm. The large one counts twice. Aim for a pull of seven."};
    static const Chapter signal = {
        3,
        {0, LINE_TARGET, "Light the wick house"},
        "Three marks on the glass. They match the painted pipes. Under the child's last height "
        "mark someone has carved a little post cradle.",
        "At the east station press A then Y. Light the panes from the shortest painted pipe to the "
        "tallest. Y there shows your notes."};
    static const Chapter ride = {4,
                                 {0, LINE_TARGET, "Ride the copper line"},
                                 "The valley sends a light back. The post cradle is ready. I can "
                                 "hear something slipping about under the floor.",
                                 "At either station press A then Y. Take the cradle all the way "
                                 "across. Hold A to stop and look down. B turns it back."};
    static const Chapter done = {0,
                                 {0, -1, "The copper post runs again"},
                                 "We found a child's letter in the cradle. The palace called one "
                                 "last load empty. Someone was inside. Where did they go?",
                                 "A then Y at either end of the line to ride again. Press Y there "
                                 "to read the letter. Look down from the wire for the sledge."};
    static const Chapter bess = {
        0,
        {0, -1, "Bess wrote the letter"},
        "Bess at the lantern loft knew the jam stain on the letter. She's the child who rode "
        "inside the last load. She made it all the way to Saltwake.",
        "In Saltwake, ask Bess about the letter again with R1. She remembers what happened after "
        "she got out."};
    if (metWriter(p))
        return &bess;
    if (p->line & WIRE_LETTER)
        return &done;
    if (wireReady(p))
        return &ride;
    switch (lineLead(p)) {
    case HUSH_CAVE:
        return &pipes;
    case HIGH_WINCH:
        return &brake;
    default:
        return &signal;
    }
}

Point wirePoint(float t) {
    const Waymark *a = waymarks + HIGH_WINCH, *b = waymarks + LAMP_HOUSE;
    return (Point){a->x + (b->x - a->x) * t, a->z + (b->z - a->z) * t};
}
float wireHeight(float t) {
    const Waymark *a = waymarks + HIGH_WINCH, *b = waymarks + LAMP_HOUSE;
    float y = ground(a->x, a->z) + 11, end = ground(b->x, b->z) + 8;
    // Interpolate the chord the rollers actually sit on, even between joints.
    float section = t * WIRE_SPANS, f = section - floorf(section);
    return y + (end - y) * t - 44 * (t * (1 - t) - f * (1 - f) / (WIRE_SPANS * WIRE_SPANS));
}
int wirePull(const Cable *l) {
    return l->peg[0] + 2 * l->peg[1];
}
void openCable(Game *g) {
    dismount(g);
    if (!g->p.line) {
        g->p.line = WIRE_BOOK;
        g->save = 1;
    }
    leadQuest(g, Q_CABLE);
    g->line = (Cable){.peg = {1, 1}, .glass = {2, 2, 2}, .reed = REEDS - 1, .angle = -.24f};
    g->page = CABLE;
    g->sound = UI;
}
static void learn(Game *g, int bits) {
    if ((g->p.line & bits) == bits)
        return;
    g->p.line |= bits;
    g->sound = CHIME;
    g->save = 1;
}
static void pipes(Game *g, unsigned h, int shift) {
    Cable *l = &g->line;
    if (shift) {
        l->reed = (l->reed + REEDS - shift) % REEDS;
        l->soundTime = 0;
    }
    if (!(h & A))
        return;
    int symbol = reedGlass[l->reed];
    if (symbol >= 0)
        learn(g, GLASS_RAIN << symbol);
    g->sound = symbol >= 0 ? TONE_HIGH - symbol : TONE_TOP;
    l->soundTime = 112;
}
static void brake(Game *g, unsigned h, int shift) {
    Cable *l = &g->line;
    if (h & (UP | DOWN))
        l->block ^= 1;
    if (shift) {
        int *v = &l->peg[l->block];
        *v = clamp(*v + shift, 1, 3);
        l->tested = 0;
    }
    if (h & A) {
        int delta = wirePull(l) - 7;
        if (!delta)
            learn(g, WIRE_BRAKE);
        else {
            l->tested = delta;
            g->sound = STEEL;
        }
    }
}
static void panes(Game *g, unsigned h, int shift) {
    Cable *l = &g->line;
    if (shift)
        l->pane = (l->pane + 3 + shift) % 3;
    if (h & (UP | DOWN)) {
        int *v = &l->glass[l->pane];
        *v = (*v + (h & UP ? 1 : 2)) % 3;
        g->sound = TONE_HIGH - *v;
        l->tested = 0;
    }
    if (h & A) {
        if ((g->p.line & GLASS_WORDS) != GLASS_WORDS) {
            l->tested = -1;
            g->sound = TONE_LOW;
        } else if (!l->glass[0] && l->glass[1] == 1 && l->glass[2] == 2)
            learn(g, WIRE_LIGHT);
        else {
            l->tested = 1;
            g->sound = RUSTLE;
        }
    }
}

static void board(Game *g);
void lineInput(Game *g, Cmd c) {
    Cable *l = &g->line;
    int h = c.hit;
    if (l->soundTime)
        l->soundTime--;
    l->angle += (.06f * (wirePull(l) - 7) - l->angle) * .16f;
    if (!h)
        return;
    g->sound = UI;
    if (l->letter) {
        if (h & (Y | B | A))
            l->letter = false;
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->target = nearest(g);
        return;
    }
    if (wireReady(&g->p) && g->inspected != HUSH_CAVE) {
        if ((h & Y) && (g->p.line & WIRE_LETTER))
            l->letter = true;
        else if (h & A)
            board(g);
        return;
    }
    if (h & Y) {
        l->hint = !l->hint;
        l->soundTime = 0;
        l->tested = 0;
        return;
    }
    if (h & (A | LEFT | RIGHT | UP | DOWN))
        l->hint = false;
    int shift = (h & RIGHT ? 1 : 0) - (h & LEFT ? 1 : 0);
    if (g->inspected == HUSH_CAVE)
        pipes(g, h, shift);
    else if (g->inspected == HIGH_WINCH && !(g->p.line & WIRE_BRAKE))
        brake(g, h, shift);
    else if (g->inspected == LAMP_HOUSE && !(g->p.line & WIRE_LIGHT))
        panes(g, h, shift);
}

// The playable span begins beyond the roof and the winding drum.
// The two short hoists run vertically. Reverse uses the same absolute
// time coordinate so the cradle never jumps or skips a cell.
enum { LIFT_TICKS = 85, CARRY_TICKS = 826, RIDE_TICKS = CARRY_TICKS + 2 * LIFT_TICKS };
static float ease(float f) {
    f = clamp(f, 0, 1);
    return f * f * (3 - 2 * f);
}
static void suspendCradle(Game *g) {
    Cable *l = &g->line;
    Save *p = &g->p;
    float f = clamp((l->tick - LIFT_TICKS) / (float)CARRY_TICKS, 0, 1);
    l->distance = .04f + .92f * f;
    Point at = wirePoint(l->distance);
    p->x = at.x;
    p->z = at.z;
    float bottom = surface(FIELD, at.x, at.z);
    int hoist = l->tick < RIDE_TICKS / 2 ? l->tick : RIDE_TICKS - l->tick;
    g->y = ease(hoist / (float)LIFT_TICKS) * (wireHeight(l->distance) - 3.53f - bottom);
    // Swing clear of the masts before lengthening the view.
    float range = 3.6f + 3.28f * ease((hoist - 67) / 115.f);
    float arm = range * cosf(g->pitch);
    // Orbit cannot pass through either station, even with the brake set.
    float dx = sinf(p->yaw), dz = cosf(p->yaw);
    if (hoist < 131 && solid(FIELD, p->x - dx * arm, p->z - dz * arm, .29f)) {
        while (arm > 1.75f && solid(FIELD, p->x - dx * arm, p->z - dz * arm, .29f))
            arm -= .16f;
        range = arm / cosf(g->pitch);
    }
    float vx = p->x - dx * arm, vz = p->z - dz * arm;
    float vy = bottom + g->y + 1.17f + range * sinf(g->pitch);
    g->view = (Camera){.x = vx,
                       .z = vz,
                       .y = fmaxf(vy, surface(FIELD, vx, vz) + .62f),
                       .pitch = g->pitch,
                       .arm = arm};
}
static void board(Game *g) {
    bool east = g->inspected == LAMP_HOUSE;
    Save *p = &g->p;
    g->line = (Cable){.active = true,
                      .fromEast = east,
                      .direction = east ? -1 : 1,
                      .tick = east ? RIDE_TICKS : 0};
    g->page = PLAY;
    g->attack = g->shield = g->cool = g->dodge = g->moving = 0;
    g->stride = g->vy = g->y = 0;
    g->target = -1;
    g->gait = (Locomotion){.over = true};
    p->yaw = PI + g->line.direction * -.24f;
    g->face = PI;
    g->pitch = .235f;
    suspendCradle(g);
    g->gait.lastGround = (Point){p->x, p->z};
    g->sound = BELL;
}
static void landCradle(Game *g) {
    Cable *l = &g->line;
    l->active = false;
    g->inspected = l->tick ? LAMP_HOUSE : HIGH_WINCH;
    g->y = g->vy = 0;
    g->gait = (Locomotion){0};
    g->p.yaw = g->face = g->inspected == LAMP_HOUSE ? PI * .5f : -PI * .5f;
    g->pitch = .176f;
    g->target = nearest(g);
    follow(g);
    updateCamera(g, true);
    g->sound = BELL;
    // Reversing and docking at the start cannot expose the hidden post.
    bool crossed = (g->inspected == LAMP_HOUSE) != l->fromEast;
    if (crossed && !(g->p.line & WIRE_LETTER)) {
        learn(g, WIRE_LETTER);
        gainExperience(&g->p, 28);
        g->page = CABLE;
        l->letter = true;
    }
    g->save = 1;
}
void rideLine(Game *g, Cmd c) {
    Cable *l = &g->line;
    Save *p = &g->p;
    g->tick = (g->tick + 1) % 5184000;
    passTime(p, 1);
    updateNeighbors(g, false);
    if (c.hit & B) {
        l->direction = -l->direction;
        g->sound = STEEL;
    }
    float speed = .016f + .006f * g->opt.speed;
    p->yaw = remainderf(p->yaw + c.turn * speed, 2 * PI);
    g->pitch = clamp(g->pitch + c.tilt * speed * (g->opt.invert ? -1 : 1), -.12f, .94f);
    if (c.hit & UP) {
        p->yaw = PI;
        g->pitch = .235f;
    }
    if (p->secondFire && g->y > 6 && (c.held & Y)) {
        if (++l->release >= 18) {
            l->active = false;
            g->vy = -1.21f;
            g->face = p->yaw;
            g->gait.gliding = true;
            g->gait.spread = .26f;
            g->sound = RUSTLE;
            updateCamera(g, true);
            return;
        }
    } else
        l->release = 0;
    l->braking = (c.held & A) != 0;
    if (!l->braking)
        l->tick += l->direction;
    if (l->tick <= 0 || l->tick >= RIDE_TICKS) {
        l->tick = clamp(l->tick, 0, RIDE_TICKS);
        suspendCradle(g);
        if (!l->braking)
            landCradle(g);
        return;
    }
    suspendCradle(g);
    if (!l->braking && (l->tick - LIFT_TICKS) % 103 == 0)
        g->sound = (l->tick / 103) % 2 ? TONE_LOW : TONE_MIDDLE;
}
