#include "game.h"

// Four bits describe open ends, clockwise from north. Each puzzle packs
// twelve quarter-turn counts in a save tag. Water only crosses a matched pair.
typedef struct {
    int drains, reward;
    uint8_t pipe[PIPE_COUNT], initial[PIPE_COUNT], order[PIPE_COUNT];
} Lock;
static const Lock locks[] = {{1 << 7,
                              WEST_FLOW,
                              {0, 6, 12, 0, 10, 9, 3, 10, 0, 0, 0, 0},
                              {0, 1, 3, 0, 1, 2, 1, 0, 0, 0, 0, 0},
                              {4, 5, 1, 2, 6, 7, 0xff}},
                             {(1 << 3) | (1 << 11),
                              EAST_FLOW,
                              {0, 6, 10, 10, 10, 13, 0, 0, 0, 3, 10, 10},
                              {0, 2, 1, 0, 0, 3, 0, 0, 0, 1, 1, 1},
                              {4, 5, 1, 2, 3, 9, 10, 11, 0xff}}};
int canalCode(int side, int packed, int index) {
    const Lock *l = &locks[side];
    int k = ((packed >> (2 * index)) + l->initial[index]) & 3;
    int mask = l->pipe[index];
    return ((mask << k) | (mask >> (4 - k))) & 15;
}
int turnPipe(int packed, int index) {
    int shift = index * 2;
    return (packed & ~(3 << shift)) | ((((packed >> shift) + 1) & 3) << shift);
}
int outletMask(int side) {
    return locks[side].drains;
}

Current sendWater(int side, int packed) {
    static const int next[] = {-4, 1, 4, -1};
    int wet = 0, drains = 0, queue[PIPE_COUNT], begin = 0, end = 0;
    if (canalCode(side, packed, 4) & FACING_W) {
        wet = 1 << 4;
        queue[end++] = 4;
    }
    while (begin < end) {
        int cell = queue[begin++];
        int mask = canalCode(side, packed, cell);
        if ((cell & 3) == 3 && mask & FACING_E)
            drains |= 1 << cell;
        for (int i = 0; i < 4; i++) {
            if (!(mask & (1 << i)))
                continue;
            int to = cell + next[i];
            if ((unsigned)to >= PIPE_COUNT || (wet & (1 << to)) || (i == 1 && (cell & 3) == 3) ||
                (i == 3 && (cell & 3) == 0))
                continue;
            int other = canalCode(side, packed, to);
            if (other & (1 << ((i + 2) % 4))) {
                wet |= 1 << to;
                queue[end++] = to;
            }
        }
    }
    int need = outletMask(side);
    return (Current){wet, (drains & need) == need};
}

int neededTurns(int side, int packed, int cell) {
    for (int k = 0; k < 4; k++) {
        if (canalCode(side, packed, cell) == locks[side].pipe[cell])
            return k;
        packed = turnPipe(packed, cell);
    }
    return 0;
}

int advice(int side, int packed) {
    const Lock *l = &locks[side];
    for (int i = 0; i < PIPE_COUNT && l->order[i] != 0xff; i++) {
        int cell = l->order[i];
        if (neededTurns(side, packed, cell))
            return cell;
    }
    return -1;
}

bool validRiver(const Save *p) {
    if ((p->mill & COUNTED) && !(p->mill & REVERSED))
        return false;
    if ((p->mill & REVERSED) && (p->mill & 7) != 7)
        return false;
    for (int side = 0; side < 2; side++) {
        int code = side ? p->eastPipe : p->westPipe;
        if (!!(p->mill & locks[side].reward) != sendWater(side, code).opens)
            return false;
        for (int i = 0; i < PIPE_COUNT; i++)
            if (!locks[side].pipe[i] && ((code >> (i * 2)) & 3))
                return false;
    }
    return true;
}
static const Chapter river[] = {
    {MET_ORLA,
     {0, ORLA, "Find Orla by the mill"},
     "Orla's letter is wet. This morning the buckets on her wheel came up full of starlight. Meet "
     "her at Bellwater Falls.",
     "Cross the bridge and take the east bank path north. Look for the millwright in blue by the "
     "doorstep."},
    {EAST_FLOW,
     {0, EAST_CISTERN, "Open the east cistern"},
     "At sunrise a stone inside the wheel began to count. Five, four, three, two. It never says "
     "one.",
     "Follow the east bank north past the mill. Turn the pipes to connect the inlet on the left to "
     "both outlets on the right."},
    {WEST_FLOW,
     {0, WEST_CISTERN, "Open the west cistern"},
     "The old pipes feed the wheel from below. The mill was built over something much older than "
     "Brindlewick.",
     "Return over the bridge. Go north along the west bank. Look for a wheel opposite the paddles. "
     "Press Y for a hint."},
    {REVERSED,
     {0, PADDLE_HOUSE, "Reverse the waterwheel"},
     "Both cisterns are full. Even the river kites have stopped to listen. Turn the great wheel "
     "back.",
     "Use the door of the mill on the east bank. The wheel has a small brake by the steps."},
    {COUNTED,
     {0, FOAM_SHELF, "Listen behind the falls"},
     "Two curtains of water climb into the sky. A sound like the turning of a key comes from the "
     "head of the river.",
     "Follow the west bank all the way upstream. Listen beside the lowest step below the "
     "waterfall."},
    {0,
     {0, FOAM_SHELF, "The fifth voice"},
     "The fifth voice belongs to you. Behind the curtain of water a stair sinks into the dark.",
     "Look at the brasswork behind the waterfall. Five circles, each the same size as the village "
     "bell."}};
const Chapter *riverChapter(const Save *p) {
    const Chapter *c = river;
    while (c->condition & p->mill)
        ++c;
    return c;
}
const char *workMill(Game *g, int id) {
    Save *p = &g->p;
    if (id == ORLA) {
        if (p->mill & COUNTED)
            return "I heard you say one from here. Every little wheel in my workshop stopped. Just "
                   "for a breath.";
        if (p->mill & REVERSED)
            return "Listen at the foot of the falls. The west bank is safe. I checked it this "
                   "morning.";
        bool first = !(p->mill & MET_ORLA);
        trackQuest(g, Q_RIVER);
        p->mill |= MET_ORLA;
        g->save = 1;
        if ((p->mill & 7) == 7)
            return "Both pipes are humming! Release the brake at the mill door. Let's see if this "
                   "old river remembers.";
        if (p->mill & EAST_FLOW)
            return "One left. Follow the west bank until you're opposite our wheel. Turn the pipes "
                   "to carry the water across.";
        if (p->mill & WEST_FLOW)
            return "You filled the first pipe! The other one is up this bank. There's a tricky "
                   "fork to turn.";
        if (first)
            return sites[id].line;
        return "A stone in my wheel counts to two, then stops. Turn the pipes on each bank. Water "
               "must reach every outlet.";
    }
    if (id == WEST_CISTERN || id == EAST_CISTERN) {
        int side = id == EAST_CISTERN;
        if (p->mill & locks[side].reward)
            return sites[id].line;
        g->sluice = (Sluice){.bank = side, .cursor = 4};
        g->page = SLUICE;
        g->notice = 0;
        return NULL;
    }
    if (id == PADDLE_HOUSE) {
        if (p->mill & REVERSED)
            return "Drops of river water rise from the roof to meet the clouds.";
        if ((p->mill & 7) != 7)
            return p->mill & MET_ORLA
                       ? "The brake is stiff. Both pipes must carry water before you can turn it."
                       : sites[id].line;
        p->mill |= REVERSED;
        gainExperience(p, 20);
        g->save = 1;
        g->sound = BELL;
        g->reveal = 0;
        g->page = REVEAL;
        trackQuest(g, Q_RIVER);
        return NULL;
    }
    if (!(p->mill & REVERSED))
        return sites[id].line;
    if (p->mill & COUNTED)
        return "There's a stair down through the mountain. Far below, a city is waking up.";
    p->mill |= COUNTED;
    if (p->tracked == Q_RIVER)
        trackQuest(g, Q_LEDGER);
    gainExperience(p, 20);
    p->gold = (int)fminf(p->gold + 12, 9999);
    g->sound = TONE_LOW;
    g->save = 1;
    return "Five. Four. Three. Two. You whisper one. The lock opens on twelve bright coins and a "
           "stair. Below, a city of bells.";
}

void sluiceInput(Game *g, Cmd c) {
    Sluice *b = &g->sluice;
    int side = b->bank;
    int *code = side ? &g->p.eastPipe : &g->p.westPipe;
    unsigned hit = c.hit;
    if (!hit)
        return;
    g->sound = UI;
    if (hit & B) {
        g->page = PLAY;
        g->save = 1;
        return;
    }
    if (hit & Y) {
        b->clue = !b->clue;
        if (b->clue)
            b->cursor = advice(side, *code);
        return;
    }
    int dx = !!(hit & RIGHT) - !!(hit & LEFT);
    int dz = !!(hit & DOWN) - !!(hit & UP);
    if (dx || dz) {
        b->cursor = ((b->cursor % 4 + 4 + dx) % 4) + 4 * ((b->cursor / 4 + 3 + dz) % 3);
        b->clue = false;
        return;
    }
    if (!(hit & A) || !canalCode(side, *code, b->cursor))
        return;
    int wet = sendWater(side, *code).connected;
    *code = turnPipe(*code, b->cursor);
    Current flow = sendWater(side, *code);
    g->sound = (flow.connected & ~wet) ? SPLASH : TONE_MIDDLE;
    if (flow.opens) {
        g->p.mill |= locks[side].reward;
        gainExperience(&g->p, 15);
        train(g, CRAFT, 7);
        g->sound = CHIME;
        g->page = PLAY;
        g->save = 1;
        note(g, side ? "East cistern flowing!" : "West cistern flowing!");
    } else if (b->clue && !neededTurns(side, *code, b->cursor)) {
        b->cursor = advice(side, *code);
    }
}
void unveiling(Game *g, Cmd c) {
    if (++g->reveal == 82)
        g->sound = SPLASH;
    if (g->reveal == 171)
        g->sound = TONE_LOW;
    if ((c.hit & (A | B)) || g->reveal >= 254) {
        g->page = PLAY;
        g->notice = 0;
        g->reveal = 0;
    }
}
