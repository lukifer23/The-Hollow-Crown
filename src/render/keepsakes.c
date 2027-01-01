#include "interface.h"

enum {
    BRASS = 0xf5aa49,
    HONEY = 0xffdf8b,
    TOFFEE = 0xaf5729,
    VELVET = 0x3a224c,
    ENAMEL = 0x22435d,
    ICE = 0x51cfff,
    JADE = 0x4fe699,
    PEARL = 0xfffadb
};

typedef struct {
    V center;
    float size, sn, cs;
} Face;

static Face facing(V at, float size, float angle) {
    return (Face){at, size, sinf(angle), cosf(angle)};
}

static V pt(Face f, float x, float y, float d) {
    return (V){f.center.x + f.size * (x * f.cs + d * f.sn), f.center.y + f.size * y,
               f.center.z + f.size * (x * f.sn - d * f.cs)};
}

static void lit(int start) {
    for (int i = start; i < nv; i++)
        verts[i].a = 0;
}

static void diamond(Face f, float y, float d, float w, float h, Color color) {
    V a = pt(f, 0, y + h, d), b = pt(f, w, y, d), c = pt(f, 0, y - h, d), e = pt(f, -w, y, d),
      peak = pt(f, 0, y, d + .22f * w);
    tri(a, b, peak, shade(color, .88f));
    tri(b, c, peak, shade(color, .66f));
    tri(c, e, peak, color);
    tri(e, a, peak, shade(color, 1.25f));
}

static void leaf(Face f) {
    V root = pt(f, -.42f, -.63f, 0), tip = pt(f, .42f, .73f, 0), mid = pt(f, .03f, .09f, .14f);
    for (int i = -1; i <= 1; i += 2) {
        V a = pt(f, i * .39f - .148f, -.204f - i * .191f, 0),
          b = pt(f, i * .319f + .121f, .318f - i * .117f, 0);
        tri(root, a, mid, i == 1 ? 0x218575 : 0x46b858);
        tri(a, b, mid, i == 1 ? 0x2cc695 : 0xabf670);
        tri(b, tip, mid, i == 1 ? JADE : 0xecff9b);
        limb(mid, b, .032f * f.size, .011f * f.size, 3, PEARL);
        limb(pt(f, -.18f, -.239f, .09f), a, .031f * f.size, .01f * f.size, 3, HONEY);
    }
    limb(pt(f, -.542f, -.83f, 0), mid, .058f * f.size, .036f * f.size, 4, HONEY);
    limb(mid, tip, .036f * f.size, 0, 4, PEARL);
}

static void flake(Face f) {
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3, s = sinf(a), c = cosf(a);
        V tip = pt(f, .84f * s, .84f * c, 0),
          left = pt(f, .43f * s - .142f * c, .43f * c + .142f * s, .038f),
          right = pt(f, .43f * s + .142f * c, .43f * c - .142f * s, .038f),
          mid = pt(f, .42f * s, .42f * c, .116f);
        tri(tip, left, mid, PEARL);
        tri(tip, right, mid, ICE);
        tri(mid, left, f.center, 0x6cbaf7);
        tri(mid, right, f.center, 0x3891f2);
        for (int j = -1; j <= 1; j += 2)
            limb(mid, pt(f, .58f * s + j * .249f * c, .58f * c - j * .249f * s, 0), .059f * f.size,
                 .021f * f.size, 4, 0xb3faff);
    }
    limb(f.center, pt(f, 0, 0, .229f), .194f * f.size, .13f * f.size, 6, PEARL);
}

static void floatMark(Face f) {
    V a = pt(f, -.72f, -.152f, 0), b = pt(f, .72f, -.152f, 0);
    quad(a, b, pt(f, .391f, -.461f, .073f), pt(f, -.43f, -.461f, .073f), BRASS);
    tri(pt(f, -.044f, .673f, 0), pt(f, -.044f, -.07f, .035f), pt(f, -.56f, -.07f, 0), PEARL);
    tri(pt(f, .044f, .551f, 0), pt(f, .044f, -.07f, .035f), pt(f, .51f, -.07f, 0), JADE);
    limb(pt(f, -.66f, -.628f, .01f), pt(f, .63f, -.628f, .01f), .041f * f.size, .034f * f.size, 4,
         ICE);
}

// One crest for each window. Off the table the rendering deliberately
// skips the wirework and uses one cut gem in place of each miniature.
void goldenBand(const Save *p, V at, float size, float spin, bool detailed) {
    int n = detailed ? 30 : 15;
    float base = spin + .37f;
    for (int i = 0; i < n; i++) {
        Face f = facing(at, size, base + 2 * PI * i / n),
             g = facing(at, size, base + 2 * PI * (i + 1) / n);
        quad(pt(f, 0, .06f, .725f), pt(g, 0, .06f, .725f), pt(g, 0, .385f, .754f),
             pt(f, 0, .385f, .754f), i % 2 ? ENAMEL : 0x295269);
        for (int j = 0; j < 2; j++) {
            float h = j ? .354f : .057f, d = j ? .761f : .731f;
            quad(pt(f, 0, h - .046f, d), pt(g, 0, h - .046f, d), pt(g, 0, h + .041f, d),
                 pt(f, 0, h + .041f, d), (i + j) % 3 ? BRASS : HONEY);
            if (detailed) {
                quad(pt(f, 0, h + .041f, d), pt(g, 0, h + .041f, d), pt(g, 0, h + .062f, d - .05f),
                     pt(f, 0, h + .062f, d - .05f), HONEY);
                quad(pt(f, 0, h + .062f, d - .05f), pt(g, 0, h + .062f, d - .05f),
                     pt(g, 0, h - .049f, d - .05f), pt(f, 0, h - .049f, d - .05f), TOFFEE);
            }
        }
    }
    for (int i = 0; i < 5; i++) {
        float a = base + (2 * i - 1) * PI / 5;
        Face f = facing(at, size, a), join = facing(at, size, a + PI / 5);
        V top = pt(f, 0, 1.05f, .88f);
        for (int j = -1; j <= 1; j += 2) {
            V outer = pt(f, .44f * j, .34f, .633f), elbow = pt(f, .27f * j, .508f, .739f);
            tri(outer, elbow, pt(f, 0, .31f, .75f), j == 1 ? BRASS : TOFFEE);
            tri(elbow, top, pt(f, 0, .321f, .75f), j == 1 ? BRASS : HONEY);
            if (detailed) {
                limb(outer, elbow, size * .032f, size * .038f, 4, HONEY);
                limb(elbow, top, size * .039f, size * .012f, 4, HONEY);
            }
        }
        diamond(f, .545f, .827f, .246f, .355f, TOFFEE);
        diamond(f, .545f, .846f, .215f, .312f, HONEY);
        diamond(f, .545f, .866f, .184f, .257f, VELVET);
        diamond(join, .326f, .763f, .108f, .248f, BRASS);
        diamond(join, .334f, .782f, .076f, .17f, 0xd44e52);
        diamond(f, .194f, .763f, .088f, .088f, HONEY);
        bool snow = i == 0 && p && p->firstFire, green = i == 1 && p && p->secondFire;
        int first = nv;
        if (detailed && (snow || green || i == 3)) {
            Face stone = facing(pt(f, 0, .541f, .921f), size * .238f, a);
            if (snow)
                flake(stone);
            else if (green)
                leaf(stone);
            else
                floatMark(stone);
        } else if (snow || green)
            diamond(f, .54f, .923f, .152f, .203f, snow ? ICE : JADE);
        if (snow || green)
            diamond(f, 1.02f, .891f, .062f, .112f, snow ? ICE : JADE);
        lit(first);
    }
}

static void letter(Face f, int ink) {
    Color color = ink == 1 ? 0xf56893 : 0x4fba88;
    quad(pt(f, -.9f, -.559f, 0), pt(f, .9f, -.559f, 0), pt(f, .9f, .559f, 0), pt(f, -.9f, .559f, 0),
         0xe7ac61);
    tri(pt(f, -.9f, -.559f, .02f), pt(f, .9f, -.559f, .02f), pt(f, 0, .17f, .02f), 0xffdb9c);
    tri(pt(f, -.9f, .56f, .032f), pt(f, .9f, .56f, .032f), pt(f, 0, -.163f, .032f), 0xffedc1);
    for (int i = -1; i <= 1; i += 2) {
        V tip = pt(f, i * .58f, .71f, .051f);
        tri(pt(f, 0, .274f, .049f), pt(f, i * .502f, .08f, .051f), tip, 0xc75232);
        tri(pt(f, i * .35f, .346f, .052f), pt(f, i * .478f, .162f, .056f),
            pt(f, i * .518f, .587f, .054f), 0x773347);
    }
    diamond(f, .124f, .065f, .514f, .428f, 0xee6f34);
    for (int i = -1; i <= 1; i += 2) {
        tri(pt(f, 0, -.297f, .123f), pt(f, .517f * i, .119f, .082f),
            pt(f, .119f * i, -.086f, .177f), PEARL);
        limb(pt(f, i * .189f, .083f, .176f), pt(f, i * .189f, .083f, .214f), .044f * f.size,
             .04f * f.size, 6, INK);
    }
    limb(pt(f, 0, -.23f, .109f), pt(f, 0, -.23f, .181f), .084f * f.size, .046f * f.size, 5, INK);
    // The colored wax seal also shows when the letter is turned over.
    limb(pt(f, 0, 0, -.014f), pt(f, 0, 0, -.067f), .314f * f.size, .291f * f.size, 9, color);
    for (int i = 0; i < 8; i++) {
        float a = PI * i / 4;
        limb(pt(f, 0, 0, -.074f), pt(f, .245f * sinf(a), .245f * cosf(a), -.074f), .071f * f.size,
             .032f * f.size, 5, HONEY);
        limb(pt(f, i * .2f - .696f, -.48f, .057f), pt(f, i * .2f - .592f, -.382f, .057f),
             .028f * f.size, .028f * f.size, 4, color);
    }
}

#if defined(__APPLE__)
// Stretch the velvet beyond the widest supported aperture. The old
// box ended inside the picture when the camera saw past the page.
static void displayCase(void) {
    int first=nv;
    box3(0,-.14f,1.37f,22,7,.07f,0x213553);
    box3(0,-.121f,0,22,.124f,4,0x412d49);
    appleMaterial(first,DFCaseVelvet);
    first=nv;
    for (int i=0;i<2;++i) {
        float z=1.214f-.036f*i;
        linkBeam((V){-14,.04f,z},(V){14,.04f,z},.018f,.018f,6,i ? TOFFEE : BRASS);
    }
    for (int i=-5;i<=6;++i) {
        if (i==0) continue;
        float x=-.85f+i*2.62f;
        for (int j=-1;j<=1;j+=2)
            linkBeam((V){x+.046f*j,.04f,1.26f},(V){x+.046f*j,6,1.26f},
                     .009f,.009f,4,0xbd805c);
        for (int j=0;j<7;++j) {
            float y=.38f+.59f*j;
            diamond(facing((V){x,y,1.21f},.09f,0),0,.02f,.72f,1.3f,HONEY);
            diamond(facing((V){x,y,1.198f},.06f,0),0,.02f,.65f,1.2f,0x743e51);
        }
    }
    appleMaterial(first,DFBrass);
}
static void specimen(int first) {
    // Each facet keeps its original paint. Select the reflectance for
    // each triangle together, including the tiny cut stones in the band.
    for (int i=first;i+2<nv;i+=3) {
        Vertex *v=verts+i;
        int tag=v->r>v->b*1.45f && v->g>v->b && v->g*2>v->r ? DFBrass :
                v->r>155 && v->g>155 && v->b>155 ? DFSteel : DFJewel;
        v[0].a=v[1].a=v[2].a=tag;
    }
}
#endif
static void caseLining(void) {
    // A star-stitched velvet lid behind the unlit model. The same scene
    // can be opened in a bright meadow or in the dark under the mill.
#if defined(__APPLE__)
    displayCase();
#else
    box3(0, -.1f, 1.37f, 5, 4, .07f, 0x17263e);
    box3(0, -.121f, 0, 4, .124f, 2.03f, 0x2e2541);
#endif
    V center = {-.85f, .83f, 1.23f};
    for (int i = 0; i < 42; i++) {
        float a = 2 * PI * i / 42, b = 2 * PI * (i + 1) / 42;
        for (int j = 0; j < 2; j++) {
            V p = center;
            float r = 1.607f + .12f * j;
            p.x += r * sinf(a);
            p.y += r * cosf(a);
            V q = {center.x + r * sinf(b), center.y + r * cosf(b), center.z};
            limb(p, q, .011f, .011f, 3, j ? 0x645676 : 0x8e675e);
            if (j && !(i % 3))
                diamond(facing(p, .104f, 0), 0, .1f, .512f, 1, 0xd2a769);
            if (!j)
                tri(center, p, q, i % 2 ? 0x213757 : 0x223a57);
        }
    }
}
// Like the small versions on a shelf at home. Here the traveler can
// turn the case over and see the work on the other side.
static void needle(Face f, float t) {
    V eyelet = pt(f, .29f, .47f, 0), tip = pt(f, .52f, .8f, 0);
    limb(eyelet, pt(f, -.59f, -.57f, 0), .059f, .004f, 8, 0xb0dced);
    for (int i = -1; i <= 1; i += 2) {
        V wing = pt(f, .405f + i * .107f, .635f - i * .074f, 0);
        limb(eyelet, wing, .041f, .032f, 6, 0xbce6ff);
        limb(wing, tip, .032f, .04f, 6, 0xe4ffff);
    }
    // The thread goes through the eye, with a short end behind.
    V last = pt(f, .39f, .63f, 0);
    V loose = pt(f, .35f, .45f, -.24f);
    limb(last, loose, .026f, .025f, 5, BRASS);
    limb(loose, pt(f, .57f, .08f, -.31f), .025f, .011f, 5, HONEY);
    for (int i = 0; i <= 28; i++) {
        float a = i * .23f;
        V next = pt(f, .39f - i * .026f + .267f * sinf(a),
                    .62f - .032f * i - .094f * sinf(a * .56f),
                    .19f + .17f * sinf(1.7f * t + a) * (i / 28.f));
        limb(last, next, .024f, .024f, 5, i % 11 == 5 ? PEARL : HONEY);
        last = next;
    }
    diamond(facing(last, .076f, 0), 0, 0, .69f, 1, PEARL);
}

static void spring(Face f) {
    V last = pt(f, .46f, -.47f, 0);
    limb(pt(f, -.11f, -.47f, 0), last, .071f, .056f, 6, TOFFEE);
    // Wound from one length of copper with a silver mark at each turn.
    // Share each cross-section between neighbors. Capped rods leave
    // hairline gaps when the spring turns edge on.
    V rings[2][8];
    for (int i = 0; i <= 64; i++) {
        float a = (i % 16) * PI / 8, x = cosf(a), d = sinf(a), y = -.47f + 1.045f * i / 64;
        last = pt(f, .46f * x, y, .46f * d);
        V *near = rings[i % 2], *far = rings[1 - i % 2];
        for (int j = 0; j < 8; j++) {
            float r = .46f + .056f * cosf(j * PI / 4);
            near[j] = pt(f, r * x, y + .056f * sinf(j * PI / 4), r * d);
        }
        if (!i)
            continue;
        for (int j = 0; j < 8; j++) {
            int k = (j + 1) % 8;
            Color color = shade(i % 16 == 3 ? 0xeaffff : 0xff9146,
                                .93f + .32f * sinf((j + .5f) * PI / 4) + .07f * d);
            tri(far[j], near[j], near[k], color);
            tri(far[j], near[k], far[k], color);
        }
    }
    V bend = pt(f, .16f, .75f, 0);
    limb(last, bend, .056f, .053f, 7, BRASS);
    limb(bend, pt(f, -.15f, .62f, 0), .053f, .074f, 7, 0xd0f8ff);
}

static void lastBell(Face f) {
    V shoulder = pt(f, 0, .42f, 0), skirt = pt(f, 0, -.28f, 0);
    limb(skirt, shoulder, .46f, .28f, 16, 0xe88242);
    limb(shoulder, pt(f, 0, .55f, 0), .28f, .14f, 16, BRASS);
    limb(pt(f, 0, -.43f, 0), skirt, .61f, .46f, 16, HONEY);
    limb(pt(f, 0, -.5f, 0), pt(f, 0, -.43f, 0), .63f, .61f, 16, BRASS);
    limb(pt(f, 0, -.62f, 0), pt(f, 0, -.5f, 0), .077f, .149f, 8, HONEY);
    for (int i = -1; i <= 1; i += 2) {
        V grip = pt(f, i * .13f, .71f, 0);
        limb(pt(f, i * .08f, .52f, 0), grip, .051f, .042f, 6, TOFFEE);
        limb(grip, pt(f, 0, .84f, 0), .042f, .052f, 6, BRASS);
    }
    V lip = pt(f, -.14f, -.51f, .632f), chip = pt(f, -.131f, -.43f, .606f),
      hook = pt(f, .049f, -.28f, .473f), kink = pt(f, -.075f, -.14f, .437f);
    limb(lip, chip, .047f, .042f, 5, VELVET);
    limb(chip, hook, .042f, .029f, 5, VELVET);
    limb(hook, kink, .033f, .028f, 5, VELVET);
    limb(kink, pt(f, .094f, .073f, .373f), .028f, .008f, 5, VELVET);
    float turn = atan2f(f.sn, f.cs);
    for (int i = 0; i < 10; i++) {
        float angle = i * PI / 5;
        V jewel = pt(f, .318f * sinf(angle), .26f, .318f * cosf(angle));
        diamond(facing(jewel, .094f, angle + turn), 0, .21f, .8f, 1, HONEY);
    }
}

static void orchardGate(Face f) {
    V crown = pt(f, 0, .68f, 0);
    limb(pt(f, -.51f, -.49f, 0), pt(f, .51f, -.49f, 0), .064f, .064f, 7, BRASS);
    for (int i = -1; i <= 1; i += 2) {
        V heel = pt(f, i * .48f, -.53f, 0), knee = pt(f, i * .57f, .12f, 0),
          elbow = pt(f, i * .34f, .53f, 0), shoot = pt(f, i * .257f, .14f, .07f);
        limb(heel, knee, .094f, .067f, 7, 0xf2853f);
        limb(knee, elbow, .075f, .055f, 7, HONEY);
        limb(elbow, crown, .069f, .048f, 7, 0xf2853f);
        limb(knee, shoot, .051f, .032f, 6, BRASS);
        limb(shoot, pt(f, i * .111f, .36f, .04f), .077f, .009f, 6, 0xc1f657);
        limb(elbow, pt(f, i * .61f, .68f, 0), .078f, .006f, 6, JADE);
        V stem = pt(f, i * .257f, -.051f, .071f), middle = pt(f, i * .257f, -.134f, .071f);
        limb(shoot, stem, .028f, .024f, 5, HONEY);
        limb(middle, stem, .153f, .1f, 9, 0xff6b4c);
        limb(middle, pt(f, i * .257f, -.288f, .071f), .153f, .069f, 9, 0xe8433b);
        diamond(facing(pt(f, i * .257f - .053f, -.128f, .211f), .046f, 0),
                0, 0, .75f, 1, PEARL);
    }
    limb(crown, pt(f, 0, .87f, 0), .081f, .01f, 6, HONEY);
}

void keepsakePortrait(const Game *g) {
    float t = renderPose(g) * DT;
#if defined(__APPLE__)
    day=1;
#endif
    eye = (V){1.006f, 1.725f, -3.502f};
    pitch = .213f;
    yaw = 0;
    caseLining();
    V at = {-.341f, .448f, .035f};
#if defined(__APPLE__)
    int start=nv;
    taper(at.x,-.004f,at.z,.764f,.733f,.056f,44,TOFFEE);
    taper(at.x,.052f,at.z,.746f,.718f,.039f,44,BRASS);
    appleMaterial(start,DFBrass);
    start=nv;
    taper(at.x,.091f,at.z,.716f,.726f,.199f,44,0x532339);
    appleMaterial(start,DFCaseVelvet);
    start=nv;
    taper(at.x,.278f,at.z,.747f,.85f,.052f,44,BRASS);
    taper(at.x,.33f,at.z,.87f,.844f,.021f,44,HONEY);
    appleMaterial(start,DFBrass);
    start=nv;
    taper(at.x,.35f,at.z,.849f,.808f,.068f,44,VELVET);
    taper(at.x,.418f,at.z,.808f,.766f,.048f,44,0x552b46);
    appleMaterial(start,DFCaseVelvet);
    start=nv;
#else
    taper(at.x, -.004f, at.z, .731f, .726f, .291f, 16, 0x612e3a);
    taper(at.x, .278f, at.z, .747f, .85f, .052f, 16, BRASS);
    taper(at.x, .33f, at.z, .871f, .756f, .136f, 16, VELVET);
#endif
    at.y += .023f + .025f * sinf(t * 1.69f);
    if (g->row == GOLD_BAND) {
        goldenBand(&g->p, at, 1, g->spin, true);
    } else {
        at.y += .565f;
        Face face = facing(at, .914f, g->spin + .371f);
        int first = nv;
        if (g->row == LEAF_SEAL)
            leaf(face);
        else if (g->row == SNOW_SEAL)
            flake(face);
        else if (g->row == FOX_SEAL)
            letter(face, g->p.skyInk);
        else if (g->row == SILVER_THREAD)
            needle(face, t);
        else if (g->row == RETURN_COIL)
            spring(face);
        else if (g->row == VAULT_NOTE)
            lastBell(face);
        else
            orchardGate(face);
        lit(first);
    }
#if defined(__APPLE__)
    specimen(start);
#endif
    stats.actors++;
}

void keepsakePanel(const Game *g) {
    static const char *names[KEEPS] = {"The hollow crown", "Rime's snowflake", "Wick's leaf",
                                       "Fox's reply", "Lamplighter's Needle", "Return spring",
                                       "The Last Bell", "Orchard in Winter"};
    static const int icons[KEEPS] = {I_CROWN, I_SPARK, I_LEAF, I_BOOK,
                                     I_LAMP, I_HAMMER, I_BELL, I_BLOOM};
    const Save *p = &g->p;
    int k = g->row;
    int n = 0, selected = 0;
    int tray[KEEPS];
    for (int i = 0; i < KEEPS; i++)
        if (kept(p, i)) {
            if (i == k)
                selected = n;
            tray[n++] = i;
        }
    if (TOUCH_UI && n>1) {
        // Every earned object is available in one tap. The remaining
        // left side stays clear for examining both sides of its model.
        panel(25,8,590,82);
        for (int j=0;j<n;++j) {
            int x=320-36*n+j*72+1,kind=tray[j];
            bool active=kind==k;
            touchBox(x,14,70,70,13,active ? GOLD : MUTED,255);
            touchBox(x+2,16,66,66,11,active ? SELECTED : INK,255);
            icon(x+16,30,38,icons[kind],active ? GOLD : CREAM);
            touchCell(x,14,70,70,TOUCH_RELIC,kind,0);
            touchName(names[kind]);
            touchStatus("",active);
        }
    } else {
        panel(24, 24, 592, 63);
        icon(42, 38, 36, I_BEZEL, TEAL);
        label(89, 36, 1, GOLD, "Keepsakes");
        if (n > 4)
            label(290, 43, 0, CREAM, "%d / %d", selected + 1, n);
        if (!TOUCH_UI) label(410, 43, 0, CREAM, "L1 / R1   Turn");
    }
    panel(284, 96, 332, TOUCH_UI ? 305 : 363);
    label(-450, 110, 1, GOLD, "%s", names[k]);
    if (k >= SILVER_THREAD)
        label(306, 156, 0, TEAL, "%s", g->hint ? "How to use it" : "The Last Watchfire");
    else if (k == GOLD_BAND && !g->hint)
        label(306, 156, 0, TEAL, "%d of 5 windows lit", p->firstFire + p->secondFire);
    else {
        const char *line = k == GOLD_BAND   ? "The ferryman's mark"
                           : k == FOX_SEAL  ? (p->skyInk == 1 ? "Pink sky" : "Green sky")
                           : k == SNOW_SEAL ? "The first fire"
                                            : "The second fire";
        label(306, 156, 0, TEAL, "%s", line);
    }
    const char *story=keepsakeStory(g);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        // The visible pedestal is itself the accessible control. Keep
        // the item tray, reading pane and lower strip separate.
        touchCell(12,94,262,306,TOUCH_TURN_RELIC,k,0);
        touchName("Turn model");
        touchStatus(names[k],false);
        char words[768];
        touchWording(story,words,sizeof words);
        snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s",names[k],words);
        appleDisplay.readingFrame=(DFPrompt){284,96,332,305};
    }
#endif
    paragraph(story, 306, 190, 286, CREAM);
    rect(306, 347, 287, 2, GOLD, 131);
    int id = keepsakeLead(g);
    if (TOUCH_UI) {
        if (k==FOX_SEAL) {
            bool pink=wingInk(p)==1;
            icon(304,361,26,I_LEAF,pink ? 0xff9fbc : 0x74f0ca);
            label(339,363,0,CREAM,"%s wings",pink ? "Pink" : "Green");
            label(-320,425,0,TEAL,"Y   Change wing color");
        } else if (k>=SILVER_THREAD) {
            label(306,363,0,TEAL,"%s",g->hint ? "Practical note" : "Keepsake story");
            label(-320,425,0,TEAL,"Y   %s",g->hint ? "Turn over" : "How to use it");
        } else label(306,363,0,TEAL,"%s",questTitle(id));
        label(-320,425,0,TEAL,"Drag or tap model     A   %s     B   Back",completed(p,id) ? "Read story" : "Read hint");
        return;
    }
    if (k == FOX_SEAL) {
        int color = wingInk(p);
        Color dye = color == 1 ? 0xff9fbc : 0x74f0ca;
        icon(302, 358, 25, I_LEAF, dye);
        label(335, 358, 0, dye, "%s", color == 1 ? "Pink wings" : "Green wings");
        label(306, 385, 0, CREAM, "Y   Change wing color");
    } else if (k >= SILVER_THREAD)
        label(306, 365, 0, TEAL, "%s", g->hint ? "Y   Turn the note over" : "Y   How to use it");
    else
        label(306, 365, 0, TEAL, "%s", questTitle(id));
    label(306, 412, 0, CREAM,
          completed(p, id) ? "A   Read story     B   Back" : "A   Read hint     B   Back");
    if (n < 2)
        return;
    panel(23, 394, 244, 65);
    label(33, 411, 0, GOLD, "<");
    label(238, 411, 0, GOLD, ">");
    // Only earned objects take up a slot. Slide at the ends of the
    // original four-place tray and keep the current object in sight.
    int shown = n > 4 ? 4 : n;
    int first = selected < shown ? 0 : selected - shown + 1;
    int x = 123 - (shown - 1) * 23;
    for (int j = first; j < first + shown; j++) {
        int i = tray[j];
        if (i == k)
            rect(x + 1, 403, 40, 41, SELECTED, 255);
        icon(x + 5, 408, 31, icons[i], i == k ? GOLD : MUTED);
        x += 46;
    }
}
