#include "game.h"

// The two watch trees are tethered to the old counting gate by two
// straps each. Hit a bare buckle, catch a bolt or lead it through the
// shield. A single opening can never cost more than one strap.
static const char *const reply[] = {"Two straps on each. Watch the ground.",
                                    "A root is lifting. Step off its edge.",
                                    "Cut while the buckle shows.",
                                    "Caught! The shield is open.",
                                    "Too early. Try L as it reaches you.",
                                    "Step across the line or roll with B.",
                                    "One strap loose!",
                                    "The last strap gives.",
                                    "A shield in the way. Flank it.",
                                    "A bolt through the guard's strap!",
                                    "Roots catch the charge.",
                                    "The thicket caught the bolt.",
                                    "Move closer before striking.",
                                    "No buckle showing. Watch for brass.",
                                    "The roots are moving again.",
                                    "Frost holds the ground and slows bolts.",
                                    "Glow shows the knots through the bark.",
                                    "Growing catches one attack.",
                                    "Learn that hand first.",
                                    "Give your hand time to rest.",
                                    "Hold X for the chime, then let go.",
                                    "A bark! The archer has a bead on you.",
                                    "Slip knot. Ride the root!"};
const char *forkReply(const Game *g) {
    return g->hedge.notice ? reply[g->hedge.reply] : NULL;
}
static void tell(Game *g, int line, int sound) {
    HedgeFight *d = &g->hedge;
    d->notice = 75;
    d->reply = line;
    g->sound = sound;
}
static void tick(int *n) {
    if (*n)
        --*n;
}

void hedgeBegin(Game *g) {
    farstepPage(g, STEP_BOUT);
    g->hedge = (HedgeFight){.z = -3.37f,
                            .lives = g->opt.mode ? 4 : 6,
                            .guards = 2,
                            .cords = 2,
                            .shieldX = -3.1f,
                            .shieldZ = 1.27f,
                            .archX = 3.7f,
                            .drawTime = 164};
    tell(g, FORK_READY_NOW, WOOD_LOW);
}
float walkingRoot(const HedgeFight *d) {
    return 4.65f * sinf(d->clock * (2 * PI / 332.f));
}
float slidingRoot(const HedgeFight *d) {
    return d->frost ? 0
                    : 4.65f * (sinf((d->clock + 1) * (2 * PI / 332.f)) -
                               sinf(d->clock * (2 * PI / 332.f)));
}
int woodWindow(const Game *g) {
    return parryWindow(g) + (g->p.sundrift & LENS_FITTED ? 4 : 0);
}
bool barkOpen(const HedgeFight *d, int archer) {
    if (archer)
        return d->cords && !d->shock && (d->breath || d->glow);
    return d->guards && !d->flash && (d->watch == WATCH_REST || d->glow);
}
static void hand(Game *g, int spell, bool cuff) {
    HedgeFight *d = &g->hedge;
    unsigned k = g->p.school;
    if (!handLearned(k, spell)) {
        tell(g, COLD_HAND, WOOD_LOW);
        return;
    }
    if (!cuff && d->cool) {
        tell(g, REST_HAND, WOOD_LOW);
        return;
    }
    if (cuff)
        d->cuff = CUFF_DELAY;
    else {
        d->cool = g->p.weapon == STAFF ? 152 : 248;
        d->cast = 17;
    }
    d->school = spell;
    if (spell == ICE_HAND)
        d->frost = k & LONG_FROST ? 261 : 170;
    if (spell == BRIGHT_HAND)
        d->glow = k & BRIEF_GLOW ? 149 : 98;
    if (spell == GREEN_HAND)
        d->vine = k & ROOT_REACH ? 280 : 208;
    tell(g, CHILL_WOOD + spell,
         spell == ICE_HAND      ? FROST_SOUND
         : spell == BRIGHT_HAND ? MAGIC
                                : RUSTLE);
}
static void disarm(Game *g, int archer) {
    HedgeFight *d = &g->hedge;
    int *left = archer ? &d->cords : &d->guards;
    if (!*left)
        return;
    --*left;
    ++d->hits;
    if (archer) {
        d->farPost = d->archX > 0;
        d->shock = 111;
        d->breath = 0;
        d->drawTime = 212;
        if (!*left)
            d->shot = 0;
    } else {
        d->flash = 119;
        d->watch = WATCH_FOLLOW;
        d->age = 0;
    }
    tell(g, *left ? RELEASED : CUT_RING, STEEL);
    if (!d->cords && !d->guards)
        farstepWin(g, true);
}
static void grounded(HedgeFight *d) {
    d->age = 0;
    d->watch = WATCH_REST;
    d->opening = 100;
}
static void contactAtFork(Game *g, bool bolt) {
    HedgeFight *d = &g->hedge;
    if (!bolt)
        grounded(d);
    if (d->dodge || d->safe)
        return;
    if (d->guard && d->guard <= woodWindow(g)) {
        d->parry = 21;
        d->safe = 34;
        d->guard = 0;
        if (bolt) {
            // A clean catch turns the hook right back at its cord.
            if (!d->shock)
                disarm(g, 1);
        } else {
            d->opening = 140;
            tell(g, BRACED, STEEL);
        }
        if (g->foot.mode != STEP_BOUT)
            return;
        int which = cuffHand(g->p.school);
        if (which >= 0 && !d->cuff)
            hand(g, which, true);
        return;
    }
    if (d->vine) {
        d->vine = 0;
        d->safe = 32;
        if (!bolt)
            d->opening = 152;
        tell(g, bolt ? IN_SHADE : HELD_FAST, RUSTLE);
        return;
    }
    tell(g, d->guard ? OVERHELD : GRAZED, HURT);
    ++d->wounds;
    d->stun = 17;
    d->guard = d->draw = 0;
    d->safe = 73;
    if (!--d->lives)
        farstepPage(g, STEP_LOST);
}

static float carry(const HedgeFight *d, float x, float z) {
    return fabsf(x - walkingRoot(d)) < 1.34f && z > -3.15f && z < 3.68f ? slidingRoot(d) : 0;
}
// The bow stands at 3.59. Leave a lane behind the guard until it
// goes, even if a roll takes the traveler right into the far rail.
static float backLine(const HedgeFight *d) {
    return d->cords ? 2.34f : 3.19f;
}
static void moveKeeper(Game *g) {
    HedgeFight *d = &g->hedge;
    if (!d->guards)
        return;
    int slow = g->opt.mode ? 0 : 24;
    ++d->age;
    float dx = d->x - d->shieldX, dz = d->z - d->shieldZ;
    float len = dist(dx, dz);
    switch (d->watch) {
    case WATCH_FOLLOW:
        if (len > 2.48f) {
            float speed = d->cords ? .026f : .048f;
            d->shieldX += dx / len * speed;
            d->shieldZ = fminf(backLine(d), d->shieldZ + dz / len * speed);
        }
        d->shieldX = clamp(d->shieldX + carry(d, d->shieldX, d->shieldZ), -5.47f, 5.47f);
        if (d->age >= (d->cords ? 84 : 52) + slow) {
            d->age = 0;
            d->watch = WATCH_SETTLE;
            d->fromX = d->shieldX;
            d->fromZ = d->shieldZ;
            // Commit to the marked line. A sidestep buys a real opening.
            if (len < .05f) {
                dx = 0;
                dz = -1;
                len = 1;
            }
            d->toX = clamp(d->x + .93f * dx / len, -5.51f, 5.51f);
            d->toZ = clamp(d->z + .93f * dz / len, -3.91f, backLine(d));
            g->sound = WOOD_LOW;
        }
        break;
    case WATCH_SETTLE:
        if (d->age >= 56 + slow) {
            d->watch = WATCH_RUN;
            d->age = 0;
            g->sound = WHIRL;
        }
        break;
    case WATCH_RUN: {
        float a = d->age / 36.f;
        d->shieldX = d->fromX + (d->toX - d->fromX) * a;
        d->shieldZ = d->fromZ + (d->toZ - d->fromZ) * a;
        if (dist(d->shieldX - d->x, d->shieldZ - d->z) < 1.12f)
            contactAtFork(g, false);
        else if (d->age == 36)
            grounded(d);
        break;
    }
    case WATCH_REST:
        if (d->age >= d->opening + slow) {
            d->watch = WATCH_FOLLOW;
            d->age = 0;
        }
        break;
    }
}

static void archerStep(Game *g) {
    HedgeFight *d = &g->hedge;
    if (!d->cords)
        return;
    if (d->drawTime > 0) {
        --d->drawTime;
        if (d->drawTime > 104 && !d->breath) {
            float end = d->farPost ? -3.82f : 3.82f;
            d->archX += .054f * (end - d->archX);
        }
        // Drift with the root until the feet plant at the solid line.
        // After that, the angle must match exactly what was telegraphed.
        if (d->drawTime > 54)
            d->archX = clamp(d->archX + carry(d, d->archX, 3.59f), -5.17f, 5.17f);
        if (d->drawTime == 104) {
            // A walking dog gives a distinct early warning. Venn's
            // pennant shows the bolt's final line before it locks.
            if (g->p.pets & WALKIES) {
                d->pet = 46;
                tell(g, SHARP_FRIEND, WOOF);
            } else
                g->sound = RUSTLE;
        }
        if (d->drawTime >= 54 && d->drawTime <= 104) {
            d->aimX = d->x;
            d->aimZ = d->z;
            if (d->drawTime == 54)
                g->sound = WOOD_HIGH;
        }
        if (!d->drawTime && !d->shot) {
            d->shot = 169;
            d->shotX = d->archX;
            d->shotZ = 3.59f;
            float dz = d->aimZ - d->shotZ, dx = d->aimX - d->shotX;
            float length = dist(dx, dz);
            if (length < .08f) {
                dx = 0;
                dz = -1;
                length = 1;
            }
            d->vx = dx / length;
            d->vz = dz / length;
            d->drawTime = (d->guards ? 251 : 192) + (g->opt.mode ? 0 : 32);
            d->breath = 91;
            g->sound = WHIRL;
        }
    }
    if (d->breath == 1)
        d->farPost = !d->farPost;
    if (!d->shot)
        return;
    float v = d->frost ? .092f : .174f;
    d->shotX += d->vx * v;
    d->shotZ += d->vz * v;
    --d->shot;
    if (d->guards && !d->flash && dist(d->shotX - d->shieldX, d->shotZ - d->shieldZ) < .87f) {
        d->shot = 0;
        disarm(g, 0);
        tell(g, BACKSHOT, STEEL);
    } else if (dist(d->x - d->shotX, d->z - d->shotZ) < .51f) {
        d->shot = 0;
        contactAtFork(g, true);
    } else if (fabsf(d->shotX) > 6.6f || d->shotZ < -4.8f || d->shotZ > 4.58f)
        d->shot = 0;
}

// A direct shot past the shield needs an actual line between the trees.
static bool shieldBetween(const HedgeFight *d) {
    if (!d->guards)
        return false;
    float dx = d->archX - d->x, dz = 3.59f - d->z;
    float sx = d->shieldX - d->x, sz = d->shieldZ - d->z;
    float length = dx * dx + dz * dz;
    if (length < .001f)
        return false;
    float u = (sx * dx + sz * dz) / length;
    return u > 0 && u < 1 && dist(sx - u * dx, sz - u * dz) < .88f;
}
float woodReach(const Save *p) {
    float range = p->weapon == MAUL    ? 2.35f
                  : p->weapon == STAFF ? 3.23f
                  : p->weapon == BOW   ? 7.2f + .2f * stringExtra(bowLimb(p))
                                       : 1.93f;
    return range - (p->sundrift & LENS_FITTED ? .33f : 0);
}
static void cutStrap(Game *g, Cmd c) {
    HedgeFight *d = &g->hedge;
    if (d->delay || d->dodge || d->stun || d->guard || d->cast)
        return;
    if (c.hit & (A | Y | R)) {
        d->draw = 0;
        hand(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    }
    int weapon = g->p.weapon;
    if (weapon == BOW) {
        if (c.held & X) {
            if (d->draw < 120)
                ++d->draw;
            if (d->draw == pullTime(bowLimb(&g->p)))
                g->sound = WOOD_HIGH;
            return;
        }
        if (!d->draw)
            return;
        int pull = d->draw;
        d->draw = 0;
        if (pull < pullTime(bowLimb(&g->p))) {
            tell(g, HOLD_AIM, WOOD_LOW);
            return;
        }
        d->bolt = 14;
    } else if (!(c.hit & X))
        return;
    d->swung = weapon == MAUL ? 26 : weapon == BOW ? 12 : 16;
    d->delay = weapon ? weaponDelay(&g->p, weapon) : 26;
    float range = woodReach(&g->p);
    float guard = dist(d->shieldX - d->x, d->shieldZ - d->z);
    float archer = dist(d->archX - d->x, 3.59f - d->z);
    bool force =
        weapon == MAUL && d->guards && !d->flash && d->watch == WATCH_SETTLE && d->age >= 24;
    bool canHit = barkOpen(d, 0) || force;
    bool clear = !shieldBetween(d);
    if (canHit && guard <= range && (!barkOpen(d, 1) || guard < archer || !clear))
        d->aim = 0;
    else if (barkOpen(d, 1) && archer <= range && clear)
        d->aim = 1;
    else {
        int reason = barkOpen(d, 1) && !clear     ? IN_WAY
                     : (canHit || barkOpen(d, 1)) ? SHORT_REACH
                                                  : NO_OPENING;
        tell(g, reason, WHIRL);
        return;
    }
    disarm(g, d->aim);
}

static void footwork(Game *g, Cmd c) {
    HedgeFight *d = &g->hedge;
    tick(&d->delay);
    tick(&d->dodge);
    tick(&d->stun);
    tick(&d->safe);
    tick(&d->swung);
    tick(&d->breath);
    tick(&d->flash);
    tick(&d->shock);
    tick(&d->cast);
    tick(&d->cool);
    tick(&d->cuff);
    tick(&d->parry);
    tick(&d->notice);
    tick(&d->frost);
    tick(&d->glow);
    tick(&d->vine);
    tick(&d->pet);
    tick(&d->bolt);
    float x = c.x, z = c.z;
    if (c.held & (LEFT | RIGHT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float n = dist(x, z);
    if (n < .145f)
        x = z = 0;
    if (n > 1) {
        x /= n;
        z /= n;
    }
    float drift = carry(d, d->x, d->z);
    if ((c.hit & B) && !d->delay && !d->cast && !d->stun && !d->dodge) {
        d->dx = x * .214f;
        d->dz = n < .145f ? -.214f : z * .214f;
        d->dodge = 16;
        d->delay = 39;
        d->draw = 0;
        g->sound = WHIRL;
        if ((g->p.tallrain & (SLIP_KNOT | SHOES_ON)) == SLIP_KNOT && drift * x > .01f) {
            d->delay = d->dodge;
            tell(g, LEAN_IN, WHIRL);
        }
    }
    if ((c.held & L) && !(d->dodge || d->cast || d->swung || d->stun)) {
        if (d->guard < 240)
            ++d->guard;
        d->draw = 0;
    } else
        d->guard = 0;
    float speed = d->stun ? 0 : d->guard || d->draw ? .052f : d->swung ? .031f : .096f;
    if (g->p.tallrain & SHOES_ON) {
        if (drift)
            drift *= .15f;
        else
            speed *= .82f;
    }
    if (d->guard && drift && (g->p.tallrain & FAST_KNOT))
        drift = speed = 0;
    float dx = d->dodge ? d->dx : speed * x;
    float dz = d->dodge ? d->dz : speed * z;
    d->x = clamp(d->x + dx + drift, -5.73f, 5.73f);
    d->z = clamp(d->z + dz, -4.12f, 3.36f);
    float speedNow = dist(dx, dz);
    d->stride = fmodf(d->stride + speedNow * 1.73f, 2 * PI);
    d->pace += .29f * (speedNow - d->pace);
    if (speedNow > .01f)
        d->heading = atan2f(dx, dz);
    if (!d->swung)
        d->aim = !d->guards || (barkOpen(d, 1) && !barkOpen(d, 0));
    d->face = atan2f((d->aim ? d->archX : d->shieldX) - d->x, (d->aim ? 3.59f : d->shieldZ) - d->z);
}

// Resolve a charge against the advertised line first. Once it lands,
// let the player slide around the shield instead of standing inside it.
// At the edge slide along the rail. A roll can pass straight through.
static void makeRoom(HedgeFight *d, float x, float z, float reach) {
    float dx = d->x - x, dz = d->z - z;
    float gap = dist(dx, dz);
    if (gap >= reach)
        return;
    if (gap < .001f) {
        dx = 0;
        dz = z > 0 ? -1 : 1;
        gap = 1;
    }
    float u = x + dx * reach / gap, v = z + dz * reach / gap;
    d->x = clamp(u, -5.73f, 5.73f);
    d->z = clamp(v, -4.12f, 3.36f);
    if (v != d->z) {
        float delta = d->z - z;
        float side = sqrtf(fmaxf(0, reach * reach - delta * delta));
        float sign = fabsf(x) + side > 5.73f ? -x : dx;
        d->x = x + copysignf(side, sign);
    } else if (u != d->x) {
        float delta = d->x - x;
        float side = sqrtf(fmaxf(0, reach * reach - delta * delta));
        float sign = z + side > 3.36f || z - side < -4.12f ? -z : dz;
        d->z = z + copysignf(side, sign);
    }
}

// A roll can end between two trees against the rail. If the second
// correction would push the traveler back into the first, step just
// outside the nearer end of the two overlapping footprints.
static void leaveRoom(HedgeFight *d) {
    const float front = 1.22f, back = .97f;
    if (d->guards)
        makeRoom(d, d->shieldX, d->shieldZ, front);
    if (!d->cords)
        return;
    makeRoom(d, d->archX, 3.59f, back);
    if (!d->guards || dist(d->x - d->shieldX, d->z - d->shieldZ) >= front - .0001f)
        return;
    float a = d->z - d->shieldZ, b = d->z - 3.59f;
    float u = sqrtf(fmaxf(0, front * front - a * a));
    float v = sqrtf(fmaxf(0, back * back - b * b));
    float left = fminf(d->shieldX - u, d->archX - v);
    float right = fmaxf(d->shieldX + u, d->archX + v);
    d->x = right > 5.73f || (left >= -5.73f && d->x - left < right - d->x) ? left : right;
}

void hedgeInput(Game *g, Cmd c) {
    if (c.hit & (START | SELECT)) {
        farstepPage(g, STEP_PAUSE);
        return;
    }
    footwork(g, c);
    cutStrap(g, c);
    if (g->foot.mode != STEP_BOUT)
        return;
    HedgeFight *d = &g->hedge;
    bool charging = d->watch == WATCH_RUN;
    moveKeeper(g);
    if (g->foot.mode == STEP_BOUT)
        archerStep(g);
    // All three use the same displacement. Slamming the shield down
    // turns the root back under them. Mirroring the phase keeps the
    // position continuous. A frozen root resists the impact.
    if (!d->frost) {
        d->clock = (d->clock + 1) % 332;
        if (charging && d->watch == WATCH_REST)
            d->clock = (166 + 332 - d->clock) % 332;
    }
    if (g->foot.mode != STEP_BOUT || d->dodge)
        return;
    leaveRoom(d);
}
