#include "pilot.h"
#include <stdlib.h>
Game g;
static FILE *trace, *points;
static int tick, lap;
static int receipts, expenses, peakCoins, sales, purchases, forged;
static bool rewarded;

void recordLap(int index) {
    lap = index;
}
void markHeld(const char *name, Cmd c) {
    // Each rendered replay frame consumes two real simulation ticks.
    if (tick & 1)
        cmd(c);
    if (points) {
        assert(tick > 0);
        if (lap)
            fprintf(points, "lap%02d_", lap);
        fprintf(points, "%s %d %.3f %.3f %d %d\n", name, (tick - 1) / 2, g.p.x, g.p.z, g.p.area,
                g.page);
    }
}
void mark(const char *name) {
    markHeld(name, (Cmd){0});
}
void cmd(Cmd c) {
    tick++;
    if (trace)
        fprintf(trace, "%.9g %.9g %u %u %.9g %.9g\n", c.x, c.z, c.held, c.hit, c.turn, c.tilt);
    int before = g.p.gold, page = g.page, station = g.shop;
    step(&g, c);
    if (g.page == PLAY && g.neighbors.glass)
        assert(neighborInView(&g));
    // Gross flows matter for pricing. A reload at the title screen
    // does not count as receiving all of the traveler's current coins.
    if (trace && page >= PLAY) {
        int difference = g.p.gold - before;
        if (difference > 0)
            receipts += difference;
        if (difference < 0)
            expenses -= difference;
        if (page == SHOP && station == SELL)
            sales += difference;
        if (page == SHOP && station == BUY)
            purchases -= difference;
        if ((page == SHOP && station == ANVIL) || (page == WORKSHOP && difference < 0))
            forged -= difference;
        if (g.p.gold > peakCoins)
            peakCoins = g.p.gold;
    }
    if (g.save || (c.hit & SELECT))
        checkDirections(&g);
    finishSave(&g);
    assert(g.save == 0);
}
void press(int b) {
    cmd((Cmd){.held = b, .hit = b});
    cmd((Cmd){0});
}
void go(float x, float z) {
    assert(g.page == PLAY);
    for (int n = 0; n < 1200; n++) {
        float dx = x - g.p.x, dz = z - g.p.z, d = dist(dx, dz);
        if (d < .18f)
            return;
        float s = sinf(g.p.yaw), c = cosf(g.p.yaw);
        cmd((Cmd){.x = (dx * c - dz * s) / d, .z = (dx * s + dz * c) / d, .held = SPRINT});
    }
    fprintf(stderr, "Blocked %.2f %.2f -> %.2f %.2f area %d page %d\n", g.p.x, g.p.z, x, z,
            g.p.area, g.page);
    abort();
}
void use(int i) {
    if (nearest(&g) != i) {
        fprintf(stderr, "Expected %d got %d at %.2f %.2f\n", i, nearest(&g), g.p.x, g.p.z);
        abort();
    }
    press(A);
    if (g.page == TALK) {
        if (i == IVI_FRAMES && (wildFriend(&g.p) || (wildCount(&g.p) == 6 && wildPin(&g) < 0)))
            mark(wildFriend(&g.p) ? "iviThanks" : "iviNote");
        if (i == KEEPER) {
            mark(g.p.flags & PAID ? rewarded ? "afterword" : "reward" : "orrin");
            rewarded |= (g.p.flags & PAID) != 0;
        }
        if (i == SMITH)
            mark("talla");
        if (i == TRACK)
            mark("tracks");
        for (int n = 0; n < 20; n++)
            cmd((Cmd){0});
        press(A);
    }
}

void look(float x, float z, float pitch) {
    float angle = atan2f(x - g.p.x, z - g.p.z);
    float speed = .016f + .006f * g.opt.speed;
    for (int j = 0; j < 200; j++) { // Right round, if it has to be
        float turn = remainderf(angle - g.p.yaw, 2 * PI) / speed;
        float tilt = (pitch - g.pitch) / speed;
        if (fabsf(turn) < .001 && fabsf(tilt) < .001)
            break;
        cmd((Cmd){.turn = clamp(turn, -1, 1), .tilt = clamp(tilt, -1, 1)});
    }
    for (int n = 0; n < 18; n++)
        cmd((Cmd){0});
    if (g.page != PLAY || fabsf(g.pitch - pitch) >= .01f)
        fprintf(stderr, "Looking from page %d at %.2f, not %.2f\n", g.page, g.pitch, pitch);
    assert(fabsf(remainderf(g.p.yaw - angle, 2 * PI)) < .01f && fabsf(g.pitch - pitch) < .01f);
}

bool startRecording(const char *filename) {

    trace = fopen(filename, "a+");
    points = fopen("points.txt", "a");
    if (!trace || !points)
        return false;
    rewind(trace);
    int c;
    while ((c = fgetc(trace)) != EOF)
        tick += c == '\n';
    assert(!ferror(trace));

    return true;
}
void stopRecording(void) {
    if (trace) {
        if (tick & 1)
            cmd((Cmd){0});
        assert(!fclose(trace) && !fclose(points));
        printf("Trade  in %d  out %d  peak %d  sold %d  bought %d  forge %d\n", receipts, expenses,
               peakCoins, sales, purchases, forged);
    }
}

void landFish(void) {
    if(g.page==PLAY) use(g.p.area == WINDMERE ? WISH_POOL : FISH);
    assert(g.page == ANGLING);
    for (int i = 0; i < 250 && g.rod.mode != BITE; i++) {
        if (i == 62)
            mark("float");
        cmd((Cmd){0});
    }
    assert(g.rod.mode == BITE);
    mark("bite");
    press(A);
    assert(g.rod.mode == REEL);
    // The test follows the same float and band shown to a player.
    for (int i = 0; i < 400 && g.rod.mode == REEL; i++) {
        float e = g.rod.trout - g.rod.cursor;
        unsigned dir = e > .049f ? RIGHT : e < -.049f ? LEFT : 0;
        cmd((Cmd){.held = A | dir});
        if (i == 60)
            mark("reel");
    }
    assert(g.rod.mode == LANDED && g.p.fish > 0);
    mark("trout");
    int n = g.p.fish;
    for (int i = 0; i < 128; i++)
        cmd((Cmd){.held = A});
    assert(g.rod.mode == LANDED && g.p.fish == n);
    press(A);
    assert(g.page == PLAY);
}

void wearReward(int id, const char *front, const char *back) {
    assert(g.page == PLAY && g.outfitTimer && g.p.outfit != id && canWear(&g.p, id));
    int old = g.p.outfit;
    press(SELECT);
    press(LEFT);
    press(LEFT);
    assert(g.page == BOOK && g.bookTab == OUTFITS && g.row == outfitRow(id));
    for (int i = 0; i < 21; i++)
        cmd((Cmd){0});
    mark(front);
    press(Y);
    for (int i = 0; i < 19; i++)
        cmd((Cmd){0});
    mark(back);
    assert(g.p.outfit == old);
    press(A);
    assert(g.page == BOOK && g.bookTab == OUTFITS && g.p.outfit == id && valid(&g.p));
    Save loaded;
    assert(load(g.slot, &loaded) == SLOT_READY && loaded.outfit == id && loaded.xp == g.p.xp);
    press(B);
    assert(g.page == PLAY && !g.dodge);
}

// No world coordinates. Read the same needle shown during play and steer
// the two sticks. Stop at the first action prompt, including a lily's rim.
void seek(int expected, const char *frame) {
    approach(expected, 0, frame);
}

void approach(int expected, float remaining, const char *frame) {
    assert(g.page == PLAY && g.opt.guide);
    // A full walk across Hearthvale can exceed 500 m, plus bridge turns.
    int budget = g.p.area == FIELD ? 9300 : expected == WILD_TARGET ? 7800 : 4400;
    for (int n = 0; n < budget; n += 2) {
        if (expected == -4 && remaining == 0 && !g.pin) {
            if (frame)
                mark(frame);
            return;
        }
        if(goal(&g)->site!=expected) {
            fprintf(stderr,"Quest %s needs '%s' (%d) instead of %d in %s at %.2f %.2f\n",
                questTitle(g.p.tracked),goal(&g)->goal,goal(&g)->site,expected,
                places[g.p.area].name,g.p.x,g.p.z);
            assert(0);
        }
        int species=fieldPin(&g);
        if(species<0) species=unseenKind(&g.p);
        if (expected == GOOSE_TARGET)
            species = BARLEY_GOOSE;
        if (expected == CRAB_TARGET)
            species = KETTLE_CRAB;
        if(expected==-8 || expected==-9) {
            const Enemy *e=g.enemy+(expected==-8?CACHE_STONE:WOOD_MOTH);
            if(dist(g.p.x-e->x,g.p.z-e->z)<6.25f && clear(g.p.area,g.p.x,g.p.z,e->x,e->z)) return;
        }
        if ((expected >= 0 && g.target == expected) ||
            (expected == -3 && g.target >= HERB1 && g.target <= HERB4 &&
             !(g.p.picked & (1 << (g.target - HERB1)))) ||
            (expected == -10 && g.target == nextApple(&g.p)) ||
            (expected == HART_TARGET && !followsLane(&g.p) &&
             nearbyPlace(&g) == garlandMark(&g.p)) ||
            (expected == POT_TARGET && nearbyPlace(&g) == potteryLead(&g.p)) ||
            (expected == LINE_TARGET && nearbyPlace(&g) == lineLead(&g.p)) ||
            (expected == CLASS_TARGET && nearbyPlace(&g) == classLead(&g.p)) ||
            (expected == ROAD_TARGET && nearbyPlace(&g) == roadLead(&g.p)) ||
            (expected == SIGNAL_TARGET && onDisk(&g.p)) ||
            (expected == PETAL_TARGET && onLily(&g.p) == nextLily(&g.p)) ||
            ((expected == WILD_TARGET || expected == CRAB_TARGET || expected == GOOSE_TARGET) &&
             g.wild.subject >= 0 && homeOf(&g.wild, g.wild.subject)->kind == species)) {
            if (frame)
                mark(frame);
            return;
        }
        Point t;
        float d;
        assert(guideTurn(&g, &t, &d) && g.guide.found && isfinite(d));
        if (remaining > 0 && d <= remaining) {
            if (frame)
                mark(frame);
            return;
        }
        for (int k = 0; k < 2; k++) {
            float x = t.x - g.p.x, z = t.z - g.p.z;
            float angle = atan2f(x, z);
            float turn = clamp(remainderf(angle - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
            float dir = angle - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
            cmd((Cmd){.turn = turn, .x = sinf(dir), .z = cosf(dir)});
            assert(g.page == PLAY && g.p.hp > 0);
        }
    }
    Point next;
    if (guideTurn(&g,&next,&remaining)) {
        fprintf(stderr,"Guide stalled to %d at %.4f %.4f via %.4f %.4f of %.4f %.4f (%d / %d) riding=%d target=%d\n",
                expected,g.p.x,g.p.z,next.x,next.z,g.guide.goal.x,g.guide.goal.z,g.guide.next,g.guide.count,g.p.riding,g.target);
        for(int n=0;n<RESIDENTS;n++){
            Site s=liveSite(&g,actorSite(n));
            if(s.area==g.p.area && dist(s.x-g.p.x,s.z-g.p.z)<3)
                fprintf(stderr,"%s at %.3f %.3f\n",s.name,s.x,s.z);
        }
    }
    assert(0);
}

void findCottage(const char *view) {
    press(SELECT);
    press(A);
    if (g.regionChart)
        press(X);
    int n = 0;
    do {
        press(DOWN);
        assert(++n <= nlandmarks && mapLandmark(&g.p, g.row) >= 0);
    } while (landmarks[mapLandmark(&g.p, g.row)].site != COTTAGE);
    press(A);
    assert(g.pin && goal(&g)->site == -4);
    approach(-4, 3.55f, view);
    go(10, -16.64f);
    assert(g.target == COTTAGE);
    use(COTTAGE);
    assert(g.p.area == HOME);
}

void browseTo(unsigned key, int site) {
    int rows = mapRows(&g), id;
    do {
        press(key);
        assert(--rows >= 0);
        id = mapLandmark(&g.p, g.row);
    } while (id < 0 || landmarks[id].site != site);
}
