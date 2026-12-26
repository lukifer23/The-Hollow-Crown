#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Flying lessons. Auntie Billow has taught two hundred dragons to fly, and she's
// never once got off the ground herself. Lesson one is Up. Lesson two is
// Fetch. Lesson three is Mind the Curtains.
#define TURN(words) words[g->hill.again++ % COUNT(words)]

bool hillOpen(const Save *p) { // Somebody small, and a yard to start from
    return p->flags & HATCH && p->flags & DEED;
}
bool canGlide(const Save *p) {
    return (p->hop & EVERY_CLOCK) == EVERY_CLOCK;
}
bool canFetch(const Save *p) {
    return (p->hop & EVERY_FIND) == EVERY_FIND;
}
bool canLight(const Save *p) {
    return (p->hop & EVERY_HILL_LAMP) == EVERY_HILL_LAMP;
}
bool lessonsPassed(const Save *p) {
    return canGlide(p) && canFetch(p) && canLight(p);
}
bool cinderGrown(const Save *p) {
    return p->hop & GROWN_UP;
}
float cinderSize(const Save *p) {
    return cinderGrown(p) ? .93f + .024f * p->drakeBond : .516f + .027f * p->drakeBond;
}
bool validHop(const Save *p) {
    // Entering sets the visit mark in the same step, before any save.
    // An edited location alone cannot start the story in the middle.
    if (p->area == HOP_HILL && !(p->hop & SAW_HILL))
        return false;
    const unsigned k = p->hop;
    if (k & ~(unsigned)HOP_BITS || (k && (!(k & SAW_HILL) || !hillOpen(p))))
        return false;
    if (k & (EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL) && !(k & MET_BILLOW))
        return false;
    return (!(k & STOOD_TALL) || lessonsPassed(p)) && (!(k & GROWN_UP) || k & STOOD_TALL) && (!(k & BROUGHT_ONE) || canFetch(p));
}
void hopMorning(Save *p) {
    p->hop &= ~(unsigned)BROUGHT_ONE;
}
int hillLearned(const Save *p) {
    return canGlide(p) + canFetch(p) + canLight(p);
}
bool hillSiteOpen(const Save *p, int site) {
    if (site == HILL_STILE)
        return hillOpen(p);
    if (site == TOP_STEP)
        return p->hop & MET_BILLOW;
    if (site >= HILL_FIND && site < HILL_FIND + HILL_FINDS)
        return p->hop & MET_BILLOW && !(p->hop & (unsigned)FIND_FETCHED << (site - HILL_FIND));
    if (site >= HILL_LAMP && site < HILL_LAMP + HILL_LAMPS)
        return p->hop & MET_BILLOW && !(p->hop & (unsigned)LAMP_LIT << (site - HILL_LAMP));
    return true;
}
const Task *hillTask(const Save *p) { // The needle, while you're up there
    static Task next;
    const int site = nextHop(p);
    if (site < 0 || site == HILL_STILE)
        return NULL;
    next = (Task){0, site, site == BILLOW ? "Say hello to Auntie Billow" : site == TOP_STEP ? "Lesson one: the top step" : site == TALL_POST ? "The measuring post" : site < HILL_LAMP ? "Lesson two: a lost thing" : "Lesson three: a lamp to light"};
    return &next;
}
int nextHop(const Save *p) { // The next thing to do on the hill, or -1
    if (!(p->hop & SAW_HILL))
        return HILL_STILE;
    if (!(p->hop & MET_BILLOW))
        return BILLOW;
    if (!canGlide(p))
        return TOP_STEP;
    for (int i = 0; i < HILL_FINDS; i++)
        if (!(p->hop & (unsigned)FIND_FETCHED << i))
            return HILL_FIND + i;
    for (int i = 0; i < HILL_LAMPS; i++)
        if (!(p->hop & (unsigned)LAMP_LIT << i))
            return HILL_LAMP + i;
    return p->hop & STOOD_TALL ? -1 : TALL_POST;
}
const char *hillHint(const Save *p) {
    return !(p->hop & MET_BILLOW) ? "Auntie Billow's by the round hut, just up from the stile. She's the one with the clipboard."
           : !canGlide(p)         ? "Lesson one is Up. Go to the top step at the north end. Catch five dandelion clocks. The ones you've caught stay caught."
           : !canFetch(p)         ? "Lesson two is Fetch. There are five lost things down the east side. Stand under one and send your dragon up."
           : !canLight(p)         ? "Lesson three is Lamps. Wait till the wind's just gone by, and then puff. A lamp needs a moment to take."
           : p->hop & STOOD_TALL  ? "Big or little, it's up to the two of you. You can change it at the measuring post, or on the Friends page."
                                  : "Three lessons, all passed! Now there's only the measuring post, by the stile.";
}

static void keep(Game *g, unsigned bits, int xp) {
    g->p.hop |= bits;
    g->save = 1;
    if (xp)
        gainExperience(&g->p, xp);
}
static const char *called(const Save *p) {
    static char name[8];
    nameText(petName(p, BELLWING), name);
    if (!*name)
        snprintf(name, sizeof name, "Cinder");
    return name;
}
static const char *withName(const Save *p, const char *words) { // Whatever you called her
    static char said[160];
    const char *n = called(p);
    snprintf(said, sizeof said, words, n, n, n);
    return said;
}

void sayHill(Game *g, int site, const char *line);

// ---- Auntie Billow
static const char *billow(Game *g) {
    static const char *const waiting[] = {"Two hundred and six, I've taught. Me? Oh, no. I get dizzy on a STOOL.", "Post dragons, every one. They'd come back at night, all lit up, in a line. Best thing you ever saw.",
                                          "Lesson four is Naps. I'm revising."};
    static const char *const done[] = {"Look at that. Two hundred and SEVEN. I shall have to buy a longer clipboard.", "I went up on tiptoe this morning. Just to see. It was VERY high.",
                                       "They still go out, you know. Somewhere. I leave the lamps on."};
    Save *p = &g->p;
    g->sound = GUEST_CALL;
    if (!(p->hop & MET_BILLOW)) {
        keep(g, MET_BILLOW, 20);
        note(g, "Three lessons   /   Up, Fetch and Lamps");
        return withName(p, "A bellwing! I haven't had a bellwing in YEARS. This was the post's flying school. I'm Auntie Billow. Off you go, %s! Top step. Lesson one is Up.");
    }
    if (!canGlide(p))
        return p->hop & EVERY_CLOCK ? "Good, good! That's how you do it. Go again. The warm air's the trick. It's lazy, so it does all the work." : TURN(waiting);
    if (!canFetch(p))
        return p->hop & EVERY_FIND ? "That's one of mine! I wondered where that went. Forty years ago." : "Lesson two is Fetch! I've lost five things on this hill. I know where they are. They're just UP. Try the east side.";
    if (!canLight(p))
        return p->hop & EVERY_HILL_LAMP ? "Wind out, puff in. Wait till the sock goes limp, and THEN puff." : "That's lesson two! She'll bring you things now, most days. Three is Lamps, or Mind the Curtains. Seven, down the west side. Puff once the wind's gone by.";
    const char *post = postAsk(g);
    if (post)
        return post;
    if (!(p->hop & STOOD_TALL))
        return "That's all three! There's nothing left but the measuring post. You know, there's always been a Cinder on it. Every single time.";
    return TURN(done);
}

// ---- Lesson one
static void takeOff(Game *g) {
    HillTrip *h = &g->hill;
    g->page = HILL_GLIDE;
    h->x = 0, h->y = 6.3f, h->z = 15.4f, h->yaw = PI, h->bank = h->tilt = 0;
    h->vy = .8f, h->air = 1, h->flaps = HOP_FLAPS, h->flap = h->warm = 0, h->settled = 0;
    h->caught = canGlide(&g->p) ? 0 : (g->p.hop & EVERY_CLOCK) / CLOCK_CAUGHT;
    h->fetch = 0;
    g->sound = BIRD;
    g->notice = 0;
}
static void touchDown(Game *g) {
    HillTrip *h = &g->hill;
    const unsigned all = (1u << HILL_CLOCKS) - 1;
    const int n = __builtin_popcount(h->caught);
    const bool first = !canGlide(&g->p) && h->caught == all;
    const unsigned mine = h->caught * CLOCK_CAUGHT & ~g->p.hop;
    h->air = 0, h->y = 0, h->vy = 0, h->bank = 0;
    g->page = PLAY;
    g->sound = LAND;
    if (mine)
        keep(g, mine, 0);
    if (first) {
        keep(g, 0, 60);
        g->sound = CHIME;
        note(g, "Lesson one, passed!   /   Now you'll glide further together");
    } else if (h->caught == all)
        note(g, "All five in one go!   /   Auntie Billow has to sit down");
    else {
        char said[80];
        snprintf(said, sizeof said, "Bump! %d of 5 so far   /   Go again from the top step", n);
        note(g, said);
    }
}
void hillGlideInput(Game *g, Cmd c) {
    HillTrip *h = &g->hill;
    if (c.hit & (B | START | SELECT)) { // Straight down, and no harm done
        touchDown(g);
        return;
    }
    const float push = clamp(c.x + c.turn + (c.held & RIGHT ? 1 : 0) - (c.held & LEFT ? 1 : 0), -1, 1);
    h->air++;
    h->flap -= h->flap > 0;
    h->warm -= h->warm > 0;
    const bool every = h->caught == (1u << HILL_CLOCKS) - 1; // That's the lot. In to land
    if (c.hit & (A | Y) && !h->flap && !every) {
        if (h->flaps) {
            h->flaps--;
            h->flap = 30;
            h->vy = 2.5f;
            g->sound = RUSTLE;
        } else
            note(g, "Out of puff!   /   Look for the warm air");
    }
    h->vy += (h->vy > (every ? -2.4f : -.72f) ? -3.1f : 1) * DT;
    for (int i = 0; i < WARM_SPOTS && !every; i++)
        if (dist(h->x - warmSpots[i].x, h->z - warmSpots[i].z) < warmSpots[i].r) {
            h->vy = fminf(2.7f, h->vy + 14 * DT);
            if (!h->warm)
                g->sound = CHIME;
            h->warm = 40;
            h->flaps = HOP_FLAPS;
        }
    h->bank += .1f * (push - h->bank);
    h->yaw = remainderf(h->yaw + 2.15f * h->bank * DT, 2 * PI);
    // The hill only goes so far. The wind turns you round at the edge
    const float out = dist(h->x / (HILL_WIDE - 2.5f), h->z / (HILL_DEEP - 3));
    if (out > .86f) {
        const float home = remainderf(atan2f(-h->x, -h->z) - h->yaw, 2 * PI);
        h->yaw = remainderf(h->yaw + clamp(home, -1, 1) * (out - .86f) * 14 * DT, 2 * PI);
    }
    h->x += 5.1f * sinf(h->yaw) * DT, h->z += 5.1f * cosf(h->yaw) * DT;
    const float far = dist(h->x / (HILL_WIDE - 1.5f), h->z / (HILL_DEEP - 1.5f));
    if (far > 1)
        h->x /= far, h->z /= far;
    h->y = fminf(8.4f, h->y + h->vy * DT);
    h->beat += (h->flap ? 14 : h->vy > 0 ? 7 : 2) * DT;
    for (int i = 0; i < HILL_CLOCKS; i++) {
        const HillPoint *k = hillClocks + i;
        if (h->caught & 1u << i || dist(dist(h->x - k->x, h->z - k->z), h->y - k->y) > k->r)
            continue;
        h->caught |= 1u << i;
        g->sound = BAND_NOTE;
        g->band.note = 2 + __builtin_popcount(h->caught);
        char said[60];
        snprintf(said, sizeof said, "Poof!   /   %d of 5", __builtin_popcount(h->caught));
        note(g, said);
    }
    if (h->y <= .1f)
        touchDown(g);
}

// ---- Lesson two
static void sendUp(Game *g, int k) {
    HillTrip *h = &g->hill;
    if (h->fetch) {
        note(g, "One thing at a time   /   That's what Auntie Billow says");
        return;
    }
    h->fetch = k + 1;
    h->left = FETCH_TICKS;
    h->carrying = false;
    g->sound = BIRD;
}
static void broughtBack(Game *g) {
    static const char *const got[HILL_FINDS] = {
        "A kite! It's been up that tree so long that it's got a nest in it. Nobody's home. It's a very NICE nest, though.",
        "Auntie Billow's reading glasses. The scarecrow's been wearing them. It's read the same page of the sky for forty years.",
        "A left boot, from the middle of the pond. There's a frog in it. The frog's coming too, and there's no use arguing.",
        "A pair of very big bloomers, from the top of the flagpole. They'd been flying there all along. People used to SALUTE them.",
        "The lid of the teapot, off the roof of the birdhouse. The birds have been using it for a hat stand."};
    HillTrip *h = &g->hill;
    const int k = h->fetch - 1;
    h->fetch = 0;
    h->carrying = false;
    if (k == 1 && !h->turnip) { // Somebody had to say 'fetch the round one'
        h->turnip = true;
        g->sound = TONE_LOW;
        note(g, "That's a turnip   /   Lovely turnip. Send her up again");
        return;
    }
    const bool last = (g->p.hop & EVERY_FIND) == (EVERY_FIND & ~((unsigned)FIND_FETCHED << k));
    keep(g, (unsigned)FIND_FETCHED << k, last ? 60 : 15);
    g->sound = CHIME;
    if (g->page == PLAY)
        sayHill(g, HILL_FIND + k, got[k]);
    else
        note(g, "She's brought it back!");
}

// ---- Lesson three
bool hillWindy(const Game *g) {
    return g->hill.wind % WIND_EVERY >= WIND_EVERY - WIND_BLOWS;
}
static void puffAt(Game *g, int k) {
    HillTrip *h = &g->hill;
    if (h->taking[k] || h->puff)
        return;
    h->puff = BREATH_TICKS;
    h->target = k;
    g->sound = RUSTLE;
}
HillPoint roadLampTop(int k) {
    return (HillPoint){postLamps[k].x + 1.9f, 2.3f, postLamps[k].z, .22f};
}
void puffRoad(Game *g, int k) {
    if (!g->hill.puff && g->hill.here) {
        g->hill.puff = BREATH_TICKS;
        g->hill.target = k;
        g->sound = RUSTLE;
    }
}
static void lampTick(Game *g) {
    static const char *const out[] = {"Out it goes!   /   Puff as soon as the wind's gone by", "Pfff. Out again   /   It needs a moment to take"};
    HillTrip *h = &g->hill;
    h->wind++;
    if (h->puff && --h->puff == 8) {
        h->taking[h->target] = LAMP_TAKES;
        g->sound = CHIME;
    }
    bool blown = false;
    for (int i = 0; i < HILL_LAMPS; i++) {
        if (!h->taking[i])
            continue;
        if (hillWindy(g)) {
            h->taking[i] = 0;
            blown = true;
        } else if (!--h->taking[i]) {
            const bool last = (g->p.hop & EVERY_HILL_LAMP) == (EVERY_HILL_LAMP & ~((unsigned)LAMP_LIT << i));
            keep(g, (unsigned)LAMP_LIT << i, last ? 60 : 10);
            g->sound = last ? BELL : CHIME;
            note(g, last ? "Lesson three, passed!   /   She'll be your lamp in the dark" : "That one's taken   /   It'll stay lit now");
        }
    }
    if (blown) {
        g->sound = TONE_LOW;
        note(g, TURN(out));
    }
}

// ---- How big would you like to be?
static void openTall(Game *g) {
    g->page = HILL_TALL;
    g->hill.little = !cinderGrown(&g->p);
    g->sound = UI;
    g->notice = 0;
}
void growCinder(Game *g, bool grown) {
    const bool first = !(g->p.hop & STOOD_TALL), change = cinderGrown(&g->p) != grown;
    if (first)
        keep(g, STOOD_TALL, 100);
    g->p.hop = grown ? g->p.hop | GROWN_UP : g->p.hop & ~(unsigned)GROWN_UP;
    g->save = 1;
    if (change)
        g->hill.growing = GROW_TICKS;
    g->sound = change ? TRUE_NOTE : CHIME;
}
void hillTallInput(Game *g, unsigned hit) {
    HillTrip *h = &g->hill;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (hit & (LEFT | RIGHT | L | R)) {
        h->little = !h->little;
        g->sound = UI;
    }
    if (!(hit & A))
        return;
    const bool grown = !h->little;
    growCinder(g, grown);
    sayHill(g, TALL_POST, withName(&g->p, grown ? "Up on tiptoe, and that's taller than the DOOR! Auntie Billow writes it down. '%s. Big.' And then she blows her nose. You can always change your minds." : "Heels down, chin up, and a very small mark. Auntie Billow writes it down. '%s. Just right.' She underlines it. You can always change your minds."));
}

void sayHill(Game *g, int site, const char *line) {
    g->dialog = site;
    g->page = TALK;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
static void overTheStile(Game *g, int area, float x, float z, float yaw) {
    const int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
const char *hillVisit(Game *g, int site) {
    static const char *const board[] = {"THE DRAGON POST. FLYING SCHOOL. Ups, 9 till 12. Downs, any time.", "Somebody's added, underneath, 'PLEASE LAND ON THE GRASS AND NOT ON AUNTIE BILLOW.'",
                                        "There's a list of names, all the way down and round the back. Ember. Tuppence. Old Soot. Cinder. Biscuit. Cinder. Moth. Cinder."};
    if (site == HILL_STILE) {
        overTheStile(g, HOP_HILL, 0, -18.4f, 0);
        if (!(g->p.hop & SAW_HILL)) {
            keep(g, SAW_HILL, 20);
            note(g, "Hop Hill   /   You can see for miles, and there's a breeze");
        }
        return NULL;
    }
    if (site == HILL_OUT) {
        overTheStile(g, BACK_YARD, -8, 1.5f, PI / 2);
        return NULL;
    }
    if (site == BILLOW)
        return billow(g);
    if (site == TOP_STEP) {
        takeOff(g);
        return NULL;
    }
    if (site == TALL_POST) {
        if (lessonsPassed(&g->p)) {
            openTall(g);
            return NULL;
        }
        g->sound = RUSTLE;
        return "It's a measuring post, with marks all the way up. They nearly all say Cinder. The top one's taller than a door. Three lessons first, says a note.";
    }
    if (site == HILL_BOARD) {
        g->sound = RUSTLE;
        return TURN(board);
    }
    if (site >= HILL_FIND && site < HILL_FIND + HILL_FINDS)
        sendUp(g, site - HILL_FIND);
    if (site >= HILL_LAMP && site < HILL_LAMP + HILL_LAMPS)
        puffAt(g, site - HILL_LAMP);
    return NULL;
}

// ---- What she's up to
static void herTurn(HillTrip *h, float want, float most) {
    const float turn = clamp(remainderf(want - h->yaw, 2 * PI), -most, most);
    h->yaw = remainderf(h->yaw + turn, 2 * PI);
    h->bank += clamp(-turn * 9 - h->bank, -.05f, .05f);
}
static void herWay(HillTrip *h, float x, float y, float z, float pace) {
    const float dx = x - h->x, dz = z - h->z, d = dist(dx, dz), step = fminf(d * 4, pace) * DT;
    if (d > .02f)
        h->x += dx / d * step, h->z += dz / d * step;
    h->y += clamp(y - h->y, -5 * DT, 5 * DT);
    if (d > .3f)
        herTurn(h, atan2f(dx, dz), .17f);
}
void hillTick(Game *g) {
    HillTrip *h = &g->hill;
    const Save *p = &g->p;
    h->growing -= h->growing > 0;
    const bool road = p->area == OLD_ROAD || p->area == WARM_ROCK;
    if (p->area != HOP_HILL && !road) {
        h->here = false;
        h->fetch = h->puff = 0;
        memset(h->taking, 0, sizeof h->taking);
        if (g->page != PLAY || !canFetch(p) || !following(p, BELLWING) || !outside(p->area) || p->hop & BROUGHT_ONE || g->fight.conflict || p->riding || !g->moving)
            return;
        if (++h->stroll < 60 * 70) // She's having a look round
            return;
        static const int nice[] = {STARBLOOM, COMB, TROUT, STARBLOOM, SKY_GLASS};
        const int what = nice[(p->clock / 97 + p->xp) % COUNT(nice)];
        h->stroll = 0;
        if (!changeStock(&g->p, what, 1))
            return;
        keep(g, BROUGHT_ONE, 5);
        g->sound = BIRD;
        char said[90];
        snprintf(said, sizeof said, "%s's brought you something   /   %s", called(p), item(what)->name);
        note(g, said);
        return;
    }
    const float side = p->yaw - 1.15f, r = cinderGrown(p) ? 1.75f : 1.2f;
    const float sx = p->x + r * sinf(side), sz = p->z + r * cosf(side);
    if (!h->here) {
        *h = (HillTrip){.here = true, .x = sx, .z = sz, .yaw = p->yaw, .again = h->again, .growing = h->growing, .stroll = h->stroll, .turnip = h->turnip};
    }
    if (g->page != PLAY && g->page != TALK)
        return;
    if (g->page == PLAY && !road)
        lampTick(g);
    if (road && h->puff && --h->puff == 8 && !crinkleShooed(g, h->target))
        lightPost(g, h->target);
    h->beat += 7 * DT;
    if (h->fetch) { // Up, have a rummage, and back
        const HillPoint *k = hillFinds + h->fetch - 1;
        h->settled = 0;
        --h->left;
        if (h->left > FETCH_TICKS - FETCH_OUT) {
            herWay(h, k->x, k->y - .5f, k->z, 13);
        } else if (h->left > FETCH_TICKS - FETCH_OUT - FETCH_WAIT) {
            herWay(h, k->x, k->y - .5f + .2f * sinf(h->left * .4f), k->z, 9);
            h->carrying = h->left < FETCH_TICKS - FETCH_OUT - FETCH_WAIT / 2;
        } else
            herWay(h, sx, 1, sz, 13);
        if (h->left <= 0)
            broughtBack(g);
        return;
    }
    if (h->puff) {
        const HillPoint far = roadLampTop(h->target), *k = road ? &far : hillLamps + h->target;
        h->settled = clamp(h->settled - .08f, 0, 1);
        const float out = road ? -PI / 2 : atan2f(-k->x, -k->z) + 1.1f; // To one side, so that you can see
        const float bx = k->x + 1.3f * sinf(out), bz = k->z + 1.3f * cosf(out);
        const bool there = dist(bx - h->x, bz - h->z) <= .3f; // Look where she's going, and then at the lamp
        herWay(h, bx, k->y - (cinderGrown(p) ? 1.5f : .75f), bz, 9);
        if (there)
            herTurn(h, atan2f(k->x - h->x, k->z - h->z), .17f);
        return;
    }
    const float d = dist(sx - h->x, sz - h->z);
    const bool sitting = d < .5f && !g->moving;
    h->settled = clamp(h->settled + (sitting ? .025f : -.07f), 0, 1);
    herWay(h, sx, 1.05f * (1 - h->settled), sz, 9.5f);
    if (sitting)
        herTurn(h, atan2f(p->x - h->x, p->z - h->z), .05f);
}
