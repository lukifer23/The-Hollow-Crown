#include "game.h"

typedef struct {
    float d;
    Point at;
} RailKnot;
typedef struct {
    float d;
    int key;
} Bend;
#include "coaster.inc"

static const int tune[] = {TONE_LOW, TONE_HIGH, TONE_MIDDLE, TONE_LOW, TONE_TOP, TONE_HIGH};
_Static_assert(COUNT(tune) == COUNT(bends) && (1u << COUNT(tune)) - 1 == CART_SONG,
               "Every bend has one note");

bool validCart(const Save *p) {
    if (!p->carriage)
        return !p->chimes && (p->tracked != Q_CART || hasLead(p, Q_CART));
    unsigned possible = p->carriage < CART_BIRCHES     ? 0u
                        : p->carriage < CART_DELIVERED ? 7u
                                                       : CART_SONG;
    return p->carriage <= CART_OPEN && !(p->chimes & ~possible);
}

const Chapter *cartChapter(const Save *p) {
    static const Chapter steps[] = {
        {1,
         {0, CART_HIGH, "Find Vico's little red cart"},
         "Vico has lost a tune. He thinks it's somewhere between the fort and Gannet Farm. How do "
         "you lose a tune on a road?",
         "Look just south of the great gate at Last Watch. Press A at the red cart, then A to take "
         "the handles."},
        {2,
         {0, CART_MID, "Take the cart to Gannet"},
         "A scrap of blanket got caught in the brake. A child stitched a message in it. 'Wake me "
         "at the barley. I want to see the mill go round.'",
         "At the birches, press A twice. Hold the brake under the arrow before each bend. Missed "
         "it? Pull it now to start moving again."},
        {3,
         {0, TRADER, "Show Vico the blanket"},
         "A V stitched in one corner. The stitches are tiny on the left and enormous on the right. "
         "Those must have been the bumpy bits.",
         "Look for Vico's purple coat in Brindlewick. If he gives you a market pass first, talk to "
         "him again."},
        {0,
         {0, -1, "Free passage on the Ox road"},
         "Vico used to sleep through the turn by the barley. Now he makes every driver stop there "
         "for small passengers who want to watch the sails.",
         "Press X at the red stands to ride free between Gannet and the fort. Get six clean notes "
         "for a music box. Press A on its shelf to play."}};
    int i = p->carriage && p->carriage <= CART_OPEN ? (int)p->carriage - 1 : 0;
    return &steps[i];
}

const char *cartThanks(Game *g) {
    g->p.carriage = CART_OPEN;
    gainExperience(&g->p, 32);
    g->sound = CHIME;
    g->save = 1;
    if (g->p.chimes == CART_SONG)
        return "My blanket! Gran woke me every time. Even in the rain. Take her music box for your "
               "shelf. You ride free from Gannet to the fort now!";
    return "My blanket! Gran woke me every time. Even in the rain. I'll put your name on the brake "
           "carts. Free rides from Gannet to the fort and back!";
}

Point cartRoad(float d) {
    int lo = 0, hi = COUNT(carriageway) - 1;
    while (hi - lo > 1) {
        int m = (lo + hi) / 2;
        if (d < carriageway[m].d)
            hi = m;
        else
            lo = m;
    }
    const RailKnot *a = carriageway + lo, *b = carriageway + hi;
    float f = clamp((d - a->d) / (b->d - a->d), 0, 1);
    return (Point){a->at.x + f * (b->at.x - a->at.x), a->at.z + f * (b->at.z - a->at.z)};
}

float cartStop(int site) {
    return site == CART_LOW   ? carriageway[COUNT(carriageway) - 1].d
           : site == CART_MID ? birches
                              : 0;
}
float cartRemaining(const Game *g) {
    return cartStop(g->cart.second ? CART_LOW : CART_MID) - g->cart.distance;
}
int cartHandle(const Game *g) {
    return g->cart.turn < (g->cart.second ? 6 : 3) ? bends[g->cart.turn].key : 0;
}
float cartToTurn(const Game *g) {
    return cartHandle(g) ? bends[g->cart.turn].d - g->cart.distance : 1000;
}
float cartWindow(const Game *g) {
    return g->opt.mode == 0 ? 30 : g->opt.mode == 1 ? 24 : 18;
}
int cartHold(const Game *g) {
    return g->opt.mode == 0 ? 13 : g->opt.mode == 1 ? 23 : 31;
}

// The cart moves on the camber of the actual road. Average a longer
// chord for the camera than for the axles so the bend opens ahead.
static void roll(Game *g, bool first) {
    HillCart *l = &g->cart;
    Save *p = &g->p;
    float d = l->distance;
    Point a = cartRoad(d - 1.04f), b = cartRoad(d + 1.04f), here = cartRoad(d);
    p->x = here.x;
    p->z = here.z;
    float dir = atan2f(b.x - a.x, b.z - a.z);
    float turn = first ? 0 : remainderf(dir - l->angle, 2 * PI);
    l->angle = g->face = dir;
    l->roll += .18f * (clamp(-turn * .86f, -.13f, .13f) - l->roll);
    float slope = atan2f(ground(b.x, b.z) - ground(a.x, a.z), dist(b.x - a.x, b.z - a.z));
    l->slope += (first ? 1 : .27f) * (slope - l->slope);
    Point fore = cartRoad(d + 5.4f), back = cartRoad(d - 4.7f);
    float aim = atan2f(fore.x - back.x, fore.z - back.z) + l->look;
    float pitch = clamp(.275f - l->slope * .72f + l->tilt, .10f, .81f);
    p->yaw =
        first ? aim
              : remainderf(p->yaw + clamp(remainderf(aim - p->yaw, 2 * PI) * .165f, -.064f, .064f),
                           2 * PI);
    g->pitch += (first ? 1 : .092f) * (pitch - g->pitch);
    float arm = 5.37f * cosf(g->pitch);
    float h = ground(p->x, p->z) + 1.58f;
    float dx = sinf(p->yaw), dz = cosf(p->yaw);
    float y = h + 5.37f * sinf(g->pitch);
    // Keep the eye above uphill banks without affecting speed or steering.
    for (int i = 2; i <= 5; ++i) {
        float t = i * .2f;
        float floor = surface(FIELD, p->x - dx * t * arm, p->z - dz * t * arm) + .62f;
        y = fmaxf(y, h + (floor - h) / t);
    }
    g->view = (Camera){.x = p->x - dx * arm,
                       .z = p->z - dz * arm,
                       .y = y,
                       .pitch = atan2f(y - h, arm),
                       .arm = arm};
}

static void depart(Game *g) {
    bool second = g->inspected == CART_MID;
    g->cart = (HillCart){.active = true,
                         .second = second,
                         .distance = cartStop(g->inspected),
                         .turn = second ? 3 : 0};
    g->gait = (Locomotion){.over = true, .lastGround = {g->p.x, g->p.z}};
    g->attack = g->shield = g->cool = g->dodge = g->moving = g->notice = 0;
    g->stride = g->vy = g->y = 0;
    g->fight = (Fight){.focus = -1};
    g->target = -1;
    g->page = PLAY;
    g->sound = BELL;
    roll(g, true);
}

static void land(Game *g, int site, bool arrived) {
    HillCart *l = &g->cart;
    const Site *s = sites + site;
    if (arrived) {
        if (g->p.carriage < (unsigned)(site == CART_MID ? CART_BIRCHES : CART_DELIVERED))
            g->p.carriage = site == CART_MID ? CART_BIRCHES : CART_DELIVERED;
        g->p.chimes |= l->ringing;
    }
    // On cancellation return to the exact boarding point. Each arrival
    // otherwise has a surveyed patch beside its own stationary stand.
    float x = s->x - 1.87f, z = s->z;
    if (!arrived && l->active) {
        x = g->gait.lastGround.x;
        z = g->gait.lastGround.z;
    }
    bool journey = l->journey;
    g->cart = (HillCart){.second = site == CART_MID};
    enter(g, FIELD, x, z);
    g->p.yaw = g->face = atan2f(s->x - x, s->z - z);
    g->inspected = site;
    g->target = nearest(g);
    g->page = arrived ? CART_BOOK : PLAY;
    updateCamera(g, true);
    follow(g);
    if (journey)
        note(g, site == CART_LOW ? "Brake cart   /   Gannet Farm" : "Brake cart   /   Last Watch");
    else if (!arrived)
        note(g, "Back at the stand. A to try again.");
    g->sound = BELL;
}

void cartVisit(Game *g, int site) {
    if (!g->p.carriage) {
        g->p.carriage = CART_FOUND;
        g->save = 1;
    }
    leadQuest(g, Q_CART);
    g->inspected = site;
    g->cart = (HillCart){.second = site == CART_MID};
    g->page = CART_BOOK;
}

void cartSong(Game *g) {
    HillCart *l = &g->cart;
    if (l->songTime) {
        int t = 180 - l->songTime--;
        if (!(t % 30))
            g->sound = tune[t / 30];
    }
}

void cartInput(Game *g, Cmd c) {
    HillCart *l = &g->cart;
    int site = g->inspected;
    cartSong(g);
    if (c.hit & B) {
        g->page = PLAY;
        g->target = nearest(g);
        g->sound = UI;
    } else if ((c.hit & Y) && g->p.chimes == CART_SONG) {
        l->songTime = 180;
    } else if ((c.hit & X) && g->p.carriage == CART_OPEN && site != CART_MID) {
        passTime(&g->p, 45 * MINUTE_TICKS);
        l->journey = true;
        land(g, site == CART_LOW ? CART_HIGH : CART_LOW, false);
    } else if (c.hit & A) {
        if (site == CART_HIGH || (site == CART_MID && g->p.carriage >= CART_BIRCHES))
            depart(g);
        else {
            if (!completed(&g->p, Q_CART))
                trackQuest(g, Q_CART);
            g->page = PLAY;
            g->sound = UI;
            g->save = 1;
        }
    }
}

void cartStep(Game *g, Cmd c) {
    HillCart *l = &g->cart;
    if (c.hit & B) {
        land(g, l->second ? CART_MID : CART_HIGH, false);
        return;
    }
    g->tick = (g->tick + 1) % 5184000;
    passTime(&g->p, 1);
    updateNeighbors(g, false);
    l->look += (.87f * c.turn - l->look) * .078f;
    l->tilt += (c.tilt * .35f * (g->opt.invert ? -1 : 1) - l->tilt) * .078f;
    if (l->flash)
        --l->flash;
    int key = cartHandle(g);
    float delta = cartToTurn(g);
    bool near = key && delta <= cartWindow(g);
    int hands = c.held & (L | R);
    bool assist = g->opt.mode == 0 && (c.held & A);
    if (assist)
        hands = near ? key : 0;
    for (int i = 0; i < 2; i++)
        l->lever[i] += .21f * ((hands & (i ? R : L) ? 1.f : 0.f) - l->lever[i]);
    bool good = near && (hands == key || (hands && !g->opt.mode));
    if (good) {
        if (l->pressure < cartHold(g))
            ++l->pressure;
    } else if (l->pressure && l->pressure < cartHold(g))
        --l->pressure;
    bool ready = l->pressure == cartHold(g);
    // A pawl locks before the hairpin. Releasing both brakes never
    // launches an unattended cart off the cliff, even on Legend.
    if (near && ready && l->stalled)
        l->speed = 3.7f;
    float free = clamp(10.8f - 10.f * l->slope, 7.8f, 16.2f);
    float target = hands ? 5.7f : free;
    if (near)
        target = fminf(target, ready ? 5.7f + .29f * delta : fmaxf(3, delta * 1.31f));
    if (cartRemaining(g) < 10)
        target = fminf(target, 2 + cartRemaining(g) * .74f);
    l->speed += clamp(target - l->speed, -.23f, .109f);
    if (near && !ready && delta <= 2.65f + l->speed * DT) {
        if (!l->stalled)
            g->sound = STEEL;
        l->stalled = true;
        l->speed = 0;
    }
    l->distance += l->speed * DT;
    if (near && ready && cartToTurn(g) <= 2.65f) {
        if (!l->stalled)
            l->ringing |= 1 << l->turn;
        g->sound = tune[l->turn++];
        l->flash = 59;
        l->pressure = 0;
        l->stalled = false;
    }
    if (cartRemaining(g) <= 0) {
        land(g, l->second ? CART_LOW : CART_MID, true);
        return;
    }
    roll(g, false);
}
