#include "game.h"
#include "conversations.h"

enum { ALL_RAN = CHASES * RAN_OFF, HOUR = 60 * MINUTE_TICKS };
static int ran(const Save *p) {
    return p->isles / RAN_OFF & 3;
}
int gamesWon(const Save *p) {
    return p->isles >> GAMES_WON & 127;
}
int starsFound(const Save *p) {
    return !!(p->isles & FOUND_SNEEZER) + !!(p->isles & FOUND_HIGH) + (ran(p) == CHASES);
}
bool validIsles(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)ISLES_BITS & ~(unsigned)ASKED_YARA, ASKED_YARA},
                                        {LIT_HOMEWARD, LAMP_BITS},
                                        {ON_ISLE, LIT_HOMEWARD},
                                        {MET_NOUGHT, ON_ISLE},
                                        {HEARD_COUNT, MET_NOUGHT},
                                        {FOUND_SNEEZER | FOUND_HIGH | ALL_RAN, HEARD_COUNT},
                                        {STARS_UP, FOUND_SNEEZER | FOUND_HIGH | ALL_RAN},
                                        {LOOKED_UP, STARS_UP},
                                        {127u << GAMES_WON, LOOKED_UP}};
    unsigned k = p->isles;
    if (k & ~(unsigned)ISLES_BITS)
        return false;
    if (!k)
        return p->area != STARLESS && (p->tracked != Q_STARS || hasLead(p, Q_STARS));
    if (!journeyDone(p) || !(p->snow & WOKE_RIME))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    return p->area != STARLESS || k & ON_ISLE;
}
bool islesOpen(const Save *p, int site) {
    unsigned k = p->isles;
    if (site == HOMEWARD_LAMP)
        return k & ASKED_YARA;
    if (site == SNEEZY_BUCKET)
        return (k & HEARD_COUNT) && !(k & FOUND_SNEEZER);
    if (site == HIGH_STAR)
        return (k & HEARD_COUNT) && !(k & FOUND_HIGH);
    if (site >= RUNAWAY && site < RUNAWAY + CHASES)
        return (k & HEARD_COUNT) && ran(p) == site - RUNAWAY;
    if (site == GAME_SPOT + 4) // The same bucket, with nobody in it
        return k & FOUND_SNEEZER;
    if (site == GAME_SPOT + 5) // Somebody is laughing right in front of it
        return ran(p) == CHASES;
    if (site == LAST_STAR)
        return !(k & STARS_UP);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, YARA, "Ask Yara about the gap in the stars"},
                            "Rime keeps looking up at night. Not at the stars. At the bit where there aren't any.",
                            "Yara is outside the red lodge, uphill from the pass on the White Spine."};
static const Chapter parts[] = {
    {1, {0, ONDRA, "Ask Ondra for a lamp ring"}, "Rime found islands up there, and nearly didn't find her way home. She wants a lamp to steer by. It'll take three friends.",
     "Ondra is at the forge in Emberfall. The waybells will take you most of the way."},
    {1, {0, MARRAM, "Ask Marram for a glass"}, "Ondra is making doors that open. She gave me her best ring, and told me not to tell the doors.",
     "Marram is by the kiln on the Glass Coast."},
    {1, {0, NOD, "Ask Nod for a wick"}, "Everybody I know is building something. They all stopped to look for a present for a dragon.",
     "Nod is by the door in Hushwater. Whisper."}};
static const Chapter light = {1, {0, HOMEWARD_LAMP, "Light Rime's lamp"},
                              "A ring, a glass and a wick. All it wants now is somewhere to hang, and somebody to light it.",
                              "The pole is on the White Spine, a few steps from Rime's nest, east of the lake."};
static const Chapter fly = {1, {0, HOMEWARD_LAMP, "Fly with Rime"},
                            "It's lit. You can see it from anywhere. Rime says, 'Well? Get ON.'",
                            "Press A at the lamp by Rime's nest. She does the flying."};
static const Chapter nought = {1, {0, NOUGHT, "Find somebody to talk to"},
                               "There aren't any stars, and I hardly weigh anything. I jumped, and I was up there long enough to have a think.",
                               "Jump from stone to stone, going north. If you miss, a cloud puts you back. It doesn't mind."};
static const Chapter count = {1, {0, LAST_STAR, "Talk to the last star"},
                              "Somebody called Nought lives in a tea cozy and looks after one small star. It has its hands over its eyes. It's counting.",
                              "It's sitting on the stool, next to Nought's house. Speak up. It's concentrating."};
static const Chapter hunt[] = {
    {1, {0, SNEEZY_BUCKET, "Find the star that sneezes"}, "They never went OUT. They're playing hide-and-seek. They've been waiting three hundred years for somebody to come and find them.",
     "There's a bucket on the island to the west. Jump across, then press A by the bucket."},
    {1, {0, HIGH_STAR, "Find the star up high"}, "One of them was under a bucket. It has given all the rivets names.",
     "Go north. Stand under the bent post and press Y. You hardly weigh anything, so jump high."},
    {1, {0, RUNAWAY, "Catch the one that giggles"}, "Two found. The last one can't keep still, and it can't keep quiet.",
     "Go east. Every time you get close it runs to the next island. There are only three."}};
static const Chapter found = {1, {0, LAST_STAR, "Tell it they're all found"},
                              "That's everybody! The one on the stool still has its eyes shut. Somebody ought to tell it.",
                              "It's on the stool, by the tea cozy, in the middle."};
static const Chapter lookUp = {1, {0, ISLE_FLIGHT, "Fly home and look up"},
                               "All four of them went up, holding hands. Nought says that the best place to see them from is home.",
                               "Rime is waiting at the south end, by the lantern."};
static const Chapter done = {0, {0, -1, "Four new stars over Brindlewick"},
                             "There are four stars in the gap now. The rest are hiding on the other islands, and they're very pleased with themselves.",
                             "Rime will take you back for another game any time. She's by the lamp."};
// clang-format on
static const Chapter *partsChapter(const Save *p) {
    return parts + (!(p->isles & GOT_RING) ? 0 : !(p->isles & GOT_GLASS) ? 1 : 2);
}
const Chapter *islesChapter(const Save *p) {
    unsigned k = p->isles;
    if (!(k & ASKED_YARA))
        return &ask;
    if ((k & LAMP_BITS) != LAMP_BITS)
        return partsChapter(p);
    if (!(k & HEARD_COUNT))
        return !(k & LIT_HOMEWARD) ? &light : p->area != STARLESS ? &fly : !(k & MET_NOUGHT) ? &nought : &count;
    if (k & LOOKED_UP)
        return &done;
    if (p->area != STARLESS)
        return &fly;
    if (k & STARS_UP)
        return &lookUp;
    if (!(k & FOUND_SNEEZER))
        return hunt;
    if (!(k & FOUND_HIGH))
        return hunt + 1;
    if (ran(p) < CHASES) {
        static Chapter chase;
        chase = hunt[2];
        chase.task.site = RUNAWAY + ran(p);
        return &chase;
    }
    return &found;
}
// NULL when it's somebody else's business.
const Task *islesTask(const Save *p, int quest) {
    static const Task back = {0, ISLE_FLIGHT, "Fly home with Rime"};
    bool mine = quest == Q_STARS && !completed(p, Q_STARS);
    if (p->area == STARLESS && !mine)
        return &back;
    if (!mine)
        return NULL;
    const Task *next = &islesChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const char *islesHint(const Game *g, int quest) {
    const Task *t = islesTask(&g->p, quest);
    const Chapter *c = islesChapter(&g->p);
    if (g->p.area == STARLESS && (quest != Q_STARS || t->site != c->task.site))
        return "Rime is waiting at the south end, by the lantern. If you miss a jump, a cloud puts you back.";
    return t && t->site == c->task.site ? c->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.isles |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_STARS);
    return line;
}
static bool shared(const Save *p) {
    return p->table & SHARED_DAWN;
}
// Something to say about a lamp, from anybody who has something to give to it.
const char *lampWords(Game *g, int site) {
    const Save *p = &g->p;
    unsigned k = p->isles;
    if (!journeyDone(p) || !(p->snow & WOKE_RIME))
        return NULL;
    if (site == YARA && !(k & ASKED_YARA))
        return learn(g, ASKED_YARA, GUEST_CALL,
                     "Rime keeps looking up. Not at the stars. At the bit where there AREN'T any. She's packed a lunch! She'll want a lamp up here, to get home by.");
    if (site == YARA && !(k & LIT_HOMEWARD))
        return (k & LAMP_BITS) == LAMP_BITS ? "That's a proper lamp. The pole's by her nest. You do the honors. I can't, I've got rope in both hands. I've always got rope in both hands."
                                            : "A ring from Ondra, a glass from Marram and a wick from Nod. They're all busy building. Say it's for a dragon. People find the time.";
    if (site == YARA && !(k & LOOKED_UP))
        return "You went UP there? With no rope? Did you hold on? Did SHE hold on? I'm coming next time. I'm bringing all the rope.";
    if (!(k & ASKED_YARA))
        return NULL;
    if (site == ONDRA && !(k & GOT_RING))
        return learn(g, GOT_RING, TRUE_NOTE, "Doors! The whole city wants doors that OPEN, for a change. A lamp ring? For a DRAGON? Here. It's the best one I've got. Don't tell the doors.");
    if (site == MARRAM && !(k & GOT_GLASS))
        return learn(g, GOT_GLASS, TRUE_NOTE, "Two thousand windows they want in King's Rest, now that there's something to look at. For a dragon? Have this one. It's got a seagull in it. Don't ask.");
    if (site == NOD && !(k & GOT_WICK))
        return learn(g, GOT_WICK, TRUE_NOTE, "We're knitting King's Rest a blanket. We've done two streets. A wick? For a dragon? Here. It's our softest wool. Nobody has ever shouted at it.");
    return NULL;
}

// Hiding places. Six for anybody to look in, and three of them have a star in when there's a game on.
static const char *const nobody[GAME_SPOTS] = {
    "You look behind the mushroom. There's a smaller mushroom. It was hoping you wouldn't notice.",
    "You look down the boot. It's a very long way to the toe. It says 'hello' back, but that's just boots.",
    "Under the mat there's a key, a second mat, and a note. 'THE DOOR ISN'T LOCKED. IT'S A TEA COZY.'",
    "The wheelbarrow is full of nothing. It's the good stuff. Nought has been saving it.",
    "Under the bucket somebody has drawn a very small house, with rivets for windows.",
    "You look through the stone. On the other side there's you, looking through a stone."};
static const char *const peeped[GAME_SPOTS] = {
    "'FOUND me!' It was standing behind the mushroom with a hat on, being a mushroom. It was VERY good.",
    "'FOUND me!' It slides out of the boot, feet first. It says that the toe is lovely and warm.",
    "'FOUND me!' It was under the mat, being extremely flat. It goes 'pop' and it's round again.",
    "'FOUND me!' It was in the wheelbarrow, under all the nothing.",
    "'FOUND me!' The same bucket again! It says it can't help it. It misses the rivets.",
    "'FOUND me!' It was looking at you through the stone the whole time. It thought that you'd NEVER see."};
int hidingNow(const Game *g) {
    return __builtin_popcount(g->isle.hid);
}
static void newGame(Game *g) {
    unsigned roll = (unsigned)(gamesWon(&g->p) * 37 + g->p.sunrises * 11 + g->tick) * 2654435761u >> 7;
    g->isle.hid = 0;
    while (hidingNow(g) < HIDING) {
        g->isle.hid |= 1u << roll % GAME_SPOTS;
        roll = roll / 5 + 7;
    }
}
static const char *searchSpot(Game *g, int i) {
    if (!(g->isle.hid >> i & 1))
        return nobody[i];
    g->isle.hid &= ~(1u << i);
    g->isle.spotted = 1;
    g->isle.lastSpot = i;
    g->sound = TRUE_NOTE;
    if (!g->isle.hid) {
        if (gamesWon(&g->p) < 127)
            g->p.isles += 1u << GAMES_WON;
        g->save = 1;
    }
    return peeped[i];
}
static const char *noughtSays(Game *g) {
    const Save *p = &g->p;
    unsigned k = p->isles;
    const char *skyful = noughtSkyful(g);
    if (skyful)
        return skyful;
    const char *um = noughtUm(g);
    if (um)
        return um;
    const char *topsy = noughtTopsy(g);
    if (topsy)
        return topsy;
    const char *play = noughtPlay(g);
    if (play)
        return play;
    const char *wave = noughtWave(g);
    if (wave)
        return wave;
    const char *pot = noughtPot(g);
    if (pot)
        return pot;
    if (!(k & MET_NOUGHT))
        return learn(g, MET_NOUGHT, GUEST_CALL,
                     "Shh! It's counting. I'm Nought. I look after the last star. It shut its eyes to count up to ten, three hundred years ago. It's never been good at ten.");
    if (!(k & HEARD_COUNT))
        return "Go on, say hello to it. It's on the stool. It won't bite. It won't look, either. It's very strict with itself.";
    if (!(k & STARS_UP))
        return !(k & FOUND_SNEEZER)  ? "I'm not allowed to help. But if I was a bucket, on the island to the WEST, I'd do something about that sneeze."
               : !(k & FOUND_HIGH) ? "I'm not allowed to help. Have you noticed that nobody ever looks UP? There's a tall bent post on the north island. I'm only saying."
               : ran(p) < CHASES     ? "I'm not allowed to help. But that giggling is coming from the EAST, and it's going to run out of islands."
                                   : "That's all of them! Well, don't tell ME. Tell the one with its hands over its eyes.";
    if (!(k & LOOKED_UP))
        return "Look at that. Four! There used to be a skyful. The rest are on the other islands, being smug. That's for another day. Go home, love, and look up.";
    if (g->isle.hid)
        return hidingNow(g) == HIDING ? "Three of them, hiding. They've been practicing. I'm not allowed to help. I'm not even allowed to look at that boot."
                                      : hidingNow(g) == 2 ? "Two to go. I can hear somebody trying not to breathe. They don't even NEED to breathe."
                                                          : "One left! It's always the same one. It isn't always the same place.";
    newGame(g);
    g->sound = BIRD;
    return gamesWon(p) ? "They were HOPING you'd come. Off they go! Three of them, hiding. Any stone will do, so look behind everything."
                       : "Fancy a game? They pop down every time they hear Rime. Three of them, hiding, and no running off this time. Look behind everything.";
}
static const char *starSays(Game *g) {
    unsigned k = g->p.isles;
    if (!(k & MET_NOUGHT))
        return "'...seven, eleventy, nine, nine AGAIN...' It has its hands over its eyes. Somebody by the tea cozy is waving at you to come over.";
    if (!(k & HEARD_COUNT))
        return learn(g, HEARD_COUNT, TONE_LOW,
                     "'...seven, eleventy, nine... Oh! Are you PLAYING? They're all hiding. They're REALLY good. I'm not allowed to look till I get to ten. YOU look!'");
    if (starsFound(&g->p) < HIDING)
        return starsFound(&g->p) ? "'...nine, nine and a bit... Was that somebody being FOUND? I heard a FOUND! Don't tell me! I'm nearly at ten!'"
                                 : "'...nine, nine and a half, nine and a half AGAIN...' It's trying ever so hard.";
    gainExperience(&g->p, 60);
    g->isle.rising = RISING_TICKS;
    return learn(g, STARS_UP, BELL, "'You found them ALL? Then I can STOP?' It opens its eyes. It had forgotten how big everything is. 'TEN!' it says. 'It was TEN! It was next to nine!'");
}
static void homeUnderStars(Game *g) {
    enum { LATE = 16 * HOUR }; // Ten at night
    Save *p = &g->p;
    if (p->clock < LATE)
        passTime(p, LATE - p->clock);
    enter(g, FIELD, 0, -29.5f);
    g->p.yaw = g->face = 0;
    g->pitch = -.16f;
    if (!(p->isles & LOOKED_UP)) {
        p->isles |= LOOKED_UP;
        gainExperience(p, 120);
        earnedOutfit(g, STAR_CAPE);
    }
    g->sound = TRUE_NOTE;
    note(g, "Look up!   /   There they are, all four of them");
}
const char *islesVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->isles;
    if (site >= GAME_SPOT && site < GAME_SPOT + GAME_SPOTS)
        return searchSpot(g, site - GAME_SPOT);
    if (site >= RUNAWAY && site < RUNAWAY + CHASES) {
        if (site < RUNAWAY + CHASES - 1)
            return "It was RIGHT there. It's gone round the other side of itself.";
        return learn(g, ALL_RAN, TRUE_NOTE, "It's laughing too much to run. 'FOUND me! Do you want to hide now? I'll count. I can get nearly all the way to six.'");
    }
    switch (site) {
    case HOMEWARD_LAMP:
        if ((k & LAMP_BITS) != LAMP_BITS)
            return "A tall pole with a hook on it, and a dragon looking at the hook. It still needs a ring, a glass and a wick.";
        if (!(k & LIT_HOMEWARD))
            return learn(g, LIT_HOMEWARD, TRUE_NOTE,
                         shared(p) ? "Somebody has sent a thimble of the winter share to light it with. The whole mountain goes gold! Rime looks at it for a while. 'Well?' she says. 'Get ON.'"
                                   : "There's a box of candle ends, one from every house in Avarra. The whole mountain goes gold! Rime looks at it for a while. 'Well?' she says. 'Get ON.'");
        enter(g, STARLESS, 0, -19);
        g->isle = (IsleGame){.ground = {0, -19}};
        p->isles |= ON_ISLE;
        leadQuest(g, Q_STARS);
        g->sound = RUSTLE;
        note(g, k & ON_ISLE ? "The first of the Starless Isles" : "The first of the Starless Isles   /   Y   Jump!");
        return NULL;
    case ISLE_FLIGHT:
        if (k & STARS_UP && !(k & LOOKED_UP)) {
            homeUnderStars(g);
            leadQuest(g, Q_STARS);
            return NULL;
        }
        enter(g, SPINE, sites[HOMEWARD_LAMP].x - .4f, sites[HOMEWARD_LAMP].z - 1.4f);
        g->sound = RUSTLE;
        note(g, "The White Spine   /   Rime has gone back to bed");
        return NULL;
    case NOUGHT:
        return noughtSays(g);
    case LAST_STAR:
        return starSays(g);
    case SNEEZY_BUCKET:
        return learn(g, FOUND_SNEEZER, TRUE_NOTE,
                     "The bucket goes 'ATCHOO'. You lift it up. 'FOUND me! Was I good? I've been under there three hundred years. I've given all the rivets names.'");
    case HIGH_STAR:
        return "Something at the very top is trying not to giggle. You weigh about as much as a biscuit up here. Stand under it, and jump!";
    case ISLE_KETTLE:
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
        g->save = 1;
        return "The tea comes out in balls, and you have to catch it in your mouth. It's very good. Health, stamina and mana restored.";
    case ISLE_EDGE:
        return "You look over the edge. A long, long way down there's one small gold light. That's your lamp! Everybody you know is tucked up underneath it.";
    }
    return NULL;
}

// Up here a jump is most of the way to flying. While it lasts, the gaps aren't there.
bool isleStep(Game *g, float dx, float dz, float radius) {
    Save *p = &g->p;
    if (p->area != STARLESS)
        return false;
    if (g->isle.puff)
        return true;
    if (g->y <= 0)
        return false;
    float height = fmaxf(.03f, g->y), wide = ISLE_WIDE - .5f, deep = ISLE_DEEP - .5f;
    float x = clamp(p->x + dx, -wide, wide), z = clamp(p->z + dz, -deep, deep);
    if (!isleSolid(x, p->z, radius, height))
        p->x = x;
    if (!isleSolid(p->x, z, radius, height))
        p->z = z;
    return true;
}
Point isleFooting(const Game *g) { // Somewhere to come back to, if the game stops in the middle of a jump
    return g->isle.puff ? g->isle.to : g->isle.ground;
}
static void puffTo(Game *g, Point to, int ticks) {
    g->isle.from = (Point){g->p.x, g->p.z};
    g->isle.to = to;
    g->isle.puff = g->isle.puffFor = ticks;
    g->gait.landing = 0;
    g->vy = 0;
}
void islesTick(Game *g) {
    Save *p = &g->p;
    IsleGame *s = &g->isle;
    if (p->area != STARLESS) {
        if (s->hid || s->ground.x || s->ground.z)
            *s = (IsleGame){0};
        return;
    }
    if (s->rising && g->page == PLAY && --s->rising == RISING_TICKS / 2)
        g->sound = CHIME;
    if (s->spotted && ++s->spotted > 90)
        s->spotted = 0;
    if (g->page != PLAY)
        return;
    if (s->puff) {
        float u = 1 - --s->puff / (float)s->puffFor, e = u * u * (3 - 2 * u);
        p->x = s->from.x + (s->to.x - s->from.x) * e;
        p->z = s->from.z + (s->to.z - s->from.z) * e;
        g->y = s->puff ? fmaxf(.03f, (s->puffFor == PUFF_TICKS ? 1.7f : .35f) * sinf(PI * u)) : 0;
        g->vy = 0;
        g->stride = 0;
        g->moving = 0;
        return;
    }
    if (g->y <= 0) {
        if (!isleSolid(p->x, p->z, .31f, 0))
            s->ground = (Point){p->x, p->z};
        else {
            float miss;
            Point edge = isleEdge(p->x, p->z, &miss);
            if (miss < 1.5f && !isleSolid(edge.x, edge.z, .32f, 0))
                puffTo(g, edge, 16); // Near enough
            else {
                puffTo(g, s->ground, PUFF_TICKS);
                g->sound = RUSTLE;
                note(g, "Boing!   /   A cloud puts you back");
            }
        }
    }
    if (p->pets & WALKIES && !s->paddled && !g->notice && !isleGround(g->pets.dog.x, g->pets.dog.z, .1f)) {
        s->paddled = true;
        note(g, "Sasha is doing the doggy paddle. It works");
    }
    if (!(p->isles & HEARD_COUNT))
        return;
    if (!(p->isles & FOUND_HIGH) && g->y > 1.35f && dist(p->x - sites[HIGH_STAR].x, p->z - sites[HIGH_STAR].z) < 1.7f) {
        learn(g, FOUND_HIGH, TRUE_NOTE, NULL);
        s->spotted = 1;
        s->lastSpot = -1;
        note(g, "'FOUND me!'   /   It only went up for the view");
    }
    int at = ran(p);
    if (at < CHASES - 1 && dist(p->x - sites[RUNAWAY + at].x, p->z - sites[RUNAWAY + at].z) < 2.1f) {
        p->isles += RAN_OFF;
        g->save = 1;
        g->sound = BIRD;
        note(g, at ? "Hee hee hee!   /   That's the last island" : "Hee hee!   /   It ran to the next one");
    }
}
