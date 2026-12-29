#include "game.h"

// A ten-yard practice floor. Both fighters, Dot and the traveler fit
// inside one view. World +z is up the screen throughout. The mat ends
// before any piece of furniture. The Save never moves off the rail.
static const char *const calls[] = {
    [SAY_NONE] = "",
    [SAY_OFF] = "There's a gap there.",
    [SAY_MOON] = "Hold down a moon with the other pair of feet.",
    [SAY_SUN] = "Stand the other warden on a sun.",
    [SAY_TOGETHER] = "Only one on a board. Change with Y.",
    [SAY_STAND] = "Another cut! Wait for it.",
    [SAY_LATE] = "A touch against you. Watch the wind-up.",
    [SAY_BLOCK] = "Held. Give your arm a rest.",
    [SAY_PARRY] = "Perfect guard! Step in and strike.",
    [SAY_SPENT] = "Guard down! Step away.",
    [SAY_DODGE] = "Clear!",
    [SAY_HIT] = "A touch for you!",
    [SAY_OTHER] = "Y   Give this one to Dot",
    [SAY_SWAP] = "Dot takes the guard. Face the other one!",
    [SAY_DEFLECT] = "Covered. Strike after the rush.",
    [SAY_CLOSER] = "One step closer.",
    [SAY_WAIT] = "Wait for the horns to drop.",
    [SAY_TURN] = "A false start. Watch the blade.",
    [SAY_SHORT] = "Bring six coins and one sky glass.",
    [SAY_WEIGHT] = "Y   Move the other end first.",
    [SAY_BRACE] = "I've got it. One more step!",
    [SAY_LIGHT] = "Stand in the lamp ring first.",
    [SAY_EARLY] = "Too soon! Let go. Wait for the call.",
    [SAY_LOST] = "A light out. Dot strikes a new match.",
    [SAY_BRIGHT] = "Still alight! X   Touch the mask."
};
const char *yardMessage(int id) {
    return (unsigned)id < COUNT(calls) ? calls[id] : "";
}
static void tell(Yard *y, int message, int ticks) {
    y->message = message;
    y->timeout = ticks;
}
static void pose(YardRival *r, int mode, int ticks) {
    r->mode = mode;
    r->age = 0;
    r->length = ticks;
    r->checked = false;
}
static void closeIn(float *x, float *z, float toX, float toZ, float speed) {
    float dx = toX-*x, dz = toZ-*z, d = dist(dx,dz);
    if (d > .002f) {
        float scale = fminf(1, speed/d);
        *x += scale * dx;
        *z += scale * dz;
    }
}
static void insideMat(float *x, float *z) {
    *x = clamp(*x,-4.51f,4.51f);
    *z = clamp(*z,-3.78f,3.78f);
}
// Preserve the line of an announced attack. A guard caught against a
// corner can slide along the rope. Simply clamping the push would leave
// both sets of feet on the same spot. Dot and her partner give way last.
typedef struct { float x, z, gap; } Body;
static bool space(float x, float z, const Body *near, int n) {
    if (fabsf(x) > 4.51f || fabsf(z) > 3.78f)
        return false;
    for (int i=0; i<n; ++i) {
        float dx=x-near[i].x, dz=z-near[i].z;
        if (dx*dx+dz*dz < near[i].gap*near[i].gap)
            return false;
    }
    return true;
}
static void clearSpace(float *x, float *z, const Body *near, int n) {
    if (space(*x,*z,near,n))
        return;
    float best=1000, bx=*x, bz=*z;
    for (int i=0; i<n; ++i) {
        float dx=*x-near[i].x, dz=*z-near[i].z, d=dist(dx,dz);
        float gap=near[i].gap+.001f;
        if (d > .001f) {
            float tx=near[i].x+gap*dx/d, tz=near[i].z+gap*dz/d;
            if (d < gap && space(tx,tz,near,n)) {
                *x=tx;
                *z=tz;
                return;
            }
        }
        // Only at a rope or between two shields. Try the nearest
        // clear place on each guard's perimeter, including the axes.
        for (int a=0; a<16; ++a) {
            float angle=a*(PI/8);
            float tx=near[i].x+gap*sinf(angle), tz=near[i].z+gap*cosf(angle);
            float move=(tx-*x)*(tx-*x)+(tz-*z)*(tz-*z);
            if (move < best && space(tx,tz,near,n)) {
                best=move;
                bx=tx;
                bz=tz;
            }
        }
    }
    *x=bx;
    *z=bz;
}
static void makeRoom(Yard *y) {
    YardRival *r=y->rival+y->active, *other=y->rival+(y->active^1);
    Body near[3]={{r->x,r->z,.94f}};
    clearSpace(&y->x,&y->z,near,1);
    near[0].gap=1.03f;
    near[1]=(Body){y->x,y->z,.87f};
    int n=2;
    if (other->mode!=BENCHED) {
        clearSpace(&other->x,&other->z,near,2);
        near[n++]=(Body){other->x,other->z,.94f};
    }
    near[0].gap=.94f;
    near[1].gap=.82f;
    clearSpace(&y->dotX,&y->dotZ,near,n);
}
void startBout(Yard *y) {
    y->lives = 3;
    y->z = -2.47f;
    y->dotX = 3.27f;
    y->dotZ = -.41f;
    y->active = y->round == 1;
    for (int i=0; i<SPARRING_PARTS; ++i) {
        YardRival *r = y->rival + i;
        r->x = y->round == 2 ? (i ? 3.29f : -2.11f) : 0;
        r->z = i == y->active ? 2.72f : .92f;
        r->face = PI;
        pose(r, i == y->active ? FOLLOW_STEP : y->round == 2 ? GUARD_SWAP : BENCHED, 74);
    }
}
// The ring is on the side Dot is about to leave. It stays there
// through the handoff. The rival aims at the ring, never at a moving
// player, so giving ground no longer works while guarding the wick.
float lampSide(const Yard *y) {
    return (y->active ^ y->traded) == HARE_MASK ? 1.7f : -1.7f;
}
bool coversLamp(const Yard *y) {
    return dist(y->x-lampSide(y), y->z) <= 1.12f;
}
bool catchTheWick(const Yard *y) {
    const YardRival *r = y->rival + y->active;
    return y->protect && (r->mode == YARD_RUSH ||
           (r->mode == LIFT_SHIELD && r->length-r->age <= 12));
}
static void tradePlaces(Game *g) {
    Yard *y = &g->yard;
    YardRival *r = y->rival + y->active;
    pose(r, r->hits == 2 ? BENCHED : GUARD_SWAP, 0);
    y->active ^= 1;
    y->traded = false;
    y->protect = y->lit;
    ++y->partners;
    r = y->rival + y->active;
    pose(r, FOLLOW_STEP, 65);
    r->second = false;
    tell(y, SAY_SWAP, 63);
    g->sound = TONE_HIGH;
}
// Dot keeps the other fighter busy on the far side. When the sign goes up,
// she meets the retreating guard. Whoever she lets past changes their aim
// before they can attack. Neither one can attack off screen.
static void holdLine(Yard *y) {
    YardRival *other = y->rival + (y->active ^ 1);
    float side = y->active ? -1 : 1;
    if (other->mode == GUARD_SWAP) {
        float step = .23f*sinf(y->time*.075f);
        closeIn(&other->x,&other->z,side*3.86f,1.96f+step,.087f);
        closeIn(&y->dotX,&y->dotZ,other->x-side*.46f,other->z-1.45f,.119f);
        other->face = atan2f(y->dotX-other->x,y->dotZ-other->z);
    } else
        closeIn(&y->dotX,&y->dotZ,side*4.24f,2.13f,.103f);
    insideMat(&y->dotX,&y->dotZ);
}
static void aim(Yard *y, YardRival *r) {
    float dx = y->x-r->x, dz = y->z-r->z;
    if (dist(dx,dz) > .02f)
        r->face = atan2f(dx,dz);
    r->aimX = sinf(r->face);
    r->aimZ = cosf(r->face);
}
static void raiseWeapon(Game *g, YardRival *r, bool second) {
    Yard *y = &g->yard;
    bool stag = y->active == STAG_MASK;
    int length = stag ? 61 : second ? 27 : 42;
    if (!g->opt.mode)
        length += 14;
    pose(r, LIFT_SHIELD, length);
    r->second = second;
    aim(y,r);
    if (second)
        tell(y, SAY_STAND, length);
    g->sound = second ? TONE_TOP : stag ? WEIGHT : LOOSE;
}
static void clash(Game *g, YardRival *r) {
    Yard *y = &g->yard;
    r->checked = true;
    if (y->safe)
        return;
    if (y->dash > 3) {
        tell(y, SAY_DODGE, 23);
        return;
    }
    if (y->guard) {
        // A well-timed block interrupts even the second cut. The same
        // number of ticks applies to a fitted sword outside Owlhold.
        pose(r, PINNED_STEP, 88);
        y->guard = 0;
        y->lapse = 10;
        tell(y, SAY_PARRY, 48);
        g->sound = STEEL;
        return;
    }
    if (y->blocking) {
        y->blocking = false;
        y->stun = 13;
        y->lapse = 31;
        tell(y, SAY_BLOCK, 43);
        g->sound = WEIGHT;
        return;
    }
    y->safe = 65;
    y->stun = 21;
    y->swing = y->buffer = y->dash = 0;
    tell(y, SAY_LATE, 60);
    g->sound = HURT;
    if (!--y->lives)
        yardResult(g,false);
}
static void lampRush(Game *g, YardRival *r) {
    Yard *y = &g->yard;
    float x = lampSide(y);
    bool late = y->active == HARE_MASK;
    if (r->mode == FOLLOW_STEP) {
        // Always start outside the circle, including on a rematch at
        // the rope. A held guard won't catch a cut on the next turn.
        float post = late ? 3.72f : -3.72f;
        closeIn(&r->x, &r->z, post, 2.08f, .105f);
        r->face = atan2f(x-r->x, -r->z);
        if (r->age >= 35 && dist(r->x-post, r->z-2.08f) < .03f) {
            r->aimX = sinf(r->face);
            r->aimZ = cosf(r->face);
            r->second = false;
            pose(r, LIFT_SHIELD, (late ? 84 : 54) + (g->opt.mode ? 0 : 14));
            g->sound = late ? LOOSE : WEIGHT;
        }
    } else if (r->mode == LIFT_SHIELD) {
        if (late && r->age == 30)
            g->sound = TONE_LOW;
        if (r->length-r->age == 12)
            g->sound = TONE_TOP;
        if (r->age >= r->length) {
            pose(r, YARD_RUSH, 10);
            g->sound = SWEEP;
        }
    } else if (r->mode == YARD_RUSH) {
        r->x += .16f*r->aimX;
        r->z += .16f*r->aimZ;
        if (r->age < r->length)
            return;
        if (coversLamp(y) && y->guard) {
            y->protect = false;
            y->guard = 0;
            y->lapse = 10;
            pose(r, PINNED_STEP, 88);
            tell(y, SAY_BRIGHT, 68);
            g->sound = STEEL;
            return;
        }
        pose(r, FOLLOW_STEP, 35);
        if (coversLamp(y) && y->blocking) {
            tell(y, SAY_EARLY, 58);
            g->sound = WEIGHT;
        } else {
            tell(y, SAY_LOST, 60);
            g->sound = HURT;
            if (!--y->lives)
                yardResult(g, false);
        }
    }
}
static void opponent(Game *g, YardRival *r) {
    Yard *y = &g->yard;
    bool stag = y->active == STAG_MASK;
    if (r->flash)
        --r->flash;
    if (r->mode == GUARD_SWAP || r->mode == BENCHED)
        return;
    ++r->age;
    if (y->protect) {
        lampRush(g, r);
        return;
    }
    float d = dist(y->x-r->x,y->z-r->z);
    if (r->mode == FOLLOW_STEP) {
        aim(y,r);
        if (d > (stag ? 3.47f : 2.61f))
            closeIn(&r->x,&r->z,y->x,y->z,stag ? .055f : .085f);
        else if (d < 1.69f) {
            r->x -= .055f*r->aimX;
            r->z -= .055f*r->aimZ;
        } else if (!stag) {
            float arc = r->run%2 ? -.047f : .047f;
            r->x += arc*r->aimZ;
            r->z -= arc*r->aimX;
        }
        if (r->age >= r->length && d < 4.37f) {
            r->run = (r->run+1) & 7;
            raiseWeapon(g,r,false);
        }
    } else if (r->mode == LIFT_SHIELD) {
        int lock = stag ? 29 : r->second ? 14 : 19;
        if (r->length-r->age >= lock)
            aim(y,r);
        if (r->length-r->age == lock)
            g->sound = TONE_MIDDLE;
        if (!stag && !r->second && (r->run & 1) && r->age == 12)
            tell(y,SAY_TURN,17);
        if (r->age >= r->length) {
            pose(r, YARD_RUSH, stag ? 31 : 12);
            g->sound = SWEEP;
        }
    } else if (r->mode == YARD_RUSH) {
        float speed = stag ? .183f : .177f;
        float dx=y->x-r->x, dz=y->z-r->z;
        float along=dx*r->aimX + dz*r->aimZ, across=dx*r->aimZ - dz*r->aimX;
        if (!r->checked && along > -.19f && along < (stag ? 1.14f : 1.42f) &&
            fabsf(across) < (stag ? .77f : 1.06f)) {
            clash(g,r);
            if (r->mode != YARD_RUSH || y->mode != YARD_FLOOR)
                return;
        }
        r->x += speed*r->aimX;
        r->z += speed*r->aimZ;
        bool wall = fabsf(r->x) > 4.51f || fabsf(r->z) > 3.78f;
        insideMat(&r->x,&r->z);
        if (r->age >= r->length || wall) {
            if (!stag && !r->second && (r->run & 1))
                raiseWeapon(g,r,true);
            else {
                pose(r,CATCH_BREATH,(stag ? (wall ? 105 : 75) : 53) + (!g->opt.mode ? 22 : 0));
                g->sound = LAND;
            }
        }
    } else if (r->age >= r->length)
        pose(r,FOLLOW_STEP,stag ? 37 : 26);
    insideMat(&r->x,&r->z);
}
static void tryTouch(Game *g, YardRival *r) {
    Yard *y = &g->yard;
    float reach = dist(y->x-r->x,y->z-r->z);
    if (r->mode != CATCH_BREATH && r->mode != PINNED_STEP) {
        tell(y, y->active == STAG_MASK ? SAY_WAIT : SAY_DEFLECT, 32);
        g->sound = STEEL;
        return;
    }
    if (reach > 2.12f) {
        tell(y,SAY_CLOSER,22);
        return;
    }
    ++r->hits;
    r->flash = 18;
    g->sound = TONE_HIGH;
    // One opening buys one touch. Holding X never spends it twice.
    if (y->round == 2 && y->rival[y->active^1].hits < 2) {
        pose(r,GUARD_SWAP,0);
        y->traded = true;
        tell(y,SAY_OTHER,120);
    } else if (r->hits == 2)
        yardResult(g,true);
    else {
        pose(r,FOLLOW_STEP,61);
        tell(y,SAY_HIT,51);
    }
}
static void feet(Yard *y, Cmd c, YardRival *r) {
    float x = c.x, z = c.z;
    float wasX = y->x, wasZ = y->z;
    if (c.held & (LEFT | RIGHT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float d = dist(x,z);
    if (d < .19f)
        x = z = 0;
    else if (d > 1)
        x /= d, z /= d;
    if (c.hit & B && !y->stun && !y->tired && !y->swing) {
        y->dash = 13;
        y->tired = 37;
        y->guard = 0;
        y->dx = d >= .19f ? x/fminf(1,d) : cosf(y->face);
        y->dz = d >= .19f ? z/fminf(1,d) : -sinf(y->face);
    }
    if (y->dash) {
        y->x += y->dx*.194f;
        y->z += y->dz*.194f;
    } else if (!y->stun) {
        float speed = y->swing ? .044f : c.held & L ? .057f : .095f;
        y->x += x*speed;
        y->z += z*speed;
    }
    insideMat(&y->x,&y->z);
    float moved = dist(y->x-wasX,y->z-wasZ);
    y->stride += (clamp(12*moved,0,1)-y->stride)*.37f;
    y->pace = fmodf(y->pace + 3.91f*moved, 2*PI);
    if (!y->swing)
        y->face = atan2f(r->x-y->x,r->z-y->z);
}
void playBout(Game *g, Cmd c) {
    Yard *y = &g->yard;
    if (y->traded && (c.hit & Y)) {
        if (!y->lit || coversLamp(y))
            tradePlaces(g);
        else {
            tell(y, SAY_LIGHT, 64);
            g->sound = WEIGHT;
        }
    }
    YardRival *r = y->rival + y->active;
    if (y->safe) --y->safe;
    if (y->stun) --y->stun;
    if (y->tired) --y->tired;
    if (y->dash) --y->dash;
    if (y->lapse) --y->lapse;
    if (y->guard && !--y->guard) y->lapse = LAPSE;
    if (y->cool) --y->cool;
    if (y->buffer) --y->buffer;
    if (y->swing) --y->swing;
    holdLine(y);
    feet(y,c,r);
    y->blocking = (c.held & L) && !y->stun && !y->dash && !y->swing && !y->traded;
    if (y->blocking && (c.hit & L) && !y->lapse)
        y->guard = yardParry(y->fit) + (!g->opt.mode ? 8 : 0) + (g->p.outfit == FEATHER_MAIL ? 5 : 0) +
                   (y->protect ? 20 : 0);
    if (!y->blocking && y->guard) {
        y->guard = 0;
        y->lapse = g->opt.mode ? LAPSE : 0;
    }
    if (y->traded) {
        makeRoom(y);
        return;
    }
    if (c.hit & X)
        y->buffer = 10;
    if (y->buffer && !y->cool && !y->swing && !y->dash && !y->stun && !y->blocking) {
        y->swing = forms[SWEEP_OUT].duration;
        y->cool = yardDelay(y->fit);
        y->buffer = 0;
        g->sound = SWEEP;
    }
    opponent(g,r);
    if (y->mode != YARD_FLOOR)
        return;
    if (y->swing == forms[SWEEP_OUT].duration - forms[SWEEP_OUT].contact)
        tryTouch(g,r);
    makeRoom(y);
}
