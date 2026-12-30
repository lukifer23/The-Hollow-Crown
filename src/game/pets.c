#include "compass.h"
#include "formation.h"
#include "earnings.h"

bool metPet(const Save *p, int pet) {
    return (unsigned)pet < ALL_PETS && p->pets & (unsigned)MET_PET << pet;
}
int petBond(const Save *p, int pet) {
    return (unsigned)pet < HOUSE_PETS ? p->pets >> (BOND + 3 * pet) & 7 : 0;
}
bool bestOfFriends(const Save *p) {
    for (int k = 0; k < HOUSE_PETS; k++)
        if (petBond(p, k) < BEST_OF_FRIENDS)
            return false;
    return true;
}
int lessonsLearned(const Save *p) {
    return p->pets >> LESSONS & 3;
}
bool validPets(const Save *p) {
    if (p->pets & ~(unsigned)PETS_BITS)
        return false;
    const unsigned faraway = (unsigned)MET_PET << ANDARNA_PET | (unsigned)CUDDLED << ANDARNA_PET | 3u << LESSONS;
    if (p->pets & ~faraway && !(p->flags & DEED))
        return false;
    for (int k = 0; k < HOUSE_PETS; k++)
        if (petBond(p, k) > BEST_OF_FRIENDS || (!metPet(p, k) && (petBond(p, k) || p->pets & ((unsigned)TREATED << k | (unsigned)CUDDLED << k))))
            return false;
    if (!metPet(p, ANDARNA_PET) && p->pets & (faraway & ~((unsigned)MET_PET << ANDARNA_PET)))
        return false;
    if (p->pets & ON_SHOULDER && petBond(p, STELLUM_PET) < BEST_OF_FRIENDS)
        return false;
    if (p->pets & WALKIES && petBond(p, SASHA_PET) < BEST_OF_FRIENDS)
        return false;
    return (p->area != BIG_ROOM && p->area != BACK_YARD) || p->flags & DEED;
}
void petsMorning(Save *p) {
    p->pets &= ~(7u * TREATED | 15u * CUDDLED);
}
bool petsOpen(const Save *p, int site) {
    switch (site) {
    case BIG_DOOR:
        return p->flags & DEED;
    case STELLUM:
        return !(p->pets & ON_SHOULDER);
    case STEP_UP:
        return petBond(p, STELLUM_PET) == BEST_OF_FRIENDS;
    case SASHA:
    case DOG_BALL:
    case DOG_BOWL:
        return !(p->pets & WALKIES);
    case DOG_LEAD:
        return petBond(p, SASHA_PET) == BEST_OF_FRIENDS;
    }
    return true;
}

static void travelRoom(Game *g, int area, float x, float z, float yaw) {
    int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
static float chance(PetsNow *n) {
    n->seed = n->seed * 1664525u + 1013904223u;
    return (n->seed >> 8) * (1.f / 16777216);
}
static int between(PetsNow *n, int low, int high) {
    return low + (int)(chance(n) * (high - low));
}
static float hourOf(const Save *p) {
    return 6 + p->clock / (float)(MINUTE_TICKS * 60);
}
// Being kind twice a day counts twice. After that it's only nice.
static void warmTo(Game *g, int pet, unsigned kindness) {
    Save *p = &g->p;
    if (p->pets & kindness << pet)
        return;
    p->pets |= kindness << pet;
    g->save = 1;
    if (petBond(p, pet) >= BEST_OF_FRIENDS)
        return;
    p->pets += 1u << (BOND + 3 * pet);
    bool all = petBond(p, pet) == BEST_OF_FRIENDS;
    gainExperience(p, all ? 25 : 5);
    static const char *const news[HOUSE_PETS] = {"Best friends! Stellum will ride on you now", "Best friends! Claude has decided to keep you", "Best friends! Sasha would like a walk"};
    static const char *const names[HOUSE_PETS] = {"Stellum", "Claude", "Sasha"};
    char line[80];
    if (all) {
        note(g, news[pet]);
        return;
    }
    snprintf(line, sizeof line, "%s likes you   %d of %d", names[pet], petBond(p, pet), BEST_OF_FRIENDS);
    note(g, line);
}
// Who you're having a conversation with, counting from one.
int petTalk(const Game *g) {
    if (g->page == TRICKS_PAGE)
        return trickPet(g) + 1;
    if (g->page != TALK)
        return 0;
    switch (g->dialog) {
    case STELLUM:
    case NUT_JAR:
        return g->p.pets & ON_SHOULDER ? 0 : STELLUM_PET + 1;
    case CLAUDE:
    case CAT_BRUSH:
        return CLAUDE_PET + 1;
    case SASHA:
    case DOG_BOWL:
        return SASHA_PET + 1;
    case ANDARNA:
        return ANDARNA_PET + 1;
    }
    return 0;
}
static void flyTo(PetsNow *n, int perch) {
    if (perch == n->bird.perch)
        return;
    n->bird.was = n->bird.perch;
    n->bird.perch = perch;
    n->bird.flying = FLIGHT_TICKS;
    n->bird.then = SIT;
}
static int catHour(const Save *p) { // He keeps the sun's hours, and then the fire's
    float h = hourOf(p);
    return h < 10 ? 0 : h < 14 ? 1 : h < 18 ? 2 : h < 24 ? 3 : 4;
}

// Said out loud, at any time, to nobody in particular.
// Once there's a sky with something of yours in it, and it's dark enough to see
static bool stargazing(Game *g) {
    int hour = hourOf(&g->p);
    return skyNamed(&g->p) && (hour >= 19 || hour < 6) && chance(&g->pets) < .5f;
}
static const char *const says[] = {"Hello! HELLO! Hello. ...Hello.",
                                   "Who's a pretty bird? It's me! I'm a pretty bird!",
                                   "Claude did it.",
                                   "Knock knock! Who's there? Stellum! Stellum who? STELLUM!",
                                   "Want a nut. Want a nut. Want a nut. Please.",
                                   "Good boy, Claude! Get DOWN, Claude!",
                                   "Woof! Woof! Ha ha ha. That was ME.",
                                   "Tea's ready! It isn't. Ha ha ha.",
                                   "I'm not a parrot. YOU'RE a parrot.",
                                   "Step up! Step up! Good human.",
                                   "What's that? What's THAT? Oh. It's a spoon.",
                                   "Hot and sunny! Hot and sunny! Squaaawk!",
                                   "Ding dong! ...Nobody there. Ha ha ha!",
                                   "Night-night. Night-night. Is it morning? Night-night.",
                                   "One, two, three, NUT!",
                                   "Mind your head! That's my tail.",
                                   "I love you! ...Got a nut?",
                                   "Shhh! Claude's asleep. CLAUDE! CLAUDE'S ASLEEP!",
                                   "Who left the gate open? Not me. I'm a bird.",
                                   "Pretty boots! Very pretty boots. Can I chew one?"};
static const char *const treats[] = {"Stellum takes the nut in one foot, holds it up to the light, and says, \"Ooh. A nut!\" There goes the shell. It went a long way.",
                                     "Crack! Stellum eats the middle, gives you back the shell, and says, \"All done! Another nut?\"",
                                     "Stellum dips the nut in the water, looks at it, and dips it again. \"Soup!\"",
                                     "Stellum hides the nut behind one foot. \"What nut?\""};
static const char *stellum(Game *g) {
    Save *p = &g->p;
    PetsNow *n = &g->pets;
    static char line[180];
    n->bird.mood = TALKING;
    n->bird.left = 150;
    g->sound = SQUAWK;
    if (!metPet(p, STELLUM_PET)) {
        p->pets |= (unsigned)MET_PET << STELLUM_PET;
        warmTo(g, STELLUM_PET, CUDDLED);
        return "\"HELLO! Who's that? I'm Stellum! I live here. Do YOU live here?\" It's a macaw. A very blue, very gold, very loud macaw.";
    }
    bool first = !(p->pets & (unsigned)CUDDLED << STELLUM_PET);
    warmTo(g, STELLUM_PET, CUDDLED);
    if (petBond(p, STELLUM_PET) == BEST_OF_FRIENDS && first && p->name[0]) {
        char called[16];
        travelerName(p, called);
        n->bird.then = DANCE;
        snprintf(line, sizeof line, "\"%s! It's %s! My %s! Squaaawk!\" Stellum bobs up and down until the whole tree is doing it too.", called, called, called);
        return line;
    }
    n->line = (n->line + 1 + (int)(chance(n) * 5)) % COUNT(says);
    if (hourOf(p) > 21 && chance(n) < .6f)
        n->line = 13;
    if (stargazing(g)) {
        static const char *const sky[] = {"READY OR NOT! READY OR NOT! ...Not.", "One, two, three, STAR! Ooh. Where's the nut gone?", "Hello up there! Hello! They're not saying anything. RUDE."};
        n->bird.then = BOWING;
        snprintf(line, sizeof line, "\"%s\" Stellum tips that blue head right back, and looks up.", sky[between(n, 0, COUNT(sky))]);
        return line;
    }
    static const char *const does[] = {"Stellum looks at you upside down.", "Stellum puffs up, and shakes, and is smooth again.", "Stellum blushes. Macaws really do. It's the white part.",
                                       "Stellum leans over to have the top of that blue head scratched.", "Stellum does a small dance, from one foot to the other."};
    static const int acts[] = {UPSIDE_DOWN, RUFFLE, BLUSHING, BOWING, DANCE};
    int act = between(n, 0, COUNT(does));
    if (!act && n->bird.perch > 1)
        act = 4; // There's nothing over there to hang from
    n->bird.then = acts[act];
    n->bird.left = 100;
    snprintf(line, sizeof line, "\"%s\" %s", says[n->line], does[act]);
    return line;
}
static const char *nut(Game *g) {
    PetsNow *n = &g->pets;
    if (g->p.pets & ON_SHOULDER) {
        g->sound = SQUAWK;
        warmTo(g, STELLUM_PET, TREATED);
        return "A foot comes down past your ear and takes the nut. Crunch, crunch. There are crumbs down your neck. \"Thank you!\"";
    }
    if (!metPet(&g->p, STELLUM_PET))
        return "A jar of nuts, and a label. FOR STELLUM. IF STELLUM SAYS THAT STELLUM HASN'T HAD ONE, STELLUM HAS HAD ONE.";
    flyTo(n, 3);
    n->bird.mood = NIBBLING;
    n->bird.left = 340;
    g->sound = CRUNCH;
    warmTo(g, STELLUM_PET, TREATED);
    return treats[between(n, 0, COUNT(treats))];
}
static const char *stepUp(Game *g) {
    Save *p = &g->p;
    p->pets ^= ON_SHOULDER;
    g->save = 1;
    g->sound = SQUAWK;
    g->pets.bird.perch = 0;
    g->pets.bird.flying = g->pets.bird.then = 0;
    g->pets.bird.mood = DANCE;
    g->pets.bird.left = 200;
    note(g, p->pets & ON_SHOULDER ? "\"Step up!\" Stellum's coming too" : "\"Home again!\" says Stellum");
    return NULL;
}
static const char *claude(Game *g) {
    Save *p = &g->p;
    PetsNow *n = &g->pets;
    static const char *const strokes[] = {
        "Claude looks at you as if he knows the answer, and would like you to get there by yourself.",
        "You stroke Claude from his ears to the end of his tail. It takes a while. There's a lot of Claude, and most of it's fluff.",
        "Claude shuts both eyes very slowly, and opens them again. That's cat for \"I love you\". You do it back.",
        "Claude has a very, very flat face. He puts all of it against your hand. Purrrrr.",
        "Claude sneezes. It's tiny. He looks round to see who did it.",
        "Claude was going to get up. He's thought about it carefully from both sides, and he isn't.",
        "You tickle Claude under his chin. You have to look for it. There's a chin in there somewhere.",
        "Claude puts one orange paw on your hand. You may not leave yet. He's still helping."};
    g->sound = PURR;
    static const int acts[COUNT(strokes)] = {SIT_CAT, KNEAD, SLOW_BLINK, KNEAD, SNEEZE, LOAF, SLOW_BLINK, KNEAD};
    int act = between(n, 0, COUNT(strokes));
    if (n->cat.mood != WALKING_CAT) {
        n->cat.mood = acts[act];
        n->cat.left = 300;
    }
    if (!metPet(p, CLAUDE_PET)) {
        p->pets |= (unsigned)MET_PET << CLAUDE_PET;
        n->cat.mood = LOAF; // He'd like a proper look at you first
        warmTo(g, CLAUDE_PET, CUDDLED);
        return "A big cream cat with orange ears, blue eyes and a perfectly flat face. The tag says CLAUDE. He's in your place. He's kept it warm.";
    }
    warmTo(g, CLAUDE_PET, CUDDLED);
    if (stargazing(g)) {
        static const char *const sky[] = {"Claude's looking out at the stars. He isn't impressed. He's been looking for an hour, though.",
                                          "There's a star in each of Claude's eyes. They're very small. He's keeping quite still, so as not to spill them."};
        return sky[between(n, 0, COUNT(sky))];
    }
    return strokes[act];
}
static const char *brush(Game *g) {
    PetsNow *n = &g->pets;
    if (!metPet(&g->p, CLAUDE_PET))
        return "A brush, with a good deal of cream fluff in it. Somebody in here is much smaller than they look.";
    if (n->cat.mood != WALKING_CAT) {
        n->cat.down = true;
        n->cat.mood = WALKING_CAT;
        n->cat.left = 2000;
    }
    n->cat.brushed = 900;
    g->sound = PURR;
    warmTo(g, CLAUDE_PET, TREATED);
    static const char *const lines[] = {"Claude hears the brush and comes to the rug, not hurrying. Flop. You brush out enough fluff to make another Claude.",
                                        "\"Mrrp.\" Claude lies down on one side. When that side's done, he looks at you until you see that there's another one.",
                                        "You brush his ruff, his trousers and his enormous tail. Claude pretends that this was your idea."};
    return lines[between(n, 0, COUNT(lines))];
}
static const char *sasha(Game *g) {
    Save *p = &g->p;
    PetsNow *n = &g->pets;
    static const char *const pats[] = {
        "You put both arms round Sasha. They don't meet. She leans on you, and you're leaning on the fence now.",
        "Sasha gives you a paw. It's as big as your face. She'd like it back when you've finished.",
        "You scratch behind Sasha's ears. One back leg starts going by itself. She looks at it. So do you.",
        "Sasha has checked the fence. All of it's still there. She wants you to know that you can sleep tonight.",
        "Sasha rolls over. It's like watching a hill change its mind. Tummy, please.",
        "\"Woof,\" says Sasha, very quietly, so as not to knock anybody over."};
    g->sound = WOOF;
    n->dog.happy = 300;
    static const int acts[COUNT(pats)] = {SIT_DOG, GIVE_PAW, THUMP, SIT_DOG, TUMMY, SIT_DOG};
    int act = between(n, 0, COUNT(pats));
    if (petBond(p, SASHA_PET) < 2 && act == 4) // She'd like to know you a little first
        act = 1;
    if (n->dog.mood != FETCHING && n->dog.mood != BRINGING && n->dog.mood != EATING_DOG) {
        n->dog.mood = metPet(p, SASHA_PET) ? acts[act] : SIT_DOG;
        n->dog.left = 360;
    }
    if (!metPet(p, SASHA_PET)) {
        p->pets |= (unsigned)MET_PET << SASHA_PET;
        warmTo(g, SASHA_PET, CUDDLED);
        return "The rug gets up. It isn't a rug. It's SASHA, says the collar. She sniffs you all over, once, and sits down on your foot. You're one of hers now.";
    }
    warmTo(g, SASHA_PET, CUDDLED);
    if (stargazing(g)) {
        static const char *const sky[] = {"Sasha has checked the sky. All of it's there now. She's glad somebody saw to that.",
                                          "Sasha says one very soft \"woof\" to each of your nine stars. She loses count, and starts again. She doesn't mind."};
        return sky[between(n, 0, COUNT(sky))];
    }
    return pats[act];
}
static const char *bowl(Game *g) {
    PetsNow *n = &g->pets;
    if (!metPet(&g->p, SASHA_PET))
        return "It says DOG on the bowl. You could have a bath in it.";
    n->dog.mood = EATING_DOG;
    n->dog.left = 900;
    n->dog.happy = 300;
    n->dog.ball = n->dog.carrying = false;
    g->sound = CRUNCH;
    warmTo(g, SASHA_PET, TREATED);
    static const char *const lines[] = {"Dinner! You fill the bowl to the top. The ground shakes a bit. That's Sasha, on her way.",
                                        "Sasha waits until you say so. She's very good at it. Her tail isn't, and it's knocked over the bucket.",
                                        "All gone. Sasha licks the bowl right across the yard, and then carries it back to you."};
    return lines[between(n, 0, COUNT(lines))];
}
static const char *ball(Game *g) {
    PetsNow *n = &g->pets;
    if (!metPet(&g->p, SASHA_PET))
        return "A big red ball. There are tooth marks in it. They're not small ones.";
    if (n->dog.ball || n->dog.mood == FETCHING || n->dog.mood == BRINGING) {
        // The basket stays in reach throughout the game. Encourage her
        // without interrupting the run or awarding a second kindness.
        if (n->dog.happy < 120)
            n->dog.happy = 120;
        note(g, n->dog.carrying ? "Good girl, Sasha!" : "Go on, Sasha!");
        return NULL;
    }
    float s = sinf(g->p.yaw), c = cosf(g->p.yaw);
    n->dog.ball = true;
    n->dog.carrying = false;
    n->dog.ballX = g->p.x, n->dog.ballZ = g->p.z, n->dog.ballY = 1.3f;
    n->dog.ballVX = 5.4f * s, n->dog.ballVZ = 5.4f * c, n->dog.ballVY = 5;
    n->dog.mood = FETCHING;
    n->dog.left = 1500;
    g->sound = DOWNSTROKE;
    note(g, "Fetch!");
    return NULL;
}
static const char *lead(Game *g) {
    Save *p = &g->p;
    PetsNow *n = &g->pets;
    p->pets ^= WALKIES;
    g->save = 1;
    g->sound = WOOF;
    n->dog.mood = LIE;
    n->dog.left = 200;
    n->dog.ball = n->dog.carrying = false;
    for (int i = 0; i < CRUMBS; i++)
        n->trail[i][0] = n->dog.x, n->trail[i][1] = n->dog.z;
    note(g, p->pets & WALKIES ? "Walkies! Sasha's coming too" : "Home. Sasha checks the fence");
    return NULL;
}

// Andarna. She's as long as your arm and as old as the beach, and she'll only
// teach you three things, because there are only three.
static const char *wisdom(Game *g) {
    static const char *const wise[] = {
        "Warm first. Then clever.",
        "If you're lost, sit down. Now you're not lost. You're sitting.",
        "A big roar is mostly beard.",
        "The sun comes to everybody. You only have to face it.",
        "Being small is quick. There's less of you to be brave with.",
        "Never argue with the tide. It'll go home by itself.",
        "Say sorry fast, and thank you slowly.",
        "Nobody ever regretted a nap.",
        "Everything's a mountain to somebody. Help them up it.",
        "You can't hurry a flower. You can sit next to it, though.",
        "I was wrong once. It was a good morning. I learned a lot.",
        "When you don't know what to do, be kind. It's nearly always that."};
    static char line[200];
    const Save *p = &g->p;
    int k = p->sunrises % COUNT(wise);
    if (stargazing(g))
        return "\"I counted them once, when I was small. I got to ten and fell asleep.\" She looks up for a long time. \"It's nice to see them all again.\"";
    for (int i = 0; i < SIDE_NOTICES; i++) {
        int side = (i + p->sunrises) % SIDE_NOTICES;
        if (side == SIDE_SAGE || !sideOpen(p, side) || !sideNotice(side))
            continue;
        snprintf(line, sizeof line, "\"%s\" She shuts one eye. \"Somebody's still waiting for you. It says '%s'.\"", wise[k], sideNotice(side)->title);
        return line;
    }
    snprintf(line, sizeof line, "\"%s\" She shuts both eyes. That's all for today.", wise[k]);
    return line;
}
static void learned(Game *g) {
    Save *p = &g->p;
    p->pets += 1u << LESSONS;
    bool all = lessonsLearned(p) == ALL_LESSONS;
    int beforeXP = p->xp, beforeGold = p->gold;
    gainExperience(p, all ? 60 : 15);
    g->save = 1;
    g->sound = all ? TRUE_NOTE : CHIME;
    g->pets.sage.puff = 160;
    earningsNote(g, all ? "Andarna's three lessons" : lessonsLearned(p) == 1 ? "Lesson one: still" : "Lesson two: brave", beforeXP, beforeGold);
}
static const char *andarna(Game *g) {
    Save *p = &g->p;
    PetsNow *n = &g->pets;
    n->sage.wave = 200;
    g->sound = SNUFFLE;
    if (!metPet(p, ANDARNA_PET)) {
        p->pets |= (unsigned)MET_PET << ANDARNA_PET;
        if (spotPin(g) == ANDARNA)
            pinDirection(g, 0);
        g->save = 1;
        return "\"I am Andarna. I'm a dragon. A small one. I've got the beard, though.\" She waves, very slowly. \"I know three things. Would you like them?\"";
    }
    switch (lessonsLearned(p)) {
    case 0:
        return "\"The first thing is STILL. Come and stand by my rock, and don't do anything. It's harder than it looks. I've been practicing since breakfast.\"";
    case 1:
        return "\"The second thing is BRAVE. When I'm frightened I puff up my beard and make myself big. You haven't got one. Jump, then! Three times!\"";
    case 2:
        if (p->gold < 1) {
            giveCoins(g, 1);
            g->save = 1;
            return "\"The third thing is KIND. Give me something. Oh! You haven't got anything. Here's a coin. Now ask me again.\"";
        }
        bool full = p->gold == MAX_COINS;
        giveCoins(g, 1);
        learned(g);
        if (full)
            return "\"The third thing is KIND.\" You give her a coin. She slips it back. \"No room for mine! I'll keep it for the next one with an empty purse.\"";
        return "\"The third thing is KIND.\" You give her a coin. She gives you two back. \"See? Now we've both got more. That's all there is. You know everything.\"";
    }
    p->pets |= (unsigned)CUDDLED << ANDARNA_PET;
    g->save = 1;
    return wisdom(g);
}
const char *petsVisit(Game *g, int site) {
    PetsNow *n = &g->pets;
    n->look = site == STELLUM || site == NUT_JAR ? stellumPerches[site == NUT_JAR ? 3 : n->bird.perch].yaw : site == CLAUDE || site == CAT_BRUSH ? n->cat.yaw : n->dog.yaw;
    switch (site) {
    case BIG_DOOR:
        travelRoom(g, BIG_ROOM, -5.2f, -4.2f, PI / 2);
        if (!(g->p.pets & SAW_BIG_ROOM)) {
            g->p.pets |= SAW_BIG_ROOM;
            g->save = 1;
        }
        return NULL;
    case BIG_OUT:
        travelRoom(g, HOME, 3.4f, 3.25f, -PI / 2);
        return NULL;
    case YARD_DOOR:
        travelRoom(g, BACK_YARD, 0, -7.4f, 0);
        return NULL;
    case YARD_OUT:
        travelRoom(g, BIG_ROOM, 5.2f, -2.3f, -PI / 2);
        return NULL;
    case STELLUM:
        return stellum(g);
    case NUT_JAR:
        return nut(g);
    case STEP_UP:
        return stepUp(g);
    case CLAUDE:
        return claude(g);
    case CAT_BRUSH:
        return brush(g);
    case SASHA:
        return sasha(g);
    case DOG_BOWL:
        return bowl(g);
    case DOG_BALL:
        return ball(g);
    case DOG_LEAD:
        return lead(g);
    }
    return andarna(g);
}

// Everything that goes on by itself.
void placePets(Game *g) {
    PetsNow *n = &g->pets;
    n->area = g->p.area;
    n->seed = (unsigned)g->p.sunrises * 977 + (unsigned)g->p.clock + 17;
    n->bird.perch = between(n, 0, 3);
    n->bird.mood = SIT;
    n->bird.left = between(n, 150, 420);
    n->bird.flying = n->bird.then = 0;
    n->cat.spot = catHour(&g->p);
    const PetSpot *c = claudeSpots + n->cat.spot;
    n->cat.x = c->x, n->cat.y = c->y, n->cat.z = c->z, n->cat.yaw = c->yaw;
    n->cat.mood = LOAF;
    n->cat.left = 900;
    n->cat.brushed = n->cat.leap = 0;
    n->cat.down = false;
    n->dog.x = 4, n->dog.z = 3.4f, n->dog.yaw = 3.8f;
    n->dog.mood = LIE;
    n->dog.left = 400;
    n->dog.ball = n->dog.carrying = false;
    n->sage.still = n->sage.hops = n->sage.puff = 0;
    n->sage.wave = 120;
    Point start = g->p.pets & WALKIES ? walkArrival(g, true) : (Point){g->p.x,g->p.z};
    for (int i = 0; i < CRUMBS; i++)
        n->trail[i][0] = start.x, n->trail[i][1] = start.z;
    if (g->p.area == BACK_YARD && metPet(&g->p, SASHA_PET)) { // You've been gone for AGES
        n->dog.mood = GREETING;
        n->dog.happy = 400;
    }
    if (g->p.pets & WALKIES)
        n->dog.x = n->trail[0][0], n->dog.z = n->trail[0][1], n->dog.yaw = g->p.yaw;
}
static void turnTo(float *yaw, float want, float most) {
    float off = remainderf(want - *yaw, 2 * PI);
    *yaw += clamp(off, -most, most);
}
static void birdTick(Game *g, PetsNow *n) {
    if (n->bird.flying) {
        --n->bird.flying;
        return;
    }
    if (n->bird.left-- > 0)
        return;
    if (n->bird.then) { // Said, and then done
        n->bird.mood = n->bird.then;
        n->bird.then = SIT;
        n->bird.left = 260;
        return;
    }
    bool night = hourOf(&g->p) > 22;
    int roll = between(n, 0, 12);
    n->bird.mood = night ? BIRD_NAP : roll < 2 ? PREEN : roll < 4 ? DANCE : roll < 6 ? STRETCH : roll < 7 ? chance(n) < .5f ? UPSIDE_DOWN : RUFFLE : roll < 9 ? TALKING : SIT;
    n->bird.left = between(n, 180, 460);
    if (n->bird.mood == UPSIDE_DOWN && n->bird.perch > 1)
        n->bird.mood = DANCE; // There's nothing to hang from
    if (n->bird.mood == TALKING && !g->notice && g->page == PLAY && metPet(&g->p, STELLUM_PET)) {
        static const char *const quick[] = {"\"Hello!\"", "\"Claude did it.\"", "\"Want a nut.\"", "\"Ha ha ha ha!\"", "\"Pretty bird!\"", "\"What's THAT?\"", "\"Step up!\"", "\"Woof!\""};
        note(g, quick[between(n, 0, COUNT(quick))]);
        g->sound = SQUAWK;
    } else if (roll >= 10 && !night)
        flyTo(n, between(n, 0, STELLUM_PERCHES));
    if (n->bird.perch == 4 && n->cat.spot == 2) // That's Claude's chair, and Claude's in it
        flyTo(n, 0);
}
static void springTo(PetsNow *n) { // One good look at it first, and then up
    n->cat.leap = LEAP_TICKS;
    n->cat.fromX = n->cat.x, n->cat.fromY = n->cat.y, n->cat.fromZ = n->cat.z;
}
static void catTick(Game *g, PetsNow *n) {
    if (n->cat.brushed)
        --n->cat.brushed;
    if (n->cat.mood == WALKING_CAT) {
        // Everywhere is by way of the rug, and so nothing is ever in the way.
        const PetSpot *rug = claudeSpots + 1, *to = n->cat.down ? rug : claudeSpots + n->cat.spot, *from = claudeSpots + n->cat.spot;
        float dx = to->x - n->cat.x, dz = to->z - n->cat.z, far = dist(dx, dz);
        if (n->cat.leap) {
            // Down, it's one long step out from the edge. Up, it's all the way.
            float u = 1 - --n->cat.leap / (float)LEAP_TICKS, gone = clamp((u - .2f) / .8f, 0, 1), aim = atan2f(rug->x - from->x, rug->z - from->z);
            float x = n->cat.down ? from->x + .85f * sinf(aim) : to->x, z = n->cat.down ? from->z + .85f * cosf(aim) : to->z, y = n->cat.down ? 0 : to->y;
            n->cat.x = n->cat.fromX + (x - n->cat.fromX) * gone;
            n->cat.z = n->cat.fromZ + (z - n->cat.fromZ) * gone;
            n->cat.y = n->cat.fromY + (y - n->cat.fromY) * gone + (n->cat.down ? .7f : 1.1f) * gone * (1 - gone);
            return;
        }
        if (far < .06f) {
            if (n->cat.down) {
                n->cat.down = false;
                if (n->cat.brushed) {
                    n->cat.spot = 1;
                    n->cat.mood = FLOP;
                    n->cat.left = n->cat.brushed;
                } else
                    n->cat.spot = catHour(&g->p);
                return;
            }
            n->cat.y = to->y;
            n->cat.mood = SIT_CAT; // Only until he's sure of it
            n->cat.left = between(n, 240, 420);
            return;
        }
        turnTo(&n->cat.yaw, atan2f(dx, dz), .09f);
        if (n->cat.down && n->cat.y > .2f && far > .1f) {
            if (fabsf(remainderf(atan2f(dx, dz) - n->cat.yaw, 2 * PI)) < .1f)
                springTo(n);
            return;
        }
        if (!n->cat.down && to->y > .2f && far < .95f) {
            springTo(n);
            return;
        }
        float pace = .0155f;
        n->cat.x += pace * dx / far;
        n->cat.z += pace * dz / far;
        n->cat.step += pace * 15;
        n->cat.y = n->cat.down ? 0 : fmaxf(0, to->y * clamp(1 - (far - .1f) / .4f, 0, 1));
        return;
    }
    if (n->cat.mood != FLOP)
        turnTo(&n->cat.yaw, claudeSpots[n->cat.spot].yaw, .02f);
    if (n->cat.left-- > 0)
        return;
    int want = catHour(&g->p);
    if (want != n->cat.spot) {
        if (n->cat.mood != LONG_STRETCH) { // Nobody gets up without one of these
            n->cat.mood = LONG_STRETCH;
            n->cat.left = 130;
            return;
        }
        // Down to the rug first, and up to the new place from there. His old
        // place is remembered until he's off it.
        if (n->cat.spot != 1) {
            n->cat.down = true;
            n->cat.mood = WALKING_CAT;
            if (dist(n->cat.x - claudeSpots[1].x, n->cat.z - claudeSpots[1].z) < .1f)
                n->cat.spot = 1;
        } else
            n->cat.spot = want, n->cat.mood = WALKING_CAT;
        return;
    }
    // A wash, a sit, a think and a very long nap, more or less in that order
    int was = n->cat.mood;
    float roll = chance(n);
    n->cat.mood = was == NAP ? LONG_STRETCH : was == LONG_STRETCH ? SIT_CAT : was == SIT_CAT ? roll < .6f ? WASH : LOAF : was == WASH ? LOAF : roll < .45f ? NAP : roll < .7f ? SIT_CAT : LOAF;
    n->cat.left = n->cat.mood == LONG_STRETCH ? 150 : n->cat.mood == NAP ? between(n, 1200, 2400) : between(n, 420, 900);
}
static void slowDown(PetsNow *n) { // Only if she stopped
    if (!n->dog.moving)
        n->dog.pace *= .88f;
    n->dog.moving = false;
}
static void dogTurn(PetsNow *n, float want, float most) { // On her feet. She isn't a turntable
    float off = remainderf(want - n->dog.yaw, 2 * PI);
    if (fabsf(off) < .35f && n->dog.pace < .06f)
        return;
    turnTo(&n->dog.yaw, want, most);
    if (fabsf(off) > .1f) {
        n->dog.pace += (.22f - n->dog.pace) * .2f;
        n->dog.step += .11f;
    }
}
DogGait dogGait(float pace) {
    float run = clamp((pace - .8f) / .4f, 0, 1), amble = clamp((pace - .02f) / .16f, 0, 1);
    run *= run * (3 - 2 * run), amble *= amble * (3 - 2 * amble);
    return (DogGait){amble, run, (.15f + .15f * run) * amble, .62f - .26f * run};
}
float dogPhase(float pace, float moved) {
    DogGait d = dogGait(pace);
    const float size = 1.4f; // The size she's drawn, out with you
    return 2 * PI * moved * d.down / (2 * fmaxf(d.reach, .06f) * size);
}
static float dogStep(PetsNow *n, float x, float z, float pace) {
    float dx = x - n->dog.x, dz = z - n->dog.z, far = dist(dx, dz);
    if (far < .03f)
        return far;
    turnTo(&n->dog.yaw, atan2f(dx, dz), .075f);
    pace = fminf(pace, far);
    n->dog.x += pace * dx / far;
    n->dog.z += pace * dz / far;
    // 1.25 is flat out. A steady walk of yours is a brisk trot for her.
    float want = clamp(pace / .08f, .12f, 1.25f);
    n->dog.pace += (want - n->dog.pace) * (want > n->dog.pace ? .25f : .15f);
    n->dog.step += dogPhase(n->dog.pace, pace);
    n->dog.moving = true;
    return far;
}
// A straight run back up the camera axis hides Sasha and the ball behind
// the traveler. Come alongside, favoring the open side of the toy basket.
// Aim inside the handoff radius so turning in place can't keep her circling.
static bool bringing(const Save *p, PetsNow *n) {
    float dx = n->dog.x - p->x, dz = n->dog.z - p->z;
    float x = cosf(p->yaw), z = -sinf(p->yaw);
    float side = x * dx + z * dz;
    if (fabsf(side) < .3f)
        side = x * (p->x - sites[DOG_BALL].x) + z * (p->z - sites[DOG_BALL].z);
    float offset = side < 0 ? -1.24f : 1.24f;
    float tx = p->x + offset * x, tz = p->z + offset * z;
    if (solid(BACK_YARD, tx, tz, .5f))
        tx = p->x, tz = p->z;
    dogStep(n, tx, tz, .036f);
    return dist(dx, dz) < 1.35f;
}

static void yardTick(Game *g, PetsNow *n) {
    static const Point fence[] = {{4.4f, 2.2f}, {-.5f, 6.6f}, {-5, 3.2f}, {-5.6f, -3}, {-1.6f, -6.3f}, {5.4f, -6}, {6, -1}};
    static const Point dinner = {2.9f, -4.7f};
    float px = g->p.x, pz = g->p.z;
    if (n->dog.happy)
        --n->dog.happy;
    if (n->dog.ball && !n->dog.carrying) {
        n->dog.ballX += n->dog.ballVX * DT, n->dog.ballZ += n->dog.ballVZ * DT, n->dog.ballY += n->dog.ballVY * DT;
        n->dog.ballVY -= 11 * DT;
        if (n->dog.ballY < .16f) {
            n->dog.ballY = .16f;
            n->dog.ballVY = n->dog.ballVY < -1.2f ? -.5f * n->dog.ballVY : 0;
            n->dog.ballVX *= .72f, n->dog.ballVZ *= .72f;
        }
        const float w = 6.2f, d = 7; // It never goes anywhere she can't
        if (fabsf(n->dog.ballX) > w)
            n->dog.ballX = clamp(n->dog.ballX, -w, w), n->dog.ballVX *= -.4f;
        if (n->dog.ballZ > 4.2f || n->dog.ballZ < -d)
            n->dog.ballZ = clamp(n->dog.ballZ, -d, 4.2f), n->dog.ballVZ *= -.4f;
    }
    slowDown(n);
    switch (n->dog.mood) {
    case FETCHING:
        if (dogStep(n, n->dog.ballX, n->dog.ballZ, .05f) < .55f && n->dog.ballY < .5f) {
            n->dog.carrying = true;
            n->dog.mood = BRINGING;
        }
        break;
    case BRINGING:
        if (bringing(&g->p, n)) {
            n->dog.ball = n->dog.carrying = false;
            n->dog.mood = PLAY_BOW; // Again?
            n->dog.left = 260;
            n->dog.happy = 260;
            g->sound = SQUEAK;
            if (!g->notice && g->page == PLAY)
                note(g, "Sasha brings it back. It's a bit wet.");
        }
        break;
    case GREETING:
        n->dog.happy = n->dog.happy < 120 ? 120 : n->dog.happy;
        if (dogStep(n, px, pz, .06f) < 1.7f) {
            n->dog.mood = SIT_DOG;
            n->dog.left = 420;
            n->dog.happy = 420;
        }
        break;
    case EATING_DOG:
        if (dogStep(n, dinner.x, dinner.z, .04f) < .1f) {
            turnTo(&n->dog.yaw, atan2f(sites[DOG_BOWL].x - n->dog.x, sites[DOG_BOWL].z - n->dog.z), .06f);
            n->dog.left -= 2;
        }
        break;
    case STROLL: {
        int k = n->dog.happy ? 0 : g->p.sunrises % COUNT(fence);
        k = (k + n->line) % COUNT(fence);
        if (dist(n->dog.x - px, n->dog.z - pz) < 1.1f) // After you
            break;
        if (dogStep(n, fence[k].x, fence[k].z, .017f) < .1f)
            n->line++;
        break;
    }
    case LIE:
    case SIT_DOG:
    case PLAY_BOW:
    case GIVE_PAW:
    case THUMP:
        if (n->dog.happy)
            dogTurn(n, atan2f(px - n->dog.x, pz - n->dog.z), .04f);
        break;
    }
    if (n->dog.left-- > 0)
        return;
    n->dog.ball = n->dog.carrying = false;
    bool dusk = hourOf(&g->p) > 18 && hourOf(&g->p) < 21; // Every evening she goes all the way round, to be sure
    int was = n->dog.mood;
    float roll = chance(n);
    // A good shake whenever she gets up, and then the rounds, a sit and a nap
    n->dog.mood = was == DOG_NAP || was == TUMMY ? SHAKE_DOG : dusk || was == SHAKE_DOG ? STROLL : was == STROLL ? roll < .5f ? SIT_DOG : LIE : was == LIE ? roll < .5f ? DOG_NAP : STROLL : roll < .5f ? LIE : STROLL;
    n->dog.left = n->dog.mood == SHAKE_DOG ? 70 : between(n, 500, 1300);
}
// She may have room to turn her head even on a narrow bank where
// there is no path to her usual place at heel.
static void listenAtHeel(Game *g, PetsNow *n, bool room) {
    float heading = g->p.yaw;
    if (!companionGlance(g, FIND_DOG, n->dog.x, n->dog.z, &heading)) {
        if (watchNeighbor(g, FIND_DOG, n->dog.x, n->dog.z, &heading)) {
            float beat = (g->tick * DT + (g->neighbors.looking - 1) * 7.3f) * .42f;
            if (beat - floorf(beat) < .4f && n->dog.happy < 36)
                n->dog.happy = 36;
        } else if (!room)
            return;
    }
    dogTurn(n, heading, .05f);
}
static void walkTick(Game *g, PetsNow *n) {
    // Where you were a moment ago is always somewhere that a dog can go.
    const Save *p = &g->p;
    float *last = n->trail[n->crumb];
    float moved = dist(p->x - last[0], p->z - last[1]);
    if (moved > 6) { // A door, a bell or a very long jump
        for (int i = 0; i < CRUMBS; i++)
            n->trail[i][0] = p->x, n->trail[i][1] = p->z;
        Point start = walkArrival(g, true);
        n->dog.x = start.x, n->dog.z = start.z;
    } else if (moved > .3f) {
        n->crumb = (n->crumb + 1) % CRUMBS;
        n->trail[n->crumb][0] = p->x, n->trail[n->crumb][1] = p->z;
    }
    n->dog.mood = AT_HEEL;
    slowDown(n);
    if (n->dog.happy)
        --n->dog.happy;
    // At heel, if there's room there for somebody her size
    float sx = p->x - 1.45f * cosf(p->yaw) - .15f * sinf(p->yaw), sz = p->z + 1.45f * sinf(p->yaw) - .15f * cosf(p->yaw), high = surface(p->area, p->x, p->z);
    Point front;
    if (finderStep(g, FIND_DOG, &front))
        sx = front.x, sz = front.z;
    else if (p->braid & WALK_CLOSE || following(p, BELLWING)) {
        float w = p->braid & WALK_CLOSE ? 1.01f : 1.35f;
        sx = p->x - w * cosf(p->yaw) - .92f * sinf(p->yaw);
        sz = p->z + w * sinf(p->yaw) - .92f * cosf(p->yaw);
    }
    bool room = true;
    for (int i = 1; i <= 5 && room; i++) {
        float u = i / 5.f, x = n->dog.x + (sx - n->dog.x) * u, z = n->dog.z + (sz - n->dog.z) * u;
        room = !solid(p->area, x, z, .42f) && fabsf(surface(p->area, x, z) - high) < .8f && dist(x - p->x, z - p->z) > .8f;
    }
    if (room) {
        float off = dist(sx - n->dog.x, sz - n->dog.z);
        if (off > .35f || n->dog.pace > .2f)
            off = dogStep(n, sx, sz, clamp(.055f * off, .012f, .17f));
        if (off < .4f)
            listenAtHeel(g, n, true);
        return;
    }
    float far = dist(p->x - n->dog.x, p->z - n->dog.z);
    if (far < (p->braid & WALK_CLOSE ? 1.36f : 1.9f)) {
        if (g->neighbors.looking)
            listenAtHeel(g, n, false);
        return;
    }
    // The nearest crumb behind her nose, and then the one after it.
    int best = n->crumb;
    float near = 1e9f;
    for (int i = 0; i < CRUMBS; i++) {
        float d = dist(n->trail[i][0] - n->dog.x, n->trail[i][1] - n->dog.z);
        if (d < near)
            near = d, best = i;
    }
    int next = best == n->crumb ? best : (best + 1) % CRUMBS;
    dogStep(n, n->trail[next][0], n->trail[next][1], clamp(.03f * far, .02f, .17f));
}
static void shoulderTick(Game *g, PetsNow *n) {
    if (n->bird.left > 0)
        --n->bird.left;
    else {
        n->bird.mood = n->bird.mood != SIT ? SIT : chance(n) < .3f ? RUFFLE : between(n, PREEN, STRETCH + 1);
        n->bird.left = between(n, 200, 500);
    }
    if (++n->chatter < 5400 || g->notice || g->fight.conflict)
        return;
    n->chatter = between(n, 0, 2400);
    int a = g->p.area;
    Weather w = weatherAt(&g->p);
    static const char *const out[] = {"\"Are we there yet?\"", "\"Hello, trees!\"", "\"I can see your house from here!\"", "\"Left! No. Other left.\"", "\"Got a nut?\"", "\"Ha ha ha ha!\""};
    note(g, !outside(a) && !openAir(a) ? chance(n) < .5f ? "\"Hello! ...Hello! ...Echo!\"" : "\"Ooh. Who lives here?\""
            : w.rain > .5f            ? "\"Wet! Wet! Wet!\""
            : w.snow > .4f            ? "\"Who spilled that?\""
                                      : out[between(n, 0, COUNT(out))]);
    n->bird.mood = TALKING;
    n->bird.left = 120;
    g->sound = SQUAWK;
}
static void sageTick(Game *g, PetsNow *n) {
    const Save *p = &g->p;
    n->sage.wave -= n->sage.wave > 0;
    n->sage.puff -= n->sage.puff > 0;
    bool close = dist(p->x - sites[ANDARNA].x, p->z - sites[ANDARNA].z) < 3.2f;
    if (!close || !metPet(p, ANDARNA_PET) || g->fight.conflict) {
        n->sage.still = n->sage.hops = 0;
        n->sage.air = false;
        return;
    }
    if (n->sage.wave == 0 && g->poseTime % 600 == 0)
        n->sage.wave = 200;
    if (lessonsLearned(p) == 0) {
        bool still = dist(p->x - n->sage.x, p->z - n->sage.z) < .002f && g->y < .01f;
        n->sage.still = still ? n->sage.still + 1 : 0;
        n->sage.x = p->x, n->sage.z = p->z;
        if (n->sage.still == 300)
            learned(g);
    } else if (lessonsLearned(p) == 1) {
        bool air = g->y > .25f;
        if (air && !n->sage.air) {
            n->sage.puff = 70;
            if (++n->sage.hops == 3)
                learned(g);
            else
                note(g, n->sage.hops == 1 ? "Brave!" : "Braver!");
        }
        n->sage.air = air;
    }
}
void petsTick(Game *g) {
    PetsNow *n = &g->pets;
    const Save *p = &g->p;
    if (g->page != PLAY && !petTalk(g)) {
        // You've stopped to talk, or to read. Nobody stops in the middle of the air for that
        n->bird.flying -= n->bird.flying > 0;
        if (n->area == BIG_ROOM && n->cat.mood == WALKING_CAT)
            catTick(g, n);
        slowDown(n);
        return;
    }
    if (n->area != p->area || !n->seed)
        placePets(g);
    if (p->area == BIG_ROOM) {
        if (!(p->pets & ON_SHOULDER))
            birdTick(g, n);
        catTick(g, n);
    } else if (p->area == BACK_YARD && !(p->pets & WALKIES))
        yardTick(g, n);
    else if (p->area == GLASS_COAST && g->page == PLAY)
        sageTick(g, n);
    if (petTalk(g)) {
        int k = petTalk(g) - 1;
        turnTo(&n->look, (k == STELLUM_PET ? stellumPerches[n->bird.perch].yaw : k == CLAUDE_PET ? n->cat.yaw : k == SASHA_PET ? n->dog.yaw : n->look), .02f);
        if (p->area != BACK_YARD || p->pets & WALKIES)
            slowDown(n);
        return;
    }
    if (p->pets & ON_SHOULDER)
        shoulderTick(g, n);
    if (p->pets & WALKIES)
        walkTick(g, n);
}
