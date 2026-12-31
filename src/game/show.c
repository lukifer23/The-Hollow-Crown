#include "earnings.h"
#include "conversations.h"

const ShowPlan showPlan = {-6.4f, -27.4f, 3.2f, 1.95f};
const Judge judges[SHOW_JUDGES] = {
    {"Major Toots", "I've had my head in a tuba for thirty years. SPEAK UP! I like a thing that isn't shy about it.",
     "I HEARD THAT! I haven't heard anything since Tuesday! Red ribbon! RED! IS THIS THING ON?", "It's moving its mouth, but nothing's coming out. Very nice, though.", IS_LOUD},
    {"Miss Tiptoe", "Shh. There's a moth asleep on my head. I'd like to see something that minds its own business.",
     "...oh. That's perfect. Nobody clap. Nobody even think about clapping. Red ribbon.", "It's lovely. The moth has gone and sat outside, that's all.", IS_QUIET},
    {"Lady Almost", "I never laugh. I nearly did once, in the spring. I don't expect that YOU'VE got anything funny.",
     "Hm. Hmmf. HA! That didn't count. It was a sneeze. Take the red ribbon, quickly, before I look at it again.", "Very sensible. I shan't remember a thing about it. How restful.", IS_SILLY},
    {"Mrs. Puddle", "HONK. She's a goose. She's been looking at your buttons for quite a long time, and now she's looking at the spoons.",
     "HONK! She can see her own face in it! She's put the red ribbon on it, and she won't let anybody else look.", "Honk. She's turned it over to see if the other side's any better.", IS_SHINY},
    {"Grandpa Woolly", "Four jumpers and I'm still chilly. I like something you'd want to hold in both hands, on a cold morning.",
     "Ooh, that's warmed my fingers right up. I've taken a jumper OFF. Red ribbon! Don't take it away yet.", "Bit of a draft coming off it. I'll put another scarf on. Well done, though.", IS_WARM},
    {"Inch", "Everybody I know is bigger than me. I'd like to see something that's bigger than them.",
     "It's ENORMOUS! I could live in it! Can I live in it? Red ribbon! I'll need somebody to lift me up.", "It's a very nice size. It's nearly my size. That's the trouble with it.", IS_BIG}};
// Four mornings, and then they've been seen before
const char *const rivals[SHOW_TABLES][RIVALS] = {
    {"A turnip in a hat came first.", "A very long bean came first. It's still coming in.", "A cabbage with a nicer smile came first.", "The red ribbon went to a wasp, by mistake."},
    {"A boot came first. It's a very good boot.", "A duck came first, and won't get out of the bowl.", "A puddle came first. There's something in it.", "The red ribbon went to a wet dog."},
    {"A jelly came first. It hasn't stopped yet.", "One perfect pea came first.", "A pie came first. Its owner's still inside.", "A sandwich came first. The judge ate it, so that's that."}};
static const char *const tableNames[SHOW_TABLES] = {"Things that grew", "Things that swim", "Things for supper"};
static const unsigned char cropIs[CROPS + 1] = {0, IS_WARM, IS_SILLY | IS_LOUD, IS_SHINY, IS_QUIET, IS_LOUD | IS_BIG, IS_SILLY | IS_BIG, IS_QUIET | IS_WARM};
static const unsigned char fishIs[FISH_KINDS] = {
    [A_HUSHFIN] = IS_QUIET, [AN_EEL] = IS_BIG, [RAINDROP] = IS_SHINY, [MOON_CARP] = IS_SHINY | IS_BIG, [WHEEL_PERCH] = IS_SILLY, [UMBRELLA_BREAM] = IS_SILLY, [PANCAKE] = IS_WARM,
    [FLYING_PLAICE] = IS_SILLY, [FOGHORN] = IS_LOUD, [MITTEN_FISH] = IS_WARM, [SNOW_PUFFER] = IS_SHINY, [TOAST_FISH] = IS_WARM | IS_SILLY, [KETTLE_COD] = IS_LOUD | IS_WARM,
    [LANTERN_GUPPY] = IS_SHINY | IS_QUIET, [NOBODY_FISH] = IS_QUIET, [MIRROR_MULLET] = IS_SHINY | IS_SILLY, [TOMORROW_TROUT] = IS_SILLY, [SLIPPER_EEL] = IS_QUIET | IS_BIG, [GOT_AWAY] = IS_BIG | IS_LOUD};
static const unsigned char dishIs[DISHES + 1] = {0, [STAR_JAM] = IS_SHINY, [BLUE_TROUT] = IS_QUIET, [BEANS_ON_TROUT] = IS_WARM, [GIGGLE_PIE] = IS_SILLY | IS_LOUD, [MOON_SOUP] = IS_SHINY | IS_QUIET,
                                                  [BLUSHING_CAKE] = IS_WARM, [MARROW_BOAT] = IS_BIG | IS_LOUD, [LONG_NOODLES] = IS_BIG, [HUSH_PIE] = IS_QUIET, [RAINBOW_STEW] = IS_SHINY | IS_SILLY | IS_BIG};

const char *tableName(int table) {
    return tableNames[table];
}
int ribbonToday(const Save *p, int table) {
    return p->show >> (TODAYS_RIBBONS + 2 * table) & 3;
}
int onTable(const Save *p, int table) {
    return p->showbook >> (ON_TABLE + 5 * table) & 31;
}
int bestRibbon(const Save *p, int table) {
    return p->showbook >> (BEST_RIBBON + 2 * table) & 3;
}
int redRibbons(const Save *p) {
    return p->show >> RED_RIBBONS & 31;
}
int judgesPleased(const Save *p) {
    return __builtin_popcount(p->show >> JUDGES_PLEASED & 63);
}
int showCups(const Save *p) {
    return p->show >> SHOW_CUPS & 7;
}
bool seedsWon(const Save *p, int crop) {
    return crop == CLOUD_MELON ? redRibbons(p) > 0 : crop != GRUMPY_SPROUT || judgesPleased(p) == SHOW_JUDGES;
}
int entryLikes(int table, int k) {
    return table == GREW_IT ? cropIs[k] : table == CAUGHT_IT ? fishIs[k - 1] : dishIs[k];
}
const char *entryName(int table, int k) {
    return table == GREW_IT ? crops[k].name : table == CAUGHT_IT ? fishes[k - 1].name : dishes[k].name;
}
// Everything you could put on this table. Fish only come for the day, in a bucket.
int showEntries(const Save *p, int table, int list[]) {
    int n = 0;
    if (table == GREW_IT) {
        for (int k = 1; k <= CROPS; k++)
            if (cropsHeld(p, k))
                list[n++] = k;
    } else if (table == CAUGHT_IT) {
        for (int k = 0; k < FISH_KINDS; k++)
            if (fishBest(p, k))
                list[n++] = k + 1;
    } else
        for (int k = 1; k <= DISHES; k++)
            if (knowsDish(p, k))
                list[n++] = k;
    return n;
}
// The second ribbon's for things that took some doing
static int ribbonFor(const Save *p, int table, int k) {
    if (entryLikes(table, k) & judges[judgeToday(p)].likes)
        return RED_RIBBON;
    bool hard = table == GREW_IT ? crops[k].rank > 0 : table == CAUGHT_IT ? fishes[k - 1].when != ANY_TIME : dishes[k].coins >= 20;
    return hard ? BLUE_RIBBON : YELLOW_RIBBON;
}
bool validShow(const Save *p) {
    unsigned a = p->show, b = p->showbook;
    if (a & ~(unsigned)SHOW_BITS || b & ~(unsigned)SHOWBOOK_BITS)
        return false;
    if (!(a & BEEN_TO_SHOW))
        return !(a | b);
    int today = 0, best = 0, reds = redRibbons(p);
    for (int i = 0; i < SHOW_TABLES; i++) {
        int k = onTable(p, i), r = ribbonToday(p, i), top = bestRibbon(p, i);
        if (!k != !r || k > (i == GREW_IT ? CROPS : i == CAUGHT_IT ? FISH_KINDS : DISHES) || (r && (!top || top > r)))
            return false;
        today += r == RED_RIBBON;
        best += top == RED_RIBBON;
    }
    int kinds = judgesPleased(p);
    if (today > reds || kinds > reds || !kinds != !reds || best > reds || !best != !reds || showCups(p) * SHOW_TABLES > reds || (today == SHOW_TABLES && !showCups(p)))
        return false;
    for (int k = CLOUD_MELON; k <= GRUMPY_SPROUT; k++) {
        bool secret = b >> (SHOW_SECRETS + k - CLOUD_MELON) & 1;
        if (!seedsWon(p, k) && (cropsHeld(p, k) || secret))
            return false;
    }
    return true;
}
void showMorning(Save *p) { // The tables get wiped, and everybody goes home with what they brought
    p->show &= ~(63u << TODAYS_RIBBONS);
    p->showbook &= ~(32767u << ON_TABLE);
}

static void openTable(Game *g, int table) {
    g->page = SHOW_TABLE;
    g->show = (ShowTent){.table = table};
    g->notice = 0;
    g->sound = RUSTLE;
}
static void putOn(Game *g, int k) {
    Save *p = &g->p, next = *p;
    int table = g->show.table, judge = judgeToday(p), ribbon = ribbonFor(p, table, k);
    if (table == GREW_IT && !useCrop(&next, k))
        return;
    if (table == COOKED_IT && !dishUp(&next, k)) {
        note(g, "You haven't got everything for that one");
        return;
    }
    int reds = redRibbons(&next), before = judgesPleased(&next);
    next.show |= (unsigned)ribbon << (TODAYS_RIBBONS + 2 * table);
    next.showbook |= (unsigned)k << (ON_TABLE + 5 * table);
    int top = bestRibbon(&next, table);
    if (!top || ribbon < top)
        next.showbook = (next.showbook & ~(3u << (BEST_RIBBON + 2 * table))) | (unsigned)ribbon << (BEST_RIBBON + 2 * table);
    int coins = ribbon == RED_RIBBON ? 10 : ribbon == BLUE_RIBBON ? 5 : 2;
    const char *news = NULL;
    if (ribbon == RED_RIBBON) {
        next.show |= 1u << (JUDGES_PLEASED + judge);
        if (reds < 31)
            next.show += 1u << RED_RIBBONS;
        bool all = true;
        for (int i = 0; i < SHOW_TABLES; i++)
            all &= ribbonToday(&next, i) == RED_RIBBON;
        if (all) {
            if (showCups(&next) < 7)
                next.show += 1u << SHOW_CUPS;
            coins += 20;
            news = "BEST IN SHOW! A silver cup    +30 coins";
        } else if (!reds)
            news = "And a packet of cloud melon seeds!";
        if (before < SHOW_JUDGES && judgesPleased(&next) == SHOW_JUDGES)
            news = "Every judge! Here's a grumpy sprout seed";
    }
    // The cup is part of today's prize. A refusal leaves the entry,
    // ingredients, judges and earlier ribbons exactly as they were.
    if (!payInFull(g, &next, coins))
        return;
    *p = next;
    gainExperience(p, ribbon == RED_RIBBON ? 8 : ribbon == BLUE_RIBBON ? 4 : 2);
    g->show.from = 1;
    g->save = 1;
    g->sound = ribbon == RED_RIBBON ? BELL : CHIME;
    char line[64];
    snprintf(line, sizeof line, "%s ribbon    +%d coins", ribbon == RED_RIBBON ? "A red" : ribbon == BLUE_RIBBON ? "A blue" : "A yellow", coins);
    note(g, news ? news : line);
}
const char *showVisit(Game *g, int site) {
    Save *p = &g->p;
    static char line[200];
    const Judge *j = judges + judgeToday(p);
    if (site == SHOW_JUDGE && p->show & BEEN_TO_SHOW) {
        snprintf(line, sizeof line, "%s", j->hint);
        return line;
    }
    if (!(p->show & BEEN_TO_SHOW)) {
        p->show |= BEEN_TO_SHOW;
        g->save = 1;
        g->sound = CHIME;
        return "There's a sign. \"The Muddy Show! Bring one thing you grew, one you caught and one you cooked. New judge every morning. They're all rather particular.\"";
    }
    openTable(g, site - SHOW_BENCH);
    return NULL;
}
void showInput(Game *g, unsigned h) {
    ShowTent *s = &g->show;
    int list[SHOW_ROWS], n = showEntries(&g->p, s->table, list);
    if (s->from)
        s->from++;
    if (s->row >= n)
        s->row = n ? n - 1 : 0;
    if (!h)
        return;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->notice = 0;
        g->sound = UI;
    } else if (h & (L | R | LEFT | RIGHT))
        openTable(g, (s->table + (h & (R | RIGHT) ? 1 : SHOW_TABLES - 1)) % SHOW_TABLES);
    else if (ribbonToday(&g->p, s->table))
        return;
    else if (h & (UP | DOWN) && n) {
        s->row = (s->row + (h & DOWN ? 1 : n - 1)) % n;
        g->notice = 0;
        g->sound = UI;
    } else if (h & A) {
        if (n)
            putOn(g, list[s->row]);
        else
            note(g, s->table == GREW_IT ? "Burdock's club has the seeds, south of town" : s->table == CAUGHT_IT ? "Fathom knows about fish. Try the river" : "Press Y in any kitchen, and see what happens");
    }
}
