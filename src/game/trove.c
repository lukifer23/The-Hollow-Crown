#include "game.h"
#include "earnings.h"

const ArmTrail armTrails[ARMS] = {
    [BODKIN] = {"Bodkin",
                "Quick, thin, and longer than it ought to be. The first cut steps in.",
                {12, 13, 14},
                {"There's a glove in the ice, as big as your thumb. DAME PIPKIN. TALLEST KNIGHT IN HER FAMILY. GONE UP THE WHITE SPINE.",
                 "A helmet that would fit a goose. Inside, it says: LEFT MY SWORD IN THE MARCH. IT WAS RAINING AND I HAD SHOPPING.",
                 "Bodkin! Dame Pipkin couldn't reach anybody, so she got there first instead. It's a very quick sword. Pick it in your pack."}},
    [HOPSCOTCH] = {"Hopscotch",
                   "Arrows hop. Off a wall, or off a foe, and round to the next one.",
                   {15, 16, 17},
                   {"Chalk lines light up. A girl with a bow, and a duck who isn't worried. MISSED AGAIN. NEXT PICTURE AT OWLHOLD.   - PIM",
                    "Now the arrow goes off a wall, off a bucket and round a corner. The duck looks worried. LAST ONE'S WEST OF THE BELL, AT HOME.",
                    "It's a picture of a bow, and then it's a bow. Hopscotch! Pim couldn't aim, so she taught her arrows to look for themselves. The duck was fine."}},
    [COME_BACK] = {"Come-Back",
                   "Light hits on its way out and on its way back.",
                   {21, 22, 23},
                   {"A wizard's hat, frozen solid. WENDLE, says the label. IF FOUND, I'M PROBABLY IN KING'S REST. I LOSE THINGS.",
                    "A chalk wizard, looking under a chalk chair. LOST MY STAFF. IT ALWAYS COMES BACK. LAST SEEN EAST OF THE BELL IN HEARTHVALE.",
                    "Come-Back! It was on its way home to him, three hundred years late. Throw its light and it turns round and comes back to you."}},
    [NUMBER_NINE] = {"Number Nine",
                     "Stun small foes. Bat shots back. Cook outside with Y in Supplies.",
                     {18, 19, 20},
                     {"Crack! There's a spoon in there as long as you are. On the bowl it says COLD. YOU WANT BLACKROOT. IT'S WARMER.",
                      "Crack! An egg cup the size of a bath. WARMER. NOW TRY UNDER THE MOUNTAIN. MIND YOUR FINGERS.",
                      "HOT! Gran Tottle threw eight pans at the moon. She kept Number Nine because it rang. Wield it outside. Y in Supplies cooks a dish you know."}}};
const char *const setNames[SETS] = {"Lost bells", "Odd socks", "Painted stones"};
static const char *const pieces[SETS][SET_SIZE] = {
    {"CLONK. It's a sheep's bell. The sheep's been telling everybody that it was stolen.",
     "Ting! It's off a windmill cat. The mice clubbed together and hid it.",
     "Blop. It's been in the water so long that it only rings underneath.",
     "Tink. It's off a snow boot. Somebody up here had one very quiet foot all winter.",
     "Donk. A shop bell. A squirrel's been using it to tell himself that he's come in.",
     "Ping! It's off a tree house. It fell out in the spring and nobody liked to say.",
     "Bong. It's off a very small boat. It rings if you're about to be late.",
     "A glass bell. It doesn't ring until you've stopped listening. There! No. There!"},
    {"A yellow sock. It's got a hole in it, and somebody has knitted a smaller sock for the hole.",
     "A sock with a windmill on it. When you put it on the line, it goes round.",
     "A very wet sock. It wasn't lost. It was having a swim.",
     "A sock with a bobble on the toe. That's the wrong end. It knows. It's proud of it.",
     "A long green sock. A caterpillar lived in it, and has left it very tidy.",
     "A sock that's nice and warm. It's always been nice and warm. Don't ask it how.",
     "A gray sock, fast asleep. You put it in your pocket without waking it.",
     "A velvet sock, with a crown on it. The king had one cold foot, and he never told anybody."},
    {"A stone with a round face painted on it. It looks as though it's just thought of something.",
     "A stone with its cheeks puffed out. It's been holding its breath since you came round the corner.",
     "A stone with a leaf for a hat. It's winking. You're almost sure that it's winking.",
     "A stone with spectacles. It's been marking the other stones out of ten.",
     "A stone with a mustache. It would like you to call it Captain.",
     "A stone with rosy cheeks. It's from under the mountain, and it's only ever been hot.",
     "A stone with a blue face and a great big smile. The sea's told it a joke.",
     "A stone with a very small crown. It nods to the others. The others have started nodding back."}};

int armStep(const Save *p, int k) {
    return p->arms >> (2 * k) & 3;
}
bool ownsArm(const Save *p, int k) {
    return armStep(p, k) == ARM_STEPS;
}
int armsOwned(const Save *p) {
    int n = 0;
    for (int k = 0; k < ARMS; k++)
        n += ownsArm(p, k);
    return n;
}
// Is it the other one of the pair? The four that you've always had stay in the pack.
bool wields(const Save *p, int k) {
    return p->arms & (unsigned)ARM_READY << k;
}
int armOf(int weaponId) {
    return weaponId == SWORD ? BODKIN : weaponId == BOW ? HOPSCOTCH : weaponId == STAFF ? COME_BACK : weaponId == MAUL ? NUMBER_NINE : -1;
}
bool holds(const Save *p, int weaponId) {
    int k = armOf(weaponId);
    return k >= 0 && wields(p, k);
}
bool hasPair(const Save *p, int weaponId) {
    int k = armOf(weaponId);
    return (k >= 0 && ownsArm(p, k)) || (weaponId == SWORD && ownsLongwatch(p));
}
void swapArm(Save *p, int weaponId) {
    int k = armOf(weaponId);
    if (weaponId == SWORD && ownsLongwatch(p)) { // Three swords go round in a ring
        bool thin = wields(p, BODKIN), tall = longReady(p);
        p->arms &= ~((unsigned)ARM_READY << BODKIN | LONG_READY);
        if (!thin && !tall && ownsArm(p, BODKIN))
            p->arms |= (unsigned)ARM_READY << BODKIN;
        else if (!tall)
            p->arms |= LONG_READY;
        return;
    }
    if (k >= 0 && ownsArm(p, k))
        p->arms ^= (unsigned)ARM_READY << k;
}
// The pack and portrait use the same pairs. Never choose the other
// half of a pair when only the first weapon belongs to this traveler.
bool equipArm(Save *p, int id, bool other) {
    if (!p->weapon || !weapon(id) || (id == MAUL && !p->maul))
        return false;
    if (other && hasPair(p, id))
        swapArm(p, id);
    else if (other || p->weapon == id)
        return false;
    p->weapon = id;
    return true;
}
int treasuresFound(const Save *p) {
    return __builtin_popcount(p->oddities & ((1u << ODDITIES) - 1));
}
int setCount(const Save *p, int set) {
    return __builtin_popcount(p->keeping >> (SET_SIZE * set) & 255);
}
bool setShown(const Save *p, int set) {
    return p->keeping & (unsigned)SET_SHOWN << set;
}
static int smallOnes(const Save *p) {
    return setCount(p, LOST_BELLS) + setCount(p, ODD_SOCKS) + setCount(p, PAINTED_STONES);
}
int onShow(const Save *p) {
    return treasuresFound(p) + armsOwned(p) + smallOnes(p);
}
bool validTrove(const Save *p) {
    if (p->ferryWalk > FERRY_WALK || (p->ferryWalk && !treasured(p, HALF_TICKET)))
        return false;
    if (p->arms & ~(unsigned)ARMS_BITS || p->oddities & ~(unsigned)ODD_BITS || p->keeping & ~(unsigned)SET_BITS)
        return false;
    if (!validLamp(p) || !validRival(p))
        return false;
    for (int k = 0; k < ARMS; k++)
        if (wields(p, k) && !ownsArm(p, k))
            return false;
    for (int k = 0; k < SETS; k++)
        if (setShown(p, k) && setCount(p, k) < SET_SIZE)
            return false;
    if (p->keeping & SOCKS_OFF && !setShown(p, ODD_SOCKS))
        return false;
    if (p->arms & (SAW_CELLAR | MET_VELVET) && (!(p->flags & DEED) || !(p->arms & SAW_CELLAR)))
        return false;
    return (p->area != TREASURE_HALL || p->arms & SAW_CELLAR) && (!(p->keeping >> 24 & 7) || p->arms & SAW_CELLAR);
}
// Which trail a hiding place is on, and how far along. Or neither.
static int trailOf(int prop, int *step) {
    for (int k = 0; k < ARMS; k++)
        for (int i = 0; i < ARM_STEPS; i++)
            if (armTrails[k].steps[i] == prop) {
                *step = i;
                return k;
            }
    return -1;
}
bool propDone(const Save *p, int prop) {
    int step = 0, k = trailOf(prop, &step);
    return k < 0 ? treasured(p, prop) : armStep(p, k) > step;
}
static int poolOf(int prop) {
    int n = 0;
    for (int i = 0; i < prop; i++)
        n += propAsks(i) == ASKS_FROST;
    return n;
}
bool poolFrozen(const Save *p, int prop) {
    return p->oddities & (unsigned)FROZEN_POOL << poolOf(prop);
}
bool propOpen(const Game *g, int prop) {
    return g->trove.open == prop + 1 || propDone(&g->p, prop) || (propAsks(prop) == ASKS_FROST && poolFrozen(&g->p, prop));
}
static bool canAsk(const Save *p, int asks) {
    return asks == ASKS_FROST ? knowsFrost(p) : asks == ASKS_GLOW ? (p->deep & KNOWS_GLOW) != 0 : asks == ASKS_RING ? p->maul != 0 : true;
}
// A hiding place that would like whatever you're about to do.
int propNear(const Game *g, int asks, float reach) {
    for (int i = 0; i < PROPS; i++) {
        const Site *s = sites + ODD_PLACE + i;
        if (s->area == g->p.area && propAsks(i) == asks && !propOpen(g, i) && dist(s->x - g->p.x, s->z - g->p.z) < reach)
            return i;
    }
    return -1;
}
static void unlock(Game *g, int prop) {
    int asks = propAsks(prop);
    const Site *s = sites + ODD_PLACE + prop;
    static const char *const did[] = {"Clunk!   /   It's opened", "Three!   /   Up it comes", "It trusts you   /   Have a look",
                                      "Frozen!   /   Walk out and see", "Oh, look!   /   There's a picture", "Crack!   /   Look inside"};
    static const int noise[] = {CHIME, CHIME, OWL_CALL, FROST_SOUND, MAGIC, SHATTER_SOUND};
    static const Color bits[] = {0xffd98a, 0xffd98a, 0xffd98a, 0xd6f6ff, 0xffe6a0, 0xd8c8b0};
    g->trove = (Trove){.open = prop + 1};
    if (asks == ASKS_FROST) {
        g->p.oddities |= (unsigned)FROZEN_POOL << poolOf(prop);
        g->save = 1;
    }
    impact(g, s->x, s->z, .8f, bits[asks], 3);
    note(g, did[asks]);
    g->sound = noise[asks];
}
void askProps(Game *g, int asks, float reach) {
    int prop = propNear(g, asks, reach);
    if (prop >= 0)
        unlock(g, prop);
}
static void prize(Game *g, int coins, int xp) {
    Save *p = &g->p;
    giveCoins(g, coins);
    gainExperience(p, xp);
    g->save = 1;
    g->sound = TRUE_NOTE;
}
static const char *hidingPlace(Game *g, int prop) {
    Save *p = &g->p;
    int step = 0, k = trailOf(prop, &step), asks = propAsks(prop);
    const Site *s = sites + ODD_PLACE + prop;
    g->sound = UI;
    if (propDone(p, prop)) {
        static const char *const after[] = {NULL, "It's all quiet now. Somebody has put a tiny sign up. THANK YOU.",
                                            "The eyes have gone in for a nap. You tiptoe.", "It's still frozen. It doesn't seem to mind.",
                                            "The picture's still there, if you know where to look. You always will now.", "Two halves of a rock, and nothing in either. It looks relieved."};
        if (asks == ASKS_ROUND)
            return prop == LEFT_BOOT ? "There's a hole here in the shape of a very smart boot." : "The post says, FERRY RUNNING LATE. SORRY. LOVE, THE FERRY.";
        return asks == ASKS_STILL && prop == ROYAL_LIST ? "The letterbox gives a small, brave rattle. It's feeling much better." : after[asks];
    }
    if (k >= 0 && armStep(p, k) < step) {
        static const char *const early[] = {NULL, NULL, NULL, "A little cold pool, with something under it. It looks like the middle of a story. The first bit must be somewhere else.",
                                            "There's something drawn on this, but it won't make sense yet. You've come in halfway through.",
                                            "Somebody has written on this rock. It's part of a game, and you've missed a turn. There'll be another one first."};
        return early[asks];
    }
    if (propOpen(g, prop)) {
        if (asks == ASKS_FROST && dist(p->x - s->x, p->z - s->z) > 1.45f)
            return "It's frozen hard, all the way across. Walk out to the middle. It'll hold.";
        g->trove = (Trove){0};
        if (k < 0) {
            p->oddities |= 1u << prop;
            prize(g, 25, 20);
            return oddities[prop].found;
        }
        p->arms += (unsigned)ARM_STEP << (2 * k);
        prize(g, step == ARM_STEPS - 1 ? 40 : 10, step == ARM_STEPS - 1 ? 40 : 10);
        if (step == ARM_STEPS - 1)
            p->arms |= (unsigned)ARM_READY << k; // Everybody wants to try it at once.
        return armTrails[k].found[step];
    }
    if (asks <= ASKS_STILL) {
        g->trove = (Trove){.watching = prop + 1, .last = atan2f(p->x - s->x, p->z - s->z)};
        return oddities[prop].closed;
    }
    if (canAsk(p, asks)) {
        unlock(g, prop);
        return NULL;
    }
    if (k < 0)
        return oddities[prop].closed;
    return asks == ASKS_FROST  ? "A little cold pool. There's something out in the middle, but the water won't keep still. Joss, in Bellbough, knows how to ask it to."
           : asks == ASKS_GLOW ? "A blank old stone. There's chalk on it that doesn't show in ordinary light. Tuck, in Hushwater, knows about the other sort."
           : prop == 23        ? "A rock with a staff-shaped dent in it, and a crack. It hums when you go away and stops when you come back. Talla's bell maul might open it."
                               : "It's cracked, and there's something in there that goes clang. You'd want a very big hammer. Talla makes one.";
}
// Somebody who can teach you, if you'd only be told to go and learn it.
int propSite(const Save *p, int prop) {
    int asks = propAsks(prop);
    return canAsk(p, asks) ? ODD_PLACE + prop : asks == ASKS_FROST ? FROST_TUB : asks == ASKS_GLOW ? TUCK : SMITH;
}

static const char *pickUp(Game *g, int k) {
    Save *p = &g->p;
    int set = k / SET_SIZE;
    p->keeping |= 1u << k;
    prize(g, 3, 5);
    g->sound = set == LOST_BELLS ? BELL : set == ODD_SOCKS ? RUSTLE : WOOD_HIGH;
    char line[80];
    snprintf(line, sizeof line, setCount(p, set) == SET_SIZE ? "%s   /   All eight! Take them home" : "%s   /   %d of 8", setNames[set], setCount(p, set));
    note(g, line);
    return pieces[set][k % SET_SIZE];
}

static void go(Game *g, int area, float x, float z, float yaw) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    g->trove = (Trove){0};
}
static const char *arch(Game *g, int k) {
    static const char *const empty[ARMS] = {
        "Red velvet, and a space for something long, thin and quick. The label says BODKIN. LAST SEEN WITH DAME PIPKIN, WHO WAS LAST SEEN UNDER A CHAIR.",
        "Red velvet, and a space for a bow. The label says HOPSCOTCH. SOMEBODY HAS DRAWN A DUCK ON THIS LABEL. IT WASN'T ME.   - V",
        "Red velvet, and a space for a staff. The label says COME-BACK. IT HASN'T.",
        "Red velvet, and a space for something very round. The label says NUMBER NINE. NUMBERS ONE TO EIGHT ARE ON THE MOON."};
    g->sound = UI;
    if (!ownsArm(&g->p, k))
        return empty[k];
    static const char *const full[ARMS] = {
        "Bodkin, on red velvet. It's the only sword in the room that's standing on tiptoe.",
        "Hopscotch, on red velvet. Somebody has chalked one, two, three on the floor. You hop it. You have to.",
        "Come-Back, on red velvet. Velvet took it down to dust it, put it in a drawer and turned round. It was back.",
        "Number Nine, on red velvet. If you tap it very gently, the whole cellar hums a tune. It's a tune about eggs."};
    return full[k];
}
static const char *plinth(Game *g, int k) {
    static const char *const story[ODDITIES] = {
        "Sir Nearly's Left Boot. It's facing the door. By tomorrow it'll have nearly got there. It saves you a bit of puff when you dodge.",
        "A Jar of Last Summer. There's a bee, a long way off, and somebody laughing. Your sun tea heals ten more points.",
        "The Fish Who Knew. She brings your mana back faster. You ask her what's for tea. She knows. You can tell that she knows.",
        "A Pebble with Ambitions. Your maul hits harder. It's asked for a flag on top and a small cloud.",
        "An Owl's Spare Ear. Your arrows hit harder. You whisper hello into it. Somewhere in Blackroot, something says hello back.",
        "The Acorn That Said No. Your stamina comes back faster. Velvet offers it water every morning, just in case. It says no.",
        "The Emergency Biscuit. It mends you below 40 health. The teeth marks are three hundred years old, very small and very sorry.",
        "Half a Ferry Ticket. Three coins at sunrise. Travel an hour to dry each stamp. You hope the other half is having a nice trip.",
        "A Sneeze in a Bottle. Your staff hits harder. DO NOT SHAKE. DO NOT TICKLE. Nobody's put a feather near it. Good.",
        "A Pocketful of Dark. Your Glow lasts longer. It's on black velvet, so you'll have to take the label's word for it.",
        "The Wave That Stayed. Your Frost lasts longer. It goes up. It goes down. It waves. That's three jokes, and it knows them all.",
        "The King's Shopping List. One extra coin per foe you beat. Eggs. String. Candles, lots. At the foot, very small, something nice for the others."};
    g->sound = UI;
    if (k == HALF_TICKET && treasured(&g->p, k) && !g->p.ferryWalk && !fitsPurse(&g->p, 3))
        return "Half a Ferry Ticket. Mind your purse! At sunrise you only get as much of the three coins as will fit.";
    if (k == HALF_TICKET && g->p.ferryWalk)
        return "Wet ink on your ticket. Travel an hour by the town clock to dry a stamp. Then leave room for three coins at sunrise.";
    if (treasured(&g->p, k))
        return story[k];
    static char line[158];
    snprintf(line, sizeof line, "An empty stand, very well dusted. There's a label ready. It says: SOMETHING FROM %s. The writing's hopeful.", places[sites[ODD_PLACE + k].area].name);
    return line;
}
static const char *setWall(Game *g, int set) {
    static const char *const finished[SETS] = {
        "All eight are up! Velvet pulls one string and they play. There's a set for your front door too. It'll sing when you walk past.",
        "Eight socks, and not one pair! Four of them would fit a horse. You measure Rowan in your head. Rowan's going to look WONDERFUL.",
        "All eight, round the fountain, and up comes the water! They'd like to see the sky too, so they've lined up along your garden path."};
    Save *p = &g->p;
    int n = setCount(p, set);
    static const char *const whose = "Eight socks, and not one pair! Four of them would fit a horse. There's a sunhart called Rowan at Windmere. He'd look WONDERFUL in them.";
    bool noHorse = set == ODD_SOCKS && !(p->sunhart & FED_ROWAN);
    if (n == SET_SIZE && !setShown(p, set)) {
        p->keeping |= (unsigned)SET_SHOWN << set;
        prize(g, 60, 40);
        g->trove.tune = set == LOST_BELLS ? SET_SIZE : 0;
        return noHorse ? whose : finished[set];
    }
    g->sound = UI;
    if (n == SET_SIZE) {
        if (set == LOST_BELLS) {
            g->trove.tune = SET_SIZE;
            return "You pull the string. Clonk, ting, blop, tink, donk, ping, bong, and one that you only hear afterwards.";
        }
        if (set == PAINTED_STONES)
            return "The one with the mustache salutes. The one with the crown pretends that it was for her.";
        if (noHorse)
            return whose;
        p->keeping ^= SOCKS_OFF;
        g->save = 1;
        return p->keeping & SOCKS_OFF ? "You take Rowan's socks in for a wash. Rowan sighs, all the way from the stable."
                                      : "Rowan's socks are clean and dry, and back on. One, two, three, four. None of them match. It's perfect.";
    }
    // Where to look for the next one, by name.
    static char line[158];
    int next = nextPiece(p, set);
    static const char *const what[SETS] = {"a hook", "a peg", "a space on the rim"};
    snprintf(line, sizeof line, "%d of 8. There's %s for the rest. Velvet has stuck a pin in the map, by %s. It says: ONE HERE, I THINK. SMALL.", n, what[set], places[sites[KEEPING + next].area].name);
    return line;
}
int nextPiece(const Save *p, int set) {
    int far = -1;
    for (int i = 0; i < SET_SIZE; i++) {
        int k = set * SET_SIZE + i;
        if (p->keeping >> k & 1)
            continue;
        if (sites[KEEPING + k].area == p->area)
            return k;
        int stop = farStopOf(sites[KEEPING + k].area);
        if (far < 0 || (!beenTo(p, farStopOf(sites[KEEPING + far].area)) && beenTo(p, stop)))
            far = k;
    }
    return far;
}
int nextTreasure(const Save *p) {
    int far = -1;
    for (int k = 0; k < ODDITIES; k++) {
        if (treasured(p, k))
            continue;
        bool able = canAsk(p, propAsks(k)), been = beenTo(p, farStopOf(sites[ODD_PLACE + k].area));
        if (sites[ODD_PLACE + k].area == p->area && able)
            return k;
        if (far < 0)
            far = k;
        else {
            bool farAble = canAsk(p, propAsks(far)), farBeen = beenTo(p, farStopOf(sites[ODD_PLACE + far].area));
            if (able + 2 * been > farAble + 2 * farBeen)
                far = k;
        }
    }
    return far;
}
static const char *velvet(Game *g) {
    Save *p = &g->p;
    g->sound = SNUFFLE;
    if (!(p->arms & MET_VELVET)) {
        p->arms |= MET_VELVET;
        g->save = 1;
        return "Oh! OH! A visitor! I'm Velvet. I'm the keeper. Gran dug this cellar for treasures, and I've dusted it every day. We just haven't got any. Yet.";
    }
    int n = onShow(p);
    if (n == ODDITIES + ARMS + SETS * SET_SIZE) {
        static const char *const all[] = {"Every stand. Every hook. Every peg. I told Gran. I went out to the garden and I told her. She'd have liked the biscuit best.",
                                          "I've had to make a sign that says FULL. I've been practicing the letters since I was four.",
                                          "Do you know what I do now, when I've finished dusting? I just stand here. It's the best bit."};
        return all[g->trove.remark++ % COUNT(all)];
    }
    if (!n)
        return "Twelve stands, four arches, and eight of everything else. Look on the notice board by the bell. I put the notices up myself. I had to stand on a bucket.";
    static const char *const some[] = {"Careful, I've just polished that bit. And that bit. I'm very fond of a feather duster. This one's called Susan.",
                                       "People will come, you know. They'll say, 'Ooh.' I've been saying it to myself, to keep the room in practice.",
                                       "Gran always said, a treasure isn't what it cost. It's whether you'd run back into the rain for it.",
                                       "If you're stuck, read the labels. I wrote them before we had the things. That's called looking ahead."};
    return n < 6 && g->trove.remark == 0 ? g->trove.remark++, "You FOUND some! They're real! I've put them out already. Do you want to see? Of course you do, you found them. LOOK!"
                                         : some[g->trove.remark++ % COUNT(some)];
}
bool cellarGuest(const Save *p) {
    return p->arms & MET_VELVET && onShow(p) >= 3;
}
int guestToday(const Save *p) {
    return p->sunrises % GUESTS_SHOWN;
}
static const char *guest(Game *g) {
    const Save *p = &g->p;
    static const char *const says[GUESTS_SHOWN][3] = {
        {"I've come all the way from Windmere on a bus made of goat. Velvet, dear, this is SPLENDID. Is there a gift shop?",
         "I shall tell my sister about that. She's got a spoon from Saltwake, and she's never stopped talking about it.",
         "My feet hurt, and I don't mind one bit. That's how you know it's a good museum."},
        {"I'm the inspector. I inspect cellars. This one's got pillars. PILLARS. I've run out of boxes to tick.",
         "Rule six: no licking the exhibits. I only mention it because of the wave. It does look nice.",
         "I came to see if it was safe. I've been here four hours. It's safe. I'm just looking."},
        {"I'm meant to be with my class. They went past the inn, and I went past the inn, but not the same past.",
         "Is that a REAL sock? Whose is it? Can I touch it? I touched it.",
         "When I grow up I'm going to lose something so good that somebody puts it in here."},
        {"In my day a treasure was a warm potato. Mind you, that was a VERY good potato.",
         "I recognize that. That's never been in a museum. That was in my shed! Well, well. It looks better here.",
         "I've sat on benches in eleven kingdoms. This is a nine out of ten. It'd be ten if it had a potato."}};
    g->sound = RUSTLE;
    return says[guestToday(p)][g->trove.remark++ % 3];
}
const char *troveVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= ODD_PLACE && site < ODD_PLACE + PROPS)
        return hidingPlace(g, site - ODD_PLACE);
    if (site >= KEEPING && site < KEEPING + SETS * SET_SIZE)
        return pickUp(g, site - KEEPING);
    if (site >= ARM_ARCH && site < ARM_ARCH + ARMS)
        return arch(g, site - ARM_ARCH);
    if (site >= PLINTH && site < PLINTH + ODDITIES)
        return plinth(g, site - PLINTH);
    if (site >= SET_WALL && site < SET_WALL + SETS)
        return setWall(g, site - SET_WALL);
    switch (site) {
    case CELLAR_HATCH: {
        bool first = !(p->arms & SAW_CELLAR);
        p->arms |= SAW_CELLAR;
        go(g, TREASURE_HALL, 0, -8.4f, 0);
        g->sound = first ? TRUE_NOTE : OVEN_DOOR;
        note(g, first ? "There's a palace under your rug!" : places[TREASURE_HALL].name);
        return NULL;
    }
    case CELLAR_OUT:
        go(g, HOME, -1.7f, -2.9f, .6f);
        note(g, places[HOME].name);
        return NULL;
    case VELVET_MOLE:
        return velvet(g);
    default:
        return guest(g);
    }
}
bool troveOpen(const Save *p, int site) {
    if (site >= KEEPING && site < KEEPING + SETS * SET_SIZE)
        return !(p->keeping >> (site - KEEPING) & 1);
    if (site == CELLAR_HATCH)
        return p->flags & DEED;
    if (site == CELLAR_GUEST)
        return cellarGuest(p);
    return true;
}
// Each of the twelve does one small thing, wherever it's kept.
float dodgeEase(const Save *p) {
    return treasured(p, LEFT_BOOT) ? .8f : 1;
}
int troveDamage(const Save *p, int id) {
    int bonus = id == BOW ? 2 * treasured(p, SPARE_EAR) : id == STAFF ? 2 * treasured(p, BOTTLED_SNEEZE) : id == MAUL ? 3 * treasured(p, PROUD_PEBBLE) : 0;
    if (id == SWORD && longReady(p)) // Steady, and not quick
        return bonus - 2;
    if (holds(p, id)) // Lighter blows, and more of them, one way or another
        bonus -= id == SWORD ? 4 : id == BOW ? 3 : id == STAFF ? 8 : 4;
    return bonus;
}
float weaponReach(const Save *p, int id) {
    if (id == SWORD && longReady(p))
        return 3.4f;
    return holds(p, id) ? id == SWORD ? 3.6f : id == STAFF ? 9 : weapon(id)->reach : weapon(id)->reach;
}
void troveMorning(Save *p) {
    // Existing ticket holders and new finders get the first sunrise.
    // A full purse costs no stamp. A part payment fills the purse once.
    if (!p->ferryWalk && treasured(p, HALF_TICKET) && gainCoins(p, 3))
        p->ferryWalk = FERRY_WALK;
}
void troveTick(Game *g) {
    Save *p = &g->p;
    Trove *t = &g->trove;
    if (g->page != PLAY)
        return;
    if (treasured(p, OLD_BISCUIT) && p->hp > 0 && p->hp < 40 && g->tick % 90 == 0)
        p->hp++;
    t->openFor += t->open > 0;
    if (t->tune && ++t->tuneAt % 22 == 1) {
        static const int notes[SET_SIZE] = {TONE_LOW, WOOD_HIGH, TONE_MIDDLE, CHIME, WOOD_LOW, TONE_HIGH, BELL, TRUE_NOTE};
        g->sound = notes[SET_SIZE - t->tune--];
        t->bell = 20;
        if (!t->tune)
            t->tuneAt = 0;
    }
    t->bell -= t->bell > 0;
    // Eight small bells by the front door, and they know your walk.
    if (p->area == FIELD && setShown(p, LOST_BELLS)) {
        bool near = dist(p->x - DOOR_BELLS_X, p->z - DOOR_BELLS_Z) < 2.4f && g->moving;
        if (near && !t->bell && !g->sound) {
            g->sound = CHIME;
            t->bell = 420;
        }
    }
    if (!t->watching)
        return;
    int prop = t->watching - 1;
    const Site *s = sites + ODD_PLACE + prop;
    float d = dist(p->x - s->x, p->z - s->z);
    if (s->area != p->area || d > 5) {
        *t = (Trove){.bell = t->bell};
        return;
    }
    switch (propAsks(prop)) {
    case ASKS_ROUND: {
        float now = atan2f(p->x - s->x, p->z - s->z), before = t->round;
        t->round += remainderf(now - t->last, 2 * PI);
        t->last = now;
        for (int k = 1; k < 4; k++) // A quarter at a time, so that you know it's counting
            if (fabsf(before) < k * PI / 2 && fabsf(t->round) >= k * PI / 2)
                g->sound = WOOD_HIGH;
        if (fabsf(t->round) >= 2 * PI * .97f)
            unlock(g, prop);
        break;
    }
    case ASKS_HOPS:
        if (g->y > .2f)
            t->up = true;
        else if (t->up && g->y <= 0) {
            t->up = false;
            if (++t->hops == 3)
                unlock(g, prop);
            else {
                note(g, t->hops == 1 ? "One!" : "Two!");
                g->sound = WOOD_LOW;
            }
        }
        break;
    default:
        t->still = g->moving || g->y > 0 || g->attack || g->dodge ? 0 : t->still + 1;
        if (t->still == 70)
            note(g, "Stiller...");
        if (t->still == 200)
            unlock(g, prop);
    }
}
