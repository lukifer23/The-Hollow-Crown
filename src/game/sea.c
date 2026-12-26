#include "conversations.h"
#include "earnings.h"
#include "game.h"

#define TURN(words) words[g->sea.again++ % COUNT(words)]

bool waveOpen(const Save *p) { // Number five can remember which way number six went
    return p->teapot & FIFTH_UP;
}
bool plugSettled(const Save *p) {
    return p->wave & (BEAT_PLUG | FED_PLUG);
}
bool validSea(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)WAVE_BITS & ~(unsigned)ASKED_WAVE, ASKED_WAVE},
                                        {(unsigned)WAVE_BITS & ~(unsigned)(ASKED_WAVE | SAW_DRIP_END), SAW_DRIP_END},
                                        {RAIN_TUNE, GOT_BROLLY | HEARD_DRIPS},
                                        {SAW_HIGH_TIDE, RAIN_TUNE},
                                        {SAW_PLUG | FOUND_SIXTH, SAW_HIGH_TIDE},
                                        {BEAT_PLUG | FED_PLUG, SAW_PLUG},
                                        {SIXTH_UP, FOUND_SIXTH}};
    unsigned k = p->wave;
    if (k & ~(unsigned)WAVE_BITS || (k && !waveOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BEAT_PLUG && k & FED_PLUG) || (k & FED_PLUG && k & HAS_SOUP) || (k & PLUG_HOARD && !plugSettled(p)))
        return false; // One or the other, and nobody gets the mug back
    if (!k && p->tracked == Q_WAVE && !hasLead(p, Q_WAVE))
        return false;
    return (p->area != DRIP_END || k & SAW_DRIP_END) && (p->area != HIGH_TIDE || k & SAW_HIGH_TIDE);
}
bool seaOpen(const Save *p, int site) {
    if (site == WATERSPOUT)
        return p->wave & RAIN_TUNE;
    if (site >= KELP_BED && site < KELP_BED + KELP_BEDS)
        return !plugSettled(p);
    if (site == PLUG_FRIEND || site == PLUG_CHEST)
        return plugSettled(p);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought about the arrow with a wave on it"},
                            "Five stars, and number five won't stop talking. It says number six went off somewhere WET, and there was splashing.",
                            "Nought is on the first of the Starless Isles, by the teapot. Rime's lamp takes you."};
static const Chapter fly = {1, {0, POT_WHEEL, "Fly to Drip End"},
                            "One of the arrows used to have a wave on it. Nought says to take a towel.",
                            "Climb aboard the teapot and take the big spoon. It'll ask you where to."};
static const Chapter umbrella = {1, {0, DABBLE, "Borrow an umbrella"},
                                 "The sea has fallen UP. It's over the town, like a ceiling, with the boats on it upside down. It drips. Everybody says it's lovely weather.",
                                 "Dabble mends umbrellas, on the west side of town. The shop's got a very big one for a roof."};
static const Chapter hum = {1, {0, TIDDLE, "Ask Tiddle about the drips"},
                            "Somewhere up there is a harbor, and a light in it. The only way up is a waterspout, and it only comes down when it likes the tune.",
                            "Tiddle is small, and stands under the drips on purpose, by the three barrels."};
static const Chapter gutters = {1, {0, GUTTER, "Make the drips play the tune"},
                                "Middle, high, low! Tiddle hums it over and over. The three barrels each go plink, and every plink is wrong.",
                                "Press A by a barrel to turn the gutter over it. Each one has four notes. Leave it when it matches what Tiddle hums. Tiddle will tell you how many are right."};
static const Chapter up = {1, {0, WATERSPOUT, "Go up the waterspout"},
                           "It worked! There's a twirly bit of sea hanging down as far as the ground, and it's listening.",
                           "It's in the middle of town. Hold your umbrella up. It isn't cold."};
static const Chapter light = {1, {0, HARBOR_LIGHT, "Go and look at the harbor light"},
                              "This is the bottom of the sea, or it would be if you were up. The town's lamps are twinkling a long way down. The harbor light's on a very tall rock.",
                              "Five jellyfish are floating by the rock. They're as bouncy as they look. Jump on the first one, and then the next."};
static const Chapter tell = {1, {0, NOUGHT, "Bring number six home"},
                             "The harbor light has FIVE POINTS. It's been guiding boats in for three hundred years. There haven't been any boats. It kept on anyway.",
                             "Come down the waterspout, and fly the teapot back to Nought's."};
static const Chapter done = {0, {0, -1, "Six stars over Brindlewick"},
                             "Six! Bilge has put a candle where the harbor light was. It isn't as good. It's doing its best.",
                             "The teapot will take you back to Drip End any time. Take an umbrella."};
// clang-format on
const Chapter *seaChapter(const Save *p) {
    unsigned k = p->wave;
    return !(k & ASKED_WAVE)      ? &ask
           : !(k & SAW_DRIP_END)  ? &fly
           : !(k & GOT_BROLLY)    ? &umbrella
           : !(k & HEARD_DRIPS)   ? &hum
           : !(k & RAIN_TUNE)     ? &gutters
           : !(k & SAW_HIGH_TIDE) ? &up
           : !(k & FOUND_SIXTH)   ? &light
           : !(k & SIXTH_UP)      ? &tell
                                  : &done;
}
const Task *seaTask(const Save *p, int quest) {
    bool here = p->area == DRIP_END || p->area == HIGH_TIDE;
    if (quest != Q_WAVE || completed(p, Q_WAVE))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!waveOpen(p))
        return here ? roadTo(p->area, STARLESS) : teapotTask(p, Q_TEAPOT);
    const Task *next = &seaChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const char *seaHint(const Game *g, int quest) {
    const Task *t = seaTask(&g->p, quest);
    const Chapter *c = seaChapter(&g->p);
    if ((g->p.area == DRIP_END || g->p.area == HIGH_TIDE) && (!t || t->site != c->task.site))
        return g->p.area == DRIP_END ? "The teapot is parked at the south end. It'll take you back to Nought's." : "The waterspout goes down as well as up. It's at the south end.";
    return t && t->site == c->task.site ? c->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.wave |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_WAVE);
    return line;
}
const char *noughtWave(Game *g) {
    Save *p = &g->p;
    unsigned k = p->wave;
    if (!waveOpen(p) || g->isle.hid || g->teapot.rising)
        return NULL;
    if (!(k & ASKED_WAVE))
        return learn(g, ASKED_WAVE, GUEST_CALL, "Number five says number six went WEST a bit and UP a lot, and there was splashing. That'll be Drip End. Take the big spoon. Take a towel.");
    if (!(k & SAW_DRIP_END))
        return "The big spoon will ask you where to. Say Drip End. Don't park under anything. It's all under something, there.";
    if (!(k & FOUND_SIXTH))
        return "Is it still raining at Drip End? It isn't rain, mind. It's only the sea, being careless.";
    if (!(k & SIXTH_UP)) {
        gainExperience(p, 130);
        g->sea.rising = RISING_TICKS;
        return learn(g, SIXTH_UP, BELL, "The HARBOR LIGHT! All that time, and never a day off! Up you go, and put your feet up. SIX! You keep that umbrella. It suits you.");
    }
    return NULL;
}
static const char *dabble(Game *g) {
    static const char *const words[] = {"I've mended nine hundred umbrellas. It's the same nine. They like the company.",
                                        "One morning we woke up and it was up there. Nobody had the heart to say anything. It looked so pleased with itself.",
                                        "You want to watch that big fish on the plug. It isn't bad. It's got hiccups, and you'd be cross too."};
    g->sound = CHIME;
    if (!(g->p.wave & GOT_BROLLY))
        return learn(g, GOT_BROLLY, TRUE_NOTE, "You've come out without an UMBRELLA? Here. Yellow. It's my best. It goes up, and it stays up, and so do you, a bit. I'm Dabble.");
    return TURN(words);
}
static int notesRight(const Game *g) {
    int n = 0;
    for (int i = 0; i < GUTTERS; i++)
        n += g->sea.gutter[i] == rainNotes[i];
    return n;
}
static const char *tiddle(Game *g) {
    static const char *const right[] = {"None of them are right yet. It goes MIDDLE, HIGH, LOW. Plink, PLINK, plonk. You've got to look at the notes painted on the gutters.",
                                        "ONE of them's right! I won't say which. It goes middle, high, low.", "TWO! Ooh, it's nearly it! Middle, HIGH, low!"};
    Save *p = &g->p;
    g->sound = CHIME;
    if (!(p->wave & GOT_BROLLY))
        return "You haven't got an umbrella! I haven't either, but that's on PURPOSE. Dabble's got lots. I'm Tiddle.";
    if (!(p->wave & HEARD_DRIPS))
        return learn(g, HEARD_DRIPS, GUEST_CALL, "The spout only comes down for its favorite tune. It goes middle, HIGH, low. The barrels used to play it, but somebody's knocked the gutters. It was me.");
    if (!(p->wave & RAIN_TUNE))
        return right[(int)clamp(notesRight(g), 0, GUTTERS - 1)];
    static const char *const after[] = {"I've never seen a sea the other way up. Do the boats fall OFF?", "I stood under the biggest drip and it went right down my neck. Nine out of ten."};
    return TURN(after);
}
static const char *turnGutter(Game *g, int i) {
    static const char *const note_[GUTTER_WAYS] = {"lowest", "low", "middle", "high"};
    static const int sound[GUTTER_WAYS] = {TONE_LOW, TONE_LOW, CHIME, TONE_HIGH};
    SeaTrip *s = &g->sea;
    if (!(g->p.wave & HEARD_DRIPS)) {
        g->sound = UI;
        return "A barrel, with a gutter over it. Plink. There's a small wet person nearby who looks as if they know all about it.";
    }
    if (g->p.wave & RAIN_TUNE) {
        g->sound = sound[rainNotes[i]];
        return NULL;
    }
    s->gutter[i] = (s->gutter[i] + 1) % GUTTER_WAYS;
    s->tries++;
    g->sound = sound[s->gutter[i]];
    if (notesRight(g) == GUTTERS) {
        s->drip = TUNE_TICKS;
        gainExperience(&g->p, 40);
        learn(g, RAIN_TUNE, TRUE_NOTE, NULL);
        note(g, "Middle, high, low!   /   Here comes the waterspout");
        return NULL;
    }
    char line[64];
    snprintf(line, sizeof line, "Plink!   /   That's the %s note", note_[s->gutter[i]]);
    note(g, line);
    return NULL;
}
static const char *mrsSpout(Game *g) {
    static const char *const words[] = {"It's soup of the day. It's the same soup, but it's a different day.", "Lids on! There's nothing worse than a drip in your soup. Well. There's nothing BETTER, but it's thin."};
    Save *p = &g->p;
    g->sound = CHIME;
    if (p->wave & SAW_PLUG && !plugSettled(p) && !(p->wave & HAS_SOUP))
        return learn(g, HAS_SOUP, CHIME, "Hiccups? For three hundred YEARS? The poor lamb. Here. A big mug, with a lid on. Take it to the sign by the gold line, and stand well back.");
    if (p->wave & HAS_SOUP)
        return "Off you go, while it's hot. Nobody can be cross with a mug in their hands. They've nowhere to put the cross.";
    return TURN(words);
}
static const char *bilge(Game *g) {
    static const char *const before[] = {"Bilge. Harbor master. That's my harbor, up there. No ships today. There haven't been any for a while. It's the being ready that counts.",
                                         "See the light? It has never gone out. Not once. I don't know who fills it. I've always been a bit shy of asking."};
    static const char *const after[] = {"So THAT'S who it was. I've put a candle up. I went and told it that it's doing very well.",
                                        "It told me it didn't like to stop, in case somebody was coming. Three hundred years! It was quite right. Somebody was.", "It waved, on its way past. I saluted. I had something in my eye. It was the sea."};
    g->sound = UI;
    return g->p.wave & FOUND_SIXTH ? TURN(after) : TURN(before);
}
static const char *light_(Game *g) {
    if (g->p.wave & FOUND_SIXTH) {
        g->sound = UI;
        return "A candle, in a jam jar. It's a bit wobbly. It's trying ever so hard.";
    }
    g->sound = UI;
    return "It's a very tall rock, and the light's right at the top. It's got five points. The jellyfish are bouncy. If you keep bouncing, you'll go higher every time.";
}

// ---- The Plug. He's sitting on the only way that the sea could ever get back down
static void settle(Game *g, unsigned how, const char *said) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = SEA_FOES; n < SEA_END; n++)
        if (g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    p->wave = (p->wave | SAW_PLUG | how) & ~(unsigned)HAS_SOUP;
    bookmark(g, LEAF_PLUG);
    gainExperience(p, 90);
    p->gold = p->gold > 9939 ? 9999 : p->gold + 60;
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", said);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
bool seaFoe(int n) {
    return n >= SEA_FOES && n < SEA_END;
}
void wakeSea(Game *g) {
    memset(g->sea.kelp, 0, sizeof g->sea.kelp);
    for (int n = SEA_FOES; n < SEA_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != HIGH_TIDE || plugSettled(&g->p);
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int seaBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != PLUG)
        return amount;
    if (e->stun)
        return amount + amount / 2;
    if (e->state == RECOVER && e->wait) // All out of puff
        return amount;
    if (!g->notice)
        note(g, "Boing!   /   Wait till it's out of puff, or let some kelp go");
    return amount > 5 ? amount / 3 : 1;
}
void seaWon(Game *g, int n) {
    g->enemy[n].drive = g->enemy[n].wave = 0;
    if (encounters[n].kind == PLUG) {
        settle(g, BEAT_PLUG, "Hic. All better");
        return;
    }
    bookmark(g, LEAF_SPLOT);
    gainExperience(&g->p, 4);
    g->save = 1;
    g->sound = CHIME;
    note(g, "Splot   /   It's only a puddle now");
}
void plugMood(Game *g, int n, float d) { // A bounce, three bubbles, and then a very big hiccup
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = turn == 2 && d < 8;
    e->move = turn == 1 ? BLOTS : 0;
}
static const char *letKelpGo(Game *g, int i) {
    if (g->sea.kelp[i])
        return NULL;
    g->sea.kelp[i] = SHEET_DOWN;
    g->sound = WHIRL;
    bool caught = false;
    Enemy *e = g->enemy + PLUG_FOE;
    if (hostile(g, PLUG_FOE) && dist(e->x - kelpBeds[i].x, e->z - kelpBeds[i].z) < KELP_REACH) {
        e->stun = SNAGGED;
        e->wind = e->drive = e->wave = e->pulse = 0;
        e->state = RECOVER;
        caught = true;
    }
    note(g, caught ? "All tangled up!   /   Now!" : "Whoosh, up it goes   /   Wait till it's close");
    return NULL;
}
static const char *tideSign(Game *g) {
    Save *p = &g->p;
    if (plugSettled(p)) {
        g->sound = UI;
        return "It used to say DANGER. Somebody's painted over it. BEWARE OF BEING HUGGED.";
    }
    if (p->wave & HAS_SOUP) {
        settle(g, FED_PLUG, "The hiccups have stopped");
        return "You slide the mug across. It goes down in one. Everything's very quiet. Nobody hiccups. 'OH,' says the Plug. 'Oh, that's NICE.' It cries a bit. It's all sea.";
    }
    p->wave |= SAW_PLUG;
    bookmark(g, LEAF_PLUG);
    g->save = 1;
    g->sound = TONE_LOW;
    return "DANGER past the gold line. A very big fish with hiccups is sitting on the plug. You never need to go in. Something hot might help. Ask Mrs. Spout.";
}

// ---- Where to?
int potPlaces(const Save *p, int *area) { // Everywhere the teapot can go from here
    int n = 0;
    if (p->area != TEAPOT_ROOM)
        area[n++] = STARLESS;
    if (p->area != HALFWAY && p->teapot & ABOARD_POT)
        area[n++] = HALFWAY;
    if (p->area != DRIP_END && p->wave & ASKED_WAVE)
        area[n++] = DRIP_END;
    if (p->area != DAWDLE && p->playtime & ASKED_BELL)
        area[n++] = DAWDLE;
    if (p->area != TOPSY && p->topsy & ASKED_TOPSY)
        area[n++] = TOPSY;
    if (p->area != UM && p->um & ASKED_UM)
        area[n++] = UM;
    return n;
}
const char *potPlaceName(int area) {
    return area == STARLESS ? "Nought's isle" : places[area].name;
}
int potToward(int site, int goal) {
    if (site != SEA_POT && site != HALF_POT && site != POT_WHEEL && site != PLAY_POT && site != TOPSY_POT && site != UM_POT)
        return -1;
    goal = goal == HIGH_TIDE ? DRIP_END : goal == LONG_HALLWAY ? DAWDLE : goal == TOPSIDE ? TOPSY : goal == BACK_CUPBOARD ? UM : goal == DARK_BIT ? STARLESS : goal;
    return (goal == HALFWAY || goal == DRIP_END || goal == DAWDLE || goal == TOPSY || goal == UM) && goal != sites[site].area ? goal : site == POT_WHEEL ? HALFWAY : STARLESS;
}
void openPotChoice(Game *g) {
    int area[POT_PLACES], n = potPlaces(&g->p, area);
    if (n == 1) {
        takeSpoon(g, area[0]);
        return;
    }
    g->page = POT_CHOICE;
    g->row = 0;
    int spoon = g->p.area == TEAPOT_ROOM ? POT_WHEEL : g->p.area == HALFWAY ? HALF_POT : g->p.area == DAWDLE ? PLAY_POT : g->p.area == TOPSY ? TOPSY_POT : g->p.area == UM ? UM_POT : SEA_POT;
    int goal = g->p.followArea ? g->p.followArea - 1 : g->p.tracked == Q_WAVE && !completed(&g->p, Q_WAVE) ? sites[seaChapter(&g->p)->task.site].area : g->p.tracked == Q_PLAY && !completed(&g->p, Q_PLAY) ? sites[playChapter(&g->p)->task.site].area : g->p.tracked == Q_TOPSY && !completed(&g->p, Q_TOPSY) ? sites[topsyChapter(&g->p)->task.site].area : g->p.tracked == Q_UM && !completed(&g->p, Q_UM) ? sites[umChapter(&g->p)->task.site].area : g->p.tracked == Q_SKYFUL && !completed(&g->p, Q_SKYFUL) ? sites[skyfulChapter(&g->p)->task.site].area : -1;
    for (int i = 0; i < n; i++) // Already on the way to whatever you're following
        if (goal >= 0 && potToward(spoon, goal) == area[i])
            g->row = i;
    g->sound = UI;
}
void potChoiceInput(Game *g, unsigned hit) {
    int area[POT_PLACES], n = potPlaces(&g->p, area);
    if (hit & (UP | DOWN)) {
        g->row = (g->row + (hit & DOWN ? 1 : n - 1)) % n;
        g->sound = UI;
    }
    if (hit & A)
        takeSpoon(g, area[g->row % n]);
    else if (hit & (B | START | SELECT))
        g->page = PLAY, g->sound = UI;
}

const char *seaVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= GUTTER && site < GUTTER + GUTTERS)
        return turnGutter(g, site - GUTTER);
    if (site >= KELP_BED && site < KELP_BED + KELP_BEDS)
        return letKelpGo(g, site - KELP_BED);
    switch (site) {
    case SEA_POT:
        openPotChoice(g);
        return NULL;
    case DABBLE:
        return dabble(g);
    case TIDDLE:
        return tiddle(g);
    case MRS_SPOUT:
        return mrsSpout(g);
    case BILGE:
        return bilge(g);
    case WATERSPOUT:
        enter(g, HIGH_TIDE, 0, -19.4f);
        g->p.yaw = g->face = 0;
        if (!(p->wave & SAW_HIGH_TIDE))
            learn(g, SAW_HIGH_TIDE, TRUE_NOTE, NULL), note(g, "Up you go!   /   It's quite dry, for a sea");
        wakeSea(g);
        g->sound = WHIRL;
        return NULL;
    case SPOUT_DOWN:
        enter(g, DRIP_END, 0, 3.4f);
        g->p.yaw = g->face = PI;
        g->sound = WHIRL;
        return NULL;
    case HARBOR_LIGHT:
        return light_(g);
    case TIDE_SIGN:
        return tideSign(g);
    case SEA_BOAT: {
        static const char *const words[] = {"A rowing boat, having a rest. It's got its oars folded. There's a note on it. 'BACK WHEN IT'S THE RIGHT WAY UP.'",
                                            "You sit in the boat. It doesn't go anywhere. It's very good at it."};
        g->sound = RUSTLE;
        return TURN(words);
    }
    case PLUG_FRIEND: {
        static const char *const words[] = {"'I can't move,' says the Plug. 'It'd all fall down again. Somebody would get wet.' It thinks. 'I like it here. People COME now.'",
                                            "The Plug takes a big breath in, very carefully, and lets it out. No hiccup. It looks round to see if you saw."};
        g->sound = CHIME;
        return TURN(words);
    }
    case PLUG_CHEST: {
        Save next = *p;
        if (p->wave & PLUG_HOARD)
            return g->sound = UI, "It's empty, apart from a very small crab. 'Occupied,' says the crab.";
        if (!changeStock(&next, SKY_GLASS, 2))
            return g->sound = UI, "There's something shiny in it, but your bag is full. It'll keep.";
        next.wave |= PLUG_HOARD;
        next.gold = next.gold > 9954 ? 9999 : next.gold + 45;
        *p = next;
        g->save = 1;
        g->sound = CHIME;
        return "It's everything that anybody ever dropped down a plughole. 45 coins, two bits of sky glass, and eleven odd earrings.";
    }
    }
    return NULL;
}
void seaTick(Game *g) {
    SeaTrip *s = &g->sea;
    Save *p = &g->p;
    s->drip -= s->drip > 0;
    s->rising -= s->rising > 0 && g->page == PLAY;
    if (g->page != PLAY || p->area != HIGH_TIDE)
        return;
    for (int i = 0; i < KELP_BEDS; i++)
        s->kelp[i] -= s->kelp[i] > 0;
    s->bounce = g->y > .02f ? s->bounce : 0;
    for (int i = 0; i < JELLIES; i++) // Boing. Every one is a bit higher than the last
        if (g->vy < 0 && g->y > .02f && g->y < 1 && dist(p->x - jellies[i].x, p->z - jellies[i].z) < 1.2f) {
            g->vy = 7.4f + 1.1f * s->bounce;
            s->bounce += s->bounce < 3;
            g->sound = s->bounce < 3 ? TONE_LOW : TONE_HIGH;
        }
    if (!(p->wave & FOUND_SIXTH) && g->y > 2.3f && dist(p->x - 12.6f, p->z + 16.6f) < 2.6f) {
        gainExperience(p, 60);
        learn(g, FOUND_SIXTH, TRUE_NOTE, NULL);
        note(g, "It's a STAR!   /   'Oh! Is it home time?'");
    }
}
