#include "game.h"
#include "earnings.h"

// Blackroot's four house fires can be found in any order, even before
// meeting their keeper. The launch and the leaf are temporary. The save
// stays on the ground until a rider chooses to step off at a house.
static const Chapter chapterWood[] = {
    {1,
     {0, WICK, "Find Wick in Blackroot"},
     "The tallest tree casts a shadow straight up. Veil has seen streets of light running through "
     "its roots.",
     "Take the east road into the wood. Look for a lamplighter with a tall tail beside the first "
     "bend."},
    {2,
     {0, OLD_TREE, "Carry fire to four doors"},
     "Wick put the street lamps out at dawn. Now the roots have lost their way. Take a leaf from "
     "the Oldest Tree and catch falling sparks.",
     "Follow the broad path north. Take the lift. Steer into the gold lights and jump to catch the "
     "high one."},
    {4,
     {0, WICK, "Tell Wick about the bell"},
     "Four fires in four windows. As the last one caught, the Brindlewick bell rang again. Wick "
     "dropped his ladder.",
     "Wick is waiting near the west road, where the roots glow. He can read the streets like a "
     "letter."},
    {0,
     {0, OLD_TREE, "Catch every spark"},
     "The second fire lit a street map of the drowned city. Someone took the palace bell "
     "underwater. It is still ringing.",
     "Hold Y to glide outdoors with Wick's Leafwing. Catch all five lights on one ride to "
     "earn a star above that door."},
    {0,
     {0, -1, "Four stars over Blackroot"},
     "Every door shines. Wick lent you his Leafwing and showed you the drowned city. "
     "A letterbox on the hill keeps the memory of summer.",
     "Hold Y to glide outdoors. Look in the journal for A Letter to Yesterday."}};
const Chapter *forestChapter(const Save *p) {
    // Players can ride before they learn who turned out the lamps.
    static const Chapter alone[] = {
        {2, {0, OLD_TREE, "Carry fire to four doors"},
         "A spark in a window. A road lighting up beneath the leaves. How far do the roots run?",
         "Take the lift up the Oldest Tree in the north. Ride a leaf down to the next house. Jump to reach the high sparks."},
        {4, {0, WICK, "Find the lamplighter"},
         "At the fourth window a bell rang out over the roots. A ladder fell over on the west road.",
         "Go west along the glowing roots. The lamplighter with the tall tail has some explaining to do."},
    };
    if (!p->wick && p->windows && !p->secondFire)
        return &alone[p->windows == EVERY_DOOR];
    return chapterWood + (p->secondFire              ? (p->lanterns == EVERY_DOOR ? 4 : 3)
                          : p->windows == EVERY_DOOR ? 2
                          : p->wick || p->windows    ? 1
                                                     : 0);
}
int nextDoor(const Save *p) {
    int lit = p->windows == EVERY_DOOR ? p->lanterns : p->windows;
    for (int i = 0; i < ROOT_HOUSES; i++)
        if (!(lit & (1 << i)))
            return i;
    return 0;
}

// Each lamp supplies the section of road nearest its end of town.
// The upward paths all draw from the fire at the Oldest Tree.
bool streetLit(const Save *p, Point a, Point b) {
    if (a.z + b.z > 32)
        return p->secondFire;
    float x = (a.x + b.x) * .5f;
    int house = x < -22 ? 0 : x < 0 ? 1 : x < 22 ? 2 : 3;
    return p->windows & (1 << house);
}

int rideLength(int mode) {
    return mode == 0 ? 675 : mode == 1 ? 538 : 416;
}
int lightsNeeded(int mode) {
    return mode == 0 ? 1 : mode == 1 ? 3 : 4;
}
float pipLane(int door, int i) {
    static const float lanes[ROOT_HOUSES][ROOT_LIGHTS] = {{0, -1.57f, -1.29f, .32f, 1.43f},
                                                          {-.18f, 1.31f, -1.48f, -1.12f, 1.5f},
                                                          {.41f, -1.21f, 1.58f, .061f, -1.52f},
                                                          {1.44f, -1.48f, .11f, 1.42f, -1.38f}};
    return lanes[door][i];
}
float pipT(int i) {
    return .154f + i * .176f;
}

// Parameterise a swept branch in world space. Both the collision lights
// and the leaf use the normal to its centerline for lateral placement.
Branch branchAt(int door, float t) {
    const Site *end = sites + BAKER + door;
    float side = door < 2 ? -1 : 1;
    float arc = door == 0 || door == 3 ? 2.69f : 4.29f;
    float curl = PI * 2 * t;
    // Ease the horizontal drift to zero at both stoops. The wave decays
    // at the ends as well, so no late camera correction is needed.
    float height = 23.4f, finish = countryGround(BLACKROOT, end->x, end->z) + .127f;
    float bow = sinf(PI * t), drift = side * arc * sinf(curl);
    float x = end->x * t * t * (3 - 2 * t) + drift * bow;
    float dz = end->z + .86f - 49, z = 49 + dz * t;
    float y = height + (finish - height) * t + .686f * sinf(curl);
    float dx = 6 * end->x * t * (1 - t) + side * arc * 2 * PI * cosf(curl) * bow +
               drift * PI * cosf(PI * t);
    float dy = finish - height + 1.372f * PI * cosf(curl);
    return (Branch){x, y, z, atan2f(dx, dz), atan2f(-dy, dist(dx, dz))};
}

const char *forestVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == WICK) {
        if (!p->secondFire)
            leadQuest(g, Q_ROOTS);
        bool met = p->wick;
        p->wick = 1;
        g->save = 1;
        const char *news = p->secondFire ? homeWords(p, WICK) : NULL;
        if (news)
            return news;
        if (p->secondFire && (p->works & ROLL_READ))
            return "Seven children out, one bell in. Now look at my city. See that line under the houses? That's where the river used to run.";
        if (p->secondFire && roadOpen(p))
            return "Three lamps by the river? The same lights are on my model! Follow the canal toward the palace bell. Here, look.";
        if (p->secondFire)
            return "Hold Y to glide in the open air. Shall I show you the city "
                   "again? Look for the bell at the very center.";
        if (p->windows == EVERY_DOOR) {
            p->secondFire = 1;
            int beforeXP = p->xp;
            gainExperience(p, 40);
            p->gold = (int)fminf(9999, p->gold + 18);
            g->energy = g->mana = 100;
            g->sound = BELL;
            if (!met && p->firstFire)
                return "I'm Wick! I put those lamps out. You woke my fire. Hear it singing with "
                       "Rime's? Even the drowned bell sings! Take my Leafwing. Hold Y to glide.";
            if (!met && (p->ledger & KEYSTONE))
                return "I'm Wick. I put those lamps out. You woke the leaf in your gold band! "
                       "See the city under the water? Take my Leafwing. Hold Y to glide.";
            if (!met)
                return "I'm Wick! I put the lamps out at sunrise. You lit them and woke the "
                       "second fire. See that city under the water? Take my Leafwing. Hold Y to glide.";
            const char *words =
                p->firstFire
                    ? "Hear that? My leaf is singing with Rime's snowflake! The bell in the "
                      "drowned city sings back. Take my Leafwing. Hold Y to glide!"
                : p->ledger & KEYSTONE
                    ? "See the leaf in the gold? The second fire remembers the drowned city. "
                      "Watch for its bell. Take my Leafwing. Hold Y to glide!"
                    : "Look up! The second fire remembers the drowned city. Its bell is calling "
                      "underwater. Take my Leafwing. Hold Y to glide!";
            static char answer[160];
            snprintf(answer, sizeof answer, "%s", words);
            appendEarnings(answer, sizeof answer, p->xp - beforeXP, 0);
            return answer;
        }
        if (!met && p->windows)
            return "I'm Wick. See those dark windows? My fault. I thought the sun would light "
                   "the way. Will you finish the other doors? I'll get my ladder.";
        if (met)
            return "Four doors, four lamps. Climb the Oldest Tree to the north. Ride a leaf and "
                   "catch the sparks on your way down.";
        return "I put out the lamps when the sun rose. Now even my own door won't open! Ride a "
               "leaf from the Oldest Tree. Catch some fire on the way.";
    }
    if (site == OLD_TREE) {
        g->leaf = (LeafRun){.door = nextDoor(p)};
        g->page = ROOT_RUN;
        g->sound = RUSTLE;
        if (!p->secondFire)
            leadQuest(g, Q_ROOTS);
        return NULL;
    }
    if (site >= BAKER && site <= BINDERY && !(p->windows & (1 << (site - BAKER))))
        return "A cold brass latch. In the glass you see the Oldest Tree on the hill. A leaf is "
               "waiting for a rider.";
    if (site == FOX_PERCH) {
        if (!p->secondFire) {
            leadQuest(g, Q_PETALS);
            g->save = 1;
            return "A letter waits behind the glass. 'To the child who sees the sun.' Four little windows on the latch. Wick might know how to open it.";
        }
        if (p->petals == SUN_FLOWER) {
            g->page = FOX_REPLY;
            g->row = p->skyInk ? wingInk(p) - 1 : 0;
            g->sound = RUSTLE;
            return NULL;
        }
        leadQuest(g, Q_PETALS);
        g->save = 1;
        return "To the child who sees the sun. Is it yellow like my flower? "
               "Three petals flew away. Find them above the lilies and send me a drawing.    Fox";
    }
    if (site == NIGHT_WELL) {
        p->hp = 100;
        g->energy = g->mana = 100;
        g->save = 1;
        g->sound = SPLASH;
    }
    return sites[site].line;
}

static void stepOff(Game *g) {
    if (g->leaf.state == MAP_OF_MARCH)
        note(g, "Leafwing   /   Hold Y to glide outdoors");
    if (g->leaf.state == LANDED_LEAF) {
        const Site *end = sites + BAKER + g->leaf.door;
        enter(g, BLACKROOT, end->x, end->z + .86f);
        g->p.yaw = g->face = PI;
        note(g, g->leaf.lit ? end->name : "Try another leaf at the Oldest Tree");
    }
    g->leaf = (LeafRun){0};
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
}

static void lightAtDoor(Game *g) {
    LeafRun *r = &g->leaf;
    Save *p = &g->p;
    r->state = LANDED_LEAF;
    r->lit = r->points >= lightsNeeded(g->opt.mode);
    r->lane = r->lean = r->lift = 0;
    g->sound = r->lit ? BELL : RUSTLE;
    int bit = 1 << r->door;
    if (r->lit && !(p->windows & bit)) {
        p->windows |= bit;
        gainExperience(p, 10);
        train(g, EXPLORING, 3);
        r->newLight = true;
    }
    if (r->points == ROOT_LIGHTS && !(p->lanterns & bit)) {
        p->lanterns |= bit;
        r->newStar = true;
        p->gold = (int)fminf(9999, p->gold + 4);
    }
    if (r->newLight || r->newStar)
        g->save = 1;
}

void slideLeaf(Game *g, Cmd c) {
    LeafRun *r = &g->leaf;
    if (r->state == MAP_OF_MARCH) {
        if (c.hit & (A | B | START)) {
            stepOff(g);
            return;
        }
        float input = c.held & (LEFT | RIGHT) ? !!(c.held & RIGHT) - !!(c.held & LEFT) : c.x;
        r->turn = remainderf(r->turn + .027f * clamp(input, -1, 1), 2 * PI);
        if (r->tick < 360) {
            ++r->tick;
            if (r->tick >= 18 && r->tick <= 78 && (r->tick - 18) % 20 == 0)
                g->sound = TONE_LOW + (r->tick - 18) / 20;
            if (r->tick == 95)
                g->sound = BELL_DROP;
        }
        return;
    }
    if (r->state == LOFT) {
        if (c.hit & (B | START)) {
            stepOff(g);
            return;
        }
        int delta = !!(c.hit & (DOWN | RIGHT)) - !!(c.hit & (UP | LEFT));
        if (delta) {
            r->door = (r->door + ROOT_HOUSES + delta) % ROOT_HOUSES;
            g->sound = UI;
        } else if (c.hit & A) {
            r->state = CARVING;
            g->sound = RUSTLE;
        }
        return;
    }
    if (r->state == LANDED_LEAF) {
        if (c.hit & (B | START)) {
            stepOff(g);
        } else if (c.hit & (A | X)) {
            int door = (c.hit & X) || !r->lit ? r->door : nextDoor(&g->p);
            g->leaf = (LeafRun){.door = door, .state = c.hit & X ? CARVING : LOFT};
            g->sound = UI;
        }
        return;
    }
    if (r->state == FOLDED) {
        if (c.hit & B)
            stepOff(g);
        else if (c.hit & (A | START))
            r->state = CARVING;
        return;
    }
    if (c.hit & (B | START)) {
        r->state = FOLDED;
        g->sound = UI;
        return;
    }
    int length = rideLength(g->opt.mode);
    ++r->tick;
    if (r->flash)
        --r->flash;
    if (r->landing)
        --r->landing;
    if ((c.hit & Y) && !r->lift && r->tick < length - 38) {
        r->vertical = 6.44f;
        g->sound = SWEEP;
    }
    if (r->lift || r->vertical > 0) {
        r->lift += r->vertical * DT;
        r->vertical -= 19.34f * DT;
        if (r->lift <= 0) {
            r->lift = r->vertical = 0;
            r->landing = 14;
            g->sound = LAND;
        }
    }
    float raw =
        (c.held & (LEFT | RIGHT)) ? !!(c.held & RIGHT) - !!(c.held & LEFT) : clamp(c.x, -1, 1);
    float finish = clamp((length - r->tick) / (.09f * length), 0, 1);
    float drive = .127f * finish;
    r->speed += (raw * drive - r->speed) * (raw ? .196f : .37f);
    r->lane = clamp(r->lane + r->speed, -2.21f * finish, 2.21f * finish);
    if (fabsf(r->lane) >= 2.209f)
        r->speed = 0;
    r->lean += ((.65f * raw + 2.75f * r->speed) * finish - r->lean) * .18f;
    for (int i = 0; i < ROOT_LIGHTS; i++) {
        if (r->caught & (1 << i))
            continue;
        float left = pipT(i) * length - r->tick;
        bool high = i == HIGH_LIGHT;
        float reach = g->opt.mode == 0 ? 1.19f : g->opt.mode == 1 ? .916f : .694f;
        if (fabsf(left) < .025f * length && fabsf(pipLane(r->door, i) - r->lane) < reach &&
            (high ? r->lift > .35f : r->lift < .879f)) {
            r->caught |= 1 << i;
            ++r->points;
            r->flash = 25;
            g->sound = high ? TRUE_NOTE : TONE_LOW + (r->points - 1) % 4;
        }
    }
    if (r->tick >= length)
        lightAtDoor(g);
}
