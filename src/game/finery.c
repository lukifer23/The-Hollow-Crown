#include "game.h"

const Finery finery[FINERY_COUNT] = {
    {"Red bow", "Big, and a bit crooked. That's the right way to wear one.", 20, HAT_PLACE},
    {"Daisy crown", "Ten daisies. They never wilt. Vico won't say how.", 35, HAT_PLACE},
    {"Straw hat", "For sunny roads. A small bird has already asked if it's free.", 45, HAT_PLACE},
    {"Star pins", "Three little stars that keep their light on after dark.", 60, HAT_PLACE},
    {"Felt ears", "Nobody will think you're a cat. The cat might.", 75, HAT_PLACE},
    {"Feather cap", "The feather was a present from a very large bird.", 80, HAT_PLACE},
    {"Toadstool hat", "Red, with white spots. It's nice and dry under there.", 90, HAT_PLACE},
    {"Moon crown", "Silver, with a moon on the front. Only for best. Or for Tuesdays.", 160, HAT_PLACE},
    {"Cloud blanket", "Sky blue, with little white clouds along the hem.", 50, BLANKET_PLACE},
    {"Star blanket", "Midnight blue and gold. Rowan walks taller in it.", 120, BLANKET_PLACE},
    {"Antler ribbons", "Two pink ribbons. They flap when Rowan runs.", 40, ANTLER_PLACE},
    {"Rose garland", "Rowan has only tried to eat it once.", 85, ANTLER_PLACE},
    {"Rabbit scarf", "Knitted for a very small neck. Red and cream.", 30, RABBIT_PLACE},
    {"Tiny top hat", "It stays on, even when hopping. Nobody knows why.", 65, RABBIT_PLACE},
    {"Bellwing bow", "A large blue bow for a small dragon.", 40, BELLWING_PLACE},
    {"Small gold crown", "Bellwings like shiny things. This is the shiniest.", 130, BELLWING_PLACE},
    {"Holly crown", "Real holly, with the prickles turned outward. Made by hand.", 0, HAT_PLACE},
    {"Bee bonnet", "Two feelers on springs. They boing. Made by hand.", 0, HAT_PLACE},
    {"Moth feelers", "Two silver ferns. They like lamps. Made by hand.", 0, HAT_PLACE},
    {"Small tea cozy", "Nought knitted it. It fits a small teapot, or a head.", 0, HAT_PLACE},
    {"Yellow umbrella", "Dabble's best. It sits on your head, so your hands are free.", 0, HAT_PLACE},
    {"Paper crown", "It's made of somebody's homework. Line leaders wear it.", 0, HAT_PLACE},
    {"Head boot", "It's for your head. It's a left one. Upsy has the other.", 0, HAT_PLACE},
    {"Propeller cap", "It goes round when you run. It's never once taken off. Yet.", 0, HAT_PLACE},
    {"Starry nightcap", "Nought's best one. The bobble comes on when it gets dark.", 0, HAT_PLACE}};
_Static_assert((int)FINERY_COUNT < (int)WORN_MASK && (int)FINERY_PLACES * (int)WORN_SHIFT < 32, "one word for what's on");

bool ownsFinery(const Save *p, int id) {
    if (id == STARRY_CAP)
        return p->skyful & COUNTED_TEN;
    if (id == PROPELLER_CAP)
        return umBack(p);
    if (id == HEAD_BOOT)
        return p->topsy & SAID_HELLO;
    if (id == PAPER_CROWN)
        return p->playtime & IN_LINE;
    if (id == BROLLY_HAT)
        return p->wave & GOT_BROLLY;
    if (id == COZY_HAT)
        return p->teapot & FIFTH_UP;
    if (id >= HOLLY_CROWN && id < FINERY_COUNT)
        return handMade(p, (id - HOLLY_CROWN) * SET_PARTS + MADE_HAT);
    return (unsigned)id < FINERY_COUNT && p->finery >> id & 1;
}
int finerOn(const Save *p, int place) {
    return (int)(p->dressed >> place * WORN_SHIFT & WORN_MASK) - 1;
}
int fineryOwned(const Save *p) {
    int n = 0;
    for (int i = 0; i < FINERY_COUNT; i++)
        n += ownsFinery(p, i);
    return n;
}
bool validFinery(const Save *p) {
    if (p->finery & ~FINERY_BITS || p->dressed >> FINERY_PLACES * WORN_SHIFT)
        return false;
    for (int i = 0; i < FINERY_PLACES; i++) {
        int id = finerOn(p, i);
        if (id >= 0 && (!ownsFinery(p, id) || finery[id].place != i))
            return false;
    }
    return true;
}
void wearFinery(Save *p, int id, bool on) {
    int at = finery[id].place * WORN_SHIFT;
    p->dressed = (p->dressed & ~((unsigned)WORN_MASK << at)) | (on ? (unsigned)(id + 1) << at : 0);
}
// Whoever is going to wear it has to have met you.
const char *nobodyToWear(const Save *p, int id) {
    int place = finery[id].place;
    if ((place == BLANKET_PLACE || place == ANTLER_PLACE) && !(p->sunhart & COURIER))
        return "Make friends with Rowan first";
    if (place == RABBIT_PLACE && !adopted(p, HARE))
        return "Make friends with a rabbit first";
    if (place == BELLWING_PLACE && !adopted(p, BELLWING))
        return "Make friends with a bellwing first";
    return NULL;
}
// All or nothing. A refusal leaves the purse and the box as they were.
const char *buyFinery(Save *p, int id) {
    if ((unsigned)id >= FINERY_COUNT || ownsFinery(p, id))
        return "Already yours";
    const char *why = nobodyToWear(p, id);
    if (why)
        return why;
    if (!finery[id].price)
        return id == STARRY_CAP ? "Count to ten with everybody, and Nought gives you one" : id == PROPELLER_CAP ? "Help Um remember, and Whatsername gives you one" : id == HEAD_BOOT ? "Stay to supper in Topsy, and Upsy makes you one" : id == PAPER_CROWN ? "Six small clouds fold these, at Dawdle" : id == BROLLY_HAT ? "Dabble mends these, at Drip End" : id == COZY_HAT ? "Nought is still knitting this one" : "This one's made by hand, up at the fair";
    if (p->gold < finery[id].price)
        return "Not enough coins yet";
    p->gold -= finery[id].price;
    p->finery |= 1u << id;
    wearFinery(p, id, true);
    return NULL;
}

void openFinery(Game *g, bool stall) {
    if (stall)
        g->oldRow = g->row;
    g->page = FINERY_BOX;
    g->box.stall = stall;
    g->box.sure = false;
    int hat = finerOn(&g->p, HAT_PLACE);
    g->row = hat < 0 ? 0 : hat;
    g->spin = 0;
    g->closeUp = false;
    g->notice = 0;
}
void fineryInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (h & B) {
        if (g->box.sure) {
            g->box.sure = false;
            return;
        }
        g->notice = 0;
        g->spin = 0;
        g->closeUp = false;
        if (g->box.stall) {
            // The box changes neither the trading side nor its stock list.
            openShop(g, g->shop);
            g->row = g->oldRow;
        } else {
            g->page = BOOK;
            g->bookTab = OUTFITS;
            g->row = noutfits; // Back on the lid of the box
        }
        return;
    }
    int d = !!(h & DOWN) - !!(h & UP);
    if (d) {
        g->row = (g->row + FINERY_COUNT + d) % FINERY_COUNT;
        g->box.sure = false;
        g->notice = 0;
    }
    g->spin = remainderf(g->spin + clamp(c.turn, -1, 1) * .046f + (h & Y ? PI : 0), 2 * PI);
    if (h & X)
        g->closeUp = !g->closeUp;
    if (!(h & A))
        return;
    int id = g->row;
    if (ownsFinery(&g->p, id)) {
        wearFinery(&g->p, id, finerOn(&g->p, finery[id].place) != id);
        g->save = 1;
        g->sound = CHIME;
        return;
    }
    if (id == STARRY_CAP) {
        note(g, skyfulOpen(&g->p) ? "Count to ten with everybody, and Nought gives you one" : "Nought's still got this one on");
        return;
    }
    if (id == PROPELLER_CAP) {
        note(g, umOpen(&g->p) ? "Help Um remember, and Whatsername gives you one" : "Somebody's forgotten where they put this one");
        return;
    }
    if (id == HEAD_BOOT) {
        note(g, topsyOpen(&g->p) ? "Stay to supper in Topsy, and Upsy makes you one" : "Somebody's still wearing this one. On their head");
        return;
    }
    if (id == PAPER_CROWN) {
        note(g, playOpen(&g->p) ? "Six small clouds fold these, at Dawdle" : "Somebody's still doing this homework");
        return;
    }
    if (id == BROLLY_HAT) {
        note(g, waveOpen(&g->p) ? "Dabble mends these, at Drip End" : "Somebody's still mending this one");
        return;
    }
    if (id == COZY_HAT) {
        note(g, potOpen(&g->p) ? "Nought is knitting it, up on the first isle" : "Somebody's still knitting this one");
        return;
    }
    if (!finery[id].price) { // Nobody sells it. You make it
        if (!wayToTheFair(g))
            note(g, "These get made, up at the Midwinter Fair");
        return;
    }
    if (!g->box.stall) {
        note(g, "Vico sells these. Find him in People.");
        return;
    }
    Save next = g->p;
    const char *why = buyFinery(&next, id);
    if (why) {
        note(g, why);
        return;
    }
    // Some of these take a week of odd jobs. Ask once.
    if (!g->box.sure) {
        g->box.sure = true;
        return;
    }
    g->box.sure = false;
    g->p = next;
    g->save = 1;
    g->sound = BELL;
    note(g, "It's yours!");
}
