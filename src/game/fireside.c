#include "game.h"
#include <stdio.h>
#include <string.h>

const char *const choiceNames[SNUG_CHOICES] = {"Front door", "Tower flag", "Wallpaper", "Curtains", "Armchairs"};
const char *const choiceColors[SNUG_CHOICES][SNUG_COLORS] = {
    {"Sea green", "Berry red", "Sunny yellow", "Plum", "Sky blue", "Leaf green"},
    {"Red", "Gold", "Teal", "Violet", "White", "Pink"},
    {"Honey", "Rose", "Duck egg", "Moss", "Lilac", "Night sky"},
    {"Red", "Teal", "Mustard", "Plum", "Cream", "Forest"},
    {"Teal", "Red", "Mustard", "Plum", "Rose", "Moss"}};
int snugColor(const Save *p, int k) {
    return p->snug >> (CHOICES + 3 * k) & 7;
}
int sparkColor(const Save *p) {
    return p->snug / SPARKS % SPARK_COLORS;
}
int picturesHung(const Save *p) {
    return __builtin_popcount(p->games & 0xffff);
}
bool pictureHung(const Save *p, int k) {
    return p->games >> k & 1;
}
bool validSnug(const Save *p) {
    if (p->snug & ~(unsigned)SNUG_BITS || p->games & ~(unsigned)GAMES_BITS)
        return false;
    for (int k = 0; k < SNUG_CHOICES; k++)
        if (snugColor(p, k) >= SNUG_COLORS)
            return false;
    if (p->snug & FIRE_LIT && !(p->snug & LIT_ONCE))
        return false;
    if ((p->area == SNUG || p->snug || p->games) && !(p->snug & SAW_SNUG))
        return false; // Everything in there is on the other side of the bookcase
    return p->flags & DEED || (!p->snug && !p->games && p->area != SNUG);
}
void snugMorning(Save *p) {
    p->snug &= ~(unsigned)FIRE_LIT;
}

// What the room says and who comes round
static const struct {
    int id;
    const char *say[3];
} callers[SNUG_CALLERS] = {
    {KEEPER, {"I came to check the chimney. It's a good chimney. I'll check it a bit longer, if you've got any toast.",
              "My gran rang the bell before me. One night she sneezed and rang it by mistake, and the whole village got up and had breakfast in the dark.",
              "You know what a bell does all day? Waits. I like that about it. It's never once minded."}},
    {INNKEEPER, {"I look after a fire all day, and then I come here and sit by yours. I know. Don't say it.",
                 "A bear stayed at the inn once. Lovely manners. It folded its towel. It folded ALL the towels. We never found out how.",
                 "The secret of good soup is to go away and leave it alone. It's the same with cats, and with bread."}},
    {SMITH, {"I built that chimney with one brick left over. I've never found where it should've gone. Don't lean on anything.",
             "When I was little I made a spoon so bent that it could only eat round corners. My dad used it every day for twenty years.",
             "Listen to it crackle. That's the wood telling you what sort of tree it was."}},
    {SHEPHERD, {"Forty-one sheep, all in bed. I counted them twice. I fell asleep both times, so it could be forty.",
                "One of my sheep learned to open gates. Then she taught the others. Now she's started closing them behind her. She's very polite.",
                "You can tell the weather from a sheep. If the sheep's wet, it's raining."}},
    {PIP, {"I'm allowed to stay up until that log falls over. I picked the log myself. It's a REALLY good one.",
           "I once found a frog in my boot. I said sorry, and wore the other boot. He lived there all summer. I called him Left.",
           "If you look right into the fire there's a tiny town in there. Don't blink. The mayor's just come out."}},
    {TANSY, {"I mended a rope this morning, and then I mended the rope I'd mended it with. Budge up, my feet are frozen.",
             "Up in Bellbough we dry our socks on the bell line. Everybody's socks. On Mondays it rings a bit softer.",
             "I dropped a teacup out of a tree once. Somebody caught it, said thank you, and walked off. It was my best one!"}}};
// News can come home without a personal audience or a visit to the
// capital. The callers can see what's on the mantel, not who held the key.
static const char *fromTheRoad(const Save *p, int guest) {
    if (!(p->palace & DAWN_PLATE))
        return NULL;
    bool brick = p->palace & STREET_FIRES;
    switch (guest) {
    case KEEPER:
        return brick ? "The cart woke me up. I pulled the bell rope out of habit. There was a whole street of us out there to help unload one brick."
                     : "I could see that little lamp all the way from the bell. I put mine in the window. Did you see it?";
    case INNKEEPER:
        return brick ? "I've got one of those in the kitchen. I wrap it in a towel and put it in a cold bed before a guest arrives. Once I forgot the towel."
                     : "The watch came in and sat two to a bench. It took me an hour to work out why. They'd saved a place for their lamps.";
    case SMITH:
        return brick ? "Feel underneath. Three marks. That's how the yard knows whose fire it's going to. I wonder who made yours."
                     : "Nub taught me that hinge. See how the lid opens away from your hand? I used to have a thumb like a baked apple.";
    case SHEPHERD:
        return brick ? "A lamb on the cart this morning! Fast asleep between two warm bricks. We had words. Well, I did."
                     : "A light in each window up the lane. A light in my field, too. I went to see. It was my old ewe, looking back at me.";
    case PIP:
        return brick ? "There's a brick like yours in my bed. I called it Bun. You have to put the blanket over it or it gets cold."
                     : "I can make a rabbit on the wall with your lamp. I can do a dragon too. It's a rabbit with a thumb.";
    case TANSY:
        return brick ? "I've knotted a sling for that brick. Go on, try it. You can carry it in one hand and have a bun in the other."
                     : "Lamp cord. Bell rope. All the same knot. Mind you, I'd like to see someone pull the bell with a lamp cord.";
    default:
        return NULL;
    }
}

int snugCaller(const Save *p) { // Somebody else each day, and only if it's warm
    if (!(p->snug & FIRE_LIT))
        return -1;
    int k = p->sunrises % SNUG_CALLERS;
    return callers[k].id == TANSY && !beenTo(p, MAP_BELLBOUGH) ? 0 : k;
}
int callerSite(int k) {
    return (unsigned)k < SNUG_CALLERS ? callers[k].id : -1;
}
bool snugOpen(const Save *p, int site) {
    if (!(p->flags & DEED))
        return false;
    return site != SNUG_GUEST || snugCaller(p) >= 0;
}

static void through(Game *g, int area, float x, float z, float yaw) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
static void warm(Game *g) {
    g->p.hp = 100;
    g->energy = g->mana = 100;
}
static const char *tendFire(Game *g) {
    static const char *const colors[SPARK_COLORS] = {
        "", "You drop in a pinch of the blue. FWOOF! The flames go blue at the edges, like the sea.",
        "You drop in a pinch of the green. FWOOF! Green flames. Somewhere a dragon feels proud, and doesn't know why.",
        "You drop in a pinch of the pink. FWOOF! It's pink. It's VERY pink. The whole room's blushing."};
    static const char *const toast[] = {"Too close! Now it's toast on one side and charcoal on the other. You eat it anyway. Health, stamina and mana restored.",
                                        "Perfect toast, golden all over. You look round for somebody to show. Health, stamina and mana restored.",
                                        "The toast falls off the fork, turns over twice and lands on the plate. Nobody will believe you. Health, stamina and mana restored."};
    Save *p = &g->p;
    Snug *s = &g->snug;
    if (!(p->snug & FIRE_LIT)) {
        if (s->laid == 0) {
            if ((p->snug & LIT_ONCE) && (p->palace & DAWN_PLATE)) {
                s->laid = 2;
                g->sound = CRUNCH;
                return p->palace & STREET_FIRES
                    ? "The brick from Ashbank has kept the bark dry. The first spark glows. Press A at the fire to blow."
                    : "Your little watch lamp has a long wick. One touch to the bark and the logs begin to smoke. Press A at the fire to blow.";
            }
            s->laid = 1;
            g->sound = WOOD_LOW;
            return "Three logs, one across the other two, so that the air can get in. It looks like a very small house. Now something to start it off.";
        }
        if (s->laid == 1) {
            s->laid = 2;
            g->sound = CRUNCH;
            return "You tuck in dry twigs and a twist of birch bark, and strike a spark. A thread of smoke. One orange dot. Now blow on it, gently.";
        }
        s->laid = 0;
        p->snug |= FIRE_LIT | LIT_ONCE;
        g->save = 1;
        g->sound = MAGIC;
        warm(g);
        return "Hoooo... and up it goes! The room turns gold. It'll burn until morning, and people will see the smoke. Health, stamina and mana restored.";
    }
    g->sound = RUSTLE;
    s->toast = (s->toast + 1) % (2 * COUNT(toast));
    if (s->toast % 2) {
        int next = (sparkColor(p) + 1) % SPARK_COLORS;
        p->snug = (p->snug & ~(3u * SPARKS)) | (unsigned)next * SPARKS;
        g->save = 1;
        g->sound = MAGIC;
        return next ? colors[next] : "You blow on it, and the colors float off up the chimney. Plain gold again. It's hard to beat.";
    }
    warm(g);
    return toast[s->toast / 2];
}
static const char *sitDown(Game *g) {
    Save *p = &g->p;
    warm(g);
    g->sound = RUSTLE;
    if (!(p->snug & FIRE_LIT))
        return "You sink in up to the elbows. It's the best chair in the kingdom. It'd be better with the fire lit. Health, stamina and mana restored.";
    static const char *const cozy[] = {"The fire pops. The clock ticks. There's nowhere that you have to be. Health, stamina and mana restored.",
                                       "Claude's on the rug already. He was next door. He must have RUN. He'd like you to forget that. Health, stamina and mana restored.",
                                       "You put your feet up and shut one eye. It isn't sleeping if you only shut one. Health, stamina and mana restored."};
    int seat = g->snug.seat;
    g->snug.seat = (seat + 1) % COUNT(cozy);
    return cozy[seat];
}
const char *snugVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case SNUG_DOOR:
        g->snug.laid = 0;
        through(g, SNUG, 0, -3.3f, 0);
        if (!(g->p.snug & SAW_SNUG)) {
            g->p.snug |= SAW_SNUG;
            g->save = 1;
        }
        return NULL;
    case SNUG_OUT:
        through(g, BIG_ROOM, 0, -4.9f, 0);
        return NULL;
    case SNUG_FIRE:
        return tendFire(g);
    case SNUG_CHAIR:
        return sitDown(g);
    case SNUG_TABLE:
        openGames(g);
        return NULL;
    case SNUG_BOOK:
        g->snug.from = g->page == TALK ? PLAY : g->page;
        g->page = SWATCHES;
        g->row = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return NULL;
    case SNUG_GUEST: {
        int k = snugCaller(p);
        g->sound = RUSTLE;
        if (k < 0)
            return NULL;
        if (callerSite(k) == SMITH && (p->parcels & TRADE_SENT) && !g->snug.glass) {
            g->snug.glass = true;
            return "I held your glass up to the fire before I fitted it. The sparks looked like little gold ships. "
                   "I kept it there till my sleeve caught.";
        }
        if (!(g->snug.recognized & (1u << k))) {
            const char *line = fromTheRoad(p, callerSite(k));
            if (line) {
                g->snug.recognized |= 1u << k;
                return line;
            }
        }
        int which = g->snug.remark[k];
        g->snug.remark[k] = (which + 1) % COUNT(callers[k].say);
        return callers[k].say[which];
    }
    default:
        return NULL;
    }
}
void swatchInput(Game *g, unsigned h) {
    Save *p = &g->p;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
    } else if (h & (UP | DOWN)) {
        g->row = (g->row + (h & UP ? SNUG_CHOICES - 1 : 1)) % SNUG_CHOICES;
        g->sound = UI;
    } else if (h & (LEFT | RIGHT | A)) {
        int at = CHOICES + 3 * g->row, c = (snugColor(p, g->row) + (h & LEFT ? SNUG_COLORS - 1 : 1)) % SNUG_COLORS;
        p->snug = (p->snug & ~(7u << at)) | (unsigned)c << at;
        g->save = 1;
        g->sound = RUSTLE;
    }
}
