#include "roadtime.h"
#include "game.h"

bool ashOpen(const Save *p) {
    return (p->ember & ENTERED_EMBER) != 0;
}

bool ashDusk(const Save *p) {
    return onShift(localMinute(p), (ShiftHours){ASH_BELL, DAWN_STOVE});
}

// Play continues while the draught turns. A late arrival sees the whole
// effect in place, including the dry pipes and the light in the tower.
float ashDraw(const Save *p) {
    // The bell still marks the watch. Neither settlement can draw
    // every fire back to the tower again.
    if (!ashDusk(p) || (p->palace & FAMILY_FIRE))
        return 0;
    return clamp((p->clock - (ASH_BELL - DAWN_STOVE) * MINUTE_TICKS) / 510.f, 0, 1);
}

// The two feeds take heat straight off the high road. The crossover
// cannot give the den its extra unit until a wick is actually burning.
int ashHeat(unsigned k, int stove) {
    int west = k / FEED_LEFT & 3, east = k / FEED_RIGHT & 3;
    int cross = (k & LOW_BRIDGE) && west;
    return stove == 0 ? 6 - west - east : stove == 1 ? west - cross : east + cross;
}

unsigned ashTurn(unsigned taps, int site, int delta) {
    if (site == STOVE_TAP)
        return taps ^ LOW_BRIDGE;
    unsigned scale = site == WEST_TAP ? FEED_LEFT : FEED_RIGHT;
    return (taps & ~(3u * scale)) | (((taps / scale + (delta < 0 ? 3u : 1u)) & 3) * scale);
}

static bool denReady(unsigned k) {
    return (k & WICK_LIT) && ashHeat(k, 0) == 0 && ashHeat(k, 2) == 4;
}

bool validAshbank(const Save *p) {
    unsigned k = p->ashbank;
    if (!k)
        return p->area != ASHBANK && p->area != CINDER_CUT;
    if (!ashOpen(p) || !(k & FOUND_ASHBANK) || (k & ~(unsigned)ASHBANK_BITS))
        return false;
    if (p->area == CINDER_CUT && !(k & FOUND_CUT))
        return false;
    if ((k & MET_SENNET) && !(k & FOUND_CUT))
        return false;
    if ((k & (FEEDS | WICK_LIT | TRIED_ROAD | MAIL_THROUGH)) && !(k & MET_SENNET))
        return false;
    if ((k & MAIL_THROUGH) == MAIL_THROUGH)
        return false;
    if ((k & COURAGE_COVER) && !denReady(k))
        return false;
    if ((k & COURAGE_ROAD) && !(k & TRIED_ROAD))
        return false;
    if ((k & CLEAN_RUN) && !(k & COURAGE_ROAD))
        return false;
    if ((k & BASKET_READY) && !(k & MAIL_THROUGH))
        return false;
    unsigned need = BASKET_READY | OVEN_COLD | MET_WINNOW;
    if ((k & BREAD_RISEN) && ((k & need) != need || !(k & (SOOT_RING | READ_CROWN))))
        return false;
    if ((k & (BAKER_RING | ONDRA_RING | FIRST_CRUST)) && !(k & BREAD_RISEN))
        return false;
    return !(k & FIRST_CRUST) || (k & MET_LINT);
}

static const Chapter bread[] = {
    {1,
     {0, WHITE_ARCH, "The white arch"},
     "A baker has sent me a loaf no bigger than a coin. There's a lark cut into the crust.",
     "In Emberfall, look beside the waybell for an arch of white stone."},
    {1,
     {0, WINNOW, "A brick in a towel"},
     "The chimneys of Ashbank all lean the same way. There's a black tower beyond them.",
     "Look left for Winnow by a striped awning. Wait on the bench to see the evening bell."},
    {1,
     {0, BREAD_OVEN, "The lark oven"},
     "Winnow gets one hot brick a day. She gives it to Lint. The brick in the bottom of the oven "
     "is cold.",
     "Look in the oven, uphill of Winnow. Try the door with the little brass bird."},
    {1,
     {0, SOOT_PIPE, "A ring of soot"},
     "The heat isn't going out into the street. It's going back up the pipe.",
     "Look at the sill across the street or read the Queen's measure on the upper square."},
    {1,
     {0, ASH_ROAD, "Where the pipes go"},
     "The Queen saved Ashbank by joining all the fires. Now the pipe takes back even the heat that "
     "nobody uses.",
     "Take the road beyond the bakery to the Cinder Cut. You can stay under cover the whole way."},
    {1,
     {0, SENNET, "The post is late"},
     "There's a ridge post under a bit of canvas. A brass head in the ash is turning at the sound "
     "of the bell.",
     "Talk to Sennet in the cutting, just up the road. He knows two ways through."},
    {1,
     {0, WEST_TAP, "Six coals"},
     "Turnspit follows heat. We can draw him off the road with the taps under the gallery, or "
     "stand with Sennet.",
     "Even the heat out. Set both feeds to two, with the crossover shut. Or take the red gate on "
     "the right."},
    {1,
     {0, STOVE_TAP, "Leave the road cold"},
     "The wicks are alight. Keep two measures there. Turnspit needs four in the den. There's one "
     "more pipe.",
     "Set both feeds to three, then open the brass crossover. Walk to the far end to whistle."},
    {1,
     {0, STOVE_TAP, "Whistle him home"},
     "The rock has gone cold. Something underneath the gallery just yawned.",
     "Use the brass crossover again. Send the whistle down the warm pipe."},
    {1,
     {0, SENNET, "A heavy parcel"},
     "The mail's safe. Sennet is waving me over. I can hear the sound of a spoon on a bowl.",
     "Meet Sennet under the canvas. Ask what's in the post for Winnow."},
    {1,
     {0, BREAD_OVEN, "Nothing taken"},
     "A return bend. There must be somewhere to put it where nobody else will go cold.",
     "At Winnow's oven in Ashbank, find the pipe that would otherwise lose its heat."},
    {0,
     {0, -1, "One loaf for the road"},
     "We led Turnspit home through the warm ash. Winnow bakes on the heat that used to go into the "
     "snow.",
     "Visit Lint. Fit or remove a copper ring on the bender, by the striped awning. Winnow always "
     "has a hot heel."},
    {0,
     {0, -1, "One loaf for the road"},
     "Sennet brought the post through while I held the ridge. Winnow gets two loaves out of a pipe "
     "nobody wanted.",
     "Try the ring bender by the striped awning. Visit Lint, Winnow and Ondra in Emberfall."}};

const Chapter *ashChapter(const Save *p) {
    unsigned k = p->ashbank;
    // Following the pipes first is a real route. Do not point someone
    // already at the cutting back down the hill for a conversation.
    if ((k & FOUND_CUT) && !(k & BASKET_READY)) {
        if (!(k & MET_SENNET))
            return bread + 5;
        if (k & MAIL_THROUGH)
            return bread + 9;
        return bread + (!(k & WICK_LIT) ? 6 : denReady(k) ? 8 : 7);
    }
    return bread + (!(k & FOUND_ASHBANK)              ? 0
                    : !(k & MET_WINNOW)               ? 1
                    : !(k & OVEN_COLD)                ? 2
                    : !(k & (SOOT_RING | READ_CROWN)) ? 3
                    : !(k & FOUND_CUT)                ? 4
                    : !(k & BREAD_RISEN)              ? 10
                    : k & COURAGE_COVER               ? 11
                                                      : 12);
}

const Task *ashTask(const Save *p, int quest) {
    if (quest != Q_ASHBANK || !ashOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &ashChapter(p)->task;
    int area = sites[t->site].area;
    if (p->area != area)
        return roadTo(p->area, area);
    // On the walk through the gallery, lead to the next physical tap.
    unsigned k = p->ashbank;
    if ((t->site == WEST_TAP || t->site == STOVE_TAP) && !denReady(k)) {
        static const Task taps[] = {{0, WEST_TAP, "First feed / Wicks"},
                                    {0, EAST_TAP, "Second feed / Den"},
                                    {0, STOVE_TAP, "The brass crossover"}};
        int target = k & WICK_LIT ? 3 : 2;
        return taps + ((int)(k / FEED_LEFT & 3) != target    ? 0
                       : (int)(k / FEED_RIGHT & 3) != target ? 1
                                                             : 2);
    }
    return t;
}

const char *ashHint(const Save *p, int quest) {
    return quest == Q_ASHBANK && ashOpen(p) ? ashChapter(p)->hint : NULL;
}

static void noteAsh(Game *g, unsigned bit, int xp) {
    if (g->p.ashbank & bit)
        return;
    g->p.ashbank |= bit;
    gainExperience(&g->p, xp);
    g->save = 1;
}

bool ovenRing(const Save *p, int weapon) {
    return (p->ashbank & BAKER_RING) && (weapon == SWORD || weapon == MAUL);
}

const char *ashAsk(Game *g, int site) {
    unsigned k = g->p.ashbank;
    if (site == ONDRA && (k & BREAD_RISEN) && !(k & ONDRA_RING) && (g->p.ember & MET_ONDRA)) {
        noteAsh(g, ONDRA_RING, 0);
        return k & BAKER_RING ? "I used to bend those round oven handles. Feel the give in it? "
                                "It'll hold a blow for you. Mind the weight on the way back."
                              : "A lark on the paper. That's Winnow's hand. Know what she uses to "
                                "turn the rings? My very first pair of tongs.";
    }
    return NULL;
}

void ashPage(Game *g, int mode) {
    Bakehouse *b = &g->bake;
    g->page = ASH_PAGE;
    b->mode = mode;
    b->row = b->age = b->card = 0;
    if (mode == ASH_HOLD)
        b->dog.draw = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}

static void closeOven(Game *g) {
    g->bake = (Bakehouse){0};
    g->page = PLAY;
    g->sound = UI;
}

void ashCross(Game *g, bool fight) {
    if (g->p.ashbank & MAIL_THROUGH) {
        ashPage(g, ASH_RETURN);
    } else {
        noteAsh(g, fight ? COURAGE_ROAD : COURAGE_COVER, 70);
        if (fight && !g->bake.dog.scorch)
            noteAsh(g, CLEAN_RUN, 0);
        ashPage(g, ASH_WON);
    }
    g->sound = TRUE_NOTE;
}

const char *ashVisit(Game *g, int i) {
    Save *p = &g->p;
    if (!ashOpen(p) || i < WHITE_ARCH || i > ASH_WATCH || p->area != sites[i].area)
        return NULL;
    unsigned k = p->ashbank;
    g->bake = (Bakehouse){.site = i};
    switch (i) {
    case WHITE_ARCH:
        enter(g, ASHBANK, 0, -10.44f);
        if (!k) {
            noteAsh(g, FOUND_ASHBANK, 0);
            leadQuest(g, Q_ASHBANK);
            note(g, "Ashbank   /   Look where the chimneys point.");
        }
        break;
    case ASH_OUT:
        enter(g, EMBERFALL, -9.18f, -14.18f);
        break;
    case ASH_ROAD:
        noteAsh(g, FOUND_CUT, 0);
        enter(g, CINDER_CUT, 0, -10.39f);
        note(g, "Gallery to the left   /   Danger on the right");
        break;
    case CUT_OUT:
        enter(g, ASHBANK, 0, 10.31f);
        g->face = p->yaw = PI;
        break;
    case ASH_WATCH:
        if ((k & (STOOD_WATCH | BREAD_RISEN)) == (STOOD_WATCH | BREAD_RISEN))
            return "A square of warm light falls across the seat. It stays when the other "
                   "windows go dark.";
        if (k & STOOD_WATCH)
            return "The bell goes at six every evening. First the streets go dark. Then, one by "
                   "one, every window in the palace lights up.";
        ashPage(g, ASH_WAIT);
        break;
    case WINNOW:
        noteAsh(g, MET_WINNOW, 5);
        if (k & BREAD_RISEN) {
            if (p->hp < 100) {
                p->hp = 100;
                g->sound = CHIME;
                g->save = 1;
                return "Take the heel while it's warm. No charge. Put your hand here a moment. Can "
                       "you feel it rising?   /   Health full";
            }
            return "Two hot loaves. One goes up with the post. The other I put out here, with the "
                   "bread knife. Nobody has to ask.";
        }
        if (k & BASKET_READY)
            return "A return bend! Look for a pipe that doesn't feed another house. I'd like to "
                   "bake again. Not at someone else's expense.";
        if (!(k & MET_WINNOW))
            return "I wrapped the last brick in a towel. Lint's hands were like little stones. The "
                   "dough can wait. Have a look in my oven.";
        return "Look at the sill across the way. Then follow the pipes up the road. I've been "
               "expecting a parcel for eleven days.";
    case LINT:
        noteAsh(g, MET_LINT, 0);
        if (k & BREAD_RISEN) {
            if (k & FIRST_CRUST)
                return "I've learnt to tell when they're done. Thump the bottom of one. If it "
                       "sounds like a knock at the door, it's ready.";
            noteAsh(g, FIRST_CRUST, 0);
            return "We did a whole morning. There were larks everywhere. I left the window open a "
                   "crack. Did Winnow tell you why?";
        }
        return ashDusk(p) ? "She folds the towel twice on the red side. By morning you can see the "
                            "shape of my fingers in the flour."
                          : "When the bell goes I count the windows. I think there's one of them "
                            "for every street in Ashbank.";
    case TOWER_PLATE:
        noteAsh(g, READ_CROWN, 0);
        if (p->palace & FAMILY_FIRE)
            return p->palace & STREET_FIRES
                       ? "The last line of Veska's order has a strip of copper over it. "
                         "Three street names. Three places to go for a key."
                       : "Veska's old order. Someone has hung a slate beside it with two hooks "
                         "for the names on watch. They change at the bell.";
        return "By Queen Veska, Keeper of the Last Fire. Twenty-seven winters since the vents fell "
               "and we joined the hearths. Every pipe returns to me.";
    case SOOT_PIPE:
        noteAsh(g, SOOT_RING, 0);
        if (p->palace & FAMILY_FIRE)
            return "A black ring inside the flue, where the frost used to stop. "
                   "I can lay my palm against any of the pipes now. All warm.";
        return "A ring of soot INSIDE the flue. There's frost on every pipe but one. A little "
               "drain runs hot right out into the snow.";
    case BREAD_OVEN:
        if (k & BREAD_RISEN)
            return "The brass lark on the door is warm. Below it two small handprints have "
                   "appeared in the flour.";
        noteAsh(g, OVEN_COLD, 5);
        if (!(k & MET_WINNOW))
            return "A brick missing from the floor of the oven. Somebody has left a towel here. "
                   "Ask the baker.";
        if (!(k & (SOOT_RING | READ_CROWN)))
            return "Three pipes. One hums all the way up the hill. Read the brass plate, or have a "
                   "look at the soot across the street.";
        if (!(k & BASKET_READY))
            return "The oven wants a bend in the last pipe. Follow it uphill to the Cinder Cut. "
                   "The post comes over that ridge.";
        ashPage(g, ASH_OVEN);
        break;
    case COPPER_JIG:
        if (!(k & BREAD_RISEN))
            return "Three punches and an empty reel. The copper for the bakery is overdue.";
        ashPage(g, ASH_MIX);
        break;
    case SENNET:
        noteAsh(g, MET_SENNET, 5);
        if (k & BASKET_READY)
            return k & COURAGE_ROAD ? "The three catches are off. He trots beside me quite gently "
                                      "now. He likes to carry the bag."
                                    : "He goes straight to his bed when I whistle. On the way back "
                                      "I stop for him, and we walk home together.";
        if (k & MAIL_THROUGH) {
            noteAsh(g, BASKET_READY, 0);
            return "A copper bend for Winnow. There's a length left for her ring bender. My mother "
                   "sent it up. She can't read, but she knew the bird.";
        }
        ashPage(g, ASH_POST);
        break;
    case DOG_GATE:
        if (!(k & MET_SENNET))
            return "A brass dog as long as the post cart. A courier is waving from the canvas "
                   "shelter. Better ask him first.";
        ashPage(g, ASH_LESSON);
        break;
    case WEST_TAP:
    case EAST_TAP:
    case STOVE_TAP:
        if (!(k & MET_SENNET))
            return "Hot to the touch. Ask the post runner under the canvas before you turn it.";
        if (k & MAIL_THROUGH)
            return k & COURAGE_COVER
                       ? "Two to the wicks and four to the den. A brass ear comes up every time "
                         "you go past."
                       : "The post road's open. Warm air rattles the tin cups on the line.";
        g->bake.preview = k & FEEDS;
        ashPage(g, ASH_LEVER);
        break;
    }
    return NULL;
}

static void keepFeed(Game *g) {
    Save *p = &g->p;
    Bakehouse *b = &g->bake;
    unsigned k = p->ashbank;
    if (b->site == STOVE_TAP && denReady(k) && b->preview == (k & FEEDS)) {
        ashCross(g, false);
        return;
    }
    if ((k & FEEDS) != b->preview) {
        p->ashbank = (k & ~(unsigned)FEEDS) | b->preview;
        g->save = 1;
    }
    closeOven(g);
    unsigned n = p->ashbank;
    if (!(k & WICK_LIT) && ashHeat(n, 0) == 2 && ashHeat(n, 1) == 2) {
        noteAsh(g, WICK_LIT, 0);
        g->sound = TRUE_NOTE;
        note(g, "All alight! Now leave the road cold.");
    } else if (denReady(n)) {
        note(g, "Whistle at the brass crossover.");
        g->sound = CHIME;
    } else
        note(g, k & WICK_LIT ? "Keep two at the wicks. Four to the den."
                             : "Six measures. Two in each pipe.");
}

void ashInput(Game *g, Cmd c) {
    Bakehouse *b = &g->bake;
    Save *p = &g->p;
    unsigned h = c.hit;
    if (b->mode == ASH_RUN) {
        turnInput(g, c);
        return;
    }
    if (b->age < 36000)
        ++b->age;
    if (h & B) {
        closeOven(g);
        return;
    }
    if ((h & Y) && (b->mode == ASH_LESSON || b->mode == ASH_HOLD || b->mode == ASH_LEVER)) {
        b->card = !b->card;
        g->sound = UI;
        return;
    }
    if ((h & (LEFT | RIGHT | UP | DOWN)) && (b->mode == ASH_OVEN || b->mode == ASH_LEVER)) {
        int delta = h & (LEFT | UP) ? -1 : 1;
        if (b->mode == ASH_OVEN) {
            b->row = (b->row + delta + 3) % 3;
            b->card = 0;
        } else
            b->preview = ashTurn(b->preview, b->site, delta);
        g->sound = UI;
        return;
    }
    if (b->mode == ASH_HOLD && (h & START))
        h = A;
    if (!(h & A))
        return;
    switch (b->mode) {
    case ASH_LESSON:
    case ASH_LOST:
        if (!(p->ashbank & MAIL_THROUGH))
            noteAsh(g, TRIED_ROAD, 0);
        turnBegin(g);
        return;
    case ASH_HOLD:
        ashPage(g, ASH_RUN);
        return;
    case ASH_WAIT:
        // Once per traveler. Stand at the bench just before the bell,
        // without freezing either the player or the camera.
        passTime(p,
                 ((ASH_BELL - DAWN_STOVE) * MINUTE_TICKS - 90 - p->clock + DAY_TICKS) % DAY_TICKS);
        noteAsh(g, STOOD_WATCH, 0);
        closeOven(g);
        // See the handover on the left of the traveler, and all ten
        // windows above the ridge on the right. Both sticks stay live.
        g->p.yaw = g->face = atan2f(-1.39f - p->x, 9.5f - p->z);
        g->pitch = -.103f;
        note(g, "Keep an eye on the tower.");
        return;
    case ASH_MIX:
        ashPage(g, ASH_POLISH);
        return;
    case ASH_POLISH:
        p->ashbank ^= BAKER_RING;
        g->save = 1;
        closeOven(g);
        note(g, p->ashbank & BAKER_RING ? "Copper ring on. A longer catch."
                                        : "Ring put away. Quick recovery.");
        g->sound = CHIME;
        return;
    case ASH_LEVER:
        keepFeed(g);
        return;
    case ASH_OVEN:
        if (b->row != 2) {
            b->card = 1;
            g->sound = WOOD_LOW;
            return;
        }
        noteAsh(g, BREAD_RISEN, 55);
        ashPage(g, ASH_LOAF);
        g->sound = TRUE_NOTE;
        return;
    default:
        closeOven(g);
    }
}
