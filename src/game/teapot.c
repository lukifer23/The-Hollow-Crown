#include "game.h"
#include "conversations.h"

#define TURN(words) words[g->teapot.again++ % COUNT(words)]

int teaCaught(const Save *p) {
    return __builtin_popcount(p->teapot & ALL_TEA);
}
int bestRings(const Save *p) {
    return p->teapot >> BEST_RINGS & 15;
}
bool potReady(const Save *p) {
    return (p->teapot & POT_KIT) == POT_KIT;
}
bool potOpen(const Save *p) { // Nought has something to say about it
    return p->isles & LOOKED_UP;
}
bool validTeapot(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)TEAPOT_BITS & ~(unsigned)ASKED_POT, ASKED_POT},
                                        {KETTLE_ON, POT_KIT},
                                        {ABOARD_POT, KETTLE_ON},
                                        {SAW_HALFWAY | 15u << BEST_RINGS, ABOARD_POT},
                                        {MET_MIZZLE, SAW_HALFWAY},
                                        {SHEEP_HOME, MET_MIZZLE},
                                        {FOUND_FIFTH, SHEEP_HOME},
                                        {FIFTH_UP, FOUND_FIFTH}};
    unsigned k = p->teapot;
    if (k & ~(unsigned)TEAPOT_BITS || bestRings(p) > POT_RINGS)
        return false;
    if (k && !potOpen(p))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if (!k && p->tracked == Q_TEAPOT && !hasLead(p, Q_TEAPOT))
        return false;
    return (p->area != TEAPOT_ROOM || k & ABOARD_POT) && (p->area != HALFWAY || k & SAW_HALFWAY);
}
bool teapotOpen(const Save *p, int site) {
    unsigned k = p->teapot;
    if (site >= TEA_BALL && site < TEA_BALL + TEA_BALLS)
        return k & ASKED_POT && !(k & (unsigned)CAUGHT_TEA << (site - TEA_BALL));
    if (site == POT_SPARK)
        return k & ASKED_POT && !(k & GOT_SPARK);
    if (site == TEA_LEAF)
        return k & ASKED_POT && !(k & GOT_TEA_LEAF);
    if (site == POT_STEP)
        return k & ASKED_POT;
    if (site >= FOLD_SHEEP && site < FOLD_SHEEP + CLOUD_SHEEP)
        return k & SHEEP_HOME;
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought where the others are"},
                            "There are four stars over Brindlewick now. If you listen, you can hear them. They're saying, 'Where's EVERYBODY ELSE?'",
                            "Fly up with Rime, from the lamp on the White Spine. Nought is in the middle, next to the tea cozy."};
static const Chapter kit[] = {
    {1, {0, TEA_BALL, "Catch a ball of tea"}, "Nought's house isn't a house. It's a TEAPOT with a cozy on. It only needs tea, a leaf and a light, and then it goes. Goes WHERE?",
     "Three balls of tea are floating about, over the islands. Stand under one and press Y. You hardly weigh anything."},
    {1, {0, TEA_LEAF, "Fetch the biggest tea leaf"}, "We've got the water. It was already tea, but Nought says that you can never have too much tea in the tea.",
     "Go west from Nought's house, to the island with the bucket. The leaf is as big as a blanket. Jump across."},
    {1, {0, POT_SPARK, "Fetch a light for the fire"}, "Tea, and more tea. All it wants now is something to light it with.",
     "Go north. The star on the bent post left its warm patch behind, and it's still glowing."}};
static const Chapter kettle = {1, {0, POT_STEP, "Put the kettle on"},
                               "Water, a leaf and a light. Nought has gone and got a hat, and won't say why.",
                               "The little step is by Nought's front door, on the left of the mat."};
static const Chapter board = {1, {0, POT_STEP, "Climb aboard"},
                              "The cozy came off, just like a hat! It's blue and white and it's got STARS on. And it isn't touching the ground.",
                              "Use the little step, by the front door. It's a front door in a teapot now."};
static const Chapter steer = {1, {0, POT_WHEEL, "Take the big spoon"},
                              "It's lovely in here. There's a stove, and a hammock, and a map with nothing on it yet.",
                              "The big spoon at the front is what steers. Up, down, left and right. You can't crash. Sheep are soft."};
static const Chapter flyOut = {1, {0, POT_WHEEL, "Fly to Halfway Rock"},
                               "There's somebody on an island out there, waving. Or it might be a mushroom.",
                               "Climb aboard the teapot and take the big spoon."};
static const Chapter meet = {1, {0, MIZZLE, "Say hello to Mizzle"},
                             "This is Halfway Rock. Nobody can remember what it's halfway to. There are clouds here, and they've got LEGS.",
                             "Mizzle has purple hair and a crook, outside the hut that used to be an umbrella."};
static const Chapter herd = {1, {0, FOLD_GAP, "Bring the cloud sheep home"},
                             "Mizzle has six cloud sheep, and they've all blown out of the fold. They aren't naughty. They're just light.",
                             "Walk up behind one, and it'll trot away from you. Point yourself at the gap in the fence. They know the way, really."};
static const Chapter sums = {1, {0, FOLD_SHEEP + FIFTH_SHEEP, "Count the legs"},
                             "All in! Mizzle counted them, and then counted them again. Six sheep went out. SEVEN came back.",
                             "Sheep have four legs. Go round and count. One of them is trying very hard not to laugh."};
static const Chapter tell = {1, {0, NOUGHT, "Bring number five home"},
                             "FIVE legs! It isn't a sheep at all. It's been one for three hundred years, and it says the grass is quite nice.",
                             "Fly the teapot back, and tell Nought. The star is coming with you. It wants to steer."};
static const Chapter done = {0, {0, -1, "Five stars over Brindlewick"},
                             "Five! The signpost on Halfway Rock has four arrows on it, and every one's been crossed out by somebody with five points. So that's where to look.",
                             "The teapot will take you back to Halfway Rock any time. Mizzle's sheep would like to get out again."};
// clang-format on
const Chapter *teapotChapter(const Save *p) {
    unsigned k = p->teapot;
    if (!(k & ASKED_POT))
        return &ask;
    if (!(k & KETTLE_ON)) {
        if (teaCaught(p) < TEA_BALLS) {
            static Chapter ball;
            ball = kit[0];
            for (int i = TEA_BALLS - 1; i >= 0; i--)
                if (!(k & (unsigned)CAUGHT_TEA << i))
                    ball.task.site = TEA_BALL + i;
            return &ball;
        }
        return !(k & GOT_TEA_LEAF) ? kit + 1 : !(k & GOT_SPARK) ? kit + 2 : &kettle;
    }
    if (!(k & ABOARD_POT))
        return &board;
    if (!(k & SAW_HALFWAY))
        return p->area == TEAPOT_ROOM ? &steer : &flyOut;
    if (!(k & MET_MIZZLE))
        return &meet;
    if (!(k & SHEEP_HOME))
        return &herd;
    return !(k & FOUND_FIFTH) ? &sums : !(k & FIFTH_UP) ? &tell : &done;
}
// NULL when it's somebody else's business.
const Task *teapotTask(const Save *p, int quest) {
    bool here = p->area == HALFWAY || p->area == TEAPOT_ROOM;
    if (quest != Q_TEAPOT || completed(p, Q_TEAPOT))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!potOpen(p))
        return here ? roadTo(p->area, STARLESS) : islesTask(p, Q_STARS);
    const Task *next = &teapotChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const char *teapotHint(const Game *g, int quest) {
    const Task *t = teapotTask(&g->p, quest);
    const Chapter *c = teapotChapter(&g->p);
    if ((g->p.area == HALFWAY || g->p.area == TEAPOT_ROOM) && (!t || t->site != c->task.site))
        return g->p.area == HALFWAY ? "The teapot is parked at the south end. It'll take you back to Nought's." : "The big spoon flies you to Halfway Rock. The round door is the way out.";
    return t && t->site == c->task.site ? c->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.teapot |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_TEAPOT);
    return line;
}
// Something Nought has to say about it, or nothing, and then it's back to hide-and-seek.
const char *noughtPot(Game *g) {
    Save *p = &g->p;
    unsigned k = p->teapot;
    if (!potOpen(p) || g->isle.hid)
        return NULL;
    if (!(k & ASKED_POT))
        return learn(g, ASKED_POT, GUEST_CALL,
                     "They want their friends, and it's too far to jump. Can you keep a secret? This isn't a house. It's a TEAPOT. It only wants tea, a leaf and a light.");
    if (!(k & KETTLE_ON)) {
        int n = teaCaught(p);
        return n < TEA_BALLS         ? n ? "That's the way! Up, and GULP. No, don't drink it. Put it in the pot. You can drink it when we get there."
                                         : "The tea floats off if you don't keep an eye on it. There are three balls of it about. Jump up under each one. Mind, it's hot."
               : !(k & GOT_TEA_LEAF) ? "Now a leaf. A big one. There's one on the WEST island that I've been using to keep the rain off. It's never rained."
               : !(k & GOT_SPARK)    ? "And a light. That star left its warm patch on the bent post, up NORTH. Stars never put anything away."
                                     : "Tea, leaf, light. Off you go, put the kettle on! It's the little step, by the door. I'll hold on to my hat. I'll hold on to my HOUSE.";
    }
    if (!(k & ABOARD_POT))
        return "Three hundred years I've lived in that, and I never once saw the outside of it. Isn't it BLUE? Hop in. You're driving. I haven't got a license.";
    if (!(k & SAW_HALFWAY))
        return "Take hold of the big spoon and point it at something. There's Halfway Rock, to start with. Say hello to Mizzle. Shut the lid after you!";
    if (!(k & FOUND_FIFTH))
        return k & SHEEP_HOME ? "SEVEN? Mizzle has only ever had six. Now, I'm not allowed to help. But I do know how many points there are on a star."
                              : "Has Mizzle still got the sheep? I knitted this scarf out of those sheep. That's why it won't hang down.";
    if (!(k & FIFTH_UP)) {
        gainExperience(p, 120);
        g->teapot.rising = RISING_TICKS;
        return learn(g, FIFTH_UP, BELL,
                     "A SHEEP! For three hundred years! Well, up you go, my duck. FIVE! And this is for you. It's a small tea cozy. It fits a small teapot, or a head.");
    }
    return NULL;
}
static const char *kettleOn(Game *g) {
    if (!potReady(&g->p)) {
        g->sound = UI;
        return "There's a stove under here that nobody's lit for a long time. It still needs three balls of tea, a very big leaf, and something to light it with.";
    }
    g->teapot.page = 1;
    g->teapot.turning = 0;
    g->sound = RUSTLE;
    leadQuest(g, Q_TEAPOT);
    return potLine(1);
}
const char *potLine(int page) {
    static const char *const words[POT_PAGES] = {
        "In goes the tea. In goes the leaf. You blow on the light, and pop it underneath. Nothing happens. 'Give it a minute,' says Nought. 'It's been asleep.'",
        "The windows rattle. The doormat walks off. Somewhere right down at the bottom, something very old says, 'Glug.'",
        "Then it WHISTLES! All the grass lies down flat. Every star in the sky, and there are four, says 'What was THAT?'",
        "And the cozy goes up, just like a hat! It's a TEAPOT! It's big and round, and blue and white, and it hasn't got any wheels.",
        "'Hello, you,' says Nought, and gives it a pat. It isn't touching the ground. It's about this much off it. 'Well? Who's driving?'"};
    return words[(int)clamp(page - 1, 0, POT_PAGES - 1)];
}
bool potScene(const Game *g) {
    return g->page == TALK && g->dialog == POT_STEP && g->teapot.page > 0;
}
bool potNext(Game *g) {
    if (!potScene(g))
        return false;
    g->speaking = 0;
    g->teapot.turning = 0;
    if (++g->teapot.page <= POT_PAGES) {
        snprintf(g->msg, sizeof g->msg, "%s", potLine(g->teapot.page));
        g->sound = g->teapot.page == 3 ? BIRD : g->teapot.page == 4 ? BELL : UI;
        return true;
    }
    g->teapot.page = 0;
    g->page = PLAY;
    if (!(g->p.teapot & KETTLE_ON)) {
        learn(g, KETTLE_ON, TRUE_NOTE, NULL);
        gainExperience(&g->p, 40);
    }
    return true;
}

// ---- The way there. You've already arrived, if anybody asks. This is only how.
static void land(Game *g, int area) {
    if (area == UM)
        enter(g, UM, 0, -11.2f), g->p.yaw = g->face = 0;
    else if (area == TOPSY)
        enter(g, TOPSY, 0, -11.2f), g->p.yaw = g->face = 0;
    else if (area == DAWDLE)
        enter(g, DAWDLE, 0, -11.2f), g->p.yaw = g->face = 0;
    else if (area == DRIP_END)
        enter(g, DRIP_END, 0, -11.2f), g->p.yaw = g->face = 0;
    else if (area == HALFWAY)
        enter(g, HALFWAY, 0, -9), g->p.yaw = g->face = 0;
    else
        enter(g, STARLESS, -4.9f, 3.2f), g->p.yaw = g->face = 2.6f, g->isle = (IsleGame){.ground = {-4.9f, 3.2f}};
}
void takeSpoon(Game *g, int area) {
    land(g, area);
    if (area == HALFWAY)
        g->p.teapot |= SAW_HALFWAY;
    if (area == DRIP_END)
        g->p.wave |= SAW_DRIP_END;
    if (area == DAWDLE)
        g->p.playtime |= SAW_DAWDLE;
    if (area == TOPSY)
        g->p.topsy |= SAW_TOPSY;
    if (area == UM)
        g->p.um |= SAW_UM;
    g->save = 1;
    g->teapot = (TeapotTrip){.gone = 1, .to = area};
    g->page = POT_FLIGHT;
    g->sound = BIRD;
}
bool potFlying(const Game *g) {
    return g->page == POT_FLIGHT && g->teapot.gone > 0;
}
static void arrive(Game *g) {
    TeapotTrip *t = &g->teapot;
    char line[80];
    bool best = t->rings > bestRings(&g->p);
    if (best)
        g->p.teapot = (g->p.teapot & ~(15u << BEST_RINGS)) | (unsigned)t->rings << BEST_RINGS;
    g->save |= best;
    snprintf(line, sizeof line, "%s   /   %d of %d rings%s", places[g->p.area].name, t->rings, POT_RINGS, t->rings == POT_RINGS ? "! Every one" : best ? ", your best yet" : "");
    t->gone = 0;
    g->page = PLAY;
    // Flight runs on its own page. Rejoin the island from this landing,
    // even if the traveler skipped the rings with B on the first tick.
    updateCamera(g, true);
    g->sound = CHIME;
    note(g, line);
}
void flyPot(Game *g, Cmd c) {
    TeapotTrip *t = &g->teapot;
    if (!t->gone) {
        g->page = PLAY;
        return;
    }
    if (c.hit & (B | START | SELECT)) { // It knows the way
        arrive(g);
        return;
    }
    float x = clamp(c.x + c.turn + !!(c.held & RIGHT) - !!(c.held & LEFT), -1, 1), y = clamp(c.z + !!(c.held & UP) - !!(c.held & DOWN), -1, 1);
    t->vx += (x * .026f - t->vx) * .12f;
    t->vy += (y * .021f - t->vy) * .12f;
}
static void flightTick(Game *g) {
    TeapotTrip *t = &g->teapot;
    t->x = clamp(t->x + t->vx, -1, 1);
    t->y = clamp(t->y + t->vy, -.75f, .75f);
    t->baa -= t->baa > 0;
    for (int k = 0; k < POT_RINGS; k++)
        if (t->gone == ringTick(k)) {
            Point r = steamRing(k);
            if (dist(t->x - r.x, t->y - r.z) < .3f) {
                t->through |= 1u << k;
                t->rings++;
                g->sound = t->rings == POT_RINGS ? BELL : CHIME;
            }
        }
    for (int k = 0; k < FLIGHT_SHEEP; k++)
        if (t->gone == skySheepTick(k)) {
            Point s = skySheep(k, t->gone);
            float dx = t->x - s.x, dy = t->y - s.z, d = dist(dx, dy);
            if (d < .24f) { // Boing. Sorry. Baa.
                t->baa = BAA;
                t->vx = .03f * (d > .01f ? dx / d : 1);
                t->vy = .024f * (d > .01f ? dy / d : 0);
                g->sound = TONE_LOW;
            }
        }
    if (++t->gone > FLIGHT_LONG)
        arrive(g);
}

// ---- Halfway Rock
int sheepIn(const Game *g) {
    int n = 0;
    for (int k = 0; k < CLOUD_SHEEP; k++)
        n += g->teapot.sheep[k].in;
    return n;
}
bool herding(const Game *g) {
    return g->p.area == HALFWAY && g->teapot.grazing && (g->teapot.out || ((g->p.teapot & MET_MIZZLE) && !(g->p.teapot & SHEEP_HOME)));
}
static void scatter(Game *g) {
    static const Point start[CLOUD_SHEEP] = {{-4.6f, -3.2f}, {3.4f, -4.4f}, {10, 2}, {-9.4f, -6}, {5.2f, -9}, {.6f, -1.6f}, {-2, -6.4f}};
    TeapotTrip *t = &g->teapot;
    bool home = g->p.teapot & SHEEP_HOME && !t->out;
    for (int k = 0; k < CLOUD_SHEEP; k++) {
        bool gone = k == FIFTH_SHEEP && g->p.teapot & FOUND_FIFTH; // There were only ever six
        Point at = home || gone ? sheepStand(k) : start[k];
        t->sheep[k] = (CloudSheep){.x = at.x, .z = at.z, .face = home ? PI : k * 1.9f, .in = home || gone};
    }
    t->grazing = true;
}
static void shepherd(Game *g) {
    TeapotTrip *t = &g->teapot;
    Save *p = &g->p;
    bool working = herding(g);
    int before = sheepIn(g);
    for (int k = 0; k < CLOUD_SHEEP; k++) {
        CloudSheep *s = t->sheep + k;
        float wantX = 0, wantZ = 0;
        s->hop -= s->hop > 0;
        if (s->in) { // To its own spot, and there it stays
            Point at = sheepStand(k);
            float dx = at.x - s->x, dz = at.z - s->z, d = dist(dx, dz);
            if (d > .08f)
                wantX = dx / d * fminf(1.6f, 2 * d), wantZ = dz / d * fminf(1.6f, 2 * d);
        } else {
            float dx = s->x - p->x, dz = s->z - p->z, d = dist(dx, dz);
            Point aim = sheepAim(s->x, s->z);
            float gx = aim.x - s->x, gz = aim.z - s->z, gd = fmaxf(.01f, dist(gx, gz)), out = dist(s->x, s->z);
            if (working && aim.z == FOLD_Z && s->z > FOLD_Z - FOLD_ROUND - 1) { // It's in the gap. It knows the rest
                wantX = 1.5f * gx / gd, wantZ = 1.5f * gz / gd;
            } else if (working && d < 3.6f) { // Away from you, and a bit toward home, because it's nearly teatime
                float push = 2.9f * (1 - d / 3.6f) + 1.3f, u = d > .01f ? dx / d : 0, v = d > .01f ? dz / d : 1;
                bool edge = out > HALF_ROUND - 2.4f; // Nowhere left to go, so it nips back past you
                bool homeward = edge || u * gx / gd + v * gz / gd > -.2f;
                float pull = edge ? 3 : gd < 5 ? 1.5f : .9f;
                wantX = u + (homeward ? pull * gx / gd : 0), wantZ = v + (homeward ? pull * gz / gd : 0);
                float n = fmaxf(.01f, dist(wantX, wantZ));
                wantX *= push / n, wantZ *= push / n;
                if (!s->hop)
                    s->hop = 24;
            } else { // Grass. It's quite nice.
                float a = g->poseTime * DT * .23f + k * 2.4f;
                wantX = .22f * sinf(a), wantZ = .22f * cosf(a * 1.3f);
            }
        }
        s->vx += (wantX - s->vx) * .14f, s->vz += (wantZ - s->vz) * .14f;
        float nx = s->x + s->vx * DT, nz = s->z + s->vz * DT;
        for (int j = 0; j < CLOUD_SHEEP; j++) // They bounce off each other
            if (j != k && !s->in) {
                float dx = nx - t->sheep[j].x, dz = nz - t->sheep[j].z, d = dist(dx, dz);
                if (d < .95f && d > .01f)
                    nx += dx / d * .02f, nz += dz / d * .02f;
            }
        if (s->in || !halfwaySolid(nx, s->z, .4f, 0))
            s->x = nx;
        if (s->in || !halfwaySolid(s->x, nz, .4f, 0))
            s->z = nz;
        if (dist(s->vx, s->vz) > .12f)
            s->face += clamp(remainderf(atan2f(s->vx, s->vz) - s->face, 2 * PI), -.12f, .12f);
        else if (s->in)
            s->face += clamp(remainderf(PI - s->face, 2 * PI), -.05f, .05f);
        if (working && !s->in && dist(s->x, s->z - FOLD_Z) < FOLD_ROUND - .5f)
            s->in = true;
    }
    int now = sheepIn(g);
    if (!working || now == before)
        return;
    g->sound = CHIME;
    if (now < CLOUD_SHEEP) {
        char line[64];
        snprintf(line, sizeof line, "In it goes!   /   %d in the fold", now - !!(p->teapot & FOUND_FIFTH));
        note(g, line);
        return;
    }
    if (t->out) {
        t->out = false;
        note(g, "All in!   /   They'd like to do that again");
        return;
    }
    gainExperience(p, 60);
    learn(g, SHEEP_HOME, TRUE_NOTE, NULL);
    note(g, "All in!   /   Wait. How many was that?");
}
static const char *mizzle(Game *g) {
    static const char *const after[] = {"Six sheep and one hole in the fence, just the shape of a star. I'm not mending it. Somebody might want to come back.",
                                        "It used to win prizes, that sheep. BEST LEGS, three years running. I did wonder.",
                                        "That signpost? They all came by here, on the way to hide, giggling. One way each. They crossed it out behind them so nobody'd look."};
    Save *p = &g->p;
    unsigned k = p->teapot;
    g->sound = CHIME;
    if (!(k & MET_MIZZLE))
        return learn(g, MET_MIZZLE, GUEST_CALL,
                     "A visitor! In a TEAPOT! I'm Mizzle. I've got six sheep, and the wind's let them out. Walk up behind one, would you? They run away. Don't take it to heart.");
    if (!(k & SHEEP_HOME)) {
        static const char *const how[] = {"Get round behind them, so they're between you and the gap. No shouting. They float off if you shout.",
                                          "I'd help, but I've got the crook, and somebody has to hold the crook."};
        return TURN(how);
    }
    if (!(k & FOUND_FIFTH))
        return "One, two, three, four, five, six. Seven. I've never been good at sums, but I'm good at SIX. Go and count their legs. It's the only way to be sure.";
    if (g->teapot.out)
        return "Look at them go! They think it's their idea.";
    if (++g->teapot.again % 3 == 0) {
        g->teapot.out = true;
        scatter(g);
        g->sound = RUSTLE;
        return "Shall I leave the gap open, just this once? Oh dear. OH dear. Look at that, they're all out. Would you mind? They do love it when you chase them.";
    }
    return TURN(after);
}
static const char *countLegs(Game *g, int k) {
    static const char *const four[] = {"One, two, three, four. It's a sheep. It licks your hand. It's like being licked by fog.",
                                       "One, two, three, four. Four legs, and one very cold nose.",
                                       "One, two... it moved. One, two, three, four. A sheep. A proud one.",
                                       "One, two, three, four. It lies down on them all when you've finished, so nobody else can count."};
    Save *p = &g->p;
    if (k != FIFTH_SHEEP)
        return g->sound = UI, four[k % COUNT(four)];
    if (p->teapot & FOUND_FIFTH)
        return g->sound = CHIME, "There's a patch of flat grass here, and a small woolly suit, folded up very neatly.";
    gainExperience(p, 60);
    return learn(g, FOUND_FIFTH, TRUE_NOTE, "One, two, three, four... FIVE. 'FOUND me!' Off comes the wool. 'Was it the legs? It was the legs. I TOLD them it'd be the legs.'");
}
static const char *signpost(Game *g) {
    static const char *const words[] = {"Four arrows, for four islands. Somebody with five points has crossed them all out. NOT HERE. NOT HERE EITHER. COLD. And, very small, OH ALL RIGHT, HERE.",
                                        "Under the paint you can nearly read what they used to say. One of them has a wave on it. One has a bell. One's upside down."};
    static const char *const later[] = {"Somebody's stuck a gold star over the crosses, on the arrow with a wave on it. That's ONE.", "One has a bell on it. One's upside down. And there's one that nobody can read."};
    g->sound = UI;
    return g->p.wave & SIXTH_UP ? TURN(later) : TURN(words);
}
static const char *skyMap(const Save *p) {
    unsigned k = p->teapot;
    if (p->wave & SAW_DRIP_END)
        return p->wave & SIXTH_UP ? "Drip End's on the map now, with the sea drawn in upside down. You add a very small lighthouse, and a smile. Three lines still go off the edges."
                                  : "You draw Drip End. Then you turn the pencil over and draw the sea.";
    return !(k & SAW_HALFWAY)   ? "A great big map of the sky, with nothing on it. Somebody's written in the corner. 'DRAW IT YOURSELF. THAT'S THE FUN BIT.'"
           : !(k & FOUND_FIFTH) ? "You draw Halfway Rock on the map, and a sheep. You draw six more sheep. It's a very good map now."
                                : "Nought's island, and Halfway Rock. And four lines going off the edges, the same way as the arrows on the signpost. There's a lot of map left.";
}
const char *teapotVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->teapot;
    if (site >= TEA_BALL && site < TEA_BALL + TEA_BALLS)
        return g->sound = UI, "A ball of tea, about as big as a melon, going round very slowly. It's just too high to reach. Stand under it and jump!";
    if (site >= FOLD_SHEEP && site < FOLD_SHEEP + CLOUD_SHEEP)
        return countLegs(g, site - FOLD_SHEEP);
    switch (site) {
    case TEA_LEAF:
        return learn(g, GOT_TEA_LEAF, CHIME, "It's as big as a blanket, and it smells like four o'clock. You roll it up and put it under your arm. It sticks out at both ends.");
    case POT_SPARK:
        return learn(g, GOT_SPARK, CHIME, "There's a warm patch on the post, just the shape of a star. You scoop it up. It sits in your hand, and giggles, and goes on glowing.");
    case POT_STEP:
        if (!(k & KETTLE_ON))
            return kettleOn(g);
        enter(g, TEAPOT_ROOM, 0, -3.2f);
        if (!(k & ABOARD_POT)) {
            learn(g, ABOARD_POT, TRUE_NOTE, NULL);
            note(g, "It's bigger on the inside. Teapots are");
        }
        g->sound = RUSTLE;
        return NULL;
    case HALF_POT:
        openPotChoice(g);
        return NULL;
    case POT_OUT:
        land(g, STARLESS);
        g->sound = RUSTLE;
        return NULL;
    case POT_WHEEL:
        openPotChoice(g);
        return NULL;
    case STAR_CHART:
        g->sound = UI;
        return skyMap(p);
    case POT_STOVE:
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
        g->save = 1;
        return "There's a teapot on the stove, in the teapot. You try not to think about it, and have a cup. Health, stamina and mana restored.";
    case POT_HAMMOCK: {
        static const char *const sway[] = {"You climb in. It swings one way, and the teapot swings the other. Between you, you're keeping perfectly still.",
                                           "There's a small star drawn on the ceiling, right over the pillow. Under it, it says 'NIGHT NIGHT, WHOEVER YOU ARE.'"};
        g->sound = RUSTLE;
        return TURN(sway);
    }
    case MIZZLE:
        return mizzle(g);
    case RUMBLE:
        g->teapot.rumble = 90;
        g->sound = TONE_LOW;
        {
            static const char *const words[] = {"It's a very small thundercloud. It's the sheepdog. It hasn't moved since you got here. It's keeping an EYE on things.",
                                                "'Rrrrrm,' says Rumble. Six sheep look round. None of them do anything about it.",
                                                "You tickle Rumble underneath. There's a tiny flash, and your hair all stands up. It's delighted."};
            return TURN(words);
        }
    case HALF_SIGN:
        return signpost(g);
    case HALF_WELL: {
        static const char *const words[] = {"It's a well, but it rains UP. You drop a wish in. A minute later it comes out of the top, wet, and goes off to be granted.",
                                            "You look down the well. There's sky at the bottom. There's somebody down there looking up it. They wave when you wave."};
        g->sound = CHIME;
        return TURN(words);
    }
    case HALF_HUT: {
        static const char *const words[] = {"It used to be an umbrella. It says so over the door. 'USED TO BE AN UMBRELLA.' Six little woolly blankets are hung up to dry.",
                                            "You knock. The whole hut folds down a bit, and goes back up again. That's how it says there's nobody in."};
        g->sound = UI;
        return TURN(words);
    }
    case FOLD_GAP:
        g->sound = UI;
        return !(k & MET_MIZZLE)  ? "A round fence with a gap in it, and nobody inside. That's the wrong way round, for a fence."
               : herding(g)       ? "This is the gap. They go in here. Get round behind one, and walk."
                                  : "Everybody's in. They've left the gap open. It's nice to have the choice.";
    }
    return NULL;
}
void teapotTick(Game *g) {
    Save *p = &g->p;
    TeapotTrip *t = &g->teapot;
    if (potScene(g))
        t->turning++;
    t->rumble -= t->rumble > 0;
    t->splash -= t->splash > 0;
    t->rising -= t->rising > 0 && g->page == PLAY;
    if (potFlying(g)) {
        flightTick(g);
        return;
    }
    if (p->area == HALFWAY) {
        if (!t->grazing)
            scatter(g);
        if (g->page == PLAY)
            shepherd(g);
        return;
    }
    t->grazing = t->out = false;
    if (p->area != STARLESS)
        return;
    if (!(p->teapot & ASKED_POT) || g->page != PLAY || g->y < 1.35f)
        return;
    for (int i = 0; i < TEA_BALLS; i++) {
        const Site *s = sites + TEA_BALL + i;
        if (p->teapot & (unsigned)CAUGHT_TEA << i || dist(p->x - s->x, p->z - s->z) > 1.5f)
            continue;
        learn(g, (unsigned)CAUGHT_TEA << i, CHIME, NULL);
        t->splash = 40;
        note(g, teaCaught(p) == TEA_BALLS ? "GULP!   /   That's all three" : "GULP!   /   Got one! It's lovely and warm");
    }
}
