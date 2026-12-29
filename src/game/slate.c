#include "game.h"

// There are three ways to hear about the night carts. None obliges the
// traveler to go in. A rubbing can be taken before or after a fight.
bool validCrossing(const Save *p) {
    unsigned k = p->lateCart;
    if (k & ~AVIS_BITS)
        return false;
    if (p->area == TOLL_CUT && !(k & AVIS_HERE))
        return false;
    if (!k)
        return p->tracked != Q_LAST_CART || hasLead(p, Q_LAST_CART);
    if (!(k & (AVIS_NOTE | AVIS_WOOL | AVIS_SIGN)))
        return false;
    if ((k & (AVIS_WAIT | AVIS_HERE)) && !(k & AVIS_SIGN))
        return false;
    if (!(k & AVIS_HERE) && (k & ~(AVIS_NOTE | AVIS_WOOL | AVIS_SIGN | AVIS_WAIT | AVIS_DAWN)))
        return false;
    int home = cartsHome(k);
    for (int i = 0; i < home; ++i) {
        int road = passengerRoute(k, i);
        if (road != VIA_SHELTER && road != VIA_GUARD)
            return false;
        if (road == VIA_SHELTER && (k & AVIS_RUBBINGS) != AVIS_RUBBINGS)
            return false;
    }
    return !(k & AVIS_HOME) || (home == NIGHT_CARTS && (k & AVIS_NOTE));
}

static int nextStone(unsigned k) {
    for (int i = 0; i < 3; i++)
        if (!(k & (AVIS_STONE << i)))
            return i;
    return -1;
}
const Chapter *slateChapter(const Save *p) {
    static const Chapter letter =
        {1, {0, THREE_BOWLS, "A letter by three bowls"},
         "Marn set a place for the night driver. Come and see what's under her spoon.",
         "Take the south road out of Brindlewick. Press A by the bowls under the lantern."};
    static const Chapter glove =
        {1, {0, SCARLET_MITT, "Look for the red mitten"},
         "A letter dated tomorrow. Nobody came to supper. Look for scarlet wool to the south.",
         "Walk south from the bowls. Press A at the red mitten on a post by the road."};
    static const Chapter arch =
        {1, {0, SLATE_ARCH, "Red arch on the King's Road"},
         "Dinah tied her mitten to a post. Three sets of wheels go into the Slate Cut.",
         "South from the mitten, bear left to the red arch. Press A to read the warning."};
    static const Chapter warning =
        {1, {0, SLATE_ARCH, "Go in at the red arch"},
         "Three lamps strung across a landslip. Somebody lights a fourth and waves it east.",
         "Press A again at the arch. Take the sheltered way inside to avoid a fight."};
    static const Chapter stones[] = {
        {1, {0, FIRST_MARKER, "Trace the first stone"},
         "The night carts are stranded. Copy three marks to open the shelter. Or guard the carts.",
         "Stay behind gold. A at stone I left of the lamp. Read the red sign for a fight."},
        {1, {0, MIDDLE_MARKER, "Trace the second stone"},
         "The old road runs under the cliff. The marks show how to close the shutters.",
         "Stay behind gold. Look for II at the far left. Or read the red sign to stand guard."},
        {1, {0, LAST_MARKER, "Trace the third stone"},
         "Rain has worn the last mark down to a thumbprint. Try the back of the stone.",
         "Look for III in the corner by the wall. Or read the red sign to stand guard."},
    };
    static const Chapter shutters[] = {
        {1, {0, SLATE_RACK, "Open the way for Dinah"},
         "Dinah has her hands over her ears. The empty carts can wait. Get her through first.",
         "Match the holes at the shutter rack near the exit. Or face the first patrol past gold."},
        {1, {0, SLATE_RACK, "Open the way for Rufus"},
         "Dinah is safe. Rufus has taken the second cart. Avis is still holding the light.",
         "Fit a second shutter at the rack. Or face the second patrol past gold."},
        {1, {0, SLATE_RACK, "Cover the last cart"},
         "Two carts through. One light left. Avis needs somebody to cover the gap.",
         "Fit the last shutter at the rack. Or guard the circle past gold. Read the red sign."},
    };
    static const Chapter supper =
        {1, {0, THREE_BOWLS, "Meet Avis by the bowls"},
         "The last cart made it. There is still the small matter of tomorrow's date.",
         "Leave by the arch. Head north to the lantern south of Brindlewick. A at the bowls."};
    static const Chapter home =
        {0, {0, -1, "Room for one more"},
         "Three carts came out of the cut. The woman who always comes last is first to be served.",
         "Sit with Avis at the lantern south of Brindlewick. She'll save you a place."};
    unsigned k = p->lateCart;
    if (k & AVIS_HOME)
        return &home;
    if (cartsHome(k) == NIGHT_CARTS)
        return &supper;
    if (!(k & AVIS_HERE))
        return k & AVIS_SIGN ? &warning : k & AVIS_WOOL ? &arch : k & AVIS_NOTE ? &glove : &letter;
    int i = nextStone(k);
    return i >= 0 ? stones + i : shutters + cartsHome(k);
}

const Task *slateTask(const Save *p, int quest) {
    if (quest != Q_LAST_CART || (p->lateCart & AVIS_HOME))
        return NULL;
    const Task *goal = &slateChapter(p)->task;
    int area = sites[goal->site].area;
    return p->area == area ? goal : roadTo(p->area, area);
}
const char *slateHint(const Save *p, int quest) {
    if (quest != Q_LAST_CART)
        return NULL;
    if (cartsHome(p->lateCart) == NIGHT_CARTS && !(p->lateCart & AVIS_HOME) && p->area != TOLL_CUT)
        return "Press A by the three bowls under the lantern, south of Brindlewick.";
    if ((p->lateCart & AVIS_HERE) && cartsHome(p->lateCart) < NIGHT_CARTS && p->area != TOLL_CUT)
        return "Take the south road from Brindlewick to the red arch. The carts wait inside.";
    return slateChapter(p)->hint;
}

const char *slateAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (site != INNKEEPER || p->tracked != Q_LAST_CART)
        return NULL;
    unsigned k = p->lateCart;
    if (k & AVIS_HOME)
        return k & AVIS_DAWN
            ? "Every morning since, Avis comes in first and puts a bowl on my side of the counter. I think she heard me fretting."
            : "Avis brought back all three spoons. One's bent. I asked if she'd used it for a lever. She said, 'It was an awfully good pie.'";
    if (cartsHome(k) == NIGHT_CARTS)
        return "I sent the hot one down. You'll find Avis at the three bowls, just south of town. Go on. She wants to see you.";
    if (k & AVIS_HERE)
        return "The old shutters are sound. Slide the holes under the pins. Once they're shut, nothing falls on the carts.";
    if (k & AVIS_WOOL)
        return "That'll be Dinah. She mends the wheels. If she's hung a mitten out, try the red arch south of there.";
    return "Avis will be at the back with her lamp. Down the south road you'll see three bowls. There's a letter under one of the spoons.";
}

static void letIn(Game *g) {
    g->p.lateCart |= AVIS_HERE;
    leadQuest(g, Q_LAST_CART);
    vaultArrival(g, SLATE_EXIT, 0, 1);
    g->pitch = .07f;
    wakePatrol(g);
    g->save = 1;
    note(g, cartsHome(g->p.lateCart) == NIGHT_CARTS ? "The Slate Cut   /   All quiet" :
            "Safe behind gold   /   Stones on the left");
}
static void slatePage(Game *g, int mode) {
    g->haul = (Haul){.mode = mode};
    g->page = HAUL_PAGE;
    g->notice = 0;
    g->sound = UI;
}
static const char *supperByTheRoad(Game *g) {
    Save *p = &g->p;
    unsigned k = p->lateCart;
    if (k & AVIS_HOME) {
        if (k & AVIS_WAIT)
            return "Avis tips the bench up with her boot. 'You told us to wait where it was dry. Wasn't the silliest thing I ever did. Sit down.'";
        if (passengerRoute(k, 2) == VIA_GUARD)
            return "Avis puts her lamp between your boots. 'I lost sight of the gate. Saw you standing in that circle, though. Aimed for you.'";
        return "Avis tucks the rug in round your knees. 'Such a little noise when that last pin fell. Good thing I was listening.'";
    }
    int n = cartsHome(k);
    if (n == NIGHT_CARTS) {
        int xp = p->xp;
        p->lateCart |= AVIS_HOME | AVIS_NOTE;
        gainExperience(p, 65);
        g->save = 1;
        g->sound = BELL;
        char line[72];
        if (p->xp > xp)
            snprintf(line, sizeof line, "All three home   /   +%d XP", p->xp - xp);
        else
            snprintf(line, sizeof line, "All three home   /   Supper");
        note(g, line);
        return "'Tomorrow? I date my letters for when I'll get in.' A slip tucked under Avis's bowl. 'Yours is the hot one.   - Marn'";
    }
    if (n == 2)
        return "'Two in,' says Rufus. 'She made us go ahead. The last light in the cut's hers. Will you go back?'";
    if (n == 1)
        return "'One in,' says Dinah. 'I left her both lamps. Go back under the red arch for Rufus. He doesn't see well in the dark.'";
    if (!(k & AVIS_NOTE)) {
        p->lateCart |= AVIS_NOTE;
        suggestQuest(g, Q_LAST_CART);
        g->save = 1;
    }
    if (k & AVIS_HERE)
        return "A corner of Avis's letter holds the flame steady. The carts are still in the cut, under the red arch to the south.";
    if (k & AVIS_SIGN)
        return "Dated tomorrow. 'Marn, three dinners. I'll bring Dinah and Rufus. I'll be last.   - Avis'   Try the red arch south of town.";
    if (k & AVIS_WOOL)
        return "Dated tomorrow. 'Three dinners. I'll bring Dinah and Rufus. I'll be last.   - Avis'   Scarlet wool. The same as the mitten.";
    return "Dated tomorrow. 'Marn, three dinners. I'll bring Dinah and Rufus. I'll be last.   - Avis'   Cold bowls. A red thread runs south.";
}

const char *slateVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->lateCart;
    int n = cartsHome(k);
    switch (site) {
    case THREE_BOWLS:
        return supperByTheRoad(g);
    case SCARLET_MITT:
        if (!(k & AVIS_WOOL)) {
            p->lateCart |= AVIS_WOOL;
            suggestQuest(g, Q_LAST_CART);
            g->save = 1;
        }
        if (n)
            return "A little red flag where the mitten was. 'Thank you for looking.   - Dinah'";
        return "Tied by the thumb. Someone's chalked the post. 'Dinah. Stuck below the red arch. South, then left. Follow the wheels.'";
    case SLATE_ARCH:
        if (!(k & AVIS_SIGN)) {
            p->lateCart |= AVIS_SIGN;
            suggestQuest(g, Q_LAST_CART);
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER past gold. Two patrols keep the road shut. No need to fight. The old shelter is safe. Press A here again for the carts.";
        }
        if (g->timed || runningCourse(p->riding))
            return "Finish the ride first. The carts can wait under cover.";
        if (k & AVIS_HERE)
            letIn(g);
        else
            slatePage(g, CHOOSE_SLATE);
        return NULL;
    case SLATE_EXIT:
        vaultArrival(g, SLATE_ARCH, -1, 0);
        note(g, n == NIGHT_CARTS && !(k & AVIS_HOME) ? "North to the three bowls" : "Back on the King's Road");
        return NULL;
    case SLATE_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return n == NIGHT_CARTS ? "Fresh coals for the next night driver. Health, mana and stamina restored."
                                : "A hot brick under the coals. 'Put it in your pocket.   - Avis'   Health, mana and stamina restored.";
    case SLATE_TIP:
        if (n == NIGHT_CARTS)
            return "Three chalk marks. The last is so low down that Avis must have reached out under the cart to make it.";
        if (n == 2)
            return "The last cart. Stand inside the shield past gold. Hold L1 as the stones fall. Cover three falls. Retreat behind gold to rest.";
        return n ? "The second ram stamps twice. Hit the bell before the note ends. Draw the charge into a pillar. Rest behind gold."
                 : "Guard the carts past gold. Strike the bell as it rings. Put a pillar between you and the charging ram. Retreat behind gold.";
    case FIRST_MARKER:
    case MIDDLE_MARKER:
    case LAST_MARKER: {
        if (n == NIGHT_CARTS)
            return "A white wheel, the old sign of shelter. The names of hundreds of night drivers run down the stone beneath it.";
        unsigned mark = AVIS_STONE << (site - FIRST_MARKER);
        if (!(k & mark)) {
            p->lateCart |= mark;
            g->sound = TONE_HIGH;
            g->save = 1;
        }
        if (nextStone(p->lateCart) < 0)
            return "Three rubbings. A row of holes in each. Carry them to the shutter rack beside the exit. Press A there.";
        return site == FIRST_MARKER ? "The cliff roof. Slide the beams across the road. Copy the other two stones this side of the gold line."
             : site == MIDDLE_MARKER ? "A row of holes. The pins drop straight through if all the holes line up. Copy all three stones behind gold."
             : "The old mark for shelter. You rub chalk across the wheel. There are three stones on this side of the gold line.";
    }
    case SLATE_RACK:
        if (n == NIGHT_CARTS)
            return "An old wheel cut into the wood. Through it you can see all the way back to Brindlewick.";
        if (g->patrol.wheels)
            return "Wait a moment. The wheels are still passing overhead.";
        if (nextStone(k) >= 0)
            return "Three empty slots. Trace the marks on stones I, II and III behind gold. Bring the three rubbings here.";
        slatePage(g, SHELTER_PINS);
        return NULL;
    }
    return NULL;
}

// A counterweight pulls each beam in a loop. Copy one rubbing to
// each of three beams. The same holes feed the drawing, hint and latch.
int shelterPins(int leg, int row) {
    static const int beams[][4] = {{3, 18, 17, 4}, {5, 20, 9, 10}, {7, 28, 25, 19}};
    return (unsigned)leg < NIGHT_CARTS && (unsigned)row < 4 ? beams[leg][row] : 0;
}
int shelterHoles(int leg, int row, int offset) {
    if ((unsigned)offset >= 5)
        return 0;
    int bits = shelterPins(leg, row);
    return ((bits << offset) | (bits >> (5 - offset))) & 31;
}
int openPins(const Haul *w, int leg) {
    int wanted = shelterPins(leg, 3), open = 0;
    for (int row = 0; row < 3; row++)
        if (wanted && (shelterHoles(leg, row, w->turn[row]) & wanted) == wanted)
            open |= 1 << row;
    return open;
}
int easyTurn(const Haul *w, int leg, int row) {
    if ((unsigned)row >= 3 || (openPins(w, leg) & (1 << row)))
        return 0;
    int wanted = shelterPins(leg, 3);
    for (int n = 1; n <= 2; n++)
        for (int dir = 1; dir >= -1; dir -= 2) {
            int shift = (w->turn[row] + n * dir + 5) % 5;
            if ((shelterHoles(leg, row, shift) & wanted) == wanted)
                return n * dir;
        }
    return 0;
}

// One receipt for either method. A cart already in motion is safe, even
// if the player immediately leaves the cut or puts the game away.
void passSlateCart(Game *g, int way) {
    Save *p = &g->p;
    int n = cartsHome(p->lateCart);
    if (p->area != TOLL_CUT || !(p->lateCart & AVIS_HERE) || n >= NIGHT_CARTS ||
        g->patrol.wheels || (way != VIA_SHELTER && way != VIA_GUARD))
        return;
    if (way == VIA_SHELTER && (p->lateCart & AVIS_RUBBINGS) != AVIS_RUBBINGS)
        return;
    p->lateCart |= (unsigned)way << (10 + 2 * n);
    int xp = p->xp;
    gainExperience(p, 35);
    static const char *const names[] = {"Dinah", "Rufus", "Avis"};
    char line[72], gain[20] = "";
    if (p->xp > xp)
        snprintf(gain, sizeof gain, "  +%d XP", p->xp - xp);
    snprintf(line, sizeof line, "%s safe   %d / 3%s", names[n], n + 1, gain);
    g->sound = BELL;
    g->page = PLAY;
    g->save = 1;
    g->enemy[RAM_FOE].hp = g->enemy[BELL_FOE].hp = 0;
    g->patrol = (Patrol){.wheels = PASS_CART};
    g->fight.chosen = g->fight.conflict = 0;
    g->fight.focus = -1;
    note(g, line);
}

void slateInput(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (w->mode == CHOOSE_SLATE) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            w->row = !!(h & (DOWN | RIGHT));
            g->sound = UI;
        } else if (h == A) {
            if (!w->row)
                letIn(g);
            else {
                if (!(p->lateCart & AVIS_WAIT)) {
                    p->lateCart |= AVIS_WAIT;
                    g->save = 1;
                }
                g->page = PLAY;
                note(g, "They'll wait under cover   /   A to return");
            }
        }
        return;
    }
    int n = cartsHome(p->lateCart);
    if (w->mode != SHELTER_PINS || n >= NIGHT_CARTS || nextStone(p->lateCart) >= 0 ||
        p->area != TOLL_CUT || inDanger(p) || g->patrol.wheels) {
        g->page = PLAY;
        return;
    }
    if (h & (UP | DOWN)) {
        w->row = (w->row + (h & DOWN ? 1 : 2)) % 3;
        w->score = 0;
        g->sound = UI;
    } else if (h & (LEFT | RIGHT)) {
        int *at = w->turn + w->row;
        *at = (*at + (h & RIGHT ? 1 : 4)) % 5;
        w->score = 0;
        g->sound = openPins(w, n) & (1 << w->row) ? TONE_HIGH : TONE_LOW;
    } else if (h == Y || h == A) {
        int open = openPins(w, n);
        if (h == A && open == 7) {
            passSlateCart(g, VIA_SHELTER);
            return;
        }
        w->score = h == Y ? 2 : 1;
        g->sound = h == Y ? UI : TONE_LOW;
        for (int i = 0; i < 3; ++i)
            if (!(open & (1 << i))) {
                w->row = i;
                break;
            }
    }
}
