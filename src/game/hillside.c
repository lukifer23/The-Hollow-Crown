#include "game.h"
#include "earnings.h"

// Talla draws the plans, and does the nails. She does it while you're looking
// the other way, because she can't stand being watched with a hammer.
const CottageWork cottageWorks[COTTAGE_WORKS] = {
    [WORK_BOXES] = {"Window boxes", "Flowers under both windows. The bees have already asked me when.",
                    "Two boxes of flowers. They're better than the ones at the inn, and I've told the inn.", 25},
    [WORK_PAINT] = {"Pots of paint", "Every color I've got left. Change your mind as often as you like. I'm not doing it for you.",
                    "Left and Right on the two rows below. It dries straight away. Don't ask me how.", 40},
    [WORK_LAMPS] = {"Path lamps", "Four lamps up to the door. Then you can find it in the dark without using your shins.",
                    "Four lamps, all the way to the door. Your shins say thank you.", 45},
    [WORK_VANE] = {"A weathervane", "A copper hare for the roof. It points at the weather, or at carrots.",
                   "One copper hare, on the roof. The real hares don't trust it.", 30},
    [WORK_PORCH] = {"A porch", "Boards, posts, a roof and a swing. You sit on it and nothing happens. That's the whole idea.",
                    "A porch with a swing on it. Go and do nothing.", 110},
    [WORK_LOFT] = {"The loft", "There's a whole room up there with nothing in it but spiders. I'll ask them nicely. You get a ladder.",
                   "The ladder's by the loom. The spiders kept one corner. It seemed fair.", 160},
    [WORK_SUNROOM] = {"A sunroom", "Glass walls on the east side, and four pots. Tansy gave me the seeds. She wouldn't say what they were.",
                      "The door's on the east side, round the corner. Water the pots once a day.", 200},
    [WORK_POND] = {"A garden pond", "Stones, reeds and a pipe from the river. Trout for supper, in your slippers. Ducks are extra.",
                   "It's by the lane. The fish found it before I'd finished. So did a duck. I didn't charge you for the duck.", 350}};
const char *const wallNames[WALL_COLORS] = {"Cream", "Sky", "Rose", "Mint", "Butter", "Lilac"};
const char *const roofNames[ROOF_COLORS] = {"Night blue", "Brick red", "Moss", "Plum", "Honey", "Slate"};

bool built(const Save *p, int work) {
    return p->cottage & (work == WORK_POND ? (unsigned)POND_DUG : 1u << work);
}
int wallColor(const Save *p) {
    return p->cottage / WALL_COLOR & 7;
}
int roofColor(const Save *p) {
    return p->cottage / ROOF_COLOR & 7;
}
int potStage(const Save *p, int k) {
    return p->cottage >> (13 + 2 * k) & 3;
}
int worksDone(const Save *p) {
    int n = 0;
    for (int i = 0; i < COTTAGE_WORKS; i++)
        n += built(p, i);
    return n;
}
bool firstWorks(const Save *p) {
    return (p->cottage & ((1u << FIRST_WORKS) - 1)) == (1u << FIRST_WORKS) - 1;
}
static bool hooked(const Save *p, int k) {
    switch (k) {
    case 0:
        return p->flags & BOSS;
    case 1:
        return p->crypt & BEAT_UNDERTOW;
    case 2:
        return p->briar & BEAT_OLD_HEDGE;
    case 3:
        return p->court & BEAT_KING;
    case 4:
        return p->inn & BEAT_COPPER;
    case 5:
        return p->ember & BEAT_COLOSSUS;
    case 6:
        return p->deep & BEAT_BIG_DIM;
    case 7:
        return p->coast & BEAT_LOOKING;
    case 8:
        return p->city & BEAT_ARMOR;
    case 9:
        return p->table & BEAT_WINTER;
    default:
        return false;
    }
}
bool onLoftShelf(const Save *p, int k) {
    return built(p, WORK_LOFT) && hooked(p, k);
}
bool validCottage(const Save *p) {
    unsigned k = p->cottage;
    if (k & ~(unsigned)COTTAGE_BITS || (k && !(p->flags & DEED)))
        return false;
    if (wallColor(p) >= WALL_COLORS || roofColor(p) >= ROOF_COLORS || ((wallColor(p) || roofColor(p)) && !built(p, WORK_PAINT)))
        return false;
    if (!built(p, WORK_SUNROOM) && (k & ~(unsigned)POND_DUG) >= POT_STAGE)
        return false;
    for (int i = 0; i < POTS; i++)
        if ((k & (unsigned)TENDED << i) && !potStage(p, i))
            return false;
    return (p->area != COTTAGE_LOFT || built(p, WORK_LOFT)) && (p->area != SUNROOM || built(p, WORK_SUNROOM));
}
void cottageMorning(Save *p) {
    p->cottage &= ~(15u * TENDED);
}
bool cottageOpen(const Save *p, int site) {
    if (site == POND_LINE)
        return built(p, WORK_POND);
    if (site == ATTIC_LADDER)
        return built(p, WORK_LOFT);
    if (site == SUN_DOOR)
        return built(p, WORK_SUNROOM);
    if (site == PORCH_SWING)
        return built(p, WORK_PORCH);
    if (site == COTTAGE_PLANS)
        return p->flags & DEED;
    return true;
}
bool sunroomBlocks(const Save *p, float x, float z, float r) {
    return built(p, WORK_SUNROOM) && fabsf(x - SUNROOM_X) < SUNROOM_WIDE + r && fabsf(z - SUNROOM_Z) < SUNROOM_DEEP + r;
}
// The sunroom, two porch posts and the swing are only there once they're paid for.
bool cottageBlocks(const Save *p, float x, float z, float r) {
    if (roostBlock(p, x, z, r))
        return true;
    if (sunroomBlocks(p, x, z, r))
        return true;
    if (built(p, WORK_POND) && dist((x - POND_X) / (POND_WIDE + .3f + r), (z - POND_Z) / (POND_DEEP + .3f + r)) < 1)
        return true;
    if (built(p, WORK_LAMPS))
        for (int k = 0; k < 4; k++)
            if (dist(x - (k & 1 ? 11.5f : 8.5f), z - (k & 2 ? -21.2f : -18.9f)) < .1f + r)
                return true;
    if (!built(p, WORK_PORCH))
        return false;
    for (int k = -1; k <= 1; k += 2)
        if (dist(x - (PORCH_X + k * PORCH_WIDE), z - PORCH_FRONT) < .14f + r)
            return true;
    return fabsf(x - SWING_X) < .8f + r && fabsf(z - SWING_Z) < .3f + r;
}
static void go(Game *g, int area, float x, float z, float yaw) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    g->drawing = (Drawing){0};
}
static const char *spyglass(Game *g) {
    const Save *p = &g->p;
    static const char *const views[] = {
        "The bell. Orrin is polishing it with his sleeve. He looks round to see if anybody saw.",
        "Vico's market. Vico has just sold somebody their own hat.",
        "The watchtower. There's a jackdaw on top, looking back at you through nothing at all.",
        "The hills to the south. Two sheep. One sheep. That one was a rock.",
        "The river. A fish jumps. You're the only person in the world who saw it.",
        "Talla's forge. She waves without looking up. How does she do that?",
        "A cloud shaped like a cloud. You'd think that would happen more."};
    g->sound = RUSTLE;
    if (p->table & DAWN_CAME && p->sunrises % 3 == 0)
        return "The hill where the sun comes up. It has done it every day since. You check anyway.";
    return views[p->sunrises % COUNT(views)];
}
static const char *shelf(Game *g) {
    static const char *const kept[KEEPSAKES_UP] = {
        "A brass cog from the keeper under the tower. It still turns a little, when nobody has asked it to.",
        "A shackle from the Undertow's anchor. It's heavier than it looks, and it looks heavy.",
        "A twig from Old Hedge. It's flowered twice up here. It must like the company.",
        "A thorn from the Briar King's crown. He said to keep it. He doesn't want it back.",
        "The Big Copper's lid. It makes a very good hat for a spider.",
        "One rivet from the Colossus. It hums when there's a storm.",
        "A glass bead from the Big Dim. Hold it up and it's evening in there.",
        "A splinter of the tall mirror. It still pays you compliments, but quietly.",
        "A strap from the empty armor. It's been polished. By whom?",
        "An icicle from the bad winter. It hasn't melted. It isn't cross any more."};
    int n = 0;
    for (int i = 0; i < KEEPSAKES_UP; i++)
        n += hooked(&g->p, i);
    g->sound = UI;
    if (!n)
        return "Ten small hooks and nothing on them yet. It's for keeping something from each of the big ones.";
    do
        g->drawing.shown = g->drawing.shown % KEEPSAKES_UP + 1;
    while (!hooked(&g->p, g->drawing.shown - 1));
    return kept[g->drawing.shown - 1];
}
static const char *pot(Game *g, int k) {
    Save *p = &g->p;
    static const char *const grows[POTS][3] = {
        {"You water the first pot. Something in the soil yawns.", "A green snout comes up, and two leaves like ears. It yawns again.",
         "It's a snapdragon. A real one. It opens its mouth, has a think, and goes back to sleep."},
        {"You water the second pot. It turns its back on you. How? It's a pot.", "A curled fern, sulking. You tell it that it's doing well. One leaf uncurls.",
         "The sulky fern has opened. It's enormous. It would like you to know that it did this by itself."},
        {"You water the third pot. Ting.", "Three little stalks, each with a bud. Ting. Ting. Ting.",
         "A row of bellflowers. They ring when you walk past, and stop when you look."},
        {"You water the last pot. Nothing. It's very good at it.", "A tree. It's as tall as your thumb, and it has a tiny bird's nest in it.",
         "The very small tree is as tall as your boot. Something very small has moved into the nest. It sings."}};
    static const char *const daily[POTS] = {"The snapdragon sneezes, and a starbloom petal lands on your hand. It was saving it.",
                                            "The sulky fern has grown you some honeycomb. That isn't how ferns work. You decide not to say so.",
                                            "The bellflowers play you something with four notes. There's a starbloom in the middle, tucked in like a letter.",
                                            "The very small bird has left you one coin on a leaf. You've no idea where it got it."};
    if (p->cottage & (unsigned)TENDED << k) {
        g->sound = UI;
        return "It's had its water. Come and see it tomorrow. Plants don't like being stared at either.";
    }
    // Do not spend the morning's gift if it cannot come with us.
    if (potStage(p, k) == 3) {
        if (k == 3) {
            if (!fitsPurse(p, 1))
                return "The bird has a coin for you. Make room in your purse first. It'll sit on it for now.";
            p->gold++;
        } else if (!changeStock(p, k == 1 ? COMB : STARBLOOM, 1)) {
            return k == 1 ? "Honeycomb! Make room for one in your pack. The fern will hang on to it."
                          : "Make room for one starbloom in your pack. It'll keep on growing here.";
        }
    }
    int stage = potStage(p, k);
    g->save = 1;
    g->sound = CHIME;
    p->cottage |= (unsigned)TENDED << k;
    if (stage < 3) {
        p->cottage += (unsigned)POT_STAGE << (2 * k);
        gainExperience(p, 4);
        return grows[k][stage];
    }
    return daily[k];
}
const char *cottageVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= SUN_POT && site < SUN_POT + POTS)
        return pot(g, site - SUN_POT);
    switch (site) {
    case COTTAGE_PLANS:
        g->page = COTTAGE_BOOK;
        g->drawing = (Drawing){0};
        g->notice = 0;
        g->sound = RUSTLE;
        return NULL;
    case ATTIC_LADDER:
        go(g, COTTAGE_LOFT, 0, -1.9f, 0);
        return NULL;
    case ATTIC_DOWN:
        go(g, HOME, 1.5f, 2.4f, PI);
        return NULL;
    case SUN_DOOR:
        go(g, SUNROOM, 0, -1.9f, 0);
        return NULL;
    case SUN_OUT:
        go(g, FIELD, SUNROOM_X, SUNROOM_Z - SUNROOM_DEEP - .9f, PI);
        return NULL;
    case ATTIC_GLASS:
        return spyglass(g);
    case ATTIC_SHELF:
        return shelf(g);
    case ATTIC_BED: { // It's for a visitor. Until there is one, it's for this.
        static const char *const heights[] = {"Boing", "Boing!", "BOING", "Nearly the ceiling", "You touched the beam", "Nobody saw. Go on"};
        int n = g->drawing.bounces++;
        g->vy = 6.2f + .4f * (n < 5 ? n : 5);
        g->sound = DOWNSTROKE;
        note(g, heights[n < (int)COUNT(heights) ? n : (int)COUNT(heights) - 1]);
        return NULL;
    }
    case ATTIC_WEB:
        g->sound = UI;
        return "The spiders kept this corner. It's very neat. There's a tiny sign. It says PRIVATE, or it's a fly.";
    case PORCH_SWING: {
        static const char *const idle[] = {"You sit on the swing. Creak. Creak. That's all. It's wonderful.",
                                           "You sit on the swing and watch the road. Two people wave. You wave back at both, in the wrong order.",
                                           "You sit on the swing. A leaf comes down, takes its time, and lands on your knee.",
                                           "You sit on the swing until the smoke from Talla's chimney has made a horse and then half a horse."};
        p->hp = 100;
        g->energy = g->mana = 100;
        g->sound = RUSTLE;
        return idle[p->sunrises % COUNT(idle)];
    }
    default:
        g->sound = UI;
        return "Tansy has left a note. 'WATER THEM ONCE A DAY. DO NOT TELL THE FERN IT'S A FERN.'";
    }
}

int cottageRows(const Save *p) {
    return COTTAGE_WORKS + (built(p, WORK_PAINT) ? 2 : 0);
}
void cottageInput(Game *g, unsigned h) {
    Save *p = &g->p;
    Drawing *d = &g->drawing;
    if (h & (B | START | SELECT)) {
        if (d->sure && (h & B)) {
            d->sure = false;
            return;
        }
        g->page = PLAY;
        g->notice = 0;
        return;
    }
    int rows = cottageRows(p);
    if (h & (UP | DOWN)) {
        d->row = (d->row + (h & UP ? rows - 1 : 1)) % rows;
        d->sure = false;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (d->row >= COTTAGE_WORKS) {
        int step = !!(h & (RIGHT | A)) - !!(h & LEFT);
        if (!step)
            return;
        bool wall = d->row == COTTAGE_WORKS;
        int n = wall ? WALL_COLORS : ROOF_COLORS, at = ((wall ? wallColor(p) : roofColor(p)) + step + n) % n;
        unsigned unit = wall ? WALL_COLOR : ROOF_COLOR;
        p->cottage = (p->cottage & ~(7u * unit)) | (unsigned)at * unit;
        g->save = 1;
        g->sound = SPLASH;
        return;
    }
    if (!(h & A))
        return;
    const CottageWork *w = cottageWorks + d->row;
    if (built(p, d->row)) {
        note(g, "That's done already");
        return;
    }
    if (p->gold < w->price) {
        note(g, "Not enough coins yet. It'll wait.");
        return;
    }
    if (!d->sure) {
        d->sure = true;
        return;
    }
    d->sure = false;
    p->gold -= w->price;
    p->cottage |= d->row == WORK_POND ? (unsigned)POND_DUG : 1u << d->row;
    g->save = 1;
    g->sound = BELL;
    note(g, "Bang. Bang. Bang. Done!");
}
