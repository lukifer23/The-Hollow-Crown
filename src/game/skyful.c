#include "conversations.h"
#include "earnings.h"
#include "game.h"

#define TURN(words) words[g->skyful.again++ % COUNT(words)]
static const int guests[SKY_GUESTS] = {MIZZLE, BILGE, POCKETS, OVERHEAD, DOOHICKEY};

bool skyfulOpen(const Save *p) { // Nine stars, and it's gone very quiet
    return p->um & NINTH_UP;
}
bool shushSettled(const Save *p) {
    return p->skyful & (BEAT_SHUSH | TOLD_SHUSH);
}
static bool everybodyComing(const Save *p) {
    return (p->skyful & ALL_INVITED) == ALL_INVITED;
}
bool validSkyful(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)SKYFUL_BITS & ~(unsigned)ASKED_SKY, ASKED_SKY},
                                        {HID_WELL | SAW_DARK, ALL_INVITED},
                                        {HID_WELL | SAW_SHUSH, SAW_DARK},
                                        {HAS_WORD | BEAT_SHUSH | TOLD_SHUSH, SAW_SHUSH},
                                        {COUNTED_TEN, HID_WELL},
                                        {DREW_US, COUNTED_TEN}};
    unsigned k = p->skyful;
    if (k & ~(unsigned)SKYFUL_BITS || (k && !skyfulOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BEAT_SHUSH && k & TOLD_SHUSH) || (k & HAS_WORD && shushSettled(p)) || (k & JAR_FOUND && !shushSettled(p)))
        return false;
    if (!(k & DREW_US)) {
        if (p->us[0] || p->us[1])
            return false;
    } else {
        int at[US_STARS], name;
        if (p->us[0] >> 30 || p->us[1] >> 28)
            return false;
        unpackUs(p, at, &name);
        for (int i = 0; i < US_STARS; i++)
            for (int j = 0; j <= i; j++)
                if (at[i] >= US_WIDE * US_DEEP || (j < i && at[i] == at[j]))
                    return false; // Nine different places
    }
    if (!k && p->tracked == Q_SKYFUL && !hasLead(p, Q_SKYFUL))
        return false;
    return p->area != DARK_BIT || k & SAW_DARK;
}
bool skyfulSiteOpen(const Save *p, int site) {
    if (site == DARK_GAP)
        return everybodyComing(p);
    if (site == COUNT_STOOL)
        return p->skyful & HID_WELL && !(p->skyful & COUNTED_TEN);
    if (site == JOIN_STOOL)
        return p->skyful & COUNTED_TEN;
    if (site == SHUSH_FRIEND || site == HUSH_JAR)
        return shushSettled(p);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought about the rest"},
                            "Nine stars, and there used to be a skyful. It's gone very quiet up there. It's the sort of quiet you get when somebody's trying not to laugh.",
                            "Nought is on the first of the Starless Isles, by the teapot. Rime's lamp takes you."};
#define CALL(site, goal, hint) {1, {0, site, goal}, "Everybody else is STILL hiding. They won't come out till somebody says the last bit, and it has to be loud. I need some friends.", hint}
static const Chapter calls[SKY_GUESTS] = {
    CALL(MIZZLE, "Invite Mizzle, and Rumble", "They're on Halfway Rock, with the sheep. Take the teapot's big spoon. You can ask everybody in any order."),
    CALL(BILGE, "Invite Bilge, and the foghorn", "Bilge is by the harbor at Drip End. The teapot will take you. You can ask everybody in any order."),
    CALL(POCKETS, "Invite Mr. Pockets, and the bell", "Mr. Pockets is in the playground at Dawdle. The teapot will take you. You can ask everybody in any order."),
    CALL(OVERHEAD, "Invite Mrs. Overhead", "She's in the middle of Topsy, on the ceiling. The teapot will take you. You can ask everybody in any order."),
    CALL(DOOHICKEY, "Invite Doohickey, and the whistle", "Doohickey is on the bench on the east side of Um. The teapot will take you. You can ask everybody in any order.")};
#undef CALL
static const Chapter gap = {1, {0, DARK_GAP, "Go and hide"},
                            "They're all here! While they find somewhere to sit, the nine have asked for something. They've been hiding for three hundred years. They'd like a turn at looking.",
                            "There's a gap behind Nought's house, on the north side. It's the dark bit. It's called the Dark Bit."};
static const Chapter hide = {1, {0, READY_STAR, "Tell them you're ready"},
                             "It's my turn to hide. It's very dark in here, and there are some very good rocks.",
                             "Say you're ready. Then keep a rock between you and the lights. If they find you, they'll only want to do it again."};
static const Chapter hush = {1, {0, READY_STAR, "Keep out of the light"},
                             "I'm hiding. Shh.",
                             "They can't see through rocks. One of them goes all the way round the edge, so keep moving. Being found doesn't spoil anything."};
static const Chapter count = {1, {0, COUNT_STOOL, "Count to ten"},
                              "They gave up! They want to know where I was. Now it's time. All of us together, up to ten, and then the last bit.",
                              "Go back out through the gap. The stool is by Nought's house, where the last star used to sit. Press A for every number."};
static const Chapter join = {1, {0, JOIN_STOOL, "Join up the nine"},
                             "READY OR NOT, HERE I COME! The whole sky came out. All of them, all at once. Now the nine want to know how I'll ever find them again.",
                             "Press A at the stool. Put nine stars wherever you like, and they'll be joined up in that order. Then give it a name."};
static const Chapter done = {0, {0, -1, "A skyful, and one that's yours"},
                             "The gap's gone. There's a picture in it, and I drew it. You can see it from the lane at home, any night that isn't cloudy.",
                             "You can draw it again whenever you like, at the stool by Nought's house."};
// clang-format on
const Chapter *skyfulChapter(const Save *p) {
    unsigned k = p->skyful;
    if (!(k & ASKED_SKY))
        return &ask;
    for (int i = 0; i < SKY_GUESTS; i++)
        if (!(k & INVITED << i))
            return calls + i;
    return !(k & HID_WELL) ? p->area == DARK_BIT ? &hide : &gap : !(k & COUNTED_TEN) ? &count : !(k & DREW_US) ? &join : &done;
}
const Task *skyfulTask(const Save *p, int quest) {
    const bool here = p->area == DARK_BIT;
    if (quest != Q_SKYFUL || completed(p, Q_SKYFUL))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!skyfulOpen(p))
        return here ? roadTo(p->area, STARLESS) : umTask(p, Q_UM);
    const Task *next = &skyfulChapter(p)->task;
    const int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const Chapter *skyfulNow(const Game *g) {
    return g->skyful.hiding && g->p.area == DARK_BIT ? &hush : NULL;
}
int hidingSeconds(const Game *g, const Task *task) {
    // The same spot also has a task before the game and can be pinned.
    return task == &hush.task && skyfulNow(g) ? (g->skyful.hiding + 59) / 60 : 0;
}
const char *skyfulHint(const Game *g, int quest) {
    const Task *t = skyfulTask(&g->p, quest);
    const Chapter *c = skyfulChapter(&g->p);
    if (quest == Q_SKYFUL && skyfulNow(g))
        return hush.hint;
    if (g->p.area == DARK_BIT && (!t || t->site != c->task.site))
        return "The way out is at the south end, where it isn't quite so dark.";
    return t && t->site == c->task.site ? c->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *said) {
    g->p.skyful |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_SKYFUL);
    return said;
}
const char *noughtSkyful(Game *g) {
    static const char *const waiting[] = {"There's room for everybody if they breathe in. I've put the kettle on. It's floated off, but it's on.", "Have you asked them all? The teapot knows the way. It's been humming."};
    const Save *p = &g->p;
    const unsigned k = p->skyful;
    if (!skyfulOpen(p) || g->isle.hid || g->um.rising || g->skyful.rising)
        return NULL;
    if (!(k & ASKED_SKY))
        return learn(g, ASKED_SKY, GUEST_CALL, "That's nine. The other thousands are STILL hiding! It counted to ten, and nobody ever said the next bit. It has to be LOUD, love. Fetch everybody.");
    if (k & SAW_SHUSH && !(k & HAS_WORD) && !shushSettled(p))
        return learn(g, HAS_WORD, CHIME, "The Shush? Bless it. They asked it to keep the secret, and it has. For three hundred YEARS. Go to the sign, and tell it that it can stop now.");
    if (!everybodyComing(p))
        return TURN(waiting);
    if (!(k & HID_WELL))
        return "They want a turn at LOOKING. They've never had one. It's dark round the back, and you'll like it. If they find you, act surprised.";
    if (!(k & COUNTED_TEN))
        return "Everybody's here. Go and stand by the stool. You start, and we'll all join in. I've been practicing. ONE. You see?";
    if (!(k & DREW_US))
        return "I was looking after the last star, you know. Now look. I'm going to need a bigger tea cozy. Go on, they're waiting for you to draw them.";
    return NULL;
}
// Whoever it is, they've got something to say about it. NULL if this isn't the day for it.
const char *skyfulInvite(Game *g, int site) {
    static const char *const yes[SKY_GUESTS] = {
        "'A LOUD thing?' says Mizzle. Rumble goes BRRRRUMBLE, and nine sheep fall over. 'It's been saving that up. We'd love to come.'",
        "Loud? Loud! I've a foghorn that's never been let past the end of the pier. PAAARP! There. That was it whispering. We're on our way.",
        "For the stars? I kept a pocket just for them. I'll bring the school bell. It hasn't been rung in three hundred years. It'll be EVER so pleased.",
        "'Everybody at once?' says Mrs. Overhead. 'We shall all shout GOODBYE. That's how you begin things.' The whole ceiling cheers. Some of it falls off.",
        "I know! I know what it's FOR now! It's a train whistle. It's for THIS. I knew it was off something. I'll bring it. I'll bring the whole drawer."};
    const Save *p = &g->p;
    if (!(p->skyful & ASKED_SKY))
        return NULL;
    for (int i = 0; i < SKY_GUESTS; i++)
        if (guests[i] == site && !(p->skyful & INVITED << i)) {
            gainExperience(&g->p, 10);
            const char *said = learn(g, INVITED << i, CHIME, yes[i]);
            if (everybodyComing(p))
                note(g, "That's everybody!   /   Back to Nought's");
            return said;
        }
    return NULL;
}

// ---- Their turn to look
static void startHiding(Game *g) {
    SkyTrip *s = &g->skyful;
    s->hiding = HIDE_TICKS;
    s->found = s->spot = s->foundBy = 0;
    s->grace = 2 * GRACE_TICKS; // Off you go
    g->sound = BIRD;
    note(g, "'One, two, eleventy...'   /   Quick! Hide!");
}
static void lookForYou(Game *g) {
    static const char *const got[] = {"'FOUND you!'   /   'Again! Again!'", "'FOUND you!'   /   'You're GOOD at this'", "'FOUND you!'   /   'I saw your elbow'", "'FOUND you!'   /   'I found somebody!'"};
    SkyTrip *s = &g->skyful;
    if (!s->hiding)
        return;
    if (g->p.z > DARK_LINE) { // Nobody looks over there
        s->hiding = 0;
        note(g, "They won't look past the gold line   /   Come back and say when");
        return;
    }
    s->hiding--;
    s->grace -= s->grace > 0;
    int by = 0;
    for (int i = 0; i < SEEKERS && !s->grace; i++)
        if (seekerSees(g, i))
            by = i + 1;
    s->spot = by ? s->spot + 1 : s->spot > 0 ? s->spot - 1 : 0;
    if (s->spot >= SPOT_TICKS) {
        note(g, got[s->found++ % COUNT(got)]);
        s->foundBy = by;
        s->spot = 0;
        s->grace = GRACE_TICKS;
        g->sound = CHIME;
    }
    if (s->hiding)
        return;
    const bool first = !(g->p.skyful & HID_WELL);
    if (first)
        gainExperience(&g->p, 60), learn(g, HID_WELL, TRUE_NOTE, NULL);
    g->sound = TRUE_NOTE;
    note(g, !s->found ? "'We give UP! Where ARE you?'   /   They never found you" : "'We give UP! Where ARE you?'   /   That was their best day ever");
}

// ---- One, two, three
static const char *countOn(Game *g) {
    static const char *const said[] = {"ONE   /   That was you", "TWO   /   That was you and Nought", "THREE   /   'BRRRUMBLE,' says Rumble", "FOUR   /   'PAAARP,' says the foghorn", "FIVE   /   DING, says the bell", "SIX   /   'GOODBYE!' shouts Mrs. Overhead", "SEVEN   /   TOOT, says Doohickey", "EIGHT   /   Everybody", "NINE   /   And NOT nine again"};
    SkyTrip *s = &g->skyful;
    if (s->count < COUNT(said)) {
        g->band.note = s->count % NOTE_KEYS;
        g->sound = BAND_NOTE;
        note(g, said[s->count++]);
        return NULL;
    }
    s->count = 0;
    s->rising = RISING_TICKS;
    gainExperience(&g->p, 150);
    return learn(g, COUNTED_TEN, BELL, "TEN! It was next to nine all along. And then everybody, all together, as loud as they can: 'READY OR NOT, HERE I COME!'");
}

// ---- Nine stars, wherever you like
static void openStars(Game *g) {
    SkyTrip *s = &g->skyful;
    int at[US_STARS], name = 0;
    s->placed = 0;
    s->cell = US_WIDE * 2 + US_WIDE / 2;
    if (g->p.skyful & DREW_US)
        unpackUs(&g->p, at, &name);
    s->name = name;
    g->page = STAR_PAGE;
    g->sound = UI;
}
static bool taken(const SkyTrip *s, int cell) {
    for (int i = 0; i < s->placed; i++)
        if (s->at[i] == cell)
            return true;
    return false;
}
void starInput(Game *g, unsigned hit) {
    static const signed char ideas[3][US_STARS] = {{12, 3, 14, 23, 12, 33, 42, 53, 44}, {31, 36, 45, 42, 31, 13, 23, 34, 33}, {21, 11, 22, 24, 15, 25, 45, 41, 31}};
    SkyTrip *s = &g->skyful;
    if (hit & (START | SELECT)) { // Another day. Nothing's changed
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (s->placed == US_STARS) { // What's it called?
        if (hit & (UP | DOWN | LEFT | RIGHT))
            s->name = (s->name + (hit & (DOWN | RIGHT) ? 1 : US_NAMES - 1)) % US_NAMES, g->sound = UI;
        if (hit & B) {
            s->placed--;
            g->sound = UI;
        } else if (hit & A) {
            const bool first = !(g->p.skyful & DREW_US);
            packUs(&g->p, s->at, s->name);
            if (first)
                gainExperience(&g->p, 120);
            learn(g, DREW_US, BELL, NULL);
            g->page = PLAY;
            note(g, first ? "It's up there now   /   Look for it from home, at night" : "They've all moved over   /   Look for it from home, at night");
        }
        return;
    }
    int x = s->cell % US_WIDE, y = s->cell / US_WIDE;
    if (hit & (LEFT | RIGHT))
        x = (x + (hit & RIGHT ? 1 : US_WIDE - 1)) % US_WIDE, g->sound = UI;
    if (hit & (UP | DOWN))
        y = (y + (hit & DOWN ? 1 : US_DEEP - 1)) % US_DEEP, g->sound = UI;
    s->cell = y * US_WIDE + x;
    if (hit & A && !taken(s, s->cell)) {
        s->at[s->placed] = s->cell;
        g->band.note = s->placed++ % NOTE_KEYS;
        g->sound = BAND_NOTE;
    } else if (hit & X) { // They've got ideas of their own
        const signed char *idea = ideas[s->again++ % COUNT(ideas)];
        s->placed = 0;
        for (int i = 0; i < US_STARS; i++)
            for (int k = 0; k < US_WIDE * US_DEEP; k++)
                if (!taken(s, (idea[i] + k) % (US_WIDE * US_DEEP))) {
                    s->at[s->placed++] = (idea[i] + k) % (US_WIDE * US_DEEP);
                    break;
                }
        g->sound = CHIME;
    } else if (hit & B) {
        if (s->placed)
            s->placed--;
        else
            g->page = PLAY;
        g->sound = UI;
    }
}

// ---- The Shush. It's been keeping a secret for a very long time
static void settle(Game *g, unsigned how, const char *said) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = HUSH_FOES; n < SHUSH_END; n++)
        if (g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    g->skyful.seen = 0;
    p->skyful = (p->skyful | SAW_SHUSH | how) & ~(unsigned)HAS_WORD;
    bookmark(g, LEAF_SHUSH);
    gainExperience(p, 100);
    giveCoins(g, 80);
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", said);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
bool hushFoe(int n) {
    return n >= HUSH_FOES && n < SHUSH_END;
}
void wakeHush(Game *g) {
    SkyTrip *s = &g->skyful;
    s->seen = s->stone = s->warm = s->pops = 0, s->paid = 0;
    for (int i = 0; i < STAR_STONES; i++)
        s->rest[i] = 0;
    for (int n = HUSH_FOES; n < SHUSH_END; n++) {
        const Encounter *e = encounters + n;
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = e->hp, .yaw = PI, .state = PATROL};
        if (g->p.area != DARK_BIT || shushSettled(&g->p))
            g->enemy[n].hp = 0;
    }
}
int hushBlow(Game *g, int n, int amount) {
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != SHUSH)
        return amount;
    if (g->skyful.seen)
        return amount + amount / 2;
    if (!g->notice)
        note(g, "You can't hit what you can't see   /   Stand by a star-stone");
    return amount > 5 ? amount / 5 : 1;
}
void hushWon(Game *g, int n) {
    g->enemy[n].drive = g->enemy[n].wave = 0;
    if (encounters[n].kind == SHUSH) {
        settle(g, BEAT_SHUSH, "'THEY'RE ALL IN THE SKY!' Oh. It said it");
        return;
    }
    bookmark(g, LEAF_PSST);
    const unsigned bit = 1u << (n - HUSH_FOES);
    if (!(g->skyful.paid & bit))
        gainExperience(&g->p, 4), g->save = 1;
    g->skyful.paid |= bit;
    g->sound = CHIME;
    note(g, "'Psst!'   /   It's told somebody else now");
}
void shushMood(Game *g, int n, float d) { // A long creep, and then a ring of SHHH
    Enemy *e = g->enemy + n;
    e->pulse = 0;
    e->move = e->attacks % 2 ? BLOTS : 0;
    (void)d;
}
static void byTheStones(Game *g) {
    SkyTrip *s = &g->skyful;
    Enemy *e = g->enemy + HUSH_FOES + WHISPERS;
    if (e->hp <= 0 || shushSettled(&g->p)) {
        s->seen = 0;
        return;
    }
    for (int i = 0; i < STAR_STONES; i++)
        s->rest[i] -= s->rest[i] > 0;
    if (s->seen) {
        s->seen--;
        e->stun = s->seen;
        e->wind = e->drive = e->wave = 0;
        if (s->pops < 3 && e->hp * 3 <= encounters[SHUSH_FOE].hp * (3 - s->pops)) {
            s->seen = e->stun = 0;
            g->sound = WEIGHT;
            note(g, "It's gone out again   /   Find another stone");
        }
        return;
    }
    int by = -1;
    for (int i = 0; i < STAR_STONES; i++)
        if (!s->rest[i] && dist(g->p.x - starStones[i].x, g->p.z - starStones[i].z) <= 2.4f)
            by = i;
    if (by < 0 || by != s->stone)
        s->warm = 0;
    if (by >= 0 && s->warm < STONE_WARM) { // It takes a moment. Hold on
        s->stone = by;
        if (!s->warm++)
            g->sound = TONE_LOW, note(g, "The stone's getting warm   /   Stay close");
        return;
    }
    for (int i = 0; i < STAR_STONES; i++) {
        const DarkRock *k = starStones + i;
        if (s->rest[i] || dist(g->p.x - k->x, g->p.z - k->z) > 2.4f || dist(e->x - k->x, e->z - k->z) > 6)
            continue;
        s->seen = e->stun = SHUSH_SEEN;
        s->stone = i;
        s->warm = 0;
        s->rest[i] = SHUSH_SEEN + STONE_REST;
        s->pops++;
        e->wind = e->drive = e->wave = 0;
        g->sound = CHIME;
        note(g, "There it is!   /   Now, while it's blinking");
        return;
    }
}
static const char *hushSign(Game *g) {
    Save *p = &g->p;
    if (shushSettled(p)) {
        g->sound = UI;
        return "It used to say DANGER, and SHHH. Now it says ASK ME ANYTHING, and there's a very small chair.";
    }
    if (p->skyful & HAS_WORD) {
        settle(g, TOLD_SHUSH, "It told you EVERYTHING");
        return "'You can stop now,' you say. 'REALLY?' says the dark. 'THEY'RE ALL HIDING IN THE SKY! THERE ARE THOUSANDS! Oh, that's BETTER. Oh, I've been BURSTING.'";
    }
    p->skyful |= SAW_SHUSH;
    bookmark(g, LEAF_SHUSH);
    g->save = 1;
    g->sound = TONE_LOW;
    return "DANGER past the gold line. SHHH. It's the Shush, and it's keeping a secret. You never need to go. Nought might know what to say to it.";
}

const char *skyfulVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case DARK_GAP:
        enter(g, DARK_BIT, 0, -18);
        g->p.yaw = g->face = 0;
        if (!(p->skyful & SAW_DARK))
            learn(g, SAW_DARK, TRUE_NOTE, NULL), note(g, "The Dark Bit   /   There are some very good rocks");
        wakeHush(g);
        g->skyful.hiding = 0;
        g->sound = WHIRL;
        return NULL;
    case DARK_OUT:
        g->skyful.hiding = 0;
        enter(g, STARLESS, -.6f, 6.6f);
        g->p.yaw = g->face = PI;
        g->sound = WHIRL;
        return NULL;
    case READY_STAR:
        if (g->skyful.hiding)
            return g->sound = UI, "'No talking! You're HIDING! I can't see you. I've got my hands over my eyes. Mostly.'";
        startHiding(g);
        return NULL;
    case COUNT_STOOL:
        return countOn(g);
    case JOIN_STOOL:
        openStars(g);
        return NULL;
    case HUSH_SIGN:
        return hushSign(g);
    case SHUSH_FRIEND: {
        static const char *const words[] = {"'Do you know what ELSE?' says the Shush. 'The moon's round the BACK, too. Nobody told me not to say. Nobody ever ASKED me.'", "'I can keep a secret,' says the Shush. 'I've done one. I don't think I'll do another.'",
                                            "'Somebody dropped a spoon once, on a Tuesday,' says the Shush. 'It was very quiet up here, and then there was a spoon. That's all. That's the whole story.'"};
        g->sound = CHIME;
        return TURN(words);
    }
    case HUSH_JAR: {
        if (p->skyful & JAR_FOUND)
            return g->sound = UI, "It's a jar with a lid on. If you put your ear to it, there's nobody in there trying not to laugh any more.";
        const char *wait = packFind(p, 60, SKY_GLASS, 2,
                                    "There's something shiny in it, but your bag is full. It'll keep.");
        if (wait)
            return g->sound = UI, wait;
        p->skyful |= JAR_FOUND;
        g->save = 1;
        g->sound = CHIME;
        return "It's a jar of things that nobody was supposed to mention. You take the lid off, and they're 60 coins and two bits of sky glass. Everybody can know now.";
    }
    }
    return NULL;
}
void skyfulTick(Game *g) {
    if (g->page == PLAY || g->page == TALK) // They don't wait for anybody to stop shouting
        g->skyful.rising -= g->skyful.rising > 0;
    if (g->page != PLAY)
        return;
    if (g->p.area != DARK_BIT) {
        g->skyful.hiding = 0;
        return;
    }
    lookForYou(g);
    byTheStones(g);
}
