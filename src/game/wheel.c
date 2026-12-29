#include "game.h"

// Jemima's work can turn up on a first walk, long before anyone has heard
// about the bell. This story does not depend on the court or the palace.
bool wheelOpen(const Save *p) {
    (void)p;
    return true;
}

bool validWheel(const Save *p) {
    unsigned k = p->wheel;
    int method = rimFrom(k);
    if (p->tracked == Q_WHEEL && !laterBegun(p, Q_WHEEL) && !hasLead(p, Q_WHEEL))
        return false;
    if ((k & ~HAUL_RECORD) || method >= RIMS || cartAge(k) > CART_TICKS)
        return false;
    if (method == DOG_RIM && (!(k & BENT_RUSH) || !metPet(p, SASHA_PET)))
        return false;
    if (method == APPLE_RIM && !(k & HEARD_SPIN))
        return false;
    if (method >= COOL_RIM && method <= ROOT_RIM && !handLearned(p->school, method - COOL_RIM))
        return false;
    if ((method == YARD_RIM && !(k & HOOP_QUIET)) || (!method && (k & HOOP_QUIET)))
        return false;
    if ((method == CRATE_RIM || method == SPARE_RIM) && !(k & MET_JEMIMA))
        return false;
    if ((k & ON_AXLE) ? (!(k & MET_JEMIMA) || !method) : cartAge(k) != 0)
        return false;
    if ((k & GOODS_IN) && cartAge(k) != CART_TICKS)
        return false;
    if ((k & (VICO_RECEIPT | TALLA_ORDER)) && !(k & GOODS_IN))
        return false;
    if ((k & TALLA_ORDER) && !(p->flags & ARMED))
        return false;
    return !(k & WATER_MUSIC) || (k & TALLA_ORDER);
}

void cartTime(Save *p, int ticks) {
    int left = CART_TICKS - cartAge(p->wheel);
    if ((p->wheel & ON_AXLE) && left > 0 && ticks > 0)
        p->wheel += CART_UNIT * (ticks < left ? ticks : left);
}

// Registered anchors use the ordinary A, map and sight tests. The moving
// cart never owns a prompt. Anyone ahead of it can meet it at the stall.
enum { AT_FIRST = 1, HAS_RIM = 2, HAULING = 4, RECEIVED = 8, EVERY_TRIP = 15 };
typedef struct {
    unsigned phases, rainMemory;
} Verge;
static const Verge verge[] = {
    [JEMIMA_CART - JEMIMA_CART] = {AT_FIRST | HAS_RIM, 0},
    [BENT_RUT - JEMIMA_CART] = {AT_FIRST, 0},
    [MILL_RIM - JEMIMA_CART] = {AT_FIRST, 0},
    [HOOP_SIGN - JEMIMA_CART] = {EVERY_TRIP, 0},
    [RAIN_CUPS - JEMIMA_CART] = {EVERY_TRIP, RAIN_EAR},
    [BUCKET_STALL - JEMIMA_CART] = {HAULING | RECEIVED, 0},
};
_Static_assert(COUNT(verge) == BUCKET_STALL - JEMIMA_CART + 1, "Each anchor needs an owner");

bool wheelStands(const Game *g, int i) {
    unsigned k = g->p.wheel;
    if (i < JEMIMA_CART || i > BUCKET_STALL)
        return false;
    unsigned stage = k & GOODS_IN ? RECEIVED : k & ON_AXLE ? HAULING :
                     rimFrom(k) ? HAS_RIM : AT_FIRST;
    const Verge *v = &verge[i - JEMIMA_CART];
    if (!(v->phases & stage))
        return false;
    return !v->rainMemory || (k & v->rainMemory) || weatherAt(&g->p).rain >= .2f;
}

// Freight comes in on the low side of the procession, not through the
// pedals. Leg times include rounding the inn and backing into the pitch.
CartPose cartOnRoad(unsigned k) {
    static const struct Way {
        int tick, area;
        float x, z;
    } road[] = {
        {0, WINDMERE, 35, 16.32f}, {55, WINDMERE, 35, 14.44f},
        {141, WINDMERE, 37.81f, 13.14f}, {416, WINDMERE, 48, 12},
        {416, FIELD, -48, 12}, {798, FIELD, -35, 9.55f}, {1260, FIELD, -19, 9.6f},
        {1535, FIELD, -9.5f, 9.87f}, {1596, FIELD, -8.16f, 9.84f}, {1653, FIELD, -6.55f, 8.44f},
        {1960, FIELD, -6.64f, -1.7f}, {2036, FIELD, -4, -1.8f}, {2100, FIELD, -2.1f, -3.78f},
        {2289, FIELD, -.18f, -10.15f}, {CART_PARKED, FIELD, 1.8f, -10.15f}
    };
    int age = cartAge(k);
    if (age >= CART_PARKED)
        return (CartPose){FIELD, road[COUNT(road) - 1].x, road[COUNT(road) - 1].z, PI * .5f};
    int i = 1;
    while (age >= road[i].tick)
        i++;
    const struct Way *a = &road[i - 1], *b = a + 1;
    // Ease around bends. Use the tangent to pull the shafts and keep
    // both ends of a bend exactly on the road. Never blend across gates.
    enum { EASE = 25 };
    int corner = age - a->tick < EASE ? i - 1 : b->tick - age < EASE ? i : -1;
    if (corner > 0 && corner + 1 < COUNT(road) && road[corner - 1].area == road[corner + 1].area) {
        const struct Way *p = road + corner, *q = p - 1, *r = p + 1;
        float u = (age - p->tick + EASE) / (2.f * EASE), v = 1 - u;
        float in = (float)EASE / (p->tick - q->tick), out = (float)EASE / (r->tick - p->tick);
        float ax = (p->x - q->x) * in, az = (p->z - q->z) * in;
        float bx = (r->x - p->x) * out, bz = (r->z - p->z) * out;
        return (CartPose){p->area, p->x - v * v * ax + u * u * bx, p->z - v * v * az + u * u * bz,
                          atan2f(v * ax + u * bx, v * az + u * bz)};
    }
    float u = (age - a->tick) / (float)(b->tick - a->tick), dx = b->x - a->x, dz = b->z - a->z;
    return (CartPose){a->area, a->x + u * dx, a->z + u * dz, atan2f(dx, dz)};
}

CartPose pullingCart(CartPose c, unsigned k) {
    int age = cartAge(k);
    float t = age <= CART_PARKED ? 0 : (float)(age - CART_PARKED) / (CART_TICKS - CART_PARKED);
    c.x += 1.32f * sinf(c.yaw) - t * .5f;
    c.z += 1.32f * cosf(c.yaw) + t * 1.83f;
    if (age == 0)
        c.yaw = PI;
    else if (age < 25)
        c.yaw = PI + (c.yaw - PI) * (age / 25.f);
    else if (age >= CART_PARKED)
        c.yaw *= 1 - t;
    return c;
}

const Chapter *wheelChapter(const Save *p) {
    static const Chapter road[] = {
        {1, {0, JEMIMA_CART, "Three wheels"},
         "Jemima has twelve singing buckets to deliver. Something ran off down the hill.",
         "Take the west road from Brindlewick. Find the striped cart inside Windmere."},
        {1, {0, BENT_RUT, "A crooked rut"},
         "The wheel went on without its cart. Jemima swears she heard it laughing.",
         "Go downhill from Jemima. Read the split track. Or make a spare at the cart."},
        {1, {0, MILL_RIM, "Follow the rut"},
         "The single track curves off the road. I can hear a tick with each turn.",
         "Look by the reeds west of the split. A at the wheel. A second time to lift it."},
        {1, {0, JEMIMA_CART, "Fit the wheel"},
         "One wheel, the right size for the lonely axle up the hill.",
         "Bring it to the striped cart in Windmere. Press A and choose Fit the wheel."},
        {1, {0, BUCKET_STALL, "Meet the cart"},
         "Jemima is taking twelve buckets to Vico in Brindlewick. We can walk together.",
         "Go east to Brindlewick. At the empty stand by Vico, press A to wait for Jemima."},
        {1, {0, BUCKET_STALL, "Help unload"},
         "All four wheels made it. Jemima is waiting for me at Vico's.",
         "Press A at the striped stall by Vico in Brindlewick. Help unload the buckets."},
        {0, {0, -1, "Safe delivery"},
         "Vico can carry honey cordial to market now. Jemima counted the wheels twice. Talla wants a word.",
         "Optional. Ask Talla at the forge in Brindlewick about an order for the stall."},
        {0, {0, -1, "Talla's order"},
         "Talla has bent three hooks. She wants to hear rain run down them in three notes.",
         "At Jemima's stall by Vico, hang the buckets from low note to high note."},
        {0, {0, -1, "A song for rain"},
         "There is a little tune in Brindlewick now, every time the buckets fill.",
         "A at the stall plays it again. In Windmere, listen in the rain or help at the cooper's yard."}
    };
    unsigned k = p->wheel;
    if (k & GOODS_IN)
        return road + (k & WATER_MUSIC ? 8 : k & TALLA_ORDER ? 7 : 6);
    if (k & ON_AXLE)
        return road + (cartAge(k) == CART_TICKS ? 5 : 4);
    return road + (rimFrom(k) ? 3 : k & (HEARD_SPIN | BENT_RUSH) ? 2 : k & MET_JEMIMA ? 1 : 0);
}
const Task *wheelTask(const Save *p, int quest) {
    if (quest != Q_WHEEL || (p->wheel & GOODS_IN))
        return NULL;
    const Task *t = &wheelChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}
const char *wheelHint(const Save *p, int quest) {
    if (quest != Q_WHEEL)
        return NULL;
    if (!(p->wheel & ON_AXLE) && p->area == WINDMERE && !rimFrom(p->wheel)) {
        if (p->wheel & HEARD_SPIN)
            return "Ama saw cloth caught on the axle. Tug it by the reeds west of the track.";
        if (!(p->wheel & MET_JEMIMA) && !(p->wheel & BENT_RUSH))
            return "Look for the striped cart between the lantern gate and the orchard.";
    }
    return wheelChapter(p)->hint;
}

const char *wheelAsk(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->wheel;
    if (site != AMA && site != TRADER && site != SMITH)
        return NULL;
    // The cart must not take another story's introduction or hand-in.
    const Task *sent = questStep(g, p->tracked);
    if (p->tracked != Q_WHEEL && sent && sent->site == site)
        return NULL;
    if (site == AMA && !(k & HEARD_SPIN) && !rimFrom(k) &&
        (p->tracked == Q_WHEEL || (k & MET_JEMIMA))) {
        p->wheel |= HEARD_SPIN;
        g->save = 1;
        return "Tock tock tock. Then nothing. Try the reeds below the cart. A strip of my apron went round with it. Pull hard!";
    }
    if (!(k & GOODS_IN))
        return NULL;
    if (site == TRADER && !(k & VICO_RECEIPT)) {
        // A map pin on the shop must never postpone a pass or the
        // red cart reward. Those are his first two hand-ins.
        if (p->carriage == CART_DELIVERED || (roadOpen(p) && !(p->towpath & ROAD_PASS)))
            return NULL;
        p->wheel |= VICO_RECEIPT;
        g->save = 1;
        if (p->carriage == CART_OPEN)
            return "Jemima's wheel ran off by itself? I wish you'd shown it the brake on my red cart. Try Ivi's honey cordial. It's under Buy.";
        return "Twelve buckets! I thought she'd brought me ONE. Talla wants three. I keep Ivi's honey cordial in the little one. Look under Buy.";
    }
    if (site == SMITH && (p->flags & ARMED) && !(k & TALLA_ORDER) && !g->band.concert) {
        p->wheel |= TALLA_ORDER;
        g->save = 1;
        return "Try these hooks on Jemima's stall. Big bucket first, little one last. When it rains, even the people indoors will hear.";
    }
    return NULL;
}
