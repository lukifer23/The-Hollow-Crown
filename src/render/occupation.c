#include "humanoid.h"

enum { TOOL, PINION_A, PINION_B };
enum {
    OAK,
    GOLD,
    PORCELAIN,
    CELADON,
    HONEY,
    CREST,
    WHEAT,
    RUBY,
    PAPER,
    BRONZE,
    TEAL,
    INK,
    GLASS,
    LEAF
};
#include "workshop.h"

static float ease(float t) {
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}
static float smithLift(int t) {
    int beat = hammerBeat(t);
    float left = t % 288 < 66 ? 66 - beat : t % 288 < 141 ? 75 - beat : 147 - beat;
    // Draw back slowly. Accelerate into contact and rebound once.
    return ease((50 - left) / 35) * ease(left / 13) +
           (beat < 11 ? .092f * sinf(PI * beat / 11) : 0);
}
void occupation(const Game *g, Pose *p) {
    int id = p->role;
    if (g->page == TALK && g->dialog == id)
        return;
    const Neighbor *n = g->folk + actorIndex(id);
    float attention = n->attention;
    p->work = 1 - ease(attention);
    p->look += n->glance;
    p->welcome = sin(PI * n->welcome / 94.f) * attention;
    p->beat = hammerBeat(g->tick);
    p->swing = .5f + .5f * sinf(p->elapsed * 1.783f);
    p->nod = .131f * p->welcome;
    if (n->moving || n->stride>0 || (id==SMITH && !onDuty(g,id))) {
        p->role=-1;
        p->phase=n->walk;
        p->speed=n->speed;
        p->stride=n->stride;
        p->direction=n->heading-n->facing;
        p->lean=.052f*n->stride;
        p->nod+=n->moving ? 0 : p->work*(.073f+.092f*p->swing);
        return;
    }
    if (id == SAGE || id == NIM || id == HEALER || id == PIP) {
        p->nod += .294f * p->work;
        p->look = (1 - p->work) * p->look + .115f * p->work * sinf(1.722f * p->elapsed);
    }
    if (id == EDA || id == JORY) {
        p->swing = ease(.5f + .5f * sinf(p->elapsed * (id == EDA ? 1.62f : 2.14f)));
        p->nod += p->work * (id == EDA ? .35f - .56f * p->swing : .329f);
        p->look += p->work * .124f * sinf(p->elapsed * 1.4f);
    }
    if (id == TRADER) {
        // A quick toss in the free hand, followed by a long glance at the road.
        float toss = clamp(((g->tick + 38) % 159 - 21) / 42.f, 0, 1);
        p->swing = toss;
        p->nod += .21f * p->work - .41f * sinf(toss * PI);
        p->look = (1 - p->work) * p->look - .378f * p->work;
    }
    if (id == AMA || id == YARA || id == ORLA) {
        p->nod += (.36f - .249f * p->swing) * p->work;
        p->look = (1 - p->work) * p->look - .266f * p->work;
    }
    if (id == GUARD) {
        p->swing = ease((sinf(.826f * p->elapsed) + .71f) * 1.31f);
        p->look *= 1 - p->swing * p->work;
        p->turn += .216f * sinf(p->elapsed) * p->swing * p->work;
    }
    if (id == SMITH) {
        p->work *= 1 - ease(fabsf(n->facing) * 1.81f);
        p->swing = smithLift(g->tick);
        p->lean = p->work * (.284f - .346f * p->swing);
        p->turn *= 1 - p->work;
        // Settle the ribs before contact so breathing does not push the
        // hammer through the hot stock during the inspection pause.
        float settle = 1 - p->work * (1 - p->swing);
        p->breath *= settle;
        p->roll = p->roll * settle + .078f * p->work * (p->swing - .6f);
        p->nod += .244f * p->work * (1 - .49f * p->swing);
        p->look *= 1 - p->work;
    }
}
static V between(V a, V b, float t) {
    return addV(scaleV(a, 1 - t), scaleV(b, t));
}

bool workHand(Joint *j, const Pose *p, int k) {
    int s = k ? 1 : -1;
    if (p->role == SMITH) {
        V to =
            k ? (V){.296f + .085f * p->swing, 1.471f + .062f * p->swing, .403f - .279f * p->swing}
              : (V){-.162f, 1.114f, .461f};
        V rest = {s * .319f, .856f, .174f};
        reachHand(j, k, between(rest, to, p->work), (V){s * .926f, -.609f, -.693f}, .089f);
        return true;
    }
    float focus = p->work, v = p->swing;
    int id = p->role;
    V to;
    if (id == SAGE || id == NIM) {
        to = (V){s * .207f, .874f + focus * (.207f + .021f * v), .391f};
    } else if (id == INNKEEPER) {
        to = (V){s * .256f, .907f + .041f * v + .116f * p->welcome, .379f};
    } else if (id == GUARD && k) {
        to = between((V){.366f, .867f, .21f}, (V){.136f, 1.581f, .383f}, v * focus);
    } else if ((id == KEEPER || id == STRANGER) && !k) {
        to = (V){-.364f - .07f * v, .974f + .196f * v, .331f};
    } else if (id == PIP && !k) {
        to = (V){-.114f - .079f * v, .811f + .314f * v, .381f};
    } else if (id == HEALER && !k) {
        to = (V){-.174f + .102f * focus, .874f + .136f * focus * v, .391f};
    } else if (id == HEALER && k) {
        to = (V){.123f - .106f * focus, .817f + .138f * focus * v, .376f};
    } else if (id == TRADER && !k) {
        float push = sinf(v * PI);
        to = (V){-.446f, .948f + .087f * push, .385f};
    } else if (id == AMA && !k) {
        to = (V){-.29f + .092f * v, .852f + .342f * v * focus, .422f};
    } else if (id == ORLA && !k) {
        to = (V){-.319f - .051f * v, .864f + .261f * v * focus, .346f};
    } else if (id == EDA) {
        float raise = v * focus;
        to = (V){s * .229f, .941f + .523f * raise + .054f * p->welcome,
                 .391f + .074f * raise + s * (v - .5f) * .053f};
    } else if (id == JORY) {
        float pull = v * focus;
        to = (V){s * (.137f + .177f * pull),
                 .966f + .16f * pull + s * .106f, .403f - s * .074f * (1 - pull)};
    } else if (id == YARA) {
        to = k ? (V){.15f + .271f * v, .811f + .226f * v, .406f}
               : (V){-.268f, .994f - .087f * v, .39f};
    } else if (k == (id != SHEPHERD)) {
        float lift = ease(p->welcome * 1.39f);
        float wave = sinf(p->welcome * 11.64f);
        to = between((V){s * .357f, .714f, .105f}, (V){s * (.484f + .159f * wave), 1.536f, .211f},
                     lift);
    } else
        return false;
    reachHand(j, k, to, (V){s * .738f, -.892f, -.663f}, s * .204f);
    return true;
}

static void hammer(const Rig *r, const Pose *p, bool fine) {
    V hand = grip(r, 1);
    const Joint *base = r->pose + WAIST;
    float back = p->swing * 1.614f;
    float angle = back * p->work - 1.55f * (1 - p->work);
    V forward = vector(base, (V){.02f, sinf(angle), cosf(angle)});
    V end = addV(hand, scaleV(forward, .729f));
    V down = vector(base, (V){0, -cosf(angle), sinf(angle)});
    V heel = addV(end, scaleV(down, .129f));
    limb(addV(hand, scaleV(forward, -.146f)), end, .047f, .051f, 5, 0x995123);
    limb(addV(end, scaleV(down, -.155f)), heel, .124f, .156f, 6, 0x7497ba);
    limb(addV(end, scaleV(down, -.17f)), addV(end, scaleV(down, -.129f)), .135f, .133f, 6,
         0x91d3db);
    limb(addV(end, scaleV(down, -.025f)), addV(end, scaleV(down, .016f)), .144f, .138f, 6,
         0xf4b448);
    limb(heel, addV(heel, scaleV(down, .047f)), .149f, .139f, 6, 0xc5dae4);
    if (!fine || p->work < .97f)
        return;
    V ingot = transform(base, (V){.1f, 1.096f, 1.282f});
    limb(grip(r, 0), ingot, .023f, .032f, 4, 0x415668);
    V jaw = addV(ingot, scaleV(base->x, .103f));
    limb(ingot, jaw, .037f, .022f, 5, 0x324350);
    if (p->beat < 22) {
        float t = p->beat / 22.f;
        for (int i = 0; i < 9; i++) {
            V from = transform(base, (V){.342f, 1.146f, 1.282f});
            V v = {.714f * sinf(i * 2.4f), .896f + .278f * (i % 4) - t * 1.86f,
                   .55f * cosf(i * 2.4f) - .138f};
            limb(addV(from, scaleV(v, t)), addV(from, scaleV(v, t + .143f)), .038f * (1 - t), 0, 3,
                 i % 2 ? 0xffffaa : 0xff763b);
        }
    }
}

void toolsInHand(const Rig *r, const Pose *p, bool fine) {
    int id = p->role;
    if (id == SMITH) {
        hammer(r, p, fine);
        return;
    }
    if (id == EDA || id == JORY) {
        V a = grip(r, 0), b = grip(r, 1), up = vector(r->pose + WAIST, (V){0, 1, 0});
        if (id == EDA) {
            glassStar(a, b, up, 0, p->swing, fine);
            return;
        }
        V knot = addV(between(a, b, .52f), scaleV(up, -.112f + .084f * p->swing));
        limb(a, knot, .018f, .019f, 4, 0x38befa);
        limb(knot, b, .021f, .017f, 4, 0x38befa);
        V floatTop = addV(a, scaleV(up, -.178f));
        floatTop.x += .043f * sinf(p->elapsed * 3.91f);
        V cork = addV(floatTop, scaleV(up, -.08f));
        limb(a, floatTop, .014f, .013f, 3, 0x448bfa);
        limb(floatTop, cork, .023f, .071f, 6, 0xff6126);
        limb(cork, addV(cork, scaleV(up, -.117f)), .071f, .012f, 6, 0xffefc9);
        if (fine)
            limb(knot, addV(knot, scaleV(up, .041f)), .043f, .037f, 5, 0xffca51);
        return;
    }
    const Model *model = id == PIP                        ? &toyBird
                         : id == TRADER                   ? &roadCoin
                         : id == AMA                      ? &rosyApple
                         : id == ORLA                     ? &wheelKey
                         : id == YARA                     ? &guideLine
                         : id == HEALER                   ? &bloomSpray
                         : id == SAGE || id == NIM        ? &almanac
                         : id == GUARD                    ? &spyglass
                         : id == INNKEEPER                ? &teaTray
                         : id == KEEPER || id == STRANGER ? &bellLamp
                                                          : NULL;
    if (!model)
        return;
    Rig prop;
    static const Color colors[] = {0x89402c, 0xffce4d, 0xfff1d8, 0x17b699, 0xe49521,
                                   0xa44334, 0xffdc7a, 0xb2283e, 0xf9eab0, 0xc26f2e,
                                   0x22608d, 0x252134, 0x78fff0, 0x619948};
    paintRig(&prop, colors, COUNT(colors));
    V left = grip(r, 0), right = grip(r, 1);
    Joint *obj = prop.pose;
    float bend = 0;
    if (id == SAGE || id == NIM)
        bend = -.346f - .437f * p->work;
    if (id == GUARD)
        bend = .963f * (1 - p->work * p->swing);
    if (id == PIP)
        bend = .19f * p->breath;
    if (id == STRANGER)
        pigment(&prop, GLASS, 0xffcc4d);
    if (id == TRADER)
        bend = -PI * (4 * p->swing + .462f);
    float roll = id == ORLA ? -.736f + 1.221f * p->swing : 0;
    rotateJoint(obj, r->pose + RIBS, (V){0}, bend, 0, roll);
    obj->pos = id == GUARD                            ? right
               : id == INNKEEPER || model == &almanac ? between(left, right, .5f)
                                                      : left;
    if (id == PIP) {
        float lift = .614f * sinf(p->elapsed * 8.431f);
        rotateJoint(obj + PINION_A, obj, (V){-.043f, .319f, 0}, 0, 0, -lift);
        rotateJoint(obj + PINION_B, obj, (V){.043f, .319f, 0}, 0, 0, lift);
    }
    if (id == TRADER) {
        float arc = 4 * p->swing * (1 - p->swing);
        obj->pos.y += .116f + .653f * arc;
        obj->pos = addV(obj->pos, scaleV(r->pose[RIBS].x, -.164f * arc));
    }
    if (id == YARA) {
        V knot = addV(between(left, right, .53f), (V){0, -.188f + .136f * p->swing, .065f});
        limb(left, knot, .021f, .024f, 4, 0xebaa4e);
        limb(knot, right, .024f, .023f, 4, 0xffde85);
    }
    drawModel(&prop, model);
    if (id == INNKEEPER && fine)
        for (int i = 0; i < 4; i++) {
            float age = fmodf(p->elapsed * .79f + .25f * i, 1);
            V a = transform(
                obj, (V){i % 2 ? .231f : -.231f, .243f + age * .289f, .053f * sinf(age * 4)});
            taper(a.x, a.y, a.z, .026f * (1 - age), 0, .071f, 4, 0xfff3d4);
        }
}
