#include "game.h"
#include "conversations.h"

static const char *counter(const Save *p, bool iris) {
    static const char *const greeting[RUNS][2] = {
        {"First time down the hill on those rims I braced for the bump. Missed it. All the way "
         "down I was still braced.",
         "I've painted the stops in our colors. Ask at the sign with A, then press Y. There's "
         "always room coming home."},
        {"See that awning? Cloth from her first sail. Perfectly good sail. It was the boat we had "
         "the trouble with.",
         "I can set jars along the counter now. The honey stays cool even when Dad turns the wagon "
         "the wrong way."},
        {"I was going to drive away this morning. Had the team all ready. Had to point out I'd be "
         "taking half the shop.",
         "It's my own bench. Dad had to make a space under it. I like to work with my feet on the "
         "wheel."},
        {"She's got two teams pulling one another uphill. No, hang on. That's not it. Ask her "
         "about the ropes.",
         "I tried the double haul with two carts of eggs. Dad didn't breathe the whole way down."},
        {"She runs the business. I run the errands. Penny runs off with my pencil every time it "
         "gets to a useful length.",
         "One of my sling knots came back from Saltwake on somebody else's basket. All the way up "
         "the hill in someone else's hands."}};
    if (iris && spareWool(p))
        return "Is that Len's wool? Ask me about it with R1. I've woven something just the right "
               "size.";
    if (iris && linedBasket(p) && !(p->dispatch & PENNY_REST))
        return "There. Six little dents. Go and see how Penny likes her new bed.";
    if (iris && needsWool(p))
        return "Find Len. Ask about the short wool. I'd do it myself, but the moment I turn my "
               "back she'll be into the flax again.";
    if (p->partnership)
        return greeting[p->partnership - 1][iris];
    if (iris && !basketKnown(p))
        return "You can read my offer at the wagon. There's one thing I'd rather ask you in "
               "person. It's about Penny's bed.";
    if (iris)
        return "How's your little lamp? I wound that handle out of the very last of my good flax.";
    return "Penny ate the handle of my best hammer. Iris says to put the ledger where she can't "
           "reach it. Press A at the wagon.";
}

static void record(Game *g, unsigned fact) {
    if ((g->p.amber & fact) != fact) {
        g->p.amber |= fact;
        g->save = 1;
    }
    leadQuest(g, Q_AMBER);
}

static void down(Game *g, int entry) {
    bool barge = entry == BARGE_STAIR;
    if (!(g->p.amber & SAW_FAIR))
        g->p.dispatch |= barge ? FIRST_BARGE : FIRST_WEIGHHOUSE;
    record(g, SAW_FAIR | (barge ? HATCH_FREE : 0));
    enter(g, UNDERFAIR, barge ? -10.56f : 0, barge ? -7.25f : -13.6f);
    if (barge)
        g->p.yaw = g->face = 1.27f;
    g->pitch = .005f;
    g->target = nearest(g);
    note(g, "The Underfair");
}

static void up(Game *g, int exit) {
    bool barge = exit == BOAT_OUT;
    bool together = (g->p.amber & (LED_ACROSS | IN_YARD)) == LED_ACROSS;
    if (together)
        record(g, IN_YARD);
    if (barge)
        record(g, HATCH_FREE);
    const Site *s = sites + (barge ? BARGE_STAIR : TOLL_STAIR);
    enter(g, FIELD, s->x, s->z + (barge ? -3.f : 3.f));
    if (!barge)
        g->p.yaw = g->face = 0;
    g->target = nearest(g);
    note(g, together ? "Iris takes Penny home. Meet them by the wagon."
            : barge  ? "Barge hatch open"
                     : "West Weighhouse");
}

static const char *father(Game *g) {
    unsigned w = g->p.amber;
    if (!(w & MET_HOBB))
        g->p.dispatch |= (w & IN_YARD) ? LATE_HOBB : EARLY_HOBB;
    record(g, MET_HOBB);
    if (w & AMBER_RETURN)
        return counter(&g->p, false);
    if (w & IN_YARD) {
        record(g, AMBER_RETURN);
        gainExperience(&g->p, 48);
        train(g, EXPLORING, 6);
        g->sound = TRUE_NOTE;
        return w & MET_HOBB
                   ? "Iris came round the bend with six extra feet! "
                     "She wants to open a shop together. Look under the wagon. Our first sign."
                   : "You must be the one who helped my Iris. I'm Hobb. "
                     "I've been told I have two new partners. One of them eats wood.";
    }
    if (w & COAXED)
        return "I've two lamps here. Iris says keep them close. Even big beetles get scared in the "
               "dark.";
    if (w & MET_IRIS)
        return "She's staying with the beetle? Of course she is. I once had to bring home a whole "
               "nest of wood mice.";
    if (w & HEARD_IRIS)
        return "You heard her? Oh, thank the stars. Iris can splice any rope in the world. But she "
               "can't work both banks.";
    if (w & SAW_FAIR)
        return "A fair under the west road? Try the speaking tube. She used to whisper down the "
               "pipes when I was washing up.";
    if (w & BOOT_MARK)
        return "One heel missing a nail? That's Iris. I said I'd fix that. The Weighhouse is just "
               "past the bend.";
    if (w & SAW_CHALK)
        return "That's her chalk. Our team used to follow the beetles west to the old river road.";
    if (w & HUB_MARK)
        return "Iris called them signals. I called them a good reason to stop. I wish I'd stopped "
               "a little sooner.";
    return "Two flashes on the west road. Then something hit the axle. My Iris went after those "
           "lights. "
           "Look in the spokes.";
}

// The signed rule is optional. The answer under the brass makes sense
// even on a first visit, without any knowledge of the diversion at Osier.
static const char *find(Game *g, int id) {
    unsigned w = g->p.amber;
    switch (id) {
    case HOBB:
        return father(g);
    case AMBER_WAGON:
        record(g, HUB_MARK);
        if (w & IN_YARD)
            return "Someone is mending the wheel. A warm nose investigates the spokes. Hobb wants "
                   "a word.";
        if (w & SAW_FAIR)
            return "A loose pulley dented the axle. Its rim is green with riverweed.";
        return "A brass wheel the size of a bun is stuck in the axle. "
               "On the spoke a chalk beetle points southwest.";
    case HOOF_CHALK:
        record(g, SAW_CHALK);
        return w & SAW_FAIR
                   ? "A white beetle on a flat stone. One wing for each half of the bridge."
                   : "A white beetle on the road. Someone has drawn one long feeler all the way "
                     "west, towards a muddy fork.";
    case FERRY_BOOTS:
        record(g, BOOT_MARK);
        return "Bootprints. A nail missing from one heel. They follow the west bank to a broken "
               "tower. "
               "Something with six feet went the same way.";
    case TOLL_STAIR:
        down(g, id);
        return NULL;
    case BARGE_STAIR:
        if ((w & HATCH_FREE) || (w & (BOOT_MARK | SAW_CHALK)) == (BOOT_MARK | SAW_CHALK)) {
            down(g, id);
            return NULL;
        }
        return "A beetle lock. Two prints are worn away. I could copy the chalk and the boots "
               "along the road east. Or open it from below.";
    case FAIR_OUT:
    case BOAT_OUT:
        up(g, id);
        return NULL;
    case FAIRE_VOICE:
        record(g, HEARD_IRIS);
        return w & HEARD_IRIS
                   ? "Two hooks on the left for seven. Three on the right for ten. "
                     "If a load's wrong, pull it back at its empty stall."
                   : "It's Iris! Penny and I are stuck. I can wind up this end. "
                     "Load seven on the west basket and ten on the east. Leave one thing behind.";
    case IRIS_WAIN:
        if (w & AMBER_RETURN)
            return counter(&g->p, true);
        if (w & IN_YARD) {
            if (w & READ_RULE)
                return "That bit of brass you found? It goes on our counter. People ride free. "
                       "We'll start there.";
            return "Penny makes a lovely reading lamp. You'll find out why I like the west road if "
                   "you read the old rule behind her stall.";
        }
        if (w & LED_ACROSS)
            return "You got her across! I'll take the short way with Penny. Find Dad at the orange "
                   "wagon.";
        if (w & COAXED)
            return "Keep her close. If she stops, walk back until your lamps touch. You can take "
                   "your time.";
        if (w & MET_IRIS)
            return "Two flashes mean help. Penny dragged half the tackle out to our cart. "
                   "She's seen me fall in. She won't follow me back.";
        record(g, MET_IRIS);
        return "I'm Iris. I cut Penny out of the ropes and fell in. That drowned my lamp. "
               "Take the dry one. Show it to the big beetle.";
    case PENNY:
        if (g->p.dispatch & PENNY_REST)
            return "A soft hum. Penny's light swells and fades. At every third breath a tiny foot "
                   "twitches.";
        if (linedBasket(&g->p)) {
            g->p.dispatch |= PENNY_REST;
            g->save = 1;
            g->sound = TRUE_NOTE;
            return "Penny hums in her sleep. A beetle lantern hangs on the basket. 'For your "
                   "cottage. I had some flax to spare. Love, Iris.'";
        }
        if (w & IN_YARD)
            return "Penny has polished a spoke with her nose. It gleams all the way up to the hub.";
        if (w & LED_ACROSS)
            return "Penny rests her chin on a dry patch of floor. Her lantern still hums.";
        if (!(w & MET_IRIS))
            return "Her six feet grip the planks. Someone with a coil of rope is trying to coax "
                   "her down.";
        record(g, COAXED);
        g->sound = TONE_HIGH;
        return "Penny lifts one foot. Then five more. "
               "Walk slowly south down the middle of the bridge. Wait on the far side for her "
               "lamp.";
    case TOLL_RULE:
        record(g, READ_RULE);
        return "A brass rule. 'Weigh the cargo. Never the passengers.' Someone carved a second "
               "line with a nail. 'Even if they have six legs.'";
    }
    return NULL;
}

void amberAct(Game *g, int site) {
    if (site == AMBER_WAGON && (g->p.amber & AMBER_RETURN)) {
        openFreight(g);
        return;
    }
    if (site >= FREIGHT_1 && site <= LONG_PAN) {
        handleFreight(g, site);
        return;
    }
    const char *s = find(g, site);
    if (!s)
        return;
    g->notice = 0;
    g->page = TALK;
    g->speaking = g->stories.mode = 0;
    g->dialog = site;
    snprintf(g->msg, sizeof g->msg, "%s", s);
}
