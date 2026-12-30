#include "conversations.h"
#include "earnings.h"
#include "game.h"

#define TURN(words) words[g->play.again++ % COUNT(words)]

bool playOpen(const Save *p) { // Number six could hear a bell NOT ringing. It's got very good ears
    return p->wave & SIXTH_UP;
}
bool windSettled(const Save *p) {
    return p->playtime & (BEAT_HEADWIND | SAID_SORRY);
}
bool validPlaytime(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)PLAYTIME_BITS & ~(unsigned)ASKED_BELL, ASKED_BELL},
                                        {(unsigned)PLAYTIME_BITS & ~(unsigned)(ASKED_BELL | SAW_DAWDLE), SAW_DAWDLE},
                                        {IN_LINE, MET_THIMBLE},
                                        {FOUND_SEVENTH, IN_LINE},
                                        {HAS_NOTE, IN_LINE | SAW_HEADWIND},
                                        {BEAT_HEADWIND | SAID_SORRY, SAW_HEADWIND},
                                        {SAID_SORRY, IN_LINE},
                                        {SEVENTH_UP, FOUND_SEVENTH}};
    unsigned k = p->playtime;
    if (k & ~(unsigned)PLAYTIME_BITS || (k && !playOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BEAT_HEADWIND && k & SAID_SORRY) || (k & HAS_NOTE && windSettled(p)) || (k & BLOWN_BACK && !windSettled(p)))
        return false; // One or the other, and it keeps the note
    if (!k && p->tracked == Q_PLAY && !hasLead(p, Q_PLAY))
        return false;
    return (p->area != DAWDLE && p->area != LONG_HALLWAY) || k & SAW_DAWDLE;
}
bool playSiteOpen(const Save *p, int site) {
    if (site == WIND_FRIEND || site == LOST_CHEST)
        return windSettled(p);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought about the arrow with a bell on it"},
                            "Six stars. Number six has very good ears, from listening for boats. It says it can hear a bell NOT ringing.",
                            "Nought is on the first of the Starless Isles, by the teapot. Rime's lamp takes you."};
static const Chapter fly = {1, {0, POT_WHEEL, "Fly to Dawdle"},
                            "One of the arrows used to have a bell on it. Nought says to take a snack.",
                            "Climb aboard the teapot and take the big spoon. It'll ask you where to."};
static const Chapter teacher = {1, {0, THIMBLE, "Talk to Miss Thimble"},
                                "It's a school for small clouds, and it's playtime. It's been playtime for three hundred years. Nobody can remember what comes after it.",
                                "Miss Thimble is by the school door, with a cup of tea. It's gone cold. You can tell by her face."};
static const Chapter queue = {1, {0, SMALL_CLOUD, "Get six small clouds into a line"},
                             "The bell won't ring till everybody's in a line. Miss Thimble has asked them nicely, about nine hundred thousand times.",
                             "The line leader wears a little gold badge. Ask each cloud where it stands. If you get stuck, ask Miss Thimble by the door."};
static const Chapter bell = {1, {0, SEESAW, "Go up and look at the bell"},
                             "All six, in a line, standing nicely. And the bell didn't ring! Something's up there, and it's holding its breath.",
                             "The seesaw is near the bell tower. Six small clouds together are heavier than you'd think. Steer for the bell while you're up."};
static const Chapter tell = {1, {0, NOUGHT, "Bring number seven home"},
                             "DING! It was only trying not to laugh. If it dinged, playtime would be over, and everybody was having such a nice time.",
                             "Take the teapot's big spoon back to Nought's."};
static const Chapter done = {0, {0, -1, "Seven stars over Brindlewick"},
                             "Seven! At Dawdle they've been in, and learned about puddles, and come out again. It turns out there's another playtime tomorrow.",
                             "The teapot will take you back to Dawdle any time. It's always about to be playtime."};
// clang-format on
const Chapter *playChapter(const Save *p) {
    unsigned k = p->playtime;
    return !(k & ASKED_BELL)      ? &ask
           : !(k & SAW_DAWDLE)    ? &fly
           : !(k & MET_THIMBLE)   ? &teacher
           : !(k & IN_LINE)       ? &queue
           : !(k & FOUND_SEVENTH) ? &bell
           : !(k & SEVENTH_UP)    ? &tell
                                  : &done;
}
const Task *playTask(const Save *p, int quest) {
    bool here = p->area == DAWDLE || p->area == LONG_HALLWAY;
    if (quest != Q_PLAY || completed(p, Q_PLAY))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!playOpen(p))
        return here ? roadTo(p->area, STARLESS) : seaTask(p, Q_WAVE);
    const Task *next = &playChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
// Keep the riddle until the player asks the teacher. The direction
// changes as soon as her pupil runs off to join the line. Like the
// half-built line itself, a pointer to a pupil lasts only this visit.
static const Task askThimble = {0, THIMBLE, "Line up clouds. Ask Miss Thimble"};
const Task *playNow(const Game *g) {
    static const Task next[SMALL_CLOUDS] = {
        {0, SMALL_CLOUD, "Call Puff to the front"},
        {0, SMALL_CLOUD + 1, "Call Drizzle behind Puff"},
        {0, SMALL_CLOUD + 2, "Call Flurry behind Drizzle"},
        {0, SMALL_CLOUD + 3, "Call Rumbly behind Flurry"},
        {0, SMALL_CLOUD + 4, "Call Mist before Late"},
        {0, SMALL_CLOUD + 5, "Call Late to the end of the line"},
    };
    int n = g->play.line;
    if (g->p.area != DAWDLE || (unsigned)n >= SMALL_CLOUDS || playChapter(&g->p) != &queue)
        return NULL;
    if (g->play.calledNext || n == SMALL_CLOUDS - 1)
        return next + n;
    return n ? &askThimble : NULL;
}
const char *playHint(const Game *g, int quest) {
    const Task *now = quest == Q_PLAY ? playNow(g) : NULL;
    if (now)
        return now == &askThimble
                   ? "Ask the clouds still at play where they stand. The white dots on the map are the ones left to find. Miss Thimble can name the next one."
                   : "Talk to the cloud in the next step. If somebody giggles, try again. The others will stay in line.";
    const Task *t = playTask(&g->p, quest);
    const Chapter *c = playChapter(&g->p);
    if ((g->p.area == DAWDLE || g->p.area == LONG_HALLWAY) && (!t || t->site != c->task.site))
        return g->p.area == DAWDLE ? "The teapot is parked at the south end. It'll take you back to Nought's." : "The way out to the playground is at the south end.";
    return t && t->site == c->task.site ? c->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *said) {
    g->p.playtime |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_PLAY);
    return said;
}
const char *noughtPlay(Game *g) {
    Save *p = &g->p;
    unsigned k = p->playtime;
    if (!playOpen(p) || g->isle.hid || g->teapot.rising || g->sea.rising)
        return NULL;
    if (!(k & ASKED_BELL))
        return learn(g, ASKED_BELL, GUEST_CALL, "Number six says there's a bell somewhere that ISN'T ringing. It can hear it not doing it. That'll be Dawdle. Big spoon! Take a snack.");
    if (!(k & SAW_DAWDLE))
        return "The big spoon will ask you where to. Say Dawdle. Only don't say it too slowly, or you'll be there all day.";
    if (!(k & FOUND_SEVENTH))
        return "Is it STILL playtime? I went to that school. I was a very good hopscotch.";
    if (!(k & SEVENTH_UP)) {
        gainExperience(p, 130);
        g->play.rising = RISING_TICKS;
        return learn(g, SEVENTH_UP, BELL, "It was the DINGER! Three hundred years without a giggle! Up you go. You can be as loud as you like up there. SEVEN! I do like your crown.");
    }
    return NULL;
}
static const char *const cloudNames[SMALL_CLOUDS] = {"Puff", "Drizzle", "Flurry", "Rumbly", "Mist", "Late"};
static const char *smallCloud(Game *g, int i) {
    static const char *const before[SMALL_CLOUDS] = {"It's PLAYTIME! I'm Puff! See my badge? It says FRONT. You're it!", "I'm Drizzle. I'm not crying. I'm just like this.", "I'm Flurry! Look! Look! I did a snowflake! Oh. It's gone.",
                                                     "I'm Rumbly. It was me. Pardon.", "I'm Mist. Did you see me? Nobody ever sees me. I'm VERY good at hide and seek.", "I'm Late. No, that's my NAME. I'm on time. It's very confusing."};
    // Puff can only be first or already in line.
    static const char *const clue[SMALL_CLOUDS - 1] = {"I go behind Puff. It's nice and dry behind Puff.", "I go behind Drizzle. We hold hands. It makes slush.",
                                                   "I go behind Flurry. Flurry says I'm warm.", "I go just in front of Late. Somebody has to keep an eye on Late.", "I'm at the very end. I'm always last. I don't mind. You can see everybody from there."};
    static const char *const standing[SMALL_CLOUDS] = {"I'm at the FRONT. I'm standing SO nicely. Are you looking?", "Puff's keeping the wind off. I've hardly dripped.", "We're holding hands! It's all gone slushy!",
                                                       "I'm trying to keep it in. It's going to be a big one.", "Late's still here. I checked.", "Is it time? Are we going? What are we waiting for?"};
    static const char *const after[SMALL_CLOUDS] = {"We did LESSONS! I know what seven is now! It's one of THEM, up there!", "We learned about puddles. I've been making them for years and I never knew they had a name.",
                                                    "I can do SIX snowflakes now! Look! Oh. It's a warm day.", "I did a thunder in assembly. Everybody clapped. They thought it was the piano.",
                                                    "I was here the whole time. I got a star for it.", "I was early today. By mistake. I had to go round again."};
    PlayTrip *s = &g->play;
    unsigned k = g->p.playtime;
    g->sound = CHIME;
    if (!(k & MET_THIMBLE))
        return before[i];
    if (k & FOUND_SEVENTH)
        return after[i];
    if (cloudInLine(g, i))
        return standing[i];
    if (i != s->line) {
        s->giggle = 50, s->who = i;
        return clue[i - 1];
    }
    s->calledNext = false;
    s->line++, s->trot = CLOUD_TROT;
    if (s->line < SMALL_CLOUDS) {
        char said[64];
        snprintf(said, sizeof said, "%s   /   %d of %d in the line", cloudNames[i], s->line, SMALL_CLOUDS);
        g->sound = TONE_HIGH;
        note(g, said);
        return NULL;
    }
    gainExperience(&g->p, 40);
    return learn(g, IN_LINE, TRUE_NOTE, "Me? Is it ME? We're a LINE! We made you a crown, out of my homework. You can be line leader. Now the bell will... Oh. It didn't ring.");
}
static const char *thimble(Game *g) {
    static const char *const after[] = {"They went IN! I had a hot cup of tea! I'd forgotten that they came hot!", "It's playtime again. It's only fifteen minutes. I've got a clock now. I look at it a great deal.",
                                        "If you see the Headwind, you might tell it that they all got ten out of ten. It'll pretend not to mind."};
    Save *p = &g->p;
    unsigned k = p->playtime;
    g->sound = CHIME;
    if (!(k & MET_THIMBLE))
        return learn(g, MET_THIMBLE, GUEST_CALL, "I'm Miss Thimble. I'm on playground duty. It's been a long one. They go in when the bell rings, dear, and it won't ring till there's a proper LINE.");
    if (k & FOUND_SEVENTH)
        return TURN(after);
    if (k & IN_LINE)
        return "A LINE! Look at them! And not a ding. There's something up in that bell, dear. Try the seesaw. I'll look the other way.";
    static const char *const call[SMALL_CLOUDS] = {
        "Puff first, dear. The one with the gold badge. I'd pin it on myself, but then they'd all follow me home.",
        "Drizzle goes behind Puff. Keeps the wind off. It doesn't keep my socks dry, but there we are.",
        "Flurry next. Give Flurry and Drizzle a little room. They're going to hold hands and we'll have slush again.",
        "Rumbly stands behind Flurry. Warm as a kettle, that one. I used to put my cup there.",
        "Mist next, dear. Just in front of Late. I asked Mist to keep an eye on Late. I do wish I could keep an eye on Mist.",
        "Late! Oh, I don't mean you, dear. That's the last one's name.",
    };
    // The sixth pupil finishes the line before another visit is possible.
    g->play.calledNext = true;
    return call[g->play.line];
}
static const char *grub(Game *g) {
    static const char *const words[] = {"Grub. School dinners. Today it's pudding, and then for afters there's pudding.", "They eat it as it comes past. I used to have tables. It's easier if you throw it.",
                                        "What's in it? Sky, mostly. And a currant. There's one currant. We take turns."};
    g->sound = UI;
    return TURN(words);
}
static const char *pockets(Game *g) {
    static const char *const words[] = {"Mr. Pockets. I look after things. If it's lost, I've got it. If I haven't got it, it isn't lost.", "I've got eleven hundred mittens in here. All lefts. It's a mystery, and I'm very happy with it.",
                                        "I painted the hopscotch. I did it in one go, on one leg."};
    Save *p = &g->p;
    unsigned k = p->playtime;
    g->sound = UI;
    if (k & HAS_NOTE)
        return "Give it the note. Stand by the sign, hold it up, and don't mind the shouting. It can't help the shouting. It's made of it.";
    if (k & SAW_HEADWIND && !windSettled(p)) {
        if (!(k & IN_LINE))
            return "The Headwind? It only wants them to come IN. If you got them all in a line for once, they might sign it a card.";
        return learn(g, HAS_NOTE, CHIME, "The Headwind? It's only cross because nobody said sorry. I've got a pencil. There. DEAR HEADWIND. SORRY WE DIDN'T COME IN. All six have signed it.");
    }
    return TURN(words);
}
static const char *seesaw(Game *g) {
    unsigned k = g->p.playtime;
    g->sound = UI;
    if (!(k & IN_LINE))
        return "It's a seesaw. You sit on one end, and nothing happens. It wants somebody on the other end. About six somebodies.";
    if (!g->play.seesaw) {
        g->play.seesaw = SEESAW_TICKS;
        g->sound = RUSTLE;
        note(g, k & FOUND_SEVENTH ? "Ready?" : "Ready?   /   Steer for the bell!");
    }
    return NULL;
}
static const char *tower(Game *g) {
    g->sound = UI;
    if (g->p.playtime & FOUND_SEVENTH) {
        g->sound = BELL;
        return "They've hung a spoon in it. It goes TONK. Everybody likes it better than the old one, but nobody's going to say so.";
    }
    return "It's a tall white tower, with a bell at the top and no stairs. If you listen, you can hear something up there trying not to laugh.";
}

// ---- The Headwind. It's been telling everybody to come IN for a very long time
static void settle(Game *g, unsigned how, const char *said) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = HALL_FOES; n < HALL_END; n++)
        if (g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    p->playtime = (p->playtime | SAW_HEADWIND | how) & ~(unsigned)HAS_NOTE;
    bookmark(g, LEAF_HEADWIND);
    gainExperience(p, 90);
    giveCoins(g, 60);
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", said);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
bool hallFoe(int n) {
    return n >= HALL_FOES && n < HALL_END;
}
void wakeHall(Game *g) {
    g->play.blowing = g->play.breath = 0;
    for (int n = HALL_FOES; n < HALL_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != LONG_HALLWAY || windSettled(&g->p);
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int hallBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != HEADWIND)
        return amount;
    if (e->stun)
        return amount + amount / 2;
    if (e->state == RECOVER && e->wait && !g->play.blowing)
        return amount;
    if (!g->notice)
        note(g, "It goes straight through   /   Hide behind a desk till it's out of puff");
    return amount > 5 ? amount / 3 : 1;
}
void hallWon(Game *g, int n) {
    g->enemy[n].drive = g->enemy[n].wave = 0;
    if (encounters[n].kind == HEADWIND) {
        settle(g, BEAT_HEADWIND, "Only a breeze now");
        return;
    }
    bookmark(g, LEAF_DART);
    gainExperience(&g->p, 4);
    g->save = 1;
    g->sound = CHIME;
    note(g, "Paper dart   /   It's somebody's spelling test. Seven out of ten");
}
bool behindDesk(float x, float z, float fx, float fz) { // Is there a desk between you and all that shouting?
    float far = dist(fx - x, fz - z);
    if (far < .1f)
        return false;
    float ux = (fx - x) / far, uz = (fz - z) / far;
    for (int i = 0; i < HALL_DESKS; i++) {
        float dx = hallDesks[i].x - x, dz = hallDesks[i].z - z, along = dx * ux + dz * uz;
        if (along > 0 && along < 2.6f && along < far && fabsf(dx * uz - dz * ux) < hallDesks[i].r)
            return true;
    }
    return false;
}
void windMood(Game *g, int n, float d) { // Little shouts. The big one's further down
    Enemy *e = g->enemy + n;
    e->pulse = 0;
    e->move = e->attacks % 2 ? BLOTS : 0;
    (void)d;
}
static void bigBlow(Game *g) { // It can't see round a desk. It knows you're there, though, and it shouts all the way down the hallway
    PlayTrip *s = &g->play;
    Save *p = &g->p;
    Enemy *e = g->enemy + HEADWIND_FOE;
    if (!hostile(g, HEADWIND_FOE) || behindLine(g, HEADWIND_FOE) || e->stun) {
        s->blowing = s->breath = 0;
        e->move = e->move == BIG_SHOUT ? 0 : e->move;
        return;
    }
    if (!s->blowing) {
        if (++s->breath < DEEP_BREATH || e->wind || e->drive || e->wave)
            return;
        s->blowing = 100;
        s->breath = 0;
        s->sheltered = true;
        g->sound = WHIRL;
        if (!g->notice)
            note(g, "'COME IN AT ONCE!'   /   Get behind a desk");
    }
    e->state = RECOVER, e->move = BIG_SHOUT; // It can't do anything else while it's doing this
    e->wait = 2, e->wind = 0;
    e->yaw = remainderf(e->yaw + clamp(remainderf(atan2f(p->x - e->x, p->z - e->z) - e->yaw, 2 * PI), -.06f, .06f), 2 * PI);
    if (s->blowing < 72 && !behindDesk(p->x, p->z, e->x, e->z)) { // Nobody's hurt by it. You only go backward
        float d = dist(p->x - e->x, p->z - e->z), push = 4.6f * DT;
        s->sheltered = false;
        if (d > .1f) {
            float x = p->x + (p->x - e->x) / d * push, z = p->z + (p->z - e->z) / d * push;
            if (!hallSolid(x, p->z, .32f, g->y))
                p->x = x;
            if (!hallSolid(p->x, z, .32f, g->y))
                p->z = z;
        }
    }
    if (--s->blowing)
        return;
    e->move = 0;
    e->wait = 50;
    if (s->sheltered) {
        e->stun = OUT_OF_PUFF;
        note(g, "It's out of puff!   /   Now!");
        g->sound = CHIME;
    }
}
static const char *windSign(Game *g) {
    Save *p = &g->p;
    if (windSettled(p)) {
        g->sound = UI;
        return "It used to say DANGER. Now it says PLEASE WALK, DON'T RUN. And under that, very small, WELL DONE EVERYBODY.";
    }
    if (p->playtime & HAS_NOTE) {
        settle(g, SAID_SORRY, "It's reading it again");
        return "You hold up the note. The Headwind stops. It reads it twice. 'All SIX of them?' it says, quite quietly. It puts the note on the wall, where it can see it.";
    }
    p->playtime |= SAW_HEADWIND;
    bookmark(g, LEAF_HEADWIND);
    g->save = 1;
    g->sound = TONE_LOW;
    return "DANGER past the gold line. The Headwind is in there, shouting for everybody to come in. You never need to go. Mr. Pockets might know what it wants.";
}

const char *playVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= SMALL_CLOUD && site < SMALL_CLOUD + SMALL_CLOUDS)
        return smallCloud(g, site - SMALL_CLOUD);
    switch (site) {
    case PLAY_POT:
        openPotChoice(g);
        return NULL;
    case THIMBLE:
        return thimble(g);
    case GRUB:
        return grub(g);
    case POCKETS:
        return pockets(g);
    case SEESAW:
        return seesaw(g);
    case BELL_TOWER:
        return tower(g);
    case CHALK_SQUARES: {
        static const char *const words[] = {"One, two, three... It goes up to nine hundred and twelve. Mr. Pockets only had the one leg going.", "You hop all the way to ten. Somebody small claps. You can't see who. It's probably Mist."};
        g->sound = WOOD_LOW;
        return TURN(words);
    }
    case SCHOOL_DOOR:
        enter(g, LONG_HALLWAY, 0, -18.4f);
        g->p.yaw = g->face = 0;
        wakeHall(g);
        g->sound = OVEN_DOOR;
        return NULL;
    case HALLWAY_OUT:
        enter(g, DAWDLE, 2.6f, 7.6f);
        g->p.yaw = g->face = PI;
        g->sound = OVEN_DOOR;
        return NULL;
    case WIND_SIGN:
        return windSign(g);
    case COAT_PEGS: {
        static const char *const words[] = {"Six small pegs, with six small coats. They're for rain. The coats keep it IN.", "There's a picture over every peg. A puff, a drip, a flake, a rumble, a blank one, and one that says SORRY I'M"};
        g->sound = RUSTLE;
        return TURN(words);
    }
    case WIND_FRIEND: {
        static const char *const words[] = {"'I am not CROSS,' says the Headwind. 'This is just my VOICE.' It has a go at whispering. Three windows open.", "'Ten out of ten,' says the Headwind. 'Every one. I haven't told them. I might shout it later.'"};
        g->sound = CHIME;
        return TURN(words);
    }
    case LOST_CHEST: {
        if (p->playtime & BLOWN_BACK)
            return g->sound = UI, "One left mitten. You leave it for Mr. Pockets. It'll make his day.";
        const char *wait = packFind(p, 45, SKY_GLASS, 2,
                                    "There's something shiny in it, but your bag is full. It'll keep.");
        if (wait)
            return g->sound = UI, wait;
        p->playtime |= BLOWN_BACK;
        g->save = 1;
        g->sound = CHIME;
        return "Things it's blown out of people's hands since the beginning of school. 45 coins, two bits of sky glass, and somebody's sandwich. Still fresh!";
    }
    }
    return NULL;
}
void dawdleTick(Game *g) {
    PlayTrip *s = &g->play;
    Save *p = &g->p;
    s->rising -= s->rising > 0 && g->page == PLAY;
    s->trot -= s->trot > 0;
    s->giggle -= s->giggle > 0;
    if (g->page != PLAY)
        return;
    if (p->area == LONG_HALLWAY)
        bigBlow(g);
    if (p->area != DAWDLE) {
        s->seesaw = 0;
        return;
    }
    if (s->seesaw && !--s->seesaw) { // Six of them, all at once
        g->vy = SEESAW_PUSH;
        g->y = fmaxf(g->y, .03f);
        g->sound = WHIRL;
    }
    if (p->playtime & IN_LINE && !(p->playtime & FOUND_SEVENTH) && g->y > BELL_HEIGHT - .4f && dist(p->x - sites[BELL_TOWER].x, p->z - sites[BELL_TOWER].z) < 3.2f) {
        gainExperience(p, 60);
        learn(g, FOUND_SEVENTH, BELL, NULL);
        note(g, "DING!   /   'Oh BOTHER,' says the bell. 'You made me laugh.'");
    }
}
