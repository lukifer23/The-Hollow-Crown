#include "game.h"

// The south row is first. A character stops at a white fence or a granite
// tooth. Reaching a sun anywhere along the line collects it.
static const char lake[ICE_CELLS + 1] = "........."
                                        ".#......."
                                        "....a.#.."
                                        "..b#....#"
                                        "#........"
                                        "..#...#.."
                                        "....#..c."
                                        ".#.....#."
                                        "..#.....#";
static const int dirs[] = {UP, LEFT, RIGHT, DOWN};
bool icePillar(int k) {
    return (unsigned)k >= ICE_CELLS || lake[k] == '#';
}
int sunAt(int k) {
    if ((unsigned)k >= ICE_CELLS || lake[k] < 'a' || lake[k] > 'c')
        return 0;
    return 1 << (lake[k] - 'a');
}
Point iceCenter(int k) {
    return (Point){3 * (k % 9 - 4), 14 + 3 * (k / 9)};
}
int iceMove(int k, int button, int *suns) {
    int dx = (button == RIGHT) - (button == LEFT), dz = (button == UP) - (button == DOWN);
    if ((!dx && !dz) || icePillar(k))
        return k;
    for (int i = 0; i < ICE_EDGE; i++) {
        int x = k % 9 + dx, z = k / 9 + dz;
        if ((unsigned)x >= ICE_EDGE || (unsigned)z >= ICE_EDGE || icePillar(x + 9 * z))
            break;
        k = x + 9 * z;
        *suns |= sunAt(k);
    }
    return k;
}
static bool stopPossible(int k) {
    if (icePillar(k))
        return false;
    for (int i = 0; i < 4; i++) {
        int ignored = 0;
        if (iceMove(k, dirs[i], &ignored) == k)
            return true;
    }
    return false;
}
bool winterValid(const Save *p) {
    if ((p->suns || p->iceStop) && !(p->snow & MET_YARA))
        return false;
    if ((p->snow & RANG_GONG) && !(p->snow & WOKE_RIME))
        return false;
    if (p->iceStop && !stopPossible(p->iceStop - 1))
        return false;
    if (p->iceStop && (sunAt(p->iceStop - 1) & ~p->suns))
        return false;
    if ((p->snow & WOKE_RIME) && p->suns != SUNS_ALL)
        return false;
    return true;
}

// Breadth-first through stopping points, with the masks of suns that
// would have been collected en route. Solve only on a request for help.
int iceAdvice(int start, int suns) {
    if (suns == SUNS_ALL || icePillar(start))
        return 0;
    enum { N = ICE_CELLS * 8 };
    uint16_t first[N] = {0}, queue[N];
    int tail = 1;
    first[queue[0] = start * 8 + suns] = 1;
    for (int i = 0; i < tail; ++i) {
        int state = queue[i], k = state / 8;
        for (int j = 0; j < 4; j++) {
            int mask = state % 8;
            int to = iceMove(k, dirs[j], &mask);
            int key = 8 * to + mask;
            if (first[key])
                continue;
            first[key] = i ? first[state] : dirs[j];
            if (mask == SUNS_ALL)
                return first[key];
            queue[tail++] = key;
        }
    }
    return X;
}

static int current(const Save *p) {
    return p->iceStop ? p->iceStop - 1 : ICE_START;
}
void startSkating(Game *g) {
    g->page = SKATING;
    g->skater = (Skater){.from = current(&g->p), .dest = current(&g->p)};
    g->attack = g->cool = g->dodge = g->notice = g->saved = 0;
    g->skillTimer = g->foundTimer = 0;
    g->sound = RUSTLE;
}
static void leaveLake(Game *g, bool pause) {
    g->page = pause ? PAUSE : PLAY;
    g->row = 0;
    g->save = 1;
    g->target = nearest(g);
    updateCamera(g, true);
}
static float sweep(const Skater *s, float tick) {
    if (!s->duration)
        return 1;
    float t = tick / s->duration;
    return t * t * (3 - 2 * t);
}
static int gap(int from, int to) {
    int u = from % 9 - to % 9, v = from / 9 - to / 9;
    return (u < 0 ? -u : u) + (v < 0 ? -v : v);
}
void iceStep(Game *g, Cmd c) {
    Save *p = &g->p;
    Skater *s = &g->skater;
    if (s->blink)
        --s->blink;
    if (s->duration) {
        s->pending |= c.hit & (START | SELECT | B);
        ++s->timer;
        int count = gap(s->from, s->dest);
        int tile = s->from + (s->dest - s->from) / count * (int)(count * sweep(s, s->timer) + .5f);
        int found = sunAt(tile) & ~(s->lit | p->suns);
        if (found) {
            s->lit |= found;
            s->blink = 30;
            g->sound = CHIME;
        }
        if (s->timer < s->duration)
            return;
        int old = p->suns;
        int k = iceMove(s->from, s->turn, &p->suns);
        p->iceStop = k == ICE_START ? 0 : k + 1;
        s->from = s->dest = k;
        s->timer = s->duration = s->lit = 0;
        g->save = 1;
        if (!s->blink)
            g->sound = FOOT;
        if (old != SUNS_ALL && p->suns == SUNS_ALL) {
            gainExperience(p, 32);
            g->sound = BELL;
            leaveLake(g, false);
            leadQuest(g, Q_RIME);
            note(g, "Three suns! Take them to Rime.");
        }
        if (s->pending)
            leaveLake(g, (s->pending & START) != 0);
        return;
    }
    unsigned h = c.hit;
    if (h & (B | START | SELECT)) {
        leaveLake(g, (h & START) != 0);
        return;
    }
    if (h & Y) {
        s->help = s->help ? 0 : iceAdvice(s->from, p->suns);
        g->sound = UI;
        return;
    }
    if (h & X) {
        s->from = s->dest = ICE_START;
        s->help = p->iceStop = 0;
        g->sound = RUSTLE;
        g->save = 1;
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (!(h & dirs[i]))
            continue;
        int mask = p->suns;
        int next = iceMove(s->from, dirs[i], &mask);
        if (next == s->from) {
            s->blink = 12;
            g->sound = UI;
            return;
        }
        s->turn = dirs[i];
        s->help = 0;
        s->dest = next;
        s->duration = 12 + gap(next, s->from) * 6;
        s->timer = 0;
        s->facing = atan2f(next % 9 - s->from % 9, next / 9 - s->from / 9);
        g->sound = RUSTLE;
        return;
    }
}
void skatePose(Game *view) {
    skatePoseAt(view, view->skater.timer);
}
void skatePoseAt(Game *view, float tick) {
    Skater *s = &view->skater;
    Point a = iceCenter(s->from), b = iceCenter(s->dest);
    float f = sweep(s, tick);
    view->p.x = a.x + (b.x - a.x) * f;
    view->p.z = a.z + (b.z - a.z) * f;
    view->face = s->facing;
    view->stride = sinf(PI * f) * .8f;
    view->walk = f * PI * 3;
    view->y = .13f;
    view->view = (Camera){.x = 0, .y = 39.55f, .z = 13.52f, .pitch = 1.25f};
    view->p.yaw = 0;
}
