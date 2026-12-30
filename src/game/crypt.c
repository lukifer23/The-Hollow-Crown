#include "game.h"
#include "earnings.h"

// The side door hangs in the passage until its bolt has been drawn.
bool sideDoor(const Save *p, float x, float z, float r) {
    return p->area == CRYPT && !(p->crypt & DREW_BOLT) && fabsf(x - BOLT_X) < .2f + r &&
           fabsf(z - BOLT_Z) < 1.25f + r;
}

bool validCrypt(const Save *p) {
    unsigned k = p->crypt;
    if (k & ~(unsigned)CRYPT_BITS)
        return false;
    if (p->area == CRYPT && !(k & ENTERED_CRYPT))
        return false;
    if (k && !(p->choir & MET_WARDEN))
        return false;
    if ((k & ~READ_WARNING) && !(k & READ_WARNING))
        return false;
    if ((k & ~(READ_WARNING | ENTERED_CRYPT)) && !(k & ENTERED_CRYPT))
        return false;
    return (!(k & BEAT_SENTINEL) || (k & SAW_SENTINEL)) && (!(k & BEAT_WISP) || (k & SAW_WISP)) &&
           (!(k & BEAT_UNDERTOW) || (k & SAW_UNDERTOW)) &&
           (!(k & TIDE_CLASP) || (k & BEAT_UNDERTOW));
}
bool cryptOpen(const Save *p, int site) {
    if (site == CRYPT_DOOR)
        return p->choir & MET_WARDEN;
    if (site == CLASP_STAND)
        return p->crypt & BEAT_UNDERTOW;
    return true;
}
bool inDanger(const Save *p) {
    if (p->area == HARES_TURN && (p->turn & (WOUND_HARES | STOPPED_HARES)) != WOUND_HARES)
        return false;
    if (p->area == TOLL_CUT && cartsHome(p->lateCart) == NIGHT_CARTS)
        return false;
    float z;
    return lineAt(p->area, &z) && p->z > z;
}
// Every signed place, its gold line, and where you wake up beside the lamp.
static const struct {
    int area;
    float line, refuge;
} dangers[] = {{HARES_TURN, HARE_LINE, HARE_HOME}, {TOLL_CUT, SLATE_LINE, SLATE_REFUGE}, {TOOTH_GAP, DROVE_LINE, DROVE_REFUGE}, {CRYPT, CRYPT_LINE, -18.4f},     {BRIAR, BRIAR_LINE, -18.4f},     {THORNWILD, WILD_LINE, -23.4f},
               {THORN_COURT, COURT_LINE, -14}, {INN_CELLAR, CELLAR_LINE, -9.2f}, {OLD_WORKINGS, WORK_LINE, -18.4f},
               {UNLIT_ROOMS, UNLIT_LINE, -18.4f}, {LOOKING_ROOMS, LOOK_LINE, -16.6f},
               {ARMORY, ARMORY_LINE, -15.4f}, {BAD_WINTER, WINTER_LINE, -15.4f}, {GULLY, GULLY_LINE, -16.8f}, {HIGH_TIDE, TIDE_LINE, -18}, {LONG_HALLWAY, HALL_LINE, -18}, {TOPSIDE, DANCE_LINE, -18}, {BACK_CUPBOARD, DUST_LINE, -18}, {DARK_BIT, DARK_LINE, -18},
               {CROOKED_FIELD, HOLLOW_LINE, -13.4f}, {DRIPPING_POOL, HOLLOW_LINE, -13.4f}, {DRAUGHTY_CORRIE, HOLLOW_LINE, -13.4f}, {HUMMING_HOLLOW, HOLLOW_LINE, -13.4f}};
bool lineAt(int area, float *z) {
    for (int i = 0; i < COUNT(dangers); i++)
        if (dangers[i].area == area) {
            *z = dangers[i].line;
            return true;
        }
    return false;
}
float refugeAt(int area) {
    for (int i = 0; i < COUNT(dangers); i++)
        if (dangers[i].area == area)
            return dangers[i].refuge;
    return 0;
}
bool lairFoe(int n) {
    return cryptFoe(n) || briarFoe(n) || wildFoe(n) || courtFoe(n) || cellarFoe(n) || workFoe(n) || deepFoe(n) || lookFoe(n) || armorFoe(n) || winterFoe(n) || gullyFoe(n) || hollowFoe(n) || seaFoe(n) || hallFoe(n) || ballFoe(n) || dustFoe(n) || hushFoe(n) || watchFoe(n) || slateFoe(n) || hareFoe(n);
}
bool signedDanger(int area) {
    float z;
    return lineAt(area, &z);
}
bool cryptFoe(int n) {
    return n >= CRYPT_FOES && n < CRYPT_END;
}
void wakeCrypt(Game *g) {
    for (int n = CRYPT_FOES; n < CRYPT_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != CRYPT || n >= UNDERTOW_WISPS || (n == UNDERTOW && (g->p.crypt & BEAT_UNDERTOW));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}

// A big shield covers the front. It comes down for the swing, for the rest
// afterwards, and when a perfect guard rocks it.
bool shieldUp(const Game *g, int n) {
    const Enemy *e = g->enemy + n;
    if (encounters[n].kind != SENTINEL || e->stun || e->wind || e->wait || e->state == PATROL)
        return false;
    float x = g->p.x - e->x, z = g->p.z - e->z;
    return x * sinf(e->yaw) + z * cosf(e->yaw) > .42f * dist(x, z);
}
int cryptBlow(Game *g, int n, int weaponId, int amount) {
    Enemy *e = g->enemy + n;
    if (!shieldUp(g, n))
        return amount;
    if (weaponId == MAUL) {
        // Something heavy enough simply knocks it aside.
        e->stun = 52;
        e->state = RECOVER;
        note(g, "Shield knocked aside!");
        return amount;
    }
    if (!g->notice)
        note(g, "Its shield is up   /   Wait for the swing");
    return amount > 7 ? amount / 6 : 1;
}
static void reward(Game *g, const char *name, int xp, int coins) {
    Save *p = &g->p;
    int before = p->xp, gold = p->gold;
    gainExperience(p, xp);
    giveCoins(g, coins);
    char line[72];
    snprintf(line, sizeof line, "%s", name);
    appendEarnings(line, sizeof line, p->xp - before, p->gold - gold);
    note(g, line);
}
void cryptWon(Game *g, int n) {
    Save *p = &g->p;
    g->sound = CHIME;
    g->save = 1;
    if (n == UNDERTOW) {
        p->crypt |= SAW_UNDERTOW | BEAT_UNDERTOW;
        bookmark(g, LEAF_UNDERTOW);
        for (int k = UNDERTOW_WISPS; k < CRYPT_END; k++)
            if (g->enemy[k].hp > 0) {
                g->enemy[k].hp = 0;
                g->enemy[k].fading = STILL_TICKS;
            }
        // His lights are gone. Their last sparks can still be halfway
        // across the chamber when he gives in, even from an earlier kill.
        for (int i = 0; i < PROJECTILES; ++i) {
            Missile *b = g->fight.shots + i;
            if (b->owner >= UNDERTOW_WISPS && b->owner < CRYPT_END)
                b->left = 0;
        }
        reward(g, "Undertow gives in", 60, 40);
        g->sound = DEEP_BELL;
        return;
    }
    bool wisp = encounters[n].kind == WISP;
    p->crypt |= wisp ? SAW_WISP | BEAT_WISP : SAW_SENTINEL | BEAT_SENTINEL;
    bookmark(g, wisp ? LEAF_WISP : LEAF_SENTINEL);
    const char *name = wisp ? "Wisp put out" : "Armor empty again";
    if (markPatrol(g, n))
        name = jobReady(p, HUNT) ? "Patrol done!   /   Back to the board"
                                 : wisp ? "Wisp out   /   Find a sentinel" : "Armor empty   /   Find a wisp";
    reward(g, name, wisp ? 3 : 5, wisp ? 1 : 2);
}
// Half beaten, the captain calls for light.
void cryptPhase(Game *g) {
    Enemy *e = g->enemy + UNDERTOW;
    if (e->move || e->hp <= 0 || e->hp > encounters[UNDERTOW].hp / 2)
        return;
    e->move = 1;
    e->wind = 0;
    e->state = RECOVER;
    e->wait = 70;
    for (int k = UNDERTOW_WISPS; k < CRYPT_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174,
                              .last = {g->p.x, g->p.z}, .wait = 60};
        impact(g, d->x, d->z, 1.3f, 0x8fe8ff, 3);
    }
    note(g, "Undertow rings for his lanterns!");
    g->sound = DEEP_BELL;
}
void cryptTick(Game *g) {
    Save *p = &g->p;
    if (p->area != CRYPT || g->page != PLAY)
        return;
    cryptPhase(g);
    // Seen from a sensible distance is enough for Ivi's book.
    for (int n = CRYPT_FOES; n < CRYPT_END; n++) {
        int kind = encounters[n].kind;
        unsigned saw = n == UNDERTOW ? SAW_UNDERTOW : kind == WISP ? SAW_WISP : SAW_SENTINEL;
        const Enemy *e = g->enemy + n;
        float x = e->x - p->x, z = e->z - p->z, d = dist(x, z);
        if ((p->crypt & saw) || !hostile(g, n) || d > 12 ||
            x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d || !clear(CRYPT, p->x, p->z, e->x, e->z))
            continue;
        p->crypt |= saw;
        bookmark(g, n == UNDERTOW ? LEAF_UNDERTOW : kind == WISP ? LEAF_WISP : LEAF_SENTINEL);
        g->save = 1;
    }
}

const char *cryptVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case CRYPT_DOOR:
        if (!(p->crypt & READ_WARNING)) {
            p->crypt |= READ_WARNING;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. Old armor walks below, and it will swing at you. You never need to go "
                   "in. If you do, the lamp by the stairs is safe. Signed, a Warden.";
        }
        p->crypt |= ENTERED_CRYPT;
        vaultArrival(g, CRYPT_OUT, 0, 1);
        wakeCrypt(g);
        g->pitch = .04f;
        note(g, "The Low Crypt   /   Danger past the brass line");
        return NULL;
    case CRYPT_OUT:
        vaultArrival(g, CRYPT_DOOR, 1, 0);
        wakeCrypt(g);
        note(g, places[p->area].name);
        return NULL;
    case OSIER_SHELF:
        if (!(p->crypt & READ_SHELF)) {
            p->crypt |= READ_SHELF;
            g->save = 1;
        }
        g->sound = RUSTLE;
        if (threadHome(p, NELLS_SHOES))
            return "Six pairs of shoes, a kite, a ladle. The card still says 'Osier. Keep dry.' "
                   "You can picture Nell's little pair by her door.";
        if (threadCarried(p, NELLS_SHOES))
            return "Six pairs of shoes, all in a row. The little pair in your pack is for Veil's "
                   "gran, Nell. A buckle taps against your back as you walk.";
        return "Seven pairs of shoes, a kite, a ladle. A card says 'Osier. Keep dry. They're "
               "coming back for these.' Someone still dusts them, very carefully.";
    case TIDE_BOOK:
        if (!(p->crypt & READ_TIDES)) {
            p->crypt |= READ_TIDES;
            g->save = 1;
        }
        g->sound = RUSTLE;
        if (p->choir & BELL_HOME)
            return "'Bell at Osier, forty quiet winters. Bell gone to the palace, and the deep turned "
                   "over. We lost nine streets.' New ink. 'Home in Osier. The deep sleeps.'";
        if (p->choir & BELL_STAYS)
            return "'Bell at Osier, forty quiet winters. Bell gone to the palace, and the deep turned "
                   "over. We lost nine streets.' New ink. 'She sings here. The deep sleeps.'";
        return "'Bell at Osier, forty quiet winters. Bell gone to the palace, and the deep turned "
               "over. We lost nine streets.' The pen lies across a clean page.";
    case SIDE_BOLT:
        if (p->crypt & DREW_BOLT)
            return p->x > BOLT_X ? "The chain hangs loose. The west passage is open. There's a brass line on that side, too."
                                 : "The bolt is drawn. The lamp by the stairs is just the other side.";
        p->crypt |= DREW_BOLT;
        g->save = 1;
        g->sound = WOOD_LOW;
        if (p->x > BOLT_X)
            return "Clunk! The chain pulls the bolt on the far side. A second brass line shines in "
                   "the west passage. Stay on this side of the line to be safe.";
        return "Clunk! The side door swings open. There's the lamp, and the stairs. That's a much "
               "shorter way back.";
    case WEST_CHEST:
        return takeHoard(g, &g->p.crypt, WEST_HOARD, 18, SKY_GLASS, 2,
                     "18 coins and two pieces of sky glass, wrapped in a sock. The sock says "
                     "'Not treasure' on it. It was very nearly believable.",
                     "Only the sock is left. It still says 'Not treasure'.");
    case EAST_CHEST:
        return takeHoard(g, &g->p.crypt, EAST_HOARD, 26, NECTAR, 1,
                     "26 coins and a bottle of cordial, still sealed. The label says 'For whoever "
                     "gets this far. Well done. Drink something.'",
                     "The chest is empty now, apart from a very smug crab made of tin.");
    case CLASP_STAND:
        if (p->crypt & TIDE_CLASP)
            return "A list under Undertow's helmet. 'Why I Should Be Warden.' One entry. "
                   "'I am always here.' The clasp on your sleeve gives a small warm click.";
        p->crypt |= TIDE_CLASP;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "A silver clasp in the shape of a wave. It snaps onto your sleeve. Tide clasp! "
               "Each block with L1 costs half the usual stamina, rounded up.";
    default:
        return NULL;
    }
}
