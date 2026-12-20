#include "animal.h"
#include "bestiary.h"

// Eye discs share the skull's bind space. Closing along local Y keeps
// both lower edges attached through every nod and roll.
static void eyelids(Joint *p, float y, float t, float sleepy) {
    Joint lid = p[SKULL];
    float blink = clamp(84 * (sinf(t * 1.39f) - .989f), 0, .94f);
    float closed = fmaxf(blink, .941f * sleepy);
    lid.pos = addV(lid.pos, scaleV(lid.y, closed * y));
    lid.y = scaleV(lid.y, 1 - closed);
    p[LIDS] = lid;
}

// Rotate the outer panel *around the spar*. A roll about the elbow
// alone opens a slit in the membrane. Use the two quantized edge points
// from bestiary.py, including the handedness of the left wing.
void bellwingFold(Joint *tip, const Joint *arm, int side, float angle) {
    V edge = {side * 869 / 1024.f, 1503 / 1024.f, 126 / 1024.f};
    float x = -.14138102f * side, y = -.64511637f, z = -.75089032f;
    float c = cosf(angle), s = side * sinf(angle), d = 1 - c;
    tip->x = vector(arm, (V){c + d * x * x, d * x * y + s * z, d * x * z - s * y});
    tip->y = vector(arm, (V){d * x * y - s * z, c + d * y * y, d * y * z + s * x});
    tip->z = vector(arm, (V){d * x * z + s * y, d * y * z - s * x, c + d * z * z});
    tip->pos = addV(transform(arm, edge), scaleV(vector(tip, edge), -1));
}

static void drawDrake(V origin, float angle, float t, float size, float flight, float call,
                      bool nest) {
    static const Color colors[] = {[HIDE] = 0x22a8ad,  [RIDGE] = 0x20687f,   [BELLY] = 0xffd68d,
                                   [CREST] = 0xffe1a1, [SAFFRON] = 0xffac36, [MEMBRANE] = 0xf57531,
                                   [AMBER] = 0xffad30, [ONYX] = 0x15122b,    [GLINT] = 0xffffff};
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    float stroke = sinf(t * 6.16f), breathe = sinf(t * 2.21f);
    float nap = nest ? clamp(.91f + .974f * sinf(t * .773f + 1.38f), 0, 1) : 0;
    // The bind-space feet start 0.197 above zero. Tuck in until belly
    // and paws meet the quilt, leaving the lantern tail over the rim.
    origin.y += size * (nest ? -.287f : .034f * breathe - .105f * flight * stroke);
    rootJoint(p + BODY, origin, angle, size);
    if (nest) {
        p[BODY].y = scaleV(p[BODY].y, .862f + .024f * breathe);
        call = clamp(7 * (sinf(t * .773f - .824f) - .859f), 0, 1);
    }
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.124, .441},
                .401f * nap - .124f * call + .081f * breathe, .213f * sinf(t * 1.68f) + .393f * nap,
                .089f * sinf(t * 1.87f) + .108f * nap);
    eyelids(p, 1.383f, t, nap);
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.171, .623}, .289f * call, 0, 0);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.344f * j, 1.394, .487}, 0,
                    .19f * j * sinf(t * 3.87f + i), .217f * j * call);
        float swing = nest ? .277f + .021f * breathe
                           : flight * .495f * stroke + (1 - flight) * (.063f * breathe - .23f);
        rotateJoint(p + SAIL0 + i, p + BODY, (V){.211f * j, .896, .149}, 0,
                    j * (nest ? .564f : (1 - flight) * .361f), j * swing);
        float fold = nest ? 1.9f + .057f * nap
                          : .356f * (1 - flight) - flight * .412f * sinf(t * 6.16f - 1.18f);
        bellwingFold(p + TIP0 + i, p + SAIL0 + i, i ? 1 : -1, fold);
        for (int k = 0; k < 2; k++) {
            float tuck = flight * (.622f + k * .252f + .148f * j * sinf(t * 3.42f));
            if (nest)
                tuck = k ? .81f : -.861f;
            rotateJoint(p + LEG0 + i + 2 * k, p + BODY,
                        (V){(.219f + .02f * k) * j, .641, .243f - .572f * k}, tuck, 0,
                        .082f * j * flight);
        }
    }
    const V tail[] = {{0, .67, -.443}, {0, .644, -.881}, {0, .75, -1.237}};
    for (int i = 0; i < 3; i++)
        rotateJoint(p + TENDRIL0 + i, p + (i ? TENDRIL0 + i - 1 : BODY), tail[i],
                    .124f * sinf(t * 3.11f - .61f * i) - .08f * flight,
                    nest ? 1.13f + .05f * sinf(t * 1.96f - i) : .286f * sinf(t * 2.94f - .711f * i),
                    0);
    drawModel(&r, &bellwing);
}

void drake(V origin, float angle, float t, float size, float flight, float call) {
    drawDrake(origin, angle, t, size, flight, call, false);
}

static void drawHare(V origin, float angle, float t, float size, float phase, float hop, bool tame,
                     bool nest) {
    const Color colors[] = {[HIDE] = 0xf7c485,  [RIDGE] = 0x159e9e,   [BELLY] = 0xffe9c7,
                            [CREST] = 0x9b4f2f, [SAFFRON] = 0xffb851, [MEMBRANE] = 0xeb7e70,
                            [AMBER] = 0xffbe36, [ONYX] = 0x231b2e,    [GLINT] = 0xffffff};
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    float k = hop * fabsf(sinf(phase));
    float nap = nest ? clamp(.94f + 1.08f * sinf(t * .887f), 0, 1) : 0;
    origin.y += size * (nest ? -.036f : .234f * k + .007f * sinf(t * 3.76f));
    rootJoint(p + BODY, origin, angle, size);
    if (nest)
        p[BODY].y = scaleV(p[BODY].y, .948f + .027f * sinf(t * 3.4f));
    rotateJoint(p + SKULL, p + BODY, (V){0, .31f, .187f},
                .31f * nap + .135f * sinf(t * 3.261f) - k * .212f, .097f * sinf(t * 4.17f),
                .084f * sinf(t * 2.4f) - .261f * nap);
    eyelids(p, .406f, t, nap);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.096f * j, .45, .211f},
                    -.383f * k - .142f * sinf(t * 4.77f + i) - 1.07f * nap, 0,
                    -.095f * j * (sinf(t * 4.61f + i) + 1) - .476f * j * nap);
        rotateJoint(p + LEG0 + i, p + BODY, (V){.107f * j, .177, .092}, -.451f * k, 0, 0);
        rotateJoint(p + LEG2 + i, p + BODY, (V){.177f * j, .276, -.173}, .693f * k, 0, 0);
    }
    drawModel(&r, &riverHare);
    if (tame)
        drawModel(&r, &hareCollar);
}

void hare(V origin, float angle, float t, float size, float phase, float hop) {
    drawHare(origin, angle, t, size, phase, hop, true, false);
}

void restingFriend(V cushion, float angle, float t, float size, int kind) {
    if (kind == HARE)
        drawHare(cushion, angle, t * .887f, size, 0, 0, true, true);
    else
        drawDrake(cushion, angle, t * .84f, size, 0, 0, true);
}

static void buckle(Rig *r, const Enemy *e, int kind) {
    static const Color palettes[][9] = {
        [HOUND] = {0x4c536e, 0x38354d, 0x262441, 0xffc163, 0x7fc9a4, 0xbd6652, 0xd78438, 0x142433,
                   0x7ffff8},
        [WARDEN] = {0xc97833, 0x66404a, 0xed9146, 0xffdb78, 0xfa7b51, 0xb04339, 0xfac468, 0x2a2942,
                    0x7df8ff},
        [COBBLE] = {0x737e86, 0x4b4a64, 0x344254, 0xe9c766, 0x9eb942, 0x62ac4b, 0xe3864a, 0x1d2841,
                    0xffdb59},
        [LANTERN_MOTH] = {0xe56da7, 0x593466, 0xd74b78, 0xa78bf3, 0x71d8ff, 0xae55d8, 0xfba756,
                          0x31234a, 0xe1ffe4}};
    Color colors[9];
    memcpy(colors, palettes[kind], sizeof colors);
    if (e->toy == BOLT) {
        const Color bronze[] = {0xdb6425, 0xc53b30, 0xffdb7a, 0xffb831, 0x36abd1,
                                0x963653, 0xf6e677, 0x211933, 0x8ffffc};
        memcpy(colors, bronze, sizeof colors);
    } else if (e->toy == PEAL || e->toy == CHIME_KITE) {
        bool left = e->toy == PEAL;
        const Color silk[] = {0xdc7114,
                              0x252750,
                              0xffc461,
                              0xffcb3f,
                              left ? 0xfa4073 : 0x32b9ec,
                              left ? 0x7a285a : 0x353892,
                              0xfbedc8,
                              0x272045,
                              0x93ffef};
        memcpy(colors, silk, sizeof colors);
    }
    if (e->wind) {
        colors[GLINT] = 0xff8058;
        colors[CREST] = 0xf86b39;
    }
    if (e->stun)
        colors[GLINT] = 0xfffbaf;
    if (e->flash)
        for (int i = 0; i < COUNT(colors); i++)
            colors[i] = shade(colors[i], 1 + .119f * e->flash);
    paintRig(r, colors, COUNT(colors));
}

static void dogPose(Rig *r, const Enemy *e, float t, float stride, float raise, float hit) {
    Joint *p = r->pose;
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.196, .539},
                -.43f * raise + .436f * hit + .049f * sinf(t * 3.93f), .086f * sinf(t * 3), 0);
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.108, .892}, .433f * raise + .063f, 0, 0);
    for (int i = 0; i < 4; i++) {
        float j = i % 2 ? 1 : -1, k = i / 2;
        float w = e->walk + (i == 0 || i == 3 ? 0 : PI);
        float bend = .714f * stride * sinf(w);
        float step = stride * fmaxf(0, cosf(w));
        float x = j * (.286f + .024f * k), z = .446f - k * .969f;
        rotateJoint(p + LEG0 + i, p + BODY, (V){x, .887f - .095f * k, z}, bend, 0, 0);
        rotateJoint(p + FOOT0 + i, p + LEG0 + i, (V){x * 1.12f, .466f, z - .066f + .212f * k},
                    -.41f * bend + step * .433f, 0, 0);
        p[FOOT0 + i].pos.y += step * .095f;
    }
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .852, -.581}, -.426f * raise, .284f * sinf(t * 4),
                0);
    rotateJoint(p + TENDRIL1, p + TENDRIL0, (V){0, 1.146, -1.076}, -.373f * stride,
                .325f * sinf(t * 4 - .418f), 0);
    drawEmbers(r, &quarryHound, e->fading, 2);
    if (e->toy == BOLT && !e->fading) {
        V base = transform(p + BODY, (V){0, 1.19f, -.206f});
        V tip = transform(p + BODY, (V){0, 1.78f, -.206f});
        limb(base, tip, .076f, .044f, 6, 0xeeba47);
        float a = t * (e->drive ? 12 : 2.57f);
        for (int s = -1; s <= 1; s += 2) {
            V prev = tip;
            for (int i = 1; i <= 8; i++) {
                float theta = i * PI / 4;
                float off = s * .153f * (1 - cosf(theta));
                V next = addV(
                    tip, vector(p + BODY, (V){cosf(a) * off, .147f * sinf(theta), sinf(a) * off}));
                limb(prev, next, .044f, .044f, 4, 0xffca4a);
                prev = next;
            }
        }
    }
}

static void clockPose(Rig *r, const Enemy *e, float t, float stride, float raise, float hit,
                      float floorY) {
    Joint *p = r->pose;
    rotateJoint(p + SKULL, p + BODY, (V){0, 2.298, 0}, .126f + (e->stun ? .393f : -.291f * raise),
                .126f * sinf(t * 1.716f), 0);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        float swing = j * .526f * stride * sinf(e->walk);
        rotateJoint(p + LEG0 + i, p + BODY, (V){.332f * j, 1.035, 0}, swing, 0, 0);
        rotateJoint(p + FOOT0 + i, p + LEG0 + i, (V){.426f * j, .436, .153},
                    -.731f * swing + .479f * stride * fmaxf(0, j * cosf(e->walk)), 0, 0);
        // The long bronze toes can tip through the floor during a windup.
        Joint *shoe = p + FOOT0 + i;
        float base = transform(shoe, (V){.47f * j, .017f, .13f}).y - .347f * fabsf(shoe->x.y) -
                     .466f * fabsf(shoe->z.y);
        shoe->pos.y += fmaxf(0, floorY - base);
        float weight = (e->pulse || (e->attacks + i + (hit > 0)) % 2 == 0) ? 1 : .114f;
        rotateJoint(p + SAIL0 + i, p + BODY, (V){j * .813f, 2.143f, -.014f},
                    -swing * .51f - weight * (raise * 2.143f + hit * 1.132f), 0, j * .196f * raise);
        rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){j * 1.098f, 1.623f, .053f},
                    -.097f + .38f * weight * (raise - hit), -.132f * j, -.218f * j * hit);
    }
    drawEmbers(r, &brassFrame, e->fading, 3.56f);
    drawEmbers(r, &brassHands, e->fading, 3.56f);
}

void opponent(const Enemy *e, int kind, V pos, float t) {
    if (kind == CROWN_ROOK) {
        rook(e, pos, t);
        return;
    }
    if (kind == BRASS_OWL) {
        coach(e, pos, t);
        return;
    }
    Rig r;
    buckle(&r, e, kind);
    Joint *p = r.pose;
    float stride = clamp(e->speed / species[kind].speed, 0, 1);
    float w = (float)e->wind / (e->windLength ? e->windLength
                                : e->pulse    ? 72
                                              : species[kind].windup);
    float raise = e->wind ? clamp(1.74f * (1 - w), 0, 1) * clamp(w * 6.72f, 0, 1) : 0;
    int rest = e->pulse ? 83 : species[kind].rest;
    float hit = e->state == RECOVER ? clamp(1 - (rest - e->wait) / 16.f, 0, 1) : 0;
    float still = e->fading ? clamp((STILL_TICKS - e->fading) * .083f, 0, 1) : 0;
    stride *= 1 - still;
    if (still) {
        // Crouch into the first step back, then lift the face into the light.
        hit = .58f * sinf(PI * still);
        raise = .53f * still * still;
        pos.y += (kind == WARDEN ? .087f : .252f) * sinf(PI * still);
    }
    pos.y += .043f * stride * fabsf(sinf(e->walk));
    if (kind == LANTERN_MOTH)
        pos.y += .146f * sinf(t * 3);
    if (kind == COBBLE)
        pos.y += .313f * raise + .21f * stride * fabsf(sinf(e->walk));
    Joint base;
    rootJoint(&base, pos, e->yaw, 1);
    float impact = .089f * hit - e->flash * .009f;
    rotateJoint(p + BODY, &base, (V){0, kind == WARDEN ? 1.435f : .731f, 0}, impact, 0,
                e->stun ? .149f * sinf(t * 9) : .035f * sinf(t * 4));
    if (kind == HOUND)
        dogPose(&r, e, t, stride, raise, hit);
    else if (kind == WARDEN)
        clockPose(&r, e, t, stride, raise, hit, pos.y);
    else if (kind == COBBLE) {
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            rotateJoint(p + LEG0 + i, p + BODY, (V){.26f * j, .239f, 0},
                        .54f * j * sinf(e->walk) * stride, 0, 0);
            rotateJoint(p + SAIL0 + i, p + BODY, (V){.61f * j, .917f, .014f}, -hit * 1.31f, 0,
                        j * 1.97f * raise);
        }
        drawEmbers(&r, &millImp, e->fading, 1.91f);
    } else {
        rotateJoint(p + SKULL, p + BODY, (V){0, 1.343f, 0}, -.384f * raise, 0, 0);
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            rotateJoint(p + SAIL0 + i, p + BODY, (V){.11f * j, 1.296f, .021f}, 0,
                        j * (.413f + .786f * sinf(t * 10.56f)), j * .181f * raise);
        }
        drawEmbers(&r, &glassWings, e->fading, 2.2f);
        if (!e->fading && (e->toy == PEAL || e->toy == CHIME_KITE))
            for (int i = 0; i < 2; i++) {
                float side = i ? 1 : -1;
                V prev = transform(p + SAIL0 + i, (V){side * .312f, .935f, 0});
                for (int j = 0; j < 5; j++) {
                    V next =
                        transform(p + SAIL0 + i,
                                  (V){side * (.39f + .079f * j + .156f * sinf(t * 6 - .86f * j)),
                                      .871f - .13f * j, -.154f * j - .08f});
                    limb(prev, next, .069f, .055f, 3,
                         j % 2            ? 0xffdc67
                         : e->toy == PEAL ? 0xff7263
                                          : 0x61e5fa);
                    prev = next;
                }
            }
    }
}
// The hind and front knees fold in opposite directions. The planted
// diagonal pair travels backwards while the free pair tucks and reaches.
HartSpring hartSpring(const Game *g) {
    float tuck = clamp(g->y * 1.85f, 0, 1);
    float arc = tuck * clamp(g->vy / 6, -1, 1);
    return (HartSpring){tuck, arc, sinf(PI * g->gait.landing / 12)};
}

float hartLift(float t, float phase, float speed, HartSpring spring) {
    float rise = .012f * sinf(t * 2.14f) + speed * (.098f * cosf(2 * phase) - .048f);
    return rise * (1 - spring.tuck) - .104f * spring.land;
}

void sunhart(V origin, float angle, float t, float phase, float speed, float size, int post,
             float graze, Point grade, HartSpring spring) {
    static const Color fur[] = {0xcf7137, 0x158b95, 0xffebbd, 0xffc348, 0xffbb39,
                                0x66343b, 0xf2a03e, 0x291f35, 0xffffe9};
    Rig r;
    static const Color snow[] = {0xe1edf7,0x086476,0xfff1d5,0xffb441,0xe64762,
                                 0xb55a2c,0x19c2cb,0x262349,0xffffff};
    paintRig(&r, post==WEDDING_POST ? snow : fur, COUNT(fur));
    Joint *p = r.pose;
    float lift = hartLift(t, phase, speed, spring);
    grade.x *= 1 - spring.tuck;
    grade.z = grade.z * (1 - spring.tuck) + .248f * spring.arc;
    origin.y += size * lift;
    Joint groundPose;
    rootJoint(&groundPose, origin, angle, size);
    // Pitch the spine about the hips. The legs plant vertically from
    // the rotated sockets so the lower limbs still fold under gravity.
    rotateJoint(p + BODY, &groundPose, (V){0, 1.05f, 0}, -atanf(grade.z), 0, atanf(grade.x));
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.732, .81},
                .076f * sinf(t * 1.76f) + .176f * speed * sinf(phase * 2) + graze * .427f,
                .139f * sinf(t * 2.573f) * (1 - speed), .049f * sinf(t * 1.5f));
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){j * .447f, 2.381f, .732f},
                    .389f * sinf(phase * 2 - .56f) * speed, 0, j * .18f * sinf(t * 3.16f));
    }
    for (int i = 0; i < 4; i++) {
        int back = i / 2;
        float j = i % 2 ? 1 : -1, x = (.227f + .021f * back) * j, z = .491f - 1.05f * back;
        float ph = phase + (i == 0 || i == 3 ? 0 : PI) + back * .24f;
        float ahead = .578f * speed * sinf(ph);
        float step = .256f * speed * fmaxf(0, cosf(ph));
        // The front legs gather first and reach for the ground ahead of
        // the hind hooves. Do not freeze a gallop frame in the air.
        float fold = clamp(spring.tuck + (back ? -.44f : .51f) * spring.arc, 0, 1);
        float reach = (back ? -.348f : .341f) * (1 - fold);
        ahead += spring.tuck * (reach - .24f * spring.arc + j * .052f - ahead);
        step += spring.tuck * (.066f + .429f * fold - step);
        float knee = back ? .128f : -.056f;
        float a = dist(.57f, knee), b = dist(.48f, knee);
        float hipY = (transform(p + BODY, (V){x, 1.05f, z}).y - origin.y) / size;
        float rise = grade.x * x + grade.z * (z + ahead);
        float length = clamp(dist(hipY + lift - rise - step, ahead), .32f, a + b - .001f);
        float footAngle = atan2f(ahead, hipY + lift - rise - step);
        float sign = back ? 1 : -1;
        float hip =
            atan2f(knee, .57f) - footAngle -
            sign * acosf(clamp((a * a + length * length - b * b) / (2 * a * length), -1, 1));
        float ankle =
            atan2f(-knee, .48f) - footAngle +
            sign * acosf(clamp((b * b + length * length - a * a) / (2 * b * length), -1, 1));
        Joint socket = groundPose;
        socket.pos.y += size * (hipY - 1.05f);
        rotateJoint(p + LEG0 + i, &socket, (V){x, 1.05f, z}, hip, 0, 0);
        rotateJoint(p + FOOT0 + i, p + LEG0 + i, (V){x, .48f, z + knee}, ankle - hip, 0, 0);
        Joint *hoof = p + FOOT0 + i;
        float base = transform(hoof, (V){x, 0, z + .039f}).y - fabsf(hoof->z.y) * .141f;
        float toe = cosf(ankle) * (.039f - knee) - sinf(ankle) * .48f;
        float footZ = z + knee * cosf(hip) + .57f * sinf(-hip) + toe;
        hoof->pos.y += fmaxf(0, origin.y + size * (grade.x * x + grade.z * footZ - lift) - base);
    }
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, 1.188, -.762},
                .123f * sinf(t * 5.1f) + .471f * speed, .29f * sinf(t * 2.77f), 0);
    drawModel(&r, &sunhartModel);
    if (post == HILL_BLANKET) {
        pigment(&r,RIDGE,0xdb4977);
        pigment(&r,SAFFRON,0xffcd66);
        drawModel(&r,&roseWool);
    }
    if (post)
        drawModel(&r, post==WEDDING_POST ? &bridalBells : &postBags);
}

void hillSheep(V origin, float angle, float t, float phase, float pace, float size, Point grade,
               int id, float pink) {
    Color wool[] = {0xffefc7, 0x238789, 0xe4c495, 0xffcb47, 0xda8278,
                    0x55404c, 0xffce69, 0x19162a, 0xffffff};
    if(id>=0) {
        wool[HIDE] -= ((unsigned)(pink*132) << 8) + (unsigned)(pink*38);
        wool[RIDGE] = gannetEwes[id].ribbon;
        wool[BELLY] = 0xefa97b;
    }
    Rig r;
    paintRig(&r,wool,COUNT(wool));
    Joint *p=r.pose;
    float look=.146f*sinf(t*3.1f)+.611f*fmaxf(0,sinf(t*1.64f))*(1-pace);
    origin.y+=size*(.012f+.058f*pace*fabsf(sinf(phase)));
    Joint bed;
    rootJoint(&bed,origin,angle,size);
    rotateJoint(p+BODY,&bed,(V){0,.46f,0},-atanf(grade.z),0,atanf(grade.x));
    rotateJoint(p+SKULL,p+BODY,(V){0,.653,.285},look,.24f*sinf(t*2.39f),
                .053f*sinf(t*3.7f));
    for(int i=0;i<4;i++) {
        float k = i%2 ? 1:-1;
        rotateJoint(p+LEG0+i,p+BODY,(V){.154f*k,.322f,.229f-.473f*(i/2)},
                    (i==0||i==3?1:-1)*.92f*sqrtf(pace)*sinf(phase),0,0);
    }
    drawModel(&r,&cloudLamb);
    if(id>=0) drawModel(&r,&hillHorns);
}

void wildModel(int kind, V origin, float angle, float t, float phase, float pace, float size,
               Point grade) {
    if (kind >= BARLEY_GOOSE) {
        valleyAnimal(kind,origin,angle,t,phase,pace,size,grade,0,0);
        return;
    }
    if (kind == MEADOW_HARE) {
        drawHare(origin, angle, t, size, phase, fminf(pace * 1.68f, 1), false, false);
        return;
    }
    if (kind == WIND_FAWN) {
        sunhart(origin, angle, t, phase, pace, size, false, .72f + .69f * sinf(t * 1.86f),
                grade, (HartSpring){0});
        return;
    }
    if (kind == FOLD_LAMB) {
        hillSheep(origin,angle,t,phase,pace,size,grade,-1,0);
    } else {
        static const Color wing[] = {0x2ebbd4, 0x245aa8, 0xfffcd1, 0x7bf7f1, 0xf69323,
                                     0x245886, 0xed9145, 0x14243d, 0xffffff};
        Rig r;
        paintRig(&r, wing, COUNT(wing));
        Joint *p = r.pose;
        float flap = t * (11.65f);
        origin.y += .091f * size * sinf(t * 4.184f);
        rootJoint(p + BODY, origin, angle, size);
        rotateJoint(p + SKULL, p + BODY, (V){0, .1, .132}, .151f * sinf(t * 3.6f),
                    .235f * sinf(t * 2.7f), .097f * sinf(t * 6));
        for (int i = 0; i < 2; i++) {
            float k = i ? 1 : -1;
            rotateJoint(p + SAIL0 + i, p + BODY, (V){k * .139f, .1, 0}, 0, 0,
                        k * .746f * sinf(flap));
            rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){k * .548f, .1, 0}, 0, 0,
                        k * .451f * sinf(flap - 1.14f));
        }
        rotateJoint(p + TENDRIL0, p + BODY, (V){0, 0, -.218f}, -.213f + .186f * sinf(t * 3.34f),
                    .083f * sinf(t * 4.17f), 0);
        drawModel(&r, &riverKite);
    }
}

void fireTern(V foot, const FlightPath *f, float t) {
    static const Color colors[] = {[HIDE] = 0xeb5628,  [RIDGE] = 0x8b2639,   [BELLY] = 0xffebbb,
                                   [CREST] = 0xffac16, [SAFFRON] = 0xffde42, [MEMBRANE] = 0x296f83,
                                   [AMBER] = 0xff7830, [ONYX] = 0x261e3e,    [GLINT] = 0xfff9e1};
    float lift = f->call > 38 && f->call < 80 ? sinf((f->call - 38) * PI / 42) : 0;
    float open = fmaxf(f->spread, .86f * lift);
    float strike = f->call >= 19 && f->call < 43 ? sinf((f->call - 19) * PI / 24) : 0;
    float bob = cosf(2.74f * t);
    Rig r;
    Joint *j = r.pose;
    paintRig(&r, colors, COUNT(colors));
    foot.y += .054f * f->spread * cosf(f->beat);
    rootJoint(j + BODY, foot, f->yaw, 1.14f);
    rotateJoint(j + BODY, j + BODY, (V){0, .244f, .01f}, -.032f * bob - .131f * f->spread, 0,
                -f->bank);
    rotateJoint(j + SKULL, j + BODY, (V){0, .289f, .141f}, .087f * bob + .74f * strike,
                .26f * (1 - open) * sinf(3.17f * t), .11f * (1 - open) * sinf(t * 1.57f));
    rotateJoint(j + JAW, j + SKULL, (V){0, .371f, .301f}, f->call > 10 && f->call < 27 ? .364f : 0,
                0, 0);
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1, fold = 1 - open;
        rotateJoint(j + LEG0 + i, j + BODY, (V){s * .073f, .148f, .051f}, .9f * f->spread, 0, 0);
        rotateJoint(j + TENDRIL0 + i, j + BODY, (V){s * .059f, .347f, -.283f},
                    .14f * bob - .29f * fold, s * (.027f + .128f * open), .12f * s * fold);
        rotateJoint(j + SAIL0 + i, j + BODY, (V){.127f * s, .331f, .086f}, 0, s * 1.15f * fold,
                    s * ((.55f * lift + .4f * lift * sinf(f->beat)) +
                         .795f * f->spread * sinf(f->beat) - .35f * fold));
        rotateJoint(j + TIP0 + i, j + SAIL0 + i, (V){.401f * s, .366f, .107f}, 0, .216f * s * fold,
                    s * (.38f * open * sinf(f->beat - 1.19f) - .11f * fold));
    }
    drawModel(&r, &brassTern);
    if (f->spread > .02f || (f->call > 18 && f->call < 39)) {
        V flame = transform(j + SKULL, (V){0, .34, .494});
        taper(flame.x, flame.y - .065f, flame.z, .027f, .068f, .094f, 5, 0xffae36);
        taper(flame.x, flame.y + .024f, flame.z, .071f, .008f, .077f, 5, 0xfffb92);
    }
}
