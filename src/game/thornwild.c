#include "game.h"
#include "challenges.h"
#include "earnings.h"

const Hunt hunts[QUARRIES] = {
    [RATTLEBRIAR] =
        {"Rattlebriar", "RATTLEBRIAR. A knot of thorns as big as a cart. Rolls about at night making a noise "
                        "like a drawer of spoons. Runs three times, then has to stop and think.",
         "Follow the rattle",
         {"The grass is flat in one long straight line. Whatever did it can't turn corners. It went west.",
          "A hedge with a round hole in it. Three spoons are stuck in the thorns. So THAT'S the noise.",
          "The stones are scratched, all on one side. It runs into them. Something in the hollow rattles."},
         "Rattlebriar is in the book. You keep its rattle, and tie it to your boot. Rolling away costs a third "
         "less stamina.",
         40, 30},
    [LAMPWICK] =
        {"Lampwick", "LAMPWICK. A gloamcap that swallowed one of my road lamps and won't give it back. Two "
                     "puffs, one after the other. Jump, land, jump. Dot.",
         "Follow the glow",
         {"A lamp post with no lamp. The top has been licked. The ferns to the east are glowing a little.",
          "A ring of tiny mushrooms, all leaning the same way, like people trying to see a parade.",
          "One warm yellow light, down by the old mere. It hiccups. That's no lamp post."},
         "Dot has her lamp back. She gives you the old wick. It stays cold, somehow. Asking for Frost costs "
         "you less mana.",
         40, 30},
    [LONG_TOM] =
        {"Long Tom", "LONG TOM. Straw, on stilts, in somebody's best hat. Long reach. Whistles for two friends "
                     "when he starts to wobble. Get in close, where his rake can't go.",
         "Follow the stilt holes",
         {"Two small round holes, then two more, a very long way off. Nobody has legs like that.",
          "A bird's nest, set back on its branch from above. The eggs are fine. Somebody tall was careful.",
          "Straw on the ground, and a tune somebody whistled flat. He's out in the north field."},
         "Long Tom's hat hangs on the wall now. Brock shows you the trick of his rake. Your heavy blows land "
         "harder.",
         50, 40}};

bool wildFoe(int n) {
    return n >= WILD_FOES && n < WILD_END;
}
static int quarryOf(int n) {
    return n >= QUARRY_FOES && n < TOM_GANG ? n - QUARRY_FOES : -1;
}
int signsRead(const Save *p, int hunt) {
    unsigned k = p->wild / WILD_SIGNS >> (hunt * SIGNS);
    return k & 4 ? 3 : k & 2 ? 2 : k & 1;
}
enum { CAPTAIN_COINS = 100 };
bool validWild(const Save *p) {
    unsigned k = p->wild;
    if (k & ~(unsigned)WILD_BITS)
        return false;
    if (p->area == THORNWILD && !(k & ENTERED_WILD))
        return false;
    if ((k & ENTERED_WILD) && !(p->briar & BEAT_OLD_HEDGE))
        return false;
    if ((k & READ_HUNTS) && !(p->hold & OWL_BADGE))
        return false;
    if ((k & ~(unsigned)(READ_HUNTS | ENTERED_WILD)) && !(k & ENTERED_WILD))
        return false;
    // Dot's four pages share the balance in Brock's book.
    unsigned earned = (p->court & PAID_KING ? CAPTAIN_COINS : 0) + nuisancesThanked(p) * DOT_COINS;
    for (int i = 0; i < QUARRIES; i++) {
        if (k & (PAID_QUARRY << i))
            earned += hunts[i].coins;
        unsigned signs = k / WILD_SIGNS >> (i * SIGNS) & 7;
        if (signs & (signs + 1)) // 0, 1, 3 or 7. One after another.
            return false;
        if ((signs && !(k & READ_HUNTS)) || ((k & (SAW_QUARRY << i)) && signs != 7) ||
            ((k & (BEAT_QUARRY << i)) && !(k & (SAW_QUARRY << i))) ||
            ((k & (PAID_QUARRY << i)) && !(k & (BEAT_QUARRY << i))))
            return false;
    }
    return p->huntPay <= earned;
}
int huntsPaid(const Save *p) {
    int n = 0;
    for (int i = 0; i < QUARRIES; i++)
        n += !!(p->wild & (PAID_QUARRY << i));
    return n;
}
// Worked out from what has been done. Nobody can buy one, or lose one.
int wardenRank(const Save *p) {
    return !(p->hold & OWL_BADGE) ? NO_RANK : LAMP_WARDEN + (huntsPaid(p) > 0) + (huntsPaid(p) == QUARRIES) + !!(p->court & PAID_KING);
}
const char *rankName(const Save *p) {
    static const char *const names[] = {"", "Lamp Warden", "Road Warden", "Thorn Warden", "Warden Captain"};
    return names[wardenRank(p)];
}
bool keepsake(const Save *p, int hunt) {
    return p->wild & (PAID_QUARRY << hunt);
}
int frostCost(const Save *p) {
    return keepsake(p, LAMPWICK) ? 9 : FROST_COST;
}

bool wildOpen(const Save *p, int site) {
    if (site == HUNT_BOOK)
        return p->hold & OWL_BADGE;
    if (site == WILD_GATE)
        return p->briar & BEAT_OLD_HEDGE;
    if (site >= WILD_SIGN && site < WILD_SIGN + QUARRIES * SIGNS) {
        int hunt = (site - WILD_SIGN) / SIGNS;
        return (p->wild & READ_HUNTS) && signsRead(p, hunt) >= (site - WILD_SIGN) % SIGNS;
    }
    return true;
}
// The needle inside the wood. The nearest open trail, and home when there's none.
const Task *huntTask(const Save *p) {
    static Task step;
    int best = -1;
    float near = 1e9f;
    for (int i = 0; i < QUARRIES; i++) {
        if (!(p->wild & READ_HUNTS) || (p->wild & (BEAT_QUARRY << i)))
            continue;
        int read = signsRead(p, i);
        const Encounter *lair = encounters + QUARRY_FOES + i;
        Point at = read < SIGNS ? (Point){sites[WILD_SIGN + i * SIGNS + read].x, sites[WILD_SIGN + i * SIGNS + read].z}
                                : (Point){lair->x, lair->z};
        // Stay with a trail that has been started.
        float d = dist(at.x - p->x, at.z - p->z) - (read ? 100 : 0);
        if (d < near) {
            near = d;
            best = i;
        }
    }
    static const Task door = {0, THORN_DOOR, "The door with the crown"};
    if (best < 0 && huntsPaid(p) == QUARRIES && !(p->court & SENT_WORD))
        return &door;
    if (best < 0)
        return roadTo(THORNWILD, FIELD);
    if (signsRead(p, best) == SIGNS)
        return faceFoe(QUARRY_FOES + best, hunts[best].name);
    step = (Task){0, WILD_SIGN + best * SIGNS + signsRead(p, best), hunts[best].lead};
    return &step;
}

void wakeWild(Game *g) {
    const Save *p = &g->p;
    for (int n = WILD_FOES; n < WILD_END; n++) {
        const Encounter *e = encounters + n;
        int hunt = quarryOf(n);
        bool gone = p->area != THORNWILD || n >= TOM_GANG ||
                    (hunt >= 0 && (signsRead(p, hunt) < SIGNS || (p->wild & (BEAT_QUARRY << hunt))));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int wildBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (e->stun || (kind != HEDGEBACK && kind != RATTLER))
        return amount;
    float x = g->p.x - e->x, z = g->p.z - e->z;
    if (x * sinf(e->yaw) + z * cosf(e->yaw) < .35f * dist(x, z))
        return amount;
    if (!g->notice)
        note(g, "All thorns in front   /   Sidestep the charge");
    return amount > 5 ? amount / 3 : 1;
}
void wildWon(Game *g, int n) {
    Save *p = &g->p;
    int hunt = quarryOf(n), xp = p->xp, gold = p->gold;
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->sound = hunt >= 0 ? DEEP_BELL : CHIME;
    g->save = 1;
    char line[72];
    if (hunt >= 0) {
        p->wild |= (SAW_QUARRY | BEAT_QUARRY) << hunt;
        bookmark(g, LEAF_RATTLEBRIAR + hunt);
        if (hunt == LONG_TOM)
            for (int k = TOM_GANG; k < WILD_END; k++) {
                g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
                g->enemy[k].hp = 0;
            }
        gainExperience(p, hunts[hunt].xp);
        if (p->xp == xp)
            snprintf(line, sizeof line, "%s is settled    /   Tell the book", hunts[hunt].name);
        else
            snprintf(line, sizeof line, "%s is settled    +%d XP   /   Tell the book", hunts[hunt].name, p->xp - xp);
    } else {
        gainExperience(p, 4);
        giveCoins(g, 2);
        snprintf(line, sizeof line, "%s settles down", encounters[n].name);
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Long Tom whistles once, when he starts to wobble.
static void whistle(Game *g) {
    Enemy *e = g->enemy + QUARRY_FOES + LONG_TOM;
    if (e->toy || e->hp <= 0 || e->hp > encounters[QUARRY_FOES + LONG_TOM].hp / 2)
        return;
    e->toy = 1;
    for (int k = TOM_GANG; k < WILD_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174,
                              .last = {g->p.x, g->p.z}, .wait = 50 + 50 * (k - TOM_GANG)};
        impact(g, d->x, d->z, .8f, 0xe8c66a, 3);
    }
    note(g, "Long Tom whistles for two friends!");
    g->sound = TONE_HIGH;
}
void wildTick(Game *g) {
    Save *p = &g->p;
    if (p->area != THORNWILD || g->page != PLAY)
        return;
    whistle(g);
    for (int n = WILD_FOES; n < WILD_END; n++) {
        Enemy *e = g->enemy + n;
        if (e->under && !--e->under)
            popUp(g, n);
        int hunt = quarryOf(n);
        if (hunt < 0 || (p->wild & (SAW_QUARRY << hunt)) || !hostile(g, n))
            continue;
        float x = e->x - p->x, z = e->z - p->z, d = dist(x, z);
        if (d > 13 || x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d || !clear(THORNWILD, p->x, p->z, e->x, e->z))
            continue;
        p->wild |= SAW_QUARRY << hunt;
        bookmark(g, LEAF_RATTLEBRIAR + hunt);
        g->save = 1;
    }
}

static const char *huntBook(Game *g) {
    static char page[240];
    Save *p = &g->p;
    g->sound = RUSTLE;
    if (!(p->wild & READ_HUNTS)) {
        p->wild |= READ_HUNTS;
        g->save = 1;
        return "The hunt book. 'Three things in the Thornwild want settling. None of them is an animal. READ THE "
               "SIGNS FIRST. You never have to go. Brock.'";
    }
    // A promotion and its keepsake never wait for room in a purse. One
    // entry per visit, with any old coins included in the same receipt.
    const char *reward = NULL;
    int grant = 0;
    for (int i = 0; i < QUARRIES; i++)
        if ((p->wild & (BEAT_QUARRY << i)) && !(p->wild & (PAID_QUARRY << i))) {
            p->wild |= PAID_QUARRY << i;
            reward = hunts[i].paid;
            grant = hunts[i].coins;
            break;
        }
    if (!reward && (p->court & SENT_WORD) && !(p->court & PAID_KING)) {
        p->court |= PAID_KING;
        grant = CAPTAIN_COINS;
        reward = "Brock reads it twice. 'You just SAID it?' Then Brock writes your name at the very top. Captain of the "
                 "Nightwardens. 100 coins, and first go at the biscuits.";
    }
    if (reward) {
        if (p->huntPay)
            collectPrize(g, &p->huntPay);
        setAside(g, &p->huntPay, grant);
        g->sound = TRUE_NOTE;
        if (!p->huntPay)
            return reward;
        if (p->court & PAID_KING)
            reward = "'You just SAID it?' Brock writes your name at the top. Captain of the Nightwardens. First biscuit!";
        snprintf(page, sizeof page, "%s Brock keeps %u coin%s in the book for you.", reward, p->huntPay, p->huntPay == 1 ? "" : "s");
        return page;
    }
    if (p->huntPay) {
        int paid = collectPrize(g, &p->huntPay);
        if (paid && p->huntPay) {
            snprintf(page, sizeof page, "You take %d. Brock slips the other %u back between the pages.", paid, p->huntPay);
            return page;
        }
        if (paid)
            return "Under the last coin is a small note. 'You owe me a new bookmark. Brock.'";
        // A full purse must never hide a clue for the next hunt.
        if (p->court & PAID_KING)
            return "Brock holds the page down with his elbow. 'Spend a bit first, Captain. Your pay is safe here.'";
    }
    // Read a different page each time the book is opened.
    for (int k = 0; k < QUARRIES; k++) {
        int i = (g->tick / 60 + k) % QUARRIES;
        if (!(p->wild & (BEAT_QUARRY << i))) {
            snprintf(page, sizeof page, "%s", hunts[i].notice);
            return page;
        }
    }
    if (p->court & PAID_KING)
        return "Four pages, four ticks and a pressed rose. At the bottom, in very small letters, 'Word.'";
    return "Three ticks. On the fourth page is a very small crown. 'North end of the Thornwild. The door only opens "
           "for a Thorn Warden. I've never been. Brock.'";
}
static const char *thistle(Game *g) {
    Save *p = &g->p;
    int beaten = 0;
    for (int i = 0; i < QUARRIES; i++)
        beaten += !!(p->wild & (BEAT_QUARRY << i));
    g->sound = CHIME;
    if (!(p->wild & MET_THISTLE)) {
        p->wild |= MET_THISTLE;
        g->save = 1;
        if (beaten)
            return "Oh no. Another warden. I'm Thistle. I was going to settle all three before anybody else "
                   "did. I've been here since Tuesday. So far I've settled my tent.";
        return "Oh no. Another warden. I'm Thistle, and I'm going to settle all three before you do. I've been here "
               "since Tuesday. So far I've settled my tent.";
    }
    if (p->court & PAID_KING)
        return "Captain! Brock says I can be Deputy of Kettle. I said yes before Brock had finished the sentence.";
    if (p->court & SENT_WORD)
        return "You said a WORD at him? I had a net. I had a whole plan with a net.";
    if (beaten == QUARRIES)
        return "All three. I wrote it down and everything. There's a door at the north end. I don't like that door. "
               "You don't have to like it either.";
    if (beaten == 2)
        return "TWO. All right. I'm not counting. It's two, though.";
    if (beaten == 1)
        return "You got one? Already? That's fine. I was warming up. I'm still warm.";
    if (!(p->wild & READ_HUNTS))
        return "You haven't read the hunt book? It's at Owlhold, by the big doors. I'd have a look, if I were you. I'm "
               "only saying.";
    return "Read the signs first, one, two, three. I didn't. I found Rattlebriar with my foot.";
}
const char *wildVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= WILD_SIGN && site < WILD_SIGN + QUARRIES * SIGNS) {
        int hunt = (site - WILD_SIGN) / SIGNS, sign = (site - WILD_SIGN) % SIGNS;
        g->sound = RUSTLE;
        if (signsRead(p, hunt) == sign) {
            p->wild |= (unsigned)WILD_SIGNS << (hunt * SIGNS + sign);
            g->save = 1;
            if (sign == SIGNS - 1) { // Only now is anybody at home.
                int n = QUARRY_FOES + hunt;
                const Encounter *e = encounters + n;
                g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = e->hp, .yaw = PI, .state = PATROL};
                g->sound = TONE_LOW;
            }
        }
        return hunts[hunt].sign[sign];
    }
    switch (site) {
    case HUNT_BOOK: {
        const char *page = huntBook(g);
        if (spotPin(g) == HUNT_BOOK && !huntBookDue(p)) {
            if (sideOpen(p, SIDE_HUNTS))
                followArea(g, THORNWILD);
            else
                pinDirection(g, 0);
        }
        return page;
    }
    case THISTLE:
        return thistle(g);
    case WILD_GATE:
        p->wild |= ENTERED_WILD;
        vaultArrival(g, WILD_OUT, 0, 1);
        wakeWild(g);
        g->pitch = .06f;
        g->save = 1;
        note(g, "The Thornwild   /   Danger past the gold line");
        return NULL;
    case WILD_OUT:
        vaultArrival(g, WILD_GATE, 0, -1);
        wakeBriar(g);
        note(g, places[p->area].name);
        return NULL;
    case CAMP_KETTLE:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A warden's camp. Three logs, a kettle and a sign that says PLEASE WASH UP. Health, stamina and mana "
               "restored.";
    case OLD_SLED: {
        if (p->wild & SLED_HOARD)
            return "An old sled in the ferns. The rope is still good. Somebody will be glad of it one day.";
        const char *wait = packFind(p, 35, NECTAR, 1,
                                    "There's something good in here, but your bag is full. It'll keep.");
        if (wait)
            return wait;
        p->wild |= SLED_HOARD;
        g->save = 1;
        g->sound = CHIME;
        return "An old sled in the ferns, still packed for a picnic. 35 coins and a bottle of cordial. The sandwiches "
               "have gone.";
    }
    default:
        return NULL;
    }
}
