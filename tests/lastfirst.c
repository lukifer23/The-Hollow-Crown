// Every story, left until last. A recorded journey does things in a sensible
// order, so nobody finds out what happens when the last thing you do is the
// first thing everybody else did. This takes a traveler who's finished it all,
// puts one story back to each step it can be at, and presses A where the arrow
// points. Somebody has to get to the point within five goes.
//
//   lastfirst FOLDER RECORDING...
//
// The mixtures needn't be games that could exist. A step that's stuck here is
// worth reading, and most have a reason. See lastfirst.py.
#define main mashing
#include "mash.c"
#undef main

const Task *valleyStep(const Save *p, int quest);
static unsigned char writes[QUEST_COUNT][sizeof(Save)]; // What each story changes as it goes
static char said_[4000][240];
static int lines_;

static const Task *stepOf(const Save *p, int q) {
    const Chapter *c = chapter(p, q);
    return c ? &c->task : valleyStep(p, q);
}
static void once(const char *line) {
    for (int i = 0; i < lines_; i++)
        if (!strcmp(said_[i], line))
            return;
    if (lines_ < COUNT(said_))
        snprintf(said_[lines_++], sizeof *said_, "%s", line);
    puts(line);
}
static void answers(const Save *mix, int q, int site) {
    static Game x;
    x = g, x.p = *mix, x.pin = 0, x.told = 0;
    const Task *was = stepOf(mix, q);
    char first[160] = "";
    for (int n = 0; n < 5; n++) {
        x.page = PLAY;
        interact(&x, site);
        if (!n)
            snprintf(first, sizeof first, "%s", x.msg);
        if (x.page != TALK || x.p.area != mix->area || stepOf(&x.p, q) != was || completed(&x.p, q))
            return;
    }
    char line[240];
    snprintf(line, sizeof line, "stuck\t%d\t%s\t%s\t%.90s", q, questTitle(q), was->goal, first);
    once(line);
}
static bool play(const char *path, const char *room, const Save *whole, int *tried) {
    if ((mkdir(room, 0700) && access(room, W_OK)) || !storage(room))
        return false;
    FILE *in = fopen(path, "r");
    if (!in)
        return false;
    static const Task *last[QUEST_COUNT];
    memset(last, 0, sizeof last);
    route = path, tick_ = 0, seed = 17;
    init(&g);
    for (Cmd c; readCommand(in, &c);) {
        Save was = g.p;
        press(c);
        if (g.page <= CREATE)
            continue;
        for (int q = 0; q < QUEST_COUNT; q++) {
            const Task *t = stepOf(&g.p, q);
            if (t == last[q])
                continue;
            bool first = !last[q];
            last[q] = t;
            if (!whole) {
                for (size_t k = 0; !first && k < sizeof was; k++)
                    writes[q][k] |= ((const unsigned char *)&was)[k] != ((const unsigned char *)&g.p)[k];
                continue;
            }
            if (completed(&g.p, q) || t->site < 0 || t->site >= SITES || liveSite(&g, t->site).area != g.p.area)
                continue;
            Save mix = *whole;
            for (size_t k = 0; k < sizeof mix; k++)
                if (writes[q][k])
                    ((unsigned char *)&mix)[k] = ((const unsigned char *)&g.p)[k];
            mix.x = g.p.x, mix.z = g.p.z, mix.yaw = g.p.yaw, mix.area = g.p.area, mix.clock = g.p.clock;
            mix.altitude = g.p.altitude, mix.riding = 0, mix.tracked = q;
            const Task *u = stepOf(&mix, q);
            if (completed(&mix, q) || u->site != t->site)
                continue;
            ++*tried;
            answers(&mix, q, t->site);
        }
    }
    fclose(in);
    return true;
}
// Press A on every single thing there is, at three times of day. Something has
// to happen. Where it's a door, a boat or a teapot, go through, and see that
// every place there is has a way back to the valley in the end.
static void everythingAnswers(const Save *p) {
    static const int hours[] = {30000, 12000, 48000};
    static bool edge[AREAS][AREAS], stood[AREAS];
    static Game x, before;
    int things = 0, silent = 0, stuck = 0, places_ = 0;
    for (int i = 0; i <= LAST_SITE; i++) {
        bool answer = false, there = false;
        for (int h = 0; h < COUNT(hours) && !answer; h++) {
            Save q = *p;
            q.riding = q.altitude = 0;
            q.clock = p->clock / DAY_TICKS * DAY_TICKS + hours[h] % DAY_TICKS;
            q.area = sites[i].area;
            x = g;
            resume(&x, q);
            Site s = liveSite(&x, i);
            x.p.area = s.area;
            if (!siteStands(&x, i))
                continue;
            there = true;
            x.p.x = s.x + .5f, x.p.z = s.z, x.target = i;
            x.page = PLAY, x.pin = x.notice = x.sound = x.save = 0, x.msg[0] = 0;
            int from = x.p.area;
            interact(&x, i);
            answer = x.page != PLAY || x.p.area != from || x.msg[0] || x.sound || x.save || x.notice || x.cart.active || x.line.active;
            stood[from] = true;
            before = x;
            static const unsigned ways[] = {A, Y, X, DOWN};
            for (int w = 0; w < COUNT(ways) && x.p.area == from && (before.page != PLAY || before.cart.active || before.line.active || before.gait.over); w++) {
                x = before;
                for (int t = 0; t < 2400 && x.p.area == from; t++)
                    step(&x, (Cmd){.hit = t % 40 != 5 ? 0 : t == 5 ? ways[w] : A});
            }
            if (x.p.area != from)
                edge[from][x.p.area] = true;
        }
        things += there;
        if (there && !answer)
            silent++, printf("silent\t%s\t%s\n", sites[i].name, places[sites[i].area].name);
    }
    bool home[AREAS] = {[FIELD] = true, [KITE_SEA] = true}; // Up there you hold Down
    for (bool more = true; more;) {
        more = false;
        for (int a = 0; a < AREAS; a++)
            for (int b = 0; b < AREAS && !home[a]; b++)
                if (edge[a][b] && home[b])
                    home[a] = more = true;
    }
    for (int a = 0; a < AREAS; a++) {
        places_ += stood[a];
        if (stood[a] && !home[a])
            stuck++, printf("noway\t%s\n", places[a].name);
    }
    printf("%d things, %d silent, %d places, %d with no way home\n", things, silent, places_, stuck);
}
int main(int argc, char **argv) {
    if (argc < 3)
        return 2;
    world();
    static Save best;
    int most = -1, tried = 0;
    char room[900];
    for (int pass = 0; pass < 2; pass++)
        for (int i = 2; i < argc; i++) {
            snprintf(room, sizeof room, "%s/%d-%d", argv[1], pass, i);
            if (!play(argv[i], room, pass ? &best : NULL, &tried))
                return 2;
            int done = pageCount(finishedStories(&g.p));
            if (!pass && done > most)
                most = done, best = g.p;
        }
    everythingAnswers(&best);
    printf("%d finished stories underneath, %d steps tried\n", most, tried);
    return 0;
}
