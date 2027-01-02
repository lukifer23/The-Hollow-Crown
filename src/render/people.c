#include "humanoid.h"
#include "visibility.h"
#include "memories.h"
#include "expression.h"
#include "conversations.h"
#include "manners.h"
#include "dungeon.h"
#include "joinery.h"
#if defined(__APPLE__)
#include "DFCloth.h"
#include "DFPoseClock.h"
#include "DFYard.h"
#ifdef DF_IOS_PORT
#include "sight.h"
#include "DFStride.h"
#include "DFSeat.h"
#endif
#include "DFFigures.h"
#endif

enum Material {
    WOOL,
    DEEP,
    TRIM,
    COLLAR,
    LEATHER,
    POUCH,
    BRASS,
    MAIL_PLATE,
    SKIN,
    BLUSH,
    LIP,
    HAIR,
    HAIRLIGHT,
    BROW,
    TROUSERS,
    EYES,
    IRIS,
    IVORY,
    INK,
    GEM,
    GILT,
    METAL,
    FIRE,
    LINING,
    PIPING,
    FROST,
    POLISH,
    FABRIC,
    SCARLET,
    SUNSTONE,
    MOONSTONE,
    DYES
};
#include "people.h"
#ifdef DF_IOS_PORT
#include "DFRibbon.inc"
#include "DFPost.inc"
#endif

const Color threads[THREAD_DYES] = {0xffbb4b, 0xffefe0, 0x4be4d5, 0xf14557,
                                    0x86b7ff, 0xb6db5a, 0xd595ff, 0xfe8351};
const Color coats[DYES_COAT] = {0xc1364b, 0x11848b, 0x804dac, 0x2957ac, 0x318056, 0xd66628};
static const Model *const details[] = {
    &detail0,  &detail1,  &detail2,  &detail3,  &detail4,  &detail5,  &detail6,  &detail7,
    &detail8,  &detail9,  &detail10, &detail11, &detail12, &detail13, &detail14, &detail15,
    &detail16, &detail17, &detail18, &detail19, &detail20, &detail21, &detail22, &detail23,
    &detail24, &detail25};
_Static_assert(COUNT(details) == RESIDENTS, "a portrait for each resident");
static const Model *const costumes[] = {&dress0,  &dress1,  &dress2,  &dress3,  &dress4,  &dress5,
                                        &dress6,  &dress7,  &dress8,  &dress9,  &dress10, &dress11,
                                        &dress12, &dress13, &dress14, &dress15, &dress16, &dress17,
                                        &dress18, &dress19, &dress20, &dress21, &dress22, &dress23,
                                        &dress24, &dress25};
_Static_assert(COUNT(costumes) == RESIDENTS, "a costume for each resident");

static const struct {
    float breadth;
    Color hair, skin, scarf;
} residents[] = {
    {1.04f, 0xdcd4ba, 0xe9a675, 0xf4aa38},  // Keeper
    {1.156f, 0x512f38, 0xb76b49, 0xfa9f41}, // Smith
    {1.216f, 0x844629, 0xf4af7d, 0x843837}, // Innkeeper
    {1.04f, 0x332943, 0x985439, 0x90e2c3},  // Trader
    {1.046f, 0x864d35, 0xe49863, 0xe7be61}, // Shepherd
    {1.02f, 0xc85e28, 0xf7b980, 0xfece6d},  // Pip
    {.96f, 0xa9a3ad, 0x994f36, 0xd19f57},   // Sage
    {1.061f, 0x593e32, 0xba6a46, 0xc64434}, // Guard
    {.94f, 0x583034, 0xf3b787, 0xffd374},   // Healer
    {.96f, 0x35293a, 0xb77d62, 0x84e6e7},   // Stranger
    {1.041f, 0x45303c, 0x9e553a, 0xcc3c3b}, // Ama
    {1.092f, 0xf5b150, 0xc67d48, 0x9ae3de}, // Orla
    {1.019f, 0x98c9cf, 0x774639, 0xfee474}, // Nim
    {1.11f, 0x30293b, 0xb36c52, 0x66ecdf},  // Yara
    {1.057f, 0x583034, 0x99523d, 0xffbf58}, // Eda
    {1.123f, 0xe4d6b2, 0x895439, 0x71cbd2}, // Jory
    {1.061f, 0x713c2c, 0x884837, 0xffb65a}, // Bess
    {1.024f, 0x40283b, 0xe49056, 0x6cdfc6}, // Kit
    {1.19f, 0x78422e, 0xb96d49, 0x68d4c1},  // Hobb
    {.994f, 0xb54024, 0xe99461, 0xffac44},  // Iris
    {1.058f, 0x462041, 0x9a503b, 0x61e5db}, // Tansy
    {1.086f, 0xd6c0ad, 0xc1815d, 0xe35837}, // Joss
    {1.204f, 0xa9a3a8, 0xd99a72, 0xe7b25a}, // Brock
    {.981f, 0x9c3f22, 0xf2b283, 0x59b9c9},  // Dot
    {1.02f, 0x5a2a48, 0x9a503b, 0xffc861},  // Sedge
    {1.22f, 0xd9d4cc, 0xb9774f, 0xe4694f},  // Pollard
};
_Static_assert(COUNT(residents) == RESIDENTS, "a look for every resident");
const Color hairDyes[] = {0x68313a, 0x302638, 0xc86129, 0xf1bd63,
                          0xc5cdda, 0x82508a, 0x245570, 0x4a3027};
const Color complexions[] = {0xf5b07c, 0xa85838, 0x743f30, 0xd78359, 0xffcfac, 0x573134, 0xcd8667};

static const Pattern patterns[] = {
    {FEATHER_MAIL, &guardTravel, &guardFine, 0x304a76, 0xf05c36, 0x1b3056, 0xffeaac, 0x609fbe},
    {POST_RIDER, &postTravel, &postFine, 0x774131, 0xfec361, 0x582335, 0xf4ae43, 0xa03934},
    {GLASSBINDER, &glassTravel, &glassFine, 0x454883, 0x66fffc, 0x292756, 0x267e99, 0x9890fe},
    {STORMWEAVE, &snowTravel, &snowFine, 0x304f78, 0x67ddff, 0x26304f, 0x8ae7fe, 0x5195bf},
    {MOSSCLOAK, &mossTravel, &mossFine, 0x22534d, 0x71d89d, 0x153c3c, 0xd6af4c, 0x33816c},
    {SUN_HERON, &heronTravel, &heronFine, 0x234366, 0xff5b31, 0x211f42, 0x188190, 0x72edd5},
    {PATCHWORK, &quiltTravel, &quiltFine, 0x2e6377, 0xffce59, 0x41274d, 0xd94342, 0xf79733},
    {WARDEN_SASH, &wardenTravel, &wardenFine, 0x9a6b45, 0xffc64a, 0x1c2749, 0x5f8fc4, 0x8fb7dd},
    {FERRY_COAT, &ferryTravel, &ferryFine, 0x7a4433, 0xffe9bd, 0x17474f, 0xe8604a, 0xf6b84a},
    {SMITH_APRON, &apronTravel, &apronFine, 0x454254, 0xff9a4a, 0x3c2a34, 0xf2e6cc, 0xd9a03f},
    {NIGHTCOAT, &nightTravel, &nightFine, 0x5a4a8c, 0xffd98a, 0x2f3766, 0xf0a8b8, 0x8fd0e0},
    {BEACH_COAT, &shoreTravel, &shoreFine, 0x3f8f8a, 0xff8f6a, 0x2c4a5a, 0xf2e6cc, 0x9fe8d8},
    {LAMP_CAPE, &lampTravel, &lampFine, 0x2f3a68, 0xffc64a, 0x1d2444, 0xd9a648, 0xffe9a8},
    {DAWN_COAT, &dawnTravel, &dawnFine, 0xe07a6a, 0xffd98a, 0x4a4f8c, 0xf2b0a8, 0xffe9a8},
    {STORY_COAT, &talesTravel, &talesFine, 0x6a3a68, 0xffd98a, 0x3a2348, 0xb87a9c, 0xffe9a8},
    {STAR_CAPE, &lampTravel, &lampFine, 0x3a2f78, 0xfff0a8, 0x241c50, 0xc8d4f4, 0xfff6d0},
    {BERRY_COAT, &snowTravel, &snowFine, 0x3f7a4a, 0xff8f7a, 0x7a1f2c, 0xfaf4ec, 0xf0c45c},
    {BEE_COAT, &dawnTravel, &dawnFine, 0x5a3a2a, 0xffe08a, 0x3a2620, 0xffc62e, 0xf0a030},
    {MOTH_COAT, &lampTravel, &lampFine, 0x8f7fc4, 0xf6f0ff, 0x5f5494, 0xe4dcf8, 0xc8f0ff},
    {WARDEN_PLATE, &guardTravel, &guardFine, 0x59627c, 0xf0b85a, 0x2a2f45, 0x8d97b4, 0xc9a25a}};
const Pattern *design(int id) {
    for (int i = 0; i < COUNT(patterns); ++i)
        if (patterns[i].id == id)
            return &patterns[i];
    return NULL;
}

// A little sky in the catchlight keeps detail on dark hair and avoids
// clipping pale dyes to white.
static Color highlight(Color c) {
    int r = c >> 16, g = (c >> 8) & 255, b = c & 255;
    return ((r + (255 - r) * 23 / 100) << 16) | ((g + (255 - g) * 19 / 100) << 8) |
           (b + (255 - b) * 26 / 100);
}
static void dyes(Rig *r, const Look *a, Color coat, const Pattern *s) {
    Color colors[] = {coat,
                      shade(coat, .58f),
                      0xffcc62,
                      a->scarf,
                      0x4a2c32,
                      0x9e5733,
                      0xe79b38,
                      0x819cb3,
                      a->skin,
                      shade(a->skin, .81f),
                      0x893e3a,
                      a->hair,
                      highlight(a->hair),
                      shade(a->hair, .61f),
                      0x35314b,
                      0x261e35,
                      0x397d78,
                      0xffeecc,
                      0x241e36,
                      0x7efcde,
                      0xf4a432,
                      0,
                      0,
                      0,
                      0,
                      0xaccae6,
                      0,
                      coat,
                      0xdb4237,
                      0xffcc5d,
                      0x88dfea};
    _Static_assert(COUNT(colors) == DYES, "palette length");
    if (s) {
        colors[METAL] = s->metal;
        colors[FIRE] = s->fire;
        colors[LINING] = colors[DEEP] = s->lining;
        colors[PIPING] = s->piping;
        colors[POLISH] = s->bright;
        if (s->id == MOSSCLOAK) {
            colors[FABRIC] = 0x226756;
            colors[WOOL] = 0x29786c;
            colors[TRIM] = 0xe6bd68;
            colors[PIPING] = 0x83c550;
            colors[METAL] = 0x164c4e;
            colors[LINING] = 0x103338;
            colors[GILT] = 0xffca4f;
            colors[LEATHER] = 0x784234;
        }
        if (s->id == WARDEN_SASH) {
            colors[FABRIC] = colors[WOOL] = 0x2b3f74;
            colors[LINING] = 0x1c2749;
            colors[GILT] = 0xe9b04c;
        }
        if (s->id == FERRY_COAT) {
            colors[FABRIC] = 0xe3a13a;
            colors[WOOL] = 0x2f7f86;
            colors[LINING] = 0x17474f;
            colors[GILT] = 0xffe0a0;
        }
        if (s->id == SMITH_APRON) {
            colors[FABRIC] = 0xc4574a;
            colors[WOOL] = 0xf2dcb8;
            colors[LEATHER] = 0x8a5538;
            colors[LINING] = 0x3c2a34;
            colors[GILT] = 0xe0a94a;
        }
        if (s->id == STORY_COAT) {
            colors[FABRIC] = 0x7c4678;
            colors[WOOL] = 0x552f5c;
            colors[LEATHER] = 0x5a3b36;
            colors[LINING] = 0xc58aa8;
            colors[GILT] = 0xffe9a8;
        }
        if (s->id == DAWN_COAT) {
            colors[FABRIC] = 0xe88a78;
            colors[WOOL] = 0x5a5f9c;
            colors[LEATHER] = 0x8a5a4a;
            colors[LINING] = 0xffd98a;
            colors[GILT] = 0xffe9a8;
        }
        if (s->id == BERRY_COAT) {
            colors[FABRIC] = 0xc9403f;
            colors[WOOL] = 0xfaf4ec;
            colors[LEATHER] = 0x7a4a38;
            colors[LINING] = 0x3f7a4a;
            colors[GILT] = 0xf0c45c;
        }
        if (s->id == BEE_COAT) {
            colors[FABRIC] = 0xf0b42e;
            colors[WOOL] = 0x5a3a2a;
            colors[LEATHER] = 0x4a3028;
            colors[LINING] = 0x5a3a2a;
            colors[GILT] = 0xffe08a;
        }
        if (s->id == MOTH_COAT) {
            colors[FABRIC] = 0xb9a4dc;
            colors[WOOL] = 0xe4dcf4;
            colors[LEATHER] = 0x7a6e94;
            colors[LINING] = 0x8fb8ec;
            colors[GILT] = 0xf6f0ff;
        }
        if (s->id == WARDEN_PLATE) {
            colors[FABRIC] = 0x3a4260;
            colors[WOOL] = 0x232a44;
            colors[LEATHER] = 0x4f3d38;
            colors[LINING] = 0x8a4a34;
            colors[GILT] = 0xe6b45c;
        }
        if (s->id == STAR_CAPE) {
            colors[FABRIC] = 0x4a3f94;
            colors[WOOL] = 0x2b2560;
            colors[LEATHER] = 0x6a5a8c;
            colors[LINING] = 0x8f7fd8;
            colors[GILT] = 0xeef2ff;
        }
        if (s->id == LAMP_CAPE) {
            colors[FABRIC] = 0x3f4f86;
            colors[WOOL] = 0x2c3766;
            colors[LEATHER] = 0x7a5a48;
            colors[LINING] = 0xa8506a;
            colors[GILT] = 0xffd98a;
        }
        if (s->id == BEACH_COAT) {
            colors[FABRIC] = 0x4fa39a;
            colors[WOOL] = 0xe8d8b0;
            colors[LEATHER] = 0x9a6a48;
            colors[LINING] = 0xf08a6a;
            colors[GILT] = 0xb8fff0;
        }
        if (s->id == NIGHTCOAT) {
            colors[FABRIC] = 0x6f64ae;
            colors[WOOL] = 0xf2e6da;
            colors[LEATHER] = 0xc98a9a;
            colors[LINING] = 0x343a6e;
            colors[GILT] = 0xffd98a;
        }
        if (s->id == GLASSBINDER)
            colors[GILT] = 0xe4c381;
        if (s->id == FEATHER_MAIL || s->id == STORMWEAVE)
            colors[LEATHER] = s->lining;
    }
    paintRig(r, colors, s ? DYES : GILT);
#if defined(__APPLE__)
    _Static_assert(HAIR==DFHairUndercoat && HAIRLIGHT==DFHairHighlight && BROW==DFHairShade, "hair dyes");
    static const uint8_t finish[MAX_PAINTS] = {
        [WOOL] = DFCloth, [DEEP] = DFCloth, [COLLAR] = DFCloth, [TROUSERS] = DFCloth,
        [LINING] = DFCloth, [PIPING] = DFCloth, [FABRIC] = DFCloth, [SCARLET] = DFCloth,
        [LEATHER] = DFHide, [POUCH] = DFHide, [BRASS] = DFBrass, [GILT] = DFBrass,
        [HAIR] = DFHair, [HAIRLIGHT] = DFHair, [MAIL_PLATE] = DFSteel, [METAL] = DFSteel,
        [GEM] = DFJewel, [SUNSTONE] = DFJewel, [MOONSTONE] = DFJewel, [POLISH] = DFSteel
    };
    r->finish = finish;
#endif
}

static bool channeling(const Pose *p) {
    return p->attacking && p->weapon == STAFF && p->arms.charge > .108f && !p->fold && !p->guard;
}
static void body(const Rig *r, const Model *clothes, bool far, bool hair, bool fine, int shape,
                 const Pose *p) {
    static const Model *const noses[] = {&bridge0, &bridge1, &bridge2, &bridge3,
                                         &bridge4, &bridge5, &bridge6, &bridge7};
    _Static_assert(COUNT(noses) == FEATURES + 2, "profiles for each face plus Orrin and Una");
#if defined(__APPLE__)
    fine = fine || (!far && applePortraitMesh(r->pose + NECK));
#endif
    if (!far)
        drawModel(r, noses[shape]);
    drawModel(r, far ? &townDistant : clothes);
    if ((clothes == &residentsNear || clothes == &townField) && !far) {
        for (int i = 0; i < 2; i++) {
            if ((!i && channeling(p)) || i == helloHand(p))
                drawModel(r, &openPalm);
            else if (!p->talking || p->hand != i)
                drawModel(r, i ? &fistRight : &fistLeft);
            else
                drawModel(r, p->cue == FINGER_POINT || p->cue == SPECTACLES ? &pointFinger
                                                                            : &openPalm);
        }
    }
    if (clothes == &townNear)
        drawModel(r, &wayfarer);
    if (clothes == &townNear || clothes == &liveryBase) {
#if defined(__APPLE__)
        if (channeling(p) || helloHand(p) == 0)
            drawModel(r, &openPalm);
        else
#endif
            drawModel(r, p->weapon == BOW || p->weapon == MAUL ? &claspLeft : &restLeft);
#ifdef DF_IOS_PORT
        if (!channeling(p) && helloHand(p)==1)
            drawModel(r, &openPalm);
        else
#endif
            drawModel(r, p->weapon && p->weapon != BOW ? &claspRight : &restRight);
    }
#if defined(__APPLE__)
    // The ink for eyes and lips lies just above the original head.
    // Smooth the lighting on that surface without lifting its vertices.
    dfFigureShape(DFPortrait);
#endif
    drawModel(r, far ? &farFace : fine ? &portrait : &roadFace);
#if defined(__APPLE__)
    dfFigureShape(DFPerson);
#endif
    if (hair)
        drawModel(r, far ? &farHair : fine ? &haircut : &crown);
}

Look residentLook(int id) {
    int index = actorIndex(id);
    return (Look){actorHeight(id), residents[index].breadth, residents[index].hair,
                  residents[index].skin, residents[index].scarf};
}
enum { AT_WORK, VISITING, SEATED_GUEST };
static void neighborly(const Game *g, int id, V feet, float angle, float distance, int visit, const Manners *m, bool draw) {
    if (distance > 33)
        return;
    int index = actorIndex(id);
    const Look look = residentLook(id);
    const Look *a = &look;
    Rig r;
    float t = renderPose(g) * DT + id * 3.75f;
    Pose p = {.role = id,
              .elapsed = t,
              .breath = sinf(t * 2.1f),
              .look = .112f * sinf(t),
              .turn = .055f * sinf(t * .43f)};
    p.roll = .032f * cosf(t * .79f);
    bool table = g->page == TALK && g->stories.mode == AT_TABLE;
    if (!table && !visit)
        occupation(g, &p); // Nobody brings their work
    if (g->page == TALK && g->dialog == id)
        storytelling(g, &p);
    if (g->page == TALK && g->stories.mode == SALT_TEA && (id == KIT || id == BESS)) {
        p.activity = SERVE_TEA;
        p.hand = 0;
        if (p.talking)
            p.work = 0;
        if (!p.talking) {
            p.look = id == BESS ? .25f : -.25f;
            p.nod += .062f * sinf(g->speaking * .064f);
        }
    }
    if (m->talking && visit)
        storytelling(g, &p);
    if (visit == SEATED_GUEST) {
        p.atTable = p.seated = true;
        p.lift = .713f / a->height - .806f;
        p.look = .3f * sinf(t * .4f);
    }
    if (table) {
        p.atTable = p.seated = true;
        p.lift = .713f / a->height - .806f;
        p.lean += .075f;
        // Turn across the table, then glance down at the new handle.
        bool careful = id == PIP && !g->p.breakfast && g->stories.course < 2;
        float side = id == PIP ? -1 : 1;
        float focus = id == SMITH ? (g->dialog == PIP ? .55f : g->dialog == INNKEEPER ? -.55f : 0)
                      : side * (g->dialog == SMITH ? .782f : .285f);
        float turn = clamp(g->speaking * .047f, 0, 1);
        p.look = .05f * p.breath + focus * (.48f + .52f * turn);
        p.turn += focus * .22f;
        p.nod += careful ? .32f - .17f * turn : .03f + .025f * p.breath;
    }
    // Settle into the character's habitual posture between jobs.
    // Fade it on the walk and while reaching for a tool.
    float rest = clamp(1 - p.work - p.stride - p.welcome, 0, 1);
    if (p.talking)
        rest = .62f;
    if (id == KEEPER || id == JORY || id == JOSS || id == BROCK || id == POLLARD) {
        p.lean += .135f * rest;
        p.nod -= .047f * rest;
        p.roll += .038f * rest;
    } else if (id == SMITH || id == GUARD || id == BESS) {
        p.lean -= .055f * rest;
        p.nod += .03f * rest;
        p.turn -= .09f * rest;
    } else if (id == SHEPHERD || id == EDA || id == TRADER || id == TANSY || id == SEDGE) {
        p.tilt -= .089f * rest;
        p.roll += .073f * rest;
        p.turn += .083f * rest;
    } else if (id == PIP || id == KIT || id == DOT) {
        p.lean += rest * (.064f + .041f * p.breath);
        p.nod -= .086f * rest;
    }
    if (!table) {
        Manners own = *m;
        own.sway *= rest;
        withManners(&p, &own);
    }
    if (g->page == ESCORT_PAGE && g->escort.relief.time && id == reliefWarden(&g->p)) {
        // Watch the approaching handles. Boots stay planted during the lift.
        const CartRelief *r = &g->escort.relief;
        float bend = sinf(PI * r->reach / (float)RELIEF_TICKS);
        p.nod += .18f + .142f * bend;
        p.lean += .11f + .21f * bend;
        p.lift -= .12f * bend;
        p.guard = true;
        p.ready = 1;
        p.arms.left = (V){-.234f, .995f - .13f * bend, .264f + .295f * bend};
        p.arms.right = (V){.23f, 1.07f - .14f * bend, .36f + .267f * bend};
    }
    bool partner = id == DOT && g->page == YARD_PAGE && g->p.area == DRILL_YARD;
    if (partner)
        drillPose(g, &p, 3);
    guestTalking = visit && m->talking;
    skeleton(&r, a, feet, angle, p);
    // Keep pose and hand history advancing at the edge of the frame.
    if (!draw) {
        guestTalking = false;
        return;
    }
    dyes(&r, a, sites[id].color, NULL);
    static const int eyeStyle[RESIDENTS] = {3, 1, 5, 4, 3, 2, 3, 1, 5, 4, 0,
                                            2, 3, 1, 5, 3, 2, 5, 0, 4, 1, 3, 5, 2, 3, 0};
    if (distance <= 10.f)
        expression(g, r.pose + NECK, a->skin, id, eyeStyle[index]);
    guestTalking = false;
#if defined(__APPLE__)
    dfFigureBegin(&r,feet,DFPerson);
#endif
    body(&r, &residentsNear, distance > 10.f,
         id != STRANGER && id != GUARD && id != INNKEEPER && id != TRADER, p.talking,
         id == KEEPER ? FEATURES
         : id == SAGE ? FEATURES + 1
                      : eyeStyle[index],
         &p);
    drawModel(&r, costumes[index]);
    if (partner)
        drillKit(&r, &p, 3, &g->yard);
    if (distance < 7.7f)
        drawModel(&r, details[index]);
#if defined(__APPLE__)
    dfFigureEnd();
#endif
    if (!table && !visit && distance < 15.5f && (!p.talking || p.activity == SERVE_TEA))
        toolsInHand(&r, &p, distance < 9.3f);
}

// Only for ordinary FIELD residents. Include the full reach of a hammer
// or a kite at tool distance. Contact, markers and umbrellas draw separately.
Bounds workingBounds(int id, V feet, float distance) {
    float w = distance < 15.5f && (id == SMITH || id == KIT || id == BESS) ? 2.5f : 1.36f;
    return (Bounds){{feet.x - w, feet.y - .48f, feet.z - w},
                    {feet.x + w, feet.y + 3.60f, feet.z + w}};
}
void passingVillager(const Game *g, int id, V feet, float angle, float distance, bool draw) {
    Manners m = mannersOf(g, id, feet, angle, false, false);
    m.habit = AT_EASE; // They've plenty to do
    m.talking = false;
    neighborly(g, id, feet, angle, distance, AT_WORK, &m, draw);
}
void villager(const Game *g, int id, V feet, float angle, float distance) {
    passingVillager(g, id, feet, angle, distance, true);
}
// Somebody from home, a long way from it. Still themselves, hat and all.
void visitor(const Game *g, int id, V feet, float home, float reach, bool seated) {
    if (!inView(feet.x, feet.z, 1.6f))
        return;
    float d = dist(g->p.x - feet.x, g->p.z - feet.z);
    float face = d < reach ? atan2f(g->p.x - feet.x, g->p.z - feet.z) : home + .18f * sinf(renderPose(g) * DT * .31f + id);
    contact(g->p.area, feet.x, feet.z, .5f, .42f, 150);
    Manners m = mannersOf(g, VISITOR_POSE + id, feet, face, reach > 0, d < reach);
    if (seated && g->page == TALK && g->dialog == SNUG_GUEST) {
        m.face = home;
        m.talking = true;
    }
    neighborly(g, id, feet, m.face, d, seated ? SEATED_GUEST : VISITING, &m, true);
    stats.actors++;
}

// Rest coordinates follow the same top fold as livery.cloak. Attach both
// halves to CAPE so the central seam stays closed during jumps and turns.
#if defined(__APPLE__)
static void patchwork(const Save *p, const DFDrape *cloth) {
#else
static V patchPoint(const Joint *cape, float x, float y, float seam) {
    return transform(cape, (V){x, y, -.317f + (y - 1.014f) * .2395f - seam});
}
static void patchwork(const Joint *cape, const Save *p) {
#endif
    int i = 0;
    for (int r = 0; r < 4; r++) {
        int width = r == 1 || r == 2 ? 5 : 4;
        for (int c = 0; c < width; c++, i++) {
            float gap = (r == 0 || r == 3 ? .119f : .113f);
            float y = 1.078f - .106f * r, x = gap * (c - (width - 1) * .5f);
            float half = .46f * gap;
            bool known = heard(p) & memories[i].bit;
            bool dawn = patchSide(p, i);
            Color high = !known ? 0x689999 : dawn ? 0xffed87 : 0x83fbe5;
            Color low = !known ? 0x364466 : dawn ? 0xf76b35 : 0x3878e9;
#if defined(__APPLE__)
            dfSewDiamond(cloth,x,y,half,high,low);
#else
            V a = patchPoint(cape, x - half, y, .01f), b = patchPoint(cape, x, y + .05f, .01f),
              d = patchPoint(cape, x + half, y, .01f), e = patchPoint(cape, x, y - .05f, .01f);
            tri(a, b, d, high);
            tri(a, d, e, low);
#endif
        }
    }
}

static void inHandBook(const Rig *r, const Pose *p, const Game *g) {
    // Both halves meet at the binding. Hinge them about the long edge.
    // Use the actual solved hand as the register, even during an inhale.
    const Joint *k = r->pose + RIBS;
    V middle = addV(grip(r, 0), scaleV(k->x, .217f));
    V head = addV(scaleV(k->y, .978f), scaleV(k->z, .603f));
    V down = scaleV(head, -.133f);
    V bottom = addV(middle, addV(down, scaleV(k->z, .029f)));
    V top = addV(bottom, scaleV(head, .298f));
    V lift = addV(scaleV(k->z, -.941f), scaleV(k->y, .367f));
    Color cover = orrinEnding(&g->p) ? 0xa2323e : 0x1e626e;
    for (int j = -1; j <= 1; j += 2) {
        V delta = addV(scaleV(k->x, j * .21f), scaleV(lift, .039f));
        V edge = addV(bottom, delta);
        V outer = addV(top, delta);
        quad(bottom, edge, outer, top, cover);
        V rim = scaleV(lift, .018f);
        quad(edge, outer, addV(outer, rim), addV(edge, rim), 0xffca67);
        quad(addV(bottom, rim), addV(edge, rim), addV(outer, rim), addV(top, rim), 0xffefc5);
        for (int l = 0; l < 3; l++) {
            V rule = addV(addV(bottom, scaleV(head, .021f + .123f * l)), scaleV(lift, -.004f));
            limb(rule, addV(rule, scaleV(delta, .924f)), .009f, .007f, 4, 0xffda71);
        }
    }
    limb(bottom, top, .024f, .028f, 6, 0xbd673c);
    if (p->gesture > 0) {
        float a = g->reader.turn * PI / 24.f;
        V v = addV(scaleV(k->x, -.187f * cosf(a)), scaleV(lift, .223f * sinf(a) + .045f));
        quad(bottom, top, addV(top, v), addV(bottom, v), 0xffe0a8);
    }
    if (orrinEnding(&g->p)) {
        V tassel = addV(bottom, scaleV(k->y, -.142f));
        limb(bottom, tassel, .011f, .009f, 5, 0xffb740);
        taper(tassel.x, tassel.y, tassel.z, .032f, .009f, .047f, 5, 0xffbe53);
    }
}

bool guestOilskin;
bool guestTalking;
const struct Manners *guestManners;

static float betweenBells(float age, int start, int duration) {
    float v = clamp((age - start) / duration, 0, 1);
    return v * v * (3 - 2 * v);
}

// A net mender hears the call before her table companion. Her eyes
// lead the turn, then her weight comes forward. At the reply she
// looks along the table and lets her shoulders drop.
static void firstSupper(Pose *p, int age) {
    float hear = betweenBells(age, 28, 11) - betweenBells(age, 68, 26);
    float turn = betweenBells(age, 32, 18) - betweenBells(age, 74, 36);
    float rise = betweenBells(age, 39, 17) - betweenBells(age, 80, 33);
    float back = betweenBells(age, 84, 23) - betweenBells(age, 118, 25);
    p->look += -.85f * hear + .49f * back;
    p->turn -= .44f * turn;
    p->nod += .118f - .32f * hear - .24f * back;
    p->lean += .327f * turn - .176f * rise;
    p->tilt -= .096f * back;
    p->lift += .052f * rise;
}
V handsNow[2]; // The same, for something to hold
V shoulderNow; // Of whoever was drawn last, for somebody to sit on
float guestHeight = 1; // For somebody who hasn't finished growing
int guestFar; // One, plainer hands and face. Two, right across the square: same colors, simpler hair and coat.
static const float SEAT_LIFT = .15f; // On a post dragon
// The map maker keeps both hands free. Anchor the pencil above
// each ear to the neck, and the spare to the outside of her boot.
static void pencils(const Rig *r) {
    for (int i = -1; i <= 1; i += 2) {
        const Joint *head = r->pose + NECK;
        V a = transform(head, (V){i * .252f, 1.602f, .156f});
        V b = transform(head, (V){i * .314f, 1.946f, -.076f});
        V c = transform(head, (V){i * .323f, 1.992f, -.108f});
        limb(a, b, .02f, .02f, 5, i > 0 ? 0xff7327 : 0xf9cd44);
        limb(b, c, .021f, .008f, 5, 0xffefbc);
        limb(c, transform(head, (V){i * .326f, 2.009f, -.119f}), .009f, 0, 4, 0x312236);
    }
    const Joint *leg = r->pose + BOOT_R;
    V a = transform(leg, (V){.195f, .175f, .017f});
    V b = transform(leg, (V){.233f, .437f, -.019f});
    limb(a, b, .021f, .021f, 5, 0xffc634);
    limb(b, transform(leg, (V){.237f, .47f, -.023f}), .021f, .022f, 5, 0xe75a3d);
}
// The two reed pipes sit side by side on a cord. The short
// whistle is a different shape as well as a different color.
static void reedPipes(const Rig *r) {
    const Joint *p = r->pose + RIBS;
    for (int i = -1; i <= 1; i += 2) {
        V a = transform(p, (V){.16f * i, 1.32f, .119f});
        V b = transform(p, (V){.053f * i, 1.148f, .243f});
        V c = transform(p, (V){.084f * i, i < 0 ? .855f : .951f, .265f});
        limb(a, b, .014f, .015f, 4, 0x681833);
        limb(b, c, .033f, i < 0 ? .061f : .039f, 7, i < 0 ? 0xffb71d : 0x6ceafa);
        limb(transform(p, (V){.073f * i, i < 0 ? .963f : 1.024f, .257f}), transform(p, (V){.077f * i, i < 0 ? .926f : .996f, .26f}), .057f, .059f, 6, 0xa51e2f);
        limb(transform(p, (V){.082f * i, i < 0 ? .879f : .967f, .263f}), c, .064f, .068f, 7, 0xfff3b4);
    }
}
// Netty crosses the channel with a little satchel. The brass clasp
// catches the light as she walks.
static void letterbag(const Rig *r) {
    const Joint *p = r->pose + RIBS;
    V a = transform(p, (V){-.185f, 1.32f, .09f});
    V b = transform(p, (V){.128f, .953f, .207f});
    V c = transform(p, (V){.154f, .792f, .223f});
    limb(a, transform(p, (V){-.029f, 1.158f, .235f}), .026f, .024f, 4, 0x842d26);
    limb(transform(p, (V){-.029f, 1.158f, .235f}), b, .024f, .026f, 4, 0x842d26);
    limb(c, b, .147f, .139f, 6, 0xbe1625);
    limb(transform(p, (V){.14f, .888f, .232f}), b, .155f, .151f, 6, 0xfd4735);
    limb(transform(p, (V){.14f, .85f, .369f}), transform(p, (V){.135f, .911f, .363f}),
         .033f, .033f, 5, 0xffdf71);
}

// Both of the clock mender's oven gloves have a sun on the thumb.
// Sew the cuffs and the embroidery to the palm joints, even in a wave.
// A band of iron with three working keys. The larger center tooth has
// lost its tip. Fix it to the head joint, even during a turn or a nod.
static void fireKeeper(const Rig *r) {
    const Joint *neck = r->pose + NECK;
    for (int i = -4; i < 4; ++i) {
        float a = .327f * i, b = a + .327f;
        V at = transform(neck, (V){.218f * sinf(a), 1.671f, .242f * cosf(a)});
        V to = transform(neck, (V){.218f * sinf(b), 1.671f, .242f * cosf(b)});
        linkBeam(at, to, .018f, .018f, 5, 0xb37037);
        if (i == -2 || i == 0 || i == 2) {
            V tip = transform(neck, (V){.224f * sinf(a), i ? 1.756f : 1.802f, .243f * cosf(a)});
            limb(at, tip, .041f, .014f, 5, 0xfbc962);
            ball(at, .027f, i ? 0xffedaa : 0xe15036);
        }
    }
    const Joint *hand = r->pose + PALM_L;
    V cuff = transform(hand, (V){-.285f, .857f, .073f}), b = grip(r, 0);
    limb(cuff, b, .108f, .096f, 7, 0x322139);
    limb(cuff, transform(hand, (V){-.285f, .819f, .081f}), .116f, .113f, 7, 0xc79048);
    limb(b, transform(hand, (V){-.285f, .601f, .107f}), .104f, .072f, 7, 0x39253d);
    limb(b, transform(hand, (V){-.25f, .722f, .259f}), .072f, .048f, 6, 0x3b263d);
}
static void mitts(const Rig *r) {
    for (int i = 0; i < 2; ++i) {
        const Joint *p = r->pose + PALM_L + i;
        float x = i ? .285f : -.285f;
        V a = transform(p, (V){x, .836f, .077f}), b = grip(r,i);
        V c = transform(p, (V){x, .602f, .107f});
        limb(a, b, .115f, .102f, 7, 0xd33424);
        limb(a, transform(p, (V){x,.799f,.081f}), .124f, .123f, 7, 0xffda68);
        limb(b, c, .104f, .075f, 7, 0xe64a27);
        V thumb = transform(p,(V){x*.88f,.724f,.238f});
        limb(b, thumb, .067f, .052f, 6, 0xc52b21);
        ball(thumb,.056f,0xffd22a);
        ball(transform(p,(V){x*.88f,.729f,.278f}),.026f,0xffffb9);
    }
}
// Even off duty the lamp keeper lights his lamp. The narrow hood
// shades his eyes and the light follows his head as he turns.
static void lampCap(const Joint *head) {
    V a = transform(head,(V){0,1.775f,0});
    V b = transform(head,(V){0,1.837f,0});
    V c = transform(head,(V){0,1.974f,-.019f});
    V d = transform(head,(V){0,2.058f,-.037f});
    limb(a,b,.329f,.323f,12,0x314362);
    limb(b,c,.294f,.261f,12,0x127c89);
    limb(c,d,.259f,.131f,12,0x339aa1);
    V front = transform(head,(V){0,1.885f,.347f});
    limb(transform(head,(V){0,1.893f,.248f}),front,.114f,.104f,10,0xc38121);
    ball(front,.086f,0xffe581);
    ball(transform(head,(V){-.018f,1.903f,.411f}),.039f,0xfffddc);
}
static void modelTraveler(const Game *g, V feet, float angle, const Joint *saddle, bool draw,
                          const HartSpring *mount, V *line) {
    Rig r;
    Tailoring t = g->p.stitching;
    const Look playerLook = {g->page == SKATING ? 1.46f : 1, 1, hairDyes[g->p.hair],
                             complexions[g->p.skin], threads[t.trim]};
    bool keeper = g->p.area == HIGH_WALK && guestManners && guestManners->who == VESKA;
    bool engineer = g->p.area == FIRST_FURNACE && guestManners && guestManners->who == MALKA;
    Pose p = {.role = -1,
              .stride = g->stride,
              .speed = g->gait.speed,
              .drape = g->gait.swish,
              .steps = g->gait.steps ? g->gait.shoe : NULL,
              .direction = g->gait.heading - angle,
              .elapsed = renderPose(g) * DT,
              .turnSpeed = g->gait.turn,
              .push = g->gait.push,
              .land = sinf(PI * g->gait.landing / 12),
              .look = clamp(remainderf(g->p.yaw - angle, 2 * PI), -.69f, .69f) * .381f,
              .phase = g->walk,
              .breath = sinf(renderPose(g) * .039f),
              .lean = .212f * g->stride};
#if defined(__APPLE__)
    if (g->page == PLAY) {
        // A quick compression into the ground, then a slower recovery.
        // Both feet still use the terrain solver's planted positions.
        float remaining = (g->gait.landing + appleDisplay.landBack) / 12.f;
        p.land = sinf(PI * remaining * (.42f + .58f * remaining));
        float t = p.elapsed;
        p.breath = .87f*sinf(t*2.34f) + .13f*sinf(t*4.68f-.7f);
        if (!g->attack && !g->shield && !g->dodge && !g->fight.hurtTime && !g->y) {
            float walk = clamp(g->stride,0,1);
            // A shoulder leads the next planted foot. The neck stabilizes
            // the gaze so the head does not swing with the chest.
            float shoulder = .058f*walk*sinf(p.phase+.36f);
            p.turn += shoulder;
            p.look -= shoulder*.37f;
            p.tilt -= .016f*walk*sinf(p.phase-.38f);
            p.nod += .037f*p.land + .017f*walk*sinf(2*p.phase-.48f);
            if (!g->opt.steady) p.roll += .012f*(1-walk)*sinf(t*1.14f+.3f);
        }
    }
#endif
    carryWeapon(&p, g);
#ifdef DF_IOS_PORT
    DFWalkPose gait;
    bool walking=!guestManners && !saddle && dfStrideSample(g,angle,&gait);
#endif
    if (g->page == READING) {
        float turn = sinf(PI * g->reader.turn / 24.f);
        p = (Pose){.role = -1,
                   .seated = true,
                   .atTable = true,
                   .reading = true,
                   .display = true,
                   .lift = .103f,
                   .gesture = turn,
                   .breath = p.breath,
                   .elapsed = p.elapsed,
                   .lean = .16f,
                   .nod = .224f - .108f * turn,
                   .look = .106f * sinf(p.elapsed * 3.13f),
                   .tilt = .044f * cosf(p.elapsed * 1.96f)};
    } else if (g->cart.active && saddle) {
        const HillCart *l = &g->cart;
        float pull = l->lever[0] + l->lever[1];
        p = (Pose){.role = -1,
                   .brakes = l,
                   .atTable = true,
                   .seated = true,
                   .saddle = saddle,
                   .lift = .197f + .008f * sinf(l->distance * 3.41f),
                   .lean = .184f - .134f * pull,
                   .turn = (l->lever[0] - l->lever[1]) * .21f,
                   .roll = l->roll * 1.25f,
                   .nod = -.42f * l->slope,
                   .breath = p.breath,
                   .look = l->look * .54f,
                   .elapsed = p.elapsed,
                   .speed = l->speed / 18};
    } else if (g->line.active && g->page != TITLE) {
        p = (Pose){.role = -1,
                   .handrail = true,
                   .breath = p.breath,
                   .look = p.look,
                   .lean = g->line.braking ? .183f : .072f,
                   .nod = .085f + .043f * p.breath,
                   .roll = .027f * sinf(p.elapsed * 2.65f)};
    } else if (saddle && g->page == SKY_LIFT) {
        SkyPose bird = wingPath(g->wind.voyage, renderTravel(g->wind.tick));
        float beat = 1 - bird.fold;
        p = (Pose){.role = -1,
                   .saddle = saddle,
                   .seated = true,
                   .speed = .76f * beat,
                   .lift = .775f,
                   .elapsed = p.elapsed,
                   .breath = p.breath,
                   .lean = .182f + beat * (.26f + .049f * sinf(bird.beat)) - .25f * bird.pitch,
#if defined(DF_IOS_PORT)
                   .sailback = true,
                   .phase = bird.beat,
                   .crosswind = -.86f*bird.roll+.16f*sinf(1.93f*p.elapsed),
                   .drape = {-.73f*bird.roll,beat},
                   // Look toward the horizon before a drag crosses behind the head.
                   .look = .64f * sinf(g->wind.glance),
#else
                   .look = clamp(.44f * g->wind.glance, -.64f, .64f),
#endif
                   .turn = -.19f * bird.roll,
                   .roll = -.316f * bird.roll,
                   .tilt = -.29f * bird.roll};
    } else if (saddle && (g->page == ROUND_PAGE)) { // Holding on, and leaning in
        const WindTrip *w = &g->winds;
        const float rush = clamp((w->speed - 6) / 12, 0, 1);
        p = (Pose){.role = -1,
                   .saddle = saddle,
                   .seated = true,
                   .speed = rush,
                   .lift = SEAT_LIFT,
                   .breath = p.breath,
                   .elapsed = p.elapsed,
                   .lean = .12f + .28f * rush + .2f * w->dive,
                   .look = clamp(-9 * w->turn, -.5f, .5f),
                   .turn = -.17f * w->bank,
                   .roll = -.3f * w->bank,
                   .turnSpeed = -.26f * w->bank,
                   .tilt = -.29f * w->bank};
    } else if (saddle && g->p.area == KITE_SEA) {
        const Flight *f = &g->flight;
        float rush = clamp(f->speed / 20, 0, 1);
        p = (Pose){.role = -1,
                   .saddle = saddle,
                   .seated = true,
                   .speed = rush,
                   .lift = 1.235f,
                   .breath = p.breath,
                   .elapsed = p.elapsed,
                   .lean = .16f + .32f * rush - .31f * f->angle,
#ifdef DF_IOS_PORT
                   .rime = true,
                   .phase = f->beat,
                   .look = .553f*sinf(f->orbit),
                   .crosswind = -.97f*f->bank+.098f*sinf(1.78f*p.elapsed),
                   .drape = {-.78f*f->bank,.53f+.46f*rush},
#else
                   .look = clamp(f->orbit * .33f, -.59f, .59f),
#endif
                   .turn = -.169f * f->bank,
                   .roll = -.327f * f->bank,
                   .turnSpeed = -.26f * f->bank,
                   .tilt = -.29f * f->bank};
#ifdef DF_IOS_PORT
        float pulse=1-.697f*rush;
        p.lift+=.021f*pulse*sinf(f->beat-.84f);
        p.lean+=.081f*pulse*sinf(f->beat-.45f);
        p.roll+=.027f*pulse*sinf(f->beat-.621f);
#endif
    } else if (g->p.riding && g->page != TITLE && g->page != CREATE && g->page != DRESSING) {
        float speed = fminf(1, g->stride);
        HartSpring s = mount ? *mount : hartSpring(g);
        p = (Pose){.role = -1,
                   .seated = true,
                   .saddle = saddle,
                   .riding = true,
                   .elapsed = p.elapsed,
                   .speed = speed,
                   .breath = p.breath,
                   .lean = .085f + .241f * speed + .21f * s.tuck - .16f * s.arc + .24f * s.land,
                   .look = p.look,
                   .turnSpeed = p.turnSpeed * .5f,
                   .lift = .874f + .056f * s.tuck + .028f * speed * (1 - cosf(2 * g->walk))};
#ifdef DF_IOS_PORT
        dfSeatPose(&p,g,s);
#endif
    } else if (g->page == ROOT_RUN) {
        const LeafRun *r = &g->leaf;
        float age = renderTravel(r->tick);
        float t = age * DT, k = r->lean, hop = r->lift;
        float slope = branchAt(r->door, age / rideLength(g->opt.mode)).slope;
        float settle = sinf(PI * renderRecovery(r->landing) / 14);
        p = (Pose){.role = -1,
                   .surfing = true,
                   .elapsed = t,
                   .turn = -.317f + k * .294f,
                   .tilt = .12f * k,
                   .look = .206f * k,
                   .lean = .29f + .083f * cosf(5 * t) + .177f * settle,
                   .roll = -.329f * k,
                   .turnSpeed = .194f * k,
                   .drape = {.663f * k, 1.78f + .31f * hop + .19f * cosf(13 * t)},
                   .lift = -.118f - .112f * hop - .1f * settle,
                   .soar = hop,
                   .breath = sinf(4 * t),
                   .grade = {-.168f * k, -slope * .873f + .116f * hop}};
    } else if (g->page == SKATING) {
        p.skating = true;
        p.weapon = 0;
        p.guard = false;
        p.lean = .38f * p.stride;
        p.roll = .13f * sinf(p.phase) * p.stride;
#if defined(__APPLE__)
    } else if (g->dodge || appleDisplay.dodgeBack>0) {
#else
    } else if (g->dodge) {
#endif
        float direction = atan2f(g->dashX, g->dashZ) - angle;
        float age = EVADE_TICKS - g->dodge;
#if defined(__APPLE__)
        age -= appleDisplay.dodgeBack;
#endif
        evadePose(&p, age, direction);
    } else if (g->y > 0) {
        p.airborne = true;
        p.stride = 0;
        p.vertical = clamp(g->vy, -8, 10.3f);
        p.lean = .079f - .039f * p.vertical;
#ifdef DF_IOS_PORT
        if (walking && !g->attack && !g->gait.updraft) {
            p.stride=g->stride*(1-gait.flight);
            p.lean=p.lean*gait.flight+.212f*p.stride;
        }
#endif
        p.soar = sinf(PI * g->gait.updraft / 27.f);
        p.roll -= p.soar * .24f;
        p.turn += p.soar * .39f;
        p.nod -= p.soar * .16f;
        if (p.wing > 0) {
            p.roll -= g->gait.bank * .457f * p.wing;
            p.lean += p.wing * (.403f + .03f * sinf(4.65f * p.elapsed));
            p.nod -= p.wing * .151f;
            p.turnSpeed *= .33f;
            p.drape.z += p.wing * .92f;
            p.drape.x += g->gait.bank * .479f;
        }
    }
    if ((g->page == SHIP_PAGE && g->helm.mode == SEA_TABLE) ||
        (g->page == PALACE_PAGE && g->palace.site == BREAD_STOOL && !guestManners) ||
        (g->page == SUPPER_PAGE && g->meal.mode == AT_SUPPER) || sleeveSupper(g)) {
        // The book is by the bench. Keep the saved position and the
        // walking pose out of supper, including a last stride or a bow.
        p = (Pose){.role = -1, .seated = true, .atTable = true, .display = true,
                   .lift = .713f - .806f, .elapsed = p.elapsed, .breath = p.breath,
                   .lean = .063f, .nod = .114f + .046f * p.breath,
                   .look = .32f * sinf(p.elapsed * .71f)};
    } else if (g->sitting) {
        p.seated = p.atTable = true;
        p.lift = .713f - .806f;
        p.look = .3f * sinf(p.elapsed * .4f);
    }
    if (!p.seated && !p.skating && !p.airborne && !p.surfing && !fittingRoom(g) && g->page != MOVES)
        p.grade = footing(g->p.area, g->p.x, g->p.z, angle, .792f);
    if (fittingRoom(g)) {
        p = (Pose){.role = -1, .display = true, .elapsed = p.elapsed, .breath = p.breath};
        p.tilt = .034f * p.breath;
        p.look = .243f + .033f * p.breath;
        p.turn = -.1f;
        p.roll = -.035f;
        p.stride = p.lean = p.lift = 0;
        if (packView(g) || g->page == PORTRAIT_PAGE) {
            Save view;
            const Save *kit = portraitKit(g, &view);
            p.weapon = packView(g) ? gear[g->row].id : kit->weapon;
            p.other = holds(kit, p.weapon);
            p.longwatch = p.weapon == SWORD && longReady(kit);
            p.fisher = kit->signals == KINGFISHER;
            p.limb = bowLimb(kit);
            p.firefly = fireflyBow(kit);
            p.turn = 0;
            p.roll = -.014f;
        }
    }
    if (g->p.area == UNDERFAIR && (g->p.amber & (MET_IRIS | LED_ACROSS)) == MET_IRIS &&
        !p.display && !g->attack && !p.guard && !p.evading && !p.airborne) {
        p.weapon = 0;
        p.leading = true;
    }
#ifdef DF_IOS_PORT
    if (walking && !p.seated && !p.evading && !p.skating && !p.surfing &&
        !p.handrail && !p.saddle && !p.soar && !p.wing &&
        !(p.attacking && (p.form==KESTREL || p.form==SUNWHEEL)) &&
        (!p.attacking || fabsf(remainderf(g->face-angle,2*PI))<.38f)) {
        p.walk=&gait;
        p.steps=gait.shoe;
    }
#endif
    int tray = g->p.area == DRAGON_HOUSE && !guestManners && !p.display ? roostTray(&g->p) : 0;
    bool careful = !guestManners && !p.display && !p.seated && !p.airborne && (fullHands(g) || g->labor.hoist);
    if (tray || careful || (g->p.area == UNDERFAIR && g->caravan.carrying && !p.display)) {
        p.weapon = p.guard = 0;
        p.laden = true;
        p.lean = .052f - .084f * p.stride;
        p.nod += .101f;
    }
    if (g->page == GREEN_PAGE && g->green.mode == STAGE_BOW) {
        p = (Pose){.role = -1, .seated = true, .atTable = true, .display = true,
                   .lift = .704f - .806f, .breath = p.breath, .elapsed = p.elapsed,
                   .lean = .073f, .look = .317f * sinf(g->green.time * .036f)};
    } else if (g->page == FARSTEP_PAGE && (g->foot.mode == STEP_SONG || g->foot.mode == STEP_HELP)) {
        // Two steps across a gap. Follow the root sideways with the
        // weight on both feet, rather than walking in place.
        const Footpath *f = &g->foot;
        bool crossing = f->move && f->tip == NEW_ROOT;
        float turn = crossing ? (24 - f->move) * (2 * PI / 24) : 0;
        p.phase = turn;
        p.grade = (Point){0};
        p.stride = crossing ? .86f : 0;
        p.lean = crossing ? .079f : -.02f;
        p.look = .146f * sinf(p.elapsed * 2);
        p.speed = crossing ? 5.44f : 0;
        p.direction = p.turn = p.turnSpeed = 0;
        p.weapon = p.guard = 0;
        p.laden = true;
    } else if ((g->page == PALACE_PAGE && !guestManners &&
                (g->palace.mode == GLOVE_FIGHT || g->palace.mode == GLOVE_BREAK || g->palace.mode == GLOVE_LOST)) ||
               (g->page == FURNACE_PAGE && !guestManners &&
                (g->furnace.mode == RAM_RUN || g->furnace.mode == RAM_PAUSE || g->furnace.mode == RAM_LOST)) ||
               (g->page == GREY_PAGE && !guestManners &&
                (g->grey.mode == GREY_RUN || g->grey.mode == GREY_PAUSE || g->grey.mode == GREY_LOST)) ||
               (g->page == ASH_PAGE && !guestManners &&
                (g->bake.mode == ASH_RUN || g->bake.mode == ASH_HOLD || g->bake.mode == ASH_LOST)) ||
               amongBells(g) || (g->page == FARSTEP_PAGE &&
               (g->foot.mode == STEP_BOUT || g->foot.mode == STEP_PAUSE || g->foot.mode == STEP_LOST))) {
        // Both moving floors carry the traveler. Only self-propelled
        // steps drive the legs. Stay facing the opening while backing up.
        bool wood = g->page == FARSTEP_PAGE;
        const HedgeFight *w = &g->hedge;
        bool pack = g->page == GREY_PAGE;
        const GreyHold *h = &g->grey.hold;
        bool hammer = g->page == FURNACE_PAGE || g->page == PALACE_PAGE;
        const RailFight *r = g->page == PALACE_PAGE ? &g->palace.rail : &g->furnace.ram;
        bool ridge = g->page == ASH_PAGE || pack || hammer;
        const Turnspit *u = &g->bake.dog;
        const Tambour *d = hammer ? &(Tambour){.pace=r->pace, .stride=r->stride, .heading=r->heading,
              .stun=r->stun, .guard=r->guard, .parry=r->spark && r->parried, .swung=r->lash,
              .draw=r->draw, .bolt=r->bow, .cast=r->cast, .dodge=r->evade, .dx=r->dx, .dz=r->dz}
              : pack ? &(Tambour){.pace=h->pace, .stride=h->stride, .heading=h->heading,
              .stun=h->stun, .guard=h->guard, .parry=h->spark, .swung=h->lash, .draw=h->draw,
              .bolt=h->bow, .cast=h->cast, .dodge=h->dodge, .dx=h->dx, .dz=h->dz}
              : ridge ? &(Tambour){.pace=u->pace, .stride=u->stride, .heading=u->heading,
              .stun=u->stun, .guard=u->guard, .parry=u->intercepted && u->spark, .swung=u->swung,
              .draw=u->draw, .bolt=u->bolt, .cast=u->cast, .dodge=u->dodge, .dx=u->dx, .dz=u->dz}
              : wood ? &(Tambour){.pace=w->pace, .stride=w->stride, .heading=w->heading,
              .stun=w->stun, .guard=w->guard, .parry=w->parry, .swung=w->swung,
              .draw=w->draw, .bolt=w->bolt, .cast=w->cast, .dodge=w->dodge, .dx=w->dx, .dz=w->dz}
              : &g->drum;
        p.stride = clamp(d->pace * 10, 0, 1);
        p.speed = 60 * d->pace;
        p.phase = d->stride;
        p.grade = (Point){0};
        p.direction = d->heading - angle;
        p.look = p.turn = p.turnSpeed = 0;
        p.lean = .168f * p.stride - .29f * clamp(d->stun * .085f, 0, 1);
        p.guard = d->guard > 0;
        p.brace = p.guard;
        p.parrying = d->parry > 0;
        p.weapon = g->p.weapon;
        p.other = holds(&g->p, p.weapon);
        p.longwatch = p.weapon == SWORD && longReady(&g->p);
        p.kept = g->fight.kept;
        p.attacking = d->swung || d->draw || d->cast;
        if (d->cast) {
            p.form = KINDLE;
            int ticks = pack ? 14 : ridge ? 16 : wood ? 17 : 15;
            p.age = (ticks - d->cast) * forms[KINDLE].duration / ticks;
        } else if (d->draw || d->bolt) {
            p.form = SUNSTRING;
            p.limb = bowLimb(&g->p);
            p.tension = clamp(d->draw / (float)pullTime(p.limb), 0, 1);
            p.age = d->bolt ? TAUT + (ridge ? 12 : wood ? 14 : 13) - d->bolt : NOCKED + (int)((float)STRING_POWER * p.tension);
        } else if (d->swung) {
            p.form = p.weapon == MAUL ? SWING_BELL : p.weapon == STAFF ? KINDLE : SWEEP_OUT;
            int length = p.weapon == MAUL ? (ridge ? 24 : 26) : 16;
            const Technique *f = forms + p.form;
            int touch = length / 3;
            int age = length - d->swung;
            p.age = age < touch ? age * f->contact / touch :
                f->contact + (age - touch) * (f->duration - f->contact) / (length - touch);
        }
        wield(&p);
        if (d->dodge) {
            float ticks = ridge ? 14 : wood ? 16 : 17;
            evadePose(&p, (ticks - d->dodge) * ((float)EVADE_TICKS / ticks), atan2f(d->dx, d->dz) - angle);
        }
    } else if (g->page == WORKSHOP && g->p.area == DRILL_YARD && g->bench.mode >= FLOOR_FIGHT) {
        const Workshop *b = &g->bench;
#ifdef DF_IOS_PORT
        p.stride=dfYard.pace;
        p.speed=5.76f*p.stride;
        p.phase=dfYard.stride;
        p.direction=dfYard.direction;
        p.turnSpeed=dfYard.lean;
        p.turn=.24f*dfYard.lean;
        p.look=.32f*dfYard.lean;
        p.roll=-.10f*dfYard.lean;
        p.lean=.17f*p.stride-.32f*clamp(dfYard.recoil*.113f,0,1);
        p.guard=b->shield || (!b->draw && !b->arrow && !b->wheel && dfYard.guard>.02f);
        p.brace=dfYard.guard;
        p.parrying=b->guard>0;
        float pull=dfYard.draw,wheel=dfYard.wheel,dodge=dfYard.dodge;
#else
        p.stride = b->moved ? .81f : 0;
        p.speed = 5 * p.stride;
        p.phase = b->stride;
        p.look = p.direction = 0;
        p.lean = .19f * p.stride - .32f * clamp(b->recoil * .113f, 0, 1);
        p.guard = b->shield;
        p.brace = p.guard;
        p.parrying = b->guard > 0;
        int pull=b->draw,wheel=b->wheel,dodge=b->dodge;
#endif
        p.weapon = b->draw || b->arrow ? BOW : b->fighting ? g->p.weapon : 0;
        p.other = holds(&g->p, p.weapon);
        p.longwatch = p.weapon == SWORD && longReady(&g->p);
        p.kept = g->fight.kept;
        p.attacking = b->wheel || b->draw || b->arrow;
        if (b->draw || b->arrow) {
            p.form = SUNSTRING;
            p.tension = clamp((pull - (RenderAge)NOCKED) / (float)pullTime(p.limb), 0, 1);
            p.age = b->arrow ? TAUT + 12 - b->arrow : pull < (RenderAge)NOCKED ? pull :
                    (RenderAge)NOCKED + (RenderAge)((float)STRING_POWER * p.tension);
        } else {
            p.form = p.weapon == MAUL ? SWING_BELL : p.weapon == STAFF ? KINDLE :
                     p.weapon == BOW ? DRAW_BOW : SWEEP_OUT;
            int start = p.weapon == MAUL ? 18 : p.weapon == SWORD && p.fitting == QUICK_GRIP ? 6 : 10;
            const Technique *f = forms + p.form;
            p.age = b->wheel > 8 ? (start+8-wheel)*f->contact/start :
                    f->contact + (8-wheel)*(f->duration-f->contact)/8;
        }
        if (p.weapon)
            wield(&p);
        if (b->dodge)
            evadePose(&p,(11-dodge)*((float)EVADE_TICKS/11.f),atan2f(b->dx,b->dz)-angle);
    } else if (g->page == MILL_PAGE && g->p.area == NURSERY) {
        const Whorl *w = &g->shell;
        p.stride = clamp(w->spin * .011f, 0, 1);
        p.speed = 4 * p.stride;
        p.phase = w->feet;
        p.look = p.direction = 0;
        p.lean = .196f * p.stride - .314f * clamp(w->recoil * .12f, 0, 1);
        p.guard = w->guard > 0;
        p.brace = p.guard;
        p.parrying = w->parried && w->age < 9;
        p.weapon = g->p.weapon;
        p.attacking = w->swing > 0;
        p.form = p.weapon == MAUL    ? SWING_BELL
                 : p.weapon == STAFF ? KINDLE
                 : p.weapon == BOW   ? DRAW_BOW
                                     : SWEEP_OUT;
        const Technique *f = forms + p.form;
        int contact = p.weapon == MAUL ? 10 : p.weapon == BOW ? 6 : 4;
        int elapsed = 17 - w->swing;
        p.age = elapsed < contact ? elapsed * f->contact / contact
                                  : f->contact + (elapsed - contact) * (f->duration - f->contact) /
                                                     (17 - contact);
        wield(&p);
        if (w->dodge)
            evadePose(&p, (16 - w->dodge) * (.0625f * (float)EVADE_TICKS), atan2f(w->dx, w->dz) - angle);
    } else if (g->page == GREEN_PAGE && g->p.area == DROWNED_STAGE) {
        // Use the equipped model. The first contact in each pose should
        // land as the reeds sound, including a slow blow with the maul.
        const Singer *s = &g->fin;
        p.stride = s->move * .01f;
        p.speed = 4 * p.stride;
        p.phase = s->step;
        p.look = 0;
        p.lean = .156f * p.stride - .287f * clamp((s->hurt - 29) * .05f, 0, 1);
        p.guard = s->shield > 0;
        p.brace = p.guard;
        p.parrying = s->braced && s->state == FIN_REST && s->age < 9;
        p.weapon = g->p.weapon;
        p.attacking = s->reel > 0;
        p.form = p.weapon == MAUL ? SWING_BELL : p.weapon == STAFF ? KINDLE :
                 p.weapon == BOW ? DRAW_BOW : SWEEP_OUT;
        int start = p.weapon == MAUL ? 10 : p.weapon == BOW ? 5 : 3;
        int elapsed = 15 - s->reel;
        const Technique *f = forms + p.form;
        p.age = elapsed < start ? elapsed * f->contact / start
                                : f->contact + (elapsed-start)*(f->duration-f->contact)/(15-start);
        wield(&p);
        if (s->dodge)
            evadePose(&p,(16-s->dodge)*(.0625f*(float)EVADE_TICKS),atan2f(s->dx,s->dz)-angle);
    } else if (g->page == YARD_PAGE)
        drillPose(g, &p, g->yard.actor);
    else if (onPlank(g))
        plankPose(g, &p);
    else if (p.weapon || p.guard)
        wield(&p);
    if (g->fight.hurtTime && g->page == PLAY && !p.evading && !p.seated) {
#if defined(__APPLE__)
        const Game *before=dfPriorPlay(g);
        float hit=g->fight.hurtTime;
        if (before && before->fight.hurtTime==g->fight.hurtTime+1)
            hit+=appleDisplay.poseBack;
        float recoil=sinf(PI*sqrtf(1-hit/18));
#else
        float recoil = sinf(PI * sqrtf(1 - g->fight.hurtTime / 18.f));
#endif
        p.lean -= .294f * recoil;
        p.roll += .134f * recoil;
        p.lift -= .074f * recoil;
        p.nod -= .217f * recoil;
    }
    if (guestManners) {
        if (guestManners->talking)
            guestTalk(g, &p, guestManners->who);
        if (!guestManners->asleep)
            withManners(&p, guestManners);
        if (keeper && g->audience.mode == VESKA_LIGHTS) {
            float t = g->audience.age;
            p.hand = 1;
            p.cue = FINGER_POINT;
            p.talking = true;
            p.gesture = clamp(t / 11.f, 0, 1) * clamp((62 - t) / 18.f, 0, 1);
            p.nod -= .15f * p.gesture;
        } else if (keeper && g->audience.mode == VESKA_GREETS) {
            float t = g->audience.age;
            p.nod += .115f * clamp(t / 16, 0, 1) * clamp((56 - t) / 29, 0, 1);
        } else if (engineer && g->audience.mode >= KEY_OFFER && g->audience.mode <= KEY_KEPT) {
            // An offer, then an empty hand to the chest. The key may have left her.
            float t = g->audience.age;
            p.hand = 0;
            p.cue = g->audience.mode == KEY_KEPT ? PROMISE : PALM_UP;
            p.talking = true;
            p.gesture = clamp(t / 18, 0, 1) * clamp((103 - t) / 32, 0, 1);
            p.nod += .102f * p.gesture;
        }
        if (p.atTable && guestManners->who == 91 && g->hem.age)
            firstSupper(&p, g->hem.age);
    } else if (g->page == PLAY && !saddle && !p.seated && !p.airborne && !p.skating && !p.evading && !p.surfing && !p.laden && !p.leading) {
        Manners idle = idleManners(g, feet, angle);
        withManners(&p, &idle);
    }
#if defined(__APPLE__)
    if (!guestManners && g->page==PLAY && g->attack && !p.seated) {
        // The eyes and chest lead an assisted pivot, while the waist is
        // still turning. This term reaches zero before weapon contact.
        float lead=clamp(remainderf(g->face-angle,2*PI),-.88f,.88f);
        p.look+=lead*.47f;
        p.turn+=lead*.18f;
        p.roll-=lead*.047f;
        p.lift-=.023f*fabsf(lead);
    }
    if (g->page == PLAY && !p.seated && !p.surfing && !p.laden &&
        (outside(g->p.area) || openAir(g->p.area))) {
        // Sample the same two travelling gusts as the field shader, then
        // project the breeze onto the traveler's lateral and forward axes.
        float wave = sinf(feet.x*.67f + feet.z*.41f - p.elapsed*1.97f);
        float flutter = sinf(feet.x*1.17f - feet.z*.53f - p.elapsed*3.31f);
        float gust = (.4f + weatherAt(&g->p).wind) * (.27f + wave + .33f*flutter);
        float ca = cosf(angle), sa = sinf(angle);
        p.crosswind = gust * (.93f*ca - .366f*sa);
        p.drape.x += .35f*p.crosswind;
        p.drape.z += .19f*fabsf(gust*(.93f*sa + .366f*ca));
    }
#endif
    if (!draw && !p.carry && !line)
        return;
    p.cut = t.cut;
    Look look = playerLook;
    look.height *= guestHeight;
    skeleton(&r, &look, feet, angle, p);
    if (line) {
        // The same shelf and finger joints as dressHands and bow.
        // A release between frames needs no mesh or material work.
        Joint shelf;
        rotateJoint(&shelf,r.pose+WAIST,(V){0},p.arms.bend,p.arms.yaw,p.arms.roll);
        shelf.pos=grip(&r,0);
        line[0]=grip(&r,1);
        line[1]=bowArrowTip(bowLine(&shelf,line[0]),line[0]);
    }
    if (!draw)
        return;
    const Pattern *outfit = design(outfitView(g) && g->row < noutfits ? outfits[g->row].id : g->p.outfit);
    if (g->trims && lookRow(g, g->row) == CLOAK_SIGN)
        outfit = NULL; // Embroidery belongs to the travel cloak.
    dyes(&r, &playerLook, coats[g->p.coat], outfit);
    if (keeper) {
        pigment(&r, FABRIC, 0x23233a);
        pigment(&r, WOOL, 0x362642);
        pigment(&r, METAL, 0x272239);
        pigment(&r, LINING, 0x781d32);
        pigment(&r, DEEP, 0x41162e);
        pigment(&r, TRIM, 0xc05732);
        pigment(&r, PIPING, 0xe8a54f);
        pigment(&r, POLISH, 0xffdc91);
        pigment(&r, GILT, 0xfcc86c);
    }
    if (guestOilskin && outfit && outfit->id == SMITH_APRON) {
        pigment(&r, LEATHER, 0xffcc40);
        pigment(&r, FABRIC, 0x2c7083);
        pigment(&r, GILT, 0xfff2ac);
        pigment(&r, LINING, 0x347578);
    }
    if (t.streak)
        pigment(&r, HAIRLIGHT, threads[t.streak]);
    if (t.trim)
        pigment(&r, TRIM, threads[t.trim]);
    pigment(&r, SUNSTONE, gemTint(g->p.sunMark));
    pigment(&r, MOONSTONE, gemTint(g->p.moonMark));
    shoulderNow = transform(r.pose + RIBS, (V){.27f, 1.36f, -.03f});
    for (int k = 0; k < 2; k++)
        handsNow[k] = grip(&r, k);
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    if (saddle && (g->page==ROUND_PAGE || g->page==SKY_LIFT || g->p.area==KITE_SEA))
        appleDisplay.flight.seat=r.pose[WAIST].pos;
    if (g==appleDisplay.actorOwner && !guestManners && g->page==PLAY) {
        appleDisplay.pose=(DFPoseTrace){handsNow[0],handsNow[1],transform(r.pose+NECK,(V){0,1.57f,0}),
            p.brace,p.fold,p.tension,p.recover,p.age,angle,1,p.weapon};
        DFWalkTrace *w=&appleDisplay.walk;
        *w=(DFWalkTrace){.waist=transform(r.pose+WAIST,(V){0,.806f,0}),
                         .height=look.height,.breadth=look.breadth,.speed=p.speed,
                         .phase=p.phase,.direction=p.direction,.gradeX=p.grade.x,.gradeZ=p.grade.z,
                         .pivot=p.pivot,.landing=p.land,.plant=p.plant,
                         .airborne=p.airborne,.seated=p.seated};
        for (int k=0;k<2;k++) {
            int s=k ? 1 : -1;
            float x=s*.12f, arm=s*.285f;
            GroundStep step=p.steps ? p.steps[k] :
                soleStep(p.phase,p.speed,p.stride,p.direction,s);
            const Joint *boot=r.pose+BOOT_L+k;
            V ankle={x,.111f,0};
            // Sample the bottom rim from wardrobe. Check the boot against
            // the actual end of the shin independently of the solver.
            w->leg[k]=(DFStepTrace){
                .hip=transform(r.pose+THIGH_L+k,(V){x,.806f,0}),
                .knee=transform(r.pose+SHIN_L+k,(V){x,.437f,0}),
                .shin=transform(r.pose+SHIN_L+k,ankle),
                .ankle=transform(boot,ankle),
                .heel=transform(boot,(V){x,.016f,-.096f}),
                .ball=transform(boot,(V){x,.02272f,.14388f}),
                .toe=transform(boot,(V){x,.028f,.231f}),
                .shoulder=transform(r.pose+ARM_L+k,(V){arm,1.216f,0}),
                .elbow=transform(r.pose+ELBOW_L+k,(V){arm,.963f,0}),
                .wrist=transform(r.pose+ELBOW_L+k,(V){arm,.742f,.066f}),
                .lift=step.lift,.pitch=step.heel,.turn=step.toe};
        }
    }
#endif
    if (channeling(&p)) {
        Joint *palm = r.pose + SIGNING;
        rotateJoint(palm, r.pose + WAIST, (V){0}, .311f + .67f * (1 - p.arms.charge), .639f,
                    .289f + .528f * p.arms.charge);
        palm->x = scaleV(palm->x, -1);
        palm->pos = addV(grip(&r, 0), scaleV(palm->y, -.046f));
    }
    if (g->page == PLAY && !p.seated && !p.airborne) {
        for (int k = 0; k < 2; k++) {
            V sole = transform(r.pose + BOOT_L + k, (V){k ? .12f : -.12f, .018f, .054f});
            float amount = clamp(1 - (sole.y - renderedFloor(g->p.area, sole.x, sole.z)) * 6.3f, 0, 1);
            if (amount > .08f)
                contact(g->p.area, sole.x, sole.z, .192f, .204f, amount * 164);
        }
    }
    // Switch meshes after posing so an active traveler always keeps the
    // correct stride, foot contacts, grip targets and combat timing.
    bool detailed = p.display;
#if defined(__APPLE__)
    detailed |= !guestFar && appleDisplay.quality >= 2 && applePortraitMesh(r.pose + NECK);
    p.fineKit = detailed;
#ifdef DF_REPLAY_AUDIT
    if (appleDisplay.guestView && guestManners && g->p.area==FIELD &&
        guestManners->who==NEWCOMER_POSE+(HOLLIS-JUNIPER) && !guestFar) {
        Joint *j=r.pose;
        bool open=helloHand(&p)==1;
        V wrist=transform(j+ELBOW_R,(V){.285f,.742f,.066f});
        appleDisplay.guest=(DFGuestTrace){
            .drawn=1,.habit=p.habit,.weight=p.habitWeight,.open=open,.detailed=detailed,
            .shoulder=transform(j+ARM_R,(V){.285f,1.216f,0}),
            .elbow=transform(j+ARM_R,(V){.285f,.963f,0}),
            .forearm=transform(j+ELBOW_R,(V){.285f,.963f,0}),.wrist=wrist,
            .knuckle=transform(j+ELBOW_R,(V){.285f,.677f,.094f}),
            .finger=open ? transform(j+SIGNING,(V){-.02f,.201f,.021f}) :
                transform(j+PALM_R,detailed ? (V){.262f,.559f,.115f} : (V){.247f,.656f,.156f}),
            .palm=open ? j[SIGNING].pos : transform(j+PALM_R,(V){.285f,.742f,.066f}),
            .sleeve=j[ARM_R].x,.cuff=j[ELBOW_R].x,
            .across=open ? j[SIGNING].x : scaleV(j[PALM_R].z,-1),
            .along=open ? j[SIGNING].y : scaleV(j[PALM_R].y,-1),
            .eye=transform(j+NECK,(V){.094f,1.586f,.186f}),.waist=j[WAIST].z
        };
        DFGuestTrace *trace=&appleDisplay.guest;
        for (int k=0;k<2;k++) {
            float x=k ? .12f : -.12f;
            V ankle={x,.111f,0};
            trace->hip[k]=transform(j+THIGH_L+k,(V){x,.806f,0});
            trace->knee[k]=transform(j+SHIN_L+k,(V){x,.437f,0});
            trace->shin[k]=transform(j+SHIN_L+k,ankle);
            trace->boot[k]=transform(j+BOOT_L+k,ankle);
            trace->lift[k]=p.turnSteps.lift[k];
            trace->heel[k]=transform(j+BOOT_L+k,(V){x,.016f,-.096f});
            trace->ball[k]=transform(j+BOOT_L+k,(V){x,.02272f,.14388f});
            trace->toe[k]=transform(j+BOOT_L+k,(V){x,.028f,.231f});
        }
    }
#endif
#endif
    const Model *base =
        outfit ? (detailed ? &liveryBase : &residentsNear) : (detailed ? &townNear : &townField);
#if defined(__APPLE__)
    // Mounted rigs use the seat transform. Their caller passes a zero
    // ground position, which would otherwise discard close-up rider detail.
    if (saddle) dfFigureBeginScaled(&r,r.pose[WAIST].pos,DFPerson,
        g->p.area==KITE_SEA ? 2.4f : g->page==ROUND_PAGE ? 1.74f : 1);
    else dfFigureBegin(&r,feet,DFPerson);
#endif
    body(&r, base, guestFar, g->p.style != 2 || guestFar > 1, p.display, g->p.features, &p);
    if (!guestFar)
        expression(g, r.pose + NECK, playerLook.skin, keeper ? VESKA : engineer ? MALKA : -1, g->p.features);
    if (g->p.weapon)
        drawModel(&r, detailed ? &wristFine : &wristField);
#if defined(__APPLE__)
    dfFigureShape(DFUnbatched);
    const Model *coatMesh = outfit ? (detailed ? outfit->detail : outfit->road) : &sunMantle;
#ifdef DF_IOS_PORT
    if (p.postBag && outfit && outfit->id==POST_RIDER) coatMesh=detailed ? &dfMailFine : &dfMailRoad;
#endif
    DFDrape cloth = dfDrape(&r,&p,guestFar ? 0 : appleDisplay.quality);
    if (outfit && outfit->id==PATCHWORK) {
        cloth.panel = coatMesh;
        cloth.rig = &r;
        cloth.fabric = FABRIC;
        cloth.piping = PIPING;
        cloth.stitch = IVORY;
    }
    if (guestFar<2) dfDrawCloth(&r,coatMesh,&cloth);
#ifdef DF_REPLAY_AUDIT
    if (!guestManners && (!outfit || p.postBag || p.rime) &&
        ((g==appleDisplay.actorOwner && g->page==PLAY) || (g->page==SKY_LIFT && saddle))) {
        // Follow the two lowest corners and the sewn ends of the
        // traveler's actual mantle through the same joint and bend.
        DFWalkTrace *w=&appleDisplay.walk;
        w->clothSplits=cloth.splits;
        int low[2]={INT16_MAX,INT16_MAX},top[2]={0},width[2]={0};
        for (int i=0;i<coatMesh->count;i++) {
            const JointPoint *u=coatMesh->points+i;
            bool tail=u->joint==HEM_L || u->joint==HEM_R;
            if (!tail && u->joint!=CAPE) continue;
            int k=u->x>0;
            int across=u->x>0 ? u->x : -u->x;
            if (tail ? u->y>=low[k] : (u->y<top[k] || (u->y==top[k] && across<=width[k]))) continue;
            V at={u->x/1024.f,u->y/1024.f,u->z/1024.f};
            V point=dfClothPoint(&cloth,transform(r.pose+u->joint,at),at.x,at.y);
            V local=localVector(r.pose+RIBS,addV(point,scaleV(r.pose[RIBS].pos,-1)));
            if (tail) {
                low[k]=u->y;
                w->hem[k]=point;
                w->localHem[k]=local;
            } else {
                top[k]=u->y;
                width[k]=across;
                w->clasp[k]=local;
            }
        }
    }
#endif
#else
    if (guestFar < 2)
        drawModel(&r, outfit ? (detailed ? outfit->detail : outfit->road) : &sunMantle);
#endif
    if (!outfit && !guestFar) {
        static const Model *const signs[] = {&dawnSign, &firSign,   &swiftSign,
                                             &reedSign, &hatchSign, &kettleSign};
        _Static_assert(COUNT(signs) == CLOAK_SIGNS, "cloak signs");
#if defined(__APPLE__)
        dfDrawCloth(&r,signs[t.sign],&cloth);
#else
        drawModel(&r, signs[t.sign]);
#endif
    }
    if (outfit && outfit->id == WARDEN_PLATE && guestFar < 2)
        wardenArmor(&r, p.elapsed);
    if (outfit && outfit->id == PATCHWORK && guestFar < 2) {
#if defined(__APPLE__)
        patchwork(&g->p,&cloth);
#else
        patchwork(r.pose + CAPE, &g->p);
#endif
    }
    static const Model *const cuts[] = {&ribbonKnot,  &windcut,    &hillHood,  &longWave,
                                        &doublePlait, &cloudCurls, &stormCrest};
    _Static_assert(COUNT(cuts) == HAIRCUTS, "traveler haircuts");
    static const Model *const fieldCuts[] = {&ribbonKnotField, &windcutField,     &hillHoodField,
                                             &longWaveField,   &doublePlaitField, &cloudCurlsField,
                                             &stormCrestField};
    _Static_assert(COUNT(fieldCuts) == HAIRCUTS, "road haircuts");
    if (guestFar < 2) {
        const Model *cut = detailed ? cuts[g->p.style] : fieldCuts[g->p.style];
#if defined(__APPLE__)
        dfFigureHair(&r,&p,g->p.style);
#endif
#ifdef DF_IOS_PORT
        if (!g->p.style) cut = detailed ? &dfKnot : &dfKnotField;
#endif
        drawModel(&r, cut);
    }
#if defined(__APPLE__)
    dfFigureEnd();
#endif
    if (!g->trims)
        drawHat(r.pose + NECK, showing(g, HAT_PLACE), g->p.style, p.elapsed);
    if ((g->p.sleeve & FOUR_LETTERS) && !guestFar && guestManners && guestManners->who == 91) {
        const Joint *coat = r.pose + RIBS;
        static const Color buttons[] = {0xffc244, 0x8bdcff, 0xff8675, 0xb9ec85};
        for (int i = 0; i < 4; ++i) {
            float h = 1.206f - .072f * i, z = .212f - .008f * i;
            V front = transform(coat, (V){.018f, h, z + .03f});
            limb(transform(coat, (V){.018f, h, z - .055f}), front, .031f, .033f, 7, 0x532737);
            limb(front, transform(coat, (V){.018f, h, z + .045f}), .029f, .023f, 7, buttons[i]);
        }
    }
    if (keeper && guestFar < 2)
        fireKeeper(&r);
    if (g->p.area == TALLRAIN && !guestFar && guestManners && guestManners->who == PINDA)
        pencils(&r);
    if ((g->p.area == SUNDRIFT || g->p.area == UNDERGLASS) && !guestFar && guestManners && guestManners->who == TAVI)
        mitts(&r);
    if (g->p.area == TRESTLE && !guestFar && guestManners && guestManners->who == NETTY)
        letterbag(&r);
    if (g->p.area == FARSTEP && !guestFar && guestManners && guestManners->who == HESTER)
        reedPipes(&r);
    if ((g->p.area == SUNDRIFT || g->p.area == UNDERGLASS) && !guestFar && guestManners && guestManners->who == LAMP_BED)
        lampCap(r.pose+NECK);
    if (p.leading)
        beetleLamp(grip(&r, 1));
    if (tray)
        roostCarry(tray, grip(&r, 0), grip(&r, 1));
    else if (careful && !g->labor.hoist)
        carefulLoad(g, grip(&r, 0), grip(&r, 1));
    else if (p.laden && !careful) {
        V left = grip(&r, 0), right = grip(&r, 1);
        V load = scaleV(addV(left, right), .5f);
        load.y -= .162f;
        freight(load, g->caravan.carrying, .497f, atan2f(left.z - right.z, right.x - left.x));
    } else if (p.reading)
        inHandBook(&r, &p, g);
    else if (p.brakes) {
        // A brake handle runs to the grip in the final skinned pose.
        for (int i = 0; i < 2; i++) {
            float side = i ? 1.f : -1.f;
            V pivot = transform(saddle, (V){side * .419f, .571f, .291f});
            V near = grip(&r, i);
            limb(pivot, near, .039f, .033f, 6, 0x7c4936);
            V end = addV(near, scaleV(saddle->x, side * .118f));
            limb(addV(near, scaleV(saddle->x, -side * .074f)), end, .045f, .045f, 6, 0x482738);
            limb(end, addV(end, scaleV(saddle->x, side * .047f)), .069f, .051f, 6,
                 p.brakes->lever[i] > .5f ? 0xfffaac : 0xe99c37);
        }
    } else if (p.seated && !p.atTable && g->page != GREEN_PAGE) {
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            V palm = grip(&r, i);
#ifdef DF_IOS_PORT
            if (p.rime && saddle) {
                dfSeatTack(&r,&p,i,palm,transform(saddle,(V){j*.282f,2.016f,.443f}));
                continue;
            }
            if (p.riding && saddle && mount && mount->studs) {
                dfSeatTack(&r,&p,i,palm,mount->studs[i]);
                continue;
            }
#endif
            V rein = g->page == SKY_LIFT && saddle ? transform(saddle, (V){.29f * j, .76f, .99f})
                     : p.riding && saddle ? transform(saddle, (V){.25f * j, 1.423f, .591f})
                                          : transform(r.pose + WAIST, (V){.21f * j, .61f, .68f});
            limb(palm, rein, .016f, .022f, 4, 0x58303b);
        }
    }
    if (saddle && g->page == ROUND_PAGE)
        crossRider(g, r.pose + RIBS);
    // Tansy's third cup hangs from the belt, and lights itself outdoors after dark.
    // It hangs clear of the elbow, or an arm that's resting would hide the light.
    if (g->p.march & CARRIED_WORD)
        beltCup(transform(r.pose + WAIST, (V){.345f, .71f, -.06f}), cupLight(&g->p));
    if (p.wing > .001f)
        leafMantle(&r, &p, &g->p);
    if (g->page == YARD_PAGE)
        drillKit(&r, &p, g->yard.actor, &g->yard);
    else if (onPlank(g) && p.weapon)
        practiceSword(&r, &p, g->file.first == -2);
    else if ((p.weapon && !(p.wing > 0 && p.fold >= 1)) || p.guard)
        dressHands(&r, &p, improved(&g->p, p.weapon));
}

#if defined(DF_IOS_PORT)
void dfYardNock(const Game *g, DFYardArrow *arrow) {
    V line[2];
    modelTraveler(g,dfYard.feet,dfYard.yaw,NULL,false,NULL,line);
    *arrow=(DFYardArrow){line[0],line[1]};
}

void dfGuestBones(const Game *g, V feet, float angle) {
    modelTraveler(g, feet, angle, NULL, false, NULL, NULL);
}

void dfFinishResidentPoses(const Game *g) {
    dfFinishGuestPoses(g);
    // A worker may have moved a hand, greeted the traveler or changed
    // direction on a tick where we drew nothing. Settle those joints
    // before the next game step. Leave the distant population alone.
    if (celebrating(g))
        return;
    for (int j = 0; j < RESIDENTS; j++) {
        int id = actorSite(j);
        Site b = liveSite(g, id);
        if (b.area != g->p.area || dist(b.x - g->p.x, b.z - g->p.z) > (float)SITE_RADIUS ||
            !dfResidentDue(g, id, b.x, b.z) || onTheStand(g, id))
            continue;
        float angle = g->folk[j].facing;
        float y = surface(b.area, b.x, b.z) + bandHop(g, id, b.x, b.z, &angle);
        passingVillager(g, id, (V){b.x, y, b.z}, angle, 0, false);
    }
}

void dfFinishTravelerPose(const Game *g) {
    if (!dfTravelerDue(g))
        return;
    V feet = {g->p.x, renderedFloor(g->p.area, g->p.x, g->p.z) + g->y, g->p.z};
    modelTraveler(g, feet, dfActorFacing(g), NULL, false, NULL, NULL);
}
#endif

void traveler(const Game *g, V feet, float angle) {
    modelTraveler(g, feet, angle, NULL, true, NULL, NULL);
}

#ifdef DF_IOS_PORT
void dfMountedTraveler(const Game *g,const Joint *saddle,const HartSpring *mount) {
    modelTraveler(g,(V){0},g->face,saddle,true,mount, NULL);
}
#endif

void postRider(const Game *g, const Joint *saddle) {
    modelTraveler(g, (V){0}, g->face, saddle, true, NULL, NULL);
}

void skyRider(const Game *g, const Joint *saddle) {
    modelTraveler(g, (V){0}, 0, saddle, true, NULL, NULL);
}

// Recorded figures share the rig but never run resident AI. Reflections keep
// the traveler's silhouette. Amber belongs to memories held in the glass.
void imprint(const Game *g, V at, float angle, int role, float phase, float step, float point) {
    bool mine = role < 0;
    const Look look = {mine          ? 1
                       : role == PIP ? .79f
                                     : 1.04f,
                       role == SMITH ? 1.18f : 1, 0x28437b, 0xffffcb, 0x72e7f1};
    const Pattern *coat = mine ? design(g->p.outfit) : NULL;
    float t = DT * renderPose(g);
    Pose p = {.role = role,
              .breath = sinf(t * 2.76f),
              .elapsed = t,
              .tilt = .038f * sinf(t),
              .stride = step,
              .speed = step * 1.85f,
              .phase = phase,
              .look = .085f * sinf(t * 1.6f),
              .hand = 1,
              .talking = point > 0,
              .gesture = point,
              .cue = FINGER_POINT};
    Rig rig;
    dyes(&rig, &look, 0x347698, coat);
    if (mine) {
        pigment(&rig, SUNSTONE, gemTint(g->p.sunMark));
        pigment(&rig, MOONSTONE, gemTint(g->p.moonMark));
    }
    skeleton(&rig, &look, at, angle, p);
    int start = nv;
    if (mine) {
        body(&rig, coat ? &residentsNear : &townField, false, g->p.style != 2, false, g->p.features,
             &p);
        drawModel(&rig, coat ? coat->road : &sunMantle);
        static const Model *const hair[] = {&ribbonKnot,  &windcut,    &hillHood,  &longWave,
                                            &doublePlait, &cloudCurls, &stormCrest};
        drawModel(&rig, hair[g->p.style]);
    } else {
        body(&rig, &residentsNear, false, true, false, 2, &p);
        drawModel(&rig, costumes[actorIndex(role)]);
    }
    for (int i = start; i < nv; ++i) {
        Vertex *v = verts + i;
        int k = (v->r * 2 + v->g * 3 + v->b) / 6;
        if (mine) {
            v->r = 18 + k * 5 / 8;
            v->g = 58 + k * 3 / 4;
            v->b = 109 + k / 2;
        } else {
            v->r = 134 + k * 7 / 15;
            v->g = 57 + k * 3 / 4;
            v->b = 32 + k / 3;
        }
    }
    stats.actors++;
}
