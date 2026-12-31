#include "dungeon.h"
#include "interface.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"

// The bandstand, who's on it, and whatever you're playing.
enum { DECK = 0xc58a56, UPRIGHT = 0xfff0d4, BRASSY = 0xf0b83c, WOODY = 0x9a5a36, TINNY = 0xc9d6e2 };
static const Color rainbow[NOTE_KEYS] = {0xe0573f, 0xf08a3a, 0xf2c83a, 0x8fce58, 0x4fb8a0, 0x5f9ae0, 0x9a7ad8, 0xe07ab8};
static const Color flags[] = {0xffd25a, 0x5fb4e0, 0xe0705a, 0x8fce78, 0xd99cf0};
static const char *const glyphs[NOTE_KEYS] = {"<", "v", ">", "^", "Y", "B", "A", "X"};
static const char *keyLabel(int i) {
    static const char *const notes[NOTE_KEYS] = {"1","2","3","4","5","6","7","8"};
    return TOUCH_UI ? notes[i] : glyphs[i];
}
static const Guest conductor = {3, 3, 3, 2, 2, STILL_SMALL};

static V onGrass(float x, float y, float z) {
    return (V){x, ground(x, z) + y, z};
}
static float deck(void) {
    return ground(STAND_X, STAND_Z) + .42f;
}
static V stoolAt(int k) {
    Point at = bandStool(k);
    return (V){at.x, deck(), at.z};
}
static V edge(int i, float r, float y) {
    float a = (i + .5f) * PI / 4;
    return (V){STAND_X + r * sinf(a), y, STAND_Z + r * cosf(a)};
}
bool onTheStand(const Game *g, int site) {
    return onStage(g, site);
}
static void minim(V at, float s, Color c) {
    limb(at, (V){at.x + .02f, at.y + .1f * s, at.z}, .1f * s, .07f * s, 6, c);
    limb((V){at.x + .08f * s, at.y + .04f, at.z}, (V){at.x + .09f * s, at.y + .42f * s, at.z}, .02f * s, .02f * s, 3, c);
    limb((V){at.x + .09f * s, at.y + .42f * s, at.z}, (V){at.x + .24f * s, at.y + .32f * s, at.z}, .03f * s, .012f * s, 3, c);
}
static void notesUp(V from, float t, int n, float wide) {
    int first = nv;
    for (int i = 0; i < n; i++) {
        float u = fmodf(t * .33f + i * .618f, 1), a = i * 2.4f + t * .3f;
        minim((V){from.x + wide * sinf(a) * (.4f + u), from.y + 2.2f * u, from.z + .5f * wide * cosf(a)}, 1.1f * sinf(PI * u) + .02f, rainbow[i % NOTE_KEYS]);
    }
    aglow(first);
}
// Everything but the roof is thinner from across the green, where nobody can count the sides.
static void stand(bool near) {
    int round = near ? 5 : 3;
    float y = deck();
    taper(STAND_X, y - .7f, STAND_Z, 2.5f, 2.42f, .7f, 8, DECK);
    box3(STAND_X, y - .6f, STAND_Z - 2.55f, .7f, .4f, .26f, shade(DECK, .86f)); // One step up
    for (int i = 0; i < 8; i++) {
        V p = edge(i, 2.26f, y), q = edge(i + 1, 2.26f, y);
        limb(p, (V){p.x, y + 2.45f, p.z}, .07f, .055f, round, UPRIGHT);
        V a = edge(i, 2.75f, y + 2.42f), b = edge(i + 1, 2.75f, y + 2.42f), top = {STAND_X, y + 3.6f, STAND_Z};
        tri(a, b, top, i % 2 ? 0xd9573f : 0xfff0d4);
        tri(b, a, (V){STAND_X, y + 2.75f, STAND_Z}, 0x9a6a4a); // Underneath
        if (i != 3) // Not across the step
            limb((V){p.x, y + .62f, p.z}, (V){q.x, y + .62f, q.z}, .04f, .04f, near ? 4 : 3, UPRIGHT);
        for (int k = 0; k < 2; k++) {
            float u = .5f * k, v = u + .5f;
            V m = {a.x + (b.x - a.x) * u, a.y, a.z + (b.z - a.z) * u}, n = {a.x + (b.x - a.x) * v, a.y, a.z + (b.z - a.z) * v};
            tri(m, n, (V){(m.x + n.x) / 2, a.y - .32f, (m.z + n.z) / 2}, flags[(2 * i + k) % 5]);
        }
    }
    taper(STAND_X, y + 3.5f, STAND_Z, .12f, .05f, .34f, round, BRASSY);
    for (int k = 0; k < TUNE_KINDS; k++) { // Eight stools, no two the same
        V c = stoolAt(k);
        taper(c.x, c.y, c.z + .3f, .16f, .2f, .34f, round, flags[k % 5]);
    }
}
static void players(const Game *g, float t) {
    static const float beat[TUNE_KINDS] = {2, 4, 4, 2, 3, 3, 4, 3};
    for (int k = 0; k < TUNE_KINDS; k++) {
        V at = stoolAt(k);
        at.z -= .1f;
        at.y += .07f * fabsf(sinf(t * beat[k] + k));
        float face = PI + .22f * sinf(t * 1.6f + k);
        int who = bandTunes[k].teacher;
        contact(FIELD, at.x, at.z, .45f, .4f, 90);
        if (who == WICK)
            wickAt(g, at, face);
        else
            villager(g, who, at, face, dist(at.x - eye.x, at.z - eye.z));
    }
    notesUp((V){STAND_X, deck() + 1.5f, STAND_Z - .9f}, t, 9, 1.8f);
}
void bandScene(const Game *g) {
    float t = g->poseTime * DT;
    const Site *s = sites + QUAVER;
    if (inView(s->x, s->z, 1.2f) && dist(s->x - eye.x, s->z - eye.z) < 22) {
        bool busy = g->band.concert > 0, talking = g->page == TALK && g->dialog == QUAVER;
        float to = atan2f(STAND_X - s->x, STAND_Z - s->z);
        guestHabit = WAVING;
        figure(g, conductor, onGrass(s->x, busy ? .05f * fabsf(sinf(t * 4)) : 0, s->z), talking ? atan2f(eye.x - s->x, eye.z - s->z) : to, busy || talking ? 0 : 5, 151);
        guestHabit = -1;
        // A knitting needle, with a cork on for safety
        V h = handsNow[1].y > handsNow[0].y ? handsNow[1] : handsNow[0];
        V tip = {h.x + .1f * sinf(t * 5), h.y + .34f, h.z + .08f * cosf(t * 5)};
        limb((V){h.x, h.y - .05f, h.z}, tip, .016f, .008f, 4, UPRIGHT);
        limb((V){h.x, h.y - .07f, h.z}, (V){h.x, h.y + .03f, h.z}, .032f, .026f, 5, WOODY);
    }
    if (!inView(STAND_X, STAND_Z, 3.2f) || dist(STAND_X - eye.x, STAND_Z - eye.z) > 46)
        return;
    contact(FIELD, STAND_X, STAND_Z, 3, 3, 110);
    static Still still;
    bool near = dist(STAND_X - eye.x, STAND_Z - eye.z) < 15;
    if (!stillAgain(&still, 1 + near)) {
        stand(near);
        stillKeep(&still);
    }
    if (g->band.concert)
        players(g, t);
}
// Whoever's near when there's a tune about.
float bandHop(const Game *g, int who, float x, float z, float *facing) {
    if (g->page != PLAY || !bandDancing(g, x, z))
        return 0;
    float t = g->poseTime * DT, u = fminf(1, fmaxf(g->band.dance, g->band.concert) / 40.f);
    *facing += .5f * u * sinf(t * 2.6f + who);
    return .12f * u * fabsf(sinf(t * 5.2f + who));
}

// ---- The page. You, whatever you're holding, and eight buttons
// Which way you're facing to play. Behind the camera first, and then round to
// wherever there's nothing in the way.
static float bandSide(const Save *p) {
    static const float round[] = {0, .5f, -.5f, 1, -1, 1.6f, -1.6f, 2.2f, -2.2f, PI};
    for (int i = 0; i < COUNT(round); i++) {
        float a = p->yaw + round[i];
        bool clear = true;
        for (float r = .9f; clear && r < 2.9f; r += .4f)
            for (int k = -1; clear && k <= 1; k++)
                clear = !cameraBlocked(p->area, p->x - r * sinf(a + .16f * k), p->z - r * cosf(a + .16f * k), 1.5f);
        if (clear)
            return a;
    }
    return p->yaw;
}
void bandCamera(const Game *g) {
    const Save *p = &g->p;
    float a = bandSide(p), y = surface(p->area, p->x, p->z), r = 2.5f;
    while (r > 1.5f && cameraBlocked(p->area, p->x - r * sinf(a), p->z - r * cosf(a), 1.5f))
        r -= .2f;
    yaw = a - .34f; // You're on the right. The tunes are on the left.
    pitch = .3f;
    eye = (V){p->x - r * sinf(a), y + 1.65f, p->z - r * cosf(a)};
}
static void holding(int kind, V a, V b, float face, float ring, float t) {
    float s = sinf(face), c = cosf(face);
    V m = scaleV(addV(a, b), .5f), f = {s, 0, c}, x = {c, 0, -s};
    m = addV(m, scaleV(f, .1f));
    switch (kind) {
    case HAND_DRUM:
        limb(addV(m, (V){0, -.2f, 0}), addV(m, (V){0, .06f, 0}), .2f, .24f, 9, 0xc9573f);
        limb(addV(m, (V){0, .06f, 0}), addV(m, (V){0, .09f + .02f * ring, 0}), .245f, .235f, 9, 0xfff0d4);
        break;
    case SMALL_HARP: {
        V foot = addV(m, (V){0, -.2f, 0}), top = addV(addV(m, scaleV(x, -.22f)), (V){0, .42f, 0}), far = addV(addV(m, scaleV(x, .26f)), (V){0, .3f, 0});
        limb(foot, top, .035f, .03f, 5, BRASSY);
        limb(foot, far, .05f, .035f, 5, WOODY);
        limb(top, far, .035f, .03f, 5, BRASSY);
        for (int i = 1; i < 6; i++) {
            float u = i / 6.f;
            limb(addV(foot, scaleV(addV(far, scaleV(foot, -1)), u)), addV(top, scaleV(addV(far, scaleV(top, -1)), u)), .006f, .006f, 3, 0xffffff);
        }
        break;
    }
    case FIDDLE: {
        float side = (shoulderNow.x - m.x) * x.x + (shoulderNow.z - m.z) * x.z > 0 ? 1 : -1;
        x = addV(scaleV(x, .9f * side), scaleV(f, .43f)); // Under your chin, and out past the shoulder
        V chin = addV(shoulderNow, addV(scaleV(f, .16f), addV(scaleV(x, -.16f), (V){0, .03f, 0}))), end = addV(chin, addV(scaleV(x, .56f), (V){0, .05f, 0}));
        limb(chin, addV(chin, scaleV(x, .15f)), .11f, .075f, 7, 0xb0602f);
        limb(addV(chin, scaleV(x, .15f)), addV(chin, scaleV(x, .28f)), .08f, .1f, 7, 0xb0602f);
        limb(addV(chin, scaleV(x, .28f)), end, .022f, .016f, 4, 0x4a2c22);
        float go = .14f * sinf(t * 9) * ring;
        V mid = addV(addV(chin, scaleV(x, .2f + go)), scaleV(f, .12f));
        limb(addV(mid, (V){0, -.26f, 0}), addV(mid, (V){0, .3f, 0}), .009f, .009f, 3, 0xfff0d4);
        break;
    }
    case HAND_BELLS:
        for (int k = 0; k < 2; k++) {
            V h = k ? b : a;
            float q = .1f * ring * sinf(t * 22 + 2 * k);
            limb(h, addV(h, (V){q, .12f, 0}), .022f, .022f, 5, WOODY);
            limb(addV(h, (V){q, .12f, 0}), addV(h, (V){2 * q, .3f, 0}), .05f, .12f, 8, BRASSY);
        }
        break;
    case BRASS_HORN: {
        V lips = addV(m, addV((V){0, .1f, 0}, scaleV(f, -.12f)));
        f = (V){sinf(face + .75f), 0, cosf(face + .75f)}; // Not straight at anybody
        limb(lips, addV(lips, scaleV(f, .26f)), .018f, .025f, 5, BRASSY);
        limb(addV(lips, scaleV(f, .26f)), addV(addV(lips, scaleV(f, .5f)), (V){0, .04f, 0}), .025f, .13f + .02f * ring, 9, BRASSY);
        limb(addV(addV(lips, scaleV(f, .47f)), (V){0, .037f, 0}), addV(addV(lips, scaleV(f, .505f)), (V){0, .04f, 0}), .06f, .1f, 9, 0x8a5a20);
        for (int i = 0; i < 8; i++) { // Round once, because it's long
            float u = i * PI / 4, v = u + PI / 4;
            V o = addV(lips, scaleV(f, .2f));
            limb(addV(o, addV(scaleV(f, .09f * cosf(u)), (V){0, -.1f + .09f * sinf(u), 0})), addV(o, addV(scaleV(f, .09f * cosf(v)), (V){0, -.1f + .09f * sinf(v), 0})), .018f, .018f, 4, 0xe0a030);
        }
        break;
    }
    default: {
        V lips = addV(m, addV((V){0, .13f, 0}, scaleV(f, -.17f))), end = addV(addV(lips, scaleV(f, .26f)), (V){0, -.24f, 0});
        limb(lips, end, .022f, .02f, 6, TINNY);
        for (int i = 2; i < 6; i++) {
            V o = addV(addV(lips, scaleV(f, .26f * i / 6)), (V){0, -.24f * i / 6 + .018f, 0});
            limb(o, addV(o, (V){0, .008f, 0}), .011f, .01f, 4, 0x3a4252);
        }
    }
    }
}
void bandPlayer(const Game *g) {
    static Game you;
    const Save *p = &g->p;
    float t = g->poseTime * DT, face = bandSide(p) + PI, ring = g->band.ring / 24.f;
    V feet = {p->x, surface(p->area, p->x, p->z) + .05f * ring * fabsf(sinf(t * 6)), p->z};
    you.p = *p;
    you.p.riding = you.p.weapon = 0; // Both hands, please
    you.p.yaw = face;
    you.page = PLAY;
    you.opt = g->opt;
    you.tick = g->tick;
    you.poseTime = g->poseTime;
    Manners m = {.face = face, .weight = 1, .habit = instrumentNow(p) == TIN_WHISTLE || instrumentNow(p) == BRASS_HORN ? AT_LIPS : HANDS_TOGETHER, .who = -1, .carry = -1, .sway = .06f * sinf(t * 2.2f), .nod = .05f * ring};
    guestManners = &m;
    traveler(&you, feet, face);
    guestManners = NULL;
    holding(instrumentNow(p), handsNow[0], handsNow[1], face, ring, t);
    if (g->band.ring) {
        int first = nv;
        float u = 1 - ring;
        minim((V){feet.x + .5f * cosf(face), feet.y + 1.35f + .7f * u, feet.z - .5f * sinf(face)}, 1.3f * (1 - u * u) + .02f, rainbow[g->band.note & 7]);
        aglow(first);
    }
}
static void key(int x, int y, int size, int k, bool lit, int alpha) {
    if (lit)
        rect(x - 3, y - 3, size + 6, size + 6, CREAM, 255);
    rect(x, y, size, size, rainbow[k], alpha);
    label(x + size / 2 - 5, y + size / 2 - 9, 0, alpha > 160 ? 0x2a1c34 : CREAM, "%s", keyLabel(k));
}
void bandPanel(const Game *g) {
    const Save *p = &g->p;
    const Bandstand *b = &g->band;
    int n = instrumentsLent(p);
    if (b->lesson) {
        const BandTune *t = bandTunes + b->lesson - 1;
        panel(16, 16, 334, 206);
        label(32, 26, 1, GOLD, "%s", t->name);
        label(32, 62, 0, CREAM, "Play it back, a note at a time.");
        for (int i = 0; i < t->length; i++) // It goes up when the tune does
            key(34 + 33 * i, 154 - 7 * t->note[i], 27, t->note[i], i == b->at, i < b->at ? 90 : 255);
        label(32, 192, 0, TEAL, "No hurry, and no wrong ones.");
    } else {
        panel(16, 12, 334, 350);
        label(32, 18, 1, GOLD, "Tunes");
        label(272, 23, 0, TEAL, "%d of %d", tunesKnown(p), TUNE_KINDS);
        for (int k = 0; k < TUNE_KINDS; k++) {
            int y = 50 + 38 * k;
            bool has = tuneKnown(p, k);
            label(32, y, 0, has ? b->dance && b->tune == k + 1 ? GOLD : CREAM : MUTED, "%s", has ? bandTunes[k].name : "? ? ?");
            for (int i = 0; has && i < bandTunes[k].length; i++) {
                rect(32 + 25 * i, y + 20, 22, 15, rainbow[bandTunes[k].note[i]], 255);
                label(38 + 25 * i, y + 17, 0, 0x2a1c34, "%s", keyLabel(bandTunes[k].note[i]));
            }
        }
    }
    panel(16, 366, 608, 102);
    label(32, 376, 0, GOLD, "%s", instrumentNames[instrumentNow(p)]);
    if (n < INSTRUMENTS)
        label(32, 400, 0, MUTED, "%d of %d", n, INSTRUMENTS);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const unsigned buttons[] = {LEFT, DOWN, RIGHT, UP, Y, B, A, X};
        for (int k=0; k<NOTE_KEYS; k++) {
            key(200+51*k,377,44,k,b->ring && b->note == k,255);
            touchCell(198+51*k,374,49,50,TOUCH_PRESS,0,buttons[k]);
            char name[32];
            snprintf(name,sizeof name,"Note %d",k+1);
            touchName(name);
        }
        label(-320,442,0,CREAM,"%sSTART  Put it away",
              n > 1 ? "L1  Previous instrument      R1  Next instrument     " : "");
        return;
    }
#endif
    for (int k = 0; k < NOTE_KEYS; k++)
        key(206 + 50 * k, 386, 34, k, b->ring && b->note == k, 255);
    label(-320, 440, 0, CREAM, n > 1 ? "L1 / R1  Change instrument     START  Put it away" : "START  Put it away");
}
