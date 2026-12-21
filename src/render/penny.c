#include "dungeon.h"
#include "conversations.h"

// The ferry beetles wear overlapping pieces of a green shell, like the
// shingles on the ticket office. Local +Z points to the end of the nose.
enum {
    BELLY = 0xe97a2c,
    GOLDEN = 0xffb435,
    FLASH = 0xffec87,
    JADE = 0x36857c,
    FIR = 0x205263,
    FOOTPAD = 0x6c3444,
    CHEEK = 0xed8c40,
    BEAD = 0x1c1632
};
typedef struct {
    V p;
    float s, c, bob, nod;
    bool far;
} Beetle;
static V footspace(Beetle b, float x, float y, float z) {
    return (V){b.p.x + x * b.c + z * b.s, b.p.y + y, b.p.z + z * b.c - x * b.s};
}
static V shell(Beetle b, float x, float y, float z) {
    return footspace(b, x, y + b.bob + b.nod * z, z);
}
static V edge(Beetle b, V p, float r, float h, float d, float a, float v) {
    float f = cosf(v);
    return shell(b, p.x + sinf(a) * r * f, p.y + sinf(v) * h, p.z + cosf(a) * d * f);
}
// The same tapered meridians make a glass lamp, an eye and a soft snout.
static void oval(Beetle b, V p, float r, float h, float d, int sides, Color c) {
    int bands = b.far ? 2 : 4;
    for (int i = 0; i < sides; i++) {
        float a = i * 2 * PI / sides, u = a + 2 * PI / sides;
        V q = edge(b, p, r, h, d, a, -PI * .5f), t = q;
        for (int j = 0; j < bands; j++) {
            float v = PI * ((j + 1.f) / bands - .5f);
            V x = edge(b, p, r, h, d, a, v), y = edge(b, p, r, h, d, u, v);
            Color m = shade(c, .73f + .42f * (j + .5f) / bands + .083f * sinf(a));
            if (j > 0)
                tri(q, t, x, m);
            if (j < bands - 1)
                tri(x, t, y, m);
            q = x;
            t = y;
        }
    }
}
static void legs(Beetle b, float pace, float step) {
    for (int side = -1; side <= 1; side += 2)
        for (int j = 0; j < 3; j++) {
            float z = (j - 1) * .304f - .071f;
            // Opposite tripods. Ankles lift and reach before the planted
            // foot travels back relative to the thorax.
            float t = step + (j % 2 ? PI : 0) + (side == 1 ? PI : 0);
            float lift = fmaxf(0, sinf(t)) * pace;
            float reach = -.221f * cosf(t) * pace;
            float x = (j == 1 ? .68f : .562f) * side;
            V hip = shell(b, .243f * side, .389f, z);
            V knee = footspace(b, x * .907f, .369f + .108f * lift, z * 1.173f + .33f * reach);
            V foot = footspace(b, x, .091f + .182f * lift, z * 1.52f + reach);
            limb(hip, knee, .087f, .074f, 4, FOOTPAD);
            limb(knee, foot, .071f, .036f, 4, b.far ? FOOTPAD : 0xaf5540);
            if (!b.far) {
                limb(foot, footspace(b, x, .083f + .182f * lift, z * 1.52f + reach + .136f), .09f,
                     .071f, 5, FOOTPAD);
                limb(knee, footspace(b, x * .901f, .312f + .108f * lift, z * 1.175f + .4f * reach),
                     .082f, .085f, 5, GOLDEN);
            }
        }
}
static void elytra(Beetle b, int s, float lift, float light) {
    V tip = shell(b, .113f * s, .544f + lift, -.765f);
    V rim = shell(b, .467f * s, .435f + lift * .79f, -.377f);
    V lip = shell(b, .434f * s, .51f, .024f);
    V head = shell(b, .035f * s, .821f, .116f);
    V crown = shell(b, .037f * s, .94f + lift * .26f, -.314f);
    V ridge = shell(b, .349f * s, .802f + lift * .54f, -.329f);
    tri(head, crown, ridge, 0x54bea3);
    tri(head, ridge, lip, JADE);
    tri(ridge, rim, lip, FIR);
    tri(rim, ridge, tip, 0x31737b);
    tri(tip, crown, ridge, 0x3c948d);
    limb(head, crown, .028f, .021f, 4, GOLDEN);
    limb(crown, tip, .024f, .032f, 4, GOLDEN);
    limb(tip, rim, .035f, .024f, 4, 0xf19b3c);
    limb(rim, lip, .024f, .031f, 4, 0xd17c39);
    if (!b.far) {
        Color glow = shade(0xffd04e, light);
        oval(b, (V){.348f * s, .774f + lift * .51f, -.277f}, .067f, .061f, .075f, 5, glow);
        oval(b, (V){.414f * s, .632f + lift * .52f, -.174f}, .047f, .055f, .051f, 5, glow);
        oval(b, (V){.254f * s, .818f + lift * .61f, -.476f}, .054f, .05f, .064f, 5, glow);
    }
}
static void face(Beetle b, float t, float light, float blink) {
    oval(b, (V){0, .53f, .395f}, .342f, .304f, .322f, b.far ? 6 : 10, 0xb55b31);
    oval(b, (V){0, .667f, .324f}, .363f, .25f, .292f, b.far ? 6 : 9, JADE);
    oval(b, (V){0, .459f, .669f}, .204f, .109f, .104f, 7, CHEEK);
    for (int s = -1; s <= 1; s += 2) {
        Color glow = shade(0xffce4a, light);
        V root = shell(b, .135f * s, .82f, .426f);
        V elbow = shell(b, .273f * s, 1.119f + .03f * cosf(2 * t), .496f);
        V tip = shell(b, (.471f + .053f * sinf(2.87f * t + s)) * s,
                      1.13f + .069f * sinf(2.61f * t + s), .61f);
        limb(root, elbow, .046f, .034f, 4, FOOTPAD);
        limb(elbow, tip, .041f, .026f, 4, FOOTPAD);
        taper(tip.x, tip.y - .081f, tip.z, .062f, .078f, .133f, 6, glow);
        taper(tip.x, tip.y + .05f, tip.z, .078f, .023f, .069f, 6, FLASH);
        oval(b, (V){.21f * s, .619f, .619f}, .132f, .158f, .103f, 7, GOLDEN);
        oval(b, (V){.214f * s, .612f, .65f}, .115f, .137f * blink, .109f, 7, BEAD);
        if (!b.far) {
            if (blink > .59f) {
                oval(b, (V){.188f * s, .657f, .746f}, .039f, .049f, .022f, 6, 0xfffbd4);
                oval(b, (V){.245f * s, .57f, .749f}, .018f, .019f, .014f, 5, 0xadfffc);
            }
            limb(shell(b, 0, .416f, .775f), shell(b, .084f * s, .437f, .765f), .012f, .01f, 4,
                 0x5d2635);
            limb(shell(b, .21f * s, .405f, .592f), shell(b, .17f * s, .33f, .732f), .044f, .039f, 5,
                 0xf7b761);
            limb(shell(b, .17f * s, .33f, .732f), shell(b, .128f * s, .344f, .781f), .039f, 0, 5,
                 0xffe6ac);
        }
    }
}
static void basket(Beetle b) {
    float x = b.p.x, y = b.p.y, z = b.p.z;
    // The basket is shallow enough to walk through like a mat. A low
    // lip at the nose leaves the little feet and feelers in silhouette.
    taper(x, y - .21f, z, .69f, .915f, .38f, 12, 0x965340);
    if (b.far) {
        taper(x, y + .13f, z, .932f, .79f, .113f, 12, 0xffe5af);
        return;
    }
    for (int j = 0; j < 16; j++) {
        float a = j * PI / 8, u = (j + 1) * PI / 8;
        float ah = .204f - .105f * cosf(a), bh = .204f - .105f * cosf(u);
        V first = footspace(b, .881f * sinf(a), ah, .939f * cosf(a));
        V next = footspace(b, .881f * sinf(u), bh, .939f * cosf(u));
        limb(first, next, .067f, .067f, 4, j % 2 ? 0xe4903d : 0xb86733);
        limb(first, footspace(b, .771f * sinf(a), -.02f, .82f * cosf(a)), .036f, .04f, 4, 0xfab260);
        float q = a + PI / 16;
        taper(x + .714f * sinf(q), y + .07f, z + .714f * cosf(q), .192f, .121f,
              .143f + .071f * (j % 2), 6, j % 2 ? 0xf9d196 : 0xffecbb);
    }
}
void lampBeetle(const Game *g) {
    const Save *p = &g->p;
    Site spot = liveSite(g, PENNY);
    if (spot.area != p->area || !inView(spot.x, spot.z, 1.45f))
        return;
    V at = {spot.x, surface(p->area, spot.x, spot.z), spot.z};
    float d = dist(at.x - eye.x, at.z - eye.z);
    if (d > 33 || d < .76f)
        return;
    const Caravan *f = &g->caravan;
    float t = g->tick * DT, step = f->step;
    bool escort = (p->amber & (COAXED | IN_YARD)) == COAXED;
    float pace = escort ? clamp(f->speed * .277f, 0, 1) : 0;
    float bearing =
        escort ? f->bearing : (p->amber & IN_YARD ? 1.12f : 2.39f) + .126f * sinf(t * 1.153f);
    if (g->page == TALK && g->dialog == PENNY)
        bearing = yaw + PI - .44f;
    Beetle b = {at,
                sinf(bearing),
                cosf(bearing),
                .018f * sinf(2.93f * t) + .026f * pace * sinf(step * 2),
                .032f * cosf(t * 3.7f) + .062f * pace,
                d > 12};
    float light = 1.f + .187f * sinf(t * 4.1f);
    int lid = g->tick % 236;
    float blink = clamp(.25f * fabsf(lid - 5.f), .083f, 1.f);
    contact(p->area, at.x, at.z, .707f, .697f, 157);
    if (p->area == FIELD && linedBasket(p)) {
        basket(b);
        b.p.y += .169f;
        b.bob = .018f * cosf(t * 1.64f) - .038f;
        b.nod = -.076f;
        blink = .099f;
        light = .91f + .238f * cosf(t * 1.64f);
    }
    legs(b, pace, step);
    oval(b, (V){0, .49f, -.195f}, .432f, .384f, .579f, b.far ? 6 : 9, BELLY);
    oval(b, (V){0, .478f, -.564f}, .347f, .284f, .339f, b.far ? 6 : 9, shade(0xffc043, light));
    oval(b, (V){0, .521f, .068f}, .398f, .308f, .282f, 7, FIR);
    for (int s = -1; s <= 1; s += 2)
        elytra(b, s, (.18f + pace * .19f) * (.5f + .5f * sinf(4.84f * t)), light);
    face(b, t, light, blink);
    stats.actors++;
}
