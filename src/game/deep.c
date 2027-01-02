#include "fieldcraft.h"
#include "fieldmagic.h"
#include "roster.h"
#include "earnings.h"

bool validDeep(const Save *p) {
    static const unsigned after[][2] = {
        {DEEP_BITS & ~ENTERED_DEEP, ENTERED_DEEP},
        {MET_TUCK | READ_LETTERS, MET_NOD},
        {HUNG_PANS, MET_TUCK},
        {KNOWS_GLOW, HUNG_PANS},
        {LIT_LAKE | NICHE_FIND, KNOWS_GLOW},
        {ENTERED_PILLOW, LIT_LAKE | READ_LETTERS},
        {MET_EIDER, ENTERED_PILLOW},
        {SANG_LOW, MET_EIDER},
        {TOLD_NOD | SAW_SEA, SANG_LOW},
        {ENTERED_UNLIT, READ_UNLIT},
        {SAW_DIMLING | SAW_SNUFFER | SAW_BIG_DIM | LANTERN_HOARD | BLANKET_HOARD | READ_CHALK, ENTERED_UNLIT},
        {BEAT_DIMLING, SAW_DIMLING},
        {BEAT_SNUFFER, SAW_SNUFFER},
        {BEAT_BIG_DIM, SAW_BIG_DIM},
        {SPARE_LIGHT, BEAT_BIG_DIM},
    };
    unsigned k = p->deep;
    if (k & ~(unsigned)DEEP_BITS)
        return false;
    bool there = p->area >= UNDERDEEP && p->area <= UNLIT_ROOMS;
    if (!k)
        return !there && (p->tracked != Q_DEEP || hasLead(p, Q_DEEP));
    if (!(p->ember & PULLED_SPLINTER))
        return false; // It was much too sore to go past.
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    return p->area == UNLIT_ROOMS ? (k & ENTERED_UNLIT) != 0 : p->area != PILLOW || (k & ENTERED_PILLOW);
}
bool deepOpen(const Save *p, int site) {
    switch (site) {
    case SMALL_DIM:
        return p->deep & BEAT_BIG_DIM;
    case SEA_CRACK:
        return p->deep & SANG_LOW;
    case LOW_SEAT:
        return p->deep & MET_EIDER;
    default:
        return true;
    }
}
static const struct {
    unsigned done;
    Chapter page;
} walk[] = {
    {ENTERED_DEEP,
     {1,
      {0, DEEP_LID, "Knock on the round lid"},
      "Shale hears pans, and somebody singing very low. There's a whole country down there, being quiet.",
      "The lid is near the lift in the Listening Mine, on the right. Knock softly."}},
    {MET_NOD,
     {1,
      {0, NOD, "Whisper hello to Nod"},
      "Everybody down here whispers. It isn't rude. Somebody very large is asleep next door.",
      "Nod is just inside the door, holding a pair of slippers."}},
    {MET_TUCK,
     {1,
      {0, TUCK, "Find out who has the pans"},
      "The sleeper's about to turn over. It does that once in a hundred years. Everything has to be put away first.",
      "Tuck is by the pan shelf, on the right as you come in."}},
    {HUNG_PANS,
     {1,
      {0, PAN_SHELF, "Put the pans away quietly"},
      "A small pan sits in a big one. A big one on a small one goes CLANG.",
      "Press A at the pan shelf. They all belong on the right-hand hook."}},
    {KNOWS_GLOW,
     {1,
      {0, TUCK, "Tell Tuck about the pans"},
      "Not one clang! Tuck says that's worth a secret.",
      "Tuck is by the pan shelf."}},
    {LIT_LAKE,
     {1,
      {0, LAKE_STONE, "Wake the dark lake"},
      "I know Glow! The lake used to shine all by itself, till the palace took the light. It's only dozing.",
      "Press A at the near side of the lake. Each crystal nudges the ones it's joined to."}},
    {READ_LETTERS,
     {1,
      {0, LETTER_RACK, "Read the letters"},
      "The whole town came out to look, in slippers. Nod went very quiet and pointed at the letter rack.",
      "The letters are on the left-hand wall, past the lake."}},
    {MET_EIDER,
     {1,
      {0, EIDER, "Find whoever is singing"},
      "Forty-one letters, all asking the palace to please stop. Nobody ever wrote back.",
      "The curtain at the north end of Hushwater leads to the Pillow. Eider is in there."}},
    {SANG_LOW,
     {1,
      {0, LOW_SEAT, "Help sing the low song"},
      "Eider has had the night shift for a very long time. Tonight it's turning over, and that takes two voices.",
      "Sit by the sleeper. Hold A while it breathes out, and let go while it breathes in."}},
    {TOLD_NOD,
     {1,
      {0, NOD, "Tell Nod that it slept"},
      "It opened one eye, looked at me and went back to sleep. The whole mountain moved over, very gently.",
      "Nod is at the south end of Hushwater, by the way out."}}};
static const Chapter finished = {
    0,
    {0, -1, "The sleeper   /   Turned over"},
    "Letter forty-two is in my pocket. Nod says don't post it, because they come back. Somebody has to carry it.",
    "The lake's awake and everybody's pleased, quietly. There's a new crack in the Pillow that smells of the sea."};
static const Chapter inQuillsHand = {
    0,
    {0, -1, "The sleeper   /   Turned over"},
    "I put letter forty-two in Quill's hand. They read it out loud. This one never got a stamp.",
    "Nod lives by the way out of Hushwater. The letter rack is past the lake."};
const Chapter *deepChapter(const Save *p) {
    for (int i = 0; i < COUNT(walk); i++)
        if (!(p->deep & walk[i].done))
            return &walk[i].page;
    return p->city & GAVE_LETTER ? &inQuillsHand : &finished;
}
const Task *deepTask(const Save *p, int quest) {
    static const Task back = {0, UNLIT_OUT, "Back to Hushwater"};
    static const Task curtain = {0, PILLOW_DOOR, "Through the quiet curtain"};
    static const Task leave = {0, PILLOW_OUT, "Back through the curtain"};
    static const Task up = {0, DEEP_UP, "Up to the Listening Mine"};
    static const Task lift = {0, MINE_LIFT, "Down the lift"};
    static const Task away = {0, WORKINGS_OUT, "Back to Emberfall"};
    const Task *next = &deepChapter(p)->task;
    bool mine = quest == Q_DEEP && !completed(p, Q_DEEP);
    int to = mine ? sites[next->site].area : -1;
    if (p->area == UNLIT_ROOMS)
        return &back;
    if (p->area == PILLOW)
        return to == PILLOW ? next : &leave;
    if (p->area == UNDERDEEP)
        return to == UNDERDEEP ? next : to == PILLOW ? &curtain : &up;
    if (!mine)
        return NULL;
    // Somebody on the way who has never pulled the splinter goes there first.
    if (!(p->ember & PULLED_SPLINTER))
        return emberTask(p, Q_EMBER);
    if (p->area == LISTENING_MINE)
        return to == LISTENING_MINE ? next : roadTo(LISTENING_MINE, UNDERDEEP);
    if (p->area == EMBERFALL)
        return &lift;
    if (p->area == OLD_WORKINGS)
        return &away;
    return outside(p->area) ? roadTo(p->area, LISTENING_MINE) : NULL;
}
const char *deepHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == UNLIT_ROOMS) {
        if ((p->watchfire & BELL_KEPT) && (p->deep & KNOWS_GLOW) && inDanger(p) && !g->fight.glow)
            return "Face a dim crystal. Use Glow (L1 + Y) to wake it with the Last Bell. "
                   "Shadows are solid in light. Leave to the south.";
        return p->deep & BEAT_BIG_DIM
                   ? "It has its own lamp now. The way out is at the south end."
                   : "Shadows are only solid in the light. Use Glow, or walk up to a crystal and stay close to it. Going home is allowed.";
    }
    int site = deepTask(p, quest)->site;
    return site == DEEP_UP       ? "The way up is at the south end of Hushwater, behind Nod."
           : site == PILLOW_OUT  ? "The curtain is at the south end of the Pillow."
           : site == PILLOW_DOOR ? "The curtain is at the north end of Hushwater, past the lake."
           : site == MINE_LIFT   ? "The lift is in the northeast corner of Emberfall, past the forge."
           : site == WORKINGS_OUT ? "The way out is at the south end, by the lamp."
           : p->ember & PULLED_SPLINTER ? deepChapter(p)->hint
                                        : emberHint(g, Q_EMBER);
}
static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.deep |= fact;
    g->sound = sound;
    leadQuest(g, Q_DEEP);
    g->save = 1;
    return line;
}
static void sayAt(Game *g, int site, const char *line) {
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}

void panShelf(Game *g, Cmd c) {
    PanPanel *t = &g->pans;
    const PanBoard *b = panBoards + t->round;
    unsigned h = c.hit;
    if (t->clang)
        --t->clang;
    if (t->wait) {
        if (--t->wait)
            return;
        if (t->round + 1 < PAN_BOARDS) {
            *t = (PanPanel){.round = t->round + 1, .state = panBoards[t->round + 1].start};
            return;
        }
        sayAt(g, PAN_SHELF,
              learn(g, HUNG_PANS, TRUE_NOTE,
                    "The last pan goes in with a sound like a cat sitting down. All over Hushwater, people breathe out."));
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        *t = (PanPanel){.round = t->round, .state = b->start, .hook = t->hook, .help = t->help};
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->hook = (t->hook + PAN_HOOKS + (h & RIGHT ? 1 : -1)) % PAN_HOOKS;
        g->sound = UI;
    } else if (h & A) {
        if (!t->holding) {
            int pan = topPan(b, t->state, t->hook);
            if (pan < 0)
                return;
            t->holding = pan + 1;
            t->from = t->hook;
            g->sound = WOOD_HIGH;
            return;
        }
        if (t->hook == t->from) { // Changed your mind
            t->holding = 0;
            g->sound = WOOD_LOW;
            return;
        }
        int next = panMove(b, t->state, t->from, t->hook);
        if (next < 0) { // Caught just in time. Nobody heard a thing.
            t->clang = 80;
            g->sound = RUSTLE;
            return;
        }
        t->state = next;
        t->holding = 0;
        g->sound = WOOD_LOW;
        if (++t->moves >= 18 && !g->opt.mode)
            t->help = true;
        int from, to;
        if (!panHint(b, next, &from, &to)) {
            t->wait = 80;
            g->sound = TRUE_NOTE;
        }
    }
}
void wakeLake(Game *g, Cmd c) {
    LakePanel *t = &g->lake;
    const LakeBoard *b = lakeBoards + t->round;
    unsigned h = c.hit;
    if (t->wait) {
        if (--t->wait)
            return;
        if (t->round + 1 < LAKE_BOARDS) {
            *t = (LakePanel){.round = t->round + 1, .state = lakeBoards[t->round + 1].start};
            return;
        }
        sayAt(g, LAKE_STONE,
              learn(g, LIT_LAKE, DEEP_BELL,
                    "One, then ten, then all of them! The lake lights up blue to the very bottom. Something small and shiny swims by and looks at you."));
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        t->state = b->start;
        t->touches = 0;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->at = (t->at + b->crystals + (h & RIGHT ? 1 : -1)) % b->crystals;
        g->sound = UI;
    } else if (h & A) {
        t->state = lakeTouch(b, t->state, t->at);
        g->sound = CHIME;
        if (++t->touches >= 10 && !g->opt.mode)
            t->help = true;
        if (lakeAwake(b, t->state)) {
            t->wait = 80;
            g->sound = TRUE_NOTE;
        }
    }
}
bool sleeperOut(const SongPanel *t) {
    return t->clock < LONG_OUT;
}
int humNeeded(const SongPanel *t) {
    return t->tries >= 2 ? HUM_HELPED : HUM_NEED;
}
void lowSong(Game *g, Cmd c) {
    // The same tune that is in the broken shell, a long way down.
    static const int tune[LOW_LINES] = {TONE_LOW, TONE_HIGH, TONE_TOP, TONE_HIGH, TONE_LOW};
    SongPanel *t = &g->song;
    bool out = sleeperOut(t);
    t->out += clamp((out ? 1 : 0) - t->out, -.015f, .015f);
    float open = t->done ? clamp((t->done > 130 ? 260 - t->done : t->done) / 90.f, 0, 1) : 0;
    t->eye += clamp(open - t->eye, -.02f, .02f);
    if (t->missed)
        --t->missed;
    if (t->done) {
        t->humming = false;
        if (--t->done)
            return;
        t->eye = 0;
        sayAt(g, LOW_SEAT,
              learn(g, SANG_LOW, DEEP_BELL,
                    "It's turned over. One gold eye opened, as big as a barn door, and looked at you kindly. Then it shut. Somewhere, a new valley started."));
        return;
    }
    if (c.hit & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    t->humming = (c.held & A) && out;
    if (t->humming) {
        if (t->hum % 30 == 0)
            g->sound = tune[t->line];
        ++t->hum;
    }
    // Gently, the breath waits until you've finished.
    if (g->opt.mode || !out || t->hum >= humNeeded(t) || t->clock < LONG_OUT / 2)
        ++t->clock;
    if (t->clock == LONG_OUT) {
        if (t->hum >= humNeeded(t)) {
            t->tries = 0;
            if (++t->line == LOW_LINES)
                t->done = 260;
        } else {
            ++t->tries;
            t->missed = 90;
        }
        t->hum = 0;
    }
    if (t->clock >= LONG_OUT + LONG_IN)
        t->clock = 0;
}

static const char *askNod(Game *g) {
    Save *p = &g->p;
    unsigned k = p->deep;
    if (!(k & MET_NOD))
        return learn(g, MET_NOD, RUSTLE,
                     "Shh! Hello! I'm Nod. Boots off, slippers on. It's going to turn over tonight, and the pans are everywhere. Could you help Tuck? Quietly?");
    if (!(k & HUNG_PANS))
        return "Tuck's on the right, with the pans. If one goes clang we have to start the whole night again. No hurry. Well. A bit of hurry.";
    if (!(k & LIT_LAKE))
        return "No clangs! I was holding my own ears. See if Tuck will show you the thing with the hands. It's a good thing.";
    if (!(k & READ_LETTERS))
        return "I've never seen it lit. I'm sixty-four. Gran said it was blue. The letters are on the wall over there. I think you should read them.";
    if (!(k & SANG_LOW))
        return "Eider's through the curtain. Go in on your toes. Eider hasn't had a whole night's sleep since before I was born.";
    if (!(k & TOLD_NOD)) {
        gainExperience(p, 100);
        p->deep |= TOLD_NOD;
        earnedOutfit(g, NIGHTCOAT);
        const char *gift = "It slept! Here, a nightcoat, a night light, and letter forty-two. Don't post it. They come back. Carry it, and put it in somebody's hand.";
        if (p->table & (unsigned)MET_GUEST << LAMP_SEAT)
            gift = "I took forty-one letters and a cushion to the square. And left your nightcoat and your night light here, right by the door. Both of them!";
        else if (p->city & GAVE_LETTER)
            gift = "Quill read it? Out loud? Oh. Wait till I tell Tuck. Here's your nightcoat and your night light. I kept them by the door.";
        else if (p->coast & ENTERED_COAST)
            gift = "You found letter forty-two on the rope? Good. By hand, mind. Here's your nightcoat and your night light. I can't tie everything to a rope.";
        return learn(g, TOLD_NOD, TRUE_NOTE, gift);
    }
    const char *lamp = lampWords(g, NOD);
    if (lamp)
        return lamp;
    const char *news = homeWords(p, NOD);
    if (news)
        return news;
    if (k & BEAT_BIG_DIM)
        return "I went and had a look at it, with its little lamp. All that time we were scared of it, and it was scared of the dark.";
    return p->sunrises & 1 ? "I shut a door yesterday. Just shut it. It went 'thud'. I stood there and enjoyed it for a good minute."
                           : "Eider's still asleep. We take turns to go and look, and then we tiptoe out and hug each other.";
}
static const char *askTuck(Game *g) {
    unsigned k = g->p.deep;
    if (!(k & MET_NOD))
        return "Shh! Nod does the hellos. Nod's by the door. Nod LIKES doing the hellos.";
    if (!(k & MET_TUCK))
        return learn(g, MET_TUCK, GUEST_CALL,
                     "I'm Tuck. I'm on pans. Small ones sit in big ones. If you put a big one on a small one it goes, well, I'm not allowed to do the noise.");
    if (!(k & HUNG_PANS))
        return "All of them on the right-hand hook. You can only carry the top one. I've got little arms, so I know.";
    if (!(k & KNOWS_GLOW))
        return learn(g, KNOWS_GLOW, TRUE_NOTE,
                     "Not ONE clang! Right, watch. Cup your hands. Think of a window with somebody home. See? You know Glow! L1 and Y. Now try it on the lake.");
    if (!(k & LIT_LAKE))
        return "They all hold hands under the water. Nudge one and it nudges its friends. Some of them nod off again. That's crystals for you.";
    if (k & SANG_LOW)
        return "Did it really look at you? What color? GOLD? I've lived next door my whole life and I've only ever seen the elbow.";
    return "There are newts in it! With lights on! They were in there the whole time, in the dark, being newts at nobody.";
}
static const char *askEider(Game *g) {
    unsigned k = g->p.deep;
    if (!(k & MET_EIDER))
        return learn(g, MET_EIDER, GUEST_CALL,
                     "Hm hmm. Oh! A visitor. I'm Eider. Hm hmm. I'd stop, but I'm on till morning. It's been a long morning coming. Do you know the low bit?");
    if (!(k & SANG_LOW))
        return "Sit by me. When it breathes out, hum. When it breathes in, don't. If you run short I'll carry it. That's what two people are for.";
    return g->p.histories ? "(Eider opens one eye.) You knew the tune already. Three notes up, and home. Ours came from a little dragon, too. My gran said it had cold feet. Zzz."
                          : "Zzz. Hm hmm. Zzz. (Eider is asleep standing up, smiling, with a cup of tea that has gone quite cold.)";
}
static void arrive(Game *g, int door, int dx, int dz) {
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    vaultArrival(g, door, dx, dz);
    wakeUnlit(g);
    g->pin = pin;
    g->pitch = .05f;
    note(g, places[g->p.area].name);
}
static const char *remember(Game *g, unsigned fact, const char *line) {
    if (!(g->p.deep & fact)) {
        g->p.deep |= fact;
        g->save = 1;
    }
    g->sound = TONE_LOW;
    return line;
}
const char *deepVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->deep;
    switch (site) {
    case DEEP_LID: {
        if (!(p->ember & PULLED_SPLINTER))
            return "A round lid in the floor, with a knitted cover on. A label says, 'Not today, please. It's sore. Knock softly when it's better.'";
        bool first = !(k & ENTERED_DEEP);
        p->deep |= ENTERED_DEEP;
        arrive(g, DEEP_UP, 0, 1);
        if (first) {
            leadQuest(g, Q_DEEP);
            g->save = 1;
            note(g, "Hushwater   /   Shh!");
        }
        return NULL;
    }
    case DARK_NICHE:
        if (!(k & KNOWS_GLOW))
            return "A dark crystal, as big as a cupboard, with something behind it. It isn't broken. It looks asleep.";
        if (!(k & NICHE_FIND))
            g->fight.glow = GLOW_TICKS;
        return takeHoard(g, &g->p.deep, NICHE_FIND, 20, SKY_GLASS, 1,
                     "You cup your hands. The crystal blinks, stretches and moves over! Behind it are 20 coins, some sky glass and half a biscuit.",
                     "The crystal glows a bit when it sees you. The half biscuit has gone. You decide not to ask.");
    case DEEP_UP:
        arrive(g, DEEP_LID, 0, 1);
        return NULL;
    case NOD:
        return askNod(g);
    case TUCK:
        return askTuck(g);
    case EIDER:
        return askEider(g);
    case PAN_SHELF:
        if (!(k & MET_TUCK))
            return "Pans, everywhere. Each has a little wool sock on its handle. Better ask before touching anything.";
        if (k & HUNG_PANS)
            return "All the pans, one inside the other. They look like they're asleep as well.";
        g->page = PAN_STACK;
        g->pans = (PanPanel){.state = panBoards[0].start};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case LAKE_STONE:
        if (k & LIT_LAKE)
            return "Blue, right down to the bottom. The newts have started a race. Nobody seems to know where it ends.";
        if (!(k & KNOWS_GLOW))
            return "The lake is as black as ink. There are shapes at the bottom, like a town with every lamp out.";
        g->page = LAKE_LIGHTS;
        g->lake = (LakePanel){.state = lakeBoards[0].start};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case LETTER_RACK:
        if ((p->table & RANG_HOME) && (k & READ_LETTERS))
            return p->table & SHARED_DAWN
                       ? "Four coats. Letter forty-two in a frame. 'I'm sorry. I'll bring the spring plans down myself. Quill.' In pencil below, 'Slippers, please.'"
                       : "Four coats. Letter forty-two in a frame. 'I'm sorry. Did all the light get home? Quill.' In pencil below, 'Yes. You should see the lake.'";
        if (!(k & MET_NOD))
            return "A rack of letters, tied in blue wool. It seems polite to say hello to somebody first.";
        if (k & READ_LETTERS)
            return "'Dear Palace, please could you stop, it hurts it.' Forty-one times, in forty-one sorts of handwriting. One has a drawing of a sad hill.";
        return learn(g, READ_LETTERS, TONE_LOW,
                     "'Dear Palace. Please could you stop. It hurts it.' Forty-one letters, all sent back. Each has the same stamp on it. HE WILL SEND WORD.");
    case SEVEN_STEPS:
        return remember(g, READ_STEPS,
                        "Seven doorsteps in a row, from seven streets. 'Each time they took the light, it rolled, and we moved. Nobody hurt. But that was Gran's kitchen.'");
    case WARM_BED:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "The guest bed. You only meant to try the pillow. Somebody has put a blanket on you and gone away. Health, stamina and mana restored.";
    case PILLOW_DOOR:
        if ((k & (LIT_LAKE | READ_LETTERS)) != (LIT_LAKE | READ_LETTERS))
            return "A thick blue curtain, three blankets deep. Behind it, somebody is humming. Nod shakes a finger at you. 'Not yet. Nearly.'";
        p->deep |= ENTERED_PILLOW;
        g->save |= !(k & ENTERED_PILLOW);
        arrive(g, PILLOW_OUT, 0, 1);
        return NULL;
    case PILLOW_OUT:
        arrive(g, PILLOW_DOOR, 0, -1);
        return NULL;
    case LOW_SEAT:
        if (k & SANG_LOW)
            return "In. Out. You hum the low bit, just because. Something as big as a hill hums it back, very nearly in tune.";
        g->page = LOW_SONG;
        g->song = (SongPanel){.clock = LONG_OUT};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case SEA_CRACK:
        if (!(k & SAW_SEA))
            return remember(g, SAW_SEA,
                            "When it rolled, it left a gap. Far up there's daylight, and a gull. It smells of salt. A long way off, something glitters like broken glass.");
        return coastVisit(g, SEA_CRACK);
    case UNLIT_GATE:
        if (!(k & READ_UNLIT)) {
            p->deep |= READ_UNLIT;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER, in very small letters. The palace took the light from in here, and the dark stayed. You never need to go in. The lamp by the door is safe.";
        }
        p->deep |= ENTERED_UNLIT;
        g->save |= !(k & ENTERED_UNLIT);
        arrive(g, UNLIT_OUT, 0, 1);
        note(g, "The Unlit Rooms   /   Danger past the gold line");
        return NULL;
    case UNLIT_OUT:
        arrive(g, UNLIT_GATE, -1, 0);
        return NULL;
    case UNLIT_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A small lamp with a big blanket round it. Somebody comes every day to say goodnight to it. Health, stamina and mana restored.";
    case UNLIT_WALL:
        return remember(g, READ_CHALK,
                        "Chalk, in a child's writing. 'The dark in here is not bad. It is lost. If you shout at it, it gets bigger. I tried being nice, but I had to go for tea.'");
    case LANTERN_CHEST:
        return takeHoard(g, &g->p.deep, LANTERN_HOARD, 30, SKY_GLASS, 2,
                     "A lantern box, and all the lanterns are gone. 30 coins, two bits of sky glass and a note. 'Took the lamps up to the new house. Left the dark.'",
                     "An empty lantern box. It's a little less dark round here than it was.");
    case BLANKET_CHEST:
        return takeHoard(g, &g->p.deep, BLANKET_HOARD, 40, NECTAR, 1,
                     "Blankets, folded very small. In the last one are 40 coins, a bottle of cordial and a sock somebody must have been looking for since spring.",
                     "Blankets, folded very small. You fold them again. Not as well.");
    case SMALL_DIM:
        if (k & SPARE_LIGHT)
            return "It's no bigger than a cushion now. It moves over so you can have some of the lamp as well.";
        p->deep |= SPARE_LIGHT;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "It hiccups, and out comes a light it had been saving. For you! Your Glow lasts half as long again.";
    default:
        return NULL;
    }
}

// The unlit rooms. What lives in there is mostly the want of a lamp.
bool deepFoe(int n) {
    return n >= DEEP_FOES && n < DEEP_END;
}
bool decoy(int n) {
    return n >= SHADE_FOES && n < SHADE_FOES + 2;
}
void wakeUnlit(Game *g) {
    for (int n = DEEP_FOES; n < DEEP_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != UNLIT_ROOMS || n >= SHADE_FOES || (n == BIG_DIM_FOE && (g->p.deep & BEAT_BIG_DIM));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
    memset(g->waker, 0, sizeof g->waker);
}
bool inLight(const Game *g, float x, float z) {
    const Save *p = &g->p;
    if (g->magic.shaft && dist(x - g->magic.sx, z - g->magic.sz) <= 3 &&
        clear(p->area, g->magic.sx, g->magic.sz, x, z))
        return true;
    if (g->fight.glow && dist(x - p->x, z - p->z) < GLOW_REACH)
        return true;
    for (int i = 0; p->area == UNLIT_ROOMS && i < WAKERS; i++)
        if (g->waker[i] > 0 && dist(x - wakers[i].x, z - wakers[i].z) < WAKER_REACH)
            return true;
    for (int i = 0; p->area == BAD_WINTER && i < STOVES; i++)
        if ((g->stovesLit >> i & 1) && dist(x - stoves[i].x, z - stoves[i].z) < WAKER_REACH)
            return true;
    return false;
}
static bool knowsGlow(const Save *p) {
    return p->deep & KNOWS_GLOW;
}
// Held shield and Y. While there is a wave to jump, or the light is already on,
// Y is only ever a jump.
bool glowAvailable(const Game *g) {
    const Save *p = &g->p;
    if (!knowsGlow(p) || !p->weapon || p->riding || g->y || g->fight.glow ||
        g->attack || g->dodge || g->parade.active)
        return false;
    bool dark = p->area >= LISTENING_MINE && p->area <= UNLIT_ROOMS;
    bool lens = canReflect(g);
    if (!dark && !lens && !((p->school & PAN_LESSON) && outside(p->area)) &&
        ((!outside(p->area) && p->area != VAULT && !signedDanger(p->area)) || !foesNear(g, GLOW_REACH + 2)) &&
        propNear(g, ASKS_GLOW, GLOW_REACH) < 0)
        return false;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        if (hostile(g, n) && g->enemy[n].pulse && (g->enemy[n].wind || g->enemy[n].wave) &&
            dist(g->enemy[n].x - p->x, g->enemy[n].z - p->z) < 9)
            return false;
    }
    return true;
}
bool askGlow(Game *g, Cmd *c) {
    if (!(c->held & L) || !(c->hit & Y) || !glowAvailable(g))
        return false;
    c->hit &= ~Y;
    int area = g->p.area;
    bool dark = area >= LISTENING_MINE && area <= UNLIT_ROOMS;
    if (canReflect(g) || (dark && !signedDanger(area))) { // No staff needed in town.
        if (g->mana < GLOW_COST)
            note(g, "Glow needs 16 mana");
        else {
            g->mana -= GLOW_COST;
            glowSpell(g);
        }
        return true;
    }
    g->fight.askGlow = true;
    return true;
}
// Ring one glimmering crystal in the camera's direction. The weapon
// can turn to follow a dimling as the spell winds up. Keep the aim the
// player chose. The last step belongs to the crystal's own base.
static bool carryLight(Game *g) {
    const Save *p = &g->p;
    if (p->area != UNLIT_ROOMS || !(p->watchfire & BELL_KEPT) || !inDanger(p))
        return false;
    float x = sinf(p->yaw), z = cosf(p->yaw), best = 0;
    int lit = -1;
    for (int i = 0; i < WAKERS; i++) {
        if (g->waker[i]) // No topping up and no waking it during a nap.
            continue;
        float dx = wakers[i].x - p->x, dz = wakers[i].z - p->z, d = dist(dx, dz);
        if (d < 2.1f || d > 12)
            continue;
        float aim = (dx * x + dz * z) / d;
        if (aim < .91f || aim <= best)
            continue;
        float edge = 1 - .65f / d;
        if (missileLine(p->area, p->x, p->z, p->x + dx * edge, p->z + dz * edge)) {
            lit = i;
            best = aim;
        }
    }
    if (lit < 0)
        return false;
    g->waker[lit] = AWAKE_TICKS;
    g->sound = CHIME;
    impact(g, wakers[lit].x, wakers[lit].z, 1.33f, 0xffdd8b, 2);
    return true;
}

void glowSpell(Game *g) {
    const Save *p = &g->p;
    int dazzled = 0;
    g->fight.glow = GLOW_TICKS + (p->deep & SPARE_LIGHT ? GLOW_TICKS / 2 : 0) + (treasured(p, POCKET_DARK) ? GLOW_TICKS / 3 : 0);
    g->sound = MAGIC;
    askProps(g, ASKS_GLOW, GLOW_REACH);
    if (p->school & PAN_LESSON) {
        fieldMagic(g, BRIGHT_HAND);
        g->fight.lampGuard = styleReady(p, LANTERN_KEEPER);
        if (p->school & BRIEF_GLOW)
            g->fight.glow /= 2;
        else
            g->fight.glow += 120;
    }
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        Enemy *e = g->enemy + n;
        if (!canChill(g, n) || is(encounters[n].kind, LEADER) || dist(e->x - p->x, e->z - p->z) > GLOW_REACH ||
            !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        int dazzle = DAZZLE + (p->school & BRIEF_GLOW ? 42 : 0);
        if (e->stun < dazzle)
            e->stun = dazzle;
        e->wind = e->drive = 0;
        e->state = RECOVER;
        e->flash = 6;
        dazzled++;
    }
    if (dazzled) {
        g->fight.conflict = 180;
        train(g, SORCERY, 2);
    }
    bool carried = carryLight(g);
    if (!g->notice && g->fight.conflict && g->fight.lampGuard)
        note(g, "L1 in the light   /   Turn one blow");
    else if (dazzled && !g->notice)
        note(g, carried ? "Crystal lit!   /   Foes dazzled" : "Dazzled!   /   Now's your chance");
    else if (carried && !g->notice)
        note(g, "The Last Bell wakes a crystal");
}
int deepBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    bool lit = inLight(g, e->x, e->z);
    if (kind == SNUFFER)
        return amount;
    if (!lit && !g->notice)
        note(g, "Only a shadow   /   Make some light");
    if (decoy(n))
        return 0;
    if (kind == DIMLING)
        return lit ? amount + amount / 2 : (amount + 2) / 3;
    return lit ? amount : amount > 9 ? amount / 5 : 1;
}
static int leafOf(int kind) {
    return kind == DIMLING ? LEAF_DIMLING : kind == SNUFFER ? LEAF_SNUFFER : LEAF_BIG_DIM;
}
void deepWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    char line[80];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    p->deep |= (unsigned)(SAW_DIMLING | BEAT_DIMLING) << (kind - DIMLING);
    bookmark(g, leafOf(kind));
    if (kind == BIG_DIM) {
        for (int k = SHADE_FOES; k < DEEP_END; k++) {
            g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
            g->enemy[k].hp = 0;
        }
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        gainExperience(p, 80);
        giveCoins(g, 60);
        g->sound = DEEP_BELL;
        snprintf(line, sizeof line, "It only wanted a lamp of its own");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        gainExperience(p, 4);
        giveCoins(g, 1);
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s", kind == DIMLING ? "Dimling drifts off" : "Snuffer's put out");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Swipe, blots, wave. Always in that order, so it can be learned.
void dimMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    if (decoy(n)) { // Nothing to a decoy but the look of it
        e->pulse = e->move = 0;
        return;
    }
    e->pulse = turn == 2 && d < 6;
    e->move = e->pulse ? 0 : turn == 1 || d > 3.7f ? BLOTS : 0;
}
// A snuffer's puff puts your light out, and that's nearly all it does.
void snuffed(Game *g, int n) {
    if (encounters[n].kind != SNUFFER || !g->fight.glow || g->shield)
        return;
    g->fight.glow = 0;
    g->fight.lampGuard = false;
    note(g, "Pff!   /   Your light went out");
}
// Twice in a fight it hides. There are three of it, and light shows which is real.
static void hideAndSeek(Game *g) {
    static const Point spots[3] = {{-5.6f, 11.6f}, {5.6f, 11.6f}, {0, 17}};
    Enemy *e = g->enemy + BIG_DIM_FOE;
    int whole = encounters[BIG_DIM_FOE].hp;
    if (e->hp <= 0 || e->toy >= 2 || e->hp > whole * (2 - e->toy) / 3)
        return;
    int real = (e->attacks + e->toy) % 3, k = SHADE_FOES;
    e->toy++;
    for (int i = 0; i < 3; i++) {
        impact(g, spots[i].x, spots[i].z, 1, 0x7f6ad0, 3);
        if (i == real) {
            e->x = spots[i].x, e->z = spots[i].z;
            e->wind = e->wave = e->pulse = e->chill = e->stun = e->stagger = 0;
            e->wait = 96;
            e->state = RECOVER;
        } else {
            g->enemy[k++] = (Enemy){.x = spots[i].x, .z = spots[i].z, .hp = 1, .yaw = PI, .state = CHASE, .memory = 174, .last = {g->p.x, g->p.z},
                                    .wait = 96};
        }
    }
    g->fight.glow = 0;
    g->fight.lampGuard = false;
    memset(g->waker, 0, sizeof g->waker);
    // The second time, two small ones come to see what the fuss is about.
    for (k = CURIOUS_FOES; e->toy == 2 && k < DEEP_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174, .last = {g->p.x, g->p.z}, .wait = 140};
    }
    note(g, "Which is the real one?   /   Make some light");
    g->sound = WHIRL;
}
void deepTick(Game *g) {
    Save *p = &g->p;
    if (g->page != PLAY)
        return;
    if (g->fight.glow && !--g->fight.glow)
        g->fight.lampGuard = false;
    if (p->area != UNLIT_ROOMS)
        return;
    for (int i = 0; i < WAKERS; i++) {
        int *w = g->waker + i;
        if (*w > 0) {
            if (!--*w)
                *w = -DOZE_TICKS;
        } else if (*w < 0)
            ++*w;
        else if (dist(p->x - wakers[i].x, p->z - wakers[i].z) < 2.1f) {
            *w = AWAKE_TICKS;
            g->sound = CHIME;
        }
    }
    Enemy *big = g->enemy + BIG_DIM_FOE;
    if (big->fading) { // Down to the size of a cushion, beside the lamp
        big->x -= .11f * big->x;
        big->z += .11f * (18 - big->z);
        big->yaw += .11f * remainderf(PI - big->yaw, 2 * PI);
    }
    hideAndSeek(g);
    for (int n = SHADE_FOES; n < SHADE_FOES + 2; n++) {
        Enemy *e = g->enemy + n;
        if (e->hp <= 0 || !inLight(g, e->x, e->z))
            continue;
        e->hp = 0;
        e->wind = e->wave = 0;
        e->fading = STILL_TICKS;
        impact(g, e->x, e->z, 1.2f, 0xbdfff2, 3);
        note(g, "Not that one!   /   It was only a shadow");
        g->sound = CHIME;
    }
    for (int n = DEEP_FOES; n < DEEP_END; n++) {
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_DIMLING << (kind - DIMLING);
        const Enemy *f = g->enemy + n;
        float x = f->x - p->x, z = f->z - p->z, d = dist(x, z);
        if ((p->deep & saw) || !hostile(g, n) || d > 12 || x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d ||
            !clear(p->area, p->x, p->z, f->x, f->z))
            continue;
        p->deep |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}
