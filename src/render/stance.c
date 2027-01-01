#include "humanoid.h"
#include "manners.h"
#ifdef DF_IOS_PORT
#include "DFStride.h"
#include "DFSeat.h"
#endif

// All targets are local to the pelvis. Straight limbs point down in the
// author's bind pose. The bend plane follows a chosen direction (the pole).
static float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static V cross(V a, V b) {
    return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
// Residents have different breadth and height. Transposing the basis
// would lose scale when a hand reaches from the chest to the face.
V localVector(const Joint *basis, V v) {
    V a = cross(basis->y, basis->z);
    V b = cross(basis->z, basis->x);
    V c = cross(basis->x, basis->y);
    return scaleV((V){dot(a, v), dot(b, v), dot(c, v)}, 1 / dot(a, basis->x));
}

static V minus(V a, V b) {
    return (V){a.x - b.x, a.y - b.y, a.z - b.z};
}
static V unit(V v) {
    return scaleV(v, 1.f / sqrtf(fmaxf(dot(v, v), .0000001f)));
}

static void segment(Joint *j, const Joint *base, V hinge, V at, V end, V x) {
    V y = unit(minus(at, end));
    j->x = vector(base, x);
    j->y = vector(base, y);
    j->z = vector(base, cross(x, y));
    j->pos = minus(transform(base, at), vector(j, hinge));
}

void twoBones(Joint *upper, Joint *lower, const Joint *base, V hinge, V mid, V target, V pole,
              float length) {
    V line = minus(target, hinge);
    float a = hinge.y - mid.y, b = length;
    float d = clamp(sqrtf(dot(line, line)), fabsf(a - b) + .0001f, a + b - .0001f);
    V axis = dot(line, line) < 1e-7f ? (V){0, -1, 0} : unit(line);
    // Use a stable bend plane even when the goal passes through the
    // shoulder, or the pole and the forearm point in the same direction.
    V normal = cross(pole, axis);
    if (dot(normal, normal) < 1e-6f)
        normal = cross(fabsf(axis.z) < .8f ? (V){0, 0, 1} : (V){1, 0, 0}, axis);
    normal = unit(normal);
    V perp = cross(axis, normal);
    target = addV(hinge, scaleV(axis, d));
    float v = (d * d + a * a - b * b) / (2 * d);
    V knee = addV(hinge, addV(scaleV(axis, v), scaleV(perp, sqrtf(fmaxf(0, a * a - v * v)))));
    segment(upper, base, hinge, hinge, knee, normal);
    segment(lower, base, mid, knee, target, normal);
}

typedef struct {
    V at;
    float tilt, pivot, roll;
} Foot;

void evadePose(Pose *p, float age, float direction) {
    p->evading = true;
    p->evadeAge = age;
    p->direction = direction;
    float side = sinf(direction), forward = cosf(direction);
    float t = age / EVADE_TICKS, move = sinf(PI * t);
    float flight = sinf(PI * clamp((age - 2) / (EVADE_TICKS - 4), 0, 1));
    float weight = sinf(2 * PI * t);
    p->stride = 0;
    p->push = 0;
    p->turnSpeed = 0;
    p->lean = (.28f + .414f * forward) * move + .139f * weight;
    p->turn = side * (.23f * move - .201f * weight);
    p->roll = -side * (.457f * move + .153f * weight);
    p->lift = .093f * flight - .154f * weight * weight;
    p->tilt = -.7f * p->roll;
    p->nod = -.141f * weight;
    p->look -= .237f * move * side;
}

// Load both legs, draw the trailing foot up and then reach out to land.
// During ground contact, subtract the root displacement from each ankle.
static void evadeStep(const Pose *p, int sign, float *x, float *z, float *height, float *heel) {
    float t = p->evadeAge;
    float side = sinf(p->direction), forward = cosf(p->direction);
    float u = clamp((t - 2) / (EVADE_TICKS - 4), 0, 1);
    float arc = sinf(PI * u);
    float motion = t <= 2                 ? -evadeDistance(t)
                   : t >= EVADE_TICKS - 2 ? evadeDistance(EVADE_TICKS) - evadeDistance(t)
                                          : (2 * u - 1) * (evadeDistance(2) + .26f * arc);
    float lead = sign * (side + .38f * forward >= 0 ? 1 : -1);
    *x = sign * .163f + side * motion + sign * arc * (.051f + .099f * fabsf(side));
    *z = sign * -.049f + forward * motion + arc * (.161f * sign - .194f);
    *height = arc * (.29f - .061f * lead + .054f * sinf(2 * PI * u) * lead);
    *heel = arc * (.383f - .235f * lead + .18f * (1 - u));
}

static bool wheeling(const Pose *p) {
    return p->attacking && p->form == SUNWHEEL;
}
static Foot placement(const Pose *p, int sign) {
    float strength = clamp(p->stride * 2.76f, 0, 1);
    GroundStep ground =
        p->steps ? p->steps[sign > 0] : soleStep(p->phase, p->speed, p->stride, p->direction, sign);
    float x = ground.x, z = p->display ? sign * .11f : ground.z;
    float height = ground.lift, heel = ground.heel, facing = ground.toe;
    if (wheeling(p)) {
        // The left toe is the pivot. Fold the other knee and trail the
        // heel, then reach past it to catch the weight on the way down.
        float w = p->plant;
        float high = sinf(PI * clamp((p->age - 6) / 24.f, 0, 1));
        float catch = sinf(PI * clamp((p->age - 25) / 18.f, 0, 1));
        float pivot = sign < 0 ? -.093f : .489f;
        float tilt = sign < 0 ? .295f : .943f * high;
        float toe = sign < 0 ? -.129f : -.318f * high;
        float off = sign < 0 ? -sinf(pivot) * .129f : .296f + high * .087f;
        x += w * (off - x);
        z += w * (toe - z) + (sign > 0 ? .297f * catch : 0);
        height += w * ((sign > 0 ? .117f + .171f * high : 0) - height);
        heel += w * (tilt - heel);
        facing += w * (pivot - facing);
    } else if (p->plant && !p->airborne) {
#if defined(__APPLE__)
        // On a counter, unload the forward shield foot as the sword foot
        // takes over. Keep the two contributions complementary so neither
        // knee switches stance in one frame.
        float defend=p->guard ? p->plant : fminf(p->guardTransfer,p->plant);
        float attack=p->plant-defend;
        float weightOnFeet=p->plant;
#ifdef DF_IOS_PORT
        // dfStrideAdvance already carries the forward shield boot
        // through a release. Only add the incoming strike here.
        if (p->walk) {
            defend=0;
            weightOnFeet=attack;
        }
#endif
        float lead=sign<0 ? defend : 0;
        float stride=lead*.214f;
        if (sign==(p->weapon==BOW ? -1 : 1)) {
            lead+=attack;
            stride+=attack*(p->weapon==BOW ? .241f : .366f);
        }
        float weight=lead*(1-strength);
        x+=sign*.102f*weight;
        z+=stride*(1-strength);
        height+=.121f*sinf(PI*lead)*(1-strength);
        facing+=sign*.173f*weight;
        float push=(weightOnFeet-lead)*(1-strength)*clamp(p->arms.lean*1.8f,0,1);
        heel+=.418f*push;
        z+=.043f*push;
#else
        int lead = p->weapon == BOW || p->guard ? -1 : 1;
        float weight = p->plant * (1 - strength);
        if (sign == lead) {
            float step = p->guard ? .214f : p->weapon == BOW ? .241f : .366f;
            x += sign * .102f * weight;
            z += step * weight;
            height += .121f * sinf(PI * p->plant) * (1 - strength);
            facing += sign * .173f * weight;
        } else {
            // Let the rear heel rise around the toe as weight moves
            // forwards. The ball of the foot remains on the ground.
            float push = weight * clamp(p->arms.lean * 1.8f, 0, 1);
            heel += .418f * push;
            z += .043f * push;
        }
#endif
    }
    if (!p->airborne && p->spring > 0) {
        height += p->spring * (sign < 0 ? .263f : .197f);
        z -= p->spring * (sign < 0 ? .27f : .055f);
        heel += p->spring * (sign < 0 ? .741f : .21f);
    }
    if (p->pivot && !p->airborne && !p->evading) {
        // Turning on the spot. The planted boot stays where it is while the
        // body goes round above it, then it's lifted and put down again ahead.
        float u = fmodf(p->foot / (2 * PI) + (sign > 0 ? .5f : 0), 1), w = p->pivot * (1 - strength);
        float lift = u < .5f ? 0 : sinf(PI * (2 * u - 1));
        float ahead = u < .5f ? .29f - 1.16f * u : -.29f * cosf(PI * (2 * u - 1));
        float turn = w * ahead, across = x * cosf(turn) + z * sinf(turn);
        z = z * cosf(turn) - x * sinf(turn);
        x = across;
        facing += turn;
        height += .062f * lift * fabsf(w);
        heel += .17f * lift * fabsf(w);
    }
    if (p->evading) {
        evadeStep(p, sign, &x, &z, &height, &heel);
    } else if (p->airborne) {
#ifdef DF_IOS_PORT
        if (p->walk) return (Foot){{x,height,z},heel,facing,0};
#endif
        float k = clamp(.5f + .0833f * p->vertical, 0, 1), lead = sign * k;
        x = sign * (.17f + p->soar * .119f);
        z = lead * .24f - .109f * k + sign * p->soar * .204f;
        height = (sign > 0 ? .285f : .162f) * k + (sign < 0 ? .13f : -.06f) * p->soar;
        heel = (.28f + (sign < 0 ? .54f : .11f)) * k;
        if (p->attacking && p->form == KESTREL) {
            float w = clamp(p->age * .2f, 0, 1);
            float tuck = clamp((DIVE_LAND - p->age) * .161f, 0, 1);
            float rear = sign < 0;
            x += w * (sign * (.17f + .088f * !rear) - x);
            z += w * ((rear ? -.396f * tuck : .357f - .154f * tuck) - z);
            heel += w * (tuck * (rear ? .961f : .428f) - heel);
            height += w * (tuck * (rear ? .24f : .393f) - height);
        }
        if (p->wing > 0) {
            float drift = sinf(p->elapsed * 5.93f) * .059f;
            z += p->wing * (-.331f + .088f * sign + drift * sign - z);
            x += p->wing * (sign * .121f - x);
            heel += p->wing * (.762f - sign * .14f + drift - heel);
            height += p->wing * (.239f + drift * sign - height);
        }
    } else if (p->surfing) {
        x = sign * .159f;
        z = sign * .321f;
        facing = -.817f + sign * .27f;
        height = heel = 0;
    } else if (p->skating) {
        x = sign * (.15f + .1f * strength);
        z = sign * .208f * strength;
        height = heel = 0;
    }
#ifdef DF_IOS_PORT
    if (p->walk) return (Foot){{x,height,z},heel,facing,0};
#endif
    float slope = clamp(p->grade.x * x + p->grade.z * z, -.14f, .14f);
    return (Foot){{x, .105f + slope + height + fmaxf(0, heel * .14f), z},
                  heel - atanf(p->grade.z),
                  facing,
                  atanf(p->grade.x)};
}

#ifdef DF_IOS_PORT
// A stationary guest turns to greet someone. Carry each mark in
// world space through the turn, even for a broad or narrow figure.
static Foot turnBoot(const Pose *p,int k,float breadth) {
    const DFPivotPose *feet=&p->turnSteps;
    float turn=feet->heading[k]-feet->body, side=k ? 1.f : -1.f;
    float x=side*.163f*breadth,z=side*-.049f;
    float across=x*cosf(turn)+z*sinf(turn), fore=z*cosf(turn)-x*sinf(turn);
    float base=clamp(p->grade.x*across+p->grade.z*fore,-.14f,.14f);
    float yaw=turn+side*.138f;
    float grade=p->grade.x*sinf(yaw)+p->grade.z*cosf(yaw);
    float bank=p->grade.x*cosf(yaw)-p->grade.z*sinf(yaw);
    float lift=feet->lift[k];
    return (Foot){{across/breadth,.097f+base+lift,fore},.03668f-atanf(grade)+1.43f*lift,
                  remainderf(yaw,2*PI),atanf(bank)};
}

// The toe is 12 mm higher than the heel in the bind pose. Roll the
// ankle around the point supporting the boot rather than spinning a
// planted sole about the ankle. The three heights can straddle a step.
static Foot roadStep(const Pose *p,Foot f,V feet,float angle) {
    const DFWalkPose *walk=p->walk;
    float pivot=f.pivot,sa=sinf(angle),ca=cosf(angle);
    float x=feet.x+ca*f.at.x+sa*f.at.z,z=feet.z-sa*f.at.x+ca*f.at.z;
    float sx=sinf(angle+pivot),sz=cosf(angle+pivot);
    float heel=0,toe=0,ball=0;
    if (!p->airborne) {
        heel=clamp(renderedFloor(walk->area,x-.0994f*sx,z-.0994f*sz)-walk->floor,-.21f,.21f);
        toe=clamp(renderedFloor(walk->area,x+.2278f*sx,z+.2278f*sz)-walk->floor,-.21f,.21f);
        ball=clamp(renderedFloor(walk->area,x+.1405f*sx,z+.1405f*sz)-walk->floor,-.21f,.21f);
    }
    float flat=.03668f-asinf(clamp((toe-heel)/.32722f,-.52f,.52f));
    float pitch=flat+f.tilt;
    float cp=cosf(pitch),sp=sinf(pitch),cy=cosf(pivot),sy=sinf(pivot);
    float roll=atanf(p->grade.x*cy-p->grade.z*sy);
    float cr=cosf(roll),sr=sinf(roll);
    float step=heel+.095f*cr*cp-.096f*sp;
    step=fmaxf(step,ball+.08828f*cr*cp+.14388f*sp);
    step=fmaxf(step,toe+.083f*cr*cp+.231f*sp);
    bool back=f.tilt<0;
    float foot=back ? .095f : .083f;
    float fore=(back ? -.0994f : .2278f)-(back ? -.096f : .231f)*cp+foot*cr*sp;
    float side=-foot*sr;
    f.at.x+=fore*sy+side*cy;
    f.at.z+=fore*cy-side*sy;
    f.at.y+=step+.004f;
    f.tilt=pitch;
    f.roll=roll;
    return f;
}

// Bend before reaching the straight-leg singularity. Ease the last
// 32 mm of travel so the pelvis never catches abruptly on a stiff knee.
static float supportLimit(float height,Foot f,int sign) {
    float x=f.at.x-.12f*sign,z=f.at.z;
    float top=f.at.y+sqrtf(fmaxf(.0064f,.686f*.686f-x*x-z*z))-.806f;
    float softness=fmaxf(0,.032f-fabsf(height-top));
    return fminf(height,top)-softness*softness/.128f;
}
#endif

// Lower the pelvis to reach the lowest planted foot. On a slope the
// uphill knee flexes, while the downhill leg extends.
static float supportHeight(Foot f, int sign) {
    float dx = f.at.x - .12f * sign, dz = f.at.z;
    return f.at.y + sqrtf(fmaxf(.0064f, .694f * .694f - dx * dx - dz * dz)) - .806f;
}

static void leg(Joint *j, const Pose *p, int k, Foot f, float drop) {
    int s = k ? 1 : -1;
    float x = s * .12f;
    Joint *upper = j + THIGH_L + k, *lower = j + SHIN_L + k, *boot = j + BOOT_L + k;
    V hip = {x, .806f, 0}, knee = {x, .437f, 0}, ankle = {x, .111f, 0};
    if (p->atTable) {
        rotateJoint(upper, j + WAIST, hip, -1.363f, 0, .135f * s);
        rotateJoint(lower, upper, knee, 1.46f, 0, -.082f * s);
        rotateJoint(boot, lower, ankle, -.097f, .11f * s, 0);
        return;
    }
#ifdef DF_IOS_PORT
    if (p->riding || p->rime) {
        dfSeatLeg(j,p,k,drop);
#else
    if (p->riding) {
        // Let the knees bracket the blanket and keep each boot outside
        // the flanks, even on a narrow coat and even at full reach.
        rotateJoint(upper, j + WAIST, hip, -.829f, 0, .94f * s);
        rotateJoint(lower, upper, knee, .937f, 0, -.543f * s);
        rotateJoint(boot, lower, ankle, -.086f, .12f * s, -.059f * s);
#endif
        return;
    }
    if (p->seated) {
        rotateJoint(upper, j + WAIST, hip, -.947f, 0, .787f * s);
        rotateJoint(lower, upper, knee, 1.261f, 0, -.335f * s);
        rotateJoint(boot, lower, ankle, -.267f, 0, 0);
        return;
    }
    f.at.y -= drop;
    twoBones(upper, lower, j + WAIST, hip, knee, f.at, (V){.189f * s + .63f * f.pivot, 0, 1},
             .326f);
    rotateJoint(boot, j + WAIST, ankle, f.tilt, f.pivot, f.roll);
    boot->pos = minus(transform(j + WAIST, f.at), vector(boot, ankle));
}

static void cloth(Joint *j, const Pose *p, float step) {
#ifdef DF_IOS_PORT
    if (p->riding) {
        dfSeatWear(j,p);
        return;
    }
#endif
    float drag = p->drape.x, billow = p->drape.z;
    float lag = 0;
    if (p->attacking && !p->guard && p->age > 0) {
        GuardPose prior = sampleStrike(p->form, fmaxf(0, p->age - 4));
        lag = clamp(prior.turn - p->arms.turn, -.88f, .88f);
    }
    float wind = .047f + .047f * sinf(2.96f * p->elapsed) + .171f * p->stride + .147f * billow +
                 .121f * fabsf(drag);
    if (p->evading)
        wind += .238f * sinf(PI * p->evadeAge / EVADE_TICKS);
    float trail = wind + .108f * fabsf(step) + .316f * p->airborne + p->land * .21f;
    // On a bench let the cloak fall over the back. Keep the lift for
    // saddle clearance and for the brake levers of the moving cart.
    if (p->atTable && !p->brakes && !p->riding && !p->reading)
        trail = .173f + .018f * p->breath;
    else if (p->seated)
        trail += p->riding
                     ? .501f + p->speed * .55f - .369f * p->lean + .066f * sinf(p->elapsed * 13)
                     : .87f + .27f * p->speed + .095f * sinf(p->elapsed * 9);
#ifdef DF_IOS_PORT
    if (p->sailback || p->rime) {
        // At the roost the hem rests just clear of the ridge. The
        // upstroke picks it up a little after the rider leans in.
        float flow=clamp(billow,0,1);
        trail=.389f+.034f*p->breath+flow*(.351f+.097f*sinf(p->phase-.83f));
        wind+=.19f*flow+.062f*flow*sinf(p->phase-1.14f);
        drag+=.177f*p->crosswind+.073f*flow*sinf(p->phase-.775f);
    }
    if (p->walk) {
        const DFTravelCloth *c=&p->walk->cloth;
        float breeze=p->crosswind;
        float swell=.041f+.029f*sinf(p->elapsed*2.96f)+.037f*fabsf(breeze);
        // Pivot about the seam along the top of the mantle. Keep
        // the ornament and both tails on the same billowing panel.
        float loft=clamp(swell+c->cape.z,.012f,.77f);
        float tilt=c->cape.x+.036f*breeze;
        rotateJoint(j+CAPE,j+RIBS,(V){0,1.32f,-.215f},loft,
                    .32f*lag-.57f*tilt,.79f*tilt);
        float lean=c->tuft.x-.072f*breeze+.046f*p->breath+.15f*lag;
        float arc=clamp(c->tuft.z+swell,.018f,.56f);
        rotateJoint(j+PLUME,j+NECK,(V){.043f,1.88f,-.298f},arc,.7f*lean,-lean);
        rotateJoint(j+MANE,j+NECK,(V){0,1.76f,0},.39f*arc,.47f*lean,-.14f*lean);
        for (int k=0;k<2;k++) {
            float s=k ? 1.f : -1.f;
            rotateJoint(j+BRAID_L+k,j+NECK,(V){.237f*s,1.647f,0},
                        -.55f*lean*s+.17f*arc,-.46f*lean,
                        .067f*s*p->walk->effort+.16f*drag-.159f*lag);
            float ripple=.082f*breeze*sinf(5.8f*p->elapsed-.94f*s)
                        +.069f*p->walk->effort*sinf(2*p->phase-.74f+.61f*s);
            float turn=c->hem.x-.57f*c->cape.x;
            rotateJoint(j+HEM_L+k,j+CAPE,(V){0,.748f,-.361f},
                        .42f*swell+c->hem.z+ripple+1.17f*s*turn,
                        -.077f*s*p->walk->effort+.192f*lag+.15f*turn,
                        .066f*s*loft+turn+.033f*breeze);
        }
        return;
    }
#endif
    rotateJoint(j + CAPE, j + RIBS, (V){0, 1.31f, -.16f}, trail,
                -.109f * p->turnSpeed + .326f * lag - .089f * drag, .047f * step + .18f * drag);
    float sway =
        .053f * p->breath - .252f * step + .29f * p->turnSpeed - .235f * drag + .166f * lag;
    rotateJoint(j + PLUME, j + NECK, (V){.043, 1.88, -.298}, wind + .073f * step * step, sway,
                -sway);
    rotateJoint(j + MANE, j + NECK, (V){0, 1.76, 0}, .32f * wind, .37f * sway, -.08f * sway);
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        rotateJoint(j + BRAID_L + k, j + NECK, (V){.237f * s, 1.647f, 0}, step * .13f * s,
                    -sway * .46f, .067f * s * p->stride + .229f * drag - .159f * lag);
        float ripple = 0;
#if defined(__APPLE__)
        // The two free edges follow the pinned clasp with different phases.
        ripple = .071f * p->crosswind * sinf(5.8f*p->elapsed - .94f*s) +
                 .069f * p->stride * sinf(2*p->phase - .74f + .61f*s);
#ifdef DF_IOS_PORT
        if (p->sailback || p->rime)
            ripple+=.094f*billow*sinf(p->phase-1.317f+.32f*s)+.12f*s*drag;
#endif
#endif
        rotateJoint(
            j + HEM_L + k, j + CAPE, (V){0, .748f, -.361f},
            wind * .41f + ripple + step * .226f * s + .124f * billow * sinf(11 * p->elapsed + s) +
                (p->riding ? .157f * p->speed * sinf(13 * p->elapsed - .86f + s * .63f) : 0),
            -.092f * s * p->stride + .186f * lag, .067f * s * wind + .116f * step + .156f * drag);
    }
}

// Bind every head attachment in the same frame. A broad shoulder or an
// apron increases the body's breadth much more than the width of a face.
// The gesture solver aims at the resulting frame for the spectacles.
static void stature(Joint *head, const Look *look, int who) {
    float size = .92f, height = .963f, chin = .015f;
    if (who == PIP || who == NIM) {
        size = 1.035f;
        height = 1.012f;
        chin = .002f;
    } else if (who == KIT || who == SHEPHERD) {
        size = .977f;
        height = .986f;
        chin = .012f;
    } else if (who == GUARD || who == SMITH || who == ORLA) {
        size = .89f;
        height = .925f;
    } else if (who == STRANGER || who == SAGE || who == HEALER) {
        size = .907f;
        height = .996f;
        chin = .024f;
    } else if (who == KEEPER || who == JORY || who == INNKEEPER) {
        size = .953f;
        height = .96f;
        chin = 0;
    }
    head->pos = addV(head->pos, scaleV(head->y, 1.39f * (1 - height) + chin));
    head->x = scaleV(head->x, size * (1 - .53f * (look->breadth - 1)));
    head->y = scaleV(head->y, height);
    head->z = scaleV(head->z, .37f + size * .63f);
}

// Widen the coat and upper arm *after* posing. Extending both arm
// segments to share the extra distance at the elbow keeps all three
// pivots connected without displacing the palm, weapon or casting point.
static void fitCoat(Joint *j, int cut) {
    float extra = cut == BROAD ? .17f : -.126f;
    Joint *chest = j + RIBS;
    V shift = scaleV(chest->x, .285f * extra);
    chest->x = scaleV(chest->x, 1 + extra);
    chest->z = scaleV(chest->z, 1 + .46f * extra);
    for (int k = 0; k < 2; ++k) {
        float s = k ? 1 : -1;
        Joint *arm = j + ARM_L + k, *forearm = j + ELBOW_L + k;
        V point = {.285f * s, .963f, 0};
        V elbow = addV(transform(arm, point), scaleV(shift, .48f * s));
        arm->y = addV(arm->y, scaleV(shift, .52f * s / (1.216f - .963f)));
        arm->x = scaleV(arm->x, 1 + .67f * extra);
        arm->z = scaleV(arm->z, 1 + .67f * extra);
        arm->pos = minus(elbow, vector(arm, point));
        forearm->y = addV(forearm->y, scaleV(shift, .48f * s / (.963f - .742f)));
        forearm->pos = minus(elbow, vector(forearm, point));
    }
}

void skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    Joint *j = r->pose;
    softenPose(&p);
    float step = armDrive(&p);
    float bounce = -.016f - .028f * p.stride * cosf(2 * p.phase) + p.push * .012f;
    float drop = p.lift + bounce - .13f * p.land;
    if (wheeling(&p)) {
        float pivot = wheelSpin(p.age);
        angle += pivot;
        float s = sinf(pivot), c = cosf(pivot);
        p.grade = (Point){p.grade.x * c - p.grade.z * s, p.grade.x * s + p.grade.z * c};
    }
    Foot left = placement(&p, -1), right = placement(&p, 1);
#ifdef DF_IOS_PORT
    if (p.turnSteps.active) {
        left=turnBoot(&p,0,a->breadth);
        right=turnBoot(&p,1,a->breadth);
    }
    if (p.walk) {
        left=roadStep(&p,left,feet,angle);
        right=roadStep(&p,right,feet,angle);
        feet.y+=p.walk->floor-renderedFloor(p.walk->area,feet.x,feet.z);
        drop=p.walk->height-.806f+p.lift+.006f*p.push-.085f*p.land;
    }
#endif
    if (!p.seated) {
        if (!p.evading && !p.airborne && !p.skating) {
            float strength = clamp(p.stride * 2.76f, 0, 1);
            float side = sinf(p.direction) * strength;
#ifdef DF_IOS_PORT
            if (p.walk) side=p.walk->bank;
#endif
            // Bring the pelvis across while the other foot clears the ground.
            // Shorten the transfer at speed. Take it out of each ankle target
            // before solving the knees, including on a bank or a broad body.
            if (strength && !p.surfing && !p.attacking && !p.guard) {
                float run = clamp((p.speed - 1.6f) / 5.7f, 0, 1);
                float transfer = strength * cosf(p.phase - PI * (.556f - .298f * run));
                float shift = transfer * (.034f - .019f * run) * (1 - .55f * side * side);
                float width = shift * a->height * a->breadth;
                feet.x += cosf(angle) * width;
                feet.z -= sinf(angle) * width;
                left.at.x -= shift;
                right.at.x -= shift;
                p.roll += .042f * transfer;
                p.tilt -= .017f * transfer;
            }
            if (p.sway && !p.surfing && !p.attacking && !p.guard) {
                // Hips over one boot, shoulders the other way to make up for it.
                float shift = .043f * p.sway * (1 - strength), width = shift * a->height * a->breadth;
                feet.x += cosf(angle) * width;
                feet.z -= sinf(angle) * width;
                left.at.x -= shift;
                right.at.x -= shift;
                p.roll -= 1.15f * shift;
                p.tilt += .8f * shift;
            }
#ifdef DF_IOS_PORT
            if (!p.walk)
#endif
                drop -= .066f * side * side;
            p.roll -= .111f * side;
            p.tilt += .077f * side;
        }
        // Move the center of mass over the lead foot. Countershift the leg
        // targets in the same local frame so the soles stay on their marks.
        float advance = p.plant * clamp(.061f + p.arms.lean * .32f, 0, .197f);
        advance *= 1 - clamp(p.stride * 2.76f, 0, 1);
        if (!p.airborne && !wheeling(&p) && advance > 0) {
            feet.x += sinf(angle) * advance * a->height;
            feet.z += cosf(angle) * advance * a->height;
            left.at.z -= advance;
            right.at.z -= advance;
        }
#ifdef DF_IOS_PORT
        if (p.walk || p.turnSteps.active)
            drop=supportLimit(supportLimit(drop,left,-1),right,1);
        else
#endif
            drop=fminf(drop,fminf(supportHeight(left,-1),supportHeight(right,1)));
    } else
        drop = p.lift;
    if (p.saddle) {
        j[WAIST] = *p.saddle;
        j[WAIST].pos = transform(p.saddle, (V){0, drop, p.riding ? -.072f : -.226f});
    } else {
        feet.y += drop * a->height;
        rootJoint(j + WAIST, feet, angle, a->height);
    }
    j[WAIST].x = scaleV(j[WAIST].x, a->breadth);
    rotateJoint(j + RIBS, j + WAIST, (V){0, .883f, 0},
                p.lean + .019f * p.breath + .103f * p.push + .265f * p.land,
                p.turn + .157f * step - .132f * p.turnSpeed,
                p.roll - .05f * step - .163f * p.turnSpeed);
    rotateJoint(j + NECK, j + RIBS, (V){0, 1.39f, 0}, -.49f * p.lean - .032f * p.breath + p.nod,
                p.look - .63f * p.turn - .139f * step + .197f * p.turnSpeed,
                -p.roll * .46f + p.tilt);
    stature(j + NECK, a, p.role);
    leg(j, &p, 0, left, drop);
    leg(j, &p, 1, right, drop);
    if (p.role == SHEPHERD) {
        float walking = clamp(p.stride * 3.7f, 0, 1);
        float angle = -.096f - walking * (.464f + step * .395f);
        float reach = .953f;
        Joint *staff = j + CROOK;
        rotateJoint(staff, j + WAIST, (V){0}, angle, 0, -.062f);
        float x = .419f, z = .341f + .065f * step;
        float base = p.grade.x * x + p.grade.z * z;
        staff->pos =
            transform(j + WAIST,
                      (V){x, base - drop + reach * cosf(angle) * cosf(.062f) + .226f * walking, z});
    }
    if (p.offDuty && p.role != SHEPHERD)
        p.role = -1; // Free arm swing without losing the resident's proportions.
    poseArms(j, &p, step);
    softenHands(j, &p);
    if (p.cut)
        fitCoat(j, p.cut);
    cloth(j, &p, step);
}
