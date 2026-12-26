#include "conversations.h"
#include "memories.h"

// Tea is where two schedules overlap, even if a passing conversation
// delayed one of them. Neither the clock alone nor the caption is enough.
bool coastalTea(const Game *g) {
    return g->p.area == FIELD && g->folk[actorIndex(BESS)].activity == SERVE_TEA &&
           g->folk[actorIndex(KIT)].activity == SERVE_TEA;
}
bool canTakeTea(const Game *g) {
    return g->page == TALK && !g->stories.mode && (g->dialog == BESS || g->dialog == KIT) &&
           coastalTea(g);
}

enum { POUR, QUESTION, REPLY, SECOND, PATTERN, GIFT, LAST_SIP };

bool teaChoice(const Game *g) {
    return g->stories.mode == SALT_TEA && g->stories.course == PATTERN;
}

static const char *line(Game *g) {
    const Save *p = &g->p;
    bool light = p->lamps >= LOFT_LIT;
    bool letter = knowsTheShoes(p);
    bool old = g->stories.returningGuest;
    switch (g->stories.course) {
    case POUR:
        g->dialog = KIT;
        if (old)
            return "Round again? Give me your cup. Bess, you had two stars and I had one. Mine had "
                   "a chip. Where did it go?";
        return "Here. A cup of tea and a little piece of sky. Tip it just so. You ought to get a "
               "cloud.";
    case QUESTION:
        g->dialog = BESS;
        if (old)
            return "I gave it to the birds. They take a bath in it most mornings. A very short "
                   "bath.";
        if (letter)
            return "When I was small, my father used to let me drink the last mouthful. His cup "
                   "had a ship on the bottom.";
        return light ? "Any old fool can look at the sky. We used to look down at the light on the "
                       "steps and count the people coming home."
                     : "In the dark we put a drop of lamp oil out on the water. My father could "
                       "tell tomorrow's weather by the way it spread.";
    case REPLY:
        g->dialog = KIT;
        if (old)
            return "Well, they can wash their own dishes from now on.";
        if (letter)
            return "A ship? I thought it was the one with the shoes tied together.";
        return light ? "We used to jump from one pool of light to the next, didn't we? One jump "
                       "for each step. I never made the last one."
                     : "You could've asked my mother. If she took the washing out we knew it was "
                       "going to pour.";
    case SECOND:
        g->dialog = BESS;
        if (old)
            return "I can change the pictures on yours. The old paint comes away in hot water. "
                   "Leave it as it is, or have another go.";
        if (letter)
            return "He painted the shoes on after he came to fetch me. When the tea ran out, there "
                   "they were. Two shoes walking home.";
        return light ? "You did once. I remember. I kept my hand behind your back the whole way "
                       "and you never even touched it."
                     : "That's true. Very reliable woman, your mother. I always brought the lamps "
                       "in when I saw her with a basket.";
    case PATTERN:
        g->dialog = KIT;
        return "Two cups for your shelf. What shall we paint?";
    case GIFT:
        g->dialog = BESS;
        return p->teaSet == CUP_SUN
                   ? "A sun on each. You can set a pair of mornings on the table."
                   : "Kit, I think that star's got an extra point. Leave it. I like it.";
    default:
        g->dialog = KIT;
        return "Mind who you invite. Bess says a pinch of salt in your tea is lucky. She means a "
               "handful.";
    }
}

void teaInput(Game *g, unsigned h) {
    if (h & B) {
        g->page = PLAY;
        g->stories.mode = 0;
        return;
    }
    if (g->stories.mode != SALT_TEA) {
        if (!coastalTea(g))
            return;
        g->page = TALK;
        g->stories.mode = SALT_TEA;
        g->stories.course = POUR;
        g->stories.returningGuest = g->p.teaSet != 0;
        g->stories.stamp = g->p.teaSet ? g->p.teaSet : CUP_SUN;
        g->notice = 0;
    } else {
        if (teaChoice(g) && (h & (LEFT | RIGHT | UP | DOWN))) {
            g->stories.stamp = g->stories.stamp == CUP_SUN ? CUP_STARS : CUP_SUN;
            g->sound = RUSTLE;
            return;
        }
        if (!(h & A))
            return;
        if (g->stories.course == LAST_SIP) {
            g->stories.mode = 0;
            g->page = PLAY;
            return;
        }
        if (teaChoice(g) && g->p.teaSet != g->stories.stamp) {
            g->p.teaSet = g->stories.stamp;
            g->save = 1;
        }
        g->stories.course++;
    }
    const char *text = line(g);
    introduce(g, g->dialog);
    snprintf(g->msg, sizeof g->msg, "%s", text);
    g->speaking = 0;
    g->sound = g->stories.course == GIFT ? CHIME : UI;
}
void gatherForTea(Game *g) {
    if (g->p.area==FIELD && !coastalTea(g)) {
        int noon = (12 * 60 + 40 - 360) * MINUTE_TICKS;
        int wait = (noon + DAY_TICKS - g->p.clock) % DAY_TICKS;
        passTime(&g->p, wait);
        updateNeighbors(g, true);
        placeWildlife(g);
        walkHart(g, true);
        tendFlock(g, true);
        g->target = nearest(g);
        updateCamera(g, true);
        g->save = 1;
        g->page = PLAY;
        note(g, "Tea by the lantern loft");
    }
}
void waitForTea(Game *g) {
    if (g->page != WAYSIDE || g->inspected != LAMP_LOFT || g->p.area != FIELD)
        return;
    gatherForTea(g);
    teaInput(g, Y);
}
