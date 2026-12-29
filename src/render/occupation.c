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
#include "manners.h"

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
    p->coolPail = id == TRADER && (g->p.wheel & GOODS_IN) && g->folk[TRADER].activity == BRING_ONIONS;
    if (p->coolPail)
        p->activity = BRING_ONIONS;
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
    // Vico takes a string of onions to the pear tree. Marn brings
    // another back to the Kettle. Keep its loop in hand on the road.
    if (n->activity == BRING_ONIONS)
        p->activity = BRING_ONIONS;
    if (n->moving || n->stride>0 || (id==SMITH && !onDuty(g,id))) {
        p->offDuty = true;
        p->phase=n->walk;
        p->speed=n->speed;
        p->stride=n->stride;
        p->direction=n->heading-n->facing;
        p->lean=.052f*n->stride;
        p->nod+=n->moving ? 0 : p->work*(.073f+.092f*p->swing);
        return;
    }
    if (n->activity == KETTLE_BREAK && (g->p.lid & MARN_FED) && supperTime(&g->p)) {
        p->activity = SERVE_TEA;
        float t = p->elapsed * (id == PIP ? 1.37f : .94f);
        p->swing = ease(.28f + .8f * sinf(t));
        p->nod += p->work * (.27f - .37f * p->swing);
        p->look += .105f * p->work * sinf(.52f * t);
        return;
    }
    if (p->activity == BRING_ONIONS) {
        p->swing = ease(.5f + .66f * sinf(p->elapsed * 1.54f));
        p->nod += p->work * (.19f + .1f * p->swing);
        return;
    }
    if (n->activity == OPEN_BOOK)
        p->activity = OPEN_BOOK;
    if (id == SAGE || id == NIM || id == HEALER || id == PIP) {
        p->nod += .294f * p->work;
        p->look = (1 - p->work) * p->look + .115f * p->work * sinf(1.722f * p->elapsed);
    }
    if (id == TANSY || id == JOSS) {
        p->activity = n->activity;
        bool listening = id == TANSY && p->activity != SERVE_TEA;
        p->swing = ease(.44f + .69f * sinf(p->elapsed * (listening ? 1.79f : 1.39f)));
        p->nod += p->work * (listening ? .265f - .28f * p->swing : .28f - .12f * p->swing);
        p->tilt += p->work * (listening ? -.19f : .081f) * p->swing;
        p->turn += p->work * .15f * sinf(p->elapsed * 1.27f);
    }
    if (id == BROCK || id == DOT) {
        // Brock clicks along quickly. Dot tips the can and then checks the wick.
        float pace = id == BROCK ? 4.7f : 1.31f;
        p->swing = ease(.5f + .56f * sinf(p->elapsed * pace));
        p->nod += p->work * (id == BROCK ? .274f + .03f * p->swing : .33f - .21f * p->swing);
        p->tilt += p->work * (id == DOT ? .11f * p->swing : 0);
        p->look = (1 - p->work) * p->look + .09f * p->work * sinf(p->elapsed * .61f);
    }
    if (id == SEDGE || id == POLLARD) {
        // Sedge planes with a long pull. Pollard stirs all the way round.
        float pace = id == SEDGE ? 1.62f : 1.18f;
        p->swing = ease(.5f + .58f * sinf(p->elapsed * pace));
        p->lean += p->work * (id == SEDGE ? .16f * p->swing : .05f);
        p->nod += p->work * (id == SEDGE ? .29f - .08f * p->swing : .31f);
        p->turn += p->work * (id == SEDGE ? .1f : .16f) * sinf(p->elapsed * pace + .6f);
    }
    if (id == BESS || id == KIT) {
        p->activity = n->activity;
        float period = p->activity == SERVE_TEA ? .97f : id == BESS ? 1.9f : 2.38f;
        p->swing = ease(.43f + .67f * sinf(p->elapsed * period));
        p->nod += p->work * (p->activity == SERVE_TEA ? .076f - .19f * p->swing
                             : id == BESS             ? .423f - .45f * p->swing
                                                      : .242f + .094f * p->swing);
        if (p->activity == TURN_KITE) {
            p->nod = -p->work * (.42f + .17f * p->swing);
            p->lean = -.142f * p->work * p->swing;
        } else if (p->activity == RAKE_SALT) {
            p->lean = .269f * p->work * p->swing;
            p->turn += .183f * p->swing;
        }
        p->look += p->work * .11f * sinf(p->elapsed * 1.56f);
        p->turn -= p->work * .1f * sinf(p->elapsed * 1.27f);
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
    if (p->activity == SERVE_TEA) {
        float raise = v * focus;
        to = k ? (V){.147f - raise * .086f, 1.046f + raise * .347f, .422f - .148f * raise}
               : (V){-.289f - .043f * v, .88f + .222f * (1 - v), .287f};
    } else if (id == TANSY) {
        // A wooden cup against her left ear, unwinding the speaking tube.
        to = k ? (V){.196f, .922f + .117f * focus * v, .377f}
               : (V){-.178f - .218f * v * focus, 1.005f + .541f * v * focus,
                     .436f - .351f * v * focus};
    } else if (id == BROCK) {
        to = (V){s * (.128f + .021f * v), .989f + s * .024f * (v - .5f) * focus, .431f};
    } else if (id == SEDGE) {
        to = (V){s * .12f + .03f, .93f + .03f * v, .3f + .19f * v * focus};
    } else if (id == POLLARD) {
        to = k ? (V){.13f + .1f * sinf(p->elapsed * 1.18f) * focus, 1.11f,
                     .39f + .07f * cosf(p->elapsed * 1.18f) * focus}
               : (V){-.24f, .9f, .22f};
    } else if (id == DOT) {
        to = k ? (V){.196f - .062f * v * focus, 1.09f + .149f * v * focus, .397f}
               : (V){-.151f, .892f, .436f};
    } else if (id == JOSS) {
        to = (V){.245f * s, .965f + .174f * v * focus + .043f * s * (v - .5f), .397f - .045f * v};
    } else if (id == BESS) {
        to = k ? (V){.245f - .104f * (1 - v) * focus, 1.007f + .18f * v * focus, .433f}
               : (V){-.17f, .925f + .288f * focus * v, .438f + .063f * v};
    } else if (p->activity == TURN_KITE) {
        to = (V){s * .197f, 1.026f + .363f * focus + (k ? .1f : -.096f) * v,
                 .321f + .118f * (1 - v)};
    } else if (p->activity == RAKE_SALT) {
        to = k ? (V){.286f, .873f + .097f * v, .207f + .146f * v}
               : (V){.064f, 1.304f - .101f * v, .093f + .072f * v};
    } else if (id == KIT) {
        to = (V){s * .225f, .88f + .116f * v * focus, .427f + s * .04f * (v - .5f)};
    } else if (p->activity == BRING_ONIONS) {
        to = k ? (V){.267f, .83f + .19f * focus, .316f}
               : (V){-.212f, 1.02f + .21f * v, .369f};
    } else if (id == SAGE || id == NIM || p->activity == OPEN_BOOK) {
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
    if (k == helloHand(p))
        helloPalm(j, k, sinf(p->welcome * 11.64f));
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
    if (p->activity == BRING_ONIONS) {
        if (p->coolPail)
            cordialPail(grip(r, 1), fine);
        V a = grip(r, 0);
        float drift = p->offDuty ? .046f * sinf(p->phase) : 0;
        V knot = {a.x + drift, a.y - .162f, a.z - .73f * drift};
        limb(a, knot, .021f, .032f, 4, 0x3c7332);
        for (int i = 0; i < 3; ++i) {
            V bulb = {knot.x + .076f * (i - 1), knot.y - .081f * i, knot.z + (i == 1 ? .061f : -.047f)};
            limb(knot, bulb, .016f, .03f, 3, 0x86aa29);
            taper(bulb.x, bulb.y - .078f, bulb.z, .048f, .099f, .074f, 5, 0xc8692e);
            taper(bulb.x, bulb.y - .004f, bulb.z, .099f, .028f, .109f, 5, 0xffcd67);
        }
        return;
    }
    if (p->offDuty)
        return;
    int id = p->role;
    if (id == SMITH) {
        hammer(r, p, fine);
        return;
    }
    if (id == TANSY && p->activity != SERVE_TEA) {
        V a = grip(r, 0), b = grip(r, 1), c = between(a, b, .5f);
        c.y -= .29f;
        limb(a, c, .018f, .016f, 5, 0xdd7a38);
        limb(c, b, .016f, .015f, 5, 0xf5a449);
        V rim = between(a, r->pose[NECK].pos, .24f);
        limb(a, rim, .06f, .114f, 7, 0x97502c);
        limb(between(a, rim, .79f), between(a, rim, 1.06f), .117f, .122f, 7, 0xffc456); // Past the end, so only one of them closes it
        taper(b.x, b.y - .107f, b.z, .073f, .072f, .219f, 7, 0x823f29);
        taper(b.x, b.y - .073f, b.z, .088f, .088f, .156f, 7, 0x56cee8);
        return;
    }
    if (id == BROCK) {
        // Two long needles and as much of the scarf as fits in the air.
        V a = grip(r, 0), b = grip(r, 1), c = between(a, b, .5f);
        for (int i = 0; i < 2; i++) {
            V from = i ? a : b, tip = c;
            tip.y += .153f;
            tip.x += (from.x - c.x) * -.8f;
            tip.z += (from.z - c.z) * -.8f;
            limb(from, tip, .015f, .007f, 4, 0xf5dda4);
            taper(from.x, from.y - .03f, from.z, .026f, .026f, .04f, 5, 0xcf6b45);
        }
        V left = between(a, b, .16f), right = between(a, b, .84f);
        for (int i = 0; i < 5; i++) {
            Color wool = i % 2 ? 0xe5b65f : 0x5b7fae;
            V u = left, w = right;
            u.y -= .118f, w.y -= .118f;
            quad(left, right, w, u, wool);
            left = u;
            right = w;
        }
        return;
    }
    if (id == SEDGE) {
        V a = grip(r, 0), b = grip(r, 1), c = between(a, b, .5f);
        box3(c.x, c.y - .07f, c.z, .1f, .07f, .06f, 0x8a5a3c);
        limb(a, b, .025f, .025f, 5, 0xffc861);
        tri((V){c.x - .05f, c.y, c.z}, (V){c.x + .05f, c.y, c.z}, (V){c.x, c.y + .1f, c.z + .05f},
            0xf3d9a5);
        return;
    }
    if (id == POLLARD) {
        V top = grip(r, 1), low = {top.x, top.y - .55f, top.z + .1f};
        limb((V){top.x, top.y + .16f, top.z - .03f}, low, .018f, .022f, 5, 0xb98350);
        taper(low.x, low.y - .06f, low.z, .05f, .09f, .08f, 7, 0x9ea6b3);
        return;
    }
    if (id == DOT) {
        V can = grip(r, 1), lamp = grip(r, 0);
        taper(can.x, can.y - .09f, can.z, .076f, .061f, .149f, 7, 0x5b7fae);
        V nose = between(can, lamp, .56f);
        nose.y += .032f;
        limb(can, nose, .024f, .009f, 5, 0xb87b46);
        limb(lamp, (V){lamp.x, lamp.y - .073f, lamp.z}, .013f, .013f, 4, 0x35304a);
        taper(lamp.x, lamp.y - .33f, lamp.z, .083f, .076f, .046f, 7, 0xb87b46);
        taper(lamp.x, lamp.y - .284f, lamp.z, .063f, .071f, .147f, 7, 0xffd66e);
        taper(lamp.x, lamp.y - .137f, lamp.z, .087f, .026f, .069f, 7, 0xb87b46);
        return;
    }
    if (id == JOSS) {
        V a = grip(r, 0), b = grip(r, 1), c = between(a, b, .5f);
        c.y -= .036f;
        for (int side = 0; side < 2; side++) {
            V tip = side ? a : b;
            limb(c, tip, .089f, .027f, 6, 0xbc5d31);
            c.y += .06f;
            tip.y += .08f;
            limb(c, tip, .086f, .024f, 5, 0xf8c15f);
            c.y -= .06f;
        }
        V top = c;
        top.y += .288f;
        limb(c, top, .017f, .015f, 5, 0x78422b);
        limb(between(c, top, .9f), between(b, c, .25f), .011f, .04f, 4, 0xf2683f);
        return;
    }
    if (id == BESS || id == KIT || p->activity == SERVE_TEA) {
        V left = grip(r, 0), right = grip(r, 1);
        if (p->activity == SERVE_TEA) {
            V a = right;
            Color c = id == KIT ? 0xffd888 : 0x68e4d4;
            taper(a.x, a.y - .051f, a.z, .072f, .103f, .143f, 7, c);
            taper(a.x, a.y + .092f, a.z, .091f, .091f, .009f, 7, 0x7c3821);
            if (fine) {
                for (int i = 0; i < 3; i++) {
                    float t = fmodf(p->elapsed * .954f + i * .3f, 1);
                    taper(a.x + .025f * sinf(4 * t), a.y + .12f + .22f * t, a.z, .012f * (1 - t), 0,
                          .05f, 4, 0xffeccd);
                }
            }
        } else if (p->activity == TURN_KITE) {
            V reel = between(left, right, .5f);
            limb(left, right, .044f, .044f, 5, 0x8a4733);
            limb(between(left, right, .24f), between(left, right, .76f), .088f, .088f, 7, 0xe08638);
            if (p->work > .95f && fine) {
                const Waymark *m = waymarks + WIND_CUP;
                V top = {m->x, ground(m->x, m->z) + 11.72f, m->z};
                V knot = between(reel, top, .37f);
                knot.y -= .51f - .22f * p->swing;
                limb(reel, knot, .016f, .019f, 3, 0xffeca1);
                limb(knot, top, .019f, .015f, 3, 0xffeca1);
                limb(knot, addV(knot, (V){.141f, -.195f, .01f}), .097f, .019f, 4, 0xf1742f);
            }
        } else if (p->activity == RAKE_SALT) {
            V end = addV(r->pose[WAIST].pos,
                         vector(r->pose + WAIST, (V){.363f, 0, .961f + .211f * p->swing}));
            end.y = ground(end.x, end.z) + .082f;
            limb(addV(left, (V){0, .121f, 0}), right, .033f, .036f, 5, 0xaa613b);
            limb(right, end, .036f, .043f, 5, 0xb16e46);
            V cross = scaleV(r->pose[WAIST].x, .271f);
            limb(addV(end, cross), addV(end, scaleV(cross, -1)), .083f, .081f, 4, 0xfdbd64);
        } else if (id == BESS) {
            V mount = addV(left, (V){0, -.067f, 0});
            taper(mount.x, mount.y, mount.z, .087f, .122f, .045f, 7, 0xd89734);
            taper(mount.x, mount.y + .045f, mount.z, .119f, .068f, .201f, 7, 0x75f3ec);
            taper(mount.x, mount.y + .244f, mount.z, .069f, .075f, .067f, 7, 0xda8139);
            // Polish a lens before lifting it to check the colour.
            V tip = between(mount, right, .29f);
            tip.y = mount.y + .111f;
            limb(right, tip, .032f, .036f, 5, 0x9f5433);
            limb(tip, between(tip, mount, .47f), .063f, .095f, 5, 0xffefd7);
        } else {
            V pan = between(left, right, .5f);
            taper(pan.x, pan.y - .056f, pan.z, .184f, .262f, .121f, 8, 0xaa5829);
            taper(pan.x, pan.y + .061f, pan.z, .258f, .266f, .047f, 8, 0xf4a74f);
            taper(pan.x, pan.y + .078f, pan.z, .247f, .024f, .137f, 7, 0xfff5ea);
            if (fine)
                for (int i = 0; i < 5; i++)
                    taper(pan.x + .145f * sinf(i * 1.3f), pan.y + .111f,
                          pan.z + .145f * cosf(i * 1.3f), .057f, 0, .111f, 4, 0xffeecd);
        }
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
    const Model *model = p->activity == OPEN_BOOK        ? &almanac
                         : id == PIP                        ? &toyBird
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
    if (model == &almanac)
        bend = -.346f - .437f * p->work;
    if (id == GUARD)
        bend = .963f * (1 - p->work * p->swing);
    if (model == &toyBird)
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
    if (model == &toyBird) {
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
