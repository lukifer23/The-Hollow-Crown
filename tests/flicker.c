#ifdef NDEBUG
#undef NDEBUG
#endif

#include "catalogues.h"
#include "rig.h"
#include "country.h"
#include "dungeon.h"
#include "interface.h"
#include "trades.h"
#include "room.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

extern int printCount;
void fishTank(const Game *g);
void showScene(const Game *g);
void showOff(const Game *g);
void fathomsPitch(const Game *g);
void fishingStools(const Game *g);

// Two colors painted on exactly the same spot take turns being in front, and
// the wall flashes as somebody walks by. This looks for them in every room,
// every house in the village, the cottage, the club and the landmarks.
//
//   flicker [part parts]     one share of the work, so that several can run at once
//   flicker show AREA        the worst of one place
typedef struct {
    V n, lo, hi, p[3];
    float d, size;
    int color[3];
} SceneFace;
typedef struct {
    V at;
    float size;
    int a, b;
} Clash;
static SceneFace facets[60000];
static int count;
static int country = FIELD; // Whose ground it stands on
static float wide, deep; // How far anybody can be from the middle

static V minus(V a, V b) {
    return (V){a.x - b.x, a.y - b.y, a.z - b.z};
}
static V cross(V a, V b) {
    return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static V along(V a, V d, float s) {
    return (V){a.x + d.x * s, a.y + d.y * s, a.z + d.z * s};
}
static V blend(const SceneFace *f, float x, float y, float z) {
    return along(along((V){f->p[0].x * x, f->p[0].y * x, f->p[0].z * x}, f->p[1], y), f->p[2], z);
}
static bool covers(const SceneFace *f, V q, float thick) {
    if (fabsf(dot(f->n, q) - f->d) > thick)
        return false;
    for (int i = 0; i < 3; i++)
        if (dot(cross(minus(f->p[(i + 1) % 3], f->p[i]), minus(q, f->p[i])), f->n) < 1e-5f)
            return false;
    return true;
}
static int westFirst(const void *a, const void *b) {
    float x = ((const SceneFace *)a)->lo.x, y = ((const SceneFace *)b)->lo.x;
    return (x > y) - (x < y);
}
static void gather(void) {
    count = 0;
    for (int i = 0; i + 2 < nv; i += 3) {
        SceneFace f = {0};
        for (int k = 0; k < 3; k++)
            f.p[k] = (V){verts[i + k].x, verts[i + k].y, verts[i + k].z};
        V n = cross(minus(f.p[1], f.p[0]), minus(f.p[2], f.p[0]));
        float l = sqrtf(dot(n, n));
        if (l < 2e-4f)
            continue;
        f.size = l / 2;
        f.n = (V){n.x / l, n.y / l, n.z / l};
        f.d = dot(f.n, f.p[0]);
        f.lo = f.hi = f.p[0];
        for (int k = 1; k < 3; k++) {
            f.lo = (V){fminf(f.lo.x, f.p[k].x), fminf(f.lo.y, f.p[k].y), fminf(f.lo.z, f.p[k].z)};
            f.hi = (V){fmaxf(f.hi.x, f.p[k].x), fmaxf(f.hi.y, f.p[k].y), fmaxf(f.hi.z, f.p[k].z)};
        }
        f.color[0] = verts[i].r, f.color[1] = verts[i].g, f.color[2] = verts[i].b;
        assert(count < COUNT(facets));
        facets[count++] = f;
    }
    qsort(facets, count, sizeof *facets, westFirst);
}
// Could anybody see this spot? Look out from it, and see how far that gets.
static bool visible(V q, V n, float low) {
    V u = cross(n, fabsf(n.y) < .9f ? (V){0, 1, 0} : (V){1, 0, 0});
    u = along((V){0}, u, 1 / sqrtf(dot(u, u)));
    V v = cross(n, u);
    int open = 0;
    for (int look = 0; look < 18; look++) {
        float side = look % 2 ? 1 : -1, r = look > 1 ? .9f : 0, a = look / 2 * PI / 4;
        V d = along(along((V){n.x * side, n.y * side, n.z * side}, u, r * cosf(a)), v, r * sinf(a));
        d = along((V){0}, d, 1 / sqrtf(dot(d, d)));
        V next = along(q, d, .06f);
        if ((d.y < -.35f && q.y < low + 1.6f) || fabsf(next.x) > wide || fabsf(next.z) > deep || next.y < low - .05f)
            continue;
        bool shut = false;
        for (int i = 0; i < count && !shut; i++) {
            const SceneFace *f = facets + i;
            float k = dot(f->n, d), s = fabsf(k) < 1e-5f ? 0 : (f->d - dot(f->n, q)) / k;
            shut = s > .004f && s < 1.6f && covers(f, along(q, d, s), .01f);
        }
        open += !shut;
    }
    return open > 2;
}
static int bigger(const void *a, const void *b) {
    float x = ((const Clash *)a)->size, y = ((const Clash *)b)->size;
    return (x < y) - (x > y);
}
static float worst, total;
static int failed;
static int scans;
static float allowed = .2f; // Treasures are small, and get looked at closely
static void scan(const char *name, bool outdoors, int show) {
    ++scans;
    printCount = 0; // Whoever was in the last place has taken their face with them
    static Clash found[9000];
    const float near = .0002f; // With 24 bits, enough at the far end of the longest hall
    int n = 0;
    float sum = 0;
    gather();
    if (show)
        printf("%s: %d faces\n", name, count);
    assert(count || allowed > .1f); // An empty place never flashes, and proves nothing
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count && facets[j].lo.x <= facets[i].hi.x + near; j++) {
            const SceneFace *a = facets + i, *b = facets + j;
            if (b->lo.y > a->hi.y + near || a->lo.y > b->hi.y + near || b->lo.z > a->hi.z + near || a->lo.z > b->hi.z + near ||
                fabsf(dot(a->n, b->n)) < .9995f || abs(a->color[0] - b->color[0]) + abs(a->color[1] - b->color[1]) + abs(a->color[2] - b->color[2]) < 30)
                continue;
            const SceneFace *s = a->size < b->size ? a : b, *o = s == a ? b : a;
            V in[21];
            int hits = 0, seen = 0, tried = 0;
            for (int u = 1; u < 8; u++)
                for (int w = 1; w < 8 - u; w++) {
                    V q = blend(s, u / 8.f, w / 8.f, 1 - (u + w) / 8.f);
                    if (covers(o, q, near))
                        in[hits++] = q;
                }
            if (!hits || s->size * hits / 21 < fminf(.004f, allowed))
                continue;
            for (int k = 0; k < hits; k += 1 + hits / 6, tried++)
                seen += visible(in[k], s->n, !outdoors ? 0 : country == FIELD ? ground(in[k].x, in[k].z) : countryGround(country, in[k].x, in[k].z));
            if (seen && n < COUNT(found)) {
                found[n] = (Clash){in[0], s->size * hits / 21 * seen / tried, a->color[0] << 16 | a->color[1] << 8 | a->color[2], b->color[0] << 16 | b->color[1] << 8 | b->color[2]};
                sum += found[n++].size;
            }
        }
    qsort(found, n, sizeof *found, bigger);
    if (n && found[0].size > worst)
        worst = found[0].size;
    total += sum;
    bool bad = (n && found[0].size > allowed) || sum > 4.5f;
    if (bad || (show && n))
        printf("%s: %d clashes, %.2f square metres\n", name, n, sum);
    for (int k = 0; k < n && k < (show ? show : bad ? 6 : 0); k++)
        printf("  %.3f at %.2f %.2f %.2f   %06x and %06x\n", found[k].size, found[k].at.x, found[k].at.y, found[k].at.z, found[k].a, found[k].b);
    failed += bad;
}
// Whatever opening a hiding place adds has to be somewhere that can be seen.
// The chalk pictures were once a finger's width inside their stones.
static SceneFace shut[20000];
static int shutCount;
static void somethingToSee(const char *name, const Site *s) {
    // From a few steps off, on the side that most people come from
    float y = surface(s->area, s->x, s->z), way = outside(s->area) ? atan2f(-s->x, 24 - s->z) : s->x > 0 ? -PI / 2 : PI / 2;
    V from = {s->x + 2.6f * sinf(way), y + 1.7f, s->z + 2.6f * cosf(way)};
    int added = 0, seen = 0;
    for (int i = 0; i < count; i++) {
        const SceneFace *f = facets + i;
        V at = blend(f, .34f, .33f, .33f), d = minus(at, from);
        bool old = f->size < .0004f || fabsf(dot(f->n, d)) < .05f; // Nothing edge on
        for (int k = 0; k < shutCount && !old; k++)
            old = !memcmp(shut[k].p, f->p, sizeof f->p);
        if (old)
            continue;
        added++;
        bool hidden = false;
        for (int j = 0; j < count && !hidden; j++) {
            const SceneFace *o = facets + j;
            float k = dot(o->n, d), t = fabsf(k) < 1e-5f ? 0 : (o->d - dot(o->n, from)) / k;
            hidden = t > .01f && t < .996f && covers(o, along(from, d, t), .01f);
        }
        seen += !hidden;
    }
    if (seen < 30)
        printf("%s opens, and %d of %d new faces can be seen\n", name, seen, added);
    assert(seen >= 30);
}
// The same directions appear on one line at x=48 on the board and
// x=55 in a copied lead. Use the generated font advances in both cases.
void portraitWidths(void);
static void noticeWidths(void) {
    portraitWidths();
    for (int k=0;k<2;++k) {
        const Save p = {.tales = k ? PIPES : 0};
        for (int id=Q_VANISHED; id<QUEST_COUNT; ++id) {
            const char *line = leadAction(&p,id);
            if (line && textWidth(line,0)>530)
                fprintf(stderr,"Too wide on the board (%d) %s\n",textWidth(line,0),line);
            assert(!line || textWidth(line,0)<=530);
        }
    }
    // Both renameable walkers take at most six letters. The only
    // longer fixed label is checked alongside the household names.
    const char *leaders[]={"Wwwwww", "Stellum", "Sasha", "On my own"};
    for (int n=0; n<COUNT(leaders)+NEWCOMERS; ++n) {
        char reply[112];
        const char *name=n<COUNT(leaders)?leaders[n]:newNames[n-COUNT(leaders)];
        snprintf(reply,sizeof reply,"Y   Let %s answer the last one",name);
        assert(textWidth(reply,0)<=548);
    }
    for (int id=0;id<SIDE_NOTICES;++id) {
        const SideNotice *notice=sideNotice(id);
        assert(notice && notice->action && textWidth(notice->action,0)<=530);
    }
}
// A sampled controller frame can miss a face at the edge of the screen,
// or never pass a particular animal. Inspect those meshes in isolation.
// Keep the long motion sweeps in poses and the camera-offset tests in twice.
static void inReach(const char *family, const char *name, int id, int pose) {
    char line[112];
    snprintf(line, sizeof line, "%s %d %s pose %d", family, id, name, pose);
    assert(nv > 90 && !(nv % 3));
    scan(line, false, 0);
}

static void movingFaces(void) {
    static Game crowd;
    crowd.page = PLAY;
    crowd.p.hp = 100;
    wide = deep = 1e9f;
    allowed = .001f; // An exposed patch as small as 10 cm² at speaking distance.
    int start = scans;
    for (int i = 0; i < RESIDENTS; ++i) {
        int id = actorSite(i);
        Site s = sites[id];
        crowd.p.area = s.area;
        for (int k = 0; k < 4; ++k) {
            crowd.tick = crowd.poseTime = 53 * k + 11;
            float facing = k * 1.5f;
            eye = (V){2 * sinf(facing), 1.5f, 2 * cosf(facing)};
            crowd.p.x = s.x + eye.x;
            crowd.p.z = s.z + eye.z;
            updateNeighbors(&crowd, true);
            nv = printCount = 0;
            villager(&crowd, id, (V){0}, crowd.folk[i].facing, 2);
            inReach("Neighbor", s.name, id, k);
        }
    }
    eye = (V){0, 1.5f, -2.5f};
    for (int i = 0; i < KINDS; ++i)
        for (int k = 0; k < 4; ++k) {
            float t = k * .71f;
            nv = printCount = 0;
            wildModel(i, (V){0}, PI + t, t, t, k / 3.f, 1, (Point){0}, 1 - k / 3.f);
            inReach("Animal", kinds[i].name, i, k);
        }
    for (int id = 0; id < SPECIES; ++id)
        for (int k = 0; k < 4; ++k) {
            const Species *s = species + id;
            float t = .3f + k * .67f;
            Enemy foe = {.state = k == 0 ? CHASE : k == 3 ? RECOVER : WARNING,
                         .speed = k ? 0 : s->speed, .walk = t, .yaw = PI - t,
                         .windLength = s->windup, .wind = k == 1 ? s->windup : k == 2 ? 1 : 0,
                         .wait = k == 3 ? s->rest : 0};
            nv = printCount = 0;
            if (id == STAR_HERON) {
                crowd.p.area = MERIDIAN;
                crowd.p.keeper = SAW_HERON | k;
                crowd.poseTime = 33 * k;
                crowd.enemy[VESPER] = foe;
                crowd.enemy[VESPER].windLength = 84;
                crowd.enemy[VESPER].move = k % 3;
                vesperModel(&crowd);
            } else
                opponent(&foe, id, (V){0}, t, (Point){0});
            inReach("Opponent", "", id, k);
        }
    assert(scans - start == 4 * (RESIDENTS + KINDS + SPECIES));
    printf("Checked %d close views of %d residents, %d field animals and %d opponents\n",
           scans - start, RESIDENTS, KINDS, SPECIES);
}

// Named visitors also use the traveler's rig. Exercise every outfit
// alongside each kind of equipment, both loose and in hand.
static void travelingFaces(void) {
    static Game actor;
    actor.page = PLAY;
    actor.p.hp = 100;
    wide = deep = 1e9f;
    allowed = .001f;
    eye = (V){0, 1.5f, -3};
    int start = scans;
    for (int i = 0; i < noutfits; i++) {
        actor.p.outfit = outfits[i].id;
        for (int k = 0; k < COUNT(gear); ++k) {
            actor.p.weapon = actor.attackId = gear[k].id;
            actor.p.style = (k + i) % HAIRCUTS;
            actor.p.coat = (k + 3 * i) % DYES_COAT;
            actor.p.hair = (k + 2 * i) % DYES_HAIR;
            actor.p.features = (k + i) % FEATURES;
            actor.p.skin = (k + i) % SKIN_TONES;
            int form = k == 0 ? SWEEP_OUT : k == 1 ? DRAW_BOW : k == 2 ? KINDLE : SWING_BELL;
            actor.fight.action.form = form;
            for (int moving = 0; moving < 2; ++moving) {
                actor.attack = moving ? forms[form].duration / 2 : 0;
                actor.poseTime = i * 11 + 29 * k + 43 * moving;
                nv = printCount = 0;
                traveler(&actor, (V){0}, PI - .34f * k);
                inReach("Outfit", outfits[i].name, i, 2 * k + moving);
            }
        }
    }
    for (int pet = 0; pet < ALL_PETS; ++pet)
        for (int k = 0; k < 4; ++k) {
            actor.respond = k & 1;
            actor.p.pets = k < 2 ? 0 : 7 * MET_PET;
            actor.poseTime = k * 37;
            nv = printCount = 0;
            petSitting(&actor, pet);
            inReach("Pet", "", pet, k);
        }
    assert(scans - start == 2 * COUNT(gear) * noutfits + 4 * ALL_PETS);
    printf("Checked %d close views of %d outfits with %d weapons and %d pet portraits\n",
           scans - start, noutfits, (int)COUNT(gear), ALL_PETS);
}

// A retained block must keep every face. A model drawn just for this
// view needs the same near faces, in the same colors and winding.
static void modelFaces(void) {
    V old = eye;
    Vertex all[36];
    nv = 0;
    box3(1, 2, 3, .3f, .6f, .2f, 0xebe1a7);
    assert(nv == COUNT(all));
    memcpy(all, verts, sizeof all);
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++)
            for (int z = -1; z <= 1; z++) {
                eye = (V){1 + 4 * x, 2.3f + 4 * y, 3 + 4 * z};
                nv = 0;
                viewedBox(1, 2, 3, .3f, .6f, .2f, 0xebe1a7);
                bool visible[] = {z < 0, x > 0, x < 0, z > 0, y > 0, y < 0};
                int next = 0;
                for (int i = 0; i < 6; i++)
                    if (visible[i] || !(x || y || z)) {
                        assert(next + 6 <= nv);
                        assert(!memcmp(verts + next, all + 6 * i, 6 * sizeof(Vertex)));
                        next += 6;
                    }
                assert(next == nv);
            }
    eye = (V){1, 2.3f, 2.7f}; // The near plane can cut the leading face.
    nv = 0;
    viewedBox(1, 2, 3, .3f, .6f, .2f, 0xebe1a7);
    assert(nv == COUNT(all) && !memcmp(verts, all, sizeof all));
    nv = 0;
    eye = old;
    puts("PASS solid model from 26 directions, inside and across the near plane");
}

int main(int argc, char **argv) {
    static Game g;
    bool one = argc == 3 && !strcmp(argv[1], "show");
    int part = argc == 3 && !one ? atoi(argv[1]) : 0, parts = argc == 3 && !one ? atoi(argv[2]) : 1, turn = 0, places_ = 0, only = one ? atoi(argv[2]) : -1;
    // A release checks the board as soon as its font and native build
    // are ready. Keep both passes for a direct run or a geometry probe.
    if (argc == 2 && !strcmp(argv[1], "--board")) {
        noticeWidths();
        puts("PASS both lead variants, companion names and side notice widths");
        return 0;
    }
    if (argc != 2 || strcmp(argv[1], "--geometry"))
        noticeWidths();
    modelFaces();
    lensScale = 1;
    g.p = (Save){.hp = 100, .cottage = 127, .club = 0x1e3c79, .patch = 0xb9ce949, .barrow = 0x110462};
#define MINE(id) (one ? only == (id) : turn++ % parts == part)
    for (int a = 1; a < AREAS; a++) {
        if (outside(a) || a == KITE_SEA || !places[a].name || !MINE(a))
            continue;
        nv = 0;
        room(a);
        wide = places[a].width + .1f, deep = places[a].depth + .1f;
        scan(places[a].name, false, one ? 20 : 0);
        places_++;
    }
    wide = deep = 1e9f;
    if (MINE(100)) {
        nv = 0;
        cottageOutside(&g.p);
        scan("Your cottage", true, one ? 20 : 0);
        nv = 0;
        eye = (V){21, 2, -29};
        clubScene(&g);
        scan("Muddy Knees", true, one ? 20 : 0);
        places_ += 2;
    }
    for (int z = -112; z < 112; z += 16)
        if (MINE(101)) {
            for (int x = -112; x < 112; x += 16) {
                nv = 0;
                villageCell(x, z);
                for (int i = 0; i < nhouses; i++) // Each house is kept by itself. See scenery.c.
                    if (i != COTTAGE_HOUSE && houses[i].x >= x && houses[i].x < x + 16 && houses[i].z >= z && houses[i].z < z + 16)
                        house(i);
                char name[40];
                snprintf(name, sizeof name, "Brindlewick %d %d", x, z);
                scan(name, true, one ? 6 : 0);
            }
            places_++;
        }
    for (int a = 0; a < AREAS; a++) {
        if (!outside(a) || !MINE(200 + a))
            continue;
        nv = 0;
        country = a;
        buildLandmarks(a);
        scan(places[a].name, true, one ? 20 : 0);
        country = FIELD;
        places_++;
    }
    if (MINE(300)) { // The town by the sea, and the doors in it
        int done[8], n = 0;
        for (int k = 0; k < SALT_CALLS; k++) {
            const Site *s = sites + CALL_DOOR + k;
            int i = blockX(s->x), j = blockZ(s->z), old = 0;
            for (int m = 0; m < n; m++)
                old |= done[m] == i * 1000 + j;
            if (old)
                continue;
            done[n++] = i * 1000 + j;
            nv = 0;
            tidePage(i, j, false);
            scan("Saltwake", true, one ? 20 : 0);
            places_++;
        }
    }
    if (MINE(301)) { // And the doors in the tree
        nv = 0;
        country = BELLBOUGH;
        bellboughCell(0, (int)floorf(TREE_COURT_Z / 16.f) * 16);
        scan("The Common Tree", true, one ? 20 : 0);
        places_++;
    }
    if (MINE(302)) { // Everything on show, a guest to see it, and the way down
        allowed = .012f;
        g.p.flags |= DEED;
        g.p.arms = SAW_CELLAR | MET_VELVET | 0xff;
        g.p.oddities = (1 << ODDITIES) - 1;
        g.p.keeping = SET_BITS & ~SOCKS_OFF;
        g.p.area = TREASURE_HALL;
        wide = places[TREASURE_HALL].width + .1f, deep = places[TREASURE_HALL].depth + .1f;
        for (int day = 0; day < 8; day++) {
            nv = 0;
            g.p.sunrises = day;
            treasureScene(&g);
            scan("Treasures on show", false, one ? 20 : 0);
        }
        wide = deep = 1e9f;
        g.p.area = HOME;
        g.p.x = -2.7f, g.p.z = -2.6f;
        nv = 0;
        cellarHatch(&g);
        scan("The hatch", false, one ? 20 : 0);
        places_ += 2;
    }
    if (MINE(303)) { // Every hiding place, shut and open
        allowed = .012f;
        for (int k = 0; k < PROPS; k++) {
            const Site *s = sites + ODD_PLACE + k;
            for (int open = 0; open < 2; open++) {
                g.p = (Save){.hp = 100, .area = s->area, .x = s->x, .z = s->z - 1.4f, .weapon = MAUL, .flags = ARMED};
                g.trove.open = open ? k + 1 : 0, g.trove.openFor = 99;
                nv = 0;
                country = s->area;
                eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 4};
                troveOutdoors(&g);
                scan(s->name, true, one ? 20 : 0);
                if (open && propAsks(k) != ASKS_FROST) // Ice is only ice
                    somethingToSee(s->name, s);
                shutCount = count;
                assert(count < COUNT(shut));
                memcpy(shut, facets, count * sizeof *facets);
            }
            country = FIELD;
            places_++;
        }
    }
    if (MINE(304)) { // Izzy's station in every sort of weather, and the box in the cellar
        allowed = .012f;
        static const int day[] = {0, 0, 3, 8, 8, 13}, hour[] = {4, 7, 6, 6, 10, 2};
        for (int k = 0; k < COUNT(day); k++) {
            g.p = (Save){.hp = 100, .area = FIELD, .x = sites[IZZY_BARR].x, .z = sites[IZZY_BARR].z + 2, .sunrises = day[k], .clock = hour[k] * 60 * MINUTE_TICKS, .weapon = SWORD, .flags = ARMED};
            g.p.skies = (MET_IZZY - 1) | MET_IZZY | OWNS_UMBRELLA | (k == 4 ? 3u << SNOW_ROLLED | 2u << SNOWMEN : k == 3 ? 1u << SNOW_ROLLED : 0);
            nv = 0;
            country = FIELD;
            eye = (V){g.p.x, surface(FIELD, g.p.x, g.p.z) + 2, g.p.z + 3};
            weatherStation(&g);
            umbrella((V){g.p.x, surface(FIELD, g.p.x, g.p.z), g.p.z}, 0, 1.6f, 0xd2503c, 0xffe09a, 1);
            scan("The weather station", true, one ? 20 : 0);
            places_++;
        }
        g.p = (Save){.hp = 100, .area = TREASURE_HALL, .x = 0, .z = 4.6f, .heardTunes = TEST_TUNES, .boxTune = 3, .weapon = SWORD, .flags = ARMED | DEED};
        nv = 0;
        country = TREASURE_HALL;
        eye = (V){0, 2, 4};
        musicBox(&g);
        scan("The musical box", false, one ? 20 : 0);
        country = FIELD;
        places_++;
    }
    if (MINE(305)) { // Four friends, whatever they're up to
        allowed = .012f;
        g = (Game){.page = PLAY};
        for (int k = 0; k < BIRD_MOODS + DOG_MOODS; k++) {
            g.p = (Save){.hp = 100, .area = k < BIRD_MOODS ? BIG_ROOM : BACK_YARD, .x = 3, .z = -3, .clock = 9000, .weapon = SWORD, .flags = ARMED | DEED, .pets = 15u * MET_PET};
            placePets(&g);
            g.poseTime = 77 + 31 * k;
            g.pets.bird.mood = k % BIRD_MOODS;
            g.pets.cat.mood = k % CAT_MOODS;
            g.pets.dog.mood = k % DOG_MOODS;
            g.pets.dog.pace = k % 2;
            g.pets.dog.happy = k % 3 * 20;
            country = g.p.area;
            eye = (V){0, 2, 0};
            nv = 0;
            if (k < BIRD_MOODS)
                bigRoomScene(&g);
            else
                backYardScene(&g);
            scan(k < BIRD_MOODS ? "The big room, lived in" : "The yard, with a dog in it", false, one ? 20 : 0);
        }
        g.p.area = GLASS_COAST;
        g.p.pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | ON_SHOULDER | WALKIES;
        country = GLASS_COAST;
        nv = 0;
        warmRock(&g);
        shoulderNow = (V){g.p.x + .27f, surface(GLASS_COAST, g.p.x, g.p.z) + 1.36f, g.p.z};
        petsAlong(&g, 0, false);
        scan("A small dragon, a dog and a macaw", true, one ? 20 : 0);
        country = FIELD;
        places_ += 3;
    }
    if (MINE(321)) { // Four hollows, with somebody at work in them, stunned, sung to, and asleep
        allowed = .012f;
        for (int k = 0; k < HOLLOWS; k++) {
            country = CROOKED_FIELD + k;
            for (int how = 0; how < 4; how++) {
                g = (Game){.page = PLAY, .poseTime = 77 + 40 * how};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = CROOKED_FIELD + k, .z = -4, .flags = ARMED, .knock = ENTERED_BOUGH | MET_JOSS, .hold = HOLD_BITS, .wild = WILD_BITS, .second = SECOND_BITS & ~(unsigned)(how < 3 ? 15 * SETTLED_IT | 15 * SANG_IT : 0)};
                wakeHollow(&g);
                Enemy *e = g.enemy + HOLLOW_FOES + k;
                e->wind = how == 0 ? 12 : 0, e->stun = how == 1 ? 90 : 0, e->yaw = PI;
                g.hollow.door[how % LAIR_PROPS] = 40 * how, g.hollow.peg = how, g.hollow.song = how == 2 ? 30 : 0;
                for (int i = 0; i < FURROWS && !how; i++)
                    g.hollow.furrow[i] = (Furrow){{.8f * i - 7, 6}, 4 * i + 3};
                eye = (V){0, 2, -6};
                nv = 0;
                hollowRoom(country);
                hollowScene(&g);
                assert(nv > 1000);
                scan(places[country].name, false, one ? 20 : 0);
            }
            places_++;
        }
        for (int k = 0; k < HOLLOWS; k++) { // And the way there
            country = nuisances[k].land;
            for (int i = 0; i <= TRAIL_CLUES; i++) {
                const Site *s = sites + (i < TRAIL_CLUES ? FIRST_CLUE + k * TRAIL_CLUES + i : HOLLOW_GATE + k);
                g = (Game){.page = PLAY, .poseTime = 133};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = s->area, .x = s->x, .z = s->z - 2, .flags = ARMED, .wild = WILD_BITS, .second = SECOND_BITS & ~(unsigned)(15 * SETTLED_IT | 15 * SANG_IT)};
                eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 3};
                nv = 0;
                hollowTrail(&g);
                assert(nv > 60);
                scan(s->name, true, one ? 20 : 0);
                places_++;
            }
        }
        country = FIELD;
    }
    if (MINE(322)) { // The bottom drawer, from shut to tied up, and everywhere that something was found
        for (int k = 0; k < 4; k++) {
            unsigned full = k == 0 ? 0 : k == 1 ? DRAWER_OPEN : k == 2 ? DRAWER_OPEN | 0x5b * THREAD_GOT | 0x1a * THREAD_HOME : THREAD_BITS;
            static const struct {
                int area;
                float x, y, z;
            } at[] = {{LOST_PROPERTY, -4.2f, 2, 1.4f}, {OWLHOLD, 7.2f, 1.6f, -3.2f}, {THORNWILD, 11, 2, -20.6f}, {HOME, -1.4f, 2, -.4f}};
            for (int i = 0; i < COUNT(at); i++) {
                country = at[i].area;
                g = (Game){.page = PLAY, .poseTime = 91};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = at[i].area, .x = at[i].x, .z = at[i].z, .flags = ARMED | DEED, .wild = WILD_BITS, .hold = HOLD_BITS, .threads = full};
                eye = (V){at[i].x, at[i].y, at[i].z};
                nv = printCount = 0;
                if (country == LOST_PROPERTY)
                    homeRoom(LOST_PROPERTY), homeScene(&g);
                else if (country == OWLHOLD)
                    holdScene(&g);
                else if (country == THORNWILD)
                    thornScene(&g);
                else
                    shelter(HOME), furnishings(&g);
                scan(places[country].name, false, one ? 20 : 0);
                places_++;
            }
        }
        country = FIELD;
    }
    if (MINE(323)) { // The wheel, stuck, with bits on it and going round, and whatever each season leaves about
        static const int spot[] = {YEAR_WHEEL, YEAR_SPOT, YEAR_SPOT + 2, FIRST_LEAF, FIRST_LEAF + 1, FIRST_LEAF + 2, YEAR_SPOT + 3, YEAR_SPOT + 5, FIRST_FLAKE, FIRST_BUD, BUD_WATER, YEAR_SPOT + 1};
        const unsigned found = WHEEL_SEEN | 7 * YEAR_FOUND, all = found | 7 * YEAR_HUNG | YEAR_TURNS;
        unsigned drew = 0;
        for (int k = 0; k < 4 + 2 * SEASONS; k++) {
            unsigned year = k == 0 ? 0 : k == 1 ? WHEEL_SEEN : k == 2 ? found : k == 3 ? found | 3 * YEAR_HUNG
                            : all | (unsigned)((k - 4) % SEASONS) << YEAR_NOW | (k >= 4 + SEASONS ? YEAR_WEDGED | 255 * YEAR_SAW : 0);
            for (int i = 0; i < COUNT(spot); i++) {
                const Site *s = sites + spot[i];
                country = s->area;
                g = (Game){.page = PLAY, .poseTime = 40 + 37 * k};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = s->area, .x = s->x, .z = s->z + 2, .clock = 9000, .flags = ARMED | DEED, .year = year};
                eye = (V){s->x + 1.7f, surface(s->area, s->x, s->z) + 1.9f, s->z + 3.1f};
                nv = printCount = 0;
                seasonsScene(&g);
                if (!nv) // It isn't the time of year for it
                    continue;
                scan(s->name, false, one ? 20 : 0);
                drew |= 1u << i;
                places_++;
            }
        }
        assert(drew == (1u << COUNT(spot)) - 1);
        country = FIELD;
    }
    if (MINE(324)) { // The bandstand, with nobody on it and with everybody, and each thing you can play
        allowed = .012f;
        for (int k = 0; k < 6 + INSTRUMENTS; k++) {
            bool page = k >= 6;
            country = FIELD;
            g = (Game){.page = page ? BAND_PAGE : PLAY, .poseTime = 40 + 37 * k};
            g.p = (Save){.hp = 100, .area = FIELD, .x = 1, .z = 3, .clock = 9000, .flags = ARMED | DEED, .band = BAND_MET | 255u * TUNE_KNOWN | (page ? (unsigned)(k - 6) << BAND_CHOICE : 0)};
            g.band.concert = k > 0 && !page ? 900 - 97 * k : 0;
            g.band.ring = page ? 14 : 0;
            eye = (V){STAND_X + 4 * sinf(k * 1.3f + PI), ground(STAND_X, STAND_Z) + 1.9f, STAND_Z + 6 * cosf(k * 1.3f + PI)};
            if (page)
                bandCamera(&g);
            nv = printCount = 0;
            if (page)
                bandPlayer(&g);
            else
                bandScene(&g);
            assert(nv > 900);
            scan(page ? instrumentNames[k - 6] : k ? "A concert" : "The bandstand", false, one ? 20 : 0);
            places_++;
        }
    }
    if (MINE(325)) { // Eight more rooms, new and finished, at five moments each, and the sign by every door
        allowed = .012f;
        for (int k = 0; k < PARLORS; k++) {
            const Site *s = sites + callDoor(FIRST_PARLOR + k);
            int area = callArea(FIRST_PARLOR + k);
            for (int how = 0; how < 5; how++) {
                g = (Game){.page = PLAY, .poseTime = 40 + 83 * how};
                g.p = (Save){.hp = 100, .area = area, .x = 0, .z = -3, .windows = 15, .parlors = how > 2 ? 0xffffu | 13u * STORY_SHELF : 255u};
                g.call = (Call){.ready = true, .seed = 7 + how, .stage = k == THREE_BUCKETS - FIRST_PARLOR ? how % 4 : how % 3, .open = how % 3, .pair = how % 3, .clock = 9 * how};
                country = area;
                wide = places[area].width + .1f, deep = places[area].depth + .1f;
                eye = (V){0, 1.8f, -3.4f};
                nv = 0;
                callScene(&g);
                assert(nv > 300);
                scan(places[area].name, false, one ? 20 : 0);
            }
            wide = deep = 1e9f;
            country = s->area;
            eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 3};
            nv = 0;
            callFront(FIRST_PARLOR + k);
            assert(nv > 60);
            scan("The sign outside", true, one ? 20 : 0);
            places_++;
        }
        country = FIELD;
    }
    if (MINE(327)) { // Osier: three rooms and the lake, before and after, and all six pages of everybody coming home
        static const unsigned state[3] = {SAW_OSIER | RAISED | SAW_LAKE, SAW_OSIER | 7u * RAISED | 7u * SAW_LAKE | MY_BOAT | 2u * HULL_PAINT | BASKET_MADE | (unsigned)GRANTED << ETTA_WISH, OSIER_BITS};
        allowed = .012f;
        for (int k = 0; k < LAKE_HOUSES; k++)
            for (int how = 0; how < 3; how++) {
                g = (Game){.page = PLAY, .poseTime = 40 + 83 * how};
                g.p = (Save){.hp = 100, .area = TIN_ROOM + k, .x = 0, .z = -3, .lake = state[how]};
                if (how)
                    g.osier.long_ = 5, g.osier.at = how * 2, g.osier.weave[1] = 1, g.osier.weave[2] = 2;
                country = TIN_ROOM + k;
                wide = places[TIN_ROOM + k].width + .1f, deep = places[TIN_ROOM + k].depth + .1f;
                eye = (V){0, 1.8f, -3.4f};
                nv = printCount = 0;
                callScene(&g);
                scan(places[TIN_ROOM + k].name, false, one ? 20 : 0);
                places_++;
            }
        wide = deep = 1e9f;
        country = OSIER_TOWN;
        for (int how = 0; how < 5 + HOMECOMING_PAGES; how++) {
            g = (Game){.page = PLAY, .poseTime = 40 + 83 * how};
            g.p = (Save){.hp = 100, .area = OSIER_TOWN, .x = 1, .z = 2, .weapon = SWORD, .flags = ARMED, .lake = state[how < 2 ? how : 2]};
            if (how == 3)
                g.osier.thrown = 120;
            if (how == 4)
                g.osier.aboard = true, g.osier.x = 17, g.osier.z = -4, g.osier.yaw = .4f, g.osier.speed = .05f, g.p.x = 17, g.p.z = -4;
            if (how >= 5)
                g.page = TALK, g.dialog = WISH_BOARD, g.osier.page = how - 4, g.osier.turning = 200;
            eye = how == 4 ? (V){15.2f, 2.75f, -8} : (V){0, 3, -1};
            nv = printCount = 0;
            osierScene(&g);
            assert(nv > 1500);
            scan(how < 5 ? "Osier" : "Everybody coming home", true, one ? 20 : 0);
            places_++;
        }
        country = FIELD;
    }
    if (MINE(335)) { // Check all six shores, the relay rods, guards and the last line
        static const enum NightStage poses[] = {NIGHT_PLAN,NIGHT_FLY,NIGHT_RELAY,NIGHT_SIGNAL,
            NIGHT_PERCH,NIGHT_FIGHT,NIGHT_LETTER,NIGHT_LOG,NIGHT_MORNING};
        country = SORTING_ROOM;
        wide = deep = 320;
        allowed = .012f;
        for (int k = 0; k < COUNT(poses); ++k) {
            for (int stop = 0; stop < MAIL_STOPS; ++stop) {
                g = (Game){0};
                g.p = (Save){.hp = 100, .area = country, .weapon = SWORD, .flags = ARMED|DEED|HATCH,
                    .drakeBond = 5, .post = POST_BITS, .warm = WARM_BITS, .kinds = KIND_BITS,
                    .winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD,
                    .peak = PEAK_BITS, .night = NIGHT_ASKED | MAIL_STOPS*MAIL_COUNT | MAIL_WROTE};
                g.poseTime = 117 + 69*k + 53*stop;
                g.page = ROUND_PAGE;
                g.winds.pick = stop;
                NightRun *n = &g.winds.night;
                *n = (NightRun){.stage = poses[k], .stop = stop, .span = stop%MAIL_SPANS,
                    .age = 35+13*stop, .page = stop%4, .flame = 2, .move = stop%2};
                for (int i = 0; i < MAIL_LAMPS; ++i)
                    n->hood[i] = poses[k] == NIGHT_RELAY ? 1 : mailLegs[stop].hood[i];
                WindSpot m = nightMark(stop,n->span-1);
                g.winds.x = m.x;
                g.winds.y = m.y;
                g.winds.z = m.z;
                if (n->stage == NIGHT_FIGHT) {
                    g.winds.x = 0, g.winds.y = 18, g.winds.z = 36;
                    n->age = nightWarning(n)-24+stop*10;
                    n->guard = stop%2 ? DEFLECT_REST + 11 : 0;
                    n->braced = stop > 2;
                } else if (n->stage == NIGHT_PERCH) {
                    n->age = 46;
                    n->span = MAIL_SPANS;
                    m = nightMark(stop,MAIL_SPANS-1);
                    g.winds.x = m.x, g.winds.y = m.y-1.88f, g.winds.z = 89;
                }
                mailCamera(&g);
                nv = printCount = 0;
                weatherRound(&g);
                assert(nv > 100 && nv < COUNT(verts));
                scan("The night run", false, one ? 20 : 0);
                places_++;
            }
        }
        country = FIELD;
    }
    if (MINE(334)) { // The Grumbling Peak, dark and gold, with lightning, and the post on the hill
        for (int k = 0; k < 7; k++) {
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, .post = POST_BITS, .warm = WARM_BITS, .kinds = KIND_BITS, .winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD | (k == 6 ? SKY_STORMY * SKY_TODAY : 0), .peak = k < 2 ? PEAK_ASKED | SAW_PEAK : k == 2 ? PEAK_ASKED | SAW_PEAK | EVERY_MUTTER : PEAK_BITS};
            g.poseTime = 77 + 40 * k;
            nv = printCount = 0;
            if (k < 4) {
                static const WindSpot from[] = {{-20, 14, -52}, {30, 15, 10}, {0, 34, 0}, {0, 34, -4}};
                country = HOP_HILL, wide = deep = 200, allowed = .35f;
                g.p.area = country, g.page = k == 2 ? COUNT_PAGE : ROUND_PAGE;
                g.winds = (WindTrip){.x = from[k].x, .y = from[k].y, .z = from[k].z, .speed = 12, .peak = {.here = true, .pips = 5, .light = k == 3, .beat = COUNT_FLASH + 200, .bolt = k == 0 ? 60 : k == 1 ? 95 : 0, .boltX = from[k].x + 4, .boltZ = from[k].z + 14, .gone = {k == 1 ? 60 : 0}, .hail = {{2, 15, -40, 0, 0, -1, 90}}, .act = k == 3 ? BOOM_REST : BOOM_RING, .clock = 60}};
                eye = (V){from[k].x, 70 + from[k].y + 3.4f, from[k].z - 8}, yaw = 0, pitch = .2f;
                weatherRound(&g);
            } else if (k == 4) {
                country = HOP_HILL, wide = deep = 40, allowed = .012f;
                g.page = PLAY, g.p.area = country, g.p.x = -4, g.p.z = 1;
                eye = (V){-2, 2.4f, 0}, yaw = -1.4f, pitch = .2f;
                stormPost(&g, g.poseTime * DT);
            } else {
                country = AIRING, wide = 8, deep = 7, allowed = .012f;
                g.page = PLAY, g.p.area = country, g.p.x = -2, g.p.z = 0;
                eye = (V){-2, 2.2f, 0}, yaw = -1, pitch = .2f;
                hatbox(&g, g.poseTime * DT);
            }
            assert(nv > 100);
            scan("The Grumbling Peak", false, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(333)) { // On top of the cloud, down on the hill, and in the cupboard with each of the drawers open
        const unsigned all = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
        for (int k = 0; k < 6 + SKIES_TO_PICK; k++) {
            const int sky = k - 6;
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, .post = POST_BITS, .warm = WARM_BITS, .kinds = KIND_BITS, .winds = k < 4 ? WINDS_ASKED : all | (sky > 0 ? sky * SKY_TODAY : 0)};
            g.page = PLAY, g.poseTime = 77 + 40 * k;
            nv = printCount = 0;
            if (k < 5) { // Flying, by all three of them, and home
                static const WindSpot from[] = {{-20, 16, -62}, {40, 13, -26}, {56, 28, 18}, {22, 19, 44}, {0, 20, 62}};
                country = HOP_HILL, wide = deep = 200, allowed = .3f; // Clouds go into each other. It's what they're for
                g.p.area = country, g.page = ROUND_PAGE;
                g.winds = (WindTrip){.x = from[k].x, .y = from[k].y, .z = from[k].z, .yaw = .5f, .speed = 12, .ring = k, .racing = !k, .flown = 30};
                eye = (V){from[k].x - 4, 70 + from[k].y + 3.4f, from[k].z - 8}, yaw = .5f, pitch = .2f;
                weatherRound(&g);
            } else if (k == 5) {
                country = HOP_HILL, wide = deep = 40, allowed = .012f;
                g.p.area = country, g.p.x = 4, g.p.z = 1;
                eye = (V){2, 2.4f, 0}, yaw = 1.4f, pitch = .2f;
                windHillScene(&g, g.poseTime * DT);
            } else {
                country = AIRING, wide = 8, deep = 7, allowed = .012f;
                g.p.area = country, g.p.x = 0, g.p.z = -3;
                eye = (V){0, 2.2f, -3.4f}, yaw = 0, pitch = .2f;
                airingRoom(), airingScene(&g);
            }
            assert(nv > 500);
            scan("The Weather Round", false, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(332)) { // Six dragons, wherever they've got to, and all of them in a row
        allowed = .02f;
        for (int k = 0; k <= KIND_COUNT * KIND_NOTES; k++) {
            const int who = k / KIND_NOTES, act = k % KIND_NOTES;
            const bool row = k == KIND_COUNT * KIND_NOTES;
            const KindSpot *s = kindSpots + who % KIND_COUNT;
            country = row ? HOP_HILL : sites[KIND_SIT + who].area;
            wide = deep = 60;
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = country, .x = row ? 0 : s->x, .z = row ? -8 : s->z + 4, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, .post = POST_BITS, .warm = WARM_BITS, .kinds = row ? KINDS_ASKED | EVERY_NOTE : KINDS_ASKED};
            g.page = PLAY, g.poseTime = KIND_TURN * (KIND_NOTES * 3 + act) + KIND_REST + KIND_ACT * 6 / 10 - 97 * who;
            eye = row ? (V){0, 2.6f, -9} : (V){s->x + 1, surface(country, s->x, s->z) + 2.2f, s->z + 5};
            yaw = row ? 0 : PI;
            nv = printCount = 0;
            if (row)
                kindRowScene(&g, g.poseTime * DT);
            else if (who == KIND_BLUEBELL)
                kindMinder(&g, g.poseTime * DT);
            else
                kindScene(&g, g.poseTime * DT);
            assert(nv > 500);
            scan("Six kinds of dragon", false, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(331)) { // Warm Rock, from the first morning to everybody up at the edge
        static const unsigned how[] = {GOT_REPLY | SAW_WARM, GOT_REPLY | SAW_WARM | MET_SCORCH, GOT_REPLY | SAW_WARM | MET_SCORCH | POOLS_RIGHT | EVERY_NEST, WARM_BITS & ~(LAMPS_SEEN | SOAKED), WARM_BITS, WARM_BITS};
        allowed = .012f;
        country = WARM_ROCK;
        for (int k = 0; k < 6; k++) {
            wide = WARM_WIDE + 4, deep = WARM_DEEP + 4;
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = country, .x = 0, .z = -4, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, .post = POST_BITS, .warm = how[k]};
            g.page = k == 2 ? CLASS_PAGE : PLAY, g.poseTime = 77 + 40 * k;
            g.hill = (HillTrip){.here = true, .x = -1.2f, .z = -4.6f, .yaw = 2, .settled = 1};
            g.warm.tap[0] = k == 1 ? 2 : 0;
            if (k == 2)
                g.warm.copy = 1, g.warm.wait = 24;
            if (k == 5)
                g.warm.look = 200;
            eye = (V){0, 2.6f, k < 3 ? -14 : 6};
            nv = printCount = 0;
            warmGround(), warmScene(&g);
            assert(nv > 1500);
            scan("Warm Rock", false, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(330)) { // The Sorting Office before and after, and the old road with none, some and all of it there
        static const unsigned how[] = {ASKED_POST | SAW_OFFICE, 0x1f, 0x1f | POST_LIT | POST_LIT << 1, 0x1f | EVERY_POST_LAMP, 0x1f | EVERY_POST_LAMP | EVERY_LETTER, POST_BITS};
        allowed = .012f;
        for (int k = 0; k < 12; k++) {
            const bool road = k % 2;
            country = road ? OLD_ROAD : SORTING_ROOM;
            wide = road ? ROAD_WIDE + 3 : OFFICE_WIDE + 1, deep = road ? ROAD_DEEP + 3 : OFFICE_DEEP + 1;
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = country, .x = 0, .z = road ? -24 : -3, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, .post = how[k / 2]};
            g.page = PLAY, g.poseTime = 77 + 40 * k;
            g.hill = (HillTrip){.here = true, .x = -1.2f, .z = road ? -23 : -2.6f, .yaw = 2, .settled = 1};
            if (k == 5)
                g.post.shooed = 1 << 2, g.post.shoo = 50, g.hill.target = 2, g.hill.puff = 14;
            if (k >= 10)
                g.post.joining = g.post.answer = 200;
            eye = road ? (V){0, 2.6f, k == 11 ? 26 : -29} : (V){0, 1.9f, -4.6f};
            nv = printCount = 0;
            if (road)
                oldRoadGround(), oldRoadScene(&g);
            else
                officeRoom(), officeScene(&g);
            assert(nv > 1500);
            scan(road ? "The old post road" : "The Sorting Office", !road, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(329)) { // Hop Hill, before, during and after. Then the measuring post, both ways, and the stile at home
        static const unsigned how[] = {SAW_HILL, SAW_HILL | MET_BILLOW, SAW_HILL | MET_BILLOW | EVERY_CLOCK, SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND, HOP_BITS & ~BROUGHT_ONE & ~GROWN_UP, HOP_BITS & ~BROUGHT_ONE,
                                       SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND, HOP_BITS & ~BROUGHT_ONE};
        allowed = .012f;
        country = HOP_HILL;
        for (int k = 0; k < 10; k++) {
            wide = HILL_WIDE + 3, deep = HILL_DEEP + 3;
            g = (Game){0};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = HOP_HILL, .x = 0, .z = -7, .flags = ARMED | DEED | HATCH, .drakeBond = 5, .hop = how[k % 8]};
            g.page = k == 1 || k == 7 ? HILL_GLIDE : k >= 8 ? HILL_TALL : PLAY, g.poseTime = 77 + 40 * k;
            g.hill = (HillTrip){.here = true, .x = k == 1 || k == 7 ? 2 : -1.2f, .y = k == 1 || k == 7 ? 4 : 0, .z = -6, .yaw = 2, .settled = 1, .air = k == 1 || k == 7 ? 90 : 0, .flaps = 3, .flap = k == 7 ? 20 : 0, .wind = k == 3 ? WIND_EVERY - 30 : 20, .little = k == 8};
            if (k == 2)
                g.hill.fetch = 2, g.hill.left = 60, g.hill.carrying = true, g.hill.settled = 0, g.hill.y = 1;
            if (k == 6)
                g.hill.puff = 14, g.hill.target = 3, g.hill.taking[2] = 60, g.hill.settled = 0, g.hill.x = -12.6f, g.hill.y = 1.5f, g.hill.z = 1.4f, g.hill.yaw = -PI / 2;
            eye = k == 6 ? (V){-8, 2, 1} : k >= 8 ? (V){5.7f, 1.75f, -8.5f} : (V){0, 2.6f, -11};
            bellwingGrown(cinderGrown(&g.p));
            nv = printCount = 0;
            hillGround();
            hillScene(&g);
            assert(nv > 1500);
            scan("Hop Hill", false, one ? 20 : 0);
            places_++;
        }
        bellwingGrown(false);
        wide = deep = 1e9f;
        country = FIELD;
    }
    if (MINE(328)) { // The fair, empty, half ready, in the middle of each game and all through supper. Then the shed, and the gate at home
        static const unsigned state[3] = {SAW_SNOWFAIR, SAW_SNOWFAIR | 0x1f | 7u * HAS_LANTERN | 3u * LANTERN_UP | 2u * DISHES_OUT, SAW_SNOWFAIR | 4095u | 63u * HAS_LANTERN | 63u * LANTERN_UP | 5u * DISHES_OUT};
        allowed = .012f;
        wide = deep = 1e9f;
        country = SNOW_FAIR;
        for (int how = 0; how < 6 + FEAST_PAGES; how++) {
            g = (Game){.page = PLAY, .poseTime = 40 + 83 * how};
            g.p = (Save){.hp = 100, .area = SNOW_FAIR, .x = 0, .z = -7, .weapon = SWORD, .flags = ARMED | DEED, .made = state[how < 3 ? how : 2]};
            if (how >= 3 && how < 6)
                g.page = FAIR_GAME, g.fair.game = how - 2, g.fair.shots = 2, g.fair.power = .6f, g.fair.hit = 1, g.fair.flying = 14;
            if (how >= 6)
                g.page = TALK, g.dialog = FEAST_TABLE, g.fair.page = how - 5, g.fair.turning = 200;
            eye = how == 3 ? (V){7.4f, 2.4f, -10} : how == 4 ? (V){7.4f, 2.4f, 1.6f} : how == 5 ? (V){-7.4f, 2.4f, -10} : (V){0, 2.6f, -9};
            nv = printCount = 0;
            snowfairScene(&g);
            assert(nv > 1500);
            scan(how < 6 ? "The Midwinter Fair" : "A very long supper", true, one ? 20 : 0);
            places_++;
        }
        country = SHED_ROOM;
        wide = places[SHED_ROOM].width + .1f, deep = places[SHED_ROOM].depth + .1f;
        for (int how = 0; how < 3; how++) {
            g = (Game){.page = PLAY, .poseTime = 40 + 83 * how};
            g.p = (Save){.hp = 100, .area = SHED_ROOM, .x = 0, .z = -3, .made = state[how]};
            eye = (V){0, 1.8f, -3.4f};
            nv = printCount = 0;
            shedScene(&g);
            assert(nv > 300);
            scan("The Making Shed", false, one ? 20 : 0);
            places_++;
        }
        wide = deep = 1e9f;
        country = BACK_YARD;
        eye = (V){2, 1.8f, 4};
        nv = printCount = 0;
        laneGate();
        assert(nv > 60);
        scan("The gate at the back of the yard", true, one ? 20 : 0);
        places_++;
        country = FIELD;
    }
    if (MINE(326)) { // Two hats, a chime with six hooks, six good places with somebody in them, three tins and all six acts
        static const unsigned lodger[NEWCOMERS] = {1, 2, 3};
        allowed = .012f;
        g = (Game){.page = PLAY, .poseTime = 77};
        for (int k = 0; k < TWO_PLACES + 2; k++) {
            const Site *s = sites + (k < TWO_PLACES ? TWO_PLACE + k : SIX_CHIME);
            for (int who = 0; who < NEWCOMERS; who++) {
                g.p = (Save){.hp = 100, .area = s->area, .x = s->x, .z = s->z - 1.2f, .clock = 9000, .flags = ARMED | DEED, .cottage = 127, .company = 7 | 63 * DID_FAVOR | lodger[who] * PARTNER | ALL_READY | MOVED_IN, .together = k == TWO_PLACES + 1 ? 63 * SAT_AT : ALONG | 7 * SAT_AT};
                g.page = k < TWO_PLACES ? TALK : PLAY, g.dialog = TWO_PLACE + k;
                g.poseTime = 77 + 61 * who;
                country = s->area;
                eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 3};
                nv = printCount = 0;
                togetherScene(&g);
                assert(nv > 60);
                scan(k < TWO_PLACES ? "A good place for two" : "The porch", true, one ? 20 : 0);
            }
            places_++;
        }
        for (int k = 0; k <= CIRCUS_ACTS + 1; k++) {
            int area = k ? BACK_YARD : BIG_ROOM;
            for (int when = 0; when < 5; when++) {
                g.p = (Save){.hp = 100, .area = area, .z = -3, .clock = 9000, .flags = ARMED | DEED, .cottage = 127, .pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6), .together = 511u * KNOWS | CIRCUS_DONE};
                g.page = k && k <= CIRCUS_ACTS ? TALK : PLAY, g.dialog = BIG_HOOP;
                g.together.act = k <= CIRCUS_ACTS ? k : 0, g.together.acting = 41 * when;
                g.poseTime = 300 + 41 * when;
                country = area;
                eye = (V){0, 2, 0};
                nv = printCount = 0;
                togetherScene(&g);
                assert(nv > 60);
                scan(k ? "The Very Small Circus" : "Two trick tins", k > 0, one ? 20 : 0);
            }
            places_++;
        }
        country = FIELD;
    }
    if (MINE(320)) { // The Snug, in every color, with every picture up and somebody round
        allowed = .012f;
        g = (Game){.page = PLAY, .poseTime = 77};
        for (int k = 0; k < SNUG_COLORS; k++) {
            g.p = (Save){.hp = 100, .area = SNUG, .z = -3, .clock = 9000, .sunrises = k, .weapon = SWORD, .flags = ARMED | DEED, .pets = 15u * MET_PET, .games = GAMES_BITS};
            g.p.snug = SAW_SNUG | LIT_ONCE | FIRE_LIT | (k % SPARK_COLORS) * SPARKS;
            for (int c = 0; c < SNUG_CHOICES; c++)
                g.p.snug |= (unsigned)k << (CHOICES + 3 * c);
            g.page = k % 2 ? TALK : PLAY, g.dialog = SNUG_CHAIR; // Sitting in it, every other time
            country = SNUG;
            eye = (V){0, 2, -3};
            nv = 0;
            snugRoom();
            snugScene(&g);
            scan("The Snug", false, one ? 20 : 0);
        }
        g.p.snug &= ~FIRE_LIT;
        nv = 0;
        snugRoom();
        snugScene(&g);
        scan("The Snug, with the fire out", false, one ? 20 : 0);
        country = FIELD;
        places_ += 2;
    }
    if (MINE(306)) { // Every stool, a hole in the ice, and a very full tank
        allowed = .012f;
        g = (Game){.page = PLAY, .poseTime = 77};
        g.p = (Save){.hp = 100, .weapon = SWORD, .flags = ARMED | DEED, .tackle = FATHOM_BITS, .catches = 1, .longest = 30, .marchCatch = {1, 1}, .marchBest = {20, 60}};
        for (int k = OLD_FISH; k < FISH_KINDS; k++)
            g.p.shoal[(k - OLD_FISH) / 4] |= (unsigned)fishes[k].high << (k - OLD_FISH) % 4 * 7;
        for (int i = 0; i < SPOTS; i++) {
            const Site *s = sites + FISH_SPOT + i;
            g.p.area = country = s->area;
            g.p.x = s->x, g.p.z = s->z;
            eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 3};
            nv = 0;
            fishingStools(&g);
            assert(nv);
            scan(s->name, true, one ? 20 : 0);
            places_++;
        }
        g.p.area = country = FIELD;
        eye = (V){sites[FATHOM].x, 2, sites[FATHOM].z - 3};
        nv = 0;
        fathomsPitch(&g);
        assert(nv);
        scan("Fathom's stool", true, one ? 20 : 0);
        g.p.area = country = BIG_ROOM;
        eye = (V){-3, 2, -3};
        nv = 0;
        fishTank(&g);
        assert(nv);
        scan("The fish tank", false, one ? 20 : 0);
        country = FIELD;
        places_ += 2;
    }
    if (MINE(307)) { // The Muddy Show, on every morning's tables, and a mantelpiece with cups on
        allowed = .012f;
        for (int day = 0; day < SHOW_JUDGES; day++) {
            g = (Game){.page = PLAY, .poseTime = 77 + 40 * day};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = FIELD, .x = showPlan.x, .z = showPlan.z - 3, .flags = ARMED | DEED, .sunrises = day};
            g.p.show = BEEN_TO_SHOW | (1 | 2 << 2 | 3 << 4) << TODAYS_RIBBONS | 1u << JUDGES_PLEASED | 3u << RED_RIBBONS | 1u << SHOW_CUPS;
            g.p.showbook = (unsigned)(1 + day) | (unsigned)(4 + 3 * day) << 5 | (unsigned)(1 + day) << 10 | (1u | 2u << 2 | 3u << 4) << BEST_RIBBON;
            country = FIELD;
            eye = (V){g.p.x, 2, g.p.z - 2};
            nv = 0;
            showScene(&g);
            assert(nv);
            scan("The Muddy Show", true, one ? 20 : 0);
            places_++;
        }
        g.p.show |= 2u << SHOW_CUPS;
        g.p.area = country = BIG_ROOM;
        eye = (V){-4, 2, -1.3f};
        nv = 0;
        showOff(&g);
        assert(nv);
        scan("The mantelpiece", false, one ? 20 : 0);
        country = FIELD;
        places_++;
    }
    if (MINE(308)) { // The isle, with one star, with four, and with nobody at home. And the lamp, as it fills up
        const unsigned met = HEARD_COUNT * 2 - 1;
        const unsigned when[] = {ON_ISLE * 2 - 1, met, met | FOUND_SNEEZER | RAN_OFF, met | FOUND_SNEEZER | FOUND_HIGH | 2 * RAN_OFF, STARS_UP - 1, STARS_UP * 2 - 1, LOOKED_UP * 2 - 1};
        allowed = .012f;
        for (int k = 0; k < COUNT(when) + 2; k++) {
            g = (Game){.page = PLAY, .poseTime = 77 + 40 * k};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = STARLESS, .x = 0, .z = 0, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = when[k < COUNT(when) ? k : 5]};
            if (k == COUNT(when))
                g.isle.rising = RISING_TICKS - 70;
            if (k > COUNT(when))
                g.isle.spotted = 20, g.isle.lastSpot = 2;
            country = STARLESS;
            wide = places[STARLESS].width + 3, deep = places[STARLESS].depth + 3;
            eye = (V){0, 2, -6};
            nv = 0;
            room(STARLESS);
            islesScene(&g);
            scan("The first isle", false, one ? 20 : 0);
            places_++;
        }
        { // The teapot with its cozy on, half off and off, number five on the lid, and the tea
            const unsigned pot[] = {ASKED_POT, KETTLE_ON - 1, KETTLE_ON * 2 - 1, FOUND_FIFTH * 2 - 1, FIFTH_UP * 2 - 1, KETTLE_ON - 1};
            for (int k = 0; k < COUNT(pot) + 2; k++) {
                g = (Game){.page = PLAY, .poseTime = 77 + 40 * k};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = STARLESS, .x = 0, .z = 0, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = pot[k < COUNT(pot) ? k : COUNT(pot) - 1]};
                if (k >= COUNT(pot) - 1) // Three pages of the kettle boiling
                    g.page = TALK, g.dialog = POT_STEP, g.teapot.page = 2 + k - (COUNT(pot) - 1), g.teapot.turning = 90;
                eye = (V){0, 2, -6};
                nv = 0;
                islesScene(&g);
                scan("The teapot", false, one ? 20 : 0);
                places_++;
            }
            country = HALFWAY;
            wide = places[HALFWAY].width + 3, deep = places[HALFWAY].depth + 3;
            const unsigned rock[] = {SAW_HALFWAY * 2 - 1, SHEEP_HOME * 2 - 1, FOUND_FIFTH * 2 - 1, FIFTH_UP * 2 - 1};
            for (int k = 0; k < COUNT(rock); k++) {
                resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = HALFWAY, .x = 0, .z = 0, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = rock[k], .wave = k == 3 ? WAVE_BITS & ~(HAS_SOUP | BEAT_PLUG) : 0});
                g.page = PLAY, g.poseTime = 77 + 40 * k;
                teapotTick(&g);
                eye = (V){0, 2, -6};
                nv = 0;
                room(HALFWAY);
                halfwayScene(&g);
                scan("Halfway Rock", false, one ? 20 : 0);
                places_++;
            }
            const unsigned wet[] = {SAW_DRIP_END * 2 - 1, RAIN_TUNE * 2 - 1, SAW_HIGH_TIDE * 2 - 1, ((SIXTH_UP * 2 - 1) & ~(HAS_SOUP | BEAT_PLUG))};
            for (int place = DRIP_END; place <= HIGH_TIDE; place++) // The sea, from underneath, and from the bottom of the top
                for (int k = place == DRIP_END ? 0 : 2; k < COUNT(wet); k++) {
                    country = place;
                    wide = places[place].width + 3, deep = places[place].depth + 3;
                    resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = place, .x = 0, .z = -9, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .wave = wet[k]});
                    g.page = PLAY, g.poseTime = 77 + 40 * k;
                    g.sea.kelp[1] = SHEET_DOWN - 200, g.sea.gutter[2] = k;
                    eye = (V){0, 2, -10};
                    nv = 0;
                    room(place);
                    place == DRIP_END ? dripScene(&g) : tideScene(&g);
                    if (place == HIGH_TIDE && k == 2)
                        seaBody(g.enemy + PLUG_FOE, PLUG, (V){0, 0, 11}, 1), seaBody(g.enemy + SEA_FOES, SPLOT, (V){-9, 0, 5.4f}, 1);
                    scan(places[place].name, false, one ? 20 : 0);
                    places_++;
                }
            const unsigned bells[] = {MET_THIMBLE * 2 - 1, IN_LINE * 2 - 1, (IN_LINE * 2 - 1) | SAW_HEADWIND | FOUND_SEVENTH | SAID_SORRY};
            for (int place = DAWDLE; place <= LONG_HALLWAY; place++) // Playtime, and the way in
                for (int k = 0; k < COUNT(bells); k++) {
                    country = place;
                    wide = places[place].width + 3, deep = places[place].depth + 3;
                    resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = place, .x = 0, .z = -9, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, .playtime = bells[k]});
                    g.page = PLAY, g.poseTime = 77 + 40 * k;
                    g.play.seesaw = k == 1 ? 12 : 0, g.play.blowing = k == 1 ? 50 : 0;
                    eye = (V){0, 2, -10};
                    nv = 0;
                    room(place);
                    place == DAWDLE ? dawdleScene(&g) : longHallScene(&g);
                    if (place == LONG_HALLWAY && k < 2)
                        hallBody(g.enemy + HEADWIND_FOE, HEADWIND, (V){0, 0, 12.4f}, 1), hallBody(g.enemy + HALL_FOES, PAPER_DART, (V){-3, 0, 6.6f}, 1);
                    scan(places[place].name, false, one ? 20 : 0);
                    places_++;
                }
            for (int k = 0; k < 6; k++) { // Dark, hiding, lit up and out with it. Then everybody at Nought's
                static const unsigned how[] = {SAW_DARK, SAW_DARK, SAW_DARK, SAW_DARK | HID_WELL | SAW_SHUSH | TOLD_SHUSH, SAW_DARK | HID_WELL, SAW_DARK | HID_WELL | COUNTED_TEN};
                const int place = k < 4 ? DARK_BIT : STARLESS;
                country = place;
                wide = places[place].width + 3, deep = places[place].depth + 3;
                resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = place, .x = 0, .z = k < 4 ? -9.6f : 0, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, .playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, .topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP, .um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP, .skyful = ASKED_SKY | ALL_INVITED | how[k]});
                g.page = PLAY, g.poseTime = 77 + 40 * k;
                g.skyful.hiding = k == 1 ? 1500 : 0;
                g.skyful.seen = k == 2 ? 200 : 0;
                eye = (V){0, 2, -10};
                nv = 0;
                room(place);
                k < 4 ? darkScene(&g) : islesScene(&g);
                if (k == 0 || k == 2)
                    hushBody(g.enemy + SHUSH_FOE, SHUSH, (V){0, 0, 12.4f}, 1), hushBody(g.enemy + HUSH_FOES, PSST, (V){3.6f, 0, 8}, 1);
                scan(places[place].name, false, one ? 20 : 0);
                places_++;
            }
            const unsigned recalled[] = {MET_WHATSERNAME * 2 - 1, (MET_WHATSERNAME * 2 - 1) | BOATS_BACK | CAKES_BACK, SAW_CUPBOARD * 2 - 1, (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | SAW_BUNNY | NAMED_BUNNY};
            for (int place = UM; place <= BACK_CUPBOARD; place++) // Gray, half gray, and not gray at all
                for (int k = place == UM ? 0 : 2; k < COUNT(recalled); k++) {
                    country = place;
                    wide = places[place].width + 3, deep = places[place].depth + 3;
                    resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = place, .x = 0, .z = -9.6f, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, .playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, .topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP, .um = recalled[k]});
                    g.page = PLAY, g.poseTime = 77 + 40 * k;
                    if (place == BACK_CUPBOARD && k == 2) // Under a rug
                        g.um.under = 1;
                    eye = (V){0, 2, -10};
                    nv = 0;
                    room(place);
                    place == UM ? umScene(&g) : cupboardScene(&g);
                    if (place == BACK_CUPBOARD && k == 2) {
                        dustBody(g.enemy + DUST_FOES, DUST_FLUFF, (V){4.4f, 0, 7.4f}, 1);
                        g.um.under = 0;
                        nv = 0;
                        room(place);
                        cupboardScene(&g);
                        dustBody(g.enemy + BUNNY_FOE, DUST_BUNNY, (V){0, 0, 13.4f}, 1);
                    }
                    scan(places[place].name, false, one ? 20 : 0);
                    places_++;
                }
            const unsigned turned[] = {MET_OVERHEAD * 2 - 1, SAW_TOPSIDE * 2 - 1, (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | SAW_CHANDELIER | DANCED};
            for (int place = TOPSY; place <= TOPSIDE; place++) // Both ways up
                for (int k = place == TOPSIDE; k < COUNT(turned); k++) {
                    country = place;
                    wide = places[place].width + 3, deep = places[place].depth + 3;
                    resume(&g, (Save){.hp = 100, .weapon = SWORD, .area = place, .x = 0, .z = -9, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, .playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, .topsy = turned[k]});
                    g.page = PLAY, g.poseTime = 77 + 40 * k;
                    eye = (V){0, 2, -10};
                    nv = 0;
                    room(place);
                    place == TOPSY ? topsyScene(&g) : topsideScene(&g);
                    if (place == TOPSIDE && k < 2)
                        ballBody(g.enemy + CHANDELIER_FOE, CHANDELIER, (V){0, 0, 13.4f}, 1), ballBody(g.enemy + BALL_FOES, CANDLEWICK, (V){-5, 0, 9.4f}, 1);
                    scan(places[place].name, false, one ? 20 : 0);
                    places_++;
                }
            country = TEAPOT_ROOM;
            wide = places[TEAPOT_ROOM].width + .1f, deep = places[TEAPOT_ROOM].depth + .1f;
            for (int k = 0; k < 3; k++) {
                g = (Game){.page = PLAY, .poseTime = 77 + 40 * k};
                g.p = (Save){.hp = 100, .area = TEAPOT_ROOM, .x = 0, .z = -3, .isles = LOOKED_UP * 2 - 1, .teapot = rock[k]};
                eye = (V){0, 2, -3};
                nv = 0;
                room(TEAPOT_ROOM);
                teapotScene(&g);
                scan("Inside the teapot", false, one ? 20 : 0);
                places_++;
            }
            country = STARLESS;
        }
        wide = deep = 1e9f;
        const unsigned lamps[] = {ASKED_YARA, ASKED_YARA | GOT_RING, ASKED_YARA | GOT_RING | GOT_GLASS, ASKED_YARA | LAMP_BITS, ASKED_YARA | LAMP_BITS | LIT_HOMEWARD};
        for (int k = 0; k < COUNT(lamps); k++) {
            g = (Game){.page = PLAY, .poseTime = 77 + 40 * k};
            g.p = (Save){.hp = 100, .weapon = SWORD, .area = SPINE, .x = sites[HOMEWARD_LAMP].x, .z = sites[HOMEWARD_LAMP].z - 2, .flags = ARMED | DEED, .snow = MET_YARA | WOKE_RIME, .isles = lamps[k]};
            country = SPINE;
            eye = (V){g.p.x, surface(SPINE, g.p.x, g.p.z) + 2, g.p.z - 2};
            nv = 0;
            homewardLamp(&g);
            assert(nv);
            scan("Rime's lamp", true, one ? 20 : 0);
            places_++;
        }
        country = FIELD;
    }
    if (MINE(309)) { // Somewhere to sit in every town, before and after you've tried it, and in it
        allowed = .012f;
        for (int k = 1; k < CHAIRS; k++) {
            const Site *s = sites + VISITOR_CHAIR + k;
            for (int how = 0; how < 4; how++) { // And with a paper star, and visitors
                g = (Game){.page = PLAY, .poseTime = 77 + 40 * k};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = s->area, .x = s->x, .z = s->z - 2, .flags = ARMED | DEED, .table = RANG_HOME, .skyful = how == 3 ? DREW_US : 0, .heard = {0, 0, how == 3 ? ((1u << OUTING) - 1) << (OUT_BIT - 64) : 0}};
                if (how)
                    chairVisit(&g, VISITOR_CHAIR + k);
                if (how == 2)
                    g.page = TALK, g.dialog = VISITOR_CHAIR + k;
                country = s->area;
                eye = (V){s->x, surface(s->area, s->x, s->z) + 2, s->z - 3};
                nv = 0;
                chairScene(&g, true);
                assert(nv > 100);
                scan(s->name, outside(s->area), one ? 20 : 0);
            }
            places_++;
        }
        country = FIELD;
    }
    if (MINE(310)) { // Whatever stands in the corners of the cottage, in each of them
        static const int piece[] = {SEED_CHEST, READING_CHAIR, HARE_BASKET, WING_NEST, WRITING_DESK, SADDLERY, EXTRA_STOOL, NIGHT_LIGHT, VISITORS_CHAIR, BOOK_STAND};
        allowed = .012f;
        for (int k = 0; k < COUNT(piece); k++)
            for (int spot = BAY_FIRST; spot <= BAY_LAST; spot++) {
                g = (Game){.page = PLAY, .poseTime = 77};
                g.p = (Save){.hp = 100, .weapon = SWORD, .area = HOME, .x = 0, .z = 0, .flags = ARMED | DEED};
                g.p.room.item[piece[k]] = spot;
                eye = (V){0, 2, 0};
                nv = 0;
                nookFurniture(&g);
                assert(onDisplay(&g.p, spot) == piece[k] && nv > 60);
                scan("A corner of the cottage", false, one ? 20 : 0);
                places_++;
            }
    }
    // Up to this point the scanner asks for *all* sides of a scene,
    // even geometry behind the eye. A close-up sets the renderer's
    // sight line. Leave the photographic views until the end so a step
    // on the bridge cannot make a dragon on Hop Hill disappear.
    assert(inView(eye.x+8,eye.z,1) && inView(eye.x-8,eye.z,1));
    assert(inView(eye.x,eye.z+8,1) && inView(eye.x,eye.z-8,1));
    if (MINE(337)) {
        allowed = .012f;
        const unsigned solved = CASE_BEGUN | (63u * CASE_NOTE) | ALL_LINKS | MINUTE_NAMED | MINUTE_DONE |
                                11 * MINUTE_HOUR | 11 * MINUTE_HAND;
        // The home changes during ordinary play and on a visit. Render
        // the room as well as its contents. The quilt meets the bed,
        // the key rests on its own stand and the cat owns the chair.
        for (int i = 0; i < 9; ++i)
            for (int id = 0; id <= 4; ++id)
                for (int use = 0; use < 2; ++use) {
                    country = WEST_ROOM;
                    wide = deep = 7.1f;
                    g = (Game){.page = use ? CASE_PAGE : PLAY, .poseTime = i*37+id*9,
                               .file = {.kind = PALACE_FILE, .mode = FILE_VISIT}};
                    g.p = (Save){.hp = 100, .area = WEST_ROOM, .city = TOLD_QUILL,
                                 .minuteCase = solved | (i/3)*MINUTE_LAMP | (i%3)*MINUTE_CLOTH |
                                               id*MINUTE_GUEST | (id && !use ? TOOK_TEA : 0)};
                    nv = printCount = 0;
                    room(country);
                    int empty = nv;
                    westScene(&g);
                    assert(empty > 600 && nv > empty+600 && nv < 28000*3);
                    scan("The West Window", false, one ? 10 : 0);
                    places_++;
                }
        wide = deep = 100;
        for (int i = 0; i < 6; ++i) {
            country = KINGS_REST;
            g = (Game){.page = PLAY, .poseTime = i*42};
            g.p = (Save){.hp = 100, .area = country, .city = TOLD_QUILL,
                         .minuteCase = solved | (i%3)*MINUTE_LAMP | (i<3 ? SIGN_BY_NAME : 0)};
            nv = printCount = 0;
            westSquare(&g);
            assert(nv > 60);
            scan("Over the door", true, one ? 10 : 0);
            places_++;
        }
        // Only these close-ups change the sight line.
        for (int site = MINT_TRAY; site <= BALLOON_TAG; ++site) {
            g.page = TALK;
            g.dialog = site;
            g.p.area = country = sites[site].area;
            nv = printCount = 0;
            assert(westCamera(&g) && nv > 60);
            scan("A key to the capital", true, one ? 10 : 0);
            places_++;
        }
    }
    if (MINE(336)) {
        country = FIELD;
        wide = deep = 100;
        allowed = .012f;
        for (int m=0; m<9; ++m) {
            for (int step=0; step<6; ++step) {
                const Site *s = sites + (m==4 ? DRY_KEY : RIVER_CASE);
                g = (Game){.page=CASE_PAGE, .poseTime=step*31};
                g.p = (Save){.area=FIELD, .hp=100, .flags=DEED, .x=s->x, .z=s->z-1.31f, .riverCase=CASE_BEGUN};
                if (m < 3) {
                    g.page = TALK;
                    g.dialog = WET_STEPS + m;
                } else if (m < 5) {
                    g.file = (FileView){.mode=FILE_EXHIBIT, .age=step*59, .byBridge=m==3};
                    g.p.riverCase = CASE_MASK ^ (m==4 ? CASE_CART : 0);
                } else if (m < 7)
                    g.file = (FileView){.mode=m==5 ? FILE_START : FILE_MEET, .byBridge=true};
                else
                    g.file = (FileView){.mode=m==7 ? FILE_DUEL : FILE_CHASE, .age=57, .point=step,
                        .slow=m==8, .here=step%3-1, .there=1-step%3};
                nv = printCount = 0;
                assert(caseScene(&g));
                assert(nv>60 && nv<9700*3);
                scan("A river in a box", true, one ? 20 : 0);
                places_++;
            }
        }
    }
    if (MINE(338)) {
        country = DRILL_YARD;
        wide = deep = 9.1f;
        allowed = .012f;
        for (int n = 0; n < YARD_ROUNDS; ++n)
            for (int view = 0; view < 12; ++view) {
                g = (Game){.page = YARD_PAGE, .poseTime = view*31};
                g.p = (Save){.hp = 100, .area = country, .hold = OWL_BADGE, .trials = YARD_ENTERED};
                Yard *y = &g.yard;
                *y = (Yard){.mode = YARD_FLOOR, .round = n, .fit = n, .tile = {1,3}};
                if (view < 3) {
                    y->mode = view == 0 ? YARD_BENCH : view == 1 ? YARD_RETURN : YARD_WELCOME;
                    y->time = 15;
                } else if (view < 6) {
                    y->tile[0] = view == 3 ? 1 : view == 4 ? (n == 1 ? 5 : n == 2 ? 4 : 6) : 21;
                    y->tile[1] = view == 5 ? 23 : 3;
                    y->active = view & 1;
                    y->time = view * 31;
                } else {
                    y->bout = true;
                    startBout(y);
                    g.opt.mode = 1;
                    for (int t = 0; t < 18 + (view-6)*31; ++t)
                        yardInput(&g,(Cmd){0});
                }
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(drillCamera(&g));
                assert(bare > 600 && nv > bare+600 && nv < 30000*3);
                scan("West yard", false, one ? 10 : 0);
                places_++;
            }
    }
    if (MINE(339)) {
        // A special camera takes over the entire actor pass. Drawing the
        // fair and then forgetting the fox used to pass the logic replay.
        allowed=.012f;
        for (int view=0;view<32;view++) {
            bool fox=view>=20;
            country=fox?SNOW_FAIR:SHED_ROOM;
            wide=deep=fox?22.f:5.2f;
            g=(Game){.page=BRAID_PAGE,.poseTime=view*43};
            g.p=(Save){.hp=100,.area=country,.flags=DEED,.made=SAW_SNOWFAIR,.braid=FOX_MISSING|FOX_WOOL};
            Braid *b=&g.braid;
            if (fox) {
                int den=(view-20)/3;
                g.p.braid|=LOOP_DYE|FOX_TUCK|FOX_PRINT;
                if (den)
                    g.p.braid|=FOX_FOUND|FOX_HOME|den*FOX_PLAY;
                b->mode=RACK_CALL;
                b->answer=((view-20)%3)*FOX_BEAT+FOX_BEAT/2;
            } else if (view<18) {
                b->mode=view%6==5?RACK_ASK:RACK_WEAVE;
                b->moves=view%6;
                b->row=view/6;
            } else {
                b->mode=RACK_RETURN;
                g.p.braid|=LOOP_DYE|FOX_TUCK|FOX_PRINT|FOX_FOUND|FOX_HOME;
                if (view==19)
                    g.p.braid|=FOX_STAR;
            }
            nv=printCount=0;
            room(country);
            int bare=nv;
            assert(pocketsCamera(&g));
            assert(nv>bare+600 && nv<36000*3);
            scan("Pockets",outside(country),one?5:0);
            places_++;
        }
    }
    if (MINE(340)) {
        country=WEIGH_HOUSE;
        allowed=.012f;
        wide=deep=9.11f;
        for(int i=0;i<44;i++) {
            g=(Game){.page=CASE_PAGE,.poseTime=53*i};
            g.p=(Save){.area=WEIGH_HOUSE,.hp=100,.lamps=LAMPS_KEPT,.z=-2,
                .thirdCup=CASE_BEGUN|CASE_NOTE*CASE_NOTES|CUP_PAIRS|FOUND_HOIST|WEIGHED_IN|BOTH_THREADS};
            g.file=(FileView){.kind=SALT_FILE,.mode=FILE_PANS,.age=i*7};
            if (i<16)
                g.p.thirdCup|=i*LEFT_DRUM;
            else if(i<18) {
                g.file.mode=FILE_THREAD;
                g.file.row=i-16;
            } else {
                g.p.thirdCup|=MAUD_SAFE|LEFT_DRUM|RIGHT_DRUM|LOWER_PIN;
                if (i<22) {
                    g.file.mode=FILE_RETURN;
                    g.file.age=(i-18)*32;
                } else if (i<24) {
                    g.p.thirdCup|=MAUD_SAID|TEA_TOGETHER;
                    g.file.mode=FILE_MEASURE;
                    g.file.row=i-22;
                } else {
                    g.p.thirdCup|=MAUD_SAID|TEA_TOGETHER|DOOR_HUNG|DAYS_DONE;
                    if (i%2) g.p.thirdCup|=OLD_ABOVE;
                    g.file.mode=i<26?FILE_TABLE:i<32?FILE_DAY:i<38?FILE_HELP:FILE_GIFT;
                    g.file.point=(i/2-1)%3;
                    g.file.step=i%2;
                    g.file.row=i%4;
                }
            }
            assert(validCup(&g.p));
            nv=printCount=0;
            room(country);
            int bare=nv;
            assert(cupCamera(&g) && nv>bare+600 && nv<35500*3);
            scan("The third cup",false,one?4:0);
            places_++;
        }
    }
    if (MINE(341)) {
        // At the jetty, below the glass and on both sides of the curtain.
        allowed=.012f;
        const int kit[]={0, SWORD, STAFF, BOW, MAUL};
        for (int i=0;i<72;i++) {
            bool wet=i<16, shore=i>=16 && i<24;
            country=i<24 ? OSIER_TOWN : DROWNED_STAGE;
            wide=deep=i<24 ? 26.f : 13.41f;
            g=(Game){.page=GREEN_PAGE,.poseTime=49*i};
            g.p=(Save){.area=country,.hp=100,.lake=SAW_OSIER,.weapon=kit[i%5],
                .curtain=TOOK_HOOD|REED_SPOOL|LIFELINE|SAW_STAGE|SAW_SIGN};
            g.green=(GreenWater){.age=i*7,.time=i*59,.mode=BELOW_WATER};
            if (wet) {
                g.green.x=2.3f*cosf(i);
                g.green.z=i-6.f;
                g.green.depth=.76f+i*.472f;
                g.green.kick=i*1.98f;
                g.green.face=.53f*i;
            } else if (shore) {
                g.green.mode=i<18 ? HOOD_PAGE : i<20 ? SPOOL_PAGE : STAGE_ENCORE;
                g.p.curtain|=LAMPS_UP|LAST_SEAT|GAVE_SHOW;
                if (i%2) g.p.curtain|=TOOK_SEAT;
            } else if (i<32) {
                g.green.mode=i<26 ? STAGE_RULES : i<29 ? STAGE_CHAIR : STAGE_BOW;
                if (i>=26) g.p.curtain|=PROMPT_CARD|LAMPS_UP;
                if (i>=29) g.p.curtain|=LAST_SEAT|TOOK_SEAT;
            } else {
                int state=(i-32)%8;
                g.green.mode=STAGE_FIGHT;
                g.fin=(Singer){.state=state,.age=1+(i-32)/8*6,.length=finLength(0,state),
                    .x=1.71f,.z=-1.28f,.fx=.33f,.fz=1.41f,.face=-.42f,.heading=2.73f,.lives=3,
                    .fromX=0,.fromZ=2.41f,.endX=2.59f,.endZ=-3.054f,.braced=state==FIN_REST,
                    .exposed=state==FIN_REST,.reel=state==FIN_BREATH ? 12 : 0};
                if(g.fin.age>=g.fin.length) g.fin.age=g.fin.length-1;
            }
            assert(validCurtain(&g.p));
            nv=printCount=0;
            if (!wet) room(country);
            int bare=nv;
            assert(greenCamera(&g) && nv>bare+600);
            // The scanner expects eye positions above zero. Move the
            // entire lake in one piece, retaining the original depths.
            if (wet)
                for (int j=0;j<nv;j++) verts[j].y+=43;
            scan(wet?"Sunken Osier":shore?"The last performance":"The footlights",false,one?4:0);
            places_++;
        }
    }
    if (MINE(342)) {
        // Three moving boards. Cover the vulnerable faces of a lowered
        // mallet, the next stroke, each gear direction and both brakes.
        allowed = .012f;
        country = DRILL_YARD;
        wide = places[country].width + 3;
        deep = places[country].depth + 3;
        const int kit[] = {SWORD, STAFF, BOW, MAUL};
        for (int i = 0; i < 96; i++) {
            bool duel = i >= 16;
            int n = i - 16;
            g = (Game){.page = WORKSHOP, .poseTime = 29 * i};
            g.p = (Save){.area = country, .hp = 100, .weapon = kit[i % 4],
                         .flags = ARMED, .maul = 1, .hold = HOLD_BITS,
                         .trials = YARD_ENTERED, .hammer = HEARD_HAMMER};
            Workshop *w = &g.bench;
            *w = (Workshop){.mode = duel ? FLOOR_FIGHT : FLOOR_ROUTE, .fighting = duel,
                            .x = treadDot(i % 3) + .1f, .z = (i % 7) * .7f - 2.83f,
                            .time = i * 37, .stride = i * .42f, .yaw = i * .57f, .moved = i % 3};
            if (duel) {
                w->step = n / 20 < 2 ? n / 20 : 2;
                w->side = n >= 60;
                w->phase = n / 4 % 5;
                w->duration = 24;
                w->clock = 24 - n % 4 * 7;
                w->lane = n % 3;
                w->shield = i % 4 == 1;
                w->wheel = i % 4 == 3 ? i % 25 + 1 : 0;
                w->draw = i % 4 == 2 ? i % 34 + 1 : 0;
                w->spark = w->phase == TREAD_LOCK ? 16 : 0;
                w->stop = w->phase == TREAD_FALL && i % 2;
            } else {
                w->cog = (i * 17) & 63;
                w->brake = i % 3;
            }
            nv = printCount = 0;
            room(country);
            int bare = nv;
            assert(workCamera(&g) && nv > bare + 600 && nv < 35500 * 3);
            scan(duel ? "Loose hammer" : "Inspection walk", false, one ? 4 : 0);
            places_++;
        }
    }
    if (MINE(343)) {
        // Include the old and new river, the two tools on the banks and
        // both sides of the berth. Only the bell floor replaces the room.
        allowed = .012f;
        country = TALLRAIN;
        wide = 36;
        deep = 53;
        const int views[] = {RAIN_ASK, RAIN_PAY, RAIN_STAIRWAY, RAIN_STONE, RAIN_GATE,
                             RAIN_REST, RAIN_HOME, RAIN_POST, RAIN_BASKET};
        for (int i = 0; i < COUNT(views); i++) {
            g = (Game){.page=RAIN_PAGE,.poseTime=i * 181,.rain={.mode=views[i], .age=i * 29}};
            g.p = (Save){.area = country, .hp = 100, .x = -4, .z = -28,
                         .tallrain = i % 2 ? SAILED_EAST : SAILED_EAST | FERRY_SHEET |
                           TALL_CHART | THREE_MUFFLES | NEW_CHANNEL | FROST_STONE | SAW_BEACON | VINE_PATH};
            nv = printCount = 0;
            room(country);
            int bare = nv;
            assert(rainCamera(&g));
            if (views[i] != RAIN_PAY)
                assert(nv > bare);
            assert(nv < 35500 * 3);
            scan("The ferry steps", false, one ? 5 : 0);
            places_++;
        }
    }
    if (MINE(344)) {
        allowed = .012f;
        country = TALLRAIN;
        wide = deep = 14;
        for (int i = 0; i < 84; i++) {
            int step = i % 7;
            g = (Game){.page=RAIN_PAGE,.poseTime=i * 23,.rain={.mode=RAIN_MARCH}};
            g.p = (Save){.area = country, .hp = 100, .weapon = i % 2 ? SWORD : 0,
                         .pets = i % 3 ? WALKIES : 0};
            g.drum = (Tambour){.phase=i*35, .z=-3.12f, .step=step, .beat=(i*19)%78, .length=78,
                               .round=i/7%3, .cycle=i/21%2, .guard=i%2, .frost=i%5==0,
                               .glow=i%3==1, .roots=i%2, .lives=3};
            nv = printCount = 0;
            bellFloor(&g);
            assert(nv > 600 && nv < 35500 * 3);
            scan("Tambour", false, one ? 4 : 0);
            places_++;
        }
    }
    if (MINE(345)) {
        allowed = .012f;
        wide = 14;
        deep = 18;
        // Before and after Pinda's map goes up. Check Brim's gesture
        // and the whole curl of peel hanging from the stove.
        for (int i = 0; i < 12; ++i) {
            country = i % 3 == 0 ? SHIP_DECK : GALLEY;
            bool talk = i % 3 == 1;
            g = (Game){.page=talk ? TALK : PLAY, .dialog=talk ? GALLEY_BRIM : 0,
                       .poseTime=i * 77};
            g.p = (Save){.area=country, .hp=100, .x=2, .z=3,
                         .passage=FIRST_VOYAGE | FED_CREW | TRUE_NORTH | BOW_COMPASS,
                         .tallrain=SAILED_EAST | (i >= 3 ? MAP_POSTED | RETURN_CARGO : 0)};
            nv = printCount = 0;
            room(country);
            int bare = nv;
            if (talk)
                assert(shipCamera(&g));
            else
                shipScene(&g);
            assert(nv > bare && nv < 35500 * 3);
            scan("The new chart and the oranges", false, one ? 4 : 0);
            places_++;
        }
    }
    if (MINE(346)) {
        allowed = .012f;
        for (int i = 0; i < 16; ++i) {
            bool lower = i & 1;
            country = lower ? UNDERGLASS : SUNDRIFT;
            wide = lower ? WELL_W : DUNE_W;
            deep = lower ? WELL_D : DUNE_D;
            unsigned k = FOUND_SANDS | MET_TAVI | (lower || i >= 4 ? TWIN_SHADE : 0);
            if (lower || i >= 8)
                k |= UNDER_SAND;
            if (i >= 6)
                k |= LATCH_ONE | LATCH_TWO | LATCH_FOUR | 19u * CUP_LEVEL;
            if (i >= 8)
                k |= SPARE_TOOTH | (lower ? LAMP_GARDEN : SUN_GARDEN);
            if (i >= 10)
                k |= GARDEN_SHOOT | LENS_FOUND;
            g = (Game){.page=PLAY, .poseTime=i*79, .p={.area=country,.hp=100,
                       .sundrift=k, .x=0, .z=lower?-11:-26}};
            nv = printCount = 0;
            room(country);
            int bare=nv;
            desertLife(&g);
            assert(nv>bare && nv<35500*3);
            scan(lower ? "The water clock" : "Sundrift", false, one ? 8 : 0);
            places_++;
        }
    }
    if (MINE(347)) {
        allowed = .012f;
        const int views[] = {SAND_INTRO, SAND_BELOW, SAND_LENS, SAND_BED, SAND_MINUTE,
                             SAND_CHECK, SAND_WOKEN, SAND_BED, SAND_SAIL, SAND_REST, SAND_CUPS};
        for (int i = 0; i < COUNT(views); i++) {
            country = i < 2 || i == 3 || i == 9 ? SUNDRIFT : i == 8 ? SHIP_DECK : UNDERGLASS;
            wide = DUNE_W;
            deep = DUNE_D;
            g = (Game){.page=SAND_PAGE,.poseTime=131*i,.sand={.mode=views[i]},
                       .p={.area=country, .hp=100, .tallrain=FERRY_HOME,
                           .sundrift=FOUND_SANDS | TWIN_SHADE | LATCH_FOUR | LATCH_TWO |
                                    SPARE_TOOTH | GARDEN_SHOOT | (i==3 || i==9 ? SUN_GARDEN : LAMP_GARDEN)}};
            nv = printCount = 0;
            room(country);
            int bare=nv;
            assert(country == SHIP_DECK ? shipCamera(&g) : sandCamera(&g));
            assert(nv>bare && nv<35500*3);
            scan("The Minute Garden",false,one?8:0);
            places_++;
        }
    }
    if (MINE(348)) {
        // Both directions, the loose door and a mark tied to the fixed ring.
        for (int tide = 0; tide < 2; ++tide)
            for (int i = 0; i <= 12; ++i) {
                country = TRESTLE;
                wide = PILE_X;
                deep = PILE_Z;
                unsigned k = CASE_BEGUN | (tide ? FLOOD_UP : 0) |
                             (i % 2 ? MARK_DOOR : MARK_RING | (tide ? 0 : MARKED_EAST));
                g = (Game){.page=QUAY_PAGE, .poseTime=37*i,
                           .p={.area=TRESTLE,.hp=100,.quay=k},
                           .quay={.mode=QUAY_CHANGE,.age=i*10}};
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(trestleCamera(&g));
                assert(nv > bare && nv < 35500*3);
                scan("House on rails",false,one?6:0);
                places_++;
            }
    }
    if (MINE(349)) {
        const int views[] = {QUAY_OUT, QUAY_WATCH, QUAY_SHOP, QUAY_PAY, QUAY_SEW, QUAY_LOFT,
            QUAY_TIE, QUAY_KNOT, QUAY_ROLL, QUAY_CHOOSE, QUAY_CHECK, QUAY_LAUNCH, QUAY_CAST,
            QUAY_CAST, QUAY_CAST, QUAY_LANDED};
        for (int tide = 0; tide < 2; ++tide)
            for (int i = 0; i < COUNT(views); i++) {
                country = views[i] == QUAY_OUT ? SHIP_DECK : TRESTLE;
                wide = deep = 32;
                g = (Game){.page=QUAY_PAGE,.poseTime=53*i,.quay={.mode=views[i],.lane=i%3,
                        .flight=i%3 * 10, .aim=2, .tick=i*43}, .p={.area=country,.hp=100,
                        .quay=(tide?FLOOD_UP:0) | (i==7?MARK_RING:i==8?MARK_DOOR:
                               i>=11?PENNANT_ON|(tide?NAME_PROW:NAME_OARS):0)}};
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(trestleCamera(&g));
                assert(nv > bare && nv < 35500*3);
                scan("The naming",false,one?6:0);
                places_++;
            }
    }
    if (MINE(350)) {
        const int scenes[] = {STEP_OUT, STEP_TRACK, STEP_TRACK, STEP_TRACK, STEP_NUT,
                              STEP_GATE, STEP_TRAIL, STEP_CODA};
        for (int i = 0; i < COUNT(scenes); ++i) {
            country = i ? FARSTEP : SHIP_DECK;
            wide = deep = 32;
            g = (Game){.page=FARSTEP_PAGE,.poseTime=59*i,
                       .p={.area=country,.hp=100, .quay=NAME_PROW,
                           .farstep=FORK_READY | (i >= 6 ? STRAPS_CUT : 0) | (i == 7 ? HEEL_TRAIL : 0)},
                       .foot={.mode=scenes[i],.site=i >= 1 && i <= 3 ? HEEL_ROCK + i - 1 : FOREST_FORK}};
            nv = printCount = 0;
            room(country);
            int bare = nv;
            assert(farstepCamera(&g));
            assert(nv > bare && nv < 35500*3);
            scan("One Tree Behind",false,one?6:0);
            places_++;
        }
    }
    if (MINE(351)) {
        country = FARSTEP;
        wide = STEP_EAST;
        deep = STEP_NORTH;
        for (int leg = 0; leg < ROOT_SPANS; ++leg)
            for (int i = 0; i <= 8; ++i) {
                g = (Game){.page=FARSTEP_PAGE, .poseTime=i*3,
                           .p={.area=country, .hp=100, .farstep=FORK_READY},
                           .foot={.mode=STEP_SONG,.leg=leg,.place=i%3,.move=i*3}};
                for (int j = 0; j < 2; ++j) {
                    int k = firstTrack(leg, j);
                    g.foot.previous[j] = k;
                    g.foot.beat[j] = nextTrack(leg, j, i%2, k);
                }
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(farstepCamera(&g));
                assert(nv > bare && nv < 35500*3);
                scan("Crossing roots",false,one?6:0);
                places_++;
            }
    }
    if (MINE(352)) {
        country = FARSTEP;
        wide = STEP_EAST;
        deep = STEP_NORTH;
        g = (Game){.p={.area=country,.hp=100,.farstep=FORK_READY,.pets=WALKIES,
                       .quay=PENNANT_ON,.school=SCHOOL_LESSONS}};
        hedgeBegin(&g);
        for (int i=0; i<=300; ++i) {
            g.poseTime=i;
            hedgeInput(&g, (Cmd){.hit=i==86?R:0});
            assert(g.foot.mode==STEP_BOUT);
            if (i%15)
                continue;
            nv = printCount = 0;
            room(country);
            int bare = nv;
            assert(farstepCamera(&g));
            assert(nv > bare && nv < 35500*3);
            scan("The two keepers",false,one?6:0);
            places_++;
        }
    }
    if (MINE(353)) {
        // The coat after its fourth button, an interrupted meal and
        // both faces in the waves from all four landings.
        const int visits[] = {NET_LOFT, GALLEY, TALLRAIN, SUNDRIFT, TRESTLE, FARSTEP};
        const float z[] = {-2.5f, 3.64f, -31, -31, -18, -24};
        for (int v = 0; v < COUNT(visits); ++v) {
            country = visits[v];
            wide = places[country].width + .1f;
            deep = places[country].depth + .1f;
            for (int i = 0; i <= 150; i += v == 1 ? 6 : 25) {
                g = (Game){.page=SLEEVE_PAGE, .poseTime=156+i,
                           .p={.area=country, .hp=100, .x=v < 2 ? 2.656f : 0, .z=z[v],
                               .sleeve=v ? NETTLE_SAILED : FOUR_LETTERS | FOUR_BUTTONS},
                           .hem={.mode=!v ? HEM_OFFER : v == 1 ? HEM_SAIL : HEM_LAND, .age=i}};
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(shipCamera(&g));
                assert(nv > bare && nv < 35500 * 3);
                scan("Four invitations", false, one ? 6 : 0);
                places_++;
            }
        }
    }
    fflush(stdout);
    if (MINE(354)) {
        // The door appears only after Nettle has sailed. At supper the
        // guests sit at the same table that carries the moving little boat.
        nv = printCount = 0;
        country = INN;
        wide = places[country].width + .1f;
        deep = places[country].depth + .1f;
        room(country);
        pearDoor();
        scan("Green door", false, one ? 6 : 0);
        ++places_;
        country = PEAR_YARD;
        wide = places[country].width + .1f;
        deep = places[country].depth + .1f;
        for (int v = 0; v < 2; v++) {
            for (int i = 0; i < 20; ++i) {
                int mode = i < 4 ? AT_THE_HEAD : i < 12 ? ABOARD_FERRY : i < 16 ? AT_SUPPER
                           : i == 16 ? YARD_NOTE : i == 17 ? LAST_PLACE : i == 18 ? SERVED : OLD_SEAT;
                g = (Game){.page = SUPPER_PAGE, .poseTime = 13 + 67 * i,
                           .p = {.area = country, .hp = 100, .z = -4.21f, .sleeve = NETTLE_SAILED,
                                 .pearYard = PEAR_GATE | PEAR_GUESTS | BREAD_ASHORE | STEW_ASHORE |
                                             (mode == AT_SUPPER || mode == OLD_SEAT ?
                                                  (v ? EXTRA_CHAIR : LATE_TRAY) : 0)},
                           .meal = {.mode = mode, .age = i * 31, .story = i % 4, .guest = i % 4,
                                    .boat = {.want = v ? STEW_PORTS : BREAD_PORTS,
                                             .place = {(i + 4) % BERTHS}}}};
                nv = printCount = 0;
                room(country);
                int bare = nv;
                assert(supperCamera(&g));
                assert(nv > bare && nv < 35500 * 3);
                scan("Pear yard", false, one ? 6 : 0);
                ++places_;
            }
        }
    }
    if (MINE(600))
        movingFaces();
    if (MINE(601))
        travelingFaces();
    fflush(stdout);
    assert(!one || scans > 0); // A misspelled or stale probe must not pass.
    assert(!failed);
    if (one && (only == 600 || only == 601)) {
        printf("PASS %d close views, largest exposed overlap %.4f square metres\n", scans, worst);
        return 0;
    }
    printf("PASS %d places, nothing flashes: %.3f square metres at the most, %.1f in all\n", places_, worst, total);
}
