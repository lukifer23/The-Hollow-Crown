#include "game.h"
#include "earnings.h"

bool validCity(const Save *p) {
    static const unsigned after[][2] = {
        {CITY_BITS & ~ENTERED_CITY, ENTERED_CITY},
        {FELT_PIPE | MET_BETTANY, MET_POSY},
        {ENTERED_HALL, FELT_PIPE | MET_BETTANY},
        {MET_QUILL | READ_HOLES, ENTERED_HALL},
        {GAVE_LETTER, MET_QUILL},
        {HEARD_VOICE, GAVE_LETTER},
        {SAME_COUGH, HEARD_VOICE},
        {ENTERED_LOFT, SAME_COUGH},
        {LID_OPEN | SAW_HOMEWARD, ENTERED_LOFT},
        {SAW_THRONE, LID_OPEN},
        {TOLD_QUILL, SAW_THRONE},
        {ENTERED_ARMORY, READ_ARMORY},
        {SAW_GUARD | SAW_MOTHLIGHT | SAW_EMPTY | POLISH_HOARD | HELMET_HOARD, ENTERED_ARMORY},
        {BEAT_GUARD, SAW_GUARD},
        {BEAT_MOTH, SAW_MOTHLIGHT},
        {BEAT_ARMOR, SAW_EMPTY},
        {SPARE_STRAP, BEAT_ARMOR},
    };
    unsigned k = p->city;
    if (k & ~(unsigned)CITY_BITS)
        return false;
    bool there = p->area >= KINGS_REST && p->area <= ARMORY;
    if (!k)
        return !there && (p->tracked != Q_CITY || hasLead(p, Q_CITY));
    if (!(p->coast & TOLD_MARRAM))
        return false; // Nobody had a big enough raft.
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    return p->area == LONG_HALL  ? (k & ENTERED_HALL) != 0
           : p->area == SUN_LOFT ? (k & ENTERED_LOFT) != 0
           : p->area == ARMORY   ? (k & ENTERED_ARMORY) != 0
                                 : true;
}
bool cityOpen(const Save *p, int site) {
    switch (site) {
    case CITY_RAFT:
        return p->coast & TOLD_MARRAM;
    case GOLD_CHAIR:
        return p->city & LID_OPEN;
    case LAST_ARMOR:
        return p->city & BEAT_ARMOR;
    default:
        return true;
    }
}

static const Task sail = {0, CITY_RAFT, "Take the big raft"};
static const Chapter begin = {1, {0, CITY_RAFT, "Take the big raft"},
                              "Letter forty-two is still in my pocket. Uncle Boom has found another bathtub, and that makes it a big raft.",
                              "The big raft is on the Glass Coast, by the water, near the big shell. It wants the tide in."};
static const Chapter knot = {1, {0, CITY_RAFT, "Take the big raft"},
                             "Tied to the climbing rope in blue wool, letter forty-two. 'By hand, please. Nod.' Uncle Boom's raft is ready.",
                             "The big raft is on the Glass Coast, by the water, near the big shell. It wants the tide in."};
static const Chapter hello = {1, {0, POSY, "Say hello to the lamplighter"},
                              "It's evening here all day long. There's a lid on the sky. One window is lit, and somebody is standing under it.",
                              "The lamplighter is just past the quay, on the left."};
static const Chapter pipe = {1, {0, WARM_PIPE, "Feel the warm pipe"},
                             "Posy says nobody in King's Rest has ever been cold. They keep one window lit, in case anybody comes. I'm the first.",
                             "A fat gold pipe runs up the left-hand side of the square."};
static const Chapter baker = {1, {0, BETTANY, "Talk to the baker"},
                              "The pipe has five marks on it. River, wing, glass, lamp and hammer. All that warmth came from somebody else's house.",
                              "The bakery is on the right-hand side of the square."};
static const Chapter door = {1, {0, PALACE_DOOR, "Into the palace"},
                             "Bettany's great-gran's great-gran saw the bread freeze in the oven. I'd be frightened too.",
                             "The palace doors are at the top of the square. They aren't locked. Nobody has liked to try them."};
static const Chapter clerk = {1, {0, QUILL, "Talk to the clerk"},
                              "It's a very long room, and somebody is stamping things at the far end of a very long queue of nobody.",
                              "The clerk's desk is on the left-hand side of the hall."};
static const Chapter give = {1, {0, QUILL, "Give Quill the letter"},
                             "Quill has the stamp. HE WILL SEND WORD. They've been waiting for him to send it since they were nineteen.",
                             "Nod wants letter forty-two put in somebody's hand. Quill has two."};
static const Chapter listen = {1, {0, VOICE_HORN, "Listen to the voice"},
                               "Nobody had ever handed Quill a letter before. They read it out loud, all of it, and then they had to polish their glasses.",
                               "The voice comes from a horn at the far end of the hall, by the curtain."};
static const Chapter again = {1, {0, VOICE_HORN, "Listen to it again"},
                              "It's a kind voice, and a tired one. It wants one more hour. It coughed in the middle.",
                              "Listen once more. A living thing never does the same breath twice."};
static const Chapter loft = {1, {0, LOFT_STAIRS, "Up to the sun loft"},
                             "The same words, and the same cough in the same place. Nobody is saying it. Then who's behind the curtain? It's too dark to see.",
                             "The stairs are on the right-hand side of the hall, near the curtain."};
static const Chapter rings = {1, {0, RING_HANDLE, "Line up the gaps"},
                              "The lid is three rings, one inside another, and each one has a gap. If they lined up, some sun would get in.",
                              "Start with the big ring, on the left. Then the middle one, then the small one. Each handle nudges the next ring too."};
static const Chapter chair = {1, {0, GOLD_CHAIR, "Look behind the curtain"},
                              "One long stripe of sun came down through the roof, and it's landed right where the curtain is.",
                              "The curtain is at the far end of the hall. It has fallen down."};
static const Chapter tell = {1, {0, QUILL, "Tell Quill about the chair"},
                             "Nobody. Just a folded coat, a cold cup and a lot of dust. And under all that gold, a small wooden chair.",
                             "Quill's desk is on the left-hand side of the hall."};
static const Chapter finished = {
    0,
    {0, -1, "King's Rest   /   The stamp is down"},
    "Everybody thought somebody else was allowed to stop it. Quill has put the stamp in a drawer and is writing to all five valleys.",
    "The pipes are still warm, for now. What happens next is something everybody has to talk about."};
const Chapter *cityChapter(const Save *p) {
    unsigned k = p->city;
    if (!(k & ENTERED_CITY))
        return (p->coast & ENTERED_COAST) && !(p->deep & TOLD_NOD) ? &knot : &begin;
    return !(k & MET_POSY)     ? &hello
           : !(k & FELT_PIPE)    ? &pipe
           : !(k & MET_BETTANY)  ? &baker
           : !(k & ENTERED_HALL) ? &door
           : !(k & MET_QUILL)    ? &clerk
           : !(k & GAVE_LETTER)  ? &give
           : !(k & HEARD_VOICE)  ? &listen
           : !(k & SAME_COUGH)   ? &again
           : !(k & ENTERED_LOFT) ? &loft
           : !(k & LID_OPEN)     ? &rings
           : !(k & SAW_THRONE)   ? &chair
           : !(k & TOLD_QUILL)   ? &tell
                                 : &finished;
}
const Task *cityTask(const Save *p, int quest) {
    static const Task armoryOut = {0, ARMORY_OUT, "Back to the square"};
    static const Task loftDown = {0, LOFT_DOWN, "Down to the hall"};
    static const Task stairs = {0, LOFT_STAIRS, "Up to the sun loft"};
    static const Task hallOut = {0, PALACE_OUT, "Out to the square"};
    static const Task palace = {0, PALACE_DOOR, "Into the palace"};
    static const Task quay = {0, QUAY_RAFT, "The raft home"};
    const Task *next = &cityChapter(p)->task;
    bool mine = quest == Q_CITY && !completed(p, Q_CITY);
    int to = mine && p->city ? sites[next->site].area : -1;
    switch (p->area) {
    case ARMORY:
        return &armoryOut;
    case SUN_LOFT:
        return to == SUN_LOFT ? next : &loftDown;
    case LONG_HALL:
        return to == LONG_HALL ? next : to == SUN_LOFT ? &stairs : &hallOut;
    case KINGS_REST:
        return to == KINGS_REST ? next : to == LONG_HALL || to == SUN_LOFT ? &palace : &quay;
    default:
        break;
    }
    if (!mine)
        return NULL;
    if (!(p->coast & TOLD_MARRAM))
        return coastTask(p, Q_COAST);
    if (p->area == GLASS_COAST)
        return &sail;
    if (p->area > GLASS_COAST) // The caves and the island have their own way out.
        return NULL;
    return roadTo(p->area, GLASS_COAST);
}
const char *cityHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == ARMORY)
        return p->city & BEAT_ARMOR ? "It's having a sit down. The way out is at the south end."
                                    : "The big one does whatever you did last. What happens if you do nothing at all? Going home is allowed.";
    const Task *t = cityTask(p, quest);
    int site = t ? t->site : -1;
    return site == QUAY_RAFT    ? "The raft is at the end of the quay, at the south side of the city."
           : site == PALACE_OUT   ? "The doors are at the south end of the hall."
           : site == LOFT_DOWN  ? "The stairs down are at the south side of the loft."
           : site == PALACE_DOOR ? "The palace doors are at the top of the square."
           : site == LOFT_STAIRS ? "The stairs are on the right-hand side of the hall, near the curtain."
           : p->coast & TOLD_MARRAM ? cityChapter(p)->hint
                                    : coastHint(g, Q_COAST);
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.city |= fact;
    g->sound = sound;
    leadQuest(g, Q_CITY);
    g->save = 1;
    return line;
}
static const char *remember(Game *g, unsigned fact, const char *line) {
    if (!(g->p.city & fact)) {
        g->p.city |= fact;
        g->save = 1;
        g->sound = CHIME;
    }
    return line;
}
static const char *askPosy(Game *g) {
    unsigned k = g->p.city;
    if (!(k & MET_POSY))
        return learn(g, MET_POSY, GUEST_CALL,
                     "You came! Somebody came! I'm Posy. I've kept that window lit every night, in case. Well, it's always night. Aren't you cold? Feel the pipe!");
    if (!(k & FELT_PIPE))
        return "It's that fat gold one, up the side. Lean on it. That's what everybody does. It's how we say hello.";
    if (!(k & MET_BETTANY))
        return "Marks? I never knew they were anybody's. Oh. Go and see Bettany, at the bakery. If it's about being warm, she'll want a word.";
    if (!(k & TOLD_QUILL))
        return "The palace isn't locked. We just don't go in. You wouldn't, would you, if somebody important was busy? Quill does. Quill's got the desk.";
    return g->p.sunrises & 1 ? "There's a stripe of SUN on the street! Everybody's had a turn standing in it. I've had two."
                             : "I'm keeping the window lit. Only now I know who it's for. It's for whoever's next.";
}
static const char *askBettany(Game *g) {
    unsigned k = g->p.city;
    if (!(k & FELT_PIPE))
        return k & READ_CLOCK
                   ? "Five to midnight? Tell that to my dough. Buns are up at six. Go and have a lean on the pipe, love, you look perished."
                   : "Buns are up at six. I go by the dough now. Can't go by the clock. Go and have a lean on the pipe, love, you look perished.";
    if (!(k & MET_BETTANY))
        return learn(g, MET_BETTANY, TONE_LOW,
                     "My great-gran's great-gran saw bread freeze IN the oven. People got very ill. He promised it would never happen again. And it hasn't. So mind what you say.");
    if (k & TOLD_QUILL)
        return "I'd still like us to be warm. I'd just like it if it was ours. If the neighbors come to talk about it, I'll do the buns. A lot of buns.";
    if (k & SAW_THRONE)
        return "Nobody? All this time? Then who have I been saving the corner bun for?";
    return "I'm not saying it's right, about those marks. I'm saying I've got forty people's breakfast in there and it's WARM. You think about that too.";
}
static const char *askQuill(Game *g) {
    Save *p = &g->p;
    unsigned k = p->city;
    if (!(k & MET_QUILL))
        return learn(g, MET_QUILL, GUEST_CALL,
                     "Next! Oh. There really is a next. I'm Quill. Letters come down the chute, I stamp them HE WILL SEND WORD, and up they go. Have you got one?");
    if (!(k & GAVE_LETTER))
        return learn(g, GAVE_LETTER, DEEP_BELL,
                     k & READ_HOLES
                         ? "You pass the rack. 'You're giving it to ME?' Quill reads. 'Please could you stop. It is asleep, and it hurts.' A pause. 'All forty-one?'"
                         : "You're giving it to ME? Nobody ever... 'Please could you stop. It is asleep, and it hurts.' Forty-one of these I stamped. I thought HE read them.");
    if (!(k & SAME_COUGH))
        return "He's behind the curtain. He talks through the horn. I've never been past my desk. You go. I'll hold your place in the queue.";
    if (!(k & LID_OPEN))
        return "The same cough? I thought he just HAD a cough. It's too dark to look. Unless... there's the sun loft. Nobody's turned those rings in years.";
    if (!(k & SAW_THRONE))
        return "Is that SUN? On the floor? I'm going to stand near it. You go and look. I'll look when you've looked.";
    if (!(k & TOLD_QUILL)) {
        gainExperience(p, 100);
        p->city |= TOLD_QUILL;
        earnedOutfit(g, LAMP_CAPE);
        return learn(g, TOLD_QUILL, TRUE_NOTE,
                     "Nobody. And each of us thought somebody ELSE was allowed to stop it. Right. The stamp goes in the drawer. I'm writing back. To everyone.");
    }
    return tableWords(g, QUILL); // The rest of it is about chairs
}
static const char *voice(Game *g) {
    unsigned k = g->p.city;
    if (!(k & GAVE_LETTER))
        return "A big gold horn, humming to itself. The clerk is watching you over their glasses. It would be polite to go there first.";
    if (!(k & HEARD_VOICE))
        return learn(g, HEARD_VOICE, TONE_LOW,
                     "'I will keep you warm, my dears. Every one of you. Only one more hour.' It coughs. 'Then I shall send word.' It sounds so kind, and so tired.");
    if (!(k & SAME_COUGH))
        return learn(g, SAME_COUGH, DEEP_BELL,
                     g->p.ember & READ_DRILL
                         ? "'I will keep you warm, my dears.' The SAME cough. You heard it at the drill in Emberfall. 'Only one more hour.' Nobody is talking. It's going round."
                         : "'I will keep you warm, my dears. Every one of you. Only one more hour.' It coughs. The SAME cough. Nobody is talking. It's only going round.");
    return k & SAW_THRONE ? "'...Every one of you. Only one more hour.' Cough. He meant it, once. Nobody ever told it that it could stop."
                          : "'...Only one more hour.' Cough. 'Then I shall send word.' And round again. You could sing along by now.";
}
static const char *turnHandle(Game *g, int i) {
    static const char *const name[LID_RINGS] = {"The big ring", "The middle ring", "The small ring"};
    Save *p = &g->p;
    char line[72];
    if (p->city & LID_OPEN)
        return p->table & DAWN_CAME
                   ? "It spins round and round now. There's no lid on the other end. There's a piece of paper tucked in the handle. THANK YOU. - Quill"
                   : "It's lined up. There's a piece of paper tucked in the handle now. PLEASE LEAVE OPEN. - Quill";
    turnRing(&g->lid, i);
    g->ringTurn = RING_TICKS;
    g->ringLast = i;
    g->sound = WOOD_LOW;
    if (lidClear(&g->lid)) {
        learn(g, LID_OPEN, TRUE_NOTE, "");
        note(g, "The gaps line up!   /   Sunlight, all the way down");
        return NULL;
    }
    int left = 0;
    for (int k = 0; k < LID_RINGS; k++)
        left += lidStep(&g->lid, k) != 0;
    snprintf(line, sizeof line, "%s   /   %s", name[i],
             lidStep(&g->lid, i) ? "Clunk" : left == 1 ? "Lined up!  One to go" : "Lined up!  Two to go");
    note(g, line);
    return NULL;
}
static void arrive(Game *g, int door, int dx, int dz) {
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    vaultArrival(g, door, dx, dz);
    wakeArmory(g);
    g->standing = g->manners = 0;
    g->pin = pin;
    g->pitch = .05f;
    note(g, places[g->p.area].name);
}
static void refresh(Game *g) {
    g->p.hp = 100;
    g->mana = g->energy = 100;
    g->sound = RUSTLE;
}
const char *cityVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->city;
    const char *lately = tableWords(g, site);
    if (lately)
        return lately;
    switch (site) {
    case CITY_RAFT:
        if (p->coast & SEA_OUT)
            return "Six doors, two bathtubs and a flag. It's sitting on the sand. It wants the tide in, and so does Uncle Boom.";
        p->city |= ENTERED_CITY;
        g->save |= !(k & ENTERED_CITY);
        if (!completed(p, Q_CITY))
            leadQuest(g, Q_CITY);
        arrive(g, QUAY_RAFT, 0, 1);
        g->sound = RUSTLE;
        if (!(k & ENTERED_CITY))
            note(g, "King's Rest   /   It's evening, all day long");
        return NULL;
    case QUAY_RAFT:
        arrive(g, CITY_RAFT, 0, -1);
        g->sound = RUSTLE;
        return NULL;
    case POSY:
        return askPosy(g);
    case BETTANY:
        return askBettany(g);
    case QUILL:
        return askQuill(g);
    case WARM_PIPE:
        if (!(k & MET_POSY))
            return "A fat gold pipe, as warm as toast. Somebody by the lit window is waving at you with both arms.";
        if (!(k & FELT_PIPE))
            return learn(g, FELT_PIPE, CHIME,
                         "It's as warm as a cat. Five marks go round it: a river, a wing, a glass, a lamp and a hammer. You've met all of those people.");
        refresh(g);
        return "You lean on the pipe, and somebody's grandad nods at you. Health, stamina and mana restored.";
    case CITY_CLOCK:
        return remember(g, READ_CLOCK,
                        "It's stopped at five to midnight, on the last day of the year. A label says DO NOT WIND. If next year never comes, nobody has to share.");
    case YEAR_NOTICE:
        return "NEW YEAR: POSTPONED. Underneath, somebody has drawn a very small person holding a very large balloon, waiting.";
    case QUAY_CAT:
        return remember(g, MET_CAT,
                        "A gray cat, lying where the quay is warmest. It opens one eye. It has no opinion about emperors. It would like its chin done.");
    case PALACE_DOOR:
        if (!(k & FELT_PIPE) || !(k & MET_BETTANY))
            return "Tall doors, and a mat with no footprints on it. You ought to know who lives here before you go telling anybody off.";
        p->city |= ENTERED_HALL;
        g->save |= !(k & ENTERED_HALL);
        arrive(g, PALACE_OUT, 0, 1);
        return NULL;
    case PALACE_OUT:
        arrive(g, PALACE_DOOR, 0, -1);
        return NULL;
    case TAKE_NUMBER:
        return "TAKE A NUMBER. You get 5. The sign says NOW SERVING 4. It has said that for a very long time.";
    case LETTER_HOLES:
        return remember(g, READ_HOLES,
                        "Rows and rows of letters, all stamped, none of them opened. Emberfall. Osier. Bellwater. Everybody asked. Nobody was rude about it, even.");
    case VOICE_HORN:
        return voice(g);
    case LOFT_STAIRS:
        if (!(k & SAME_COUGH))
            return "A curly staircase, going up and up. A string across it says STAFF ONLY. The only staff is Quill, and Quill gets dizzy.";
        p->city |= ENTERED_LOFT;
        g->save |= !(k & ENTERED_LOFT);
        if (!(k & ENTERED_LOFT))
            leadQuest(g, Q_CITY);
        arrive(g, LOFT_DOWN, 0, 1);
        return NULL;
    case LOFT_DOWN:
        arrive(g, LOFT_STAIRS, -1, 0);
        return NULL;
    case RING_HANDLE:
    case RING_HANDLE + 1:
    case RING_HANDLE + 2:
        return turnHandle(g, site - RING_HANDLE);
    case LOFT_WINDOW:
        return remember(g, SAW_HOMEWARD,
                        "From up here you can see the whole way back. There's a spot of five colors on the far shore. That's a window you mended.");
    case GOLD_CHAIR:
        if (!(k & SAW_THRONE))
            return learn(g, SAW_THRONE, DEEP_BELL,
                         "Nobody. A folded coat, a cold cup, and a note. 'One bad winter. I could not bear another. I will get up when it is warm.' He never did.");
        return "Under all the gold there's a small wooden chair. It's the one from the picture. It was only ever meant to be kept empty.";
    case ARMORY_GATE:
        if (!(k & READ_ARMORY)) {
            p->city |= READ_ARMORY;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. The palace armor still thinks it's on duty. You never need to go in. The lamp by the door is safe.";
        }
        p->city |= ENTERED_ARMORY;
        g->save |= !(k & ENTERED_ARMORY);
        arrive(g, ARMORY_OUT, 0, 1);
        note(g, "The Armory   /   Danger past the gold line");
        return NULL;
    case ARMORY_OUT:
        arrive(g, ARMORY_GATE, 0, -1);
        return NULL;
    case ARMORY_LAMP:
        refresh(g);
        return "A lamp, a stool and a tin of polish. The armor never comes this side. Health, stamina and mana restored.";
    case POLISH_CHEST:
        return takeHoard(g, &g->p.city, POLISH_HOARD, 45, SKY_GLASS, 2,
                     "A box of dusters, and under the dusters, 45 coins and two bits of sky glass. Somebody was saving up.",
                     "Dusters. They're very clean. Nothing here has ever been dusted with them.");
    case HELMET_CHEST:
        return takeHoard(g, &g->p.city, HELMET_HOARD, 55, NECTAR, 1,
                     "A helmet with a lid. Inside, 55 coins, a bottle of cordial and half a biscuit from three hundred years ago. You leave the biscuit.",
                     "Just the biscuit. You both look at each other.");
    case LAST_ARMOR:
        if (k & SPARE_STRAP)
            return "It's sitting on an upturned bucket. You sit down as well, for a bit. It budges up.";
        p->city |= SPARE_STRAP;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "It unbuckles a strap and holds it out to you. It fits your shield. Blocking a hit won't tire you quite so much.";
    default:
        return NULL;
    }
}

// The armory. Suits that were told to stand guard, and nobody ever came back.
bool armorFoe(int n) {
    return n >= ARMOR_FOES && n < ARMOR_END;
}
void wakeArmory(Game *g) {
    for (int n = ARMOR_FOES; n < ARMOR_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != ARMORY || (n == EMPTY_FOE && (g->p.city & BEAT_ARMOR));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
// A tin guard holds its tray up in front. It can't hold it up behind.
bool trayUp(const Game *g, int n) {
    const Enemy *e = g->enemy + n;
    if (e->stun || e->stagger || e->state == RECOVER)
        return false;
    float dx = g->p.x - e->x, dz = g->p.z - e->z, d = fmaxf(.05f, dist(dx, dz));
    return dx * sinf(e->yaw) + dz * cosf(e->yaw) > .2f * d;
}
int armorBlow(Game *g, int n, int id, int amount) {
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (kind == TIN_GUARD && trayUp(g, n)) {
        if (!g->notice)
            note(g, "Dong!   /   Go round it, or wait for its swing");
        return amount > 9 ? amount / 4 : 1;
    }
    if (kind == EMPTY_ARMOR) {
        Enemy *e = g->enemy + n;
        int did = id == BOW ? 1 : id == STAFF ? 2 : 0;
        if (e->toy != did && !g->notice)
            note(g, did == 1 ? "It saw that   /   Now it's throwing things" : did == 2 ? "It saw that   /   Now it's making rings" : "It saw that   /   Now it's swinging");
        e->toy = did;
        g->standing = g->manners = 0;
    }
    return amount;
}
static int leafOf(int kind) {
    return kind == TIN_GUARD ? LEAF_TINGUARD : kind == MOTHLIGHT ? LEAF_MOTHLIGHT : LEAF_EMPTY;
}
void armorWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    char line[80];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    p->city |= (unsigned)(SAW_GUARD | BEAT_GUARD) << (kind - TIN_GUARD);
    bookmark(g, leafOf(kind));
    if (kind == EMPTY_ARMOR) {
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        gainExperience(p, 100);
        giveCoins(g, 70);
        g->sound = DEEP_BELL;
        snprintf(line, sizeof line, "%s", g->manners >= MANNERS ? "It sits down, too" : "Off duty at last");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        gainExperience(p, 4);
        giveCoins(g, 1);
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s", kind == TIN_GUARD ? "Tin guard goes off duty" : "Mothlight finds a lamp");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Whatever you did last. A swing, a throw or a ring along the floor.
void emptyMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    e->pulse = e->toy == 2 && d < 6;
    e->move = e->toy == 1 || (e->toy == 2 && !e->pulse) ? BLOTS : 0;
}
void cityTick(Game *g) {
    Save *p = &g->p;
    if (g->ringTurn)
        --g->ringTurn;
    if (g->page != PLAY || p->area != ARMORY)
        return;
    bool still = dist(p->x - g->stoodAt.x, p->z - g->stoodAt.z) < .01f && !g->y;
    g->stoodAt = (Point){p->x, p->z};
    Enemy *big = g->enemy + EMPTY_FOE;
    // Do nothing and it does nothing. Do it three times and it sees the point.
    if (!still || big->hp <= 0 || p->z < ARMORY_LINE || dist(big->x - p->x, big->z - p->z) > 9 || !clear(p->area, p->x, p->z, big->x, big->z))
        g->standing = 0;
    else if (!big->stun && ++g->standing >= STAND_TICKS) {
        g->standing = 0;
        big->wind = big->drive = 0;
        big->stun = STATUE_TICKS;
        big->state = RECOVER;
        g->sound = WOOD_LOW;
        if (++g->manners < MANNERS)
            note(g, g->manners == 1 ? "You stand still   /   So does it" : "Still still   /   It's thinking about it");
        else {
            big->hp = 0;
            big->fading = STILL_TICKS;
            armorWon(g, EMPTY_FOE);
            g->manners = 0;
        }
    }
    for (int n = ARMOR_FOES; n < ARMOR_END; n++) {
        const Enemy *e = g->enemy + n;
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_GUARD << (kind - TIN_GUARD);
        if (e->hp <= 0 || (p->city & saw) || dist(e->x - p->x, e->z - p->z) > 9 || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        p->city |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}
