#include "game.h"

bool audienceOpen(const Save *p) {
    return chosenRepair(p) != NO_WHEEL;
}
enum {
    UP_WIRE,
    READ_LETTER,
    CHOOSE_WALK,
    AT_VESKA,
    WAITING_NAME,
    FIND_BRICK,
    THROUGH_NIGHT,
    ASK_MALKA,
    KEY_GIVEN,
    KEY_WATCHED
};
static const Chapter audience[] = {
    {1,
     {0, RELAY_STEPS, "A letter on a wire"},
     "Someone has sent a letter down the hill. The wax is still hot.",
     "In the First Furnace, take the steps to the right of the east wheel."},
    {1,
     {0, RED_WRIT, "The red seal"},
     "The Queen has asked to see me. There is a copy of her order under the letter.",
     "Read the letter on the left. I can send it back unopened or go up to meet her."},
    {1,
     {0, WALK_LIFT, "The high walk"},
     "Veska is on the high walk. I can meet her or send back the seal from the relay room.",
     "Take the lift at the far end. Or return the letter. I can test the relay first."},
    {1,
     {0, VESKA, "Keeper of the Last Fire"},
     "A woman in a black coat is waiting above the ropes. She has one glove on.",
     "Follow the line of brass to the Queen. I can go back down if I want."},
    {1,
     {0, VESKA, "Whose house?"},
     "Veska has given the rope loft a fire. She wants the name of a house to take it from.",
     "I can refuse, use a pair from the Abbey, or ask to try her order in the relay room."},
    {1,
     {0, STORED_BRICK, "Warm through a bell"},
     "When the tower calls, the fire goes back. But a brick stays warm. Winnow knew.",
     "In the relay room, feel the bricks on the right. Look for a room that can wait."},
    {1,
     {0, WATCH_TEST, "The fourth bell"},
     "I have four bells to keep three houses warm. At the last bell the tower takes both fires.",
     "Try the bench. Save a brick on the second bell. L takes back a pull. Y gives a hint."},
    {1,
     {0, MALKA, "Two hands"},
     "I kept all three houses warm through the shutoff. Who else can run the line?",
     "Go back to the engineer by the iron stair in the First Furnace. Show her the test."},
    {0,
     {0, -1, "Malka at the wheel"},
     "Malka gave the street her key. The people who live above the pipes will take a watch.",
     "Go back to the key board in the relay room. Look for a key with a hole in its bow."},
    {0,
     {0, -1, "A witness at the tower"},
     "Malka kept her key. She will stay at the tower and have a second hand witness each turn.",
     "Go back to the relay room. Look for two names beside the key."}};
const Chapter *audienceChapter(const Save *p) {
    unsigned k = p->audience;
    if (!(k & INTO_RELAY))
        return audience + UP_WIRE;
    if (k & OATH_MADE)
        return audience + (k & ON_THE_STREET ? KEY_GIVEN : KEY_WATCHED);
    if (!veskaAnswer(k)) {
        if (k & LIT_LOFT)
            return audience + WAITING_NAME;
        if (p->area == HIGH_WALK || (k & MET_VESKA))
            return audience + AT_VESKA;
        return audience + (k & READ_WRIT ? CHOOSE_WALK : READ_LETTER);
    }
    if (!(k & TRIED_BRICK))
        return audience + FIND_BRICK;
    return audience + (relayMove(k) < 4 ? THROUGH_NIGHT : ASK_MALKA);
}
const Task *audienceTask(const Save *p, int q) {
    if (q != Q_AUDIENCE || !audienceOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &audienceChapter(p)->task;
    int dest = sites[t->site].area;
    return p->area == dest ? t : roadTo(p->area, dest);
}
const char *audienceHint(const Save *p, int q) {
    if (q == Q_AUDIENCE && palaceOpen(p) && !p->palace)
        return "See the key board in the relay room. For the palace, ask Malka in the First Furnace. X follows her lead.";
    return q == Q_AUDIENCE && audienceOpen(p) ? audienceChapter(p)->hint : NULL;
}
const char *audienceAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (site != SIVREN || !(p->audience & OATH_MADE) || !(p->debt & (CASE_NOTE << KEEPER_LEAF)))
        return NULL;
    // Sivren already answers here before the normal Kiln Yard visit.
    // Keep both oath replies when the traveler isn't showing him the bell.
    if (p->tracked == Q_WATCHFIRE && (p->watchfire & BELL_KEPT))
        return "The Last Bell. I know the little catch in its voice. My father said the "
               "founder left a crack in it so the sound could get out.";
    return p->audience & ON_THE_STREET
               ? "There is a little hook inside the bell cupboard. Three floors up. I've put a "
                 "step under it so the short ones can reach the key."
               : "I'll read out the second name at the bell. My boy wanted to know who would read "
                 "it if I was asleep. He's learning.";
}

static void remember(Game *g, unsigned bits, int xp) {
    if ((g->p.audience & bits) == bits)
        return;
    g->p.audience |= bits;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
}
static void show(Game *g, int mode) {
    g->audience = (Audience){.mode = mode};
    g->notice = 0;
    g->page = AUDIENCE_PAGE;
    g->sound = RUSTLE;
}
bool malkaOath(Game *g) {
    unsigned k = g->p.audience;
    if (!veskaAnswer(k) || relayMove(k) < 4)
        return false;
    if (!(g->p.furnace & MET_MALKA)) {
        g->p.furnace |= MET_MALKA;
        g->save = 1;
    }
    show(g, k & OATH_MADE ? KEY_KEPT : KEY_OFFER);
    return true;
}
static void backDown(Game *g, int area, float x, float z) {
    enter(g, area, x, z);
    g->face = g->p.yaw = PI;
}
const char *audienceVisit(Game *g, int i) {
    Save *p = &g->p;
    unsigned k = p->audience;
    int reply = veskaAnswer(k);
    if (i < RELAY_STEPS || i > STEAM_RULE || sites[i].area != p->area || !audienceOpen(p))
        return NULL;
    switch (i) {
    case RELAY_STEPS:
        enter(g, RELAY_ROOM, 0, -10.05f);
        remember(g, INTO_RELAY, 0);
        if (!k)
            leadQuest(g, Q_AUDIENCE);
        note(g, k ? "The relay room" : "The Audience   /   A letter on a wire");
        break;
    case RELAY_BACK:
        backDown(g, FIRST_FURNACE, 5.78f, 10.12f);
        break;
    case WALK_LIFT:
        enter(g, HIGH_WALK, 0, -11);
        remember(g, SEEN_WALK, 0);
        note(g, "The high walk");
        break;
    case WALK_RETURN:
        backDown(g, RELAY_ROOM, 0, 10.07f);
        break;
    case RED_WRIT:
        remember(g, READ_WRIT, 0);
        show(g, reply ? ORDER_CLOSED : WRIT_SHEET);
        break;
    case STORED_BRICK:
        remember(g, TRIED_BRICK, 0);
        return firstEmber(p) == BREAD_COAL
                   ? "A brick from the morning jaws. The bakery can miss a bell while it cools. "
                     "Two fires each turn. At the fourth bell, none. Save one in the box."
               : firstEmber(p) == LOFT_COAL
                   ? "A brick from the float tank. The loft can miss a bell while it cools. Two "
                     "fires each turn. At the fourth bell, none. Save one in the box."
                   : "A brick from the crocus bed. The wash can miss a bell while it cools. Two "
                     "fires each turn. At the fourth bell, none. Save one in the box.";
    case WATCH_TEST:
        if (!(k & TRIED_BRICK))
            return "Three little rooms, two fires. At the fourth bell a shutter drops. There are "
                   "warm bricks by the right wall. One has a mark I know.";
        show(g, relayMove(k) == 4 ? RELAY_HELD : RELAY_BOARD);
        break;
    case TWO_KEYS:
        if (p->palace & STREET_FIRES)
            return k & ON_THE_STREET
                       ? "A new tag on the spare key. 'Cart shed.' On the back, in much smaller "
                         "letters, 'Try lifting the door a little.'"
                       : "Six neat columns on Malka's watch sheet. Six carts. This morning "
                         "she's drawn a wheel in the margin.";
        if (p->palace & WATCHED_FIRE)
            return k & ON_THE_STREET
                       ? "They've hung the street key here. The peg beside it is empty until "
                         "the other steward comes down from the tower."
                       : "Two lines for every order. Beside the first two names is a spot of "
                         "flour. Winnow and Malka were here.";
        if (!(k & OATH_MADE))
            return "A key made of black iron. The peg beside it is worn quite smooth. Under it, in "
                   "a child's hand, 'Put the other one back.'";
        return k & ON_THE_STREET
                   ? "A second key with a hole worn through its bow. A scrap of paper on it. 'Back "
                     "by six. Take your turn.   - Malka'"
                   : "Two lines beside the iron key. One for the person who turned it and one for "
                     "the person who saw the windows go dark. Malka has signed the first.";
    case VESKA:
        if (reply == SEALED_REPLY && !(k & OATH_MADE))
            return NULL;
        remember(g, MET_VESKA, 0);
        if (reply)
            show(g, VESKA_REPLIES);
        else
            show(g, k & LIT_LOFT ? VESKA_ASKS : VESKA_GREETS);
        break;
    case LOFT_LIGHT:
        if (p->palace & STREET_FIRES)
            return "New shutters. The paint is still wet. Three small green fingerprints on "
                   "the sill and a fourth on the end of Sivren's nose.";
        if (p->palace & WATCHED_FIRE)
            return "Two lamps are lit across the roofs. Someone in the loft has drawn a pair "
                   "of eyes on the glass. He's keeping watch too.";
        return (k & LIT_LOFT) || reply == SEALED_REPLY
                   ? "The little room over the bell rope. A boy has breathed on the pane and drawn "
                     "a circle in it. A smaller hand has put rays round it."
                   : "Sivren's room. A thumb has rubbed a round hole in the frost. I can just see "
                     "a bed pushed up against the chimney.";
    case STEAM_RULE:
        if (p->palace & STREET_FIRES)
            return "All four tower windows are dark. The old shutoff cable hangs in loops. "
                   "Each street can close its own line now.";
        if (p->palace & WATCHED_FIRE)
            return "Two lights stay on in the tower. One for each steward. It takes both keys "
                   "to shut off a street.";
        return "When the four windows light in order, the tower takes back both fires. One key "
               "opens every shutter. Only one hand may turn it.";
    }
    return NULL;
}

static void leave(Game *g) {
    g->page = PLAY;
    g->sound = UI;
}
static int replyRows(const Save *p, int mode) {
    switch (mode) {
    case VESKA_ASKS:
        return relayMove(p->audience) == 4 ? 4 : 3;
    case SHOW_PROOF:
        return audienceProof(p, 2) ? 3 : 2;
    case RELAY_BOARD:
        return 4;
    case KEY_OFFER:
        return 2;
    default:
        return 1;
    }
}
static void runWatch(Game *g, unsigned h) {
    Audience *a = &g->audience;
    unsigned k = g->p.audience;
    int turn = relayMove(k);
    if (turn == 4) {
        show(g, RELAY_HELD);
        return;
    }
    if ((h & L) && turn) {
        g->p.audience &= ~(15u * PULL_STEP << ((turn - 1) * 4));
        g->save = 1;
        show(g, RELAY_BOARD);
        return;
    }
    if (h & A) {
        a->marks ^= 1 << a->row;
        a->result = PULL_OK;
        a->advice = false;
        g->sound = WOOD_HIGH;
    } else if (h & X) {
        a->result = tryRelay(&g->p, a->marks);
        a->advice = false;
        if (a->result != PULL_OK) {
            g->sound = WOOD_LOW;
            return;
        }
        remember(g, (unsigned)a->marks * PULL_STEP << (4 * turn), turn == 3 ? 60 : 0);
        show(g, turn == 3 ? RELAY_HELD : RELAY_BOARD);
        g->sound = turn == 3 ? TRUE_NOTE : CHIME;
    } else if (h & Y)
        a->advice = !a->advice;
}
static void reply(Game *g, int n) {
    if (n == STILL_THINKING || veskaAnswer(g->p.audience))
        return;
    remember(g, (unsigned)n * ANSWER_STEP, 20);
    show(g, n == SEALED_REPLY ? ORDER_CLOSED : VESKA_REPLIES);
}
void audienceInput(Game *g, Cmd c) {
    Audience *a = &g->audience;
    unsigned h = c.hit;
    if (a->age < 120)
        a->age++;
    if (h & B) {
        if (a->mode == RETURN_SEALED)
            show(g, WRIT_SHEET);
        else if (a->mode == KEY_CONFIRM) {
            a->mode = KEY_OFFER;
            g->sound = UI;
        } else if (a->mode == ANSWER_READ || a->mode == SHOW_PROOF)
            show(g, VESKA_ASKS);
        else
            leave(g);
        return;
    }
    int n = replyRows(&g->p, a->mode);
    int step = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (step && n > 1) {
        a->row = (a->row + n + step) % n;
        g->sound = WOOD_HIGH;
        return;
    }
    if (a->mode == RELAY_BOARD) {
        runWatch(g, h);
        return;
    }
    if (a->mode == KEY_KEPT && (h & X) && palaceOpen(&g->p) && !completed(&g->p,Q_WINTER)) {
        // The reader asked to follow. Simply accepting the oath or
        // visiting Malka again must leave any other pin alone.
        int id = copyLead(g, Q_WINTER);
        trackQuest(g, id);
        g->save = 1;
        leave(g);
        note(g, "Following   /   The House of Winter");
        return;
    }
    if (!(h & A))
        return;
    switch (a->mode) {
    case WRIT_SHEET:
        if (g->p.audience & MET_VESKA)
            leave(g);
        else
            show(g, RETURN_SEALED);
        break;
    case RETURN_SEALED:
        reply(g, SEALED_REPLY);
        break;
    case VESKA_GREETS:
        remember(g, LIT_LOFT, 0);
        show(g, VESKA_LIGHTS);
        g->sound = CHIME;
        break;
    case VESKA_LIGHTS:
        if (a->age < LOFT_CATCHES) {
            a->age = LOFT_CATCHES;
            break;
        }
        show(g, VESKA_ASKS);
        g->sound = 0;
        break;
    case VESKA_ASKS:
        if (a->row == 1) {
            show(g, SHOW_PROOF);
            break;
        }
        a->pending = a->row == 0 ? NO_NAME : a->row == 2 ? SEE_HER_ORDER : MY_TRIAL;
        a->mode = ANSWER_READ;
        break;
    case SHOW_PROOF:
        a->pending = audienceProof(&g->p, a->row);
        a->mode = ANSWER_READ;
        break;
    case ANSWER_READ:
        reply(g, a->pending);
        break;
    case KEY_KEPT:
        leave(g);
        if (!g->p.palace)
            note(g, "Palace   /   Chimney left of the shift board");
        break;
    case KEY_OFFER:
        a->mode = KEY_CONFIRM;
        break;
    case KEY_CONFIRM:
        if (veskaAnswer(g->p.audience) && relayMove(g->p.audience) == 4 &&
            !(g->p.audience & OATH_MADE)) {
            remember(g, OATH_MADE | (a->row ? 0 : ON_THE_STREET), 55);
            show(g, KEY_KEPT);
            g->sound = TRUE_NOTE;
        }
        break;
    default:
        leave(g);
        break;
    }
}
