#include "conversations.h"
#include "earnings.h"
#include "game.h"
#include "remarks.h"

bool umOpen(const Save *p) { // Eight stars, and an arrow with nothing on it
    return p->topsy & EIGHTH_UP;
}
bool bunnySettled(const Save *p) {
    return p->um & (BEAT_BUNNY | NAMED_BUNNY);
}
bool umBack(const Save *p) { // The whole island's remembered
    return (p->um & ALL_BACK) == ALL_BACK;
}
bool validUm(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)UM_BITS & ~(unsigned)ASKED_UM, ASKED_UM},
                                        {(unsigned)UM_BITS & ~(unsigned)(ASKED_UM | SAW_UM), SAW_UM},
                                        {ALL_BACK, MET_WHATSERNAME},
                                        {SAW_CUPBOARD, ALL_BACK},
                                        {FOUND_NINTH | SAW_BUNNY, SAW_CUPBOARD},
                                        {HAS_LABEL | BEAT_BUNNY | NAMED_BUNNY, SAW_BUNNY},
                                        {NINTH_UP, FOUND_NINTH}};
    unsigned k = p->um;
    if (k & ~(unsigned)UM_BITS || (k && !umOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BEAT_BUNNY && k & NAMED_BUNNY) || (k & HAS_LABEL && bunnySettled(p)) || (k & BUTTONS_FOUND && !bunnySettled(p)))
        return false; // One or the other, and it's wearing the label
    if (!k && p->tracked == Q_UM && !hasLead(p, Q_UM))
        return false;
    return (p->area != UM || k & SAW_UM) && (p->area != BACK_CUPBOARD || k & SAW_CUPBOARD);
}
bool umSiteOpen(const Save *p, int site) {
    if (site == BUNNY_FRIEND || site == BUTTON_TIN)
        return bunnySettled(p);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought about the empty arrow"},
                            "Eight stars. There's one arrow left on the signpost, and there's nothing on it. It isn't rubbed out. It's just that nobody can remember.",
                            "Nought is on the first of the Starless Isles, by the teapot. Rime's lamp takes you."};
static const Chapter fly = {1, {0, POT_WHEEL, "Fly to... um"},
                            "Nought painted that arrow, and can't remember what it said. So that's what it's called. Um.",
                            "Climb aboard the teapot and take the big spoon. Say 'um'."};
static const Chapter lady = {1, {0, WHATSERNAME, "Talk to somebody gray"},
                             "It's an island, and all the color has gone out of it. There's a lady with a list. She's looking at you as if she nearly knows you.",
                             "She's just up the path from the teapot. She's the one with the piece of paper."};
#define PAIR "The island's forgotten itself. There are eight big cards on the grass, face down. Two the same, and a bit of it comes back."
#define CARD(i) {1, {0, UM_CARD + i, "Find two cards the same"}, PAIR, "Turn one over, then another. If they don't match they turn back, so try and remember. Your needle remembers, too."}
static const Chapter cards[UM_CARDS] = {CARD(0), CARD(1), CARD(2), CARD(3), CARD(4), CARD(5), CARD(6), CARD(7)};
static const Chapter door = {1, {0, CUPBOARD_DOOR, "Look in the cupboard"},
                             "Kites, boats, trains and cake! It's all come back. And there's a cupboard at the north end. Nobody remembers putting it there.",
                             "The cupboard is at the north end of the island. Give the door a good pull."};
#define BOX(i) {1, {0, LOST_BOX + i, "Follow the giggling"}, "It's much bigger inside. Somebody's giggling in one of the boxes. When you're close, it tells you that you're warm.", "Open the boxes. COLD is a long way off, WARMER is closer, and HOT is very close."}
static const Chapter boxes[LOST_BOXES] = {BOX(0), BOX(1), BOX(2), BOX(3), BOX(4)};
static const Chapter tell = {1, {0, NOUGHT, "Bring number nine home"},
                             "Number nine went FIRST. All the others only followed it. Then nobody looked to see who was in front.",
                             "Go back out through the cupboard door, then take the teapot's big spoon to Nought's."};
static const Chapter done = {0, {0, -1, "Nine stars over Brindlewick"},
                             "Nine. That's all of them, and the first one's back in front. The arrow says UM now. Nought painted it on, so that nobody forgets.",
                             "The teapot will take you back to Um any time. They remember you."};
#undef PAIR
#undef CARD
#undef BOX
// clang-format on
const Chapter *umChapter(const Save *p) {
    unsigned k = p->um;
    return !(k & ASKED_UM)          ? &ask
           : !(k & SAW_UM)          ? &fly
           : !(k & MET_WHATSERNAME) ? &lady
           : !umBack(p)             ? cards
           : !(k & SAW_CUPBOARD)    ? &door
           : !(k & FOUND_NINTH)     ? boxes
           : !(k & NINTH_UP)        ? &tell
                                    : &done;
}
static bool isBack(const Save *p, int card) {
    return p->um >> (3 + umCards[card]) & 1;
}
static int partner(int card) {
    for (int i = 0; i < UM_CARDS; i++)
        if (i != card && umCards[i] == umCards[card])
            return i;
    return card;
}
static int nextCard(const Game *g) { // The needle's got a good memory. It only helps with what you've seen
    const UmTrip *s = &g->um;
    if (s->up[0] && !s->up[1] && s->seen >> partner(s->up[0] - 1) & 1)
        return partner(s->up[0] - 1);
    if (!s->up[0] || s->up[1])
        for (int i = 0; i < UM_CARDS; i++)
            if (!isBack(&g->p, i) && s->seen >> i & 1 && s->seen >> partner(i) & 1)
                return i;
    for (int i = 0; i < UM_CARDS; i++)
        if (!isBack(&g->p, i) && !(s->seen >> i & 1))
            return i;
    for (int i = 0; i < UM_CARDS; i++)
        if (!isBack(&g->p, i) && s->up[0] != i + 1)
            return i;
    return 0;
}
static const Chapter *stepNow(const Game *g) {
    const Chapter *c = umChapter(&g->p);
    if (c == cards)
        return cards + nextCard(g);
    if (c == boxes)
        for (int i = 0; i < LOST_BOXES; i++)
            if (!(g->um.opened >> i & 1))
                return boxes + i;
    return c;
}
const Task *umNow(const Game *g) {
    const Chapter *c = stepNow(g);
    return c != umChapter(&g->p) && sites[c->task.site].area == g->p.area ? &c->task : NULL;
}
const Task *umTask(const Save *p, int quest) {
    bool here = p->area == UM || p->area == BACK_CUPBOARD;
    if (quest != Q_UM || completed(p, Q_UM))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!umOpen(p))
        return here ? roadTo(p->area, STARLESS) : topsyTask(p, Q_TOPSY);
    const Task *next = &umChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const char *umHint(const Game *g, int quest) {
    const Task *t = umTask(&g->p, quest);
    const Chapter *c = umChapter(&g->p);
    if ((g->p.area == UM || g->p.area == BACK_CUPBOARD) && (!t || t->site != c->task.site))
        return g->p.area == UM ? "The teapot is parked at the south end. It'll take you back to Nought's." : "The cupboard door is at the south end, where the light's coming in.";
    return t && t->site == c->task.site ? stepNow(g)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *said) {
    g->p.um |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_UM);
    return said;
}
const char *noughtUm(Game *g) {
    Save *p = &g->p;
    unsigned k = p->um;
    if (!umOpen(p) || g->isle.hid || g->teapot.rising || g->sea.rising || g->play.rising || g->topsy.rising)
        return NULL;
    if (!(k & ASKED_UM))
        return learn(g, ASKED_UM, GUEST_CALL, "One arrow's got nothing on it. I painted it myself. It said... um. It's on the tip of my tongue! Big spoon. Just say 'um', and see where it goes.");
    if (!(k & SAW_UM))
        return "The big spoon will ask you where to. Say Um. It's more of a feeling than a place.";
    if (!(k & FOUND_NINTH))
        return "I keep counting them. I get to eight, and then I get a feeling. As if I'd left the bath running.";
    if (!(k & NINTH_UP)) {
        gainExperience(p, 150);
        g->um.rising = RISING_TICKS;
        return learn(g, NINTH_UP, BELL, "YOU! You went first! We all followed you, and nobody looked to see who was in FRONT. Oh, I am sorry. Up you go. Nine. That's EVERYBODY.");
    }
    return NULL;
}
static const char *whatsername(Game *g) {
    static const char *const after[] = {"I remembered! It's WHATSERNAME. I had it right the whole time. I'd only forgotten that I knew.", "We had a parade every Tuesday. I think you'd better come. Is it Tuesday?",
                                        "I've written everything down now. I've written down where I put what I wrote it on, too."};
    static const char *const left[] = {"There's more, isn't there? I can feel it. It's like a tooth.", "Oh! THAT! How could anybody forget THAT? What else is there?", "I'm sure there was something that went round and round. Or was it flat? Or was it cake?"};
    unsigned k = g->p.um;
    g->sound = CHIME;
    if (!(k & MET_WHATSERNAME))
        return learn(g, MET_WHATSERNAME, GUEST_CALL, "Hello, er... you. I'm Whatsername. I made a list of everything here, and now I can't read it. Would you turn over the cards? I think they're US.");
    if (umBack(&g->p))
        return REMARK(g->um.line.found, after);
    if (!(k & ALL_BACK))
        return "Two the same, and you get a bit of us back. If they're different, they turn over again. Try and remember! Somebody ought to.";
    return REMARK(g->um.line.lost, left);
}
static const char *doohickey(Game *g) {
    static const char *const gray[] = {"I'm Doohickey. I mend things. This is a... it goes on the... you turn it, and then it's MENDED. I think.", "I've mended this four times. I'd forgotten that it wasn't broken."};
    static const char *const color[] = {"It's a TRAIN WHISTLE! I've been trying to put it on a chair!", "I've got a drawer full of bits. They're all off something. Everything's off something, if you go back far enough."};
    Save *p = &g->p;
    unsigned k = p->um;
    g->sound = UI;
    if (k & HAS_LABEL)
        return "Stand by the sign in the cupboard, and read it out nice and loud. I'd want somebody to, if it was mine.";
    if (k & SAW_BUNNY && !bunnySettled(p))
        return learn(g, HAS_LABEL, CHIME, "A big dusty thing with EARS? Hold on. I've had this in my drawer for years. It's a label. It came off somebody. It says FLOPS. You'd better have it.");
    return umBack(p) ? REMARK(g->um.line.whistle, color) : REMARK(g->um.line.mending, gray);
}
static const char *soAndSo(Game *g) {
    static const char *const gray[] = {"Haven't we met? We have! No. Was it you with the hat? Or was it the hat? I'm Mr. So-and-So. It'll come to me.", "I came out here to do something. I've been out here since Thursday. It was a different Thursday."};
    static const char *const color[] = {"I remember the hat! It was MY hat. I took it off to say hello, and forgot to say hello. Hello!", "I remember why I came outside! It was to look at the kites. Well. There they are. Good."};
    g->sound = UI;
    return umBack(&g->p) ? REMARK(g->um.line.hat, color) : REMARK(g->um.line.thursday, gray);
}

// ---- Eight cards. They never cheat, and they never move
static const char *card(Game *g, int i) {
    static const char *const one[UM_KINDS] = {"A kite   /   There's another one somewhere", "A boat   /   There's another one somewhere", "A train   /   There's another one somewhere", "A cake   /   There's another one somewhere"};
    static const char *const other[UM_KINDS] = {"This one's a kite   /   Not the same. Never mind", "This one's a boat   /   Not the same. Never mind", "This one's a train   /   Not the same. Never mind", "This one's a cake   /   Not the same. Never mind"};
    static const char *const same[UM_KINDS] = {"Two kites! The hill goes green, all the way up, and there's a wind. 'KITES!' says somebody. 'We had KITES!'", "Two boats! The pond goes blue, with a noise like a sip. 'We used to have RACES,' says somebody. 'I always came fourth!'",
                                               "Two trains! There's a whistle, and the track goes shiny, and round it comes. It's only a hundred years late.", "Two cakes! Everything on that side goes pink. It smells of jam. 'It was somebody's BIRTHDAY,' says somebody. 'It was EVERYBODY'S.'"};
    static const char *const kept[UM_KINDS] = {"It's a kite. It's staying a kite.", "It's a boat. If you put your ear to it, you can hear a pond.", "It's a train. It's right on time.", "It's a cake. Somebody's licked it. It's only a picture."};
    UmTrip *s = &g->um;
    Save *p = &g->p;
    int kind = umCards[i];
    g->sound = UI;
    if (isBack(p, i))
        return kept[kind];
    if (!(p->um & MET_WHATSERNAME))
        return "It's a very big card, face down in the grass. There's a lady up the path who looks as if she'd know about it. Nearly.";
    if (s->up[1]) { // You needn't wait for the last two
        for (int k = 0; k < 2; k++)
            s->turning[s->up[k] - 1] = CARD_TURN, s->up[k] = 0;
        s->hold = 0;
    }
    if (s->up[0] == i + 1) {
        note(g, one[kind]);
        return NULL;
    }
    s->seen |= 1u << i;
    s->turning[i] = CARD_TURN;
    if (!s->up[0]) {
        s->up[0] = i + 1;
        g->sound = TONE_LOW;
        note(g, one[kind]);
        return NULL;
    }
    if (umCards[s->up[0] - 1] != kind) {
        s->up[1] = i + 1;
        s->hold = CARD_TICKS;
        s->tries++;
        note(g, other[kind]);
        return NULL;
    }
    s->up[0] = 0;
    s->bloom[kind] = BLOOM_TICKS;
    gainExperience(p, 15);
    learn(g, KITES_BACK << kind, TRUE_NOTE, NULL);
    return umBack(p) ? "Two the same, and that's the LAST of it! The whole island goes pink and green and blue. Whatsername gives you a cap. It's got a propeller on." : same[kind];
}

// ---- Five boxes, and somebody trying not to giggle
static const char *lostBox(Game *g, int i) {
    static const char *const what[LOST_BOXES] = {"Odd socks. Hundreds! 'COLD!' says somebody, a long way off. Then there's a giggle.", "Every button that ever rolled away. 'WARMER!' says somebody. 'I mean, nothing! I'm not here!'",
                                                 "Birthday cards, for everybody. Nobody sent them. 'HOT!' says somebody. 'Oh! You're HOT! Oh, I can't bear it!'", NULL, "Umbrellas, all of them open. That's how they got in. 'Colder,' says somebody. It sounds a bit sad about it."};
    UmTrip *s = &g->um;
    s->opened |= 1u << i;
    g->sound = RUSTLE;
    if (i != STAR_BOX)
        return what[i];
    if (g->p.um & FOUND_NINTH) {
        g->sound = UI;
        return "It's empty, and it's still warm. There's a ticket in the bottom. It says 1.";
    }
    gainExperience(&g->p, 65);
    return learn(g, FOUND_NINTH, TRUE_NOTE, "'You came!' says number nine. 'For ME? I went FIRST. I got the best place. Then nobody came, and I thought, I must be REALLY good at this.'");
}

// ---- The Dust Bunny. It's been at the back for a very long time
static void settle(Game *g, unsigned how, const char *said) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = DUST_FOES; n < DUST_END; n++)
        if (g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    g->um.under = g->um.dizzy = 0;
    p->um = (p->um | SAW_BUNNY | how) & ~(unsigned)HAS_LABEL;
    bookmark(g, LEAF_BUNNY);
    gainExperience(p, 100);
    giveCoins(g, 70);
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", said);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
bool dustFoe(int n) {
    return n >= DUST_FOES && n < DUST_END;
}
void wakeDust(Game *g) {
    UmTrip *s = &g->um;
    s->dizzy = s->out = s->dives = s->pops = 0, s->paid = 0;
    s->under = 1;
    for (int n = DUST_FOES; n < DUST_END; n++) {
        const Encounter *e = encounters + n;
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = e->hp, .yaw = PI, .state = PATROL};
        if (g->p.area != BACK_CUPBOARD || bunnySettled(&g->p))
            g->enemy[n].hp = 0, s->under = 0;
    }
}
int dustBlow(Game *g, int n, int amount) {
    UmTrip *s = &g->um;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != DUST_BUNNY)
        return amount;
    if (s->under) { // Out it comes
        s->under = 0;
        s->out = 0;
        s->pops++;
        s->dizzy = g->enemy[n].stun = BUNNY_DIZZY;
        g->sound = WHIRL;
        note(g, "Out it comes, all dizzy!   /   Now!");
        return amount > 5 ? amount / 4 : 1;
    }
    return s->dizzy ? amount + amount / 2 : amount > 3 ? amount / 2 : 1;
}
void dustWon(Game *g, int n) {
    g->enemy[n].drive = g->enemy[n].wave = 0;
    if (encounters[n].kind == DUST_BUNNY) {
        settle(g, BEAT_BUNNY, "There's a label under all that. FLOPS");
        return;
    }
    bookmark(g, LEAF_FLUFF);
    unsigned bit = 1u << (n - DUST_FOES);
    if (!(g->um.paid & bit))
        gainExperience(&g->p, 4), g->save = 1;
    g->um.paid |= bit;
    g->sound = CHIME;
    note(g, "Pouf!   /   It's gone up your nose");
}
void bunnyMood(Game *g, int n, float d) { // A big hop, and then three lumps of fluff
    Enemy *e = g->enemy + n;
    e->pulse = 0;
    e->move = e->attacks % 2 ? BLOTS : 0;
    (void)d;
}
static void underTheRug(Game *g) {
    static const int order[] = {1, 0, 2, 1, 2, 0};
    UmTrip *s = &g->um;
    Enemy *e = g->enemy + BUNNY_FOE;
    if (e->hp <= 0 || bunnySettled(&g->p)) {
        s->under = s->dizzy = 0;
        return;
    }
    if (s->under) {
        e->x = dustRugs[s->under - 1].x, e->z = dustRugs[s->under - 1].z;
        e->stun = 2; // Holding its breath
        e->wind = e->drive = e->wave = 0;
    } else if (s->dizzy) {
        s->dizzy--;
        e->stun = s->dizzy;
        e->wind = e->drive = e->wave = 0;
        if (s->pops < 3 && e->hp * 3 <= encounters[BUNNY_FOE].hp * (3 - s->pops)) { // That's quite enough of that
            s->dizzy = e->stun = 0;
            g->sound = WEIGHT;
            note(g, "It's shaken itself off   /   Mind the hop!");
        }
    } else if (++s->out > BUNNY_OUT && !e->wind && !e->drive) {
        s->under = 1 + order[s->dives++ % COUNT(order)];
        g->sound = RUSTLE;
        note(g, "It's gone under a rug   /   Look for the ears");
    }
}
static const char *dustSign(Game *g) {
    Save *p = &g->p;
    if (bunnySettled(p)) {
        g->sound = UI;
        return "It used to say DANGER. Now it says FLOPS LIVES HERE, and there's a drawing. It's got one ear up.";
    }
    if (p->um & HAS_LABEL) {
        settle(g, NAMED_BUNNY, "It's called Flops. It always was");
        return "'FLOPS!' you shout. All the dust falls off, and there's a rabbit. 'That's ME,' it says, very small. 'Somebody SEWED that.' You put its label back on.";
    }
    p->um |= SAW_BUNNY;
    bookmark(g, LEAF_BUNNY);
    g->save = 1;
    g->sound = TONE_LOW;
    return "DANGER past the gold line. There's a Dust Bunny, and it's a BIG one. You never need to go. Ask Doohickey if anybody's lost one.";
}

const char *umVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= UM_CARD && site < UM_CARD + UM_CARDS)
        return card(g, site - UM_CARD);
    if (site >= LOST_BOX && site < LOST_BOX + LOST_BOXES)
        return lostBox(g, site - LOST_BOX);
    switch (site) {
    case UM_POT:
        openPotChoice(g);
        return NULL;
    case WHATSERNAME:
        return whatsername(g);
    case DOOHICKEY:
        return doohickey(g);
    case SOANDSO:
        return soAndSo(g);
    case CUPBOARD_DOOR:
        if (!umBack(p))
            return g->sound = UI, "It's a cupboard, on a hill, with nothing round it. It won't open. There's a card on it that says IT'LL COME TO YOU.";
        enter(g, BACK_CUPBOARD, 0, -18.6f);
        g->p.yaw = g->face = 0;
        if (!(p->um & SAW_CUPBOARD))
            learn(g, SAW_CUPBOARD, TRUE_NOTE, NULL), note(g, "It's much bigger inside   /   Somebody giggled");
        wakeDust(g);
        g->sound = WHIRL;
        return NULL;
    case CUPBOARD_OUT:
        enter(g, UM, 0, 10.6f);
        g->p.yaw = g->face = PI;
        g->sound = WHIRL;
        return NULL;
    case DUST_SIGN:
        return dustSign(g);
    case BUNNY_FRIEND: {
        static const char *const words[] = {"'I was somebody's favorite,' says Flops. 'I think I still am. I think they just grew up and didn't know where I'd got to.'", "Flops leans on you. You've got dust all down one side now. It doesn't matter a bit."};
        g->sound = CHIME;
        return REMARK(g->um.line.flops, words);
    }
    case BUTTON_TIN: {
        if (p->um & BUTTONS_FOUND)
            return g->sound = UI, "There's one button left in it. It's the spare. You always leave the spare.";
        const char *wait = packFind(p, 55, SKY_GLASS, 2,
                                    "There's something shiny in it, but your bag is full. It'll keep.");
        if (wait)
            return g->sound = UI, wait;
        p->um |= BUTTONS_FOUND;
        g->save = 1;
        g->sound = CHIME;
        return "It's the button tin! Every house has one, and this is where it is. 55 coins, two bits of sky glass, and something that might be a tooth.";
    }
    }
    return NULL;
}
void umTick(Game *g) {
    UmTrip *s = &g->um;
    if (g->page != PLAY && g->page != TALK)
        return;
    for (int i = 0; i < UM_CARDS; i++)
        s->turning[i] -= s->turning[i] > 0;
    for (int i = 0; i < UM_KINDS; i++) // It doesn't wait for anybody to stop talking
        s->bloom[i] -= s->bloom[i] > 0;
    if (g->page != PLAY)
        return;
    s->rising -= s->rising > 0;
    if (s->hold && !--s->hold) // Over they go again
        for (int k = 0; k < 2; k++)
            s->turning[s->up[k] - 1] = CARD_TURN, s->up[k] = 0;
    if (g->p.area == BACK_CUPBOARD)
        underTheRug(g);
}
