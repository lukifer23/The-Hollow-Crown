#include "thicket.h"
#include "humanoid.h"
#if defined(__APPLE__)
#include "DFCloth.h"
#endif

enum { GRIP, TIP_UP, TIP_DOWN, CASE, STONE, BUCKLER };
enum {
    GILT,
    AMBER,
    HIDE,
    WRAP,
    ASH_GRAIN,
    FLETCH,
    SUN_INK,
    ENAMEL,
    WHITE,
    SHINE,
    FACE,
    BLUED,
    IVORY,
    GLINT,
    GEMSTONE,
    WATER,
    PIGMENTS
};
#include "arsenal.h"

static void plate(Rig *r, bool forged) {
    const Color dye[] = {0xffc857,
                         0xb9612e,
                         0x562d32,
                         0xad552d,
                         0xa3522b,
                         0xe3463d,
                         0x252338,
                         0x21516e,
                         0xfffee7,
                         0xffe296,
                         forged ? 0x72dced : 0xcfe5ee,
                         forged ? 0x247497 : 0x7194ac,
                         0xffedbe,
                         0xc6fff7,
                         forged ? 0x42f8e9 : 0x13a7bd,
                         0x57edf7};
    _Static_assert(COUNT(dye) == PIGMENTS, "all armament colors");
    paintRig(r, dye, PIGMENTS);
#if defined(__APPLE__)
    static const uint8_t finish[MAX_PAINTS] = {
        [GILT] = DFBrass, [AMBER] = DFBrass, [HIDE] = DFHide, [WRAP] = DFHide,
        [ENAMEL] = DFSteel, [SHINE] = DFBrass, [FACE] = DFSteel, [BLUED] = DFSteel,
        [GLINT] = DFSteel, [GEMSTONE] = DFJewel, [WATER] = DFJewel
    };
    r->finish = finish;
#endif
}
static void drawGear(const Rig *r, const Model *m, const Pose *p) {
#if defined(DF_IOS_PORT)
    // The visor's depth plane uses a camera at its own origin. Culling
    // against the world eye can expose the inside of a closed handle.
    drawModelFrom(r, m, p->firstPerson ? (V){0} : eye);
#else
    (void)p;
    drawModel(r, m);
#endif
}

static bool closeGear(const Pose *p) {
#if defined(__APPLE__)
    if (p->fineKit) return true;
#endif
    return p->firstPerson || p->display;
}
static void shorten(Joint *j, float length) {
    j->x = scaleV(j->x, length);
    j->y = scaleV(j->y, length);
    j->z = scaleV(j->z, length);
}

// The glass link turns around the folding grip. All seven sparks
// originate at the bracer and fade before an attack's hit window.
static void linkLight(V hand, const Pose *p) {
    float w = sinf(PI * p->fold * .88f);
    for (int i = 0; i < 7; i++) {
        float a = i * 2 * PI / 7 + p->elapsed * 11;
        V orbit = addV(hand, (V){.144f * cosf(a), .089f * sinf(2 * a), .144f * sinf(a)});
        float radius = (i % 2 ? .024f : .041f) * w;
        V base = addV(orbit, (V){-radius, 0, 0}), edge = addV(orbit, (V){radius, 0, 0});
        V shadow = addV(orbit, (V){0, 0, radius}), tip = addV(orbit, (V){0, 1.48f * radius, 0});
        Color c = i % 2 ? 0xfff9cf : 0x53ffef;
        tri(base, edge, tip, c);
        tri(edge, shadow, tip, c);
        tri(shadow, base, tip, 0xfcba4e);
        tri(edge, base, shadow, 0xf08029);
    }
}

// Shared between the nocked arrow and its flight. Keep the drawn broadhead
// pointed along the actual shaft even when the bow is heavily canted.
void broadhead(V tail, V tip, float scale, Color plume) {
    V d = addV(tip, scaleV(tail, -1)), right = {d.z, 0, -d.x};
    float flat = dist(d.x, d.z);
    if (flat < .001f)
        return;
    right = scaleV(right, scale / flat);
    V up = {-d.x * d.y / flat, flat, -d.z * d.y / flat};
    up = scaleV(up, scale / dist(flat, d.y));
    V root = addV(tail, scaleV(d, .827f)), band = addV(tail, scaleV(d, .776f));
    limb(tail, root, .0135f * scale, .011f * scale, 5, 0xffcc72);
    limb(band, root, .018f * scale, .023f * scale, 5, 0x643130);
    V sharp = addV(root, scaleV(d, .024f));
    for (int i = -1; i <= 1; i += 2) {
        V point = addV(root, scaleV(right, .064f * i));
        for (int j = -1; j <= 1; j += 2) {
            V ridge = addV(sharp, scaleV(up, .022f * j));
            tri(point, tip, ridge, i * j > 0 ? 0xffffea : 0x8ec4d7);
            tri(root, point, ridge, 0x477093);
        }
        V end = addV(tail, scaleV(d, .194f));
        V edge = addV(addV(tail, scaleV(d, .02f)), scaleV(up, .058f * i));
        V quill = addV(addV(tail, scaleV(d, .146f)), scaleV(up, .026f * i));
        quad(addV(tail, scaleV(d, .07f)), edge, quill, end, plume);
        V stripe = addV(edge, scaleV(d, .037f));
        tri(edge, stripe, addV(tail, scaleV(d, .124f)), 0xffe6ae);
    }
}
// Hopscotch is every color of chalk in the box, and Come-Back is the color of
// the sky at the time that you're called in.
static void chalky(Rig *r) {
    pigment(r, IVORY, 0xfff6e4);
    pigment(r, FLETCH, 0xff8fb4);
    pigment(r, GEMSTONE, 0x7fd8e8);
    pigment(r, AMBER, 0xffd05a);
}
static void homely(Rig *r) {
    pigment(r, ASH_GRAIN, 0x5d4a86);
    pigment(r, WRAP, 0x3d3566);
    pigment(r, GEMSTONE, 0xb79cff);
    pigment(r, IVORY, 0xf4ecff);
    pigment(r, WATER, 0xd8c6ff);
}
static void bow(Rig *r, const Rig *body, const Pose *p, bool forged) {
    Joint *h = r->pose + GRIP;
    if (p->guard) {
        rotateJoint(h, body->pose + CAPE, (V){0}, 0, PI, -.84f);
        h->pos = transform(body->pose + CAPE, (V){0, 1.053f, -.449f});
    } else
        h->pos = grip(body, 0);
    if (p->fisher) {
        pigment(r, ASH_GRAIN, 0x106fab);
        pigment(r, AMBER, 0x27bde7);
        pigment(r, GILT, 0xffe2a0);
        pigment(r, ENAMEL, 0x164484);
        pigment(r, HIDE, 0x153558);
        pigment(r, GEMSTONE, forged ? 0xffbe29 : 0xe9fffb);
        pigment(r, SHINE, 0xadfeff);
        pigment(r, FLETCH, 0x19b9ff);
        pigment(r, IVORY, 0x88ecff);
    }
    if (p->limb != ASH_BOW) {
        pigment(r, ASH_GRAIN, p->limb == WILLOW_BOW ? 0xb7d55f : 0x552a35);
        pigment(r, AMBER, p->limb == WILLOW_BOW ? 0x427d48 : 0xf5dfba);
    }
    float draw = p->arms.charge;
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    appleDisplay.grip.draw = draw;
    appleDisplay.grip.bow = h->pos;
#endif
    V nock = transform(h, (V){0, .016, -.19});
    bool pulling = p->attacking && p->age >= 7 && p->age < forms[p->form].contact;
#if defined(DF_IOS_PORT)
    // The arms interpolate through release. The missile and damage are
    // already live on the first display sample of the contact tick.
    // Loose just the string and arrow then, keeping the wrist curve.
    if (pulling && p->age + appleDisplay.strikeBack >= forms[p->form].contact)
        pulling = false;
#endif
    if (pulling)
        nock = grip(body, 1);
    for (int k = 0; k < 2; k++) {
        Joint *tip = r->pose + (k ? TIP_UP : TIP_DOWN);
        int s = k ? 1 : -1;
        rotateJoint(tip, h, (V){0, s * .391f, .063f}, -s * .26f * draw, 0, 0);
        V knot = transform(tip, (V){0, s * .682f, -.19f});
        if (p->limb == WILLOW_BOW) {
            for (int j = -1; j <= 1; j += 2) {
                V leaf = transform(tip, (V){.061f * j, s * .566f, -.007f});
                limb(knot, leaf, .033f, .006f, 4, j > 0 ? 0xc4e560 : 0x7cba49);
            }
        } else if (p->limb == HORN_BOW) {
            V end = transform(tip, (V){0, s * .762f, -.043f});
            limb(knot, end, .051f, .008f, 6, 0xffdd9b);
            limb(knot, addV(knot, scaleV(tip->y, s * .04f)), .062f, .059f, 6, 0xa06836);
        }
        if (p->firefly) {
            V top = transform(tip, (V){.026f, s * .094f, .038f});
            V rim = transform(tip, (V){-.026f, s * .094f, .038f});
            limb(top, rim, .075f, .075f, 6, 0xa25d26);
            limb(top, addV(top, scaleV(tip->x, .067f)), .057f, .021f, 6,
                 draw >= .95f ? 0xffffd5 : 0xffc746);
        }
        float cord = p->firstPerson && p->form == SUNSTRING ? .005f : .009f;
        limb(knot, nock, cord, cord, 3, 0xfff3cd);
    }
    if (pulling) {
        V d = bowLine(h, nock);
        V arrowTip = bowArrowTip(d, nock);
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
        appleDisplay.grip.nocked = 1;
        appleDisplay.grip.point = arrowTip;
        appleDisplay.grip.hand = nock;
#endif
        broadhead(nock, arrowTip, p->firstPerson ? .824f : 1.113f, p->fisher ? 0x2195f7 : 0xdf3b32);
        if (p->tension > 0) {
            float pull = p->tension;
            bool ready = pull >= 1;
            Color light = ready ? 0x49fcff : 0xffbd42;
            limb(nock, arrowTip, .004f, (p->firstPerson ? .018f : .037f) * pull, 5, light);
            // Two bright channels pull in from the tips, past the grip.
            for (int i = 0; i < 2; i++) {
                float sign = i ? 1 : -1;
                V end = transform(r->pose + (i ? TIP_UP : TIP_DOWN), (V){0, sign * .682f, -.19f});
                V near = addV(nock, scaleV(addV(end, scaleV(nock, -1)), 1 - pull));
                limb(near, end, p->firstPerson ? .0094f : .017f, .01f, 4, light);
                V pivot = transform(h, (V){0, sign * .383f, .062f});
                limb(pivot, end, .031f * pull, .003f, 5, light);
            }
            if (ready)
                for (int i = 0; i < 7; i++) {
                    float ang = p->elapsed * 6 + i * 2 * PI / 7;
                    V delta = vector(h, (V){.126f * sinf(ang), .087f * cosf(ang), 0});
                    tri(arrowTip, addV(arrowTip, delta), addV(arrowTip, scaleV(d, -.137f)),
                        i % 2 ? 0xf6ffff : 0x65ffff);
                }
        }
    }
    if (p->other) {
        chalky(r);
        drawGear(r, &hopBow, p);
    } else
        drawGear(r, forged ? &rowanBow : &ashBow, p);
    if (!p->guard && !p->other)
#if defined(__APPLE__)
        drawGear(r, closeGear(p) ? &inlay : &roadInlay, p);
#else
        drawGear(r, p->firstPerson ? &inlay : &roadInlay, p);
#endif
    if (p->firstPerson)
        return;
    Joint *q = r->pose + CASE;
    rotateJoint(q, body->pose + CAPE, (V){0}, .033f, 0, -.66f);
    q->pos = transform(body->pose + CAPE, (V){.216f, 1.118f, -.408f});
    shorten(q, 1 - p->fold);
    drawGear(r, &quiver, p);
#if defined(__APPLE__)
    if (p->fineKit && !p->guard && appleDisplay.quality>=2) dfArrowCase(q,p,forged);
#endif
    if (p->fisher && !p->guard)
        drawGear(r, &crest, p);
}

static void staff(Rig *r, const Pose *p, bool forged) {
    Joint *h = r->pose + GRIP, *crystal = r->pose + STONE;
    float t = p->elapsed, energy = p->arms.charge;
    rotateJoint(crystal, h, (V){0}, 0, t * 2.8f + energy * 2.1f, 0);
    crystal->pos = glassPoint(h, p);
#if defined(__APPLE__)
    // The crystal and its orbiting chips use the same socket in the
    // lesson and in combat. Reduce the light as the weapon folds away.
    if (p->attacking && !p->firstPerson && !p->other && p->fold<1) {
        Color glow = p->form==MEND ? 0x76ff90 : p->form==FROST_FAN ? 0x8edbff :
                     p->form==GLOW_RING ? 0xffdf72 : p->form==LULL_SONG ? 0xffafd9 :
                     p->form==STARWEAVE ? 0xe177ee : 0x49ffe8;
        float light = clamp(.12f+.76f*energy+.42f*clamp(1-fabsf(p->age-forms[p->form].contact)*.19f,0,1),0,1);
        float power = light*(1-p->fold);
        V v = crystal->pos;
        dfFXLight(v.x,v.y,v.z,1.24f+1.15f*power,glow,1.22f*power);
        dfFXFlare(v.x,v.y,v.z,.41f+.46f*power,glow,power*.64f);
    }
#endif
    if (p->attacking && p->form == STARWEAVE) {
        pigment(r, GEMSTONE, 0xd56afa);
        pigment(r, WATER, 0xffb3ec);
        pigment(r, GLINT, 0xfff6b2);
        if (!p->firstPerson)
            lightThreads(crystal->pos, p->stars, p->age);
    }
    if (p->form == MEND && p->attacking)
        for (int i = 0; i < 16; i++)
            r->palette[GEMSTONE][i] = shade(0x6cffa3, .63f + i / 22.f);
    if (forged) {
        pigment(r, ASH_GRAIN, 0x215269);
        pigment(r, WRAP, 0x344578);
        pigment(r, HIDE, 0x1e284f);
        pigment(r, ENAMEL, 0x20b3b7);
    }
    if (p->other) {
        homely(r);
        drawGear(r, &wendleStaff, p);
    } else
        drawGear(r, forged ? &floodStaff : &rillStaff, p);
    if (!p->guard && !p->fold && !p->other) {
        if (forged)
            drawGear(r, &tidalRing, p);
        if (closeGear(p))
            drawGear(r, &riverKnot, p);
    }
    for (int i = 0; i < 3; i++) {
        float a = t * 4 + energy * 3 + i * 2 * PI / 3, radius = .163f + energy * .22f;
        V v = transform(crystal, (V){cosf(a) * radius, .044f * sinf(a * 2), sinf(a) * radius});
        float size = (.022f + energy * .061f) * (1 - p->fold);
        taper(v.x, v.y - size, v.z, .001f, size, size, 4,
              p->attacking && p->form == MEND        ? 0x76ff90
              : p->attacking && p->form == FROST_FAN     ? 0xbdf3ff
              : p->attacking && p->form == GLOW_RING ? 0xffe6a0
              : p->attacking && p->form == LULL_SONG ? 0xffd9f0
              : p->attacking && p->form == STARWEAVE ? 0xfe6fb8
                                                     : 0x43fff2);
        taper(v.x, v.y, v.z, size, 0, size, 4, 0xfffeed);
    }
}

// The light edge lingers briefly behind the actual blade. Resample the
// authored movement in actor space, including the turn through contact.
static V lightEdge(const Joint *root, GuardPose a, float distance) {
    return transform(
        root, addV(a.right, (V){distance * sinf(a.yaw) * cosf(a.bend), -distance * sinf(a.bend),
                                distance * cosf(a.yaw) * cosf(a.bend)}));
}
static void trail(const Joint *root, const Joint *blade, const Pose *p, bool sharp) {
    const Technique *move = forms + p->form;
    int gleam = move->contact - (p->form == KESTREL ? 3 : 0);
    if (p->age < gleam || p->age > move->through + 5)
        return;
    if (p->form == RIPOSTE) {
        V at = transform(root, p->arms.right);
        float glow = clamp((p->age - 3) * .33f, 0, 1) * clamp((13 - p->age) * .334f, 0, 1);
        V origin = lightEdge(root, p->arms, .771f);
        V end = lightEdge(root, p->arms, 1.27f + .79f * glow);
        limb(origin, end, .089f * glow, .005f, 6, 0x64efe3);
        limb(addV(at, scaleV(root->y, .042f)), end, .038f * glow, .002f, 4, 0xfffeed);
        return;
    }
    float end = fminf(p->age, move->through + .65f), start = fmaxf(gleam - 1, p->age - 6.f);
    float strength = clamp((move->through + 6 - p->age) * .191f, 0, 1);
    Color bright = sharp || p->form == SUNFALL || p->form == SLIPCUT ? 0x70fff5 : 0xffc14a;
    if (p->form == KESTREL)
        bright = p->dive.crest ? 0x61e6ff : 0xff9154;
    V inner = {0}, rim = {0}, outer = {0}, streak = {0};
    int slices = 9;
#if defined(__APPLE__)
    if (appleDisplay.quality>=2) slices = appleDisplay.quality==3 ? 28 : 18;
#endif
    for (int j = 0; j <= slices; j++) {
        float u = j / (float)slices, age = start + (end - start) * u;
        GuardPose a = sampleStrike(p->form, age);
        bool wheel = p->form == SUNWHEEL;
        if (p->firstPerson) {
            Pose view = *p;
#if defined(__APPLE__)
            view.age = age;
#else
            view.age = (int)(age + .5f);
#endif
            a = closeGrip(&view, a);
        } else if (p->form == KESTREL) {
            // The last part of the wind-up was above the current grip.
            // Let the thread fall into the stroke as the foot lands.
            a.right.y += diveHeight(p->dive, age) - diveHeight(p->dive, p->age);
        } else if (wheel) {
            // Resample each point in the turn's original frame. Reusing
            // the current waist would collapse a full circle to a dot.
            float delta = wheelSpin(age) - wheelSpin(p->age);
            float x = a.right.x, z = a.right.z, c = cosf(delta), s = sinf(delta);
            a.right.x = c * x + s * z;
            a.right.z = c * z - s * x;
            a.yaw += delta;
        }
        float r =
            1.266f +
            sinf(PI * u) *
                (wheel ? .464f : .297f * sinf(PI * clamp((age - move->contact + 1) / 6, 0, 1)));
        float width = sinf(u * PI) * (p->firstPerson ? .149f : .224f) * strength;
        V next = lightEdge(root, a, r - width);
        V edge = lightEdge(root, a, r - width * .34f);
        V top = lightEdge(root, a, r);
        // A shallow fold keeps the light legible when looking along
        // the stroke. The two faces meet on a thin white cutting edge.
        V normal = p->form == SUNFALL ? root->x : root->y;
        V offset = scaleV(normal, -width * (p->firstPerson ? .56f : .772f));
        next = addV(next, offset);
        edge = addV(edge, scaleV(offset, .342f));
        V fine = addV(top, scaleV(offset, -.41f));
        if (j == slices && p->age <= move->through)
            next = edge = top = transform(blade, (V){0, 0, 1.27f});
        if (j) {
            quad(inner, rim, edge, next, bright);
            quad(rim, outer, top, edge, 0xfff8d7);
            if (!p->firstPerson && j*9 < 8*slices && j*9 > slices) {
                V d = scaleV(offset, .109f);
                quad(streak, fine, addV(fine, d), addV(streak, d), bright);
            }
        }
        streak = fine;
        inner = next;
        rim = edge;
        outer = top;
    }
#if defined(__APPLE__)
    if (!p->firstPerson && (p->form==SUNWHEEL || p->form==SUNFALL || p->form==KESTREL || sharp)) {
        dfFXLight(outer.x,outer.y,outer.z,1.31f,bright,.65f*strength);
        dfFXFlare(outer.x,outer.y,outer.z,.29f,bright,.54f*strength);
    }
#endif
}

// A ring of eight bright rivets charges over the bell's crown.
// The head turns blue during the release window, then keeps the
// colour of the note through the downswing and rebound.
static void ringMaul(Rig *r, const Rig *body, const Pose *p) {
    Joint *h = r->pose + GRIP;
    bool toll = p->attacking && p->form == GREAT_TOLL;
    bool azure =
        toll && (p->clearNote || (!p->released && p->age >= NOTE_OPEN && p->age <= NOTE_CLOSE));
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    // Trace both actual palms and the plane of the bell skirt, including
    // the last draw before contact. Number Nine shares the action slot
    // but has a different head and a different reflection test.
    DFGripTrace *trace=&appleDisplay.grip;
    trace->maul=p->other ? 2 : 1;
    trace->support=grip(body,0);
    trace->azure=azure;
    trace->note=toll && p->clearNote;
    if (!p->other) {
        trace->point=transform(h,(V){0,0,.963f});
        trace->skirt=transform(h,(V){0,-.311f,.963f});
        // The model builder seats the bell at an angle on its socket.
        // The lowest quantized point can change during a single strike.
        trace->shoe=trace->point;
        for (int i=0;i<bellMaul.count;++i) {
            const JointPoint *v=bellMaul.points+i;
            V corner=transform(h,(V){v->x/1024.f,v->y/1024.f,v->z/1024.f});
            if (corner.y<trace->shoe.y) trace->shoe=corner;
        }
    }
#endif
    pigment(r, GEMSTONE, azure ? 0xdcffff : 0x59edf7);
    if (azure) {
        pigment(r, GILT, 0x74eafa);
        pigment(r, BLUED, 0x3992dd);
        pigment(r, FACE, 0xbafff4);
    }
    drawGear(r, p->other ? &numberNine : &bellMaul, p);
    if (!p->attacking)
        return;
    if (toll && p->age > RAISE_MAUL && p->age < 32) {
        float t = clamp((p->age - RAISE_MAUL) * .115f, 0, 1) * clamp((32 - p->age) * .35f, 0, 1);
#if defined(__APPLE__)
        if (!p->firstPerson) {
            V bell = transform(h,(V){0,.19f,.88f});
            Color glint = azure ? 0x86ffff : 0xffc448;
            dfFXLight(bell.x,bell.y,bell.z,2.1f,glint,t*.94f);
            dfFXFlare(bell.x,bell.y,bell.z,.72f,glint,.43f*t);
        }
#endif
        for (int i = 0; i < 8; i++) {
            float a = i * .25f * PI + p->age * .113f;
            float x = cosf(a), z = sinf(a);
            V near = transform(h, (V){x * .263f, .18f, .88f + z * .263f});
            V far = transform(
                h, (V){x * (.266f + .098f * t), .22f + t * .142f, .88f + z * (.266f + .098f * t)});
            limb(near, far, .037f * t, 0, 3, azure ? 0x86ffff : 0xffc448);
        }
    }
    // Keep a short two-colour wake behind the actual head. Both views
    // resample on the same clock, including the two ticks before impact.
    int a = toll ? 29 : 12, b = toll ? 34 : 21;
    if (p->age <= a || p->age > b + 3)
        return;
    float start = fmaxf(a, p->age - 3.55f), end = fminf(b, p->age);
    V previous = {0}, rim = {0}, edge = {0};
    for (int i = 0; i <= 8; i++) {
        float u = i * .125f;
        GuardPose pose = sampleStrike(p->form, start + (end - start) * u);
        if (p->firstPerson)
            pose = closeGrip(p, pose);
        float width = (.024f + .217f * sinf(PI * u)) * clamp((b + 3.31f - p->age) * .44f, 0, 1);
        V tip = lightEdge(body->pose + WAIST, pose, 1.16f);
        if (i == 8 && p->age <= b)
            tip = transform(h, (V){0, 0, 1.145f});
        V along = scaleV(vector(body->pose + WAIST, shaft(pose)), -width);
        if (p->firstPerson)
            along = addV(along, toll ? (V){-.77f * width, 0, 0} : (V){0, -.79f * width, 0});
        V inner = addV(tip, along), glow = addV(tip, scaleV(along, .32f));
        if (i) {
            quad(previous, rim, glow, inner, azure ? 0x41d7ee : 0xffab35);
            quad(rim, edge, tip, glow, azure ? 0xd0fffd : 0xffed95);
        }
        previous = inner;
        rim = glow;
        edge = tip;
    }
}

void sunDisk(Joint *shield, const Rig *body, const Pose *p) {
    float open = p->brace;
    rotateJoint(shield, body->pose + WAIST, (V){0}, -.137f + .56f * (1 - open),
                -.13f - 1.07f * (1 - open), .075f);
    if (!p->firstPerson) {
        open *= 1.11f;
        shield->x = scaleV(shield->x, open);
        shield->y = scaleV(shield->y, open);
        shield->z = scaleV(shield->z, open);
    }
    shield->pos = grip(body, 0);
}

// Both fittings bear on the existing grip. Leave the silhouette of the
// sun, the sharpened edge and the two dyed ends of ribbon alone.
void gripFitting(const Joint *h, int fitting) {
    if (fitting == HEAVY_GRIP) {
        V crown = transform(h, (V){0,0,-.185f}), rim = transform(h,(V){0,0,-.272f});
        float w = sqrtf(h->x.x*h->x.x+h->x.y*h->x.y+h->x.z*h->x.z);
        limb(crown,rim,.055f*w,.118f*w,8,0x733f30);
        limb(rim,transform(h,(V){0,0,-.308f}),.127f*w,.114f*w,8,0xffcb58);
        limb(transform(h,(V){0,0,-.308f}),transform(h,(V){0,0,-.348f}),.045f*w,.032f*w,6,0xffe1a1);
        for (int i=-1; i<=1; i+=2) {
            V a = transform(h,(V){i*.17f,0,.155f}), b = transform(h,(V){i*.281f,0,.113f});
            limb(a,b,.047f*w,.052f*w,6,0x984c2e);
            limb(b,transform(h,(V){i*.315f,0,.169f}),.062f*w,.043f*w,6,0xffc85f);
        }
    } else if (fitting == QUICK_GRIP) {
        for (int i=-1; i<=1; i+=2) {
            V a = transform(h,(V){i*.033f,0,-.171f}), b = transform(h,(V){i*.118f,0,-.251f});
            V c = transform(h,(V){i*.086f,0,-.367f}), middle = transform(h,(V){i*.071f,.036f,-.251f});
            V d = transform(h,(V){i*.025f,0,-.25f});
            tri(a,b,middle,0x3cc69b);
            tri(b,c,middle,0x5edbc2);
            tri(a,middle,d,0x256377);
            tri(d,middle,c,0x308586);
            tri(a,d,b,0xffdc82);
            tri(c,b,d,0x62bc88);
        }
    }
}

// A coal for each blow, up the middle of the blade, and the lantern in the pommel.
static void keptLight(const Joint *h, int kept, float t) {
    float w = sqrtf(h->x.x * h->x.x + h->x.y * h->x.y + h->x.z * h->x.z);
    for (int i = 0; i < KEPT_MOST; i++) {
        float z = .33f + .36f * i;
        Color c = i < kept ? blend(0xff9a3c, 0xffe9a0, .5f + .5f * sinf(t * 7 + i)) : 0x2b3044;
        for (int side = -1; side <= 1; side += 2)
            limb(transform(h, (V){0, side * .022f, z}), transform(h, (V){0, side * .022f, z + .2f}), (i < kept ? .021f : .013f) * w, .006f * w, 4, c);
    }
    limb(transform(h, (V){0, 0, -.37f}), transform(h, (V){0, 0, -.315f}), .036f * w, .036f * w, 5, kept ? 0xffd070 : 0xb87a3c);
}

void dressHands(const Rig *body, const Pose *p, bool sharp) {
    Rig r;
    plate(&r, sharp);
    static const Color wound[][3] = {{0xd8433f, 0x3f9a5a, 0xf6ecd2}, {0xf0b42e, 0x6a4430, 0xffe08a}, {0x9f8fd0, 0xc8bce8, 0xeef2ff}};
    if (p->grips) { // Whatever you're holding, it's wound round with something you made
        pigment(&r, WRAP, wound[p->grips - 1][0]);
        pigment(&r, HIDE, wound[p->grips - 1][0]);
        pigment(&r, AMBER, wound[p->grips - 1][1]);
        pigment(&r, GILT, wound[p->grips - 1][2]);
    }
    Joint *h = r.pose + GRIP;
    rotateJoint(h, body->pose + WAIST, (V){0}, p->arms.bend, p->arms.yaw, p->arms.roll);
    h->pos = grip(body, 1);
    if (p->fold > 0 && p->weapon) {
        float size = 1 - p->fold;
        V hand = grip(body, p->weapon != BOW);
        linkLight(hand, p);
        // The blade retracts through the guard. Bow limbs and staff
        // telescope along the upright grip before it closes.
        shorten(h, sqrtf(size));
        if (p->weapon == SWORD || p->weapon == MAUL)
            h->z = scaleV(h->z, sqrtf(size));
        else
            h->y = scaleV(h->y, sqrtf(size));
    }
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    appleDisplay.grip = (DFGripTrace){.hand=h->pos,.age=p->age,.weapon=p->weapon,.first=p->firstPerson,.guard=p->guard};
    if (p->weapon==SWORD && !p->other && !p->longwatch && p->fold<1) {
        // The final section of both ordinary blade meshes in tools/smith.py.
        appleDisplay.grip.blade = 1;
        appleDisplay.grip.point = transform(h,(V){0,0,1.293f});
    }
#endif
    if (p->weapon == SWORD && p->fold < 1) {
        if (p->other) {
            pigment(&r, GEMSTONE, 0xe07aa8);
            pigment(&r, FLETCH, 0xe07aa8);
            drawGear(&r, &bodkin, p);
        } else if (p->longwatch) {
            drawGear(&r, &longwatch, p);
            keptLight(h, p->kept, p->elapsed);
        } else if (closeGear(p))
            drawGear(&r, sharp ? &noonEdge : &morningEdge, p);
        else
            drawGear(&r, sharp ? &noonEdgeField : &morningEdgeField, p);
        if (!p->other && !p->longwatch && p->fitting && p->fold < .95f)
            gripFitting(h,p->fitting);
        if (p->attacking)
            trail(body->pose + WAIST, h, p, sharp);
    } else if (p->weapon == MAUL && p->fold < 1) {
        ringMaul(&r, body, p);
    } else if (p->weapon == STAFF && p->fold < 1)
        staff(&r, p, sharp);
    else if (p->weapon == BOW && p->fold < 1 && !(p->firstPerson && p->guard))
        bow(&r, body, p, sharp);
    if (p->grips && p->weapon && p->fold <= 0) // Two ends of ribbon that wouldn't tuck in
        for (int k = -1; k <= 1; k += 2) {
            V knot = transform(h, p->weapon == SWORD || p->weapon == MAUL ? (V){0, 0, -.2f} : (V){0, -.16f, 0});
            float sway = .05f * sinf(p->elapsed * 2.6f + k);
            V end = {knot.x + .06f * k + sway, knot.y - .17f, knot.z + .05f * k};
            limb(knot, end, .012f, .028f, 4, wound[p->grips - 1][k > 0]);
            limb(end, (V){end.x + .02f * k + sway, end.y - .13f, end.z}, .028f, .008f, 4, wound[p->grips - 1][k > 0]);
        }
#if defined(__APPLE__)
    if (p->guard || (p->guardTransfer>0 && !p->firstPerson)) {
#else
    if (p->guard) {
#endif
        if (p->fisher && p->weapon == BOW)
            plate(&r, sharp);
        Joint *shield = r.pose + BUCKLER;
        sunDisk(shield, body, p);
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
        // Center and radii of the ten-sided rim from tools/smith.py.
        appleDisplay.grip.disk=transform(shield,(V){0,0,.106f});
        appleDisplay.grip.diskX=scaleV(shield->x,.454f);
        appleDisplay.grip.diskY=scaleV(shield->y,.454f);
        appleDisplay.grip.brace=p->brace;
#endif
        if (p->mirror) {
            pigment(&r, GILT, 0xadf8ff);
            pigment(&r, ENAMEL, 0x5359ac);
            pigment(&r, HIDE, 0x223a6d);
            pigment(&r, GEMSTONE, 0xffb839);
            pigment(&r, IVORY, 0x84ffc8);
        }
        drawGear(&r, &sunGuard, p);
        drawGear(&r, p->firstPerson ? &sunDiskBack : &sunDiskRoad, p);
        if (p->parrying) {
            // Light the edge only while a perfect guard can still catch
            // the blow. Each spoke lines up with a point on the sun disk.
            for (int i = 0; i < 10; i++) {
                float a = 2 * PI * i / 10;
                float x = cosf(a), y = sinf(a);
                V rim = transform(shield, (V){.435f * x, .435f * y, .095f});
                V point = transform(shield, (V){.549f * x, .549f * y, .097f});
                limb(rim, point, .035f, 0, 4, i % 2 ? p->mirror ? 0xd19aff : 0xffef94 : 0x74fff2);
            }
        }
    }
}

// Point down, on its own, with the guard at the height of your chin.
void longwatchStanding(V hilt, float turn) {
    Rig r;
    plate(&r, false);
    Joint floor = {hilt, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, *h = r.pose + GRIP;
    rotateJoint(h, &floor, (V){0}, PI / 2, turn, 0);
    h->pos = hilt;
    drawModel(&r, &longwatch);
    keptLight(h, 0, 0);
}
// Standing on its end in an arch, being looked at.
void armOnShow(int k, V at, float turn) {
    Rig r;
    plate(&r, false);
    Joint floor = {at, {1.4f, 0, 0}, {0, 1.4f, 0}, {0, 0, 1.4f}}, *h = r.pose + GRIP;
    bool upright = k == HOPSCOTCH || k == COME_BACK;
    rotateJoint(h, &floor, (V){0}, upright ? 0 : -PI / 2, turn, 0);
    h->pos = at;
    if (k == BODKIN) {
        pigment(&r, GEMSTONE, 0xe07aa8);
        pigment(&r, FLETCH, 0xe07aa8);
        drawModel(&r, &bodkin);
    } else if (k == HOPSCOTCH) {
        chalky(&r);
        for (int i = 0; i < 2; i++) {
            Joint *tip = r.pose + (i ? TIP_UP : TIP_DOWN);
            rotateJoint(tip, h, (V){0, i ? .391f : -.391f, .063f}, 0, 0, 0);
        }
        drawModel(&r, &hopBow);
        limb(transform(r.pose + TIP_UP, (V){0, .682f, -.19f}), transform(r.pose + TIP_DOWN, (V){0, -.682f, -.19f}), .01f, .01f, 3, 0xfff3cd);
    } else if (k == COME_BACK) {
        homely(&r);
        r.pose[STONE] = *h;
        r.pose[STONE].pos = transform(h, (V){0, .98f, 0});
        drawModel(&r, &wendleStaff);
    } else
        drawModel(&r, &numberNine);
}

// The same model and fittings as the one in hand. Lay the flat of
// the blade on the pad so the visitor sees both quillons from above.
void fittingSample(V hand, int fit, bool forged) {
    Rig r;
    plate(&r, forged);
    Joint *h = r.pose+GRIP;
    rootJoint(h,hand,0,1);
    drawModel(&r,forged?&noonEdge:&morningEdge);
    gripFitting(h,fit);
}
