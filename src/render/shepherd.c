#include "rig.h"
#include "interface.h"
#include "animal.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#include "DFShepherd.h"
#endif

static SkyPose nest(int perch, float t) {
    const Site *s = sites + perch;
    return (SkyPose){.x = s->x,
                     .z = s->z,
                     .y = ground(s->x, s->z) + 1.23f + .037f * sinf(t * 2.4f),
                     .fold = 1,
                     .yaw = perch == LOW_CALL ? .576f : -1.697f};
}

static float smooth(float f) {
    f = clamp(f, 0, 1);
    return f * f * (3 - 2 * f);
}

static V foot(int id) {
    float x = sites[id].x, z = sites[id].z;
    return (V){x, ground(x, z), z};
}
static void wingFrame(V aim, float angle, float range, float up, float bias) {
    eye = (V){aim.x - range * sinf(angle), aim.y + up, aim.z - range * cosf(angle)};
    eye.y = fmaxf(eye.y, ground(eye.x, eye.z) + .46f);
    yaw = remainderf(angle, 2 * PI);
    pitch = atan2f(eye.y - aim.y, range) + bias;
}

void wingCamera(const Game *g) {
    const HighWind *w = &g->wind;
    if (g->page == WIND_TALE) {
        int id = g->inspected;
        V aim = foot(id);
        if (id == GILT_KID) {
            aim.y += .489f;
            wingFrame(aim, -.587f, 2.84f, .569f, .151f);
        } else if (id == ROPE_DRUM) {
            aim.y += .518f;
            wingFrame(aim, 2.462f, 3.516f, 1.371f, .195f);
        } else if (g->p.sail & WING_CALL) {
            SkyPose p = nest(id, w->tick * DT);
            aim.x += sinf(p.yaw) * 1.62f;
            aim.z += cosf(p.yaw) * 1.62f;
            aim.y += 1.466f;
            wingFrame(aim, p.yaw + 2.164f, 6.284f, 1.064f, .149f);
        } else {
            aim.y += .504f;
            wingFrame(aim, 2.7f, 4.37f, 1.87f, .185f);
        }
        return;
    }
    SkyPose p = wingPath(w->voyage, renderTravel(w->tick));
    bool kid = w->voyage == SKY_RESCUE;
    float t = renderTravel(w->tick) / (float)(kid ? RESCUE_TICKS : CROSS_TICKS), air = sinf(t * PI);
    float turn =
        kid ? 2.041f - 2.913f * smooth((t - .23f) * 1.4f)
            : .976f * (1 - smooth(t * 3)) + .52f * sinf(t * PI * 2) - .46f * smooth((t - .75f) * 5);
    float arm = kid ? 8.37f + 2.46f * air : 9.648f + 2.89f * air;
    float slope =
        kid ? .32f + .143f * air : .16f + .253f * air + (w->voyage == SKY_DOWN ? .151f * air : 0);
    float vertical = clamp(slope + w->tilt, .01f, 1.18f);
    V aim = {p.x, p.y + .83f, p.z};
    wingFrame(aim, p.yaw + w->glance + turn, arm * cosf(vertical), arm * sinf(vertical), -.046f);
}

enum { COPPER = 0xee763d, GLOSS = 0xffdc69, ROSEWOOD = 0x78364a, SLATE = 0x25334e };

static void spool(void) {
    V o = foot(ROPE_DRUM);
    box3(o.x, o.y - .36f, o.z, .763f, .524f, .534f, SLATE);
    limb(addV(o, (V){-.7f, .657f, 0}), addV(o, (V){.7f, .657f, 0}), .397f, .397f, 12, ROSEWOOD);
    for (int k = -3; k <= 3; k++) {
        float dx = k * .107f;
        limb(addV(o, (V){dx - .042f, .657f, 0}), addV(o, (V){dx + .042f, .657f, 0}), .423f, .426f,
             9, k % 2 ? COPPER : GLOSS);
    }
    for (int s = -1; s <= 1; s += 2) {
        V wall = addV(o, (V){s * .43f, .657f, 0});
        limb(wall, addV(wall, (V){s * .104f, 0, 0}), .516f, .497f, 10, COPPER);
        limb(addV(o, (V){s * .56f, 0, 0}), addV(wall, (V){s * .14f, .176f, 0}), .22f, .147f, 4,
             SLATE);
    }
    V crank = addV(o, (V){.805f, .65f, 0}), arm = addV(crank, (V){0, .448f, .238f});
    limb(addV(o, (V){.598f, .65f, 0}), crank, .093f, .091f, 5, GLOSS);
    limb(crank, arm, .086f, .065f, 4, ROSEWOOD);
    limb(arm, addV(arm, (V){.268f, 0, 0}), .086f, .091f, 5, GLOSS);
    contact(FIELD, o.x, o.z, 1.02f, .79f, 157);
}

static void tether(const Game *g, float t) {
    V drum = foot(ROPE_DRUM), kid = foot(GILT_KID), prev = {0};
    bool loose = g->wind.carry;
    drum.y += .68f;
    drum.z -= .414f;
    kid.x -= .164f;
    kid.z -= .237f;
    for (int i = 0; i <= 33; i++) {
        float f = i / 33.f;
        V v = {drum.x + f * (kid.x - drum.x), 0, drum.z + f * (kid.z - drum.z)};
        v.y = fmaxf(ground(v.x, v.z) + .119f, drum.y - i * .236f);
        if (i)
            limb(prev, v, .031f, .031f, 4, i % 3 ? COPPER : GLOSS);
        if (i % 4 == 1 && i < 33) {
            V top = addV(v, (V){0, .41f + sinf(t * 3 + i) * .041f, 0});
            limb(v, top, .019f, .011f, 3, SLATE);
            tri(top, addV(top, (V){.384f, -.081f, -.194f}), addV(top, (V){0, -.206f, 0}), GLOSS);
        }
        prev = v;
    }
    for (int i = 0; i < 2; i++) {
        V toe = addV(kid, (V){0, .12f + .064f * i, 0});
        limb(toe, addV(toe, (V){0, .045f, 0}), .108f, .112f, 6, GLOSS);
    }
    if (!loose || g->page != PLAY)
        return;
    V here = {g->p.x, ground(g->p.x, g->p.z) + g->y + .946f + (g->p.riding ? .96f : 0), g->p.z};
    Joint player;
    rootJoint(&player, here, g->face, 1);
    for (int k = 0; k <= 12; k++) {
        float a = k * PI / 6;
        V v = transform(&player,
                        (V){.39f + .074f * sinf(a), .27f * cosf(a) - .14f, .27f * sinf(a) + .184f});
        if (k)
            limb(prev, v, .034f, .034f, 3, k % 3 ? COPPER : GLOSS);
        prev = v;
    }
}

static void quills(int id, float t) {
    V o = foot(id);
#if defined(DF_IOS_PORT)
    dfPerchQuills(o,t,id==HIGH_CALL);
#else
    for (int i = 0; i < 9; i++) {
        float a = i * 2 * PI / 9;
        V start = addV(o, (V){1.23f * sinf(a), 0, 1.23f * cosf(a)});
        start.y = ground(start.x, start.z);
        float h = (i % 3 ? .86f : 1.42f) + .09f * sinf(i + t * 2.11f);
        V mid = addV(start, (V){.22f * sinf(a), h * .54f, .22f * cosf(a)});
        V end = addV(start, (V){.58f * sinf(a), h, .58f * cosf(a)});
        V edge = {.177f * cosf(a), 0, -.177f * sinf(a)};
        limb(start, end, .034f, 0, 3, ROSEWOOD);
        tri(start, addV(mid, edge), end, GLOSS);
        tri(start, addV(mid, scaleV(edge, -1)), end, COPPER);
    }
#endif
}

static void young(V v, float angle, float t, bool carried) {
    Point grade = {0};
    if (!carried) {
        grade = footing(FIELD, v.x, v.z, angle, .632f);
        contact(FIELD, v.x, v.z, .46f, .377f, 181);
    }
    valleyAnimal(FLINT_IBEX, v, angle, t, 0, 0, .632f, grade, 0,
                 clamp(.45f + .6f * sinf(t * 2.5f), 0, 1));
    stats.actors++;
}

static void backRide(const Game *g, SkyPose p, Joint *j, float t) {
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    appleDisplay.flight.type=3;
    appleDisplay.flight.shepherd=p;
#endif
    if (g->wind.voyage != SKY_RESCUE) {
        skyRider(g, j);
        stats.actors++;
        return;
    }
    V kid = foot(GILT_KID), back = transform(j, (V){0, .637f, .091f});
    float climb = smooth((renderTravel(g->wind.tick) - 61) / 34.f);
    V at = addV(scaleV(kid, 1 - climb), scaleV(back, climb));
    at.y += .63f * sinf(climb * PI);
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
    appleDisplay.flight.seat=at;
#endif
    young(at, .98f + (p.yaw - .98f) * climb, t, climb > .005f);
}

void shepherdHollow(const Game *g) {
    bool ride = g->page == SKY_LIFT, talk = g->page == WIND_TALE, freeKid = g->p.sail & CUT_LOOSE;
    float t = (renderTick(g) + (talk ? renderTravel(g->wind.tick) : 0)) * DT;
    if (!ride) {
        V low = foot(LOW_CALL), high = foot(HIGH_CALL), drum = foot(ROPE_DRUM),
          kid = foot(GILT_KID);
        if (dist(eye.x - low.x, eye.z - low.z) < 53 && inView(low.x, low.z, 2.8f)) {
            quills(LOW_CALL, t);
            if (freeKid) {
                V v = addV(low, (V){1.893f, 0, .41f});
                v.y = ground(v.x, v.z);
                young(v, -.48f, t, false);
            }
        }
        if ((g->p.sail & WING_CALL) && dist(eye.x - high.x, eye.z - high.z) < 54 &&
            inView(high.x, high.z, 2.8f))
            quills(HIGH_CALL, t);
        if (dist(eye.x - drum.x, eye.z - drum.z) < 49 && inView(drum.x, drum.z, 1.875f))
            spool();
        if (!freeKid && dist(eye.x - 301, eye.z + 87) < 57) {
            if (inView(301, -87, 18))
                tether(g, t);
            if (inView(kid.x, kid.z, 1.23f))
                young(kid, .98f, t, false);
        }
    }
    bool called = talk && g->inspected >= LOW_CALL && (g->p.sail & WING_CALL);
    SkyPose p = ride ? wingPath(g->wind.voyage, renderTravel(g->wind.tick))
                     : called ? nest(g->inspected, t) : skyPose(g);
    float range = dist(p.x - eye.x, p.z - eye.z);
    if (!ride && !called && (range > 73 || !inView(p.x, p.z, 8)))
        return;
    Joint j;
#if defined(DF_IOS_PORT)
    if (!dfSailback(g,p,t,range,&j))
#endif
        j = sailback(p, t, range > 24);
    float alt = p.y - ground(p.x, p.z);
    float strength = clamp(171 - 5.2f * alt, 0, 155);
    if (strength > 0) {
        contact(FIELD, p.x, p.z, 1.36f, 1.53f, strength);
        for (int s = -1; s <= 1; s += 2) {
            V wing = transform(&j, (V){s * (2.217f - p.fold), 0, -.47f});
            contact(FIELD, wing.x, wing.z, 1.72f - .83f * p.fold, 1.32f, .76f * strength);
        }
    }
    if (ride)
        backRide(g, p, &j, t);
}

void herdPanel(const Game *g) {
    const HighWind *w = &g->wind;
    if (g->page == PLAY) {
        int ticks = VEER_TICKS - w->race;
        bool autoHold = !g->opt.mode || w->missed >= 2;
        bool alert = ticks > 0 && ticks <= SWEEP_TICKS;
        Color col = w->pulse || w->brace || autoHold ? TEAL : alert ? RUST : GOLD;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            const char *message=w->pulse ? "You kept the loop!" :
                                g->target==GILT_KID ? "Undo it before the next gust" :
                                autoHold ? "Stay on the rope. Grip is steady." :
                                !alert ? "Hold Guard to brace for the gust" :
                                w->brace ? "Keep holding Guard!" : "Wings falling! Hold Guard!";
            dfGustWarning(message,col,w->race,autoHold ? 0 : VEER_TICKS);
            return;
        }
#endif
        int top = alert || w->pulse ? 313 : 54;
        rect(199, top, 428, 38, INK, 222);
        const char *msg = w->pulse                ? "You kept the loop!"
                          : g->target == GILT_KID ? "Undo it before the next gust"
                          : alert && !autoHold
                              ? (w->brace ? "L1   Hold tight!" : "Hold L1   /   Wings falling!")
                          : autoHold ? "Stay on the rope. Grip is steady."
                                     : "L1   Brace for the gust";
        label(210, top + 5, 0, col, "%s", msg);
        if (!autoHold) {
            rect(207, top + 31, 410, 3, SLATE, 255);
            rect(207, top + 31, 410 * clamp(w->race / (float)VEER_TICKS, 0, 1), 3, col, 255);
        }
        return;
    }
    if (g->page == SKY_LIFT) {
        bool kid = w->voyage == SKY_RESCUE;
        if (w->tick < 131) {
            rect(130, 21, 380, 36, INK, 202);
            label(-320, 27, 0, GOLD, "%s",
                  kid                   ? "The smallest passenger"
                  : w->voyage == SKY_UP ? "Above the Laurel Stair"
                                        : "Down to the birches");
        }
#if defined(DF_IOS_PORT)
        if (TOUCH_UI) {
            dfSailbackControls(g);
            return;
        }
#endif
        if (w->tick < 90 || w->glance || w->tilt) {
            rect(114, 425, 412, 38, INK, 192);
            label(-320, 432, 0, CREAM, "Look around    Up   Center    B   Land");
        }
        return;
    }
    const Save *p = &g->p;
    int id = g->inspected;
    const char *name = sites[id].name, *action = NULL, *story;
    if (id == LOW_CALL && (p->sail & WING_CALL))
        name = "The low perch";
    bool flight = id >= LOW_CALL && (p->sail & WING_CALL);
    if (id == GILT_KID) {
        name = "A flint kid";
        story = p->sail & FOUND_REEL
                    ? "The kite line! Each time the kid pulls, the wire draws tighter. I'll bring "
                      "it a whole loop of slack from the drum."
                    : "Wire bites into a tiny hoof. A sailback dives at it again and again. Where "
                      "does the line go? I need to loosen it at the other end.";
    } else if (id == ROPE_DRUM) {
        if (p->sail & HEARD_KID) {
            action = "Take loop";
            story = w->missed >= 2 || !g->opt.mode
                        ? "The sailback lets you near. Carry the loop along the copper rope. Press "
                          "A beside the kid to set it free."
                        : "Take a loop and follow the rope. Hold L1 when the wings drop. Press A "
                          "beside the kid to undo the snare.";
        } else
            story = "Wind it once and the grass shakes thirty paces away. A cry. Then a shadow "
                    "like a great golden kite sweeps past.";
    } else if (flight) {
        if (id == LOW_CALL && w->first) {
            name = "The Shadow Shepherd";
            story = "One low note. Two high. The kid bleats it back. You whistle. A wing dips for "
                    "you, too! Both perches are on your map.";
        } else
            story = id == LOW_CALL
                        ? "The kid knows me now. He makes a terrible fuss when I get the tune "
                          "wrong. The dragon always comes anyway."
                        : "A scent like wet wool and honey. From here I can see every turn of the "
                          "road. The shepherd can take me straight to the birches.";
        action = id == LOW_CALL ? "Fly to the Watch" : "Fly down";
    } else
        story = "The quills are longer than my arm. Something has been sleeping here with a whole "
                "herd of little goats.";
#if defined(DF_IOS_PORT)
    if (TOUCH_UI) {
        dfPerchCard(g,name,story,action,flight);
        return;
    }
#endif
    panel(23, 288, 594, 173);
    icon(41, 300, 27, I_PAW, GOLD);
    label(79, 295, 1, GOLD, "%s", name);
    paragraph(story, 44, 342, 554, CREAM);
    if (action)
        label(44, 425, 0, TEAL, "A   %s", action);
    if (!flight && sailKnown(p) && p->tracked != Q_WINGS)
        label(action ? 263 : 44, 425, 0, TEAL, "Y   Track");
    if (flight && w->first)
        label(300, 425, 0, GOLD, p->xp == MAX_XP ? "XP full" : "+40 XP");
    label(475, 425, 0, CREAM, action ? "B   Stay" : "A   Close");
}
