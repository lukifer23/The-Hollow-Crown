#include "game.h"

// The clockwork theatre is a safe way to rehearse live combat. Only
// a completed performance writes a time, never the positions of toys.
const Act acts[ACTS] = {
    {BOLT, BOLT, 15, 9, "Copper Bolt", "A brass pup on a long spring. He only knows one trick.",
     "Step out of the red lane or guard as he leaps. Strike while he winds back up."},
    {PEAL, CHIME_KITE, 20, 12, "Peal & Chime", "Two tin kites trade shots across the ring.",
     "Keep moving sideways. Aim your bow just ahead of a kite or wait for it to stop."},
    {ROOK, ROOK, 30, 20, "The Grand Rook",
     "The clock on the palace roof once wore this splendid coat.",
     "Block the fan of sparks, jump the ring and dodge the charge. A perfect guard opens its "
     "armor."}};

int bestTime(const Save *p, int act) {
    return act == BOLT_ACT ? p->boltTime : act == KITES_ACT ? p->kiteTime : p->rookTime;
}

static void placesPlease(Game *g, bool playing) {
    Save *p = &g->p;
    resetCoach(g);
    p->x = playing ? 0 : 5.47f;
    p->z = playing ? -5.63f : -6.44f;
    p->yaw = g->face = playing ? 0 : -.69f;
    g->pitch = .197f;
    g->energy = g->mana = 100;
    g->tired = false;
    g->attack = g->cool = g->dodge = g->shield = g->invul = 0;
    g->gait = (Locomotion){0};
    g->moving = 0;
    g->y = g->vy = g->stride = 0;
    g->fight = (Fight){.focus = -1, .hand = {p->weapon, UNFOLDED, 0, 0, 0}};
    g->notice = 0;
    g->target = nearest(g);
    updateCamera(g, true);
}

static void curtain(Game *g, int result) {
    Parade show = g->parade;
    const Act *a = acts + show.act;
    show.result = result;
    show.active = false;
    placesPlease(g, false);
    g->page = PLAYBILL;
    g->sound = RUSTLE;
    if (result == PARADE_WON) {
        Save *p = &g->p;
        int *time = show.act == BOLT_ACT    ? &p->boltTime
                    : show.act == KITES_ACT ? &p->kiteTime
                                            : &p->rookTime;
        show.first = !*time;
        show.record = show.first || show.ticks < *time;
        if (show.record)
            *time = show.ticks;
        if (show.ribbons == show.initial)
            p->rosettes |= 1 << show.act;
        if (show.first) {
            show.coins = gainCoins(p, a->coins);
            gainExperience(p, a->xp);
            show.newShield = mirrorShield(p);
        }
        if (show.act == ROOK_ACT && !show.first)
            stampRematch(g, ROOK_CALL);
        g->save = 1;
        g->sound = show.newShield ? BELL : CHIME;
    }
    g->parade = show;
}
void playbill(Game *g) {
    if (g->parade.active) {
        curtain(g, PARADE_RETIRED);
        return;
    }
    if (g->p.badges != GRADUATED) {
        trackQuest(g, Q_FEN);
        note(g, "Earn four feathers to play the Parade");
        return;
    }
    if (g->bout.running) {
        note(g, "End your rematch at the hourglass first");
        return;
    }
    int act = g->parade.act;
    for (int i = 0; i < ACTS; ++i)
        if (!bestTime(&g->p, i)) {
            act = i;
            break;
        }
    g->parade = (Parade){.act = act};
    g->page = PLAYBILL;
    g->notice = 0;
}

void chooseAct(Game *g, Cmd c) {
    int act = g->parade.act;
    if (!c.hit)
        return;
    g->sound = UI;
    if (c.hit & B) {
        g->page = PLAY;
        g->target = nearest(g);
        if (g->parade.newShield)
            note(g, "Mirror shield   /   Parry to return shots");
    } else if (c.hit & (LEFT | RIGHT)) {
        g->parade = (Parade){.act = (act + (c.hit & LEFT ? ACTS - 1 : 1)) % ACTS};
    } else if (c.hit & A) {
        placesPlease(g, true);
        int count = g->opt.mode == 0 ? 5 : g->opt.mode == 1 ? 3 : 2;
        g->parade = (Parade){.active = true, .act = act, .ribbons = count, .initial = count};
        const Act *a = acts + act;
        g->enemy[CAPTAIN].hp = 0;
        for (int n = a->first; n <= a->last; ++n) {
            const Encounter *d = encounters + n;
            g->enemy[n] = (Enemy){.x = d->x,
                                  .z = d->z,
                                  .yaw = PI,
                                  .hp = d->hp,
                                  .toy = n,
                                  .wait = n == CHIME_KITE ? 97 : 24};
        }
        g->page = PLAY;
        g->fight.focus = a->first;
        g->sound = BELL;
    }
}

void paradeStep(Game *g) {
    Parade *s = &g->parade;
    if (s->ticks < 359999)
        ++s->ticks;
    if (!s->ribbons) {
        curtain(g, PARADE_LOST);
        return;
    }
    for (int i = acts[s->act].first; i <= acts[s->act].last; ++i)
        if (g->enemy[i].hp > 0)
            return;
    curtain(g, PARADE_WON);
}
