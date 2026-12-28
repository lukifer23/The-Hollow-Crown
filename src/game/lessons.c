#include "game.h"
#include "level.h"

// Names are on the paper boats. The cart holds two of them. A boat
// never replaces a mark on a weapon, or changes the spare roll.
_Static_assert(SKILL_COUNT == 6 && CRAFT == 5, "Keep the six lesson bits stable");
const CartLesson cartLessons[SKILL_COUNT] = {
    [BLADES] = {"Draw cut", "Talla", "Silk Edge",
        "Cut through one thorn hedge.", "Cut back early during the sweep."},
    [ARCHERY] = {"Bell shot", "Yara", "String Singer",
        "Drop a roof over a gap.", "Ring from any lane to answer the oar."},
    [SORCERY] = {"Cold pane", "Una", "Window Witch",
        "Freeze a ford to cross it.", "Catch the oar in ice for a longer reply."},
    [DEFENSE] = {"Set the post", "Orla", "Gatepost",
        "Brace through a gust.", "Set a prop under the heavy blow."},
    [EXPLORING] = {"Hare path", "Len", "Hedge Reader",
        "Cross straight to the far lane.", "Slip across two lanes at once."},
    [CRAFT] = {"Linchpin", "Pip", "Copper Thumb",
        "Mend a broken plank.", "Pin the shield down after a missed sweep."}
};

// The first mistake never takes away a right answer. Re-open a lesson
// to run it from the beginning. These are different jobs on the real walk.
static const CartExample school[SKILL_COUNT][2] = {
    [BLADES] = {
        {"The cart has stopped. A thorn catches a scarf. Where do you cut?",
         {"At the knot", "At the thorn", "At the collar"}, "Leave a good length between blade and collar.", 1},
        {"The thorn bends. The cloth pulls tight.",
         {"Draw across", "Push at it", "Let it wind"}, "Draw along the edge to part the threads.", 0}},
    [ARCHERY] = {
        {"A bell hangs over the water. The clapper is missing.",
         {"Hit the hook", "Cut the rope", "Tap the lip"}, "It's the wide rim that sings.", 2},
        {"Now the bell is swinging. When do you loose?",
         {"As it falls", "As it turns", "At the bottom"}, "It stops for a moment at each end.", 1}},
    [SORCERY] = {
        {"A window leaks. You have one breath of cold.",
         {"Find the drip", "Chill the room", "Ice the latch"}, "Frost needs water to take hold.", 0},
        {"The drip hardens. The window must still open.",
         {"Seal the sash", "Cool the lock", "Keep ice high"}, "Stay clear of moving parts.", 2}},
    [DEFENSE] = {
        {"The sluice wants to fall before the boat is through.",
         {"Lift the boat", "Prop the gate", "Plug the river"}, "Take the weight where it falls.", 1},
        {"The post creaks under the gate. Where is the safest place?",
         {"Under the bow", "On the post", "By the wall"}, "Stand clear in case the wood gives.", 2}},
    [EXPLORING] = {
        {"Four prints go under a fence. There's a long gap.",
         {"Look beyond", "Dig down", "Wait for rain"}, "A hare can jump a good way.", 0},
        {"There's fur on the far post. Can a cart follow?",
         {"Jump it too", "Find the gate", "Chase the hare"}, "A wheel needs ground all the way.", 1}},
    [CRAFT] = {
        {"A wheel rattles. There's one bent pin in the box.",
         {"Bend the axle", "Oil the wheel", "Tap it flat"}, "Straighten the pin first.", 2},
        {"The straight pin slips back out on every bump.",
         {"Spread the tip", "File it thin", "Grease it"}, "Make it too wide to slide back.", 0}}
};
const CartExample *cartExample(int skill, int step) {
    return &school[skill][step];
}

bool riderTaught(const Save *p, int skill) {
    return (unsigned)skill < SKILL_COUNT && (p->convoy & (PAPER_TRY << skill));
}

// A permanent accomplishment is as good as a demonstration. No test
// here can depend on a borrowed weapon, a chosen title or today's kit.
const char *learnFrom(const Save *p, int skill) {
    if ((unsigned)skill >= SKILL_COUNT)
        return NULL;
    if (rank(p, skill) >= 3)
        return "Rank three or higher";
    if (travelerLevel(p) >= LAST_POWER_LEVEL && rank(p, skill) >= 2)
        return "Rank two and level nine";
    if (skill == DEFENSE && (p->trials & (CLEAN_MARK * 7u)))
        return "A clean bout at Owlhold";
    if (skill == EXPLORING && (p->trials & (BRIDGE_MARK << 2)))
        return "Two ends over the last bridge";
    if (skill == CRAFT && (p->hammer & MEND_HAMMER))
        return "A repair at the hammer";
    if (skill == SORCERY && handLearned(p->school, ICE_HAND) &&
        handLearned(p->school, BRIGHT_HAND) && handLearned(p->school, GREEN_HAND))
        return "All three hands";
    return riderTaught(p, skill) ? "Both paper trials" : NULL;
}
bool trainedFor(const Save *p, int skill) {
    return learnFrom(p, skill) != NULL;
}
int watchSkill(const Save *p, int n) {
    for (int i = 0; i < SKILL_COUNT; ++i)
        if ((p->convoy & (CART_SKILL << i)) && !n--)
            return i;
    return -1;
}
int watchTrust(const Save *p) {
    if (p->convoy & DRIVER_CUP)
        return 3;
    if (watchStop(p->convoy) == WATCH_LEGS || (p->trials & HALL_SIGNED) ||
        wardenRank(p) >= ROAD_WARDEN)
        return 2;
    for (int i = 0; i < SKILL_COUNT; ++i)
        if (trainedFor(p, i))
            return 1;
    return 0;
}
int distinction(const Save *p) {
    return (p->convoy / WORN_TITLE) & 7;
}
const char *watchTitle(const Save *p, int title) {
    if (!title)
        return "No title";
    if (title == DRIVER_TITLE)
        return watchTrust(p) >= 2 ? "Keeper of the Cup" : NULL;
    if (title < 1 || title > SKILL_COUNT || !trainedFor(p, title - 1))
        return NULL;
    return cartLessons[title - 1].title;
}

void openNotebook(Game *g, int skill) {
    bool portrait = g->page == PORTRAIT_PAGE;
    g->escort = (Escort){.mode = CART_LEAVES, .skill = skill, .portrait = portrait,
                         .leg = portrait ? 0 : g->escort.leg, .choice = 2};
    g->page = ESCORT_PAGE;
    g->sound = RUSTLE;
}
static void chooseSkill(Game *g) {
    Save *p = &g->p;
    int skill = g->escort.skill;
    unsigned bit = CART_SKILL << skill;
    if (!trainedFor(p, skill))
        cartNote(g, CART_FIRST_TRY);
    else if (!(p->convoy & bit) && watchSkill(p, 1) != -1)
        cartNote(g, CART_FULL);
    else {
        p->convoy ^= bit;
        g->save = 1;
        g->sound = RUSTLE;
        cartNote(g, (p->convoy & bit) ? CART_SET : CART_UNSET);
    }
}
static void study(Game *g) {
    Escort *e = &g->escort;
    if (e->choice != cartExample(e->skill, e->exercise)->answer) {
        cartNote(g, CART_RETRY);
        return;
    }
    e->message = CART_OK;
    e->blink = 0;
    g->sound = CHIME;
    if (!e->exercise) {
        e->choice = 1;
        e->exercise = 1;
        return;
    }
    unsigned mark = PAPER_TRY << e->skill;
    if (!(g->p.convoy & mark)) {
        g->p.convoy |= mark;
        g->save = 1;
    }
    e->mode = CART_LEARNED;
}
void lessonInput(Game *g, unsigned h) {
    Escort *e = &g->escort;
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (h & (B | START | SELECT)) {
        if (e->mode != CART_LEAVES) {
            e->mode = CART_LEAVES;
            e->message = CART_OK;
        } else if (e->portrait)
            g->page = PORTRAIT_PAGE;
        else {
            e->mode = CART_BOARD;
            e->choice = 2;
        }
        return;
    }
    if (e->mode == CART_LEAVES) {
        e->message = CART_OK;
        if (d)
            e->skill = (e->skill + d + SKILL_COUNT) % SKILL_COUNT;
        else if (h == X)
            chooseSkill(g);
        else if (h == Y) {
            e->mode = CART_NAMES;
            e->title = distinction(&g->p);
        } else if (h == A) {
            e->choice = 1;
            e->exercise = 0;
            e->mode = CART_LESSON;
        }
    } else if (e->mode == CART_LESSON) {
        if (d)
            e->choice = (e->choice + d + 3) % 3;
        else if (h == A)
            study(g);
    } else if (e->mode == CART_LEARNED) {
        if (h == A || h == X) {
            e->mode = CART_LEAVES;
            if (h == X && !(g->p.convoy & (CART_SKILL << e->skill)))
                chooseSkill(g);
        }
    } else if (e->mode == CART_NAMES) {
        if (d) {
            do {
                e->title = (e->title + DRIVER_TITLE + 1 + d) % (DRIVER_TITLE + 1);
            } while (!watchTitle(&g->p, e->title));
        } else if (h == A) {
            if (e->title != distinction(&g->p)) {
                g->p.convoy = (g->p.convoy % WORN_TITLE) | (e->title * WORN_TITLE);
                g->save = 1;
                g->sound = CHIME;
            }
            e->mode = CART_LEAVES;
            cartNote(g, CART_NAME);
        }
    }
}
