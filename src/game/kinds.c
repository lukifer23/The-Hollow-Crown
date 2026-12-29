#include "earnings.h"
#include "game.h"
#include "remarks.h"
#include <stdio.h>

// Six kinds of dragon, and three things about each. There isn't a wrong
// answer, only one you've got already.
const char *const kindNames[KIND_COUNT] = {"Brassback", "Coalsnout", "Eggshell", "Windfall", "Silverside", "Frostfern"};
const KindNote kindNotes[KIND_COUNT][KIND_NOTES] = {
    {{"Something with the letters", "Counts the letters. Then counts them again."}, {"Something with a bell", "Breathes on the bell, and gives it a rub."}, {"Right at the bottom of the bag", "Finds a very, very old bun. Puts it back."}},
    {{"Something bright", "Lights a lamp without looking round."}, {"Something with tails", "Counts everybody's tail. Then her own."}, {"Something for tea", "Toasts a crumpet on her own nose."}},
    {{"Something with an egg", "Turns an egg over, very, very slowly."}, {"Something fluffy", "Fluffs up to twice the size."}, {"Something you can hear", "Hums, and all the eggs hum it back."}},
    {{"Something with a pear", "Eats a pear. And another pear."}, {"Something LOUD", "Sneezes, and it's October."}, {"Something tidy", "Makes one big pile. Sits on it."}},
    {{"Something round", "Blows a bubble as big as a cow."}, {"Something shiny", "Does the buttons up. All forty."}, {"Something very long", "Dries off, with a VERY long towel."}},
    {{"Something cold and pretty", "Breathes out, and there's a garden."}, {"Something with a rope", "Counts the knots, all the way along."}, {"Something with a wing", "Waves. It takes the whole wing."}}};
static const struct {
    const char *hello, *done, *again[2];
} talk[KIND_COUNT] = {
    {"Joss said, 'By the smile.' So I've paid for the whole year, up front. Ivi wants WHAT? Oh, go on, then. I'll carry on. Pretend I'm not here.",
     "Brassbacks never lose anything. It just takes a while to come up. That bun's for Brindlewick. I did say I was sorry I was late.",
     {"Joss is teaching me knots. I'm teaching Joss queues.", "Did you get my bell? I polished the side you'd see."}},
    {"Wick's got lamps to do, so I said, 'Allow ME, dear.' That letter asked for a light, and I'm only three hundred years behind. Sit down. Tail in.",
     "A Coalsnout never feels the cold, so we've got to be good at noticing who does. Wick's got my scarf. It's only the one end. I've got the other.",
     {"Four lamps before breakfast! I sneezed, and it was six.", "Nobody here had a tail. I've marked them all present anyway."}},
    {"Shh. I'm Bluebell. I'd love to go visiting, but I've got five of them on. Una's written BACK, about the one that hums! Sit there. It's warm.",
     "Eggshells fluff up so that nobody's on the outside. I had eleven under here once. One was a hedgehog. It didn't say anything, so neither did I.",
     {"Not yet. There's no hurry. I say that to them, too.", "Una's sent a bigger basket. It took three hundred years, and it's PERFECT."}},
    {"Is it about the pears? It isn't? Oh, GOOD. I'm Rusty. Ama says I can have any that are on the ground. They do keep falling off when I lean.",
     "Windfalls always sneeze leaves. It doesn't matter if it's spring. Ama's given me a RAKE. It's the nicest thing anybody has ever given me.",
     {"Dear Orchard. Hello. It's me. I'm the P.S.", "I've made another pile. It's for you. You can only jump in it once, so do it properly."}},
    {"I'm Fizz! Hettie's run the bath. The BIG one! I did write ahead. It was just rather a long way ahead. You can watch. I don't mind. I sparkle.",
     "A Silverside can't walk past a bath. That's how you know. And she'd made me a towel! It goes all the way down the stairs. She'd SEWN it.",
     {"I've been in twice today. It's only noon.", "Every button's off a different post coat. I can tell you all their names."}},
    {"Oh, hello. I'm Sleet. Yara's got the rope out, the one with a knot for every mile. I'm counting them back again. Do sit. It's only snow.",
     "When a Frostfern breathes out, there's a garden. It's gone by lunch. That's all right. You just do another one. Yara waved, so I waved.",
     {"We've been waving since breakfast. Neither of us wants to go first.", "One knot's a mistake. It's my favorite. That was a very nice mile."}}};

bool kindsOpen(const Save *p) {
    return completed(p, Q_WARM);
}
int kindNoted(const Save *p, int i) {
    return p->kinds / KIND_NOTED >> KIND_NOTES * i & 7;
}
int kindNext(const Save *p) { // Somebody you can sit with here, or whoever's next
    int first = -1;
    for (int i = 0; i < KIND_COUNT; i++)
        if (kindNoted(p, i) != 7) {
            if (sites[KIND_SIT + i].area == p->area)
                return i;
            first = first < 0 ? i : first;
        }
    return first;
}
bool kindsGather(const Save *p) { // Up on the hill, trying to keep still
    return p->kinds & KINDS_ASKED && (p->kinds & EVERY_NOTE) == EVERY_NOTE && !(p->kinds & KINDS_DRAWN);
}
// Everybody's got two homes now. Every other day they're at the other one.
int kindPlace(const Save *p, int i) {
    if (!(p->kinds & KINDS_ASKED) || (p->kinds & KINDS_DRAWN && !(p->sunrises & 1)))
        return WARM_ROCK;
    return kindsGather(p) ? HOP_HILL : sites[KIND_SIT + i].area;
}
bool validKinds(const Save *p) {
    const unsigned k = p->kinds;
    return !(k & ~(unsigned)KIND_BITS) && (!k || (kindsOpen(p) && k & KINDS_ASKED)) && (!(k & KINDS_DRAWN) || (k & EVERY_NOTE) == EVERY_NOTE);
}
bool kindSiteOpen(const Save *p, int site) {
    if (site == KIND_PICTURE)
        return kindsGather(p) || p->kinds & KINDS_DRAWN;
    if (!(p->kinds & KINDS_ASKED))
        return false;
    if (site >= KIND_HOME)
        return kindPlace(p, KIND_RUSTY + site - KIND_HOME) == WARM_ROCK;
    return kindPlace(p, site - KIND_SIT) == sites[site].area;
}
int kindFolk(int site) { // Whose page it is, wherever they are today
    return site == KIND_SIT ? PARCEL : site == KIND_SIT + KIND_NAN ? SCORCH : site > KIND_SIT + KIND_BLUEBELL && site < KIND_HOME ? KIND_HOME + site - KIND_SIT - KIND_RUSTY : site;
}
bool kindRowUp(const Game *g) {
    return g->p.area == HOP_HILL && (kindsGather(&g->p) || g->kinds.stay);
}
bool kindBlocks(const Game *g, int area, float x, float z, float r) {
    const Save *p = &g->p;
    if (!(p->kinds & KINDS_ASKED))
        return false;
    for (int i = 0; i < KIND_COUNT; i++) {
        const bool row = area == HOP_HILL && kindRowUp(g);
        const KindSpot *s = (row ? kindRow : kindSpots) + i;
        if ((row || (area != WARM_ROCK && kindPlace(p, i) == area)) && dist(x - s->x, z - s->z) < s->r + r && dist(p->x - s->x, p->z - s->z) >= s->r) // They'd never land on you
            return true;
    }
    return false;
}

// clang-format off
static const Chapter blank = {1, {0, HEALER, "Ivi has six blank pages"},
    "Everybody's in the book. Then there are six pages that only say DRAGON. Ivi says there's a lot more to it than that.",
    "Ivi's west of the road, in Brindlewick."};
static const Chapter sit = {1, {0, KIND_SIT, "Sit with Parcel, at the ferry"},
    "They've each gone to see whoever their old letter was for. Nobody will keep still for a drawing, so I've got to do it by looking.",
    "Say hello, then sit down with A. When they do something, press A to write it down. They'll always do it again."};
static const Chapter hill = {1, {0, KIND_PICTURE, "Ivi's easel, on Hop Hill"},
    "Eighteen notes! Ivi's carried an easel all the way up Hop Hill, for one picture with everybody in it. Everybody only has to keep still.",
    "It's over the stile from your back yard. You can't miss them."};
static const Chapter over = {0, {0, -1, "Six pages, and nobody kept still"},
    "Brassback, Coalsnout, Eggshell, Windfall, Silverside and Frostfern. And a leaf on the end of Nan's nose.",
    "They go visiting every other day now. The other days, they're at Warm Rock."};
static const char *const goSit[KIND_COUNT] = {"Sit with Parcel, at the ferry", "Sit with Nan, in Blackroot", "Sit with the egg minder, at Warm Rock", "Somebody's in the orchard, in Windmere", "Somebody's in the bath, in Bellwater", "Somebody's waving, on the White Spine"};
// clang-format on
const Chapter *kindChapter(const Save *p) {
    static Chapter now;
    if (!(p->kinds & KINDS_ASKED))
        return &blank;
    if (p->kinds & KINDS_DRAWN)
        return &over;
    const int i = kindNext(p);
    if (i < 0)
        return &hill;
    now = sit;
    now.task.site = KIND_SIT + i;
    now.task.goal = goSit[i];
    return &now;
}
const Task *kindTask(const Save *p, int quest) {
    if (quest != Q_KINDS || completed(p, Q_KINDS))
        return NULL;
    if (!kindsOpen(p))
        return warmTask(p, Q_WARM);
    static Task next;
    next = kindChapter(p)->task;
    const int to = sites[next.site].area;
    return to == p->area ? &next : roadTo(p->area, to);
}
const char *kindHint(const Save *p, int quest) {
    return quest == Q_KINDS && kindsOpen(p) ? kindChapter(p)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int xp, int sound, const char *said) {
    g->p.kinds |= fact;
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_KINDS);
    return said;
}
const char *kindAsk(Game *g, int site) {
    if (site != HEALER || !kindsOpen(&g->p) || g->p.kinds)
        return NULL;
    // The new invitation must not intercept a return to Ivi. Keep
    // it for the next visit, unless the dragon story itself was chosen.
    const Save *p = &g->p;
    if (p->tracked != Q_KINDS && goal(g)->site == HEALER &&
        ((p->tracked == Q_LISTENER && (p->listener & WINTER_WORD) && !(p->listener & MOSS_GIFT)) ||
         (p->tracked == Q_WILD && p->sketches == 15 && !p->softStep) ||
         (!p->nightlight && p->hillside && (p->tracked == Q_TOR || visitingSite(g) == HEALER))))
        return NULL;
    g->wild.ivi = IVI_DRAGONS;
    note(g, "A new story   /   Six Kinds of Dragon");
    return learn(g, KINDS_ASKED, 25, GUEST_CALL, "I've done everybody in my book, and then I got to six pages that only say DRAGON. There are six KINDS! Would you go and sit very still for me?");
}
int kindAct(int clock) { // What they're up to, or -1 for only sitting
    return clock % KIND_TURN < KIND_REST ? -1 : clock / KIND_TURN % KIND_NOTES;
}
const char *kindVisit(Game *g, int site) {
    KindTrip *t = &g->kinds;
    Save *p = &g->p;
    if (site == KIND_PICTURE) {
        if (p->kinds & KINDS_DRAWN)
            return "There's a seventh page, at the back. There isn't a kind on it. It only says 'Cinder', and under that, 'See also: everybody.'";
        t->flash = PICTURE_TICKS;
        t->stay = true;
        coinNotice(g, 80, "Six Kinds of Dragon, finished");
        return learn(g, KINDS_DRAWN, 150, BELL, "'Nobody move!' says Ivi. Rusty sneezes. It's the best page in the whole book. Six dragons, forty buttons, one bun, and a leaf on Nan's nose.");
    }
    const int i = site >= KIND_HOME ? KIND_RUSTY + site - KIND_HOME : site - KIND_SIT;
    if (kindNoted(p, i) == 7) {
        if (site >= KIND_HOME) {
            static const char *const home[KIND_HOMES][2] = {
                {"I've lost the rake Ama gave me. It's under one of the piles of leaves. There are forty.",
                 "I could sneeze the leaves off the rake, but then there'd be more leaves."},
                {"Hettie said I could keep the towel till I was dry. I do like that towel.",
                 "I nearly got dry this morning. That was close."},
                {"Yara tied a little knot for the way home. Here. You can feel it with your eyes shut.",
                 "One knot for every mile. I put two at this end. I like it here."}};
            return REMARK(t->again[i], home[site - KIND_HOME]);
        }
        return REMARK(t->again[i], talk[i].again);
    }
    if (!(t->hello & 1 << i) && !kindNoted(p, i)) {
        t->hello |= 1 << i;
        g->sound = GUEST_CALL;
        return talk[i].hello;
    }
    t->who = i;
    t->wrong = t->wrote = 0;
    g->page = WATCH_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
    return NULL;
}
void watchInput(Game *g, unsigned hit) {
    KindTrip *t = &g->kinds;
    t->wrong -= t->wrong > 0;
    t->wrote -= t->wrote > 0;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    const int act = kindAct(g->poseTime + 97 * t->who), i = t->who;
    if (!(hit & A))
        return;
    const unsigned fact = act < 0 ? 0 : (unsigned)KIND_NOTED << (KIND_NOTES * i + act);
    if (!fact || g->p.kinds & fact) { // Only sitting, or you've got that one
        t->wrong = 90;
        t->wrote = 0;
        g->sound = TONE_LOW;
        return;
    }
    learn(g, fact, 8, CHIME, NULL);
    t->wrote = 100;
    t->wrong = 0;
    if (kindNoted(&g->p, i) != 7)
        return;
    g->page = TALK;
    g->dialog = KIND_SIT + i;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", learn(g, 0, 25, BELL, talk[i].done));
    char said[90];
    snprintf(said, sizeof said, kindNext(&g->p) < 0 ? "That's all six!   /   Ivi's up on Hop Hill" : "That's a whole page   /   %s", kindNames[i]);
    note(g, said);
}
void kindTick(Game *g) {
    KindTrip *t = &g->kinds;
    t->flash -= t->flash > 0;
    if (g->p.area != HOP_HILL)
        t->stay = false;
}
