#include "platform.h"
#include "render.h"
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/stat.h>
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
// Replays use real simulation commands. Accept the original four columns
// and the extended form with two analog camera axes.
static bool readCommand(FILE *f, Cmd *out) {
    char line[144];
    if (!fgets(line, sizeof line, f) || !strchr(line, '\n'))
        return false;
    char *p = line, *end;
    double values[6] = {0};
    int n = 0;
    while (n < 6) {
        while (isspace((unsigned char)*p))
            ++p;
        if (!*p)
            break;
        errno = 0;
        double v = strtod(p, &end);
        if (errno || p == end || !isfinite(v) || !isspace((unsigned char)*end))
            return false;
        if (n < 2 && fabs(v) > 1.01)
            return false;
        if ((n == 2 || n == 3) && (v < 0 || v >= 16384 || v != (int)v))
            return false;
        if (n >= 4 && fabs(v) > 50)
            return false;
        values[n++] = v;
        p = end;
    }
    while (isspace((unsigned char)*p))
        ++p;
    if (*p || (n != 4 && n != 6))
        return false;
    *out =
        (Cmd){values[0], values[1], values[4], values[5], (unsigned)values[2], (unsigned)values[3]};
    return true;
}
int main(int argc, char **argv) {
    bool verify = false, roads = false, card = false, record = false, bench = false, shots = false,
         hidden = false;
    int frames = 360, res = -1;
    double pace = 0;
    char tmp[100] = "/tmp/crown-XXXXXX";
    const char *dir = NULL;
    const char *csv = NULL, *trace = NULL;
    struct Snapshot {
        int frame;
        const char *path;
    } snapshots[96];
    int nshots = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--bench") && i + 1 < argc) {
            bench = true;
            csv = argv[++i];
        } else if (!strcmp(argv[i], "--frames") && i + 1 < argc)
            frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--data") && i + 1 < argc)
            dir = argv[++i];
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
            if (nshots == COUNT(snapshots))
                return 2;
            int index = atoi(argv[++i]);
            if (index < 0)
                return 2;
            snapshots[nshots++] = (struct Snapshot){index, argv[++i]};
        } else if (!strcmp(argv[i], "--verify-story"))
            verify = true;
        else if (!strcmp(argv[i], "--verify-roads"))
            roads = true;
        else if (!strcmp(argv[i], "--card-test"))
            card = true;
        else if (!strcmp(argv[i], "--record"))
            record = shots = true;
        else if (!strcmp(argv[i], "--shots"))
            shots = true;
        else if (!strcmp(argv[i], "--hidden"))
            hidden = true;
        else if (!strcmp(argv[i], "--half"))
            pace = 1000. / 27.565;
        else if (!strcmp(argv[i], "--tekko"))
            pace = 1000. / 55.13;
        else {
            fprintf(stderr, "Invalid option %s\n", argv[i]);
            return 2;
        }
    }
    if (((verify || roads) && !trace) || (trace && !bench && !shots) || frames < 1)
        return 2;
    FILE *commands = trace ? fopen(trace, "r") : NULL;
    if (trace && !commands)
        return 2;
    if (card && bench)
        strcpy(tmp, "/home/player/.local/crown-test-XXXXXX");
    if (bench || shots)
        dir = mkdtemp(tmp);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER)) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 2;
    }
    double start = now();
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
    SDL_GL_SetSwapInterval((bench || shots) && !pace ? 0 : 1);
    fprintf(stderr, "SDL %s swap %d\n", SDL_GetCurrentVideoDriver(), SDL_GL_GetSwapInterval());
    world();
    Game g;
    init(&g);
    if (res >= 0)
        g.opt.res = res;
    if (!renderer()) {
        fprintf(stderr, "Renderer failed\n");
        return 2;
    }
    audioInit();
    attach();
    SDL_ShowCursor(0);
    FILE *out = bench ? fopen(csv, "wx") : NULL;
    if (bench && !out) {
        perror("CSV");
        return 2;
    }
    if (out)
        fprintf(out, "frame,phase,ms,sim,draw,swap,rss_kib,tris,calls,actors,cells,width,save_ms,"
                     "area,stream_kib,stream_ms\n");
    double prev = now(), last = prev, acc = 0;
    bool paused = false, grab = false;
    int tick = 0, result = 0;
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
                    paused = false;
                    resetInput();
                    audioPause(false);
                }
                if (ev.type == SDL_APP_WILLENTERBACKGROUND ||
                    (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) ||
                    ev.type == SDL_CONTROLLERDEVICEREMOVED) {
                    resetInput();
                    if (g.page == PLAY || g.page == ANGLING) {
                        g.page = PAUSE;
                        g.row = 0;
                    }
                    if (ev.type != SDL_CONTROLLERDEVICEREMOVED) {
                        paused = true;
                        audioPause(true);
                    }
                }
            }
        }
        if (g.quit)
            break;
        if (paused) {
            SDL_Delay(40);
            continue;
        }
        if (!bench && !shots && g.page != PLAY && g.page != ANGLING && dt < .024) {
            SDL_Delay((Uint32)(24 - 1000 * dt));
        }
        if (!bench && !shots && grab != (g.page == PLAY)) {
            grab = g.page == PLAY;
            SDL_SetRelativeMouseMode(grab);
        }
        int n = bench || shots ? 2 : ticks(&acc, dt), old = g.page, area = g.p.area;
        double saveMs = 0;
        for (int j = 0; j < n; j++) {
            Cmd c = bench || shots ? route(tick++) : input(&g);
            if (commands && !readCommand(commands, &c)) {
                fprintf(stderr, "Invalid or missing command at tick %d\n", tick);
                result = 3;
                break;
            }
            int before = g.page;
            step(&g, c);
            if (before != g.page)
                resetInput();
            if (g.sound || j == 0)
                sound(&g);
            if (g.save) {
                double a = now();
                finishSave(&g);
                saveMs += now() - a;
            }
        }
        if (result)
            break;
        double t1 = now();
        if (!frame(&g)) {
            fprintf(stderr, "Unable to load scenery for %s\n", places[g.p.area].name);
            result = 3;
            break;
        }
        for (int s = 0; s < nshots; s++)
            if (i == snapshots[s].frame)
                capture(snapshots[s].path);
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
        SDL_GL_SwapWindow(w);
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
        struct rusage usage;
        getrusage(RUSAGE_SELF, &usage);
        stats.rss = usage.ru_maxrss;
        if (!i)
            fprintf(stderr, "First frame %.2f ms\n", end - start);
        if (out)
            fprintf(out, "%d,%s,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%.3f\n", i,
                    !i                                  ? "first"
                    : old != g.page || area != g.p.area ? "transition"
                    : g.page == PLAY                    ? "play"
                                                        : "menu",
                    stats.frame, stats.sim, stats.render, stats.present, stats.rss, stats.tris,
                    stats.calls, stats.actors, stats.cells, resolution[g.opt.res], saveMs, g.p.area,
                    stats.streamKiB, stats.streamMs);
        if ((bench || shots) && i + 1 >= frames)
            break;
    }
    if (commands) {
        fclose(commands);
        fprintf(stderr, "Route flags=%x area=%d gold=%d xp=%d page=%d\n", g.p.flags, g.p.area,
                g.p.gold, g.p.xp, g.page);
    }
    if (out && fclose(out))
        result = 4;
    if (roads && !result) {
        Save latest = {0};
        if (g.page != PLAY || g.p.area != FIELD || load(0, &latest) != SLOT_READY ||
            latest.area != FIELD || (latest.windSites & 30) != 30 ||
            (latest.fallsSites & 14) != 14 || latest.honey != 1 || latest.fish != 1 ||
            latest.glass != 1 || latest.catches != 1 || latest.windSites != g.p.windSites ||
            latest.fallsSites != g.p.fallsSites) {
            fprintf(stderr, "Road replay verification failed\n");
            result = 5;
        } else
            fprintf(
                stderr,
                "Verified both roads, local discoveries, trout, glass and honey after reload\n");
    }
    if (verify && !result) {
        Save latest = {0};
        int required =
            DEED | COMPANION | PAID | HATCH | BOSS | WOOD | ARMED | HEARD | PRINTS | OPEN;
        if (g.page != PLAY || g.p.area != FIELD || (g.p.flags & required) != required ||
            load(0, &latest) != 1 || latest.flags != g.p.flags || latest.stored != 1 ||
            latest.gold != 61 || latest.xp != 180 || latest.seals != BOTH_KEYS) {
            fprintf(stderr, "Adventure verification failed\n");
            result = 5;
        } else
            fprintf(stderr, "Verified quest reward, dragon, home and stored tea after reload\n");
    }
    if (g.page == DRESSING)
        dress(&g, false);
    if (!bench && !shots && g.page != TITLE && g.page != CREATE && !writeSave(g.slot, &g.p))
        fprintf(stderr, "Exit save failed\n");
    detach();
    audioClose();
    shutdownGL();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(w);
    SDL_Quit();
    if (bench || shots) {
        char f[128];
        for (int j = 0; j < 2; j++) {
            snprintf(f, sizeof f, "%s/dawn-0-%d.save", tmp, j);
            unlink(f);
        }
        rmdir(tmp);
    }
    return result;
}
