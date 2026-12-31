#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"

// The red kite, the white flags and the narrow course above the east bank.
// Carry the same white chevron from the flags to the pipes in the loft.
enum {
    MITTEN = 0xc53c43, KITE_RIBBON = 0xfc6847, CALICO = 0xffefd0, PAW = 0xc07750, NUT = 0x783e31,
    PIPE = 0x327878, FLUTE = 0x1c4859, STYX = 0x202338, SILK = 0xffd66f
};

static void dormouse(V m, float yaw, float t, float size, bool hanging) {
    Stand s = {m, sinf(yaw), cosf(yaw), size, 1};
    float nod = .016f * cosf(t * 3), ear = .023f * sinf(8 * t), tip = .066f * sinf(t * 4);
    part(&s, (V){0, .08f, -.07f}, (V){0, .43f + nod, .04f}, .16f, .136f, 8, PAW);
    part(&s, (V){0, .12f, .04f}, (V){0, .4f + nod, .09f}, .12f, .1f, 7, CALICO);
    part(&s, (V){0, .4f + nod, .04f}, (V){0, .46f + nod, .05f}, .17f, .18f, 8, MITTEN);
    part(&s, (V){0, .45f + nod, .035f}, (V){0, .5f + nod, .04f}, .16f, .18f, 7, KITE_RIBBON);
    part(&s, (V){0, .63f + nod, -.11f}, (V){0, .625f + nod, .14f}, .14f, .17f, 8, PAW);
    part(&s, (V){0, .61f + nod, .13f}, (V){0, .55f + nod, .32f}, .145f, .035f, 7, CALICO);
    ball(in(&s, 0, .565f + nod, .318f), .035f * size, STYX);
    for (int k = -1; k <= 1; k += 2) {
        part(&s, (V){.176f*k, .76f + nod + ear, -.14f}, (V){.183f*k, .777f + nod + ear, -.04f}, .15f, .135f, 9, NUT);
        part(&s, (V){.183f*k, .777f + nod + ear, -.032f}, (V){.183f*k, .777f + nod + ear, .002f}, .101f, .086f, 8, 0xf7a38b);
        ball(in(&s, .104f*k, .664f + nod, .19f), .043f*size, STYX);
        ball(in(&s, .104f*k, .677f + nod, .226f), .013f*size, CALICO);
        V hand = {.09f*k, hanging ? .97f : .29f + nod, .23f};
        part(&s, (V){.11f*k, .35f + nod, .04f}, hand, .051f, .031f, 5, NUT);
        ball(in(&s, hand.x, hand.y, hand.z), .055f*size, CALICO);
        part(&s, (V){.09f*k, .06f, -.04f}, (V){.092f*k, .04f, .145f}, .062f, .046f, 6, NUT);
    }
    part(&s, (V){0, .11f, -.15f}, (V){.2f, .1f, -.43f}, .034f, .089f, 6, NUT);
    part(&s, (V){.2f, .1f, -.43f}, (V){.41f, .3f + tip, -.39f}, .089f, .049f, 6, PAW);
    part(&s, (V){.41f, .3f + tip, -.39f}, (V){.42f, .45f + tip, -.32f}, .05f, .009f, 5, CALICO);
}
static void kite(V m, float scale, float t, bool mouse) {
    Stand s = {m, 0, -1, scale, 1};
    const float sail = .24f*sinf(t*2);
    V top = in(&s, sail, 5, 0), low = in(&s, 0, 1, 0), heart = in(&s, 0, 3.5f, .44f);
    for (int k = -1; k <= 1; k += 2) {
        V edge = in(&s, 1.72f*k, 3.5f, 0);
        quad(top, edge, heart, heart, k < 0 ? MITTEN : KITE_RIBBON);
        quad(heart, edge, low, low, k < 0 ? SILK : MITTEN);
        limb(edge, heart, .05f*scale, .05f*scale, 4, CALICO);
    }
    limb(low, heart, .042f*scale, .043f*scale, 4, CALICO);
    limb(heart, top, .043f*scale, .038f*scale, 4, CALICO);
    V last = low;
    for (int i = 1; i <= 10; i++) {
        float x = i * .45f + .37f * sinf(t*3 - i*.74f);
        V next = in(&s, x, 1 - .7f*i, -.28f*i);
        limb(last, next, .04f*scale, .04f*scale, 4, NUT);
        for (int k = -1; k <= 1; k += 2)
            quad(next, in(&s, x+.61f*k, 1.3f-.7f*i, -.28f*i),
                 in(&s, x+.61f*k, .7f-.7f*i, -.28f*i), next, i%2 ? KITE_RIBBON : CALICO);
        last = next;
    }
    if (mouse)
        dormouse(in(&s, 0, .02f, -.22f), PI, t, scale, true);
}
static void stream(V at, float t, float sign, Color c) {
    V up = at, down = {at.x, at.y - 1.6f, at.z};
    for (int k = 1; k <= 5; k++) {
        const float d = .86f*k*sign, wave = sinf(t*6 - k*.92f);
        V a = {at.x + d, at.y + .26f*wave - .11f*k, at.z + .22f*wave};
        V b = {a.x, a.y - 1.6f, a.z};
        if (k == 5)
            a.y -= .8f, b = a;
        quad(up, down, b, a, k == 2 ? SILK : c);
        up = a, down = b;
    }
}
static void flagPost(V m, float t, float sign, Color c) {
    limb((V){m.x, m.y-5, m.z}, m, .13f, .09f, 5, FLUTE);
    stream(m, t, sign, c);
    ball(m, .25f, SILK);
}
static void passage(int k, float t, int state) {
    const WindSpot p = shuttle[k], prev = shuttle[k ? k-1 : SHUTTLES], next = shuttle[(k+1) % (SHUTTLES+1)];
    const float a = atan2f(next.x - prev.x, next.z - prev.z);
    const Stand s = {{p.x, 70+p.y, p.z}, sinf(a), cosf(a), 1, 1};
    const Color rim = state == 1 ? SILK : state == 2 ? 0x75b996 : FLUTE;
    const float cross = gustAt(p.x, p.z, p.y);
    for (int side = -1; side <= 1; side += 2) {
        const float x = 5.3f * side;
        V top = in(&s, x, 4.6f, 0), heel = in(&s, x, -4.5f, 0);
        limb(top, heel, .12f, .18f, 5, rim);
        for (int y = -3; y <= 3; y += 2)
            part(&s, (V){x, y, 0}, (V){x, y+.65f, 0}, .21f, .21f, 5, CALICO);
        ball(heel, .41f, BRASSY);
        stream(top, t, fabsf(cross) < .3f ? side : cross > 0 ? 1 : -1, state == 1 ? KITE_RIBBON : PIPE);
        if (state == 1)
            for (int y = -1; y <= 1; y += 2)
                part(&s, (V){x, y*1.45f, 0}, (V){x*.68f, 0, 0}, .19f, .21f, 5, SILK);
    }
    if (k == 5) { // The bell at the top of the climb
        V q = in(&s, 5.3f, 4.6f, 0);
        taper(q.x, q.y, q.z, .94f, .53f, .48f, 8, BRASSY);
        taper(q.x, q.y+.48f, q.z, .55f, .26f, .64f, 8, SILK);
        ball((V){q.x, q.y-.19f, q.z}, .25f, SILK);
    }
    if (k == 2 || k == 3 || k == 7 || !k)
        limb(in(&s, -5.5f, 4.3f, 0), in(&s, 5.5f, 4.3f, 0), .32f, .32f, 6, rim);
    if (k == 1 || k == 4 || k == 5 || k == 6 || !k)
        limb(in(&s, -5.5f, -4.2f, 0), in(&s, 5.5f, -4.2f, 0), .32f, .32f, 6, rim);
}
static void millDoor(float t, bool singing) {
    // Set into the east bank, facing the two flags.
    const V m = {75, 83, -15};
    box3(76, 78, -15, 3, .4f, 5.2f, FLUTE);
    box3(76, 77.75f, -15, 3.15f, .25f, 5.4f, BRASSY);
    for (int k = -1; k <= 1; k += 2) {
        box3(77.6f, 78.4f, -15+4.35f*k, 1.4f, 7.5f, .6f, PIPE);
        box3(77.1f, 78.4f, -15+4.35f*k, 1.55f, 1.1f, .8f, BRASSY);
        box3(77.1f, 84.8f, -15+4.35f*k, 1.55f, 1.1f, .8f, BRASSY);
        ball((V){75.6f, 85.6f, -15+4.35f*k}, .74f, singing ? SILK : KITE_RIBBON);
    }
    box3(78.8f, 78.4f, -15, .6f, 8.6f, 3.8f, STYX);
    box3(77, 86, -15, 1.6f, 1.4f, 5.2f, FLUTE);
    // A hood of overlapping copper sheets. The shutters and the light
    // under the threshold show up even if you arrive from the back.
    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 5; j++) {
            const float z = m.z+side*(j+.5f)*1.23f;
            const float rise = 89.15f-.51f*j;
            box3(80, rise, z, 4.75f, .49f, .644f, j%2 ? PIPE : 0x42888a);
            box3(75.21f, rise, z, .085f, .23f, .644f, BRASSY);
        }
        for (int j = 0; j < 5; j++) {
            const float y = 78.47f+1.52f*j;
            box3(76, y, -15+4.37f*side, .16f, 1.42f, .69f, j%2 ? PIPE : 0x468988);
            ball((V){75.86f, y+.77f, -15+4.35f*side}, .147f, SILK);
        }
        for (int j = 0; j < 3; j++) {
            const float z = m.z+side*(2.84f+.29f*j);
            box3(77.52f, 78.43f, z, .22f, 7.12f, .14f, j%2 ? NUT : 0xa95338);
        }
        limb((V){77.2f, 83.4f, m.z+side*3.65f}, (V){77.2f, 85.96f, m.z+side*1.73f},
             .26f, .26f, 6, BRASSY);
        limb((V){72.97f, 78.26f, m.z+side*4.13f}, (V){76, 78.26f, m.z+side*4.13f},
             .34f, .31f, 6, PIPE);
        ball((V){73, 78.62f, m.z+side*4.13f}, .38f, SILK);
        for (int j = 0; j < 4; j++) {
            const float z = m.z+side*(5.4f+j*.9f);
            ball((V){81+j*.23f, 79+.27f*(j%2), z}, 3.12f-.4f*j, j%2 ? 0xc6d4eb : 0xd5deef);
        }
    }
    for (int j = 0; j < 4; j++) {
        const float y = 78.47f+.069f*j;
        box3(73.65f+1.2f*j, y, m.z, .59f, .076f, 3.89f, j%2 ? 0xa56544 : 0xb77450);
        box3(73.65f+1.2f*j, y+.079f, m.z, .59f, .016f, 1.13f, singing ? SILK : MITTEN);
    }
    const V hub = {m.x, m.y + 7, m.z};
    limb(hub, (V){78, hub.y, hub.z}, .6f, 1.05f, 7, BRASSY);
    ball((V){hub.x-.31f, hub.y, hub.z}, .68f, SILK);
    for (int k = 0; k < 4; k++) {
        float a = .68f*t + PI*.5f*k, dy = sinf(a), dz = cosf(a);
        V end = {hub.x, hub.y+5*dy, hub.z+5*dz};
        limb(hub, end, .21f, .12f, 5, CALICO);
        quad(end, (V){end.x, end.y+1.5f*dz, end.z-1.5f*dy},
             (V){hub.x+.16f, hub.y+dy+.4f*dz, hub.z+dz-.4f*dy}, hub, k%2 ? KITE_RIBBON : MITTEN);
    }
}
void crossSky(const Game *g, float t) {
    const WindTrip *w = &g->winds;
    if (!(g->p.winds & LABEL_GOT))
        return;
    int first = nv;
    for (int k = 0; k <= SHUTTLES; k++)
        if ((k == 0 || w->goal == GO_SHUTTLE) && inView(shuttle[k].x, shuttle[k].z, 11)) {
            int order = k ? k : SHUTTLES + 1;
            passage(k, t, !k && !w->racing ? 1 : w->racing != SHUTTLE_RUN ? 0
                            : order == w->ring+1 ? 1 : order <= w->ring ? 2 : 0);
        }
    for (int i = 0; i < 2; i++) {
        float z = i ? 34 : 3;
        if (inView(30, z, 11))
            flagPost((V){30, 91, z}, t, gustAt(30, z, 21) < 0 ? -1 : 1, MITTEN);
    }
    if (g->p.loft & FURL_ASKED) {
        if (inView(76, -15, 15))
            millDoor(t, g->p.loft & REEDS_SING);
        if (goalOpen(&g->p, GO_KITE)) {
            const WindSpot q = windGoals[GO_KITE];
            kite((V){q.x, 70+q.y+.23f*sinf(t*2), q.z}, 1.5f, t, true);
        }
        if (carryingFurl(&g->p))
            for (int k = 0; k < 2; k++) {
                const WindSpot s = leePosts[k];
                flagPost((V){s.x-3, 72+s.y, s.z}, t, -1, k < w->lee ? PIPE : CALICO);
            }
        if (g->p.loft & REEDS_SING)
            kite((V){80, 96, -14}, .83f, t, false);
    }
    aglow(first);
}
void crossRider(const Game *g, const Joint *body) {
    const WindTrip *w = &g->winds;
    const float t = g->poseTime*DT;
    if (carryingFurl(&g->p)) {
        // Stay on the collar through rolls, sharp banks and loops. Face
        // back into the wind so you can see her ears above the cape.
        const int base = nv;
        dormouse((V){.335f, 1.28f, -.153f}, PI-.42f, t, .62f, false);
        limb((V){.24f, 1.29f, -.126f}, (V){.366f, 1.37f, -.153f}, .078f, .07f, 6, MITTEN);
        for (int i = base; i < nv; i++) {
            Vertex *p = verts + i;
            const V at = transform(body, (V){p->x, p->y, p->z});
            p->x = at.x, p->y = at.y, p->z = at.z;
        }
    }
    if (!(g->p.loft & GOLD_THREAD))
        return;
    V last = transform(body, (V){-.26f, 1.32f, -.15f});
    const int first = nv;
    for (int i = 1; i <= 18; i++) {
        const float k = i*.51f, a = w->yaw - w->turn * i;
        const float side = .18f + .076f*cosf(t*5-k);
        V next = {last.x - .52f*sinf(a) - side*cosf(a), last.y+.091f*sinf(t*5-k)+.053f,
                  last.z - .52f*cosf(a) + side*sinf(a)};
        limb(last, next, .024f, .022f, 4, SILK);
        if (i%4 == 1)
            ball(next, .042f+.018f*cosf(t*4-k), CALICO);
        last = next;
    }
    aglow(first);
}

// The pipe gallery. A cross passage on each side of the three ranks lets
// you walk behind the organ, to the chute and the little bobbin.
static void brassArch(float x, float z, float r, float h, Color c) {
    for (int k = -1; k <= 1; k += 2)
        taper(x + k*r, 0, z, .16f, .115f, h, 8, c);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 12, b = (i+1) * PI / 12;
        limb((V){x + r*cosf(a), h + r*sinf(a), z}, (V){x + r*cosf(b), h + r*sinf(b), z},
             .13f, .13f, 6, c);
    }
}
static void spindle(float x, float z, float y, float h, Color c) {
    // Seat the wooden shaft inside the brass end caps. Flush ends
    // show through the metal when the camera looks along the bobbin.
    taper(x, y+.08f*h, z, .17f*h, .17f*h, h*.84f, 8, c);
    for (int i = 0; i < 2; i++)
        taper(x, y+i*.86f*h, z, .29f*h, .29f*h, h*.14f, 9, BRASSY);
}
void reedRoom(void) {
    const Decor decor = {0x74b9bd, 0x569898, FLUTE, 0x987253};
    roomShell(&decor, 9, 8);
    doorway2(9, 8, REED_LOFT);
    // Bright varnish where the outside stops connect to the middle one.
    // Hang the cords high enough to pass underneath on both sides.
    for (int k = -1; k <= 1; k += 2) {
        for (int j = 0; j < 9; j++) {
            float x = 6.1f*k*j/9, next = 6.1f*k*(j+1)/9;
            float y = 4.21f-.8f*sinf(j*PI/9), end = 4.21f-.8f*sinf((j+1)*PI/9);
            limb((V){x,y,2.94f}, (V){next,end,2.94f}, .045f, .045f, 5, SILK);
            if (j > 0 && j < 8)
                quad((V){x,y,2.94f}, (V){next,end,2.94f},
                     (V){.5f*(x+next),.5f*(y+end)-.64f,2.95f},
                     (V){.5f*(x+next),.5f*(y+end)-.64f,2.95f}, j%2 ? MITTEN : CALICO);
        }
        // Two high windows and an end wall of scalloped cloud.
        const float x = 4.25f*k;
        brassArch(x, 7.89f, 1.38f, 2.27f, BRASSY);
#if defined(__APPLE__)
        dfInteriorWindow(x,1.32f,7.88f,0,-1,1.22f,1.13f,DFRoundHead,0xffd9a8);
#endif
        box3(x, 1.32f, 7.93f, 1.29f, 1.18f, .04f, 0xffd19d);
        box3(x, 1.17f, 7.81f, 1.5f, .15f, .16f, FLUTE);
        for (int j = -2; j <= 2; j++) {
            const float h = sqrtf(1.22f*1.22f-j*j*.25f);
            box3(x+j*.5f, 2.45f, 7.93f, .25f, h, .04f, 0xffdfb3);
            box3(x+j*.5f, 1.31f, 7.84f, .044f, 1.14f+h, .04f, NUT);
            ball((V){x+j*.55f, 4.67f+.09f*j, 7.94f}, .61f, j%2 ? 0xe7f4f6 : 0xcadfe6);
        }
    }
    // Ribs of white cloud showing through the old green copper lining.
    for (int k = -1; k <= 1; k += 2) {
        for (int i = -3; i <= 3; i++) {
            const float z = i*2.25f;
            box3(8.86f*k, .08f, z, .12f, 4.88f, .1f, FLUTE);
            for (int j = 0; j < 3; j++)
                ball((V){8.98f*k, 3.67f+.35f*(j%2), z+.66f*(j-1)}, .68f, j%2 ? 0xdce8ee : 0xe8f3fa);
            box3(8.79f*k, 2.54f, z, .16f, .18f, 1.13f, BRASSY);
        }
        const float x = 3.05f*k;
        box3(x, 0, 1.2f, .53f, .83f, 3.88f, PIPE);
        box3(x, .78f, 1.2f, .57f, .15f, 3.92f, BRASSY);
        for (int i = 0; i < 12; i++)
            taper(x, .94f, -2.35f+i*.64f, .46f, .4f, .17f, 8, FLUTE);
        // Up in the rafters where all three pipes join.
        limb((V){x, .9f, 0}, (V){x, 4.14f, 0}, .31f, .3f, 8, PIPE);
        limb((V){x, 4.14f, -2.25f}, (V){x, 4.14f, 5.1f}, .33f, .34f, 8, FLUTE);
        for (int i = 0; i < 4; i++)
            taper(x, 1.32f+.87f*i, 0, .36f, .36f, .13f, 8, BRASSY);
    }
    for (int i = 0; i < 3; i++) {
        const float x = (i-1)*6.1f, z = 3.4f;
        taper(x, 0, z, .91f, .82f, .24f, 12, OAKDARK);
        taper(x, .24f, z, .78f, .64f, 3.38f, 12, FLUTE);
        taper(x, 3.62f, z, .64f, .89f, .62f, 12, PIPE);
        taper(x, 4.24f, z, .96f, .96f, .18f, 12, BRASSY);
        for (int j = 0; j < 3; j++)
            taper(x, .72f+.86f*j, z, .8f-.028f*j, .8f-.028f*j, .105f, 12, BRASSY);
        box3(x, 1.16f, 2.65f, .31f, 2.02f, .095f, STYX);
        for (int k = -1; k <= 1; k += 2) {
            box3(x+.325f*k, 1.1f, 2.56f, .032f, 2.14f, .043f, BRASSY);
            for (int j = 0; j < 3; j++)
                box3(x+.27f*k, 1.46f+.67f*j, 2.537f, .071f, .035f, .021f, CALICO);
        }
        for (int j = 0; j <= i; j++)
            ball((V){x+.24f*(j-.5f*i), 3.44f, 2.71f}, .085f, SILK);
        for (int j = 0; j < 3; j++)
            taper(x, .33f+j*.115f, z, .83f, .81f, .06f, 12, j == 1 ? SILK : MITTEN);
        rug(x, 1.33f, 1.09f, FLUTE, BRASSY);
    }
    // The plaque shows the notes from the door, even with the sound off.
    taper(-4.9f, 0, -4.5f, .46f, .09f, .86f, 8, OAKDARK);
    box3(-4.9f, .86f, -4.5f, .59f, .14f, .48f, BRASSY);
    box3(-4.9f, 1, -4.5f, .56f, .045f, .45f, LINEN);
    for (int k = 0; k < 3; k++) {
        float height = (int[]){2, 0, 1}[k];
        box3(-4.9f, 1.05f, -4.72f+.21f*k, .45f, .006f, .008f, NUT);
        taper(-5.2f+.3f*k, 1.06f, -4.72f+.21f*height, .07f, .07f, .01f, 6, MITTEN);
    }
    brassArch(0, 7.54f, 1.58f, 1.92f, BRASSY);
    taper(0, 0, 7.2f, .56f, .39f, .83f, 8, FLUTE);
    rug(0, -3.1f, 2.08f, 0xb43a39, SILK);
    brassArch(-7.4f, 7.66f, .96f, 1.76f, FLUTE);
    box3(-7.4f, .04f, 7.78f, .91f, 1.8f, .12f, NUT);
    // Furl's workbench. Little pegs, a roll of red silk and the next kite.
    taper(5.6f, 0, -3.2f, .66f, .59f, .61f, 9, OAKDARK);
    taper(5.6f, .61f, -3.2f, .67f, .67f, .07f, 9, OAK);
    spindle(5.82f, -3.56f, .68f, .38f, MITTEN);
    spindle(5.94f, -2.94f, .68f, .29f, CALICO);
}
void chuteLight(float x, float z) {
    for (int i = 0; i < 3; i++)
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + .33f*k, .86f+.4f*i, z}, (V){x, 1.1f+.4f*i, z}, .052f, .052f, 4, SILK);
}
void reedScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime*DT;
    for (int k = -1; k <= 1; k += 2) {
        float x = 3.05f*k;
        for (int j = -1; j <= 1; j++) {
            const float z = 1.1f+3.09f*j;
            limb((V){x, 4.86f, z}, (V){x, 3.46f, z}, .026f, .026f, 4, NUT);
            taper(x, 3.37f, z, .36f, .105f, .24f, 8, KITE_RIBBON);
            taper(x, 3.02f, z, .23f, .31f, .35f, 8, 0xffda82);
            taper(x, 2.95f, z, .19f, .25f, .07f, 8, BRASSY);
            glowPool(REED_LOFT, x, z, 2.56f, 103, 0xffba5d);
        }
    }
    for (int i = 0; i < 3; i++) {
        float x = (i-1)*6.1f;
        const int stop = reedLevel(p, i);
        for (int j = 0; j < 3; j++) {
            float h = 1.47f + .67f*j;
            ball((V){x, h, 2.49f}, j == stop ? .19f : .081f, j == stop ? SILK : PIPE);
            if (j == stop)
                limb((V){x, h, 2.43f}, (V){x+.46f, h, 2.36f}, .065f, .085f, 5, BRASSY);
        }
        if (p->loft & REEDS_SING) {
            for (int j = 0; j < 4; j++) {
                float a = t*1.6f + i*2.1f + j*1.57f;
                ball((V){x+.94f*sinf(a), 3.48f+.34f*sinf(2*a), 3.4f+.94f*cosf(a)}, .052f, SILK);
            }
            glowPool(REED_LOFT, x, 2, 1.72f, 135, 0xffcd64);
        }
    }
    if (p->loft & REEDS_SING)
        chuteLight(-7.4f, 7.6f);
    spindle(0, 7.2f, .83f, .86f, p->loft & REED_SECRET && !(p->loft & GOLD_THREAD) ? SILK : NUT);
    if (p->loft & FURL_HOME)
        dormouse((V){5.48f, .68f, -3.19f}, -1.46f, t, 1.04f, false);
    // A kite hung up to dry. Tie it to the beam by both ends of its spar.
    for (int k = -1; k <= 1; k += 2)
        limb((V){7.35f+.85f*k, 3.95f, -6.86f}, (V){7.35f+.85f*k, 4.95f, -6.77f},
             .016f, .016f, 4, NUT);
    kite((V){7.35f, 2.2f, -6.86f}, .5f, t, false);
}
