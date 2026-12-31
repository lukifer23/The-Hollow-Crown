#include "platform.h"
#include <SDL.h>
#include "savebounds.h"
#include "savetimes.h"
#include "scribe.h"
#include "render.h"
#include "sceneclock.h"
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/stat.h>
// Registered only after this process creates a private replay directory.
// Never scan or remove unrelated files. A failed pending write stays available.
static char scratch[100];
static void closeScratch(void) {
    char f[128];
    for (int slot = 0; slot <= 3; ++slot)
        for (int bank = 0; bank < 2; ++bank) {
            snprintf(f, sizeof f, "%s/dawn-%d-%d.save", scratch, slot, bank);
            if (unlink(f) && errno != ENOENT)
                perror("Replay bank cleanup");
            snprintf(f, sizeof f, "%s/dawn-%d-%d.erased", scratch, slot, bank);
            if (unlink(f) && errno != ENOENT)
                perror("Replay bank cleanup");
        }
    if (rmdir(scratch))
        perror("Replay directory cleanup");
}
// Give a replay its own copies of some travelers. The originals are only read.
static bool seedScratch(const char *from) {
    char path[600];
    unsigned char bytes[CROWN_BANK_BYTES + 1];
    for (int i = 0; i < 6; ++i) {
        snprintf(path, sizeof path, "%s/dawn-%d-%d.save", from, i / 2, i % 2);
        FILE *in = fopen(path, "rb");
        if (!in) {
            if (errno == ENOENT)
                continue;
            return false;
        }
        size_t n = fread(bytes, 1, sizeof bytes, in);
        bool good = !ferror(in) && n < sizeof bytes;
        fclose(in);
        snprintf(path, sizeof path, "%s/dawn-%d-%d.save", scratch, i / 2, i % 2);
        FILE *out = good ? fopen(path, "wb") : NULL;
        if (!out)
            return false;
        good = fwrite(bytes, 1, n, out) == n;
        if (fclose(out) || !good)
            return false;
    }
    return true;
}
static double now(void) {
    return SDL_GetPerformanceCounter() * 1000. / SDL_GetPerformanceFrequency();
}
static Cmd route(int t) {
    Cmd c = {0};
    if (t == 4 || t == 7 || t == 350 || t == 360)
        c.hit = A;
    if (t > 10 && t < 343)
        c.z = 1;
    if (t > 380 && t < 850)
        c.z = 1;
    if (t >= 850)
        c.turn = .5f;
    return c;
}
typedef struct {
    SaveTimes stages;
    int page, area, tick;
    double input, total;
    const char *trigger;
} TimedRequest;

static void reportRequest(FILE *out, const TimedRequest *r, int frame, double swapped) {
    const SaveTimes *t = &r->stages;
    fprintf(out, "%d,%d,%d,%d,%s,%u,%d,%d,%.5f,%.5f", frame, r->tick, r->page, r->area,
            r->trigger, t->revision, t->bytes, t->durable, r->total, swapped - r->input);
    for (int j=0; j<SAVE_STAGES; ++j)
        fprintf(out, ",%.5f", t->elapsed[j]);
    fputc('\n', out);
}

#ifdef PICTURE_REVIEW
// Only linked into the two independent picture probes. A requested
// screenshot or camera comparison can never be an intermediate frame.
bool intermediate;
#endif
int main(int argc, char **argv) {
    const char *verify = NULL;
    bool card = false, record = false, bench = false, shots = false, hidden = false;
    int frames = 360, res = -1;
    bool syncGpu = false, proof = false, scribe = false;
    double pace = 0;
    char tmp[100] = "/tmp/crown-XXXXXX";
    const char *dir = NULL;
    const char *csv = NULL, *trace = NULL, *pcm = NULL;
    struct Snapshot {
        int frame;
        const char *path;
    } snapshots[512]; // One pass through all of Odyssey, including the story book.
    int nshots = 0, nextShot = 0;
    const char *seed = NULL, *timesPath = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--bench") && i + 1 < argc) {
            bench = true;
            csv = argv[++i];
        } else if (!strcmp(argv[i], "--frames") && i + 1 < argc)
            frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--data") && i + 1 < argc)
            dir = argv[++i];
        else if (!strcmp(argv[i], "--save-times") && i + 1 < argc && !timesPath)
            timesPath = argv[++i];
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc)
            seed = argv[++i];
        else if (!strcmp(argv[i], "--width") && i + 1 < argc) {
            int w = atoi(argv[++i]);
            for (int j = 0; j < 4; j++)
                if (w == resolution[j])
                    res = j;
            if (res < 0)
                return 2;
        } else if (!strcmp(argv[i], "--trace") && i + 1 < argc)
            trace = argv[++i];
        else if (!strcmp(argv[i], "--snap") && i + 2 < argc) {
            if (nshots == COUNT(snapshots)) {
                fprintf(stderr, "At most %d snapshots in one replay. Choose named views.\n",
                        COUNT(snapshots));
                return 2;
            }
            int index = atoi(argv[++i]);
            if (index < 0)
                return 2;
            int at = nshots++;
            while (at && snapshots[at - 1].frame > index) {
                snapshots[at] = snapshots[at - 1];
                --at;
            }
            snapshots[at] = (struct Snapshot){index, argv[++i]};
        } else if (!strncmp(argv[i], "--verify-", 9) && !verify)
            verify = argv[i] + 9;
        else if (!strcmp(argv[i], "--card-test"))
            card = true;
        else if (!strcmp(argv[i], "--pcm") && i + 1 < argc)
            pcm = argv[++i];
        else if (!strcmp(argv[i], "--record"))
            record = shots = true;
        else if (!strcmp(argv[i], "--shots"))
            shots = true;
        else if (!strcmp(argv[i], "--hidden"))
            hidden = true;
        else if (!strcmp(argv[i], "--proof-book"))
            proof = true;
        else if (!strcmp(argv[i], "--scene-times"))
            timeScenes = true;
        else if (!strcmp(argv[i], "--background-saves"))
            scribe = true;
        else if (!strcmp(argv[i], "--sync-gpu"))
            syncGpu = true;
        else if (!strcmp(argv[i], "--half"))
            pace = 1000. / 27.565;
        else if (!strcmp(argv[i], "--tekko"))
            pace = 1000. / 55.13;
        else {
            fprintf(stderr, "Invalid option %s\n", argv[i]);
            return 2;
        }
    }
    if (proof) {
        if (bench || trace || shots || dir || nshots || verify || card || pcm || syncGpu)
            return 2;
        shots = true; // An isolated directory, never real travelers or settings.
    }
    if (((timesPath || timeScenes) && (!bench || !trace)) || (syncGpu && !bench) || (pcm && !record) || (verify && !trace) || (scribe && (!bench || timesPath)) ||
        (trace && !bench && !shots) || (seed && !bench && !shots) || frames < 1)
        return 2;
    FILE *commands = trace ? fopen(trace, "r") : NULL;
    if (trace && !commands)
        return 2;
    if (card && bench)
        strcpy(tmp, "/home/player/.local/crown-test-XXXXXX");
    if (bench || shots) {
        dir = mkdtemp(tmp);
        if (!dir)
            return 2;
        strcpy(scratch, dir);
        if (atexit(closeScratch)) {
            closeScratch();
            return 2;
        }
        if (seed && !seedScratch(seed)) {
            fprintf(stderr, "Cannot copy the travelers in %s\n", seed);
            return 2;
        }
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER)) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 2;
    }
    double start = now();
    startLap(NULL);
    char *pref = NULL;
    if (!dir && !bench && !shots)
        dir = pref = SDL_GetPrefPath("Dawnforge", "HollowCrown");
    if (!dir || !storage(dir)) {
        fprintf(stderr, "Cannot lock data directory\n");
        return 2;
    }
    SDL_free(pref);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#ifndef TEKKO
    // Exercise the compositor path even on RGB-only desktop defaults.
    if (proof)
        SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#endif
    unsigned flags = SDL_WINDOW_OPENGL | (hidden ? SDL_WINDOW_HIDDEN : 0);
#ifdef TEKKO
    flags |= SDL_WINDOW_FULLSCREEN;
#endif
    SDL_Window *w = SDL_CreateWindow("The Hollow Crown", SDL_WINDOWPOS_CENTERED,
                                     SDL_WINDOWPOS_CENTERED, 640, 480, flags);
    SDL_GLContext ctx = w ? SDL_GL_CreateContext(w) : NULL;
    if (!ctx) {
        fprintf(stderr, "Create ES2 context: %s\n", SDL_GetError());
        return 2;
    }
    void (*finish)(void) = syncGpu ? SDL_GL_GetProcAddress("glFinish") : NULL;
    void (*flush)(void) = SDL_GL_GetProcAddress("glFlush");
    void (*catchUp)(void) = (bench || shots) && !strcmp(SDL_GetCurrentVideoDriver(), "offscreen") ? SDL_GL_GetProcAddress("glFinish") : NULL;
    if (!flush) {
        fprintf(stderr, "Missing glFlush\n");
        return 2;
    }
    if (syncGpu && !finish) {
        fprintf(stderr, "GPU sync requested but glFinish is unavailable\n");
        return 2;
    }
    SDL_GL_SetSwapInterval((bench || shots) && !pace ? 0 : 1);
    fprintf(stderr, "SDL %s swap %d\n", SDL_GetCurrentVideoDriver(), SDL_GL_GetSwapInterval());
    startLap("window");
    world();
    startLap("roads");
    Game g;
    init(&g);
    startLap("travelers");
    if (res >= 0)
        g.opt.res = res;
    if (!renderer(&g)) {
        fprintf(stderr, "Renderer failed\n");
        return 2;
    }
#ifndef TEKKO
    if (catchUp && groupOffscreenFrames())
        flush = NULL;
#endif
    if (proof) {
        bool ok = proofBook(&g);
        shutdownGL();
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(w);
        SDL_Quit();
        return ok ? 0 : 5;
    }
    if (!audioInit(pcm)) {
        perror("Cannot create audio recording");
        return 4;
    }
    attach();
    startLap("sound");
    SDL_ShowCursor(0);
    // A replay saves in the foreground unless it's asked not to. Each stage can
    // be timed there, and the pictures come out the same twice.
    if (scribe || (!bench && !shots))
        openDesk();
    FILE *out = bench ? fopen(csv, "wx") : NULL;
    if (bench && !out) {
        perror("CSV");
        return 2;
    }
    FILE *timings = timesPath ? fopen(timesPath, "wx") : NULL;
    if (timesPath && !timings) {
        perror("Save times");
        fclose(out);
        return 2;
    }
    if (timings)
        fputs("frame,tick,page,area,trigger,revision,bytes,durable,total_ms,input_to_swap_ms,"
              "read_ms,encode_ms,create_ms,write_ms,file_sync_ms,close_ms,rename_ms,dir_sync_ms\n",timings);
    if (out) {
        fputs("frame,phase,ms,sim,draw,swap,rss_kib,tris,calls,actors,cells,width,save_ms,"
                "area,stream_kib,stream_ms,sync_ms,map_slots,map_hit,map_built,map_evicted,"
                "map_cpu_ms,upload_ms,upload_bytes,geometry_kib,terrain_tex_kib,"
                "near_cells,far_cells,cache_cells,cell_built,cell_evicted,cell_pending,cell_bytes,"
                "hills_kib,fields_tex_kib,cell_cpu_ms,cell_upload_ms,"
                "gate_pieces,gate_pending,gate_fallback,gate_cancel,cover_calls,cover_tris,cover_"
                "fallback,"
                "wall_cuts,middle_cells,near_tris,horizon_tris,static_tris,actor_tris,index_bytes,"
                "ridge_cuts,survey_mask,cache_rows,row_built,row_evicted,row_pending,row_bytes,row_"
                "cpu_ms,row_upload_ms,ink_sheet,ink_bytes,ink_pending,ink_ms,render_area,"
                "room_slots,room_built,room_hit,room_evicted,room_bytes,room_cpu_ms,room_upload_ms,"
                "minute,rain,outdoors,wild_slots,wild_drawn,wild_framed,wild_tris,plate_bytes,"
                "plate_ms,insects,wing_framed,nectar_tris,still_bytes,chapter_bytes,chapter_ms,"
                "source_area,source_page,page,command_to_swap_ms,district,evicted_area,cancelled_area,"
                "district_corners,district_vertices,district_sorts,props_ms,ground_ms,landmarks_ms,"
              "sort_ms,weld_ms,paint_ms,district_allocs,spill_bytes,paint_bytes,vertex_bytes", out);
        if (timeScenes)
            fputs(",assembly_ms,sky_ms,terrain_ms,moving_ms,ui_ms,walker_ms,sites_ms,wild_ms,party_ms,"
                  "walker_tris,site_tris,party_tris", out);
        fputc('\n', out);
    }
    stats.census = bench;
    double prev = now(), last = prev, acc = 0;
    bool paused = false, grab = false, ready = false;
    const bool live = !bench && !shots;
#ifdef PICTURE_REVIEW
    const bool review = hidden && bench && trace && !shots && !record && !card && !pace &&
                        !timeScenes && !timesPath && !syncGpu && !pcm && !getenv("CROWN_ALL_DRAWS") &&
                        (nshots || getenv("LOOK"));
    int omitted = 0;
#endif
    int tick = 0, result = 0;
    // SDL2 reads the system battery on GA36. Keep power state outside
    // the simulation and ignore unknown capacity and charging devices.
#ifdef TEKKO
    bool monitorPower = true;
#else
    bool monitorPower = pace > 0 && !bench;
#endif
    double powerDue = 0;
    int battery = -1;
    for (int i = 0; !g.quit; i++) {
        double begin = now(), dt = (begin - prev) / 1000;
        prev = begin;
        SDL_Event ev;
        bool shot = false;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                g.quit = 1;
            if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_F12)
                shot = true;
            if (!bench && !shots && !paused)
                inputEvent(&ev, grab);
            if (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED)
                attach();
            if (!bench && !shots) {
                if (ev.type == SDL_APP_DIDENTERFOREGROUND ||
                    (ev.type == SDL_WINDOWEVENT &&
                     ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)) {
                    ready = false;
                    paused = false;
                    powerDue = 0;
                    resetInput();
                    audioPause(false);
                }
                if (ev.type == SDL_APP_WILLENTERBACKGROUND ||
                    (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) ||
                    ev.type == SDL_CONTROLLERDEVICEREMOVED) {
                    ready = false;
                    resetInput();
                    controllerAway(&g);
                    if (ev.type != SDL_CONTROLLERDEVICEREMOVED) {
                        paused = true;
                        audioPause(true);
                    }
                }
            }
        }
        if (live)
            visitFrame(&g, dt * 1000, ready && !paused);
        if (g.quit)
            break;
        if (paused) {
            SDL_Delay(40);
            continue;
        }
        if (!bench && !shots && g.page != PLAY && g.page != ANGLING && g.page != ROOT_RUN &&
            !onActionFloor(&g) && dt < .024) {
            SDL_Delay((Uint32)(24 - 1000 * dt));
        }
        if (!bench && !shots && grab != (g.page == PLAY)) {
            grab = g.page == PLAY;
            SDL_SetRelativeMouseMode(grab);
        }
        int n = bench || shots ? 2 : ticks(&acc, dt), old = g.page, area = g.p.area;
        TimedRequest requests[2]; // Fixed two-step benchmark only.
        int saves = 0;
        double saveMs = 0, commandAt = 0;
        for (int j = 0; j < n; j++) {
            Cmd c = bench || shots ? route(tick++) : input(&g);
            if (commands && !readCommand(commands, &c)) {
                fprintf(stderr, "Invalid or missing command at tick %d\n", tick);
                result = 3;
                break;
            }
            double listened = now();
            if (collectSave(&g)) // Looking at an empty desk isn't saving
                saveMs += now() - listened;
            int before = g.page, from = g.p.area;
            double entered = out ? now() : 0;
            if (!j)
                commandAt = entered;
            if (live)
                visitInput(&g, c);
            step(&g, c);
            if (before != g.page)
                resetInput();
            if (pcm || g.sound || j == 0)
                sound(&g);
            if (g.save) {
                TimedRequest *r = timings ? requests + saves++ : NULL;
                if (r) {
                    *r = (TimedRequest){.stages.now=now, .page=before, .area=from,
                                        .tick=tick-1, .input=entered,
                                        .trigger=g.save==2 ? "title" : g.save==3 ? "manual" :
                                                 from != g.p.area ? "travel" : before != g.page ? "page" :
                                                 before == PLAY ? "field" : "activity"};
                    timeSave(&r->stages);
                }
                double a = now();
                saveSoon(&g);
                double took = now() - a;
                if (r) {
                    timeSave(NULL);
                    r->total = took;
                }
                saveMs += took;
            }
        }
        if (result)
            break;
        if (monitorPower && begin >= powerDue) {
            if (SDL_GetPowerInfo(NULL, &battery) != SDL_POWERSTATE_ON_BATTERY)
                battery = -1;
            powerDue = begin + 20000;
        }
        g.lowPower = battery >= 0 && battery <= 15;
        g.battery = battery;
        double t1 = now();
#ifdef PICTURE_REVIEW
        intermediate = review && !shot && (nextShot == nshots || snapshots[nextShot].frame != i);
#endif
        if (!frame(&g)) {
            fprintf(stderr, "Unable to load scenery for %s\n", places[g.p.area].name);
            result = 3;
            break;
        }
#ifdef PICTURE_REVIEW
        if (intermediate) {
            ++omitted;
            if (i + 1 >= frames)
                break;
            continue;
        }
#endif
        while (nextShot < nshots && snapshots[nextShot].frame == i)
            capture(snapshots[nextShot++].path);
        if (shot)
            capture("hollow-crown.bmp");
        if (record)
            recordFrame();
        else if (shots && (i == 0 || i == 2 || i == 12 || i == 99 || i == 176 || i == 220 ||
                           i == 387 || (commands && i % 10 == 0))) {
            char name[64];
            snprintf(name, sizeof name, "build/frame-%03d.bmp", i);
            capture(name);
        }
        double t2 = now();
        // Serializing offscreen benchmarks makes queued driver work observable.
        // Never force a finish on the interactive rendering path.
        double submitted = t2;
        if (finish) {
            finish();
            t2 = now();
        }
        // KMSDRM waits for the last flip before it submits the end of this one.
        // Send it first, so the GPU can work through that wait. This returns
        // at once and never waits for the picture.
        if (flush)
            flush();
        SDL_GL_SwapWindow(w);
        // With no screen to wait for, several test runs at once get so far
        // ahead of the graphics card that the queue fills the computer's memory.
        if (catchUp && i % 30 == 29)
            catchUp();
        ready = old > CREATE && area == g.p.area;
        double t3 = now();
        if (pace && t3 - last < pace - 1)
            SDL_Delay((Uint32)(pace - (t3 - last)));
        if (pace && strcmp(SDL_GetCurrentVideoDriver(), "KMSDRM"))
            while (now() - last < pace) {
            }
        double end = now();
        stats.sim = t1 - begin;
        stats.render = t2 - t1;
        stats.present = t3 - t2;
        stats.frame = end - last;
        last = end;
        if (out || g.opt.stats) {
            struct rusage usage;
            if (!getrusage(RUSAGE_SELF, &usage))
                stats.rss = usage.ru_maxrss;
        }
        if (!i) {
            startLap("frame");
            startLap(NULL);
            fprintf(stderr, "First frame %.2f ms\n", end - start);
        }
        if (out) {
            const DistrictWork *w = &stats.district;
            fprintf(
                out,
                "%d,%s,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%.3f,%.3f,"
                "%d,%d,%d,%d,%.4f,%.4f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%d,%d,%d,%d,%"
                "d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%d,%d,%d,%.4f,%d,%d,%"
                "d,%d,%d,%d,%.4f,%.4f,%d,%.3f,%d,%d,%d,%d,%d,%d,%.4f,%d,%d,%d,%d,%d,%.4f,"
                "%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d",
                i,
                !i                                                                  ? "first"
                : old != g.page || area != g.p.area                                 ? "transition"
                : onActionFloor(&g)                                                  ? "play"
                : g.page == SKY_LIFT                                                ? "flight"
                : g.page == PLAY || (g.page == ROOT_RUN && g.leaf.state == CARVING) ? "play"
                                                                                    : "menu",
                stats.frame, stats.sim, stats.render, stats.present, stats.rss, stats.tris,
                stats.calls, stats.actors, stats.cells, resolution[g.opt.res], saveMs, g.p.area,
                stats.streamKiB, stats.streamMs, t2 - submitted, stats.residentMaps,
                stats.cacheHits, stats.prepared, stats.evicted, stats.prepareMs, stats.uploadMs,
                stats.uploadBytes, stats.residentKiB, stats.texturesKiB, stats.nearCells,
                stats.farCells, stats.cachedCells, stats.cellLoads, stats.cellDrops,
                stats.waitingCells, stats.cellBytes, stats.terrainKiB, stats.paintKiB,
                stats.cellCpuMs, stats.cellUploadMs, stats.gateCells, stats.gatePending,
                stats.gateMiss, stats.gateCancelled, stats.coverDraws, stats.coverTris,
                stats.coverFallback, stats.wallCuts, stats.middleCells, stats.closeTris,
                stats.horizonTris, stats.townTris, stats.movingTris, stats.horizonBytes,
                stats.ridgeCuts, stats.surveyMask, stats.cachedRows, stats.rowLoads, stats.rowDrops,
                stats.waitingRows, stats.rowBytes, stats.rowCpuMs, stats.rowUploadMs,
                stats.inkSheet, stats.inkBytes, stats.inkPending, stats.inkMs, stats.renderArea,
                stats.roomSlots, stats.roomBuilt, stats.roomHit, stats.roomDrop, stats.roomBytes,
                stats.roomCpuMs, stats.roomUploadMs, localMinute(&g.p), weatherAt(&g.p).rain,
                (int)outside(g.p.area), outside(g.p.area) ? g.wild.count : 0, stats.wildDrawn,
                stats.wildFramed, stats.wildTris, stats.plateBytes, stats.plateMs, stats.insects,
                stats.wingsInFrame, stats.nectarTris, stats.stillBytes, stats.chapterBytes, stats.chapterMs,
                area, old, g.page, t3 - commandAt, w->district, w->evicted, w->cancelled,
                w->corners, w->kept, w->sorts, w->propsMs, w->groundMs, w->landmarksMs,
                w->sortMs, w->weldMs, w->paintMs, w->sortAllocs, w->movedBytes, w->paintBytes,
                w->vertexBytes);
            if (timeScenes) {
                double u = 1000. / SDL_GetPerformanceFrequency();
                fprintf(out, ",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d",
                        u * costs.assembly, u * costs.sky, u * costs.terrain, u * costs.moving,
                        u * costs.ui, u * costs.walker, u * costs.sites, u * costs.wildlife,
                        u * costs.party, costs.walkerTris, costs.siteTris, costs.partyTris);
            }
            fputc('\n', out);
        }
        // Report only after swap. No logging on the path to durability.
        for (int j=0; j<saves; ++j)
            reportRequest(timings, requests+j, i, t3);
        if ((bench || shots) && i + 1 >= frames)
            break;
    }
    if (commands) {
        fclose(commands);
        fprintf(stderr, "Route flags=%x area=%d gold=%d xp=%d page=%d\n", g.p.flags, g.p.area,
                g.p.gold, g.p.xp, g.page);
    }
#ifdef PICTURE_REVIEW
    if (review) {
        if (nextShot != nshots)
            result = 5;
        printf("Omitted %d unobserved draws\n", omitted);
    }
#endif
    closeDesk(&g);
    if (timings && fclose(timings))
        result = 4;
    if (out && fclose(out))
        result = 4;
    if (verify && !result) {
        if (!verifyRun(&g, verify)) {
            fprintf(stderr, "%s replay verification failed\n", verify);
            result = 5;
        } else
            fprintf(stderr, "Verified %s progress and rewards after reload\n", verify);
    }
    Save exitProfile=safeProfile(&g);
    if (!bench && !shots && underway(&g) && !writeSave(g.slot, &exitProfile))
        fprintf(stderr, "Exit save failed\n");
    detach();
    if (!audioClose())
        result = 4;
    shutdownGL();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return result;
}
