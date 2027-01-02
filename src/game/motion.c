#include "warning.h"
#include "fieldcraft.h"
#include "fieldmagic.h"
#include "awning.h"
#include "warmview.h"
#include "roster.h"
#include "hoofbeat.h"
#include "standing.h"

// Two low hurdles lift from the central posts. The broad path between
// them stays open in every state, including during a retreat.
static bool byHurdle(const Save *p, float x, float z, float r) {
    if (fabsf(z + 10.35f) > r + .07f || fabsf(x) < 1.88f - r || fabsf(x) > 4.15f + r)
        return false;
    return !(p->drove & DROVE_OPEN) || (x > 0) != !!(p->drove & DROVE_LOWER);
}

static bool besideSeat(const Save *p, float x, float z, float r) {
    const Point at = roostSeat(p);
    return fabsf(x - at.x) < .86f + r && fabsf(z - at.z) < .43f + r;
}

// These appear during play. A position from an earlier life may be
// under the table when the cottage changes hands. Let it walk out.
// A rounded edge on each end of the counter also leaves the door free.
static const struct {
    int site;
    float x, z, reach, depth;
} riverside[] = {
    {RIVER_CASE, 0, 0, .55f, .39f}, {DACE, 0, 0, 0, .32f},
    {DACE, .92f, .24f, .16f, .12f}, {DRY_KEY, 0, 0, .47f, .28f},
    {SWEET_TRAY, 0, 0, .47f, .28f}
};
static Point riverEdge(int i, float x) {
    const Site *s = sites + riverside[i].site;
    float c = s->x + riverside[i].x, half = riverside[i].reach;
    return (Point){clamp(x, c - half, c + half), s->z + riverside[i].z};
}
static bool byCounter(const Save *p, float x, float z, float radius, float high) {
    if (!riverOpen(p) || z > 25 || z < -16 || fabsf(x) > 13 || high > 2.56f)
        return false;
    for (int i = 0; i < COUNT(riverside); ++i) {
        int id = riverside[i].site;
        if ((id >= DRY_KEY && (!p->riverCase || high > 1.45f)) || (id == DACE && high > 1.7f))
            continue;
        Point c = riverEdge(i, x);
        if (closeTo(x, z, c.x, c.z, radius + riverside[i].depth))
            return true;
    }
    return false;
}
bool occupied(const Game *g,int area, float x, float z, float radius) {
    unsigned locals = roster(area)->neighbors;
    while (locals) {
        int n = takeFirst(&locals);
        Point at;
        if (residentAtSite(g, area, n, &at) && closeTo(x, z, at.x, at.z, radius + .33f))
            return true;
    }
    return otherOccupants(g, area, x, z, radius);
}

// At head height the tin is wider than the pole. With Rufus on
// the stool there is no walking space between the two. Use one
// rounded footprint for route queries and for sliding along its edge.
#define LAMP_DEPTH .34f
static float lampFoot(const Save *p, int east, const Site *lamp, float x) {
    float end = lightDriver(p, east) >= 0 ? RUFUS_SEAT : .39f;
    return clamp(x, lamp->x - .39f, lamp->x + end);
}

bool otherOccupants(const Game *g, int area, float x, float z, float radius) {
    if (g && (area == FIELD || area == BELLWATER) && lightOpen(&g->p)) {
        int east = area == BELLWATER;
        const Site *s = sites + (east ? BELLWATER_LIGHT : KETTLE_LIGHT);
        if (closeTo(x, z, lampFoot(&g->p, east, s, x), s->z, radius + LAMP_DEPTH))
            return true;
    }
    if (g && area==WEIGH_HOUSE && (g->p.thirdCup&MAUD_SAFE) &&
        closeTo(x,z,g->maud.at.x,g->maud.at.z,radius+.33f))
        return true;
    if (g && area == TOOTH_GAP && byHurdle(&g->p, x, z, radius))
        return true;
    if (g && area == DRAGON_HOUSE && besideSeat(&g->p, x, z, radius))
        return true;
    if (g && area == FIELD && (cottageBlocks(&g->p, x, z, radius) || byCounter(&g->p, x, z, radius, 0)))
        return true;
    if (g && (companyBlocks(&g->p, area, x, z, radius) || clubBlocks(&g->p, area, x, z, radius) || snowmanBlocks(&g->p, area, x, z, radius) || rivalBlocks(&g->p, area, x, z, radius) || outingBlocks(&g->p, area, x, z, radius) || roadBlocks(&g->p, area, x, z, radius) || milestoneBlocks(&g->p, area, x, z, radius) || warmBlocks(g, area, x, z, radius) || kindBlocks(g, area, x, z, radius)))
        return true;
    return g && companyAt(&g->p, area, x, z, radius);
}

// Project just the inward part of a step away from a character.
// A previous save at the exact center of a character can always step out.
static void separate(float x, float z, float *dx, float *dz, float a, float b, float radius) {
    float u = x - a, v = z - b;
    if (!closeTo(x + *dx, z + *dz, a, b, radius) || u * (*dx) + v * (*dz) >= 0)
        return;
    float d = dist(u, v);
    if (d < .001f)
        return;
    float nx = u / d, nz = v / d;
    float penetration = nx * (*dx) + nz * (*dz) + fmaxf(0, d - radius);
    if (penetration < 0) {
        *dx -= nx * penetration;
        *dz -= nz * penetration;
    }
}

void slide(int area, float *x, float *z, float dx, float dz, float radius) {
    if (!solid(area, *x + dx, *z + dz, radius)) {
        *x += dx;
        *z += dz;
        return;
    }
    // Follow a wall in the direction of the larger free component.
    bool freeX = !solid(area, *x + dx, *z, radius);
    bool freeZ = !solid(area, *x, *z + dz, radius);
    if (freeX && (!freeZ || fabsf(dx) > fabsf(dz)))
        *x += dx;
    else if (freeZ)
        *z += dz;
}

void moveTraveler(Game *g, float dx, float dz) {
    Save *p = &g->p;
    float radius = p->riding ? .49f : .32f;
    if (isleStep(g, dx, dz, radius))
        return;
    // Moored boats are no bridge until their decks make a stair.
    if (boatsStop(p, p->x + dx, p->z, 0))
        dx = 0;
    if (boatsStop(p, p->x + dx, p->z + dz, 0))
        dz = 0;
    // There is nowhere to come down between these streets, so nobody flies there.
    if (p->area != MARCH && (g->gait.gliding || g->gait.over ||
        (p->area==FIELD && g->y>1.912f && !g->attack))) {
        float x = p->x + dx, z = p->z + dz;
        float high = g->y + surface(p->area, p->x, p->z) - surface(p->area, x, z);
        if (high > 1.912f && flightClear(p->area, x, z, high) &&
            !(p->area == FIELD && high < 6.1f && (roostBlock(p, x, z, radius) || byCounter(p, x, z, radius, high)))) {
            if (!g->gait.over)
                g->gait.lastGround = (Point){p->x, p->z};
            p->x = x;
            p->z = z;
            g->gait.over = solid(p->area, x, z, .32f) || occupied(g,p->area, x, z, .32f);
            return;
        }
    }
    unsigned locals = roster(p->area)->neighbors;
    while (locals) {
        int n = takeFirst(&locals);
        Point at;
        if (residentAtSite(g, p->area, n, &at))
            separate(p->x, p->z, &dx, &dz, at.x, at.z, radius + .33f);
    }
    if ((p->area == FIELD || p->area == BELLWATER) && lightOpen(p)) {
        int east = p->area == BELLWATER;
        const Site *s = sites + (east ? BELLWATER_LIGHT : KETTLE_LIGHT);
        float at = lampFoot(p, east, s, p->x);
        // Along the straight edge, only the step across it matters.
        // Keep an older save in the gap free to walk back out.
        float along = 0;
        separate(p->x, p->z, at == p->x ? &along : &dx, &dz, at, s->z, radius + LAMP_DEPTH);
    }
    // When the six chairs arrive, let an older traveler walk out of
    // their footprint. A fresh approach should slide round the edge.
    if (p->area == FIELD && (p->table & RANG_HOME))
        separate(p->x, p->z, &dx, &dz, GREEN_TABLE_X, GREEN_TABLE_Z, radius + GREEN_TABLE_RADIUS);
    if (p->area==WEIGH_HOUSE && (p->thirdCup&MAUD_SAFE))
        separate(p->x,p->z,&dx,&dz,g->maud.at.x,g->maud.at.z,radius+.33f);
    if (p->area == FIELD && riverOpen(p) && p->z > -16 && p->z < 25 && fabsf(p->x) < 13)
        for (int i = 0; i < COUNT(riverside); ++i) {
            if (riverside[i].site >= DRY_KEY && !p->riverCase)
                continue;
            Point c = riverEdge(i, p->x);
            separate(p->x, p->z, &dx, &dz, c.x, c.z, radius + riverside[i].depth);
        }
    unsigned visitors = visitorsHere(p, p->area);
    while (visitors) {
        const Site *s = &sites[DAY_OUT + takeFirst(&visitors)];
        separate(p->x, p->z, &dx, &dz, s->x, s->z, radius + .33f);
    }
    if (p->area == BELLBOUGH) {
        Point wolf = dumplingAt(g);
        separate(p->x, p->z, &dx, &dz, wolf.x, wolf.z, 1.18f);
    }
    if (p->area == WINDMERE && !p->riding)
        separate(p->x, p->z, &dx, &dz, sites[ROWAN].x, sites[ROWAN].z, 1.11f);
    // During the dive leave enough room for a cut beyond the toes.
    float room = g->attack && g->fight.action.form == KESTREL ? 1.34f : .32f;
    for (FoeList local = foesIn(p->area); local.at != local.end; ++local.at) {
        int i = *local.at;
        Enemy *e = g->enemy + i;
        if ((e->hp > 0 || i == VESPER) && encounters[i].area == p->area)
            separate(p->x, p->z, &dx, &dz, e->x, e->z, species[encounters[i].kind].radius + room);
    }
    if(p->area==FIELD && (fabsf(p->x)>62 || p->z<-38 || p->z>86)) {
        // A crossing may stand metres above its bed. Don't lift the player
        // onto a deck through its side or let them scale the waterfall.
        float y=surface(FIELD,p->x,p->z);
        float limit=y+g->y+stepRise(dist(dx,dz));
        if(surface(FIELD,p->x+dx,p->z+dz)>limit) {
            if(surface(FIELD,p->x+dx,p->z)>limit)
                dx=0;
            if(surface(FIELD,p->x+dx,p->z+dz)>limit)
                dz=0;
        }
        if(dryBridge(p->x,p->z,0) && !dryBridge(p->x+dx,p->z+dz,0) &&
           surface(FIELD,p->x+dx,p->z+dz)+.46f<y && g->y<.64f)
            dz=0;
    }
    if (p->area == FIELD && g->y > .74f && !g->attack) {
        float x = p->x + dx, z = p->z + dz;
        float high = g->y + surface(FIELD, p->x, p->z) - surface(FIELD, x, z);
        if (overRail(x, z, radius, high) && !occupied(g, FIELD, x, z, radius)) {
            if (!g->gait.over)
                g->gait.lastGround = (Point){p->x, p->z};
            p->x = x;
            p->z = z;
            g->gait.over = true;
            return;
        }
    }
    float u = p->x, v = p->z;
    if (p->area == UNDERFAIR && (!(p->amber & FAIR_SPAN) || g->caravan.lowering) &&
        p->z + dz > -3.6f && dz > 0)
        dz = 0;
    // The postwork, seat and hurdles can move. Apply an axis at
    // a time so you can slide past, and always allow a step out.
    if ((p->area == FIELD && (p->roost & ROOST_POSTS)) || p->area == DRAGON_HOUSE || p->area == TOOTH_GAP) {
        bool (*blocked)(const Save *, float, float, float) =
            p->area == FIELD ? roostBlock : p->area == TOOTH_GAP ? byHurdle : besideSeat;
        if (!blocked(p, u, v, radius)) {
            if (blocked(p, u + dx, v, radius))
                dx = 0;
            if (blocked(p, u + dx, v + dz, radius))
                dz = 0;
        }
    }
    slide(p->area, &p->x, &p->z, dx, dz, radius);
    if (p->area != FIELD || p->x != u || p->z != v || (!dx && !dz))
        return;
    // Both axes can run into a round rock even when the stick points
    // well past its center. Project that rejected step along the tangent.
    // Never invent a sideways direction for a head-on impact.
    Point center;
    if (!groveContact(u + dx, v + dz, radius, 0, false, &center))
        return;
    float a = u - center.x, b = v - center.z, denom = a * a + b * b;
    if (denom < .0001f)
        return;
    float rate = (dz * a - dx * b) / denom;
    float x = u - b * rate, z = v + a * rate;
    if ((x - u) * dx + (z - v) * dz < .000001f || solid(FIELD, x, z, radius) ||
        occupied(g, FIELD, x, z, radius))
        return;
    float high = surface(FIELD, x, z) - surface(FIELD, u, v);
    if (high > g->y + stepRise(dist(x - u, z - v)) ||
        (dryBridge(u, v, 0) && !dryBridge(x, z, 0) && high < -.46f && g->y < .64f))
        return;
    for (FoeList local = foesIn(FIELD); local.at != local.end; ++local.at) {
        int i = *local.at;
        const Enemy *e = g->enemy + i;
        if (e->hp > 0 && encounters[i].area == FIELD &&
            closeTo(x, z, e->x, e->z, species[encounters[i].kind].radius + room))
            return;
    }
    p->x = x;
    p->z = z;
}

float targetHeight(int kind) {
    static const float center[] = {
        [HOUND] = 1.244f,    [WARDEN] = 2.057f,    [COBBLE] = .819f,   [LANTERN_MOTH] = 1.389f,
        [BRASS_OWL] = 1.34f, [CROWN_ROOK] = 1.63f, [STAR_HERON] = 2.4f,
        [SENTINEL] = 1.34f,  [WISP] = 1.36f,       [DROWNED_CAPTAIN] = 1.9f,
        [HEDGEBACK] = .9f,   [GLOAMCAP] = .95f,    [STRAW] = 1.5f,      [OLD_HEDGE] = 1.8f,
        [RATTLER] = 1.2f,    [BIG_CAP] = 1.4f,     [STILTS] = 2.1f,
        [BRIAR_KING] = 2.1f, [OLD_CORD] = 1.1f,
        [POTLING] = .6f,     [SKILLET] = 1,         [BIG_COPPER] = 1.6f,
        [CLINKER] = .7f,     [HUFFER] = 1.1f,      [COLOSSUS] = 2.2f,
        [DIMLING] = .6f,     [SNUFFER] = 1.3f,     [BIG_DIM] = 1.8f,
        [BOTTLER] = .7f,     [GLIMMER] = 1.1f,     [LOOKING] = 2,
        [TIN_GUARD] = 1.2f,  [MOTHLIGHT] = 1.3f,   [EMPTY_ARMOR] = 2,
        [SNOWLING] = .8f,    [FLURRY] = 1.3f,      [BAD_WINTER_FOE] = 2.1f,
        [SNAFFLER] = 1,       [SLINGER] = 1,       [GRUMBLE] = .7f,      [MA_SNAFFLE] = 1.9f,
        [HARROW] = 1.1f,     [SPOUT] = 1.5f,      [DRAUGHT] = 1.7f,   [HARP] = 2,
        [SPLOT] = .5f,       [PLUG] = 1.6f,
        [PAPER_DART] = .5f,  [HEADWIND] = 1.8f,
        [CANDLEWICK] = .45f,       [CHANDELIER] = 1.8f,
        [DUST_FLUFF] = .45f, [DUST_BUNNY] = 1.8f,
        [PSST] = .45f, [SHUSH] = 1.8f,
        [WATTLE] = 1.17f, [SOWER] = 1.32f, [BILLHOOK] = .89f, [TOLL_RAM] = .98f, [TOLL_BELL] = 1.34f, [BRASS_HARE] = .96f};
    _Static_assert(COUNT(center) == SPECIES, "body centers");
    return center[kind];
}

int frameOpponent(const Game *g) {
    if ((g->p.area == TOOTH_GAP || g->p.area == TOLL_CUT || g->p.area == HARES_TURN) && !inDanger(&g->p))
        return -1;
    int id = g->fight.focus;
    if (hostile(g, id))
        return id;
    id = g->fight.lastTarget;
    if ((unsigned)id < ENCOUNTERS && encounters[id].area == g->p.area && g->enemy[id].fading &&
        g->fight.impactTime)
        return id;
    return -1;
}

// The stick continues to control pitch throughout. With assistance, add
// a gentle slope correction only while an opponent is ahead of the eye.
static float sightline(const Game *g, bool snap) {
    const Save *p = &g->p;
    int id = drawing(g) ? bowTarget(g) : frameOpponent(g);
    if (g->opt.steady || !g->opt.assist)
        return 0;
    float goal = drawing(g) ? -.116f * clamp(1 - fabsf(g->pitch - .22f) * 3, 0, 1) : 0;
    const Signal *s = drawing(g) && id < 0 ? signalAim(g) : NULL;
    if ((id >= 0 || s) && !p->riding) {
        Point target = s ? s->vane : (Point){g->enemy[id].x, g->enemy[id].z};
        float dx = target.x - p->x, dz = target.z - p->z, d = fmaxf(.5f, dist(dx, dz));
        float front = (dx * sinf(p->yaw) + dz * cosf(p->yaw)) / d;
        float weight =
            clamp((front - .65f) * 3.74f, 0, 1) * clamp(((drawing(g) ? 27 : 13) - d) * .33f, 0, 1);
        float delta = surface(p->area, p->x, p->z) + 1.59f - surface(p->area, target.x, target.z) -
                      (s ? 1.36f : targetHeight(encounters[id].kind));
        // Taper the assistance as the player tilts deliberately away
        // from the default angle, particularly on steep trails.
        float manual = clamp(fabsf(g->pitch - .22f) / .41f, 0, 1);
        goal = weight * (1 - manual * manual) * clamp(atan2f(delta, d) - .22f, -.53f, .281f);
    }
    float bias = g->view.bias;
    return snap ? goal : bias + clamp((goal - bias) * .119f, -.014f, .014f);
}

// Low cast targets disappear behind the cloak at arm's length. Use the
// actual fixture, not its approach site. Keep one shoulder as we pass
// between the boats, even while the cast briefly clears the A prompt.
static float overRim(const Save *p, float s, float c, float x, float z) {
    x -= p->x;
    z -= p->z;
    float d = dist(x, z);
    float facing = (s * x + c * z) / fmaxf(.1f, d);
    return clamp((facing - .57f) * 3, 0, 1) * clamp((4.6f - d) * .42f, 0, 1);
}

// The round pot sits immediately behind each landing. Clear its rim
// while facing the island. Backing up or turning to board keeps the
// normal obstacle test, as do manual and first-person views.
static float pastThePot(const Save *p, float s, float c) {
    float z;
    switch (p->area) {
    case HALFWAY: z = halfRocks[2].z; break;
    case DRIP_END: z = seaRocks[3].z; break;
    case DAWDLE: z = yardThings[4].z; break;
    case TOPSY: z = topThings[0].z; break;
    case UM: z = umThings[0].z; break;
    default: return 0;
    }
    float d = p->z - z;
    float along = p->x * s + d * c;
    float side = p->x * c - d * s;
    return clamp((6.2f - along) * .35f, 0, 1) * clamp(along - .62f, 0, 1) *
           clamp((3.5f - fabsf(side)) * .69f, 0, 1);
}

// When walking along Saltwake's shopfronts, let the lens drift across
// the cloak towards the street. Pulling the boom straight in here
// can hide the whole traveler behind a lamp, a sign or the canvas.
static float streetShoulder(const Save *p, float s, float c, float arm, float shoulder) {
    if (fabsf(c) < .7f)
        return shoulder;
    for (int k = 0; k < nTideHouses; ++k) {
        const TideHouse *t = tideHouses + k;
        float side = fabsf(p->z - t->z);
        if (side > arm + 4)
            continue;
        float front = tideFront(t);
        float out = (p->x - t->x) * front - t->w;
        if (out <= 0 || out > arm + 2)
            continue;
        float eye = out + (shoulder * c - s) * arm * front;
        float shift = clamp((1.53f - eye) / (arm * fabsf(c)), 0, .28f);
        float blend = clamp((arm + 4 - side) * .5f, 0, 1) * clamp((fabsf(c) - .7f) * 6, 0, 1);
        shoulder += copysignf(shift * blend * fminf(1, out * 2), c * front);
    }
    return shoulder;
}

// A marked front door can be just around the corner. Look along the
// doorstep as the walker turns, before the wall takes the entire boom.
// The traveler still walks and aims along their own heading.
static float porchTurn(const Game *g, float s, float c) {
    const Save *p = &g->p;
    if (p->area != FIELD || g->fight.conflict || p->riding || g->y > .1f || drawing(g) || c > .1f)
        return 0;
    bool home = g->pin > 0 && g->pin <= nlandmarks && landmarks[g->pin - 1].site == COTTAGE;
    // The pin clears just before the doorstep. Keep the shot if the
    // traveler stops to read the prompt, until they turn away.
    if (!home && (g->pin || g->target != COTTAGE || !g->view.orbit))
        return 0;
    float across = sites[COTTAGE].x - p->x, along = sites[COTTAGE].z - p->z;
    float side = fabsf(across);
    if (side < .4f || side > 6.5f || along < -4 || along > 2 || across * s + along * c < 0)
        return 0;
    float sign = copysignf(1, across);
    float turn = clamp(atan2f(-c, sign * s) + .42f, 0, 1.22f);
    float near = clamp(6.5f - side, 0, 1) * clamp(4 + along, 0, 1) * clamp(2 - along, 0, 1);
    return sign * turn * near * clamp((sign * s + .04f) * 7, 0, 1);
}

// How far the lens can slide along a wall before it touches anything
static float roomBeside(int area, float x, float z, float u, float v, float eye, float most) {
    float room = 0;
    for (float d = .08f; room < most; d += .08f) {
        float a = x + u * d, b = z + v * d;
        if (cameraBlocked(area, a, b, eye - surface(area, a, b)) || lensPost(area, a, b, 1.5f))
            break;
        room = fminf(d, most);
    }
    return room;
}
// Something here that a lens can't be in, `up` from the ground at a height of y
static bool lensStopped(const Save *p, float x, float z, float up, float y, bool room) {
#if defined(DF_IOS_PORT)
    // In the Metal hall a solved seal folds onto the plinth. Its
    // upright silhouette must no longer pull the camera into a fight.
    // cameraBlocked still tests the base and the surrounding masonry.
    if (room && p->area==VAULT && p->puzzle==3 && up>1.28f)
        for (int i=SUN;i<=STAR;++i)
            if (closeTo(x,z,sites[i].x,sites[i].z,1.04f)) {
                room=false;
                break;
            }
#endif
    return cameraBlocked(p->area, x, z, up) ||
           (room && lensPost(p->area, x, z, up)) ||
           (p->area == FIELD && up < 6.1f && (roostBlock(p, x, z, .27f) || byCounter(p, x, z, .24f, up))) ||
           (p->area == FIELD && up < 3.2f && sunroomBlocks(p, x, z, .4f)) ||
           (p->area == DRAGON_HOUSE && y < 1.2f && besideSeat(p, x, z, .18f)) ||
           (!outside(p->area) && p->area != TRAINING &&
             y > ((inSkyworks(p->area) || p->area == NIGHT_ROOM) ? vaultRoof(p->area) - .67f
                  : places[p->area].underground                  ? 7.7f
                                                                 : 4.82f));
}
// How far back the lens can go from here before it meets something. `limit`
// comes back shorter close to Vico's awning. Every obstacle is half a meter
// wide to a lens, so a glance ahead can take bigger steps than the real thing.
static float boom(const Save *p, float px, float pz, float dx, float dz, float wanted, float focus, float slope, int grain, float *limit) {
    float target = 0, horizon = -INFINITY;
    bool market = p->area == FIELD && fabsf(px - FRUIT_X) < 11 && fabsf(pz - FRUIT_Z) < 11;
    *limit = wanted;
    // A pillar found by tools/lens.py shortens the boom, but never so far that
    // the traveler fades out. That would hide them just as well as the pillar.
    const float nearest = 1.2f;
    for (int i = 1; i <= grain; i++) {
        float d = wanted * i / grain;
        float x = px + dx * d, z = pz + dz * d;
        float h = surface(p->area, x, z), y = fmaxf(focus + slope * d, h + .45f);
        // Start easing in before a corner of Vico's awning crosses
        // the boom. At contact keep the last clear sample as for a wall.
        if (market)
            *limit = fminf(*limit, target + 3 * fmaxf(awningGap(x, z, y - h), 0));
        if (lensStopped(p, x, z, y - h, y, d > nearest + wanted / grain)) {
            // Somebody at your back is no reason to climb into your head. Go
            // over them, and anything as low, if there's room on the far side.
            if (d < 2.4f && target < .8f && !lensStopped(p, x, z, fmaxf(y - h, 1.95f), fmaxf(y, h + 1.95f), false))
                continue;
            break;
        }
        if (h > focus + slope * d + .15f)
            break;
        // Test the actual lens (including the lift above sloping ground)
        // against the steepest ray from the cloak to a nearer ridge. A
        // rising hillside behind the camera can support the full boom.
        if (p->area == FIELD) {
            float cloak = focus - .94f;
            if (y - cloak < horizon * d)
                break;
            horizon = fmaxf(horizon, (h + .45f - cloak) / d);
        }
        target = d;
    }
    // Only real contact should force the eye right up to the traveler.
    return market ? fminf(target, fmaxf(1.55f, *limit)) : target;
}
void updateCamera(Game *g, bool snap) {
    const Save *p = &g->p;
    Camera *view = &g->view;
    float s = sinf(p->yaw), c = cosf(p->yaw);
    float baseY = surface(p->area, p->x, p->z) + (p->riding ? 2.05f : 1.45f);
    float wings = g->gait.spread;
    float focus = baseY + g->y * (g->opt.steady ? .07f : .64f);
    // Steady view still needs to follow a long slope. Keep the body
    // in the frame after a second jump or a drop below the ridge.
    if (p->secondFire && g->y > 0)
        focus = fmaxf(focus, baseY + g->y - (g->opt.steady ? .77f : .41f));
    float aim = drawing(g) ? 1 : 0;
    if (!snap)
        aim = view->aim + clamp(aim - view->aim, -.048f, .055f);
    view->aim = aim;
    if (g->opt.firstPerson) {
        float bias = sightline(g, snap);
        *view = (Camera){.x = p->x,
                         .y = baseY + .14f + g->y,
                         .z = p->z,
                         .bias = bias,
                         .aim = aim,
                         .pitch = clamp(g->pitch + bias, -.493f, .86f)};
        return;
    }
    view->bias = aim > 0 ? sightline(g, snap) : 0;
    if (g->opt.steady)
        aim = 0;
    // Raise the boom a little in close quarters. Small creatures and the
    // markings at their feet otherwise disappear behind the cloak.
    float lift = 0, orbit = 0, rise = 0;
    int id = frameOpponent(g);
    if (!g->opt.steady && (g->fight.conflict || p->area == TRAINING) && id >= 0) {
        const Enemy *e = &g->enemy[id];
        float d = dist(e->x - p->x, e->z - p->z);
        lift = clamp((9.f - d) * .25f, 0, 1);
#if defined(DF_IOS_PORT)
        // The first run can start twelve metres away. Let the usual
        // shoulder assist show the machine before it leaves the row.
        if (p->area==CROOKED_FIELD && id==HOLLOW_FOES+OLD_HARROW && g->opt.assist &&
            !e->pulse && (e->wind || e->drive))
            lift=fmaxf(lift,clamp((13.f-d)*.48f,0,1));
#endif
        // Swing the camera around the shoulder when a close opponent is
        // ahead. Never steer the character, aim or movement from the view.
        float front = (s * (e->x - p->x) + c * (e->z - p->z)) / fmaxf(.01f, d);
        float close = lift * clamp((front - .32f) / .48f, 0, 1);
        if (g->opt.assist) {
            // A foe passing to the left would disappear behind the
            // traveler's head. Add some shoulder room on that side.
            float left = (s * (e->z - p->z) - c * (e->x - p->x)) / fmaxf(.01f, d);
            orbit = close * (.526f + clamp(.82f * left, 0, .327f));
        }
        if (encounters[id].kind == WARDEN || id == ROOK || id == VESPER) {
            rise = close * (id == VESPER ? .84f : .53f);
            lift *= .52f;
        }
    }
    // The last copper pot can be quiet long before the battle music
    // ends. Ease above the short row as we turn towards the corner.
    if (p->area == INN_CELLAR && (p->inn & BEAT_COPPER) && id < 0 && g->opt.assist && !g->opt.steady) {
        const Site *cask = sites + CELLAR_CASK;
        float near = clamp((6.2f - dist(p->x - cask->x, p->z - cask->z)) * .24f, 0, 1);
        lift = 1.9f * near;
        rise = .22f * near;
    }
    float berth = 0;
    if (!g->opt.steady && g->opt.assist && !p->riding && !g->fight.conflict) {
        float close = 0;
#if defined(DF_IOS_PORT)
        // A small guest can vanish behind the cloak. Use the ordinary
        // assisted orbit while approaching the shelf, before and after
        // the action. Losing the prompt shouldn't flick the camera back.
        if (p->area>=SWEET_SHOP && p->area<=CLOCK_ROOM) {
            int house=p->area-SWEET_SHOP;
            const Site *perch=sites+KITTEN+house;
            // Look past the action marker towards the wall. A broad
            // cosine falloff keeps a slow drag turning in the player's
            // chosen direction on both edges of the orbit.
            float x=perch->x+copysignf(.62f,perch->x)-p->x,z=perch->z-p->z;
            float d=dist(x,z), face=(s*x+c*z)/fmaxf(.94f,d);
            float t=clamp((4.65f-d)*.5f,0,1);
            float near=t*t*(3-2*t)*clamp((face-.14f)/.86f,0,1);
            // The wardrobe is already above the traveler's head.
            // Its lip calls for height, with a much smaller arc.
            orbit=(house==CAT_HOUSE ? .21f : .55f)*near;
            lift=(house==TOR_HOUSE ? .73f : house==CAT_HOUSE ? .15f : .46f)*near;
            rise=(house==CAT_HOUSE ? .68f : .29f)*near;
            if (house==CAT_HOUSE || house==TALLA_HOUSE) {
                // Clear the cloak for the feather and the stew. Keep
                // both assists continuous when the prompt changes from
                // the table to the bread bin or back to the wardrobe.
                bool toy=house==CAT_HOUSE;
                float dx=(toy ? -2.1f : DF_STEW_X)-p->x,dz=(toy ? -3.56f : DF_STEW_Z)-p->z;
                float range=dist(dx,dz);
                float front=(s*dx+c*dz)/fmaxf(.8f,range);
                float room=clamp((4.2f-range)*.59f,0,1);
                float angle=room*room*(3-2*room)*clamp((front-.06f)/.94f,0,1);
                orbit=fmaxf(orbit,.738f*angle);
                lift=fmaxf(lift,(toy ? 1.21f : .74f)*angle);
            }
        } else if (p->area==DRIPPING_POOL && settledIt(p,THE_SPOUT) &&
            !g->enemy[HOLLOW_FOES+THE_SPOUT].fading && !drawing(g)) {
            const Site *bucket=sites+HOLLOW_REST+THE_SPOUT;
            float near=overRim(p,s,c,bucket->x,bucket->z);
            orbit=.795f*near;
            lift=1.27f*near;
        } else
#endif
        if (p->area == TIDE_ROOM && !(p->calls & TIDE_DONE)) {
            float near = overRim(p, s, c, 0, 3.75f);
            orbit = .79f * near;
            lift = 1.22f * near;
        } else if (p->area == LONG_HALL && !atTable(p)) {
            float near = overRim(p, s, c, sites[QUILL].x, QUILL_DESK_Z);
            // Give the lens room to clear the paperwork on the way out.
            const CryptWall *desk = hallWalls + CLERK_COUNTER;
            float counter = clamp((5 - dist(p->x - desk->x, p->z - desk->z)) * .45f, 0, 1);
            lift = fmaxf(.96f * near, .62f * counter);
            orbit = .85f * near;
            rise = .42f * counter;
        } else if ((p->area == LOWER_GEAR || p->area == UPPER_GEAR) && practiceOpen(p)) {
            bool high = p->area == UPPER_GEAR;
            if (!high || (p->watchfire & LOWER_STAMP)) {
                const Site *rail = sites + (high ? UPPER_RAIL : LOWER_RAIL);
                float near = overRim(p, s, c, rail->x, rail->z + .73f);
                orbit = .69f * near;
                // Clear the rail as it passes between us and the traveler.
                float back = overRim(p, -s, -c, rail->x, rail->z + .73f);
                lift = 1.19f * back;
                rise = .33f * near + .42f * back;
            }
        } else if (p->area == CHOIR_LOFT || p->area == CROCUS_RUN) {
            bool prism = p->area == CHOIR_LOFT;
            const Site *at = sites + (prism ? LEAD_PRISM : COOL_ROOT);
            float near = overRim(p, s, c, at->x, at->z);
            orbit = (prism ? .68f : .49f) * near;
            lift = (prism ? .88f : 1.68f) * near;
            if (!prism) {
                // Look over the arching root when turning back to the beds.
                float bed = clamp((4 - dist(p->x - at->x, p->z - at->z)) * .52f, 0, 1);
                lift = fmaxf(lift, 1.72f * bed);
                rise = .51f * bed;
            }
        } else if (p->area == TREASURE_HALL || p->area == MILL_ROOM) {
            // Leave the key, dancers and miller in view while walking up.
            // Barley stands a pace behind the address where we can speak.
            bool box = p->area == TREASURE_HALL;
            const Site *at = sites + (box ? MUSIC_BOX : BARLEY_KEEPER);
            float near = overRim(p, s, c, at->x, at->z + (box ? 0 : 1));
            orbit = (box ? .78f : .59f) * near;
            lift = (box ? 1.39f : .52f) * near;
        } else if (p->area == BELLBOUGH) {
            close = overRim(p, s, c, RAIN_TUB_X, RAIN_TUB_Z);
            if (schoolSite(p, FROST_RILL))
                close = fmaxf(close, overRim(p, s, c, PAPER_BOAT_X, PAPER_BOAT_Z));
        } else if (p->area == EMBERFALL && schoolSite(p, STEAM_VALVE))
            close = overRim(p, s, c, OLD_VALVE_X, OLD_VALVE_Z);
        else if (p->area == OSIER_TOWN && !rowing(g))
            close = overRim(p, s, c, sites[DIVER_JETTY].x, sites[DIVER_JETTY].z);
        else if (p->area == GLASS_COAST && !rowing(g))
            close = .59f * overRim(p, s, c, sites[ANDARNA].x, sites[ANDARNA].z);
        else if (p->area == TOOTH_GAP && !(p->drove & (DROVE_SILENT | DROVE_PIN)))
            close = overRim(p, s, c, sites[WIND_REED].x, -10.86f);
        else if (p->area == FIELD && p->lid && !rowing(g)) {
            // The handle sits below a traveler's chin. Follow the same
            // small arc at either end of its trip, even between prompts.
            int fixture = p->lid & LID_LEVEL ? ONION_BENCH : DUCK_PRESS;
            if (lidStands(p, fixture)) {
                // More height than orbit here. A full swing puts the
                // fruit awning between the lens and the forge.
                float near = overRim(p, s, c, sites[fixture].x, sites[fixture].z);
                lift = fmaxf(lift, .91f * near);
                close = (fixture == DUCK_PRESS ? .33f : .54f) * near;
            }
        }
        // These two exits put a tall flat wall at the back of the lens.
        // Show the boardwalk over the rail at Osier. At the Making
        // Shed turn toward the stalls instead. Raising the eye there
        // would push the coat you just stitched below the prompt.
        if (p->area == SNOW_FAIR) {
            const Site *door = sites + SHED_DOOR;
            float wall = overRim(p, -s, -c, door->x, door->z);
            orbit = .39f * wall;
            lift = .24f * wall;
        } else if (p->area == OSIER_TOWN && !rowing(g)) {
            const Site *door = sites + LAKE_DOOR + 2;
            float wall = overRim(p, -s, -c, door->x, door->z);
            rise = .57f * wall;
            lift = 1.16f * wall;
        }
        berth = pastThePot(p, s, c);
        if (berth > 0) {
            lift = .65f * berth;
            orbit = .59f * berth;
            rise = .18f * berth;
        }
        lift = fmaxf(lift, .83f * close);
        orbit = fmaxf(orbit, .512f * close);
    }
    // From a standing eye the whole chorus could hide behind a cloak.
    // Only while actually watching. L still goes right down to the bank.
    if (!g->opt.steady && g->neighbors.looking && !g->fight.conflict &&
        haunts[g->neighbors.looking - 1].kind == PUDDLE_FROG) {
        float interested = g->neighbors.act;
        lift = fmaxf(lift, clamp((.362f - g->pitch) * 4.52f, 0, 1.53f) * interested);
        orbit = fmaxf(orbit, .46f * interested);
    }
    // Frame a large resting creature above the traveler's shoulder.
    if (!g->opt.steady && p->area == SPINE) {
        float x = sites[RIME].x - p->x, z = sites[RIME].z - p->z;
        float d = dist(x, z);
        float facing = clamp((x * s + z * c) / fmaxf(1, d), 0, 1);
        lift = fmaxf(lift, 1.56f * clamp((17 - d) * .097f, 0, 1) * facing);
    }
    // Ease over one shoulder when facing the pictures outside Ivi's house.
    if (p->area == FIELD && g->opt.assist && !g->opt.steady && !g->fight.conflict &&
        fabsf(p->z - sites[IVI_FRAMES].z) < 5 && framesOpen(p)) {
        const Site *e = sites + IVI_FRAMES;
        float x = e->x - p->x, z = e->z + 1.1f - p->z;
        float d = dist(x, z), face = (x * s + z * c) / fmaxf(.5f, d);
        float near = clamp((4.7f - d) * .4f, 0, 1) * clamp((face - .72f) * 5, 0, 1);
        if (z > .25f) {
            orbit = fmaxf(orbit, .82f * near);
            rise = fmaxf(rise, .37f * near);
        }
    }
    // See the back row over Ivi's easel when looking along the path.
    // Use the usual boom easing. Turning away gives the camera back.
    if (p->area == HOP_HILL && !g->opt.steady && kindRowUp(g)) {
        const Site *e = sites + KIND_PICTURE;
        float near = clamp((5 - dist(p->x - e->x, p->z - e->z)) * .28f, 0, 1);
        float group = near * clamp((c - .65f) * 3, 0, 1);
        lift = fmaxf(lift, group * .78f);
        rise = fmaxf(rise, group * .35f);
    }
    // Sight over the shoulder while following the antlers, with no
    // turn assist. A player facing away keeps the ordinary view.
    if (!g->opt.steady && p->area == BLACKROOT && g->stag.active) {
        float x = g->stag.at.x - p->x, z = g->stag.at.z - p->z;
        float range = dist(x, z), ahead = clamp((x * s + z * c) / fmaxf(.1f, range), 0, 1);
        rise = fmaxf(rise, .68f * ahead * clamp((14 - range) * .14f, 0, 1));
    }
    // Keep the eclipse and both wingtips above the near shoulder.
    if (p->area == MERIDIAN && !g->opt.steady) {
        const Enemy *e = g->enemy + VESPER;
        float range = dist(e->x - p->x, e->z - p->z);
        float facing = clamp(((e->x - p->x) * s + (e->z - p->z) * c) / fmaxf(1, range), 0, 1);
        rise = fmaxf(rise, facing * (.72f + .89f * clamp(1 - range / 11, 0, 1)));
        lift *= .23f;
    }
    // Show the pools of light and the hiding place in the same frame.
    // One gentle rise for the search. No change to steering or aim.
    if (p->area == DARK_BIT && g->skyful.hiding && !g->opt.steady)
        lift = 3;
    float porch = g->opt.assist && !g->opt.steady && !orbit ? porchTurn(g, s, c) : 0;
    orbit += porch;
    lift *= 1 - aim;
    orbit = orbit * (1 - aim) + .382f * aim;
    rise = rise * (1 - aim) + .126f * aim;
    view->lift = snap ? lift : view->lift + clamp(lift - view->lift, -.024f, .036f);
    view->pitch = clamp(g->pitch + view->lift * .221f + view->bias * aim, -.49f, .86f);
    float swing = clamp((orbit - view->orbit) * .129f, porch ? -.029f : -.014f,
                        porch ? .029f : .022f);
    view->orbit = snap ? orbit : view->orbit + swing;
    if (fabsf(view->orbit - orbit) < .0001f)
        view->orbit = orbit;
    view->rise = snap ? rise : view->rise + clamp(rise - view->rise, -.026f, .034f);
    focus += view->rise;
    // Trace a short boom from the shoulder, letting low objects pass below
    // the lens. Pull in immediately and ease back after clearing the wall.
    float wanted = p->riding ? 5.85f : 4.45f - aim * 1.57f;
    wanted -= .87f * berth * (1 - aim);
    if (!g->opt.steady)
        wanted += wings * wings * (3 - 2 * wings) * 1.566f;
    if (p->area == MERIDIAN && !g->opt.steady)
        wanted += 1.17f * (1 - aim);
    float turnRoom = 0;
    if (!g->opt.steady && g->attack && g->fight.action.form == SUNWHEEL) {
        float t = forms[SUNWHEEL].duration - g->attack;
        turnRoom = clamp(t / 16, 0, 1) * clamp(((float)WHEEL_LAND - t) / 12, 0, 1);
        turnRoom = turnRoom * turnRoom * (3 - 2 * turnRoom);
        wanted += turnRoom * .711f;
    }
    // Two or more foes need a wider frame than one.
    float crowd = 0;
    if (!g->opt.steady && g->fight.conflict && p->area != MERIDIAN && p->area != TRAINING)
        crowd = clamp((foesNear(g, 9) - 1) * .55f, 0, 1.1f) * (1 - aim);
    view->crowd = snap ? crowd : view->crowd + clamp(crowd - view->crowd, -.012f, .022f);
    wanted += view->crowd;
    float slope = tanf(view->pitch);
    float side = p->area == DARK_BIT ? fminf(view->lift, .5f) : view->lift;
    float shoulder = .115f + .163f * side + .248f * aim;
    shoulder *= (1 - .657f * turnRoom) * (1 - wings * .87f);
    if (p->area == MERIDIAN)
        shoulder += .191f * (1 - aim);
    float oblique = p->yaw - view->orbit;
    s = sinf(oblique);
    c = cosf(oblique);
    if (p->area == FIELD && p->x > 23 && p->x < 85 && p->z < -545 && p->z > -630 && g->y < 3) {
        float street = streetShoulder(p, s, c, wanted, shoulder);
        shoulder += (street - shoulder) * (1 - aim) * clamp(3 - g->y, 0, 1);
    }
    float dx = -s + shoulder * c, dz = -c - shoulder * s;
    if (p->area == WARM_ROCK)
        wanted = warmArm(g, dx, dz, wanted);
    if ((p->area == FIELD || p->area == BELLWATER) && lightOpen(p)) {
        int east = p->area == BELLWATER;
        const Site *lamp = sites + (east ? BELLWATER_LIGHT : KETTLE_LIGHT);
        float x = lamp->x - p->x, z = lamp->z - p->z;
        if (fabsf(x) < 10 && fabsf(z) < 10 && g->y < 3.2f) {
            wanted = tangentArm(x, z, .84f, dx, dz, wanted);
            if (lightDriver(p, east) >= 0)
                wanted = tangentArm(x + RUFUS_SEAT, z, .61f, dx, dz, wanted);
        }
    }
    float bottom = baseY - .98f, limit;
    float target = boom(p, p->x, p->z, dx, dz, wanted, focus, slope, 27, &limit);
    // Look where this walk is going and start coming in before a wall gets
    // here. Once a long way ahead, and again closer to, in case they've turned.
    // Only a surprise is ever sudden.
    const float step = .19f;
    float turning = snap ? 0 : clamp(remainderf(oblique - view->was, 2 * PI), -.06f, .06f);
    view->was = oblique;
    view->now = (view->now + 1) % LOOK_AHEAD;
    view->near[view->now] = INFINITY;
    // Whoever stops isn't going there any more. Often they've stopped to talk.
    bool going = !snap && (g->gait.speed > .3f || fabsf(turning) > .002f);
    for (int i = 0; i < LOOK_AHEAD && !going; i++)
        view->near[i] = INFINITY;
    if (going)
        for (int ahead = LOOK_AHEAD - 1; ahead > 0; ahead -= 10) {
            float far = g->gait.speed * DT * ahead, bend = oblique + turning * ahead, close;
            float s2 = sinf(bend), c2 = cosf(bend);
            float x = p->x + sinf(g->gait.heading) * far, z = p->z + cosf(g->gait.heading) * far;
            // They'll be stopped by whatever it is, so there's no use asking what's behind it
            for (int k = 0; k < 3 && far > .3f && (solid(p->area, x, z, .3f) || occupied(g, p->area, x, z, .3f)); k++) {
                far = k < 2 ? far / 2 : 0;
                x = p->x + sinf(g->gait.heading) * far;
                z = p->z + cosf(g->gait.heading) * far;
            }
            float climb = surface(p->area, x, z) - surface(p->area, p->x, p->z); // Up the hill with them
            view->near[(view->now + ahead) % LOOK_AHEAD] =
                boom(p, x, z, -s2 + shoulder * c2, -c2 - shoulder * s2, wanted, focus + climb, slope, 14, &close);
        }
    for (int i = 1; i < LOOK_AHEAD; i++)
        target = fminf(target, fmaxf(view->near[(view->now + i) % LOOK_AHEAD], 1.2f) + step * i);
    // Brushing past a post or the corner of a wall takes a tick or two. Hurry in
    // instead of leaping, and never stop inside it. Anything broader is a wall.
    if (!snap && target < view->arm - .4f) {
        float at = view->arm - .4f, thick = 0;
        for (float d = target + .1f; d < view->arm && thick < 1; d += .1f) {
            float x = p->x + dx * d, z = p->z + dz * d, h = surface(p->area, x, z), y = fmaxf(focus + slope * d, h + .45f);
            if (lensStopped(p, x, z, y - h, y, true)) {
                thick += .1f;
                if (d > at - .15f)
                    at = target;
            }
        }
        if (thick > 0 && thick < .85f)
            target = at;
    }
    if (!snap && target > view->arm)
        target = fminf(target, view->arm + clamp((target - view->arm) * .115f, .045f, .16f));
    view->arm = target;
    // A wall can take most of the boom in one tick. Changing the lens
    // just as abruptly makes the hedge appear to lunge at the player.
    float wide = 0;
    if (target < 3.76f && lift > 0 && id >= 0 && !g->opt.steady && signedDanger(p->area))
        wide = clamp((3.76f - target) / 2.48f, 0, 1) * clamp(view->lift, 0, 1) * (1 - aim);
    view->widen = snap || g->opt.steady ? wide : view->widen + clamp(wide - view->widen, -.014f, .024f);
    view->x = p->x + dx * target;
    view->z = p->z + dz * target;
    // Coming through a door there's a wall at their back, and from that close a
    // head of hair hides the whole room. Step to one side and look past it.
    float aside = 0;
    if (!outside(p->area) && !p->riding && !g->fight.conflict && !g->opt.steady && target > .5f)
        aside = .3f * target * clamp((3 - target) / 1.3f, 0, 1) * (1 - aim);
    if (aside > .05f) { // The right, unless something's standing there
        float eye = focus + slope * target;
        float right = roomBeside(p->area, view->x, view->z, c, -s, eye, aside);
        float left = right < .6f * aside ? roomBeside(p->area, view->x, view->z, -c, s, eye, aside) : 0;
        aside = left > right + .1f ? -left : right;
    }
    view->aside = snap ? aside : view->aside + clamp(aside - view->aside, -.02f, .02f);
    // Crossing over, or squeezed by a wall. Never go through it to get there.
    float hand = view->aside < 0 ? -1 : 1;
    view->aside = hand * roomBeside(p->area, view->x, view->z, hand * c, -hand * s, focus + slope * target, fabsf(view->aside));
    view->x += c * view->aside;
    view->z -= s * view->aside;
    bottom = fmaxf(bottom, surface(p->area, view->x, view->z) + .45f);
    view->y = fmaxf(bottom, focus + slope * target);
}

// A low leap with two push-off ticks and a two-tick catch. Both the
// displacement and boot placement are evaluated from this curve.
float evadeDistance(float age) {
    float t = clamp(age / (float)EVADE_TICKS, 0, 1);
    return 2.674f * t * t * (3 - 2 * t);
}

// Follow the stick through a rail at a run, even with the camera swung
// to one side. The wood needs to intersect the intended path. Running
// along the fence or through an opening must not trigger a leap.
static bool runningAtRail(const Save *p, float dx, float dz) {
    float x = p->x, z = p->z;
    const Relief *page = reliefAt(blockX(x), blockZ(z));
    if (!page || !page->rails)
        return false;
    float reach = p->riding ? .49f : .32f;
    for (int k = page->rails; railRefs[k]; k++) {
        const SplitRail *b = rails + railRefs[k]-1;
        float length = dist(b->dx,b->dz);
        float turn = b->dx*dz-b->dz*dx;
        if (fabsf(turn) < .42f * length * dist(dx,dz))
            continue;
        float u = b->x - x, v = b->z - z;
        float t = (v*b->dx-u*b->dz)/turn; // seconds until crossing
        if (t < 0 || t > .416f)
            continue;
        float q = (dx*v-dz*u) / turn;
        if (q*length > -reach && (q-b->count)*length < reach)
            return true;
    }
    return false;
}

// Running, the sword swings round behind you and stays there through a jump or
// a roll. It's back in front before the first cut could land.
void trailBlade(Game *g) {
    float *trail = &g->gait.trail;
    bool ready = g->attack || g->shield || g->fight.brace;
    if (g->dodge && !ready)
        return;
    bool running = g->y > 0 ? *trail > .5f : g->gait.speed > 5.6f;
    *trail = ready ? fmaxf(0, *trail - .25f) : clamp(*trail + (running ? 1 / 13.f : -1 / 13.f), 0, 1);
}

static void jump(Game *g, Cmd c, bool vault) {
    trailBlade(g);
    if (g->attack && g->fight.action.form == KESTREL) {
        int t = forms[KESTREL].duration - g->attack + 1; // contact resolves after travel
        if (t <= DIVE_LAND) {
            float y = diveHeight(g->fight.action.dive, t);
            g->vy = t == DIVE_LAND ? 0 : (y - g->y) / DT;
            g->y = y;
            g->gait.spread = fmaxf(0, g->gait.spread - .177f);
            g->gait.bank *= .746f;
            if (t == DIVE_LAND) {
                g->gait.landing = 12;
                g->gait.folded = g->gait.secondJump = false;
            }
            return;
        }
        if (t < DIVE_RECOVER)
            c.hit &= ~Y;
    }
    if (g->gait.landing)
        --g->gait.landing;
    if (g->gait.updraft)
        g->gait.updraft--;
    if (g->attack && (g->fight.action.form == GREAT_TOLL || g->fight.action.form == STARWEAVE ||
                      g->fight.action.form == SUNWHEEL)) {
        c.hit &= ~Y;
        g->gait.queueJump = 0;
    }
    if ((c.hit & Y) && g->y > 0 && !g->gait.secondJump && !g->p.riding && outside(g->p.area) &&
        bears(&g->p, UPDRAFT)) {
        g->gait.secondJump = true;
        g->gait.updraft = 27;
        g->gait.queueJump = 0;
        g->vy = 5.61f;
        tally(&g->p, LEDGER_JUMPS, 1);
        g->sound = BIRD;
    } else if ((c.hit & Y) || vault)
        g->gait.queueJump = 6;
    if (g->gait.queueJump) {
        if (!g->y && !g->dodge) {
            const WindFlower *spring = onLily(&g->p);
            bool rail = vault || (g->p.area == FIELD && railBlocks(g->p.x, g->p.z, 3.2f, 0));
            g->vy = airy(g->p.area) ? ISLE_JUMP * (fedOn(&g->p, GIGGLE_PIE) ? 1.12f : 1) : spring ? 10.26f : rail ? 7.79f : fedOn(&g->p, GIGGLE_PIE) ? 6.7f : 6;
            tally(&g->p, LEDGER_JUMPS, 1);
            if (rail)
                g->sound = RUSTLE;
            if (spring)
                g->sound = BIRD;
            g->gait.landing = g->gait.queueJump = 0;
        } else
            --g->gait.queueJump;
    }
    windLift(g, c);
    if (g->gait.gliding)
        return;
    g->y += g->vy * DT;
    if (g->y <= 0) {
        if (g->vy < -3) {
            g->sound = LAND;
            g->gait.landing = 12;
        }
        g->gait.folded = g->gait.secondJump = false;
        g->gait.updraft = 0;
        g->y = g->vy = 0;
    }
}

// The meter and the press must agree, including the free landing.
float rollStamina(const Game *g) {
    const Save *p = &g->p;
    float rollCost = p->outfit == STORMWEAVE ? 18.f : 25.f;
    if (keepsake(p, RATTLEBRIAR))
        rollCost *= 2 / 3.f;
    if (wardensPlate(p))
        rollCost += 7;
    rollCost *= dodgeEase(p) * (fedOn(p, HUSH_PIE) ? .67f : 1);
    if (g->fight.glide && styleReady(p, GLASS_WALKER) && !p->riding)
        rollCost = 0;
    return rollCost;
}

void travel(Game *g, Cmd c) {
    Save *p = &g->p;
    Locomotion *m = &g->gait;
    float x = c.x * cosf(p->yaw) + c.z * sinf(p->yaw), z = c.z * cosf(p->yaw) - c.x * sinf(p->yaw);
    float magnitude = dist(x, z);
    if (magnitude > .001f) {
        x /= magnitude;
        z /= magnitude;
    } else
        x = z = 0;
    magnitude = fminf(magnitude, 1);
    float rollCost = rollStamina(g);
    // A press during a quick cut waits for the edge to pass, however early it
    // came. The long techniques only remember a late one.
    bool early = m->queueDodge && iceHolds(g);
    if (m->queueDodge && !early && !(g->attack && forms[g->fight.action.form].duration <= 30))
        --m->queueDodge;
    if ((c.hit & B) && !p->riding && !g->dodge) {
        m->queueDodge = 10;
        g->dashX = magnitude > .1f ? x : -sinf(p->yaw);
        g->dashZ = magnitude > .1f ? z : -cosf(p->yaw);
    }
    if (drawing(g) && m->queueDodge && g->energy >= rollCost && !g->y)
        lowerBow(g);
    // Recover into a defensive action as soon as the active frames end.
    if (g->attack && ((c.held & L) || (m->queueDodge && g->energy >= rollCost && !g->y))) {
        const Technique *move = forms + g->fight.action.form;
        int age = move->duration - g->attack;
        bool lift =
            g->attackId == MAUL && age < (g->fight.action.form == GREAT_TOLL ? NOTE_CLOSE : 11);
        int release = g->fight.action.form == KESTREL     ? DIVE_RECOVER
                      : g->fight.action.form == SUNWHEEL  ? WHEEL_LAND
                      : g->fight.action.form == STARWEAVE ? WEAVE_LAND
                                                          : move->through;
        if (age >= release || lift) {
            if (lift)
                g->cool = 8;
            Handling *h = &g->fight.hand;
            h->form = g->fight.action.form;
            h->age = move->duration - g->attack;
            h->recovery = FOLLOW_THROUGH;
            g->attack = 0;
            g->fight.action.buffer = g->fight.action.queued = 0;
        }
    }
    if (m->queueDodge && !iceHolds(g) && g->energy >= rollCost && !g->dodge && !g->attack && !p->riding && !g->y) {
        m->queueDodge = 0;
        g->energy -= rollCost;
        g->fight.action.rollPaid = rollCost;
        g->fight.glide = 0;
        g->sound = RUSTLE;
        g->dodge = EVADE_TICKS;
        m->landing = 0;
    }
    if (g->energy >= 22 || !(c.held & SPRINT))
        g->tired = false;
    bool dodging = g->dodge != 0, guard = (c.held & L) != 0;
    float v = p->riding ? 7.8f : fedOn(p, BLUSHING_CAKE) ? 4.75f : 4.4f;
    if (fedOn(p, MARROW_BOAT) && p->hp > 0 && p->hp < 100 && g->tick % 180 == 0) // Twenty in a minute
        p->hp++;
    if (dodging) {
        // Short anticipation, a forceful push, then a controlled recovery.
        int age = EVADE_TICKS - g->dodge;
        v = (evadeDistance(age + 1) - evadeDistance(age)) / DT;
        --g->dodge;
        x = g->dashX;
        z = g->dashZ;
        magnitude = 1;
    } else if (!guard && !g->attack && !m->gliding && (c.held & SPRINT) && magnitude > .2f &&
               g->energy > 1 && !g->tired) {
        bool post = p->outfit == POST_RIDER && !p->riding;
        v = p->riding ? GALLOP_SPEED : post ? 7.3f * 1.12f : 7.3f;
        float cost = .32f - .025f * rank(p, EXPLORING) - (p->tales & STRIDER ? .058f : 0);
        if (fedOn(p, LONG_NOODLES))
            cost *= .67f;
        if (fedOn(p, BLUSHING_CAKE) && !p->riding)
            v *= 1.08f;
        // A second leap makes the wind last longer. Even repeated
        // jumps in the lightest kit must still spend some stamina.
        if (!p->riding && bears(p, UPDRAFT))
            cost *= 1 - windSaving(markDepth(p, EXPLORING), m->secondJump) * .01f;
        g->energy -= p->riding ? .181f : post ? cost * .75f : cost;
        if (g->energy <= 1)
            g->tired = true;
    } else
        g->energy = fminf(100, g->energy + .24f + (fedOn(p, BEANS_ON_TROUT) ? .12f : 0) + (treasured(p, ACORN_NO) ? .05f : 0) + (thanked(p, THE_DRAUGHT) ? .06f : 0) + (following(p, HARE) ? .033f * bond(p, HARE) : 0));
    g->mana = fminf(100, g->mana + (p->outfit == GLASSBINDER ? .24f : .16f) + (fedOn(p, STAR_JAM) ? .08f : 0) + (treasured(p, KNOWING_FISH) ? .035f : 0) +
                             (following(p, BELLWING) ? .014f * bond(p, BELLWING) : 0));
    float turn = 0;
    // Up on a wind lily lines up the traveller as well as the camera.
    // A fresh stick direction always takes priority over the short pivot.
    if (magnitude > .054f || fabsf(c.turn) > .05f || g->attack || dodging || guard || g->y)
        m->lineUp = 0;
    bool aligning = m->lineUp > 0;
    if (aligning)
        --m->lineUp;
    if (!g->attack && !dodging && (magnitude > .054f || guard || aligning)) {
        float target = guard || aligning ? p->yaw : atan2f(x, z);
        float delta = remainderf(target - g->face, 2 * PI);
        float rate = m->gliding && (c.held & Y) && !guard ? .086f : .32f;
        turn = clamp(delta, -rate, rate);
        g->face = remainderf(g->face + turn, 2 * PI);
    }
    m->turn += .257f * (turn / .32f - m->turn);
    if (drawing(g))
        v *= .37f;
    else if (guard && !dodging)
        v *= .52f;
    else if (g->attack && !dodging && !g->y)
        v *= g->attackId == MAUL ? .34f : g->attackId == SWORD ? .64f : .48f;
    if (g->attack && g->fight.action.form == GREAT_TOLL) {
        int age = forms[GREAT_TOLL].duration - g->attack;
        if (age >= NOTE_CLOSE - 3 && age <= forms[GREAT_TOLL].through)
            v = 0;
    }
    if (g->attack && g->fight.action.form == SUNWHEEL) {
        int t = forms[SUNWHEEL].duration - g->attack;
        v *= clamp(fmaxf((6 - t) / 6.f, (t - 31) / 7.f), 0, 1);
    }
    if (g->attack && g->fight.action.form == STARWEAVE) {
        int t = forms[STARWEAVE].duration - g->attack;
        v *= clamp(fmaxf((13 - t) / 7.f, (t - WEAVE_LAST - 1) / 8.f), 0, 1);
    }
    bool vault = p->area == FIELD && !g->y && !dodging && !guard && !g->attack &&
                 !drawing(g) && magnitude > .56f && (p->riding || (c.held & SPRINT)) &&
                 runningAtRail(p, v * magnitude * x, v * magnitude * z);
    jump(g, c, vault);
    if (m->gliding) {
        x = sinf(g->face);
        z = cosf(g->face);
        v = 7.76f;
    }
    if (g->attack && g->fight.action.form == KESTREL) {
        int t = forms[KESTREL].duration - g->attack + 1;
        if (t <= DIVE_LAND) {
            // Use the same wall sliding, actor separation and bounds as walking.
            float step = diveReach(t) - diveReach(t - 1);
            moveTraveler(g, sinf(g->face) * step, cosf(g->face) * step);
            m->speed = m->push = g->stride = 0;
            g->moving = 0;
            return;
        }
        v *= clamp((t - DIVE_RECOVER) / 7.f, 0, 1);
    }
    // Don't keep drifting after the player lets go near a door or ledge.
    float speed = v * magnitude;
    float prior = m->speed;
    if (!dodging && !p->riding)
        speed = fminf(speed, prior + (g->y ? .81f : 1.446f));
    float ox = p->x, oz = p->z;
    moveTraveler(g, speed * x * DT, speed * z * DT);
    if (m->gliding)
        g->y += g->vy * DT;
    if ((m->gliding || m->over || (p->area==FIELD && g->y>0)) && groundWing(g, ox, oz))
        return;
    float dx = p->x - ox, dz = p->z - oz, len = dist(dx, dz);
    g->moving = len > .001f;
    if (g->moving)
        m->heading = atan2f(dx, dz);
    m->speed = len / DT;
    if (dodging) {
        // The next ground contact resumes from a quiet stance, not the
        // middle of a running cycle. Keep the velocity for collision tests.
        m->push *= .64f;
        g->stride = fmaxf(0, g->stride - .187f);
        if (!g->dodge && !g->y) {
            g->walk = 0;
            if (p->weapon == SWORD && bears(p, SLIP_EDGE))
                g->fight.action.slip = LANDING_REPLY + (markDepth(p, BLADES) ? 8 : 0);
            if (!g->sound)
                g->sound = FOOT;
        }
        return;
    }
    m->push += .26f * (clamp((m->speed - prior) * .55f, -1, 1) - m->push);
    float target =
        p->riding ? clamp(m->speed / GALLOP_SPEED, 0, 1) : clamp(m->speed * .176f, 0, 1.19f);
    if (guard || g->attack)
        g->stride += clamp(target - g->stride, -.066f, .101f);
    else
        g->stride += clamp(target - g->stride, -.162f, .178f);
    float w = g->walk;
    if (!g->y && len > 0) {
        if (p->riding) {
            g->walk = nextStride(w, len, 1, g->stride);
        } else {
            float direction = m->heading - g->face;
            WalkCycle cycle = walkCycle(m->speed, g->stride, sinf(direction), cosf(direction));
            g->walk = fmodf(w + len * (2 * PI / fmaxf(.04f, cycle.distance)), 2 * PI);
        }
    }
    if (!g->sound && !g->y && !dodging && g->moving && ((int)(g->walk / PI) != (int)(w / PI)))
        g->sound = FOOT;
}
