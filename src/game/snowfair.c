#include "game.h"
#include "remarks.h"
#include "earnings.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Up the lane behind the house there's a bit of hill that's always had snow on
// it. A fair stops there every midwinter, and this year nobody's told it to go.

const char *const lanternNames[TREE_LANTERNS] = {"star", "moon", "snowman", "fish", "owl", "dragon"};
const BenchJob benchJobs[BENCH_JOBS] = {
    {"Winterberry coat", "Red wool, with white cuffs and a row of berry buttons. Two pockets. One's for a mouse.", 40, {STARBLOOM, 2}},
    {"Holly crown", "Real holly, with the prickles turned outward. Birds will be polite to you.", 20, {STARBLOOM, 1}},
    {"Berry-red grips", "Red ribbon and green thread, wound round whatever you carry.", 25, {STARBLOOM, 1}},
    {"Berry rocking chair", "It creaks on the way back, but never on the way forward. For the cottage.", 40, {STARBLOOM, 2}},
    {"Honeybee coat", "Gold and brown stripes, and a very fluffy collar. It doesn't buzz. You can, though.", 55, {COMB, 2}},
    {"Bee bonnet", "Two feelers on springs. They boing. It's impossible to be cross in it.", 30, {COMB, 1}},
    {"Honey-gold grips", "Gold cord and beeswax. Nothing's going to slip.", 35, {COMB, 1}},
    {"Beehive lamp", "It glows like a jar of honey in a window. For the cottage.", 55, {COMB, 2}},
    {"Moonmoth coat", "Pale lilac, with a soft gray hem. It's so light that you have to check it's on.", 70, {SKY_GLASS, 2}},
    {"Moth feelers", "Two silver ferns. They always point at the nearest lamp.", 40, {SKY_GLASS, 1}},
    {"Moon-silver grips", "Silver thread. It's a bit brighter on one side, like the real one.", 45, {SKY_GLASS, 1}},
    {"Moth-wing screen", "Three wings of blue and lilac paper. Good for hiding behind, and jumping out. For the cottage.", 70, {SKY_GLASS, 2}},
    {"Fish lantern", "For the great tree. It has thirty scales, and you get to do every one.", 10, {0}},
    {"Owl lantern", "For the great tree. Its eyes are the bright bit.", 10, {0}},
    {"Dragon lantern", "For the great tree. The light's in its tummy, where it should be.", 10, {0}}};
const int setCoats[HAND_SETS] = {BERRY_COAT, BEE_COAT, MOTH_COAT};
const int setHats[HAND_SETS] = {HOLLY_CROWN, BEE_BONNET, MOTH_FEELERS};
const int setPieces[HAND_SETS] = {BERRY_ROCKER, HIVE_LAMP, WING_SCREEN};

// ---- What's been done
bool handMade(const Save *p, int job) {
    return job >= 0 && (job < HAND_MADE ? p->made & (unsigned)MADE_IT << job : job < BENCH_JOBS && p->made & (unsigned)HAS_LANTERN << (FISH_LANTERN + job - HAND_MADE));
}
int madeCount(const Save *p) {
    return __builtin_popcount(p->made & ((1u << HAND_MADE) - 1));
}
int gripsOn(const Save *p) { // Counted from one
    return p->made / GRIPS_ON & 3;
}
int fairBest(const Save *p, int game) {
    return game == HOOP_GAME ? p->fairBest & 15 : game == BALL_GAME ? p->fairBest >> 4 & 15 : p->fairBest >> 8 & 127;
}
int wholeSet(const Save *p) { // Which one you've got on, from the hat to the handle
    for (int k = 0; k < HAND_SETS; k++)
        if (p->outfit == setCoats[k] && finerOn(p, HAT_PLACE) == setHats[k] && gripsOn(p) == k + 1)
            return k;
    return -1;
}
bool validFairBest(unsigned v) {
    return (v & 15) <= HOOPS && (v >> 4 & 15) <= TIN_MEN && (v >> 8 & 127) <= 100 && !(v >> 15);
}
bool validSnowfair(const Save *p) {
    // The lane awards the visit before the first save. An area change
    // alone must never put a newcomer beside the dishes or the bench.
    if ((p->area == SNOW_FAIR || p->area == SHED_ROOM) && !(p->made & SAW_SNOWFAIR))
        return false;
    unsigned have = p->made / HAS_LANTERN & ((1 << TREE_LANTERNS) - 1), up = p->made / LANTERN_UP & ((1 << TREE_LANTERNS) - 1);
    if (p->made >> 31 || (p->made && !(p->made & SAW_SNOWFAIR)) || up & ~have || dishesOut(p) > FEAST_DISHES || !validFairBest(p->fairBest) || (p->fairBest && !p->made))
        return false;
    if (gripsOn(p) && !handMade(p, (gripsOn(p) - 1) * SET_PARTS + MADE_GRIPS))
        return false;
    // The three that are won, and nobody's ever handed over without a score
    static const signed char game[] = {HOOP_GAME, BELL_GAME, BALL_GAME}, enough[] = {HOOPS_TO_WIN, 90, TIN_TO_WIN};
    for (int k = 0; k < 3; k++)
        if (hasLantern(p, k) != (fairBest(p, game[k]) >= enough[k]))
            return false;
    return !(p->made & FEASTED) || (lanternsUp(p) == TREE_LANTERNS && dishesOut(p) == FEAST_DISHES);
}
int nextFair(const Save *p) { // The next thing to do, or -1
    static const int stall[] = {HOOP_STALL, BELL_POLE, SNOW_ALLEY};
    if (!(p->made & SAW_SNOWFAIR))
        return LANE_GATE;
    for (int k = 0; k < TREE_LANTERNS; k++)
        if (hasLantern(p, k) && !lanternUp(p, k))
            return GREAT_TREE;
    for (int k = 0; k < TREE_LANTERNS; k++)
        if (!hasLantern(p, k))
            return k < FISH_LANTERN ? stall[k] : p->area == SHED_ROOM ? WORK_BENCH : SHED_DOOR;
    return p->made & FEASTED ? -1 : FEAST_TABLE;
}
static void upTheLane(Game *g, int area, float x, float z, float yaw) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
static void sayAt(Game *g, int site, const char *line) {
    g->dialog = site;
    g->page = TALK;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}

// ---- Making things. Four strokes, and there's no such thing as a wrong one.
void openBench(Game *g) {
    g->page = MAKING_PAGE;
    g->fair.stroke = g->fair.rest = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
int benchJob(const Game *g) {
    return g->fair.col * BENCH_ROWS + g->fair.row;
}
static void wear(Save *p, int job) {
    int set = job / SET_PARTS, part = job % SET_PARTS;
    if (part == MADE_COAT)
        p->outfit = setCoats[set];
    if (part == MADE_HAT)
        wearFinery(p, setHats[set], true);
    if (part == MADE_GRIPS)
        p->made = (p->made & ~(3u * GRIPS_ON)) | (unsigned)(set + 1) * GRIPS_ON;
}
// Pays, makes and puts it on, all at once or not at all
const char *makeByHand(Save *p, int job) {
    const BenchJob *b = benchJobs + job;
    Save next = *p;
    if (handMade(p, job))
        return "You've made that one";
    if (p->gold < b->coins)
        return "Not enough coins yet";
    if (b->needs.count && !changeStock(&next, b->needs.item, -b->needs.count))
        return "You need something else for this";
    next.gold -= b->coins;
    if (job < HAND_MADE) {
        next.made |= (unsigned)MADE_IT << job;
        wear(&next, job);
    } else
        next.made |= (unsigned)HAS_LANTERN << (FISH_LANTERN + job - HAND_MADE);
    *p = next;
    return NULL;
}
void benchInput(Game *g, unsigned h) {
    static const char *const finished[] = {"You made that! All by yourself. And you're wearing it!", "It's a bit wonky. That's how you know it's yours", "Bobbin turns it over twice. \"Now THAT'S a stitch.\""};
    Snowfair *f = &g->fair;
    Save *p = &g->p;
    int job = benchJob(g);
    if (f->stroke) { // In the middle of something
        if (h & B) {
            f->stroke = 0;
            note(g, "Back in the basket. Nothing's been used up");
            return;
        }
        if (!(h & A) || f->rest)
            return;
        bool neat = fabsf(f->needle) < .3f;
        f->neat += neat;
        f->last = neat;
        g->sound = neat ? CHIME : UI;
        f->rest = STROKE_RESTS;
        if (f->stroke++ < STROKES)
            return;
        f->stroke = 0;
        const char *why = makeByHand(p, job);
        if (why) {
            note(g, why);
            return;
        }
        g->save = 1;
        g->sound = BELL;
        gainExperience(p, 25);
        bool all = job < HAND_MADE && wholeSet(p) == job / SET_PARTS;
        note(g, all                             ? "That's the whole set! Go for a walk, and look behind you"
                : job >= HAND_MADE              ? "It's lovely! Now hang it on the great tree"
                : job % SET_PARTS == MADE_PIECE ? "Done! Find it a place when you arrange the cottage"
                : f->neat == STROKES            ? finished[2]
                : f->neat > 1                   ? finished[0]
                                                : finished[1]);
        return;
    }
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        f->col = (f->col + BENCH_COLUMNS + !!(h & RIGHT) - !!(h & LEFT)) % BENCH_COLUMNS;
        int rows = f->col == HAND_SETS ? 3 : BENCH_ROWS;
        f->row = ((f->row < rows ? f->row : rows - 1) + rows + !!(h & DOWN) - !!(h & UP)) % rows;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (!(h & A))
        return;
    if (handMade(p, job)) {
        if (job >= HAND_MADE)
            note(g, lanternUp(p, FISH_LANTERN + job - HAND_MADE) ? "It's on the great tree" : "The great tree's waiting for this one");
        else if (job % SET_PARTS == MADE_PIECE)
            note(g, "Find it a place when you arrange the cottage");
        else {
            bool on = job % SET_PARTS == MADE_COAT    ? p->outfit == setCoats[f->col]
                      : job % SET_PARTS == MADE_HAT ? finerOn(p, HAT_PLACE) == setHats[f->col]
                                                    : gripsOn(p) == f->col + 1;
            if (!on)
                wear(p, job);
            else if (job % SET_PARTS == MADE_COAT)
                p->outfit = WAYFARER;
            else if (job % SET_PARTS == MADE_HAT)
                wearFinery(p, setHats[f->col], false);
            else
                p->made &= ~(3u * GRIPS_ON);
            g->save = 1;
            g->sound = CHIME;
            note(g, on ? "Back on its hook" : wholeSet(p) == f->col ? "The whole set! Go for a walk, and look behind you" : "Very smart");
        }
        return;
    }
    const BenchJob *b = benchJobs + job;
    if (b->needs.count && stock(p, b->needs.item) < b->needs.count) {
        char line[80];
        snprintf(line, sizeof line, "You need %d %s for this", b->needs.count, item(b->needs.item)->name);
        note(g, line);
        g->sound = UI;
        return;
    }
    if (p->gold < b->coins) {
        note(g, "Not enough coins yet. It'll wait");
        g->sound = UI;
        return;
    }
    f->stroke = 1;
    f->neat = f->last = 0;
    f->rest = STROKE_RESTS;
    f->needle = -1;
    g->notice = 0;
    g->sound = RUSTLE;
}

// ---- Three games
void openStall(Game *g, int game) {
    Snowfair *f = &g->fair;
    f->game = game + 1;
    f->shots = f->score = f->flying = f->over = 0;
    f->aim = f->power = f->best = 0;
    f->hit = 0;
    f->landed = -1;
    g->page = FAIR_GAME;
    g->dialog = game == HOOP_GAME ? HOOP_STALL : game == BELL_GAME ? BELL_POLE : SNOW_ALLEY;
    g->notice = 0;
    g->sound = CHIME;
}
static void leaveStall(Game *g) {
    g->fair.game = 0;
    g->page = PLAY;
    g->row = 0;
}
static void gameOver(Game *g) {
    static const char *const won[FAIR_GAMES] = {"Three on! That's a WIN! Quoits does a small dance and hands you the STAR LANTERN. The great tree's just over there.",
                                                "DING! The whole hill heard that. Bodge gives you the MOON LANTERN, and a very big handshake. Go and hang it on the tree!",
                                                "Clang, clang, clang, CLANG! There's a note on the last one. YOU WIN. And behind him, there's the SNOWMAN LANTERN. It's for the tree!"};
    static const char *const again[FAIR_GAMES][3] = {
        {"Three out of five on the pegs wins the star lantern. It doesn't matter which pegs. Have another go! It's free. It's always free.",
         "So close! Quoits says to watch the little arrow going up and down, and let go when it's level with a peg.", "One of them went on the goat. She's keeping it."},
        {"Thud. The bell looks down at you. Try and hit it when the marker's right at the top! Have another go, as many as you like.",
         "Bodge says don't think about the bell. Think about the marker. And mind the thumb.", "Nearly! The puck had a good look at the bell, and came back down to tell you about it."},
        {"Four out of five wins the lantern. They slide, so throw at where he's GOING to be. Have another go! There's plenty more snow.",
         "Splat. That was the back wall, and it was a very good shot at a wall.", "The tin snowmen are winning. They're trying not to smile."}};
    static const char *const more[FAIR_GAMES] = {"Another win! Quoits says you're banned. Quoits says that wasn't true. Quoits says have another go.",
                                                 "DING! Somebody down in the village shouts \"DINNER?\"", "All over the place! The tin snowmen pop up again, one at a time, looking at you sideways."};
    static const int enough[FAIR_GAMES] = {HOOPS_TO_WIN, 90, TIN_TO_WIN};
    Snowfair *f = &g->fair;
    Save *p = &g->p;
    int k = f->game - 1, score = k == BELL_GAME ? (int)(100 * f->best) : f->score, site = g->dialog;
    if (score > fairBest(p, k)) {
        int shift = k == HOOP_GAME ? 0 : k == BALL_GAME ? 4 : 8;
        p->fairBest = (p->fairBest & ~((k == BELL_GAME ? 127u : 15u) << shift)) | (unsigned)score << shift;
        g->save = 1;
    }
    leaveStall(g);
    if (score < enough[k]) {
        g->sound = UI;
        sayAt(g, site, REMARK(g->fair.line.booth[k], again[k]));
    } else if (hasLantern(p, k)) {
        g->sound = CHIME;
        sayAt(g, site, more[k]);
    } else {
        callReward(g, &p->made, (unsigned)HAS_LANTERN << k, 15, 30);
        sayAt(g, site, won[k]);
    }
}
void fairInput(Game *g, Cmd c) {
    Snowfair *f = &g->fair;
    if (c.hit & (B | START | SELECT)) {
        leaveStall(g);
        g->sound = UI;
        return;
    }
    if (f->game - 1 != BELL_GAME) {
        float push = clamp(c.x + c.turn + (c.held & RIGHT ? 1 : 0) - (c.held & LEFT ? 1 : 0), -1, 1);
        f->aim = clamp(f->aim + push * .022f, -1, 1);
    }
    if (!(c.hit & A) || f->over)
        return;
    int most = f->game - 1 == HOOP_GAME ? HOOPS : f->game - 1 == BELL_GAME ? SWINGS : SNOWBALLS;
    if (f->flying || f->shots >= most)
        return;
    f->shots++;
    f->from = f->aim;
    f->flying = f->game - 1 == HOOP_GAME ? HOOP_FLIES : f->game - 1 == BELL_GAME ? PUCK_FLIES : BALL_FLIES;
    if (f->game - 1 == BELL_GAME)
        f->hoops[0][0] = f->power;
    else if (f->game - 1 == HOOP_GAME)
        f->hoops[f->shots - 1][0] = f->aim, f->hoops[f->shots - 1][1] = f->power;
    g->sound = RUSTLE;
}
static void lands(Game *g) {
    Snowfair *f = &g->fair;
    if (f->game - 1 == HOOP_GAME) {
        float *h = f->hoops[f->shots - 1];
        f->landed = -1;
        for (int k = 0; k < HOOP_PEGS; k++)
            if (fabsf(h[0] - hoopPegs[k].x) < .25f && fabsf(h[1] - hoopPegs[k].z) < .13f)
                f->landed = k;
        if (f->landed >= 0) {
            h[0] = hoopPegs[f->landed].x, h[1] = hoopPegs[f->landed].z;
            f->score++;
        }
        g->sound = f->landed >= 0 ? CHIME : TONE_LOW;
        note(g, f->landed < 0 ? "It rolls off. It had a nice time" : "On the peg!");
    } else if (f->game - 1 == BELL_GAME) {
        float up = f->hoops[0][0];
        f->best = fmaxf(f->best, up);
        g->sound = up >= .9f ? BELL : TONE_LOW;
        note(g, up >= .9f ? "DING!" : up > .6f ? "Ooh! Nearly at the top" : "Thud. Wait till the marker's at the top");
    } else {
        int which = -1;
        for (int k = 0; k < TIN_MEN; k++)
            if (!(f->hit >> k & 1) && fabsf(tinMan(g, k).x - 2.4f * f->from) < .46f) {
                which = k; // The one in front gets it
                break;
            }
        if (which >= 0)
            f->hit |= 1u << which, f->score++;
        g->sound = which >= 0 ? CHIME : TONE_LOW;
        note(g, which >= 0 ? "CLANG!" : "Splat");
    }
}
void snowfairTick(Game *g) {
    Snowfair *f = &g->fair;
    float t = g->poseTime * DT;
    f->warm -= f->warm > 0;
    f->bite -= f->bite > 0;
    if (g->page == TALK && f->page)
        f->turning++;
    if (g->page == MAKING_PAGE && f->stroke) {
        if (f->rest)
            f->rest--;
        f->needle = sinf(t * 2.3f);
    }
    if (g->page != FAIR_GAME || !f->game)
        return;
    if (!f->flying)
        f->power = f->game - 1 == BELL_GAME ? fabsf(sinf(t * 1.9f)) : .5f - .5f * cosf(t * 1.9f);
    else if (!--f->flying)
        lands(g);
    int most = f->game - 1 == HOOP_GAME ? HOOPS : f->game - 1 == BELL_GAME ? SWINGS : SNOWBALLS;
    bool enough = f->game - 1 == BELL_GAME ? f->best >= .9f : f->game - 1 == BALL_GAME && f->score == TIN_MEN;
    if (!f->flying && (f->shots >= most || enough) && ++f->over > GAME_ENDS)
        gameOver(g);
}

// ---- One tree, one table
static const char *greatTree(Game *g) {
    static const char *const words[TREE_LANTERNS] = {"The star goes right at the top. You have to stand on Bodge, who's standing on a barrel. It's worth it.",
                                                "The moon goes on the left. It swings round to face the real one. They look at each other for a bit.",
                                                "The snowman goes near the bottom, where he can see the snacks.",
                                                "The fish goes up. Two real birds move along to make room for it.",
                                                "The owl goes up. All at once, nobody feels like shouting. It's a very calm owl.",
                                                "The dragon goes up, with the light in its tummy. Somewhere down in the village, a real one sneezes."};
    static const char *const after[] = {"Six lanterns, and a star on top. If you squint, it's a whole sky.", "The great tree hums very quietly, if you put your ear on it. It might be the wind. It's a nice tune, for a wind."};
    Save *p = &g->p;
    for (int k = 0; k < TREE_LANTERNS; k++)
        if (hasLantern(p, k) && !lanternUp(p, k)) {
            callReward(g, &p->made, (unsigned)LANTERN_UP << k, 0, 10);
            return words[k];
        }
    g->sound = CHIME;
    if (lanternsUp(p) == TREE_LANTERNS)
        return REMARK(g->fair.line.tree, after);
    return "A very big tree with six empty hooks. There's a label. \"THREE TO WIN, AND THREE TO MAKE.\" The games are by the fire, and the shed's past the pole.";
}
static int somethingToEat(const Save *p) { // Whatever you've got the most of
    int best = 0;
    for (int i = 0; i < ngoods; i++)
        if (edible(goods[i].id) && stock(p, goods[i].id) > (best ? stock(p, best) : 0))
            best = goods[i].id;
    return best;
}
const char *feastLine(int page) {
    static const char *const words[FEAST_PAGES] = {
        "Nutmeg rings the bell. Then there are lamps all the way up the lane! It's Pip. It's Bess, with a pie. It's Tor, carrying his own chair, just in case.",
        "Everybody sits where they like. There's one chair too many. Nobody moves it. Somebody might still be walking.",
        "Parsnip eats the menu. Then she eats the tablecloth, from the corner, very slowly, looking straight at Nutmeg.",
        "\"Lights OUT!\" shouts Bobbin. It goes dark all over the hill. Somebody small says \"ooh\", and nothing's even happened yet.",
        "Then the great tree lights up, all six at once. The star, the moon, the snowman, the fish, the owl and the dragon. YOU did that.",
        "It starts to snow, only just. \"Happy midwinter,\" says everybody, more or less together. It's the longest night there is, and it's the best one."};
    return words[(int)clamp(page - 1, 0, FEAST_PAGES - 1)];
}
bool feastOn(const Game *g) {
    return g->page == TALK && g->dialog == FEAST_TABLE && g->fair.page > 0;
}
bool feastNext(Game *g) {
    if (!feastOn(g))
        return false;
    g->speaking = 0;
    g->fair.turning = 0;
    if (++g->fair.page <= FEAST_PAGES) {
        snprintf(g->msg, sizeof g->msg, "%s", feastLine(g->fair.page));
        g->sound = g->fair.page == 5 ? BELL : g->fair.page == 4 ? RUSTLE : UI;
        return true;
    }
    g->fair.page = 0;
    g->page = PLAY;
    if (!(g->p.made & FEASTED)) {
        int beforeXP = g->p.xp, beforeGold = g->p.gold;
        callReward(g, &g->p.made, FEASTED, 100, 120);
        earningsNote(g, "Happy midwinter!", beforeXP, beforeGold);
    }
    return true;
}
static const char *feastTable(Game *g) {
    static const char *const down[FEAST_DISHES] = {"%s goes on the table. Nutmeg moves a candle, and stands back. \"That's one. That's already a picnic.\"",
                                                    "%s goes next to it. \"Two! Two's a tea,\" says Nutmeg.",
                                                    "%s goes in the middle. That's three. Parsnip's got her chin on the table, and she thinks nobody can see her.",
                                                    "%s goes at the far end, where Parsnip can't reach. That's four. Parsnip can reach.",
                                                    "%s goes in the very last space, and that's FIVE! \"Now it's a FEAST,\" says Nutmeg, and has to sit down for a minute."};
    char line[158];
    Save *p = &g->p;
    int n = dishesOut(p);
    if (n < FEAST_DISHES) {
        int food = somethingToEat(p);
        if (!food) {
            g->sound = UI;
            return "It's a very long table with five empty plates. Bring something to eat, anything you like, and put it down here. Vico sells sun tea in the village.";
        }
        changeStock(p, food, -1);
        snprintf(line, sizeof line, down[n], item(food)->name);
        callReward(g, &p->made, 0, 0, 10);
        p->made = (p->made & ~(7u * DISHES_OUT)) | (unsigned)(n + 1) * DISHES_OUT;
        g->save = 1;
        g->sound = CHIME;
        sayAt(g, FEAST_TABLE, line);
        return NULL;
    }
    if (lanternsUp(p) < TREE_LANTERNS) {
        g->sound = UI;
        return "Five plates, all full, and a bell to ring. Nutmeg's hand is on it. \"When there are six lanterns on that tree,\" says Nutmeg. \"Not before.\"";
    }
    g->fair.page = 1;
    g->fair.turning = 0;
    g->sound = BELL;
    return feastLine(1);
}

// ---- Who's here
static const char *nutmeg(Game *g) {
    static const char *const words[] = {"Hello! I'm Nutmeg. This is the Midwinter Fair. It stops here every year, because the snow does. It's all free. I've never understood the other sort.",
                                        "We need six lanterns for the great tree. Three to win, and three to make. Bobbin's in the shed. And there's the table. Anything you like to eat!",
                                        "We ought to have packed up weeks ago. But somebody said, \"Has the one from the cottage been yet?\" and nobody liked to go."};
    static const char *const after[] = {"What a night! I've still got gravy on my hat. Ring for supper any time you like. We'll do it all again.",
                                        "We'll stay a bit longer, I think. It's still snowing. That's the rule. I made the rule."};
    g->sound = CHIME;
    return g->p.made & FEASTED ? REMARK(g->fair.line.supper, after) : REMARK(g->fair.line.nutmeg, words);
}
static const char *bobbin(Game *g) {
    static const char *const words[] = {"Mind the pins! I'm Bobbin. If you can think of it, we can make it. If you can't think of it, we'll start with a hat.",
                                        "There are three sets on the bench: berries, bees and moths. Coat, hat, something for your handle, something for your house. Wear the lot and see!",
                                        "I don't do straight. Anybody can do straight. Do it with your own hands, and I'll be proud of it, whatever shape it is."};
    static const char *const after[] = {"TWELVE things! I haven't made twelve things, and it's my shed.", "People stop me and say \"who made that?\" and I say \"THEY did.\" I point and everything."};
    g->sound = CHIME;
    return madeCount(&g->p) == HAND_MADE ? REMARK(g->fair.line.finished, after) : REMARK(g->fair.line.bobbin, words);
}
static const char *quoits(Game *g) {
    static const char *const words[] = {"Quoits! That's me, and that's the game, and I've never found out which came first.",
                                        "Left and right to aim. The arrow goes in and out by itself. Press A when it's on a peg. That's all there is to know. I've checked.",
                                        "The goat's not a peg. People think she's a peg."};
    g->sound = CHIME;
    return REMARK(g->fair.line.quoits, words);
}
static const char *bodge(Game *g) {
    static const char *const words[] = {"I'm Bodge. I built this myself! You hit the pad, the puck goes up, and the bell goes DING. In that order, mostly.",
                                        "You don't have to be strong. You have to be on time. When the marker's right at the top, hit it. I know somebody who does it with a spoon.",
                                        "That's a bandage, yes. It's a very big hammer, and I've got a very average thumb."};
    g->sound = CHIME;
    return REMARK(g->fair.line.bodge, words);
}
static const char *parsnip(Game *g) {
    static const char *const words[] = {"\"Meh,\" says Parsnip. That's not her opinion. It's just the noise. She's got a scarf on, and she's eaten half of it.",
                                        "Parsnip gives you a hoop. She's got five. She doesn't know how it keeps happening.",
                                        "You scratch Parsnip between the horns. One back leg goes all by itself. She'd like you to know that she isn't enjoying it."};
    g->fair.bite = 120;
    g->sound = CHIME;
    return REMARK(g->fair.line.parsnip, words);
}
static const char *fairFire(Game *g) {
    static const char *const words[] = {"You hold out your hands. First they're cold, then they tingle, and then they're toast. Somebody's put potatoes round the edge.",
                                        "Pop! goes the fire, and everybody jumps, and then everybody pretends they didn't."};
    g->fair.warm = 240;
    g->sound = RUSTLE;
    if (g->p.hp < 100)
        g->p.hp = 100;
    return REMARK(g->fair.line.fire, words);
}
const char *snowfairVisit(Game *g, int site) {
    static const char *const castle[] = {"It's a snow castle, up to your chin. There's a very small flag, and a sign. \"KNOK FIRST.\"", "You knock. A bit falls off. You put it back. Nobody saw."};
    static const char *const sledges[] = {"Four sledges, all asleep. One's called FAST. One's called FASTER. One's called SORRY.", "The snow at the bottom of the lane is all lumpy. That's where people stop."};
    switch (site) {
    case LANE_GATE:
        upTheLane(g, SNOW_FAIR, 0, -18.6f, 0);
        if (!(g->p.made & SAW_SNOWFAIR)) {
            callReward(g, &g->p.made, SAW_SNOWFAIR, 0, 20);
            note(g, "It's snowing up here. And that's a fair!");
        }
        return NULL;
    case LANE_OUT:
        upTheLane(g, BACK_YARD, 3.1f, 7.6f, PI);
        return NULL;
    case SHED_DOOR:
        upTheLane(g, SHED_ROOM, 0, -3.1f, 0);
        return NULL;
    case SHED_OUT:
        upTheLane(g, SNOW_FAIR, 11.5f, 8.9f, PI);
        return NULL;
    case NUTMEG:
        return nutmeg(g);
    case BOBBIN:
        return bobbin(g);
    case QUOITS:
        return quoits(g);
    case BODGE:
        return bodge(g);
    case PARSNIP:
        return parsnip(g);
    case FAIR_FIRE:
        return fairFire(g);
    case HOOP_STALL:
    case BELL_POLE:
    case SNOW_ALLEY:
        openStall(g, site == HOOP_STALL ? HOOP_GAME : site == BELL_POLE ? BELL_GAME : BALL_GAME);
        return NULL;
    case GREAT_TREE:
        return greatTree(g);
    case FEAST_TABLE:
        return feastTable(g);
    case WORK_BENCH:
        openBench(g);
        return NULL;
    case SHED_MIRROR:
        g->page = BOOK;
        g->bookTab = OUTFITS;
        g->row = outfitRow(g->p.outfit);
        g->spin = 0;
        g->sound = UI;
        return NULL;
    case SNOW_CASTLE:
        g->sound = RUSTLE;
        return REMARK(g->fair.line.castle, castle);
    case SLEDGES:
        g->sound = RUSTLE;
        return REMARK(g->fair.line.sledges, sledges);
    }
    return NULL;
}
bool wayToTheFair(Game *g) {
    int side = sideOpen(&g->p, SIDE_MAKING) ? SIDE_MAKING : SIDE_FAIR;
    if (!sideOpen(&g->p, side))
        return false;
    followSide(g, side, false);
    return true;
}
