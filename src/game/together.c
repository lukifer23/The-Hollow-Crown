#include "conversations.h"
#include "earnings.h"
#include "formation.h"
#include <stdio.h>

const Trick petTricks[ALL_TRICKS] = {
    {"Take a bow", {UP, DOWN, DOWN}, BOWING, "Stellum looks at your hand very carefully, and then steps onto it. \"Good human!\" Nearly.",
     "Stellum bows, right down to the toes, and comes up again. \"Thank you! Thank YOU! You're too kind!\""},
    {"Upside down", {DOWN, LEFT, DOWN}, UPSIDE_DOWN, "Stellum turns YOU upside down, by looking at you sideways. That's not quite it.",
     "Over goes Stellum, and hangs there by two feet and a beak. \"Everything's fallen UP!\""},
    {"The wiggle", {LEFT, RIGHT, LEFT}, DANCE, "Stellum says, \"Wiggle! Wiggle!\" and doesn't move at all. It's the right word, anyway.",
     "One foot, other foot, one foot, other foot, and a shake at the end. \"I've STILL got it!\""},
    {"Be a loaf", {DOWN, DOWN, DOWN}, LOAF, "Claude looks at your hand. He looks at you. He'd like to see some paperwork.",
     "Claude is a loaf. He was a loaf before you asked. You both agree that it went very well."},
    {"Slow blink", {UP, LEFT, RIGHT}, SLOW_BLINK, "Claude shuts one eye. He's saving the other one for later.",
     "Claude shuts both eyes, slowly, and opens them again. It's the nicest trick there is, and he did it for you."},
    {"High paw", {UP, UP, RIGHT}, HIGH_PAW, "Claude puts out a paw, moves your hand three inches to the left, and leaves it there. That's better.",
     "Up comes one large orange paw, and pats you. Twice! Then he washes it, in case anybody saw."},
    {"Give a paw", {RIGHT, UP, RIGHT}, GIVE_PAW, "Sasha gives you her ball. Then her bowl. Then her blanket. She'd give you anything. It's only the paw she's forgotten.",
     "There's the paw! It's heavy. You shake it with both hands, like somebody very important."},
    {"Roll over", {DOWN, LEFT, UP}, TUMMY, "Sasha lies down and waits for the rest of it to happen by itself.",
     "Over she goes. The apple tree shakes. All four paws are in the air, and there's a great deal of tummy."},
    {"Speak", {LEFT, UP, UP}, SIT_DOG, "Sasha thinks of something to say, and then doesn't like to interrupt.",
     "\"WOOF.\" A long way off, somebody drops a plate. Sasha looks extremely pleased."}};

bool knowsTrick(const Save *p, int k) {
    return (unsigned)k < ALL_TRICKS && p->together & (unsigned)KNOWS << k;
}
int tricksKnown(const Save *p) {
    int n = 0;
    for (int k = 0; k < ALL_TRICKS; k++)
        n += knowsTrick(p, k);
    return n;
}
bool satAt(const Save *p, int k) {
    return (unsigned)k < TWO_PLACES && p->together & (unsigned)SAT_AT << k;
}
int placesSat(const Save *p) {
    int n = 0;
    for (int k = 0; k < TWO_PLACES; k++)
        n += satAt(p, k);
    return n;
}
bool outWalking(const Save *p) {
    return p->together & ALONG;
}
bool validTogether(const Save *p) {
    unsigned t = p->together;
    if (t & ~(unsigned)TOGETHER_BITS)
        return false;
    if (t & (KNOWS - 1) && !livesWithYou(p))
        return false;
    for (int k = 0; k < ALL_TRICKS; k++)
        if (knowsTrick(p, k) && petBond(p, k / TRICKS_EACH) < BEST_OF_FRIENDS)
            return false;
    return !(t & CIRCUS_DONE) || tricksKnown(p) == ALL_TRICKS;
}
int nextTwo(const Save *p) { // Somewhere you've been without them, for a start
    int any = -1;
    for (int k = 0; k < TWO_PLACES; k++)
        if (!satAt(p, k)) {
            if (beenTo(p, farStopOf(sites[TWO_PLACE + k].area)))
                return k;
            if (any < 0)
                any = k;
        }
    return any;
}
int nextTrick(const Save *p) { // For somebody who's your best friend already
    for (int k = 0; k < ALL_TRICKS; k++)
        if (!knowsTrick(p, k) && petBond(p, k / TRICKS_EACH) == BEST_OF_FRIENDS)
            return k;
    return -1;
}
bool walkingWithYou(const Save *p) {
    return outWalking(p) && goodForTwo(p->area) && !p->riding &&
           (p->area != SNOW_FAIR || p->braid);
}
static void tell(Game *g, const char *line) {
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->notice = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
static void behind(Game *g) {
    Together *n = &g->together;
    n->area = g->p.area;
    Point start = walkArrival(g, false);
    n->x = start.x, n->z = start.z;
    n->yaw = g->p.yaw;
    n->pace = 0;
    for (int i = 0; i < STEPS_BEHIND; i++)
        n->trail[i][0] = n->x, n->trail[i][1] = n->z;
}

// Two hats on a hook by the front door
static const char *hats(Game *g) {
    Save *p = &g->p;
    int who = partnerOf(p);
    if (!livesWithYou(p))
        return "A row of hooks. One's for your hat. One hasn't got a name on it yet.";
    static const char *const off[NEWCOMERS] = {"\"A walk? I'll bring sandwiches. I've got them on me. I've always got them on me. After you!\"",
                                               "\"A walk? Lovely! You go in front. I'll be right behind you, and if I'm not, stand still and shout.\"",
                                               "\"A walk? Yes, please! I've left the horn at home. I've brought a very small one, though.\""};
    p->together ^= ALONG;
    g->save = 1;
    g->sound = CHIME;
    if (outWalking(p)) {
        behind(g);
        return off[who];
    }
    static const char *const home[NEWCOMERS] = {
        "Two hats. Half a sandwich.", "Hollis found the hook first try!", "Perrin hangs the little horn up too."};
    note(g, placesSat(p) ? home[who] : "Both hats are back on the hook");
    return NULL;
}
static const char *const spoken[TWO_PLACES][NEWCOMERS] = {
    {"\"I bet you could do a pie this shape,\" says Juniper, looking at the river. \"You'd need a very long tin. And permission from the ducks.\"",
     "\"There's the river,\" says Hollis. \"I've had that down as a road for months. It explains the ducks, when you think about it.\"",
     "\"Listen,\" says Perrin. \"Two ducks and a frog. That's nearly a band.\" You both listen until the frog gets shy."},
    {"\"All that wind,\" says Juniper, \"and not one of them's thought to cool a pie with it.\" There's a pause. \"I'll have a word.\"",
     "\"You can see the way we came!\" says Hollis. \"I've never seen that before. It's usually a surprise.\"",
     "\"The mill's in three-four,\" says Perrin, tapping a foot. \"Whoosh, two, three. I didn't bring the horn, so we'll have to just enjoy it.\""},
    {"\"That's a great deal of washing-up,\" says Juniper, when she's looked at the falls for a while. \"Beautiful, though.\"",
     "\"I followed a river once,\" says Hollis. \"It's the only time I've ever got anywhere. They know where they're going, rivers.\"",
     "\"It's the loudest thing I've ever heard,\" says Perrin, very happily, \"and for once, it isn't me.\""},
    {"\"It's dark, isn't it?\" says Juniper. \"Good dark. Like the inside of a cupboard with cake in it.\" She hands you half a sandwich.",
     "\"I'm not lost,\" says Hollis. \"You're here. You can't be lost if there are two of you. It's just a walk.\"",
     "\"The trees hum,\" whispers Perrin. \"I'm not going to join in. It's their turn.\" They manage nearly a whole minute."},
    {"\"Somebody's put SALT on everything,\" says Juniper. \"Finally!\" You share a pasty, and so does a gull.",
     "\"So that's the sea,\" says Hollis. \"I've got it down on nine maps, in nine places. I'll just rub out eight.\"",
     "\"Hello, whale!\" shouts Perrin, at the sea. You wait. It could have been the wind. It was in B flat, though."},
    {"\"Look at it all,\" says Juniper. \"It's been iced!\" She's quiet for a bit. \"I'm glad I moved here.\"",
     "\"I can see our house!\" says Hollis. It's a different house. You don't say so. It's a nice thing to be able to see.",
     "\"You can hear it snow,\" says Perrin. So you sit very close together, and you do."}};
static const char *const found[TWO_PLACES] = {"A duck feather, for the chime", "A lost button, for the chime", "A stone with a hole in it, for the chime", "An acorn that glows, for the chime",
                                              "A pink shell, for the chime", "An icicle that won't melt, for the chime"};
static const char *goodPlace(Game *g, int k) {
    static const char *const alone[TWO_PLACES] = {"Two flat stones by the river, just far enough apart. There's room for somebody else.",
                                                  "A blanket's worth of short grass, out of the wind. There's room for somebody else.",
                                                  "The spray doesn't reach here, and the rainbow does. There's room for somebody else.",
                                                  "The roots make two seats, side by side. There's room for somebody else.",
                                                  "Somebody has pulled two fish boxes up, to look at the sea. One of them's empty.",
                                                  "A bench, with the snow brushed off both ends. There's room for somebody else."};
    static const char *const again[NEWCOMERS] = {"\"Same again?\" says Juniper, and there's a sandwich in your hand before you've finished sitting down.",
                                                 "\"I remember this!\" says Hollis. \"We've been here! I KNOW where this is!\" That's worth coming back for.",
                                                 "You both sit down. Perrin hums something. After a while, so do you."};
    Save *p = &g->p;
    if (!outWalking(p) || !livesWithYou(p)) {
        g->sound = RUSTLE;
        return alone[k];
    }
    if (satAt(p, k)) {
        g->sound = CHIME;
        return again[partnerOf(p)];
    }
    p->together |= (unsigned)SAT_AT << k;
    g->together.brought = k + 1;
    int before = p->xp;
    gainExperience(p, 10);
    g->together.walkXP = p->xp - before;
    g->save = 1;
    g->sound = CHIME;
    return spoken[k][partnerOf(p)];
}
static const char *chime(Game *g) {
    static const char *const some[TWO_PLACES] = {"a duck feather", "a button", "a stone with a hole in it", "an acorn", "a shell", "an icicle"};
    static char line[170];
    const Save *p = &g->p;
    int n = placesSat(p), last = -1;
    if (!livesWithYou(p))
        return "A ring of willow, on a string. It's meant to have things hanging from it, and it hasn't.";
    g->sound = BAND_NOTE;
    g->band.note = 2 + (p->clock / 60 + p->sunrises) % 5;
    if (!n)
        return "A ring of willow, with six hooks and nothing on them. \"It's for things from walks,\" says the label. \"We'd better go on some.\"";
    if (n == TWO_PLACES)
        return "Ting. Tock. Ting-a-ting. A feather, a button, a stone, an acorn, a shell and an icicle. Six walks, all talking at once. It sounds like home.";
    for (int k = 0; k < TWO_PLACES; k++)
        if (satAt(p, k))
            last = k;
    snprintf(line, sizeof line, "Ting. There's %s, and %d hook%s to fill. The needle knows some good places for two.", some[last], TWO_PLACES - n, TWO_PLACES - n == 1 ? "" : "s");
    return line;
}
static const char *companion(Game *g) {
    static const char *const chat[NEWCOMERS][5] = {
        {"\"Are you eating enough? You're walking like somebody who hasn't had a pie.\"", "\"I like it when we don't know where we're going. It tastes better.\"",
         "\"See that hill? Suet. Definitely suet.\"", "\"If anything jumps out, I've got a rolling pin, and the goose taught me how to use it.\"",
         "\"I'm not slow. I'm smelling things.\""},
        {"\"Which way's north? No, don't tell me. ...That way? It's never that way.\"", "\"I'm drawing as we go. This bit's a smudge, but it's a very accurate smudge.\"",
         "\"You walk as if you know where everything is. How do you DO that?\"", "\"I counted my steps. I got to four, and then there was a butterfly.\"",
         "\"If we get split up, I'll be the one going in circles.\""},
        {"\"Parp,\" says a very small horn. \"Sorry. It was looking at a cow.\"", "\"Walking's just drumming with your feet, if you think about it.\"",
         "\"I'm not as shy when we're moving. Have you noticed? I have.\"", "\"I'm making up a tune about today. So far it goes: today, today, today.\"",
         "\"The frog says hello. He's looking after the house.\""}};
    int who = partnerOf(&g->p);
    g->sound = UI;
    return chat[who < 0 ? 0 : who][(g->p.sunrises + g->together.chat++) % 5];
}

// Three signals to a trick. A different one isn't wrong. It's only a different one.
static const char *const petNames[HOUSE_PETS] = {"Stellum", "Claude", "Sasha"};
static const char *tin(Game *g, int pet) {
    static char line[170];
    if (petBond(&g->p, pet) < BEST_OF_FRIENDS) {
        g->sound = RUSTLE;
        snprintf(line, sizeof line, metPet(&g->p, pet) ? "TRICKS, says the tin. \"For best friends,\" it says underneath. %s likes you, and isn't sure about tricks yet." : "TRICKS, says the tin. It doesn't say whose.", petNames[pet]);
        return line;
    }
    Together *n = &g->together;
    n->row = 0;
    for (int k = TRICKS_EACH; k-- > 0;) // Start on one they don't know
        if (!knowsTrick(&g->p, pet * TRICKS_EACH + k))
            n->row = k;
    n->at = n->showing = n->tried = 0;
    g->page = TRICKS_PAGE;
    g->dialog = TRICK_TIN + pet;
    g->notice = 0;
    g->sound = UI;
    if (pet == STELLUM_PET) {
        g->pets.bird.perch = g->pets.bird.was = 0;
        g->pets.bird.flying = g->pets.bird.then = 0;
        g->pets.bird.mood = SIT;
    } else if (pet == SASHA_PET) {
        g->pets.dog.ball = g->pets.dog.carrying = false;
        g->pets.dog.mood = SIT_DOG;
        g->pets.dog.left = 900;
    }
    // Start facing the pupil. The previous conversation may have been
    // across the room, on the other side of Stellum's wooden perch.
    g->pets.look = pet == STELLUM_PET ? stellumPerches[g->pets.bird.perch].yaw
                   : pet == CLAUDE_PET ? g->pets.cat.yaw : g->pets.dog.yaw;
    snprintf(g->msg, sizeof g->msg, "%s", pet == CLAUDE_PET ? "Claude has seen the tin. He's ready to be asked." : pet == SASHA_PET ? "Sasha has seen the tin. All of her is wagging." : "\"Is that MY tin? That's my tin!\"");
    return NULL;
}
int trickPet(const Game *g) { // Whose page it is, or -1
    return g->page == TRICKS_PAGE ? g->dialog - TRICK_TIN : -1;
}
static void perform(Game *g, int pet, int mood) {
    PetsNow *n = &g->pets;
    if (pet == STELLUM_PET)
        n->bird.mood = mood, n->bird.left = 260, n->bird.then = SIT;
    else if (pet == CLAUDE_PET) {
        if (n->cat.mood != WALKING_CAT)
            n->cat.mood = mood, n->cat.left = 300;
    } else
        n->dog.mood = mood, n->dog.left = 300, n->dog.happy = 300;
}
void tricksInput(Game *g, unsigned h) {
    Together *n = &g->together;
    Save *p = &g->p;
    int pet = trickPet(g), k = pet * TRICKS_EACH + n->row;
    if (!h)
        return;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h & (L | R)) {
        n->row = (n->row + (h & L ? TRICKS_EACH - 1 : 1)) % TRICKS_EACH;
        n->at = n->tried = 0;
        g->sound = UI;
        return;
    }
    unsigned key = h & (UP | DOWN | LEFT | RIGHT);
    if (!key)
        return;
    const Trick *t = petTricks + k;
    if (!(key & t->signal[n->at])) { // They're watching. They'd like to see that one again.
        n->at = key & t->signal[0] ? 1 : 0;
        g->sound = UI;
        return;
    }
    g->sound = CHIME;
    if (++n->at < HAND_SIGNS)
        return;
    n->at = 0;
    n->showing = 300;
    if (!knowsTrick(p, k) && !n->tried) { // Nobody gets it the first time
        n->tried = 1;
        perform(g, pet, pet == STELLUM_PET ? TALKING : pet == CLAUDE_PET ? SIT_CAT : LIE);
        g->sound = pet == STELLUM_PET ? SQUAWK : pet == CLAUDE_PET ? PURR : SNUFFLE;
        snprintf(g->msg, sizeof g->msg, "%s", t->nearly);
        return;
    }
    perform(g, pet, t->mood);
    g->sound = pet == STELLUM_PET ? SQUAWK : pet == CLAUDE_PET ? PURR : WOOF;
    snprintf(g->msg, sizeof g->msg, "%s", t->done);
    if (knowsTrick(p, k))
        return;
    p->together |= (unsigned)KNOWS << k;
    gainExperience(p, 10);
    g->save = 1;
}

// The Very Small Circus. Six pages, and A turns them.
static const char *actLine(const Save *p, int n) {
    static const char *const lines[CIRCUS_ACTS] = {
        "Everybody's here! Tor has the front row, Marn has the popcorn, and Orrin has a drum. \"Ladies and gentlemen and geese! The VERY SMALL CIRCUS!\"",
        "First, STELLUM! A bow. A wiggle. Then over, upside down, by one foot! \"Everything's fallen UP!\" Tor laughs so hard that his chair rolls away.",
        "Next, CLAUDE. He is a loaf. Nobody breathes. He blinks, once, slowly. The whole yard stands up and cheers. Marn's crying. It's art.",
        "And now, SASHA! She gives you a paw. She rolls over. She says WOOF, and Orrin's hat comes off. There's one thing left. It's the hoop.",
        "She looks at the hoop. She looks at you. The drum goes very fast. And she RUNS. And she JUMPS! And she's THROUGH!",
        "The noise! Stellum bows to everybody, twice. Claude has gone to sleep in the hat. Sasha would like to do it again, and again, and tomorrow."};
    (void)p;
    return lines[n];
}
bool circusOn(const Game *g) {
    return g->page == TALK && g->dialog == BIG_HOOP && g->together.act > 0;
}
bool circusNext(Game *g) { // True while there's another page
    Save *p = &g->p;
    if (!circusOn(g))
        return false;
    int n = g->together.act;
    if (n < CIRCUS_ACTS) {
        g->together.act++;
        g->together.acting = 0;
        g->sound = n == 1 ? SQUAWK : n == 2 ? PURR : n == 3 ? WOOF : n == 4 ? DOWNSTROKE : TRUE_NOTE;
        tell(g, actLine(p, n));
        return true;
    }
    g->together.act = 0;
    g->page = PLAY;
    placePets(g);
    if (p->together & CIRCUS_DONE) {
        g->sound = CHIME;
        note(g, "The Very Small Circus will be back");
        return false;
    }
    p->together |= CIRCUS_DONE;
    int beforeXP = p->xp, beforeGold = p->gold;
    giveCoins(g, 40);
    gainExperience(p, 60);
    g->save = 1;
    g->sound = TRUE_NOTE;
    earningsNote(g, "A hat full of coins", beforeXP, beforeGold);
    return false;
}
static const char *hoop(Game *g) {
    static char line[170];
    Save *p = &g->p;
    int n = tricksKnown(p);
    if (n < ALL_TRICKS) {
        g->sound = RUSTLE;
        snprintf(line, sizeof line, n ? "A big hoop with ribbons on, and a sign. THE VERY SMALL CIRCUS. NINE TRICKS NEEDED. You've got %d. There are tins for teaching." : "A big hoop with ribbons on, and a sign. THE VERY SMALL CIRCUS. NINE TRICKS NEEDED. Somebody's going to have to learn some.", n);
        return line;
    }
    g->together.act = 1;
    g->together.acting = 0;
    g->sound = BELL;
    return actLine(p, 0);
}
const char *togetherVisit(Game *g, int site) {
    if (site == WALK_HATS)
        return hats(g);
    if (site == SIX_CHIME)
        return chime(g);
    if (site == BIG_HOOP)
        return hoop(g);
    if (site == WALK_MATE)
        return companion(g);
    if (site >= TRICK_TIN && site < TRICK_TIN + HOUSE_PETS)
        return tin(g, site - TRICK_TIN);
    return goodPlace(g, site - TWO_PLACE);
}

static void turnTo(float *yaw, float want, float most) {
    *yaw += clamp(remainderf(want - *yaw, 2 * PI), -most, most);
}
static void walkOn(Together *n, float x, float z, float pace) {
    float dx = x - n->x, dz = z - n->z, far = dist(dx, dz);
    if (far < .02f)
        return;
    turnTo(&n->yaw, atan2f(dx, dz), .11f);
    pace = fminf(pace, far);
    n->x += pace * dx / far;
    n->z += pace * dz / far;
    n->pace += (pace * 60 - n->pace) * .3f;
    n->phase = strollOn(n->phase, pace, n->pace);
    n->moving = true;
}
// Behind you and to the right, because a dog walks on the left. If there's no
// room there, they go exactly where you went.
void togetherTick(Game *g) {
    Together *n = &g->together;
    const Save *p = &g->p;
    n->showing -= n->showing > 0;
    n->acting += circusOn(g);
    if (n->brought && g->page == PLAY) {
        if (placesSat(p) == TWO_PLACES)
            note(g, "All six! Go and hear the chime at home");
        else {
            char text[80];
            snprintf(text, sizeof text, "%s", found[n->brought - 1]);
            appendEarnings(text, sizeof text, n->walkXP, 0);
            note(g, text);
        }
        n->brought = 0;
        n->walkXP = 0;
    }
    if (!walkingWithYou(p)) {
        n->area = -1;
        return;
    }
    if (n->area != p->area)
        behind(g);
    if (g->page != PLAY) {
        n->pace *= .8f;
        return;
    }
    float *last = n->trail[n->step], moved = dist(p->x - last[0], p->z - last[1]);
    if (moved > 7 || dist(p->x - n->x, p->z - n->z) > 16) // A bell, or a very long way down
        behind(g);
    else if (moved > .3f) {
        n->step = (n->step + 1) % STEPS_BEHIND;
        n->trail[n->step][0] = p->x, n->trail[n->step][1] = p->z;
    }
    n->still = dist(p->x - n->wasX, p->z - n->wasZ) > .004f ? 0 : n->still + 1;
    n->wasX = p->x, n->wasZ = p->z;
    n->moving = false;
    float sx = p->x + 1.05f * cosf(p->yaw) - .75f * sinf(p->yaw), sz = p->z - 1.05f * sinf(p->yaw) - .75f * cosf(p->yaw), high = surface(p->area, p->x, p->z);
    Point front;
    bool leading = finderStep(g, FIND_MATE, &front);
    if (leading)
        sx = front.x, sz = front.z;
    else if (p->braid & WALK_CLOSE) {
        sx = p->x + .86f * cosf(p->yaw) - .81f * sinf(p->yaw);
        sz = p->z - .86f * sinf(p->yaw) - .81f * cosf(p->yaw);
    }
    bool room = true;
    for (int i = 1; i <= 5 && room; i++) {
        float u = i / 5.f, x = n->x + (sx - n->x) * u, z = n->z + (sz - n->z) * u;
        room = !solid(p->area, x, z, .36f) && fabsf(surface(p->area, x, z) - high) < .8f && dist(x - p->x, z - p->z) > .62f;
    }
    float far = dist(p->x - n->x, p->z - n->z), off = dist(sx - n->x, sz - n->z);
    if (!leading && n->still > 45 && far > .7f && far < (p->braid & WALK_CLOSE ? 1.64f : 3.2f)) {
        // You've stopped, so they have. Turn round, and that's where they'll be.
    } else if (room && far < 4) {
        if (off > .5f || (n->pace > .3f && off > .06f))
            walkOn(n, sx, sz, clamp(.06f * off, .008f, .15f));
    } else if (far > (p->braid & WALK_CLOSE ? 1.21f : 1.5f)) {
        int best = n->step;
        float near = 1e9f;
        for (int i = 0; i < STEPS_BEHIND; i++) {
            float d = dist(n->trail[i][0] - n->x, n->trail[i][1] - n->z);
            if (d < near)
                near = d, best = i;
        }
        int next = best == n->step ? best : (best + 1) % STEPS_BEHIND;
        walkOn(n, n->trail[next][0], n->trail[next][1], clamp(.03f * far, .02f, .15f));
    }
    if (!n->moving) {
        n->pace *= .7f;
        if (far < 5 && far > .4f)
            turnTo(&n->yaw, atan2f(p->x - n->x, p->z - n->z), .03f); // At you, since you've stopped
    }
}
