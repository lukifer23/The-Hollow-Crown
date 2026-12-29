#include "pilot.h"
#include <stdlib.h>

// Compare with the grid itself. Exercise both diagonals, signed page
// boundaries, aliasing entries, cameras above boulders and wide probes.
static void sampleGround(float x, float z) {
    float u = floorf(x * .5f) * 2, v = floorf(z * .5f) * 2;
    float a = (x - u) * .5f, b = (z - v) * .5f;
    float low = terrainVertex(u, v), high = terrainVertex(u + 2, v + 2);
    float h = a > b ? low * (1 - a) + terrainVertex(u + 2, v) * (a - b) + high * b
                    : low * (1 - b) + terrainVertex(u, v + 2) * (b - a) + high * a;
    assert(ground(x, z) == h);
}

static void sampleGrove(float x, float z, float r, float h, bool camera) {
    Point a = {-1,-1}, b = {-1,-1};
    bool hit = groveContact(x, z, r, h, camera, &a), found = false;
    // Independent 5 by 5 enumeration, including off the sheet.
    int sx = (int)floorf(x / 4), sz = (int)floorf((z - HEART_Z) / 4);
    assert(r <= 5);
    for (int row = sz - 2; !found && row <= sz + 2; row++) {
        for (int col = sx - 2; col <= sx + 2; col++) {
            Tree t;
            int i = (int)floorf(col * .125f), j = (int)floorf(row * .125f);
            if (!plantedTree(i, j, 8 * (row - 8 * j) + col - 8 * i, &t))
                continue;
            bool rock = t.kind == TREE_BOULDER;
            float reach = r + t.size * (rock ? 1.02f : .3f);
            float top = t.size * (rock ? 1.3f : t.kind == TREE_CEDAR ? 10.3f : 7.4f);
            float dx = x - t.x, dz = z - t.z;
            if ((!camera || rock) && h <= top && dx * dx + dz * dz < reach * reach) {
                b = (Point){t.x, t.z};
                found = true;
                break;
            }
        }
    }
    assert(hit == found && a.x == b.x && a.z == b.z);
}

static void joins(void) {
    // Cover the two sides of the terrain, root and relief cells, including
    // exact negative edges, signed zero and the drop below the valley.
    for (int m = -1024; m <= 1024; m += 2) {
        float edges[] = {nextafterf(m, -INFINITY), m, nextafterf(m, INFINITY), m + .27f};
        for (int n = 0; n < COUNT(edges); n++) {
            float x = edges[n], z = x - HEART_Z;
            assert(blockX(x) == (int)floorf(x / FIELD_CELL));
            assert(blockZ(x) == (int)floorf(z / FIELD_CELL));
            assert(fieldFloor(x / 4) == (int)floorf(x / 4));
            assert(fieldFloor(z / 4) == (int)floorf(z / 4));
            assert(fieldFloor(x * .5f) == (int)floorf(x * .5f));
        }
    }
    assert(fieldFloor(-0.f) == 0);
    assert(blockX(-.001f) == -1 && blockX(-32) == -1 && blockX(-32.01f) == -2);
    assert(blockZ(23.99f) == -1 && blockZ(-8) == -1 && blockZ(-8.01f) == -2);
    assert(reliefAt(COUNTRY_SIDE, 0) && !reliefAt(EAST_END, 0) && !reliefAt(-COUNTRY_SIDE - 1, 2));
    int edges = 0, trees = 0, pages = 0;
    assert(!reliefAt(-5, -9) && !reliefAt(0, FIRST_ROW - 1) && reliefAt(0, -17) &&
           !reliefAt(4, -16));
    for (int j = FIRST_ROW; j < COUNTRY_SIDE; ++j)
        for (int i = -COUNTRY_SIDE; i < EAST_END; ++i) {
            const Relief *p = reliefAt(i, j), *east = reliefAt(i + 1, j),
                         *north = reliefAt(i, j + 1);
            if ((j < -COUNTRY_SIDE && (i < -SOUTH_SIDE / 2 || i >= SOUTH_SIDE / 2)) ||
                (i >= COUNTRY_SIDE && (j < PASS_ROW || j >= PASS_ROW + SOUTH_SIDE))) {
                assert(!p);
                continue;
            }
            assert(p);
            ++pages;
            float seamX = i * FIELD_CELL, seamZ = HEART_Z + j * FIELD_CELL;
            sampleGround(seamX - .01f, seamZ);
            sampleGround(seamX + .4f, seamZ + .2f);
            sampleGround(seamX + 8.2f, seamZ + .5f);
            sampleGround(seamX + .4f, seamZ + .4f);
            sampleGrove(seamX, seamZ - .01f, 2, .1f, false);
            sampleGrove(seamX - .01f, seamZ, .32f, 0, true);
            for (int k = 0; k < 17; ++k) {
                if (east) {
                    assert(p->level[17 * k + 16] == east->level[17 * k]);
                    float x = (i + 1) * FIELD_CELL, z = HEART_Z + j * FIELD_CELL + k * 2;
                    assert(fabsf(ground(x - .001f, z) - ground(x + .001f, z)) < .025f);
                    ++edges;
                }
                if (north) {
                    assert(p->level[17 * 16 + k] == north->level[k]);
                    float x = i * FIELD_CELL + k * 2, z = HEART_Z + (j + 1) * FIELD_CELL;
                    assert(fabsf(ground(x, z - .001f) - ground(x, z + .001f)) < .025f);
                    ++edges;
                }
            }
            for (int k = 0; k < 64; ++k) {
                Tree t;
                if (!plantedTree(i, j, k, &t))
                    continue;
                ++trees;
                assert(t.size * (t.kind == TREE_BOULDER ? 1.02f : .3f) < 1.61f);
                assert(!villageBlock(i, j));
                assert(blockX(t.x) == i && blockZ(t.z) == j);
                assert((int)floorf(t.x / 4) - i * 8 == k % 8 &&
                       (int)floorf((t.z - HEART_Z) / 4) - j * 8 == k / 8);
                assert(!onLane(t.x, t.z, .9f));
                assert(solid(FIELD, t.x, t.z, .1f));
                assert(groveContact(t.x, t.z, .1f, 0, false, NULL));
                sampleGrove(t.x, t.z, .49f, 0, false);
                sampleGrove(t.x, t.z, .32f, 1, true);
                sampleGrove(t.x, t.z, 2, 15, false);
                sampleGrove(t.x + 1, t.z - 1, 5, 0, false);
            }
        }
    assert(pages == PAGE_COUNT && inCountry(0, -477, 0) && inCountry(0, -477.01f, 0));
    assert(beforeSaltwake(0, -477, 0) && !beforeSaltwake(0, -477.01f, 0));
    assert(inCountry(0, -733.9f, 0) && !inCountry(0, -734, 0));
    printf("PASS %d matching terrain edge samples and %d collision roots\n", edges, trees);
}

static void roads(void) {
    int blocked = 0;
    float travel = 0, worst = 0;
    for (int i = 0; i < nlanes; ++i) {
        const Track *t = lanes + i;
        for (int j = 1; j < t->count; ++j) {
            Point a = t->path[j - 1], b = t->path[j];
            float length = dist(a.x - b.x, a.z - b.z);
            travel += length;
            int n = (int)ceilf(length * 5);
            float prev = surface(FIELD, a.x, a.z);
            for (int k = 1; k <= n; ++k) {
                float x = a.x + (b.x - a.x) * k / n, z = a.z + (b.z - a.z) * k / n;
                float h = surface(FIELD, x, z);
                if (solid(FIELD, x, z, .51f) || fabsf(h - prev) > .335f) {
                    fprintf(stderr, "%s step %d at %.2f,%.2f Δ%.2f solid=%d\n", t->name, j, x, z,
                            h - prev, solid(FIELD, x, z, .51f));
                    ++blocked;
                    break;
                }
                worst = fmaxf(worst, fabsf(h - prev));
                prev = h;
            }
        }
    }
    assert(!blocked);
    printf("PASS %.1f m of connecting lanes, %.3f m largest rise over 20 cm\n", travel, worst);
}

// Cross page boundaries on all four sides of each footprint, including
// the last supported radius and the uncached path for a wider sweep.
static void edgeOfMark(void) {
    int hits = 0, neighbors = 0;
    const float radii[] = {.32f, 2, 2.25f};
    for (int i = 0; i < NMARKS; ++i) {
        const Waymark *m = waymarks + i;
        if (m->w <= 0)
            continue;
        for (int j = 0; j < COUNT(radii); j++)
            for (int k = 0; k < 4; k++) {
                float r = radii[j], width = k < 2 || !m->d ? m->w : m->d;
                float u = (k % 2 ? 1 : -1) * (width + r - .002f);
                float x = m->x + (k < 2 ? u : 0), z = m->z + (k < 2 ? 0 : u);
                if (!inCountry(x, z, r) || (fabsf(x) < 60 && fabsf(z - HEART_Z) < 60))
                    continue;
                assert(countryObstruction(x, z, r, 0, false));
                hits++;
                if (r <= 2 && (blockX(x) != blockX(m->x) || blockZ(z) != blockZ(m->z)))
                    neighbors++;
            }
    }
    assert(neighbors > 0);
    printf("PASS %d approaches to landmarks including %d across a page edge\n", hits, neighbors);
}
// Pass the Three Buckets along the street in both directions. The
// lamp at (39.06, -577.02) used to fill the lens on the way to Bess.
static void saltStep(void) {
    Game t = {0};
    for (int way = -1; way <= 1; way += 2) {
        Save p = {.hp = 100, .area = FIELD, .yaw = way < 0 ? 3.0111f : .3605f, .x = 40.1f, .z = -578};
        resume(&t, p);
        t.pitch = .115f;
        float nearestLamp = 10, closest = 10, jump = 0;
        for (int step = -51; step <= 51; ++step) {
            t.p.z = p.z + way * step * .1f;
            float old = t.view.arm;
            updateCamera(&t, step == -51);
            nearestLamp = fminf(nearestLamp, dist(t.view.x - 39.06f, t.view.z + 577.02f));
            if (step >= 27)
                closest = fminf(closest, t.view.arm);
            if (step > -51)
                jump = fmaxf(jump, old - t.view.arm);
        }
        printf("Three Buckets %d, lamp %.3f, arm %.3f, step %.3f\n", way, nearestLamp, closest, jump);
        assert(nearestLamp > 1 && closest > 2.3f && jump < .62f);
    }
}

void regionalChecks(void) {
    saltStep();
    edgeOfMark();
    joins();
    roads();
    assert(ground(48, 172) > 50);
    // Crossing a sheer lip of the eastern falls.
    Point a = {192, 56}, b = {203, 56};
    assert(!sweptShot(FIELD, a, 3, b, 5));
    assert(sweptShot(FIELD, a, 25, b, 25));
    // Above the original watchtower the same ray may now pass through sky.
    assert(!sweptShot(FIELD, (Point){6, 69}, 12, (Point){10, 69}, 12));
    assert(sweptShot(FIELD, (Point){6, 69}, 34, (Point){10, 69}, 34));
    // Both openings work below the arch and stop the camera at the
    // keystone and the piers. The cart gate has the lower clearance.
    assert(!solid(FIELD, 408, -34, .65f) && !solid(FIELD, 447, -64, .65f));
    assert(solid(FIELD, 408, -30.29f, .31f) && solid(FIELD, 449.57f, -64, .31f));
    assert(!cameraBlocked(FIELD, 408, -34, 7) && cameraBlocked(FIELD, 408, -34, 9));
    assert(!cameraBlocked(FIELD, 447, -64, 4) && cameraBlocked(FIELD, 447, -64, 5.3f));
    Save p = {.hp = 100, .x = -259, .z = 24};
    assert(!recoverPosition(&p) && !valid(&p));
    p.x = 48;
    p.z = 171;
    assert(valid(&p) && recoverPosition(&p));
}
