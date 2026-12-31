#include "conversations.h"
#include "folio.h"
#include <stdlib.h>

// Every idea is something the needle can already do. This only picks a few and
// puts them where one press can find them.
static const struct {
    const char *title, *words;
} errands[ERRANDS] = {
    [ERRAND_HOME] = {"Go home", "Your own front door. The kettle's on the other side of it."},
    [ERRAND_SLEEP] = {"Have a sleep", "Your own bed. It'll be morning when you wake up, and you'll feel better."},
    [ERRAND_COOK] = {"Cook something", "Put things in a pot and stir. If it goes wrong it only goes BLORP."},
    [ERRAND_FISH] = {"Catch a fish", "Somewhere to sit with a line in the water. There's no hurry at all."},
    [ERRAND_TRADE] = {"Buy and sell", "Vico has a bit of everything, and wants whatever you've got too much of."},
    [ERRAND_FORGE] = {"Mend and make", "Talla's forge. Follow the clanging. She makes good things better."},
    [ERRAND_SWEETS] = {"Get some sweets", "The Sugar Mouse. Dilly pulls the toffee by hand, and sometimes by foot."},
    [ERRAND_CLOTHES] = {"Change your clothes", "The wardrobe in your cottage. There's a mirror, and nobody's watching."},
    [ERRAND_BELL] = {"Ring a waybell", "The nearest humming bell. Ring it, and you can be anywhere you've been before."},
    [ERRAND_PETS] = {"See your pets", "They live in your big room. They've been waiting by the door. Probably all day."},
    [ERRAND_SWING] = {"Sit on the swing", "It's on your own front porch. You don't have to do anything there. That's the idea."},
    [ERRAND_GROW] = {"Grow something", "Burdock has four empty beds and a lot of seeds. It's muddy. It's meant to be."},
    [ERRAND_SHOW] = {"Win a ribbon", "The striped tent by the south gate. Bring something you grew, caught or cooked."},
    [ERRAND_TREASURE] = {"Look at your treasures", "They're all on show under your rug, and Velvet has dusted every one."},
    [ERRAND_FIRE] = {"Sit by the fire", "In the Snug, behind the bookcase in your big room. Lay it, light it, put your feet up."},
    [ERRAND_GAME] = {"Play a game", "The round table in the Snug. Jigsaws, pairs, and apples in a crate. Nobody minds who wins."}};

// Where to go for it, or none if that isn't something you can do yet.
int errandSite(const Game *g, int k) {
    const Save *p = &g->p;
    bool home = p->flags & DEED, bell = completed(p, Q_BELL);
    switch (k) {
    case ERRAND_HOME:
        return home ? COTTAGE : -1;
    case ERRAND_SLEEP:
        return home ? BED : -1;
    case ERRAND_COOK:
        return home ? STIR_POT : HEARTH;
    case ERRAND_FISH: { // Anywhere in this place, or else the river at home
        static const short lines[] = {FISH, POND_LINE, QUAY_LINE, STEP_LINE, FISH_SPOT, FISH_SPOT + 1, FISH_SPOT + 2, FISH_SPOT + 3, FISH_SPOT + 4, FISH_SPOT + 5};
        int best = FISH;
        float near = 1e9f;
        for (int i = 0; i < COUNT(lines); i++) {
            const Site *s = sites + lines[i];
            float d = dist(s->x - p->x, s->z - p->z);
            if (s->area == p->area && siteStands(g, lines[i]) && d < near)
                best = lines[i], near = d;
        }
        return best;
    }
    case ERRAND_TRADE:
        return TRADER;
    case ERRAND_FORGE:
        return SMITH;
    case ERRAND_SWEETS:
        return p->homes >> SWEET_HOUSE & 1 ? DILLY : HOUSE_DOOR + SWEET_HOUSE;
    case ERRAND_CLOTHES:
        return home ? CLOSET : -1;
    case ERRAND_BELL:
        return bellSite(farStopOf(p->area));
    case ERRAND_PETS:
        return home ? STELLUM : -1;
    case ERRAND_SWING:
        return home && siteStands(g, PORCH_SWING) ? PORCH_SWING : -1;
    case ERRAND_GROW:
        return bell ? BURDOCK : -1;
    case ERRAND_SHOW:
        return bell ? SHOW_JUDGE : -1;
    case ERRAND_FIRE:
        return home ? SNUG_FIRE : -1;
    case ERRAND_GAME:
        return home ? SNUG_TABLE : -1;
    case ERRAND_TREASURE:
        return home && onShow(p) ? CELLAR_HATCH : -1;
    default:
        return -1;
    }
}

static void add(Idea *out, int *n, int most, int kind, int id) {
    if (id >= 0 && *n < most)
        out[(*n)++] = (Idea){kind, id};
}
// Notices from round here go first, and the ones with a red sign go last.
static int sideOrder(const Save *p, short *out) {
    int n = 0;
    for (int turn = 0; turn < 3; turn++)
        for (int k = 0; k < SIDE_NOTICES; k++) {
            int area = sideArea(p, k), when = signedDanger(area) ? 2 : farStopOf(area) != farStopOf(p->area);
            if (when == turn && sideOpen(p, k))
                out[n++] = k;
        }
    return n;
}
static bool calm(int k) { // For the bottom of the page, when you'd rather not be busy
    return k == ERRAND_FISH || k == ERRAND_COOK || k == ERRAND_SWEETS || k == ERRAND_PETS || k == ERRAND_SWING || k == ERRAND_GROW || k == ERRAND_SHOW || k == ERRAND_FIRE || k == ERRAND_GAME;
}
// Five ideas: the long story, somebody, a notice, somewhere, and something
// gentle. Whatever's missing is made up from the ones that are left.
int whatNext(const Game *g, unsigned turn, Idea out[IDEAS_SHOWN]) {
    const Save *p = &g->p;
    short side[SIDE_NOTICES], rest[ERRANDS], fresh[FAR_STOPS];
    int n = 0, sidesUp = sideOrder(p, side), rests = 0, places = 0;
    int now = completed(p, p->tracked) ? -1 : p->tracked, next = nextStory(p, turn);
    // Open on the tracked story. On More ideas, put the changing suggestion
    // under the cursor so its directions can be read without moving first.
    if (!turn)
        add(out, &n, IDEAS_SHOWN, IDEA_STORY, now);
    add(out, &n, IDEAS_SHOWN, IDEA_CHAPTER, next);
    if (turn)
        add(out, &n, IDEAS_SHOWN, IDEA_STORY, now);
    add(out, &n, IDEAS_SHOWN, IDEA_HELLO, nextFolk(p));
    int states[FAR_STOPS];
    farStates(p, states);
    for (int i = 0; i < FAR_STOPS; i++)
        if (states[i] == PLACE_NEW && !farStops[i].danger)
            fresh[places++] = i;
    for (int i = 0; i < ERRANDS; i++)
        if (calm(i) && errandSite(g, i) >= 0)
            rest[rests++] = i;
    // One line is always kept for the gentle one.
    bool somewhere = places && (turn % 2 || !sidesUp) && n < IDEAS_SHOWN - 1;
    int room = IDEAS_SHOWN - 1 - n, notices = room - somewhere;
    // Every other page gives one line to somewhere new. Carry straight on from
    // the last page, whatever it had room for, so that nobody's notice is ever skipped.
    uint64_t from = (uint64_t)(turn / 2) * (2 * room - (places && room > 0)) + turn % 2 * room;
    for (int i = 0; i < notices && i < sidesUp; i++)
        add(out, &n, IDEAS_SHOWN - 1, IDEA_SIDE, side[(from + i) % sidesUp]);
    if (somewhere)
        add(out, &n, IDEAS_SHOWN - 1, IDEA_PLACE, fresh[turn / 2 % places]);
    for (int i = 0; n < IDEAS_SHOWN && i < rests; i++)
        add(out, &n, IDEAS_SHOWN, IDEA_ERRAND, rest[(turn % rests + i) % rests]);
    return n;
}
static int byName(const void *a, const void *b) {
    return strcmp(folio[LEAF_FOLK + ((const Idea *)a)->id].name, folio[LEAF_FOLK + ((const Idea *)b)->id].name);
}
static void fillNext(Game *g) {
    NextUp *u = &g->next;
    u->count = u->at = 0;
    if (u->tab == NEXT_IDEAS)
        u->count = whatNext(g, u->turn, u->list);
    for (int k = 0; k < ERRANDS && u->tab == NEXT_WHERE; k++)
        if (errandSite(g, k) >= 0)
            add(u->list, &u->count, NEXT_MOST, IDEA_ERRAND, k);
    for (int k = 0; k < FOLK_PAGES && u->tab == NEXT_WHO; k++)
        if (folkMet(&g->p, k))
            add(u->list, &u->count, NEXT_MOST, IDEA_PERSON, k);
    if (u->tab == NEXT_WHO)
        qsort(u->list, u->count, sizeof *u->list, byName);
}
void openNext(Game *g) {
    g->next.from = g->page;
    g->next.row = g->row;
    g->next.tab = NEXT_IDEAS;
    g->next.turn = 0;
    g->page = WHAT_NEXT;
    g->notice = 0;
    fillNext(g);
    g->sound = RUSTLE;
}

int ideaArea(const Game *g, Idea it) {
    int area = FIELD;
    switch (it.kind) {
    case IDEA_STORY:
    case IDEA_CHAPTER:
        return journeysEnd(g, leadFirst(&g->p, it.id), &area) ? area : FIELD;
    case IDEA_SIDE:
        return sideArea(&g->p, it.id);
    case IDEA_PLACE:
        return farStops[it.id].area;
    case IDEA_ERRAND:
        return sites[errandSite(g, it.id)].area;
    default:
        return mateArea(&g->p, folkSite(&g->p, it.id));
    }
}
const char *ideaTitle(const Game *g, Idea it) {
    switch (it.kind) {
    case IDEA_STORY:
    case IDEA_CHAPTER:
        return questTitle(it.id);
    case IDEA_HELLO:
        return "Say hello to somebody new";
    case IDEA_SIDE:
        return sideNotice(it.id)->title;
    case IDEA_PLACE:
        return "Go somewhere new";
    case IDEA_ERRAND:
        return errands[it.id].title;
    default:
        return folio[LEAF_FOLK + it.id].name;
    }
    (void)g;
}
// The one thing to do, for a story. The others don't need one.
const char *ideaGoal(const Game *g, Idea it) {
    int area;
    if (it.kind > IDEA_CHAPTER)
        return "";
    int id = leadFirst(&g->p, it.id);
    const Task *t = journeysEnd(g, id, &area);
    return t ? t->goal : questStep(g, id)->goal;
}
const char *ideaWords(const Game *g, Idea it) {
    switch (it.kind) {
    case IDEA_STORY:
    case IDEA_CHAPTER: {
        int id = leadFirst(&g->p, it.id);
        const Chapter *c = chapter(&g->p, id);
        if (c)
            return c->hint;
        // The bell and the hare predate the chapter table. Away from
        // home a local hint can be for the room we're standing in.
        return g->p.area == FIELD ? hintFor(g, id) : questStory(g, id);
    }
    case IDEA_HELLO:
        return folio[LEAF_FOLK + it.id].question;
    case IDEA_SIDE:
        return sideNotice(it.id)->paper;
    case IDEA_PLACE:
        return farStops[it.id].news;
    case IDEA_ERRAND:
        return errands[it.id].words;
    default:
        return folkAbout(&g->p, it.id) ? folio[LEAF_FOLK + it.id].opening : folkAway(&g->p, it.id);
    }
}

void lightTheWay(Game *g) {
    g->next.lights = LIGHTS_FOR;
}
static void take(Game *g, Idea it) {
    int site = -1;
    switch (it.kind) {
    case IDEA_STORY:
    case IDEA_CHAPTER:
        // The same thing as X on its own page in the journal.
        g->row = copyLead(g, it.id);
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->hint = g->notice = 0;
        followChapter(g, false);
        break;
    case IDEA_SIDE:
        followSide(g, it.id, false);
        break;
    case IDEA_PLACE:
        followArea(g, farStops[it.id].area);
        break;
    case IDEA_ERRAND:
        site = errandSite(g, it.id);
        break;
    default:
        if (!folkAbout(&g->p, it.id)) {
            note(g, folkAway(&g->p, it.id));
            return;
        }
        site = folkSite(&g->p, it.id);
    }
    if (site >= 0)
        followSpot(g, site);
    g->page = PLAY;
    lightTheWay(g);
    Point turn;
    float far;
    bool lit = guideTurn(g, &turn, &far) && g->guide.found;
    note(g, lit ? "Follow the lights" : "The needle knows the way");
    if (lit && !g->fight.conflict) { // Facing the right way, to begin with
        g->p.yaw = g->face = atan2f(turn.x - g->p.x, turn.z - g->p.z);
        g->pitch = .22f;
        updateCamera(g, true);
    }
    g->sound = CHIME;
}
void nextInput(Game *g, unsigned h) {
    NextUp *u = &g->next;
    if (h & (B | START | SELECT | WONDER)) {
        g->page = h & (SELECT | WONDER) ? PLAY : u->from;
        g->row = u->row;
        return;
    }
    if (h & (L | R)) {
        u->tab = (u->tab + (h & L ? NEXT_TABS - 1 : 1)) % NEXT_TABS;
        g->notice = 0;
        fillNext(g);
        g->sound = RUSTLE;
        return;
    }
    if ((h & X) && u->tab == NEXT_IDEAS) {
        u->turn++;
        fillNext(g);
        g->sound = RUSTLE;
        return;
    }
    if (!u->count)
        return;
    int d = !!(h & DOWN) - !!(h & UP), page = !!(h & RIGHT) - !!(h & LEFT);
    if (d)
        u->at = (u->at + u->count + d) % u->count;
    else if (page && u->count > IDEAS_SHOWN) {
        int sheets = (u->count + IDEAS_SHOWN - 1) / IDEAS_SHOWN;
        u->at = (u->at / IDEAS_SHOWN + sheets + page) % sheets * IDEAS_SHOWN;
        g->sound = RUSTLE;
    } else if (h & A)
        take(g, u->list[u->at]);
}

// Small hands. Running without holding anything down, and a camera that comes
// round by itself, so that one stick is enough.
void easyHands(Game *g, Cmd *c) {
    float push = dist(c->x, c->z);
    bool fight = g->fight.conflict;
    if (g->opt.running) {
        bool pressed = c->hit & SPRINT, held = c->held & SPRINT;
        if (g->opt.running == RUN_PRESSED) {
            g->jog.on = pressed ? !g->jog.on : g->jog.on;
            g->jog.still = push > .2f ? 0 : g->jog.still + 1;
            if (g->jog.still > 30)
                g->jog.on = false;
            held = g->jog.on;
        } else // Holding it down is for walking
            held = !held && push > .7f && !(fight && g->energy < 45);
        c->held = held ? c->held | SPRINT : c->held & ~(unsigned)SPRINT;
    }
    if (!g->opt.follow || fabsf(c->turn) > .05f || drawing(g) || g->p.area == KITE_SEA)
        return;
    int foe = fight ? frameOpponent(g) : -1;
    float to, rate;
    if (foe >= 0)
        to = atan2f(g->enemy[foe].x - g->p.x, g->enemy[foe].z - g->p.z), rate = .03f;
    else if (push > .2f && !(c->held & L))
        to = g->face, rate = .022f;
    else
        return;
    float off = remainderf(to - g->p.yaw, 2 * PI);
    // Coming straight back toward the camera leaves it where it is.
    if (foe < 0 && fabsf(off) > 2.5f)
        return;
    g->p.yaw = remainderf(g->p.yaw + clamp(off * .034f, -rate, rate), 2 * PI);
}

// Little lights down both sides of the needle's own path, left and right in
// turn, so that you aren't standing in front of them. They're counted back
// from the far end, and that way they stay where they are while you walk.
enum { LIGHT_LEFT = 1 };
// As far as the lights go. It can stop a step short of the thing itself
float litLength(const Game *g) {
    const GuidePath *t = &g->guide;
    Point from = {g->p.x, g->p.z};
    float length = 0;
    for (int k = t->next; k < t->count; k++) {
        length += dist(t->bends[k].x - from.x, t->bends[k].z - from.z);
        from = t->bends[k];
    }
    return length;
}
int wayLights(const Game *g, Point *at, int most) {
    const GuidePath *t = &g->guide;
    if (!t->found || t->area != g->p.area || t->pin != g->pin || g->page != PLAY ||
        !(g->next.lights || steadyTrail(g)))
        return 0;
    float length = litLength(g);
    int which = lightsAlong(length), n = 0;
    float along = length - which * LIGHT_GAP, past = 0;
    Point from = {g->p.x, g->p.z};
    for (int k = t->next; k < t->count && n < most; k++) {
        Point to = t->bends[k];
        float d = dist(to.x - from.x, to.z - from.z);
        for (; along <= past + d && which >= 1 && n < most; along += LIGHT_GAP, which--) {
            float u = (along - past) / fmaxf(d, .01f), side = (which & LIGHT_LEFT ? .85f : -.85f) / fmaxf(d, .01f);
            Point mid = {from.x + (to.x - from.x) * u, from.z + (to.z - from.z) * u};
            Point off = {mid.x + (to.z - from.z) * side, mid.z - (to.x - from.x) * side};
            at[n++] = solid(t->area, off.x, off.z, .2f) ? mid : off;
        }
        past += d;
        from = to;
    }
    return n;
}
