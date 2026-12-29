#include "game.h"
#include "coast.h"

// Nobody remembers who hung them. They were all cast on the same afternoon out
// of the same pot, so when one rings the others hum. Each has its own name.
static const struct {
    const char *name, *first;
} bells[FAR_STOPS] = {
    [MAP_VALE] = {"Old Marmalade", "It says OLD MARMALADE round the rim, and underneath, very small, RING ME."},
    [MAP_WINDMERE] = {"Barley", "Barley has a wasp living in it. The wasp doesn't mind."},
    [MAP_BELLWATER] = {"Drip", "Drip is always a bit damp, and always a bit late."},
    [MAP_SPINE] = {"Mitten", "Somebody has knitted Mitten a hat."},
    [MAP_BLACKROOT] = {"Acorn", "Acorn hums before you touch it. Trees gossip."},
    [MAP_BELLBOUGH] = {"Little Sister", "Little Sister is the smallest bell in a town full of bells, and the loudest."},
    [MAP_OWLHOLD] = {"Sergeant", "Sergeant goes DONG and then waits to see that you've stood up straight."},
    [MAP_MARCH] = {"Wellington", "Wellington is full of water. It gargles."},
    [MAP_CHOIR] = {"The Alto", "The Alto has been waiting three hundred years for somebody to give it the note."},
    [MAP_CRYPT] = {"Hush-a-bye", "Hush-a-bye rings very, very softly. Everything down here is trying to sleep."},
    [MAP_BRIAR] = {"Thimble", "The hedges have grown round Thimble, and politely left a gap for the rope."},
    [MAP_WILD] = {"Bramblejam", "Bramblejam is sticky. Nobody will say why."},
    [MAP_COURT] = {"Your Majesty", "Your Majesty would like to be asked nicely."},
    [MAP_INN] = {"Second Breakfast", "Second Breakfast has rung for every meal ever served here, and some that weren't."},
    [MAP_CELLAR] = {"Saucepan", "Saucepan isn't really a bell. It wanted to join in."},
    [MAP_EMBER] = {"Toast", "Toast is warm right through. You could butter it."},
    [MAP_MINE] = {"Echo", "Echo rings twice. The second one is the mountain."},
    [MAP_WORKINGS] = {"Clocking-Off", "Clocking-Off has been ringing home time for years. Nobody told the machines."},
    [MAP_HUSHWATER] = {"Tiptoe", "Tiptoe is wearing a sock."},
    [MAP_PILLOW] = {"Yawn", "You ring it, and then you have to do one yourself."},
    [MAP_UNLIT] = {"Nightlight", "Nightlight glows a bit. It's proud of that."},
    [MAP_COAST] = {"Shelly", "Hold it to your ear and you can hear a bell."},
    [MAP_LOOKING] = {"Llib", "Llib is a very ordinary bell. It's the writing that's backward."},
    [MAP_CITY] = {"The Mayor", "The Mayor has a gold chain, and a small speech prepared."},
    [MAP_PALACE] = {"Lady Clang", "Lady Clang was polished on Tuesday. She'd like you to notice."},
    [MAP_ARMORY] = {"Helmet", "Helmet used to be a helmet."},
    [MAP_WINTER] = {"Icicle", "Icicle goes TINK. It's doing its best."},
    [MAP_GULLY] = {"Borrowed", "Borrowed has a label on it. It says NOT OURS. SORRY. BACK SOON."},
    [MAP_ISLES] = {"Feather", "You ring Feather, and Feather drifts off, and you have to go and fetch it back."},
    [MAP_OSIER] = {"Puddle", "Puddle has a drip in it. You ring it, and it goes ding, and then it goes plip."},
    [MAP_HALFWAY] = {"Tinkle", "Tinkle was a sheep's bell first. If you ring it, six sheep come and look at you."},
    [MAP_DRIP] = {"Splash", "You ring Splash, and a bit of the sea falls off the ceiling to see who it is."},
    [MAP_DAWDLE] = {"Five More Minutes", "You ring it, and somewhere a very small voice says, 'Five more minutes.'"},
    [MAP_TOPSY] = {"Gnod", "It goes GNOD. You ring it again, the other way, and it goes DONG. They like the first one better."},
    [MAP_UM] = {"Er", "It goes... er. Then it goes DING, all in a rush, as if it had only just thought of it."}};

const char *bellWords(const Save *p, int stop) {
    if ((unsigned)stop >= FAR_STOPS)
        return "";
    return farFound(p) < 2 ? "It hums. Find somewhere new, and then ring it. It'll know the way." : bells[stop].first;
}
const char *bellName(int stop) {
    return (unsigned)stop < FAR_STOPS ? bells[stop].name : "";
}
int bellSite(int stop) {
    return (unsigned)stop < FAR_STOPS ? WAYBELL + stop : -1;
}
int bellsRung(const Save *p) {
    return __builtin_popcount(p->bells) + __builtin_popcount(p->moreBells);
}
bool bellRung(const Save *p, int stop) {
    return (unsigned)stop < FAR_STOPS && (stop < 32 ? p->bells : p->moreBells) >> stop % 32 & 1;
}
bool bellReady(const Save *p, int stop) {
    return (unsigned)stop < FAR_STOPS && beenTo(p, stop);
}
// Ting-a-ling: three strikes, a sixth of a second apart. Anything else that
// wants to be heard goes first.
enum { STRIKE = 10, TING = 3 * STRIKE };
static void peal(Game *g, int stop) {
    g->far.bell = stop;
    g->far.peal = TING - 1;
    g->sound = WAY_RING;
}
void pealTick(Game *g) {
    if (g->far.peal <= 0 || g->sound == WAY_RING)
        return;
    if (g->far.peal % STRIKE == 0) {
        if (g->sound)
            return;
        g->sound = WAY_RING;
    }
    --g->far.peal;
}
void ringWaybell(Game *g, int site) {
    Save *p = &g->p;
    if (site < WAYBELL || site >= WAYBELL + FAR_STOPS)
        return;
    int stop = site - WAYBELL;
    if (!bellRung(p, stop)) {
        *(stop < 32 ? &p->bells : &p->moreBells) |= 1u << stop % 32;
        g->save = 1;
    }
    openFarMap(g);
    g->far.at = stop;
    g->far.ring = true;
    peal(g, stop);
}
// The same as walking in at the door, only quicker. Whatever lives there is
// back where it lives, and in the places with a red sign you're by the lamp.
bool rideBell(Game *g, int stop) {
    const Save *p = &g->p;
    if (!bellReady(p, stop) || stop == farStopOf(p->area))
        return false;
    const Site *s = sites + bellSite(stop);
    int pin = guidedTravel(g) || visitingSite(g) >= 0 || wildPin(g) >= 0 ? g->pin : 0;
    if (p->riding)
        dismount(g);
    // A step in front of it, looking at wherever this is.
    float turn = outside(s->area) ? atan2f(-s->x, -s->z) : 0;
    Point at = {s->x + 1.2f * sinf(turn), s->z + 1.2f * cosf(turn)};
    if (solid(s->area, at.x, at.z, .45f) || occupied(g, s->area, at.x, at.z, .45f))
        at = (Point){s->x, s->z};
    // Nobody can be in the caves with the tide in, so it goes out for you.
    if (s->area == TIDE_CAVES || s->area == LOOKING_ROOMS)
        g->p.coast |= SEA_OUT;
    enter(g, s->area, at.x, at.z);
    populate(g);
    g->pin = pin;
    g->p.yaw = g->face = turn;
    g->pitch = .06f;
    g->page = PLAY;
    g->far.ring = false;
    updateCamera(g, true);
    char line[80];
    snprintf(line, sizeof line, "%s   /   %s", bells[stop].name, places[s->area].name);
    note(g, line);
    peal(g, stop); // And that one answers
    return true;
}
