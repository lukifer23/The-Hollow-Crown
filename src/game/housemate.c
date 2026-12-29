#include "roadtime.h"
#include "earnings.h"
#include "conversations.h"
#include <stdio.h>

static const int crowd[CROWD] = {KEEPER, INNKEEPER, SHEPHERD};
static const int tune[TUNE] = {2, 2, 0, 1, 1, 2};

static void tell(Game *g, const char *line) {
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->notice = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
bool metNew(const Save *p, int who) {
    return p->company >> who & 1;
}
int favorsDone(const Save *p, int who) {
    return p->company / DID_FAVOR >> 2 * who & 3;
}
bool livesWithYou(const Save *p) {
    return p->company & MOVED_IN;
}
bool validCompany(const Save *p) {
    unsigned k = p->company;
    if (k & ~(unsigned)COMPANY_BITS)
        return false;
    for (int i = 0; i < NEWCOMERS; i++)
        if (favorsDone(p, i) && !metNew(p, i))
            return false;
    int who = partnerOf(p);
    if (who < 0)
        return k < PARTNER;
    return favorsDone(p, who) == FAVORS && built(p, WORK_LOFT) && (!(k & MOVED_IN) || (k & ALL_READY) == ALL_READY) &&
           (!(k & GIFT_TODAY) || (k & MOVED_IN));
}
// Up with the sun. The garden gets picked into the pantry and planted again.
void companyMorning(Save *p) {
    p->company &= ~GIFT_TODAY;
    if (!livesWithYou(p))
        return;
    if (p->crop == 3601 && p->storedHerbs <= 96) {
        p->storedHerbs += 3;
        p->crop = 0;
    }
    if (!p->crop)
        p->crop = 1;
}
bool gardenHours(const Save *p) {
    return onShift(localMinute(p), (ShiftHours){8 * 60, 18 * 60});
}
static bool doing(const Save *p, int who, int favor) {
    return metNew(p, who) && favorsDone(p, who) == favor;
}
// Identity comes from the original meeting. The three later positions
// belong to one person. A walk takes precedence over garden hours.
int mateSite(const Save *p, int site) {
    if (!livesWithYou(p) || (site != GARDEN_MATE && site != INDOOR_MATE && site != WALK_MATE &&
                             site != JUNIPER + partnerOf(p)))
        return site;
    if (outWalking(p))
        return WALK_MATE;
    return gardenHours(p) ? GARDEN_MATE : INDOOR_MATE;
}

int mateArea(const Save *p, int site) {
    if ((unsigned)site >= SITES)
        return -1;
    if (site == WALK_MATE && goodForTwo(p->area) && (p->area != SNOW_FAIR || p->braid))
        return p->area;
    return sites[site].area;
}

bool companyOpen(const Save *p, int site) {
    if (site == WALK_MATE)
        return walkingWithYou(p);
    if (site >= JUNIPER && site < JUNIPER + NEWCOMERS)
        return !livesWithYou(p) || partnerOf(p) != site - JUNIPER;
    if (site >= PIE_PLATE && site < PIE_PLATE + PIES)
        return doing(p, JUNIPER_TOO, 0);
    if (site == PIN_GOOSE)
        return doing(p, JUNIPER_TOO, 2);
    if (site >= MAP_CORNER && site < MAP_CORNER + MAP_CORNERS)
        return doing(p, HOLLIS_TOO, 0);
    if (site >= MAP_FLAG && site < MAP_FLAG + FLAGS_OUT)
        return doing(p, HOLLIS_TOO, 1);
    if (site >= HORN_PEDAL && site < HORN_PEDAL + PEDALS)
        return doing(p, PERRIN_TOO, 0);
    if (site == GREEN_ARCH)
        return partnerOf(p) >= 0;
    if (site == GARDEN_MATE || site == INDOOR_MATE)
        return livesWithYou(p) && mateSite(p, site) == site;
    return true;
}
bool companyBlocks(const Save *p, int area, float x, float z, float r) {
    if (area == HOME)
        return companyOpen(p, INDOOR_MATE) && dist(x - sites[INDOOR_MATE].x, z - sites[INDOOR_MATE].z) < r + .33f;
    if (area != FIELD)
        return false;
    for (int i = 0; i < NEWCOMERS; i++)
        if (companyOpen(p, JUNIPER + i) && dist(x - sites[JUNIPER + i].x, z - sites[JUNIPER + i].z) < r + .33f)
            return true;
    if (companyOpen(p, GARDEN_MATE) && dist(x - sites[GARDEN_MATE].x, z - sites[GARDEN_MATE].z) < r + .33f)
        return true;
    static const struct { float x, z, wide, deep; } things[] = {{9.7f, 13.3f, 1.95f, .55f}, {21.2f, 1.6f, .5f, .86f}, {-16.6f, 13.5f, 1.15f, .5f}};
    for (int i = 0; i < (int)COUNT(things); i++) // A cart, a desk and far too much horn
        if (fabsf(x - things[i].x) < things[i].wide + r && fabsf(z - things[i].z) < things[i].deep + r)
            return true;
    if (partnerOf(p) >= 0 && dist(x - (ARCH_X - 2.6f), z - (ARCH_Z + .3f)) < r + .7f)
        return true;
    if (partnerOf(p) >= 0)
        for (int k = -1; k <= 1; k += 2)
            if (dist(x - (ARCH_X + 1.25f * k), z - ARCH_Z) < r + .16f)
                return true;
    return false;
}
static void reward(Game *g, int coins, int xp) {
    Save *p = &g->p;
    giveCoins(g, coins);
    gainExperience(p, xp);
    g->save = 1;
    g->sound = CHIME;
}
static void did(Game *g, int who) {
    g->p.company += (unsigned)DID_FAVOR << 2 * who;
    g->company = (Company){0};
    reward(g, 6, 12);
    g->sound = CHIME;
}
static bool give(Game *g, int item, int n) {
    if (stock(&g->p, item) < n)
        return false;
    return changeStock(&g->p, item, -n);
}

static const char *juniper(Game *g) {
    static const char *const again[] = {"I've put gravy in a custard tart. On purpose. I'm calling it Tuesday.",
                                        "That goose came back and bought a pie. She had the right money. I've got questions.",
                                        "Marn says my crust is good. Then Marn said 'for a hat'. I'm choosing to remember the first half."};
    switch (favorsDone(&g->p, JUNIPER_TOO)) {
    case 0:
        return "I made three pies, and now I'm one sock short. I need a hero. It's not the pie with the star on, and it's not the steaming one. Have a bite!";
    case 1:
        if (!give(g, COMB, 1))
            return "It was a clean sock! Mostly. Now I'm making honey pie, and I've got no honey. Bring me one honeycomb? There's a hive by the west road.";
        did(g, JUNIPER_TOO);
        return "Honey! Oh, well done. Right, I'll just get my rolling pin and... who's that? Is that a GOOSE? Come back! That's my best pin! 6 coins if you catch her!";
    case 2:
        return "She went that way! No, that way! She only goes a little way at a time. Keep after her. Geese don't like being kept after.";
    default:
        return again[g->company.chat++ % COUNT(again)];
    }
}
static const char *hollis(Game *g) {
    static const char *const again[] = {"I've drawn the whole village! I've left off the house I'm standing next to. I always do that.",
                                        "I can see everything with these! Is that what trees look like? They've got BITS on.",
                                        "I walked here in a straight line. It took nine days. I live just over there."};
    static const char *const left[] = {"All three corners are still out there. One went west, one went east and one went south-east. Look for something white, flapping.",
                                       "That's one corner. Two to go. I've drawn a monster in the gap, to be on the safe side.",
                                       "That's two! One more and I'll know where I am. I think I'm in Brindlewick. Don't tell me."};
    switch (favorsDone(&g->p, HOLLIS_TOO)) {
    case 0: {
        int n = 0;
        for (int i = 0; i < MAP_CORNERS; i++)
            n += g->company.corners >> i & 1;
        if (n < MAP_CORNERS)
            return left[n];
        did(g, HOLLIS_TOO);
        return "Three corners! And the middle was in my pocket. It says YOU ARE HERE. Well, that's a relief. Have 6 coins, and please don't open the window again.";
    }
    case 1:
        return "I put a flag where the sweet shop is west, the cottage is east and the bell is north. Then I put up two more, for luck. Which one's mine?";
    case 2:
        if (!give(g, SKY_GLASS, 1))
            return "Oh, THAT one! Do you know, I think it's my eyes. Could you find me one piece of sky glass? I'll make spectacles. There's some over the bridge.";
        did(g, HOLLIS_TOO);
        return "Spectacles! Hold on. Is that you? You've got a FACE! It's a good one. I've been talking to that barrel for a week. Here, 6 coins.";
    default:
        return again[g->company.chat++ % COUNT(again)];
    }
}
static const char *perrin(Game *g) {
    static const char *const again[] = {"I played the horn to a cow. She sat down. Is that good? I think that's good.",
                                        "Len asked if I could play 'quieter'. I don't know that one. Is it new?",
                                        "I found a frog in the horn. We're a duo now."};
    static const char *const heard[] = {"I want to play for people, only people keep having somewhere to be. Ask Orrin, Marn and Len to come? Ask nicely. Say it's short.",
                                        "One's coming! One's a crowd, if they stand in different places. Two more?",
                                        "Two! I might be sick. In a good way. One more?"};
    switch (favorsDone(&g->p, PERRIN_TOO)) {
    case 0:
        return "This is my horn. My feet are too big for the pedals. Would you? High, high, low. Then middle, middle, high. It's a lullaby. For a whale.";
    case 1:
        if (!give(g, TROUT, 1))
            return "Beautiful! Now, I need a fish for the horn. One trout. Please don't ask me why. It's private, and it's between me and the horn.";
        did(g, PERRIN_TOO);
        return "Thank you. There. In he goes. Listen... PARP. See? That's a B flat. You can't get that without a trout. Now I need somebody to play it TO.";
    case 2: {
        int n = 0;
        for (int i = 0; i < CROWD; i++)
            n += g->company.crowd >> i & 1;
        if (n < CROWD)
            return heard[n];
        did(g, PERRIN_TOO);
        g->sound = HORN_NOTE;
        return "They came! I played it, and Orrin cried. Marn says it was the onions. There weren't any onions. Best day of my life. 6 coins, and a bow.";
    }
    default:
        return again[g->company.chat++ % COUNT(again)];
    }
}
static const char *needsLoft(int who) {
    static const char *const hints[NEWCOMERS] = {"Do you know what I'd like? Somebody to eat the first slice. Every day. If you ever have a house with a loft in it, come and ask me something.",
                                                 "I've never lived anywhere twice. I can't find it again. If you ever had a loft with a spare bed, I'd know where I was. Think about it.",
                                                 "It's a big horn for a small tent. If somebody had a loft, and didn't mind a tune at breakfast... Well. I'm just saying it to the frog."};
    return hints[who];
}
static const char *newcomer(Game *g, int who) {
    static const char *(*const talk[NEWCOMERS])(Game *) = {juniper, hollis, perrin};
    static const char *const hello[NEWCOMERS] = {
        "Hello! I'm Juniper. I invent pies. Some of them, nobody wanted. I've just moved here and I don't know a soul. Can you help me with something?",
        "Ah! Is this the sea? No? Then I'm Hollis. I make maps. I've been lost since Thursday, and my map blew away in three pieces. Can you help?",
        "I'm Perrin. PARP. Sorry, that was the horn, it does that. I'm new, and I'm shy, and I play the loudest thing in the valley. Can you help me?"};
    static const char *const guests[NEWCOMERS] = {"Of course I'm coming! I'm bringing a pie. I'm bringing eleven pies.",
                                                  "I wouldn't miss it! I mean, I might miss it. I'll set off now, to be on the safe side.",
                                                  "I've written you a tune. It's called 'Congratulations'. It's mostly one note, but it's a good one."};
    static const char *const waiting[NEWCOMERS] = {
        "We need a cake from Dilly, Tor has to be there, and three starblooms for the arch on the green. I'd do it myself but I'm all over pastry.",
        "Cake from Dilly. Tor in the front row. Three starblooms for the arch, that's on the green, in the north-west. I drew you a map! It's upside down.",
        "Dilly's doing the cake, if you ask. Tor can't miss it, so ask him too. And the arch wants three starblooms. I'll practice. Quietly. PARP."};
    Save *p = &g->p;
    int yes = partnerOf(p);
    if (!metNew(p, who)) {
        p->company |= MET_NEW << who;
        g->save = 1;
        g->sound = CHIME;
        return hello[who];
    }
    if (favorsDone(p, who) < FAVORS)
        return talk[who](g);
    if (yes == who)
        return (p->company & ALL_READY) == ALL_READY ? "It's all ready! Everybody's on the green. Meet me under the arch? I'm not nervous. You're nervous." : waiting[who];
    if (yes >= 0)
        return livesWithYou(p) ? talk[who](g) : guests[who];
    if (!built(p, WORK_LOFT))
        return g->company.chat % 2 ? talk[who](g) : (g->company.chat++, needsLoft(who));
    g->page = BIG_QUESTION;
    g->dialog = JUNIPER + who;
    g->company.row = 0;
    g->notice = 0;
    g->sound = UI;
    return NULL;
}
void questionInput(Game *g, unsigned h) {
    Save *p = &g->p;
    int who = g->dialog - JUNIPER;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h & (UP | DOWN)) {
        g->company.row = (g->company.row + (h & UP ? ANSWERS - 1 : 1)) % ANSWERS;
        g->sound = UI;
        return;
    }
    if (!(h & A) || (unsigned)who >= NEWCOMERS)
        return;
    int say = g->company.row + 1;
    if (say == NOT_TODAY || partnerOf(p) >= 0) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    static const char *const yes[NEWCOMERS][2] = {
        {"Yes! YES! I've dropped the pie. I don't care about the pie! I do a bit. We'll need a cake from Dilly, Tor in the front row, and starblooms for the arch.",
         "Best friends, and one kitchen? YES! Mind the pie. We should have a party. A cake from Dilly, Tor in the front row, and starblooms for the arch."},
        {"Yes! I'd get lost with you anywhere. Let's not, though. A cake from Dilly, Tor in the front row, and three starblooms for the arch on the green.",
         "Best friends with an ADDRESS? Yes! I'm going to write it on my hand. A cake from Dilly, Tor in the front row, and three starblooms for the arch."},
        {"PARP! That means yes. YES means yes as well. We'll have a cake from Dilly, Tor in the front row, and three starblooms for the arch on the green.",
         "Best friends? And a room with a door? PARP! That's yes. A cake from Dilly, Tor in the front row, and three starblooms for the arch on the green."}};
    p->company |= (unsigned)(who + 1) * PARTNER | (say == WE_MARRY ? MARRIED : 0);
    g->save = 1;
    g->sound = BELL;
    tell(g, yes[who][say != WE_MARRY]);
}
// Two people indoors have something to do with it. Asked before their own news.
const char *partyHelp(Game *g, int site) {
    Save *p = &g->p;
    if (partnerOf(p) < 0 || livesWithYou(p))
        return NULL;
    if (site == DILLY && !(p->company & CAKE_MADE)) {
        p->company |= CAKE_MADE;
        g->save = 1;
        g->sound = CHIME;
        return p->company & MARRIED ? "A wedding cake? Five layers! And one more, for me. No, put your money away. I've been waiting YEARS for somebody to need one of these."
                                    : "A moving-in cake? Five layers! And one more, for me. No, put your money away. I've been waiting YEARS for somebody to need one of these.";
    }
    if (site == TOR_SITE && !(p->company & TOR_COMING)) {
        p->company |= TOR_COMING;
        g->save = 1;
        g->sound = CHIME;
        return "Me? OUTSIDE? Ivi says yes, with two blankets! Talla's put wheels on my chair. Big ones! I'm going to be in the front. I'm going to be SO loud.";
    }
    return NULL;
}
// Perrin's audience. Said before anything else they had to say.
const char *askAlong(Game *g, int site) {
    static const char *const coming[CROWD] = {"A tune? Outdoors? I'll bring my own chair. Somebody ought to clap at the end, and I know when the end is. Bells, you see.",
                                              "Perrin's playing? I'll come. I'll put cotton wool in one ear and a kind look on my face.",
                                              "The horn? The sheep like the horn. They all face the same way. I'll come. I'll stand near the back. In the next field."};
    if (!doing(&g->p, PERRIN_TOO, 2) || !(g->company.asked & 1))
        return NULL;
    for (int i = 0; i < CROWD; i++)
        if (site == crowd[i] && !(g->company.crowd & 1u << i)) {
            g->company.crowd |= 1u << i;
            g->sound = CHIME;
            return coming[i];
        }
    return NULL;
}
static const char *pie(Game *g, int k) {
    g->sound = RUSTLE;
    if (k == 0)
        return "The pie with the star. Apple, cheese and a bit of thunder. It's delicious. There's no sock in it. You check twice.";
    if (k == 1)
        return "The steaming pie. Leek and marmalade. It shouldn't work. It does. There's no sock, unless it's a very small one.";
    did(g, JUNIPER_TOO);
    return "The tall pie. Chewy. Woolly. It's stripy, and it's got a name tag. 'YOU FOUND IT!' shouts Juniper. 'Was it nice?' Here are 6 coins, and a drink of water.";
}
static const char *corner(Game *g, int k) {
    static const char *const found[MAP_CORNERS] = {"A corner of a map, stuck on a twig. It shows a river, a hill and a note. 'I think this is upside down.'",
                                                   "A corner of a map. It's got a dragon drawn on it, and under the dragon it says 'or a bush'.",
                                                   "A corner of a map. Half of it's a drawing of a sandwich. There's an arrow. 'Lunch was here.'"};
    if (g->company.corners & 1u << k)
        return "Only the twig is left. It looks a bit lonely.";
    g->company.corners |= 1u << k;
    g->sound = RUSTLE;
    return found[k];
}
static const char *flag(Game *g, int k) {
    g->sound = RUSTLE;
    if (k == 1)
        return "The blue flag. The cottage is over to the west. So's everything. There's a note. 'Not this one. H.' He could have said.";
    if (k == 2)
        return "The yellow flag. The sweet shop is east of here, not west. A beetle has moved in underneath. It seems happy. Not this one.";
    did(g, HOLLIS_TOO);
    return "The red flag. Sugar to the west, the cottage to the east, and there goes the bell. This is it! You find 6 coins tied to the pole. Tell Hollis.";
}
static const char *pedal(Game *g, int k) {
    Company *c = &g->company;
    static const int notes[PEDALS] = {HORN_LOW, HORN_MIDDLE, HORN_NOTE};
    g->sound = notes[k];
    if (tune[c->tune] != k) {
        c->tune = tune[0] == k;
        note(g, "PARP. From the top!");
        return NULL;
    }
    if (++c->tune < TUNE) {
        static const char *const nice[] = {"", "One", "Two", "Three. Now breathe", "Four", "Five"};
        note(g, nice[c->tune]);
        return NULL;
    }
    did(g, PERRIN_TOO);
    g->sound = HORN_NOTE;
    return "The last note goes over the roofs and doesn't come back. Somewhere, a very long way off, something enormous says 'Aww'. Perrin gives you 6 coins.";
}
static const char *goose(Game *g) {
    static const char *const off[] = {"Honk", "Honk. She's not even running", "She looked back. She's enjoying this", "Nearly! She's slowing down"};
    g->sound = GOOSE_CALL;
    if (g->company.hop < GOOSE_HOPS - 1) {
        note(g, off[g->company.hop++]);
        return NULL;
    }
    did(g, JUNIPER_TOO);
    g->sound = GOOSE_CALL;
    return "She sits down. She thinks about it. She puts the rolling pin on your foot, and holds out a wing for a shake. 6 coins from Juniper, who saw it all.";
}

// Six things happen under the arch. A turns the page.
enum { SCENES = 6 };
static const char *sceneLine(const Save *p, int n) {
    static const char *const vows[NEWCOMERS] = {
        "Juniper says, 'I promise you the first slice of everything. Even the bad ones.' You promise to eat it. That's bravery.",
        "Hollis says, 'I promise to come home every day. It might take me a while.' You promise to leave the lamp on.",
        "Perrin says, 'I promise to play only one tune before breakfast.' You promise to like it. The frog is a witness."};
    bool wed = p->company & MARRIED;
    switch (n) {
    case 0:
        return "Everybody's here. Orrin has polished his shoes. Marn isn't carrying anything, for once. Somebody else is pouring the tea.";
    case 1:
        return "Tor is in the front, in a chair with enormous wheels. He's got two blankets, three streamers and a whistle. He's using all of them.";
    case 2:
        return vows[partnerOf(p)];
    case 3:
        return wed ? "Talla made the rings out of the nail that held up the old sign. 'It's never let go of anything yet,' she says. She's got something in her eye."
                   : "Talla made two door keys out of the nail that held up the old sign. 'It's never let go of anything yet,' she says. She's got something in her eye.";
    case 4:
        return wed ? "'Married!' shouts Orrin, and rings a bell he had under his coat. Petals go up. The goose is here. Who invited the goose?"
                   : "'Best friends!' shouts Orrin, and rings a bell he had under his coat. Petals go up. The goose is here. Who invited the goose?";
    default:
        return "There's cake. There's dancing. Fen dances like a gate. When the stars come out you both walk home, and it's only over there. That's the best bit.";
    }
}
// True while there's another page.
bool partyNext(Game *g) {
    Save *p = &g->p;
    if (g->dialog != GREEN_ARCH || g->company.scene < 1 || partnerOf(p) < 0)
        return false;
    if (g->company.scene < SCENES) {
        g->sound = g->company.scene == 4 ? BELL : g->company.scene == 5 ? HORN_NOTE : CHIME;
        tell(g, sceneLine(p, g->company.scene++));
        return true;
    }
    g->company.scene = 0;
    p->company |= MOVED_IN | GIFT_TODAY; // There's been enough cake for one day
    p->hp = 100;
    gainExperience(p, 60);
    g->save = 1;
    g->sound = BELL;
    note(g, "Somebody else has a key to your door now");
    return false;
}
static const char *arch(Game *g) {
    Save *p = &g->p;
    if (livesWithYou(p)) {
        g->sound = RUSTLE;
        return "The arch is still up. The starblooms have decided to stay. There's a bit of cake behind it, and a very happy beetle.";
    }
    if (!(p->company & FLOWERS_UP)) {
        if (!give(g, STARBLOOM, 3))
            return "An arch made of hoops from a barrel. It needs three starblooms. They grow by the road, and in your garden.";
        p->company |= FLOWERS_UP;
        g->save = 1;
        g->sound = CHIME;
        if ((p->company & ALL_READY) != ALL_READY)
            return p->company & CAKE_MADE ? "Three starblooms, one on each side and one on top. It looks lovely. Tor still needs asking. He's in Ivi's house, under the sun sign."
                                          : "Three starblooms, one on each side and one on top. It looks lovely. Dilly hasn't started the cake. She's under the lollipop sign.";
    }
    if (!(p->company & CAKE_MADE))
        return "The arch is ready. There's a table with a very clean, very empty plate on it. Ask Dilly about a cake.";
    if (!(p->company & TOR_COMING))
        return "The arch is ready, and there's a space at the front with TOR written on a card. Somebody ought to tell him.";
    g->company.scene = 1;
    g->sound = BELL;
    return sceneLine(p, 0);
}
// Things people can remember without having heard every story in the
// world. Each one follows a conversation or a walk they took part in.
static const char *homeAgain(const Save *p, int who) {
    if (who == JUNIPER_TOO) {
        if (satAt(p, 0))
            return "Dilly lent me a very long tin for that river pie. We got as far as the bend. I think the ducks are going to say yes.";
        if (p->thursday & JUNIPER_CHEER)
            return "The tablecloth came back from the wash. It's got a little webbed footprint on it. I'm leaving that bit.";
        if (p->pets & WALKIES)
            return "Sasha and I have an agreement. I cut the pies. She gets the bits that fall off. I use a very blunt knife.";
    } else if (who == HOLLIS_TOO) {
        if (threadHome(p, THE_HUNDREDTH))
            return "A hundred! You got it there! I've made Nim a map for his day off. It goes round a little pond and comes back to the same bench.";
        if (satAt(p, 1))
            return "I drew the view from the mill. See that little cross? That's us, looking back at the way we came.";
        if (knowsTrick(p, CLAUDE_PET * TRICKS_EACH))
            return "I've had to draw the kitchen again. That loaf on the windowsill got up and walked away. Morning, Claude.";
    } else {
        if (satAt(p, 0))
            return "Two ducks and a frog. I've written it down now. When you do the frog, you have to wait for the ducks to go quiet.";
        if (knowsTrick(p, SASHA_PET * TRICKS_EACH + 2))
            return "I played a note. Sasha sang it back. Len heard us over the bridge and now the sheep are asking for another one.";
        if (p->pets & ON_SHOULDER)
            return "Stellum knows the first two notes of my song. Trouble is, he knows them while I'm asleep.";
    }
    return NULL;
}

static const char *housemate(Game *g) {
    Save *p = &g->p;
    int who = partnerOf(p);
    static const char *const today[NEWCOMERS] = {
        "There you are! I ate my trout supper in the garden. I've put yours in a pie. It's got a lid AND a floor. Here, take it with you.",
        "I found this on the way back from the garden. Sun tea. I drew the sun on the lid so I'd know which end was up.",
        "I played to the garden. The seedlings leaned in! I found three coins in the horn. They're yours."};
    static const char *const later[NEWCOMERS] = {
        "No room for a trout supper? I'll keep it warm. Come back today when you've made room for one.",
        "That's a full bag of sun tea. Make room for a cup and ask again today. I'll draw you a map of where I've put it.",
        "You need room for three coins. I'll keep them in the horn for you today. I must remember not to blow."};
    static const char *const chat[NEWCOMERS][4] = {
        {"I've named the oven. It's called Gerald. Gerald runs hot.", "I put your socks away. In a drawer. Not in a pie. I'd like that written down.",
         "How was it out there? Did you eat? What did you eat? Was it round?", "I'm inventing a pie you can wear. It's going well. It's going down my back."},
        {"I've made a map of the kitchen. We've got a cupboard I didn't know about.", "I went upstairs for a jumper and came back with a lamp. It's a nice lamp.",
         "There's a cross on my map that says HOME. I look at it quite a lot.", "The spiders asked me for directions. I told them. We're all lost now."},
        {"The frog has the loft. I said it was all right. He's paid up until spring.", "I've written a tune about you. It's got a sword noise in it. That's a spoon.",
         "I've been practicing quietly. Nobody's complained since the window broke.", "It's nice, isn't it? When it's quiet, and you know it isn't going to stay that way."}};
    if (!(p->company & GIFT_TODAY)) {
        bool fits = who == PERRIN_TOO ? fitsPurse(p, 3) : changeStock(p, who == JUNIPER_TOO ? SUPPER : SUN_TEA, 1);
        if (fits) {
            if (who == PERRIN_TOO)
                giveCoins(g, 3);
            p->company |= GIFT_TODAY;
            g->save = 1;
            g->sound = CHIME;
            return today[who];
        }
        // A full bag mustn't eat the gift or silence the rest of the conversation.
        if (!(g->company.chat & 1)) {
            g->company.chat++;
            g->sound = UI;
            return later[who];
        }
    }
    g->sound = UI;
    const char *memory = homeAgain(p, who);
    unsigned turn = g->company.chat++;
    if (memory && turn % (COUNT(chat[who]) + 1) == 0)
        return memory;
    return chat[who][(p->sunrises + turn) % COUNT(chat[who])];
}
const char *companyVisit(Game *g, int site) {
    if (site >= JUNIPER && site < JUNIPER + NEWCOMERS) {
        const char *line = newcomer(g, site - JUNIPER);
        if (site == PERRIN && doing(&g->p, PERRIN_TOO, 2))
            g->company.asked |= 1; // Now they've told you who to look for
        if (line && g->sound != CHIME && g->sound != HORN_NOTE)
            g->sound = UI;
        return line;
    }
    if (site >= PIE_PLATE && site < PIE_PLATE + PIES)
        return pie(g, site - PIE_PLATE);
    if (site >= MAP_CORNER && site < MAP_CORNER + MAP_CORNERS)
        return corner(g, site - MAP_CORNER);
    if (site >= MAP_FLAG && site < MAP_FLAG + FLAGS_OUT)
        return flag(g, site - MAP_FLAG);
    if (site >= HORN_PEDAL && site < HORN_PEDAL + PEDALS)
        return pedal(g, site - HORN_PEDAL);
    if (site == PIN_GOOSE)
        return goose(g);
    if (site == GREEN_ARCH)
        return arch(g);
    return housemate(g);
}
