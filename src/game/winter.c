#include "game.h"

enum { ICE_CLEAR = 8 };
static const Chapter thaw[] = {
    {MET_YARA,
     {0, YARA, "Meet the rope maker"},
     "All the mail sacks in the high passes are full of snow. The last dragon to carry the post "
     "went to bed in midsummer.",
     "Head uphill from the pass. Look for the red lodge. Yara is just outside."},
    {ICE_CLEAR,
     {0, SKATES, "Gather three little suns"},
     "Rime's harness held three warm lights. Now they're sliding about like little stars caught "
     "under the ice.",
     "Find the pier at the south tip of Mirror Lake. Slide over a light to catch it. Start by "
     "skating north. Y shows the next glide."},
    {WOKE_RIME,
     {0, RIME, "Wake the wind dragon"},
     "Three tiny fires. Your mittens smell of warm bread. On the other side of the ice something "
     "the size of a barn begins to stir.",
     "Follow the east bank north to the blue stones. Stoop by the dragon's ear."},
    {RANG_GONG,
     {0, GONG, "Ring the signal gong"},
     "Rime misses the sound of the storm gong. It rang every time a young dragon came safely home.",
     "Head round to the west shore of the lake. Find the great brass disc on the ridge."},
    {0,
     {0, AERIE, "Visit the sanctuary"},
     "The snow dragon has woken. The old sanctuary hears the beat of wings again.",
     "From the storm gong take the high path north. Look for a doorway like a brass sun."}};
const Chapter *winterChapter(const Save *p) {
    int facts = p->snow | (p->suns == SUNS_ALL ? ICE_CLEAR : 0);
    const Chapter *c = thaw;
    while (c->condition & facts)
        ++c;
    return c;
}
const char *winterVisit(Game *g, int id) {
    Save *p = &g->p;
    if (id == WIND_SHELTER) {
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
        g->save = 1;
        return "You warm your hands. Someone has left a pair of tiny knitted wings to dry here. "
               "Your strength returns.";
    }
    if (id == YARA) {
        const char *lamp = lampWords(g, YARA);
        if (lamp)
            return lamp;
    }
    if (id == YARA) {
        if (!(p->snow & RANG_GONG))
            leadQuest(g, Q_RIME);
        p->snow |= MET_YARA;
        g->save = 1;
        if (homeWords(p, id))
            return homeWords(p, id);
        if (p->snow & WOKE_RIME)
            return "I promised I'd ride up with her. I'm making the longest safety rope in the "
                   "world.";
        if (p->suns == SUNS_ALL)
            return "Three suns! Time to wake the fastest post runner in Avarra. She's on the east "
                   "bank.";
    }
    if (id == SKATES) {
        if (!(p->snow & MET_YARA))
            return "For the lake. Borrow from Yara, rope maker, red house on the hill below.";
        if (p->suns == SUNS_ALL)
            return "A line in the ice traces the path you took. Yara's skates fit perfectly.";
        leadQuest(g, Q_RIME);
        startSkating(g);
        return NULL;
    }
    if (id == RIME && p->suns == SUNS_ALL) {
        if (p->snow & WOKE_RIME)
            return "I took the clapper to Orrin's grandfather. The first time we flew together, he "
                   "held on to my ears the whole way.";
        p->snow |= WOKE_RIME;
        g->wake = 114;
        leadQuest(g, Q_RIME);
        g->save = 1;
        g->sound = BELL;
        gainExperience(p, 22);
        if (p->table & DAWN_CAME)
            return "Mmm. Sixteen trips, and I went straight back to sleep. You found my breakfast! Ring the "
                   "storm gong on the west ridge, so my family know I'm home.";
        return "Mmm. You found my breakfast. Ring the storm gong on the west ridge. I want to let "
               "my family know I'm home.";
    }
    if (id == AERIE) {
        if (p->snow & RANG_GONG) {
            inviteRide(g);
            return NULL;
        }
        leadQuest(g, Q_RIME);
        return "Only a dragon can cross. Ring the storm gong on the west ridge when the post "
               "runner wakes.";
    }
    if (id == GONG) {
        g->sound = BELL;
        if (!(p->snow & WOKE_RIME))
            return "An echo rolls across the lake. The dragon on the east bank turns over in her "
                   "sleep.";
        if (!(p->snow & RANG_GONG)) {
            p->snow |= RANG_GONG;
            trackQuest(g, Q_SKY);
            earnedOutfit(g, STORMWEAVE);
            g->save = 1;
            gainExperience(p, 10);
            return "You strike the gong. A bell answers from behind the clouds. Rime is calling "
                   "you to the sanctuary on the north ridge.";
        }
        return "The whole sky answers.";
    }
    return sites[id].line;
}

void byTheLake(const Save *p, Point *to) {
    // The rink has its own rules. On foot the player uses the outer path.
    float x = p->x, z = p->z;
    if (fabsf(x) > 14.3f && x * to->x > 0 && fabsf(to->x) > 14.3f)
        return;
    if ((z < 12 && to->z < 12) || (z > 40 && to->z > 40))
        return;
    // The rink is below eye level, so a visibility test can see straight over it.
    bool across = false;
    for (int i = 1; i < 48; ++i) {
        float s = i / 48.f, midZ = z + s * (to->z - z);
        if (midZ > 12 && midZ < 40 && fabsf(x + s * (to->x - x)) < 14) {
            across = true;
            break;
        }
    }
    if (!across)
        return;
    float side = fabsf(to->x) > 14 ? copysignf(20, to->x) : copysignf(20, x);
    if (fabsf(x) > 14 && x * side < 0) {
        float edge = z < 26 ? 5 : 47;
        if (z > 10 && z < 42)
            side = -side;
        *to = (Point){side, edge};
        return;
    }
    if (fabsf(x) < 15 && (z < 12 || z > 40)) {
        *to = (Point){side, z < 12 ? 6 : 48};
        return;
    }
    if (fabsf(to->x) < 14 && z >= 11 && z <= 41)
        *to = (Point){side, to->z > 26 ? 47 : 6};
}
