#include "game.h"
#include "earnings.h"
#include "fieldcraft.h"
#include "palace_work.h"

bool validEmber(const Save *p) {
    static const unsigned after[][2] = {
        {EMBER_BITS & ~ENTERED_EMBER, ENTERED_EMBER},
        {LIT_FORGE, MET_ONDRA},
        {ENTERED_MINE, LIT_FORGE},
        {SET_CARTS | SEAM_TODAY, ENTERED_MINE},
        {MET_SHALE | READ_DRILL, SET_CARTS},
        {HEARD_MOUNTAIN, MET_SHALE},
        {HAVE_TONGS, HEARD_MOUNTAIN | READ_DRILL},
        {PULLED_SPLINTER, HAVE_TONGS},
        {TOLD_ONDRA, PULLED_SPLINTER},
        {ENTERED_WORKINGS, READ_WORKINGS},
        {SAW_CLINKER | SAW_HUFFER | SAW_COLOSSUS | CLINKER_HOARD | TOOL_HOARD | READ_TALLY, ENTERED_WORKINGS},
        {BEAT_CLINKER, SAW_CLINKER},
        {BEAT_HUFFER, SAW_HUFFER},
        {BEAT_COLOSSUS, SAW_COLOSSUS},
        {WARM_STONE, BEAT_COLOSSUS},
    };
    unsigned k = p->ember;
    if (k & ~(unsigned)EMBER_BITS)
        return false;
    bool there = p->area == EMBERFALL || p->area == LISTENING_MINE || p->area == OLD_WORKINGS;
    if (!k)
        return !there && (p->tracked != Q_EMBER || hasLead(p, Q_EMBER));
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if (p->area == OLD_WORKINGS)
        return k & ENTERED_WORKINGS;
    // Nobody can be standing past a bridge that never came down.
    return p->area != LISTENING_MINE || ((k & ENTERED_MINE) && ((k & SET_CARTS) || p->z < GAP_Z + GAP_HALF));
}
bool emberOpen(const Save *p, int site) {
    switch (site) {
    case FORGE_BELLOWS:
        return p->ember & MET_ONDRA;
    case COLOSSUS_SEAT:
        return p->ember & BEAT_COLOSSUS;
    default:
        return true;
    }
}
void emberMorning(Save *p) {
    p->ember &= ~(unsigned)SEAM_TODAY;
}
static const struct {
    unsigned done;
    Chapter page;
} walk[] = {
    {ENTERED_EMBER,
     {1,
      {0, EMBER_GATE, "Follow the warm air"},
      "There's a place on the White Spine where the snow won't settle. Somebody keeps a door there.",
      "On the White Spine, take the path east of the frozen lake. Look for the crack with no snow in it."}},
    {MET_ONDRA,
     {1,
      {0, ONDRA, "Talk to the smith"},
      "A whole town inside the mountain. The walls are warm and the forge is cold. That seems the wrong way round.",
      "Ondra is by the big forge at the north end of Emberfall."}},
    {LIT_FORGE,
     {1,
      {0, FORGE_BELLOWS, "Get the forge going again"},
      "Every time the mountain winces, Ondra's fire goes out. The big bellows want somebody patient.",
      "Press A at the bellows, right of the forge. Match the color on the card, no hotter and no cooler."}},
    {ENTERED_MINE,
     {1,
      {0, MINE_LIFT, "Ride the lift to the mine"},
      "The forge is lit, so there's steam, so there's a lift. A listener called Shale is down there with a tin cup.",
      "The lift is in the northeast corner of Emberfall."}},
    {SET_CARTS,
     {1,
      {0, CART_WEIGHTS, "Level the bridge"},
      "The bridge hangs between two carts. One's heavy, one isn't, and the bridge is standing on its end.",
      "Press A by the carts, on the right. Use every stone, and make both sides weigh the same."}},
    {MET_SHALE,
     {1,
      {0, SHALE, "Find the listener"},
      "It's very quiet on the far side. Not empty quiet. The other sort, like a room with somebody asleep in it.",
      "Cross the bridge. Shale is sitting on the left with a cup against the rock."}},
    {HEARD_MOUNTAIN,
     {1,
      {0, LISTEN_WALL, "Put the cup to the wall"},
      "Shale has listened to this wall for thirty-one years and would like to know if it's just Shale.",
      "Shale's spare cup is on the wall to the left. Press A and hold still."}},
    {READ_DRILL,
     {1,
      {0, DRILL_RIG, "Look at the old machine"},
      "The mountain breathes. In, and out, and a catch at the end, as if something's sticking in it.",
      "The big machine on the right of the mine has a brass plate on it. Press A."}},
    {HAVE_TONGS,
     {1,
      {0, ONDRA, "Tell Ondra about the splinter"},
      "It was a palace drill, sent to dig light out of the rock. One of its teeth snapped off. It's still in there.",
      "Take the lift back up. Ondra is by the forge."}},
    {PULLED_SPLINTER,
     {1,
      {0, DRILL_TOOTH, "Take the splinter out"},
      "Ondra made tongs with wool on the ends. You don't yank a splinter. You wait till they breathe out.",
      "Go to the far end of the mine. Pull only while the mountain breathes out."}},
    {TOLD_ONDRA,
     {1,
      {0, ONDRA, "Show Ondra the tooth"},
      "It's out! It's as long as I am. The whole mountain said 'ahh', and every lamp leaned over.",
      "Take the lift up to Emberfall. Ondra will want to see this."}}};
static const Chapter finished = {
    0,
    {0, -1, "The mountain   /   Sleeping soundly"},
    "The forge hasn't gone out once. Ondra made five good hinges and one small stool from that tooth. There's always one extra. Nobody remembers why.",
    "Emberfall likes visitors. The spring is warm, and Shale's seam has a new bit of sky glass every morning."};
static const Chapter aVisitor = {
    0,
    {0, -1, "The mountain   /   Sleeping soundly"},
    "Five hinges and a small stool from a piece of the palace drill. The stool is mine. The extra hook in Emberfall was for a visitor's coat.",
    "Emberfall likes visitors. The spring is warm, and Shale's seam has a new bit of sky glass every morning."};
const Chapter *emberChapter(const Save *p) {
    for (int i = 0; i < COUNT(walk); i++)
        if (!(p->ember & walk[i].done))
            return &walk[i].page;
    return p->table & RANG_HOME ? &aVisitor : &finished;
}
const Task *emberTask(const Save *p, int quest) {
    static const Task gate = {0, EMBER_GATE, "The warm crack in the Spine"};
    static const Task out = {0, EMBER_OUT, "Out to the White Spine"};
    static const Task lift = {0, MINE_LIFT, "Down the lift"};
    static const Task up = {0, MINE_UP, "Up the lift"};
    static const Task leave = {0, WORKINGS_OUT, "Back to Emberfall"};
    const Task *next = &emberChapter(p)->task;
    bool mine = quest == Q_EMBER && !completed(p, Q_EMBER);
    int to = mine ? sites[next->site].area : -1;
    if (p->area == OLD_WORKINGS)
        return &leave;
    if (p->area == LISTENING_MINE)
        return to == LISTENING_MINE ? next : &up;
    if (p->area == EMBERFALL)
        return to == EMBERFALL ? next : to == LISTENING_MINE ? &lift : &out;
    if (!mine || !outside(p->area))
        return NULL;
    return p->area == SPINE ? to == SPINE ? next : &gate : roadTo(p->area, SPINE);
}
const char *emberHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == OLD_WORKINGS)
        return p->ember & BEAT_COLOSSUS
                   ? "It's having a sit down. The way out is at the south end, by the lamp."
                   : "Frost cools the hot ones, and then they crack. Nothing in here crosses the gold line, and going home is allowed.";
    int site = emberTask(p, quest)->site;
    return site == MINE_UP     ? "The lift is at the south end of the mine, back over the bridge."
           : site == EMBER_OUT ? "The way out is at the south end of Emberfall. Mind the step, it's snowing out there."
           : site == MINE_LIFT ? "The lift is in the northeast corner of Emberfall, past the forge."
                               : emberChapter(p)->hint;
}
static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.ember |= fact;
    g->sound = sound;
    leadQuest(g, Q_EMBER);
    g->save = 1;
    return line;
}
static void sayAt(Game *g, int site, const char *line) {
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}

// Three things on the anvil, three colors. The last one is a tap for the lift.
void forgeHeat(Game *g, Cmd c) {
    HeatPanel *t = &g->heat;
    const HeatBoard *b = heatBoards + t->round;
    unsigned h = c.hit;
    t->glow += clamp(t->heat - t->glow, -.14f, .14f);
    if (t->blow)
        --t->blow;
    if (t->wait) {
        if (--t->wait)
            return;
        t->pulls = t->lever = 0;
        t->help = false;
        if (++t->round < HEAT_BOARDS) {
            t->heat = heatBoards[t->round].start;
            return;
        }
        t->round = HEAT_BOARDS - 1;
        sayAt(g, FORGE_BELLOWS,
              learn(g, LIT_FORGE, DEEP_BELL,
                    "Whoomph! The whole forge goes gold. A pipe rattles, coughs and starts to hum. Somewhere a lift goes 'ding'."));
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        t->heat = b->start;
        t->pulls = 0;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->lever = (t->lever + HEAT_LEVERS + (h & RIGHT ? 1 : -1)) % HEAT_LEVERS;
        g->sound = UI;
    } else if (h & A) {
        int next = heatPull(b, t->heat, t->lever);
        t->blow = 24;
        if (next == t->heat) {
            g->sound = WOOD_LOW;
            return;
        }
        t->heat = next;
        g->sound = b->lever[t->lever] > 0 ? WHIRL : RUSTLE;
        if (++t->pulls >= 12 && !g->opt.mode)
            t->help = true;
        if (next == b->want) {
            t->wait = 80;
            g->sound = TRUE_NOTE;
        }
    }
}
static float leanOf(const CartBoard *b, int state) {
    return clamp((cartWeight(b, state, RIGHT_CART) - cartWeight(b, state, LEFT_CART)) * .125f, -1, 1);
}
void cartScales(Game *g, Cmd c) {
    CartPanel *t = &g->carts;
    const CartBoard *b = cartBoards + t->round;
    unsigned h = c.hit;
    t->tilt += clamp(leanOf(b, t->state) - t->tilt, -.035f, .035f);
    if (t->wait) {
        if (--t->wait)
            return;
        t->state = t->stone = t->moves = 0;
        t->help = false;
        if (++t->round < CART_BOARDS)
            return;
        t->round = CART_BOARDS - 1;
        sayAt(g, CART_WEIGHTS,
              learn(g, SET_CARTS, DEEP_BELL,
                    "The carts stop arguing, and the bridge comes down flat with a very polite thud. Somebody across the gap whispers, 'Shh. But well done.'"));
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        t->state = t->moves = 0;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->stone = (t->stone + b->stones + (h & RIGHT ? 1 : -1)) % b->stones;
        g->sound = UI;
    } else if (h & (A | UP | DOWN)) {
        // Ground, left cart, right cart, and round again.
        int at = cartPlace(t->state, t->stone);
        t->state = cartMove(b, t->state, t->stone, (at + (h & DOWN ? 2 : 1)) % 3);
        g->sound = WOOD_LOW;
        if (++t->moves >= 16 && !g->opt.mode)
            t->help = true;
        if (cartLevel(b, t->state)) {
            t->wait = 80;
            g->sound = TRUE_NOTE;
        }
    }
}
bool breathingOut(const PullPanel *t) {
    return t->clock < BREATH_OUT;
}
void slowPull(Game *g, Cmd c) {
    PullPanel *t = &g->pull;
    unsigned h = c.hit;
    bool out = breathingOut(t);
    t->out += clamp((out ? 1 : 0) - t->out, -.02f, .02f);
    if (t->early)
        --t->early;
    if (t->done) {
        if (--t->done)
            return;
        sayAt(g, DRILL_TOOTH,
              learn(g, PULLED_SPLINTER, DEEP_BELL,
                    "Pop. It slides out, and the whole mountain says 'ahhh'. Every lamp leans over, then stands up again. It's stopped wincing."));
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    // Gently, it stays at the end of a breath until there has been a pull.
    if (g->opt.mode || !out || t->pulled || t->clock < BREATH_OUT / 2)
        ++t->clock;
    if (t->clock >= BREATH_OUT + BREATH_IN) {
        t->clock = 0;
        t->pulled = false;
    }
    if (!(h & A))
        return;
    if (!out) {
        t->early = SHOW_PULL;
        g->sound = RUSTLE;
    } else if (!t->pulled) {
        t->pulled = true;
        g->sound = WOOD_HIGH;
        if (++t->notch == PULLS) {
            t->done = 90;
            g->sound = TRUE_NOTE;
        }
    }
}

static const char *askOndra(Game *g) {
    Save *p = &g->p;
    unsigned k = p->ember;
    if (!(k & MET_ONDRA))
        return learn(g, MET_ONDRA, GUEST_CALL,
                     p->choir & HEARD_BREATHER
                         ? "I'm Ondra. You heard it breathing too? Then I'm not daft! It winces, and out goes my fire. I've got arms. I've not got patience. Try the bellows?"
                         : "I'm Ondra. I keep the forge. The mountain winces and out goes my fire. I've got arms. I've not got patience. Would you try the big bellows?");
    if (!(k & LIT_FORGE))
        return "Two bellows and a flue. There's a card for each job with the color on it. Too hot? Let some out. Same as me.";
    if (!(k & SET_CARTS))
        return "Look at that! There's steam, so the lift's awake. Shale's down there, listening. Go gently. That's thirty-one years of quiet you'd be spoiling.";
    if ((k & (HEARD_MOUNTAIN | READ_DRILL)) != (HEARD_MOUNTAIN | READ_DRILL))
        return "Did you find Shale? Then sit down and listen a bit. People come up from there talking more quietly. It lasts about a day.";
    if (!(k & HAVE_TONGS))
        return learn(g, HAVE_TONGS, TRUE_NOTE,
                     "A SPLINTER. No wonder it's sore! Here, tongs, with wool on the ends. You don't yank. My mum always said, wait till they breathe out.");
    if (!(k & PULLED_SPLINTER))
        return "Out, and pull. In, and wait. It isn't about being strong. If it was about being strong I'd have a go.";
    if (!(k & TOLD_ONDRA)) {
        gainExperience(p, 100);
        p->ember |= TOLD_ONDRA;
        earnedOutfit(g, SMITH_APRON);
        return learn(g, TOLD_ONDRA, TRUE_NOTE,
                     p->table & RANG_HOME
                         ? "Brass outside. Good iron inside! Five hinges and one extra stool. Take it home. For a visitor. Here, my second-best apron. The jam comes out."
                         : "Brass outside. Good iron inside! Five hinges and a stool. We always make one extra. Nobody remembers why. Take the stool and my second-best apron.");
    }
    const char *lamp = lampWords(g, ONDRA);
    if (lamp)
        return lamp;
    const char *news = homeWords(p, ONDRA);
    if (news)
        return news;
    if (k & BEAT_COLOSSUS)
        return "Nub says the big digger's sitting down in there like somebody's grandad. Good. My mum was the same. You had to hide the hammer.";
    return p->sunrises & 1 ? "The fire's not so much as blinked. I've run out of things to mend. It's awful. Don't tell anybody I'm happy."
                           : "I sing to the forge now. Shale says the mountain hums the low bit. I don't know if that's true. I sing louder just in case.";
}
static const char *askNub(Game *g) {
    Save *p = &g->p;
    unsigned k = p->ember;
    if (!(k & MET_NUB)) {
        p->ember |= MET_NUB;
        g->sound = CHIME;
        g->save = 1;
        return "I'm Nub. I carry the lamp for Shale. You don't need a lamp to listen, but you need one to not fall in the hole. I painted the red sign too.";
    }
    g->sound = CHIME;
    if (k & BEAT_COLOSSUS)
        return "You sat it DOWN? I've been scared of that thing since I was four. I went and looked. It looks tired. I put a blanket on its knee.";
    if (k & PULLED_SPLINTER)
        return "All the lamps went over and then they all came back! I didn't even drop mine. I nearly dropped mine.";
    if (k & READ_WORKINGS)
        return "The rolling ones are only hot stones. They hate being cold. That's not magic. That's just sense.";
    return "If your lamp goes blue, come back. If it goes out, come back. If your lamp's fine, come back anyway. It's supper at six.";
}
static const char *askShale(Game *g) {
    Save *p = &g->p;
    unsigned k = p->ember;
    if (!(k & MET_SHALE))
        return learn(g, MET_SHALE, GUEST_CALL,
                     "Shh. Wait. There. No, you missed it. I'm Shale. I listen. There's a spare cup on the wall. Tell me what you hear. Don't guess. I've done the guessing.");
    if (!(k & HEARD_MOUNTAIN))
        return "The cup's on the wall behind me. Hold your own breath first, or you'll only hear that.";
    if (!(k & READ_DRILL))
        return "You heard the catch! It isn't just me! Now look at that machine over there. It stopped the week the catch started. I never liked it. It's got no ears.";
    if (!(k & HAVE_TONGS))
        return "A tooth, in its side. I wrote 'hiccup' in my book. For YEARS. Go and tell Ondra. Quickly. Quietly, but quickly.";
    if (!(k & PULLED_SPLINTER))
        return "I'll hold the lamp. You hold the tongs. We'll all hold our nerve.";
    return p->choir & BELL_CHOSEN
               ? "Hear that? Under the breath? That's a bell. It's miles off. I always thought I was making it up."
               : "In. Out. Nothing else. That's the best thing I've ever heard, and I once heard a cat sneeze in a trumpet.";
}
static const char *listenWall(Game *g) {
    unsigned k = g->p.ember;
    if (!(k & MET_SHALE))
        return "Two tin cups hang on a nail. One is worn shiny round the rim. It seems polite to ask somebody first.";
    if (k & PULLED_SPLINTER)
        return "In. Out. In. Out. There's no catch any more. You stay a bit longer than you meant to.";
    if (k & HEARD_MOUNTAIN)
        return "In. Out. And there, right at the end, the catch. Like somebody trying to be brave about a sore finger.";
    return learn(g, HEARD_MOUNTAIN, DEEP_BELL,
                 "In. The rock lifts, just a hair. Out. It sinks. This isn't a noise inside the mountain. It IS the mountain. And each breath ends in a small, sharp catch.");
}
static const char *drillPlate(Game *g) {
    unsigned k = g->p.ember;
    if (k & READ_DRILL)
        return k & PULLED_SPLINTER
                   ? "LIGHT DRILL No. 1. Eleven teeth and a gap. A mouse has put a very small chair in the gap."
                   : "LIGHT DRILL No. 1. Eleven teeth and a gap. The horn still works, if you don't mind the cough. 'Dig until I send word.'";
    return learn(g, READ_DRILL, TONE_LOW,
                 "LIGHT DRILL No. 1, BY ORDER. Twelve teeth, and one's gone. You bump the horn. 'Dig until I send word,' says a kind, tired voice. Then a small cough.");
}
static const char *toothSite(Game *g) {
    unsigned k = g->p.ember;
    if (k & PULLED_SPLINTER)
        return "There's a warm pink patch where it was, no bigger than a plate. Somebody has stuck a plaster on it, with a lamp drawn on.";
    if (!(k & HAVE_TONGS))
        return "This wall isn't rock. It's warm, with tiny gold hairs. A brass tooth as long as you are is stuck right in it. It's much too hot to hold.";
    g->page = SLOW_PULL;
    g->pull = (PullPanel){.clock = BREATH_OUT};
    g->notice = 0;
    g->sound = UI;
    return NULL;
}
static void arrive(Game *g, int door, int dx, int dz) {
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    vaultArrival(g, door, dx, dz);
    wakeWorkings(g);
    g->pin = pin;
    g->pitch = .05f;
    note(g, places[g->p.area].name);
}
const char *emberVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->ember;
    switch (site) {
    case EMBER_GATE: {
        bool first = !(k & ENTERED_EMBER);
        p->ember |= ENTERED_EMBER;
        arrive(g, EMBER_OUT, 0, 1);
        if (first) {
            leadQuest(g, Q_EMBER);
            g->save = 1;
        }
        return NULL;
    }
    case EMBER_OUT:
        arrive(g, EMBER_GATE, -1, 0);
        return NULL;
    case ONDRA:
        return askOndra(g);
    case NUB:
        return askNub(g);
    case SHALE:
        return askShale(g);
    case FORGE_BELLOWS:
        if (k & LIT_FORGE)
            return "The big bellows breathe by themselves now. In time with something, if you listen.";
        g->page = FORGE_HEAT;
        g->heat = (HeatPanel){.heat = heatBoards[0].start};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case HOT_SPRING:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        if (p->palace & DAWN_PLATE) {
            palaceShow(g, site, DAY_SERVICE);
            return NULL;
        }
        return "Feet in. Oh, that's lovely. A sign says 'NO DIVING. It is up to your knees.' Health, stamina and mana restored.";
    case FIVE_HOOKS:
        if (!(k & READ_HOOKS)) {
            p->ember |= READ_HOOKS;
            g->save = 1;
        }
        g->sound = TONE_LOW;
        if (p->table & RANG_HOME)
            return "Six hooks, and a visitor's coat on the last one. So that's what it was for! Somebody has polished it anyway. Five little stools, and room for one more.";
        return "Six hooks, five little stools. River, wing, glass, lamp and hammer, one cut into each. The sixth hook has never held anything. Somebody still polishes it.";
    case MINE_LIFT:
        if (!(k & LIT_FORGE))
            return "A brass lift on a steam pipe. The pipe's stone cold. A card says 'Back when the fire is.'";
        p->ember |= ENTERED_MINE;
        if (!(k & ENTERED_MINE))
            g->save = 1;
        arrive(g, MINE_UP, 0, 1);
        return NULL;
    case MINE_UP:
        arrive(g, MINE_LIFT, 0, -1);
        return NULL;
    case CART_WEIGHTS:
        if (k & SET_CARTS)
            return "Two carts, exactly as heavy as each other. They look rather pleased about it.";
        g->page = CART_SCALES;
        g->carts = (CartPanel){0};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case LISTEN_WALL:
        return listenWall(g);
    case DRILL_RIG:
        return drillPlate(g);
    case DRILL_TOOTH:
        return toothSite(g);
    case GLASS_SEAM: {
        if (k & SEAM_TODAY)
            return "The seam's gone dark where you took today's piece. Shale says it grows back. Shale says don't ask how.";
        Save next = *p;
        if (!changeStock(&next, SKY_GLASS, 1))
            return "A bit of sky glass is loose in the seam, but you've no room for it. It'll still be loose tomorrow.";
        next.ember |= SEAM_TODAY;
        *p = next;
        g->save = 1;
        g->sound = CHIME;
        return "One piece of sky glass is loose, so you take that one. Shale nods. 'One a day. Any more's digging.'";
    }
    case WORKINGS_GATE:
        if (!(k & READ_WORKINGS)) {
            p->ember |= READ_WORKINGS;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. The digging things in here never stopped. You never need to go in. It's safe by the lamp. Signed, Nub. (Ondra checked my spelling.)";
        }
        p->ember |= ENTERED_WORKINGS;
        g->save |= !(k & ENTERED_WORKINGS);
        arrive(g, WORKINGS_OUT, 0, 1);
        note(g, "The Old Workings   /   Danger past the gold line");
        return NULL;
    case WORKINGS_OUT:
        arrive(g, WORKINGS_GATE, 1, 0);
        return NULL;
    case WORK_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "Nub's lamp, with a tin of soup sitting on top. The soup's hot. The lamp smells of soup. Health, stamina and mana restored.";
    case TALLY_BOARD:
        if (!(k & READ_TALLY)) {
            p->ember |= READ_TALLY;
            g->save = 1;
        }
        g->sound = TONE_LOW;
        return "'Day 1. Dug. Day 2. Dug.' It goes on for four hundred boards. Then, 'Day 109,112. All the people went home. They said stop. I said one more.'";
    case CLINKER_CHEST:
        return takeHoard(g, &g->p.ember, CLINKER_HOARD, 25, SKY_GLASS, 2,
                     "A lunch box, somebody's best. 25 coins, two bits of sky glass and a note. 'Digging's no good. I'm off to be a baker.'",
                     "The lunch box is empty. You hope the baking went well.");
    case TOOL_CHEST:
        return takeHoard(g, &g->p.ember, TOOL_HOARD, 35, NECTAR, 1,
                     "Everything in its place. 35 coins, a bottle of cordial, and a painted outline where the hammer goes. Somebody gave the outline a smile.",
                     "Everything's in its place, except the hammer. It still has a smile.");
    case COLOSSUS_SEAT:
        if (k & WARM_STONE)
            return "You sit on its knee for a bit. It's as warm as a loaf. Far inside, something ticks slower and slower, like a clock that's allowed to stop.";
        p->ember |= WARM_STONE;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "It holds out one huge hand. A small warm stone, for your pocket! When things are quiet, your health creeps back by itself, up to sixty.";
    default:
        return NULL;
    }
}

// The old workings. Everything in here is hot, and frost is the answer to hot.
bool workFoe(int n) {
    return n >= WORK_FOES && n < WORK_END;
}
void wakeWorkings(Game *g) {
    for (int n = WORK_FOES; n < WORK_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != OLD_WORKINGS || n >= SPILLED_FOES ||
                    (n == COLOSSUS_FOE && (g->p.ember & BEAT_COLOSSUS));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int workBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (kind == HUFFER || e->stun)
        return amount;
    if (kind == CLINKER)
        return e->chill ? amount + amount / 2 : (amount + 1) / 2;
    if (e->chill)
        return amount;
    if (!g->notice)
        note(g, "Too hot to dent   /   Frost, or let it hit a wall");
    return e->wait ? (amount + 2) / 3 : amount > 9 ? amount / 5 : 1;
}
static int leafOf(int kind) {
    return kind == CLINKER ? LEAF_CLINKER : kind == HUFFER ? LEAF_HUFFER : LEAF_COLOSSUS;
}
void workWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    char line[80];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    p->ember |= (unsigned)(SAW_CLINKER | BEAT_CLINKER) << (kind - CLINKER);
    bookmark(g, leafOf(kind));
    if (kind == COLOSSUS) {
        for (int k = SPILLED_FOES; k < WORK_END; k++) {
            g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
            g->enemy[k].hp = 0;
        }
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        gainExperience(p, 70);
        giveCoins(g, 50);
        g->sound = DEEP_BELL;
        snprintf(line, sizeof line, "It stops digging, and sits down");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        gainExperience(p, 4);
        giveCoins(g, 1);
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s", kind == CLINKER ? "Clinker goes cold" : "Huffer's out of puff");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Hammer, rubble, run, stamp. Always in that order, so it can be learned.
void colossusMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 4;
    e->pulse = turn == 3 && d < 6;
    e->move = e->pulse                ? 0
              : turn == 2 && d > 2.6f ? CLOCK_RUSH
              : turn == 1 || d > 3.7f ? RUBBLE
                                      : 0;
}
// A long breath that shoves. Hold a shield up and it goes round you.
void huff(Game *g, int n) {
    Enemy *e = g->enemy + n;
    Save *p = &g->p;
    float x = p->x - e->x, z = p->z - e->z, d = dist(x, z);
    --e->drive;
    if (!e->drive)
        e->wait = species[encounters[n].kind].rest;
    if (d > species[encounters[n].kind].reach + 1 || x * sinf(e->aim) + z * cosf(e->aim) < .8f * d || !inDanger(p) ||
        !clear(p->area, e->x, e->z, p->x, p->z))
        return;
    if (!e->hitWave) {
        e->hitWave = 1;
        bool planted = !g->shield && keepRoots(g);
        hurt(g, n, false);
        // The shove and the damage are one gust. Only spending the
        // planted guard arrests it. Ordinary shelter still lets it push.
        if (planted && !g->fight.rootGuard) {
            e->drive = 0;
            e->wait = species[encounters[n].kind].rest;
            return;
        }
        if (e->stun) { // Met with a perfect guard
            e->drive = 0;
            return;
        }
    }
    if (!g->shield && !g->dodge && p->hp > 0)
        slide(p->area, &p->x, &p->z, .115f * sinf(e->aim), .115f * cosf(e->aim), .32f);
}
static void spill(Game *g) {
    Enemy *e = g->enemy + COLOSSUS_FOE;
    if (e->toy || e->hp <= 0 || e->hp > encounters[COLOSSUS_FOE].hp / 2)
        return;
    e->toy = 1;
    for (int k = SPILLED_FOES; k < WORK_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174,
                              .last = {g->p.x, g->p.z}, .wait = 70 + 70 * (k - SPILLED_FOES)};
        impact(g, d->x, d->z, .8f, 0xff8a3c, 3);
    }
    note(g, "Two clinkers fall out of it!");
    g->sound = DEEP_BELL;
}
void workTick(Game *g) {
    Save *p = &g->p;
    // Warm, wherever you are. It never works in the middle of a fight.
    if (g->page == PLAY && (p->ember & WARM_STONE) && p->hp > 0 && p->hp < WARM_LIMIT && !g->fight.conflict &&
        !g->parade.active && g->tick % WARM_TICKS == 0)
        ++p->hp;
    if (p->area != OLD_WORKINGS || g->page != PLAY)
        return;
    Enemy *big = g->enemy + COLOSSUS_FOE;
    if (big->chill > CHILL / 2) // There's a lot of it to cool.
        big->chill = CHILL / 2;
    if (big->fading) { // Backwards, to the place by the wall where it always meant to sit
        big->x -= .11f * big->x;
        big->z += .11f * (16.6f - big->z);
        big->yaw += .11f * remainderf(PI - big->yaw, 2 * PI);
    }
    spill(g);
    for (int n = WORK_FOES; n < WORK_END; n++) {
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_CLINKER << (kind - CLINKER);
        const Enemy *f = g->enemy + n;
        float x = f->x - p->x, z = f->z - p->z, d = dist(x, z);
        if ((p->ember & saw) || !hostile(g, n) || d > 12 || x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d ||
            !clear(p->area, p->x, p->z, f->x, f->z))
            continue;
        p->ember |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}
