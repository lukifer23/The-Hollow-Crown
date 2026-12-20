#include "memories.h"
#include "classroll.inc"

bool fleetValid(const Save *p) {
    if (!(p->works & MILL_FLOW))
        return !p->fleet && p->tracked != Q_FLEET;
    if (!p->fleet)
        return true;
    if (!(p->towpath & VEIL_TOLD) || !(p->fleet & NELL_PLAN))
        return false;
    if (!afloat(p))
        return !(p->fleet & SHARED_LIGHT);
    for (int i = 0; i < BOATS; i++)
        if (!sailFor(p->fleet, i))
            return false;
    return true;
}

const char *paperShape(int sail) {
    return sail == SUN_SAIL ? "Sun" : sail == SWAN ? "Swan" : "Moth";
}

static bool picked(const Save *p, int site) {
    return p->harvest & sourceAt(site)->bit;
}

bool waitForWax(const Save *p) {
    return p->fleet == NELL_PLAN && ((!p->honey && picked(p, HIVE1) && picked(p, HIVE2)) ||
                                     (!p->glass && picked(p, GLASS1) && picked(p, GLASS2)));
}

const Chapter *fleetChapter(const Save *p) {
    static const Chapter pattern = {1,
                                    {0, STRANGER, "Ask Veil about Nell"},
                                    "Nell signed a letter aboard a paper boat. What happened to "
                                    "the children after they left Osier?",
                                    "Find Veil across the north bridge. If you have a patrol "
                                    "letter, hand it over first. Talk again about Nell."};
    static const Chapter glass[] = {
        {1,
         {0, GLASS1, "Mine one sky glass"},
         "Veil copied the wishes in Nell's school book. Split one sky glass into seven little "
         "lights.",
         "A blue rock shines on the hill by Veil, west of the bridge road. Or buy a piece from "
         "Vico."},
        {1,
         {0, GLASS2, "Mine one sky glass"},
         "The lights inside the boats come from a single piece of sky glass. Bring one in your "
         "pack.",
         "Try the blue rock east of the tower road. Vico also sells glass."}};
    static const Chapter wax[] = {
        {1,
         {0, HIVE2, "Gather one honeycomb"},
         "Wax keeps water out. One comb will do for all seven boats. Nell used to sneak a taste.",
         "Pick up the golden comb in the east orchard, south of the river. Vico also sells comb."},
        {1,
         {0, HIVE1, "Gather one honeycomb"},
         "Nell used to warm the wax in her hands and press it into the paper. Bring one comb.",
         "Look southwest of the village for a wild hive. Or buy a comb from Vico."}};
    static const Chapter dawn = {
        1,
        {0, INNKEEPER, "Wait for dawn with Marn"},
        "The nearby gathering spots need a night to recover. The boats take one sky glass and one "
        "honeycomb in your pack.",
        "Talk to Marn outside the inn. Press Y to wait for free. Or buy supplies at Vico's stall."};
    static const Chapter fold = {
        1,
        {0, FOLDING_BENCH, "Fold boats by the bridge"},
        "A wish on each page, in seven different hands. Veil knows where to set the boats afloat.",
        "On the village bank, walk a little east of the bridge to the folding bench. Choose a sail "
        "for each child."};
    static const Chapter share = {
        1,
        {0, STRANGER, "Tell Veil about the boats"},
        "Seven boats. Seven notes. Then an eighth, from the far bank. Who answered?",
        "Cross the north bridge and talk to Veil again. Hand over any patrol note, then talk "
        "again."};
    static const Chapter finish = {0,
                                   {0, -1, "Seven sails on the river"},
                                   "Veil taught you to string the seven boats on a thread. A "
                                   "little Brindlewick river for the cottage.",
                                   "Change the sails at the folding bench for free. The ones at "
                                   "home match. The shapes make the tune."};
    if (p->fleet & SHARED_LIGHT)
        return &finish;
    if (afloat(p))
        return &share;
    if (!p->fleet)
        return &pattern;
    if (waitForWax(p))
        return &dawn;
    if (!p->glass)
        return &glass[picked(p, GLASS1)];
    if (!p->honey)
        return &wax[picked(p, HIVE2)];
    return &fold;
}

const char *familyStory(Game *g) {
    Save *p = &g->p;
    if (!p->fleet) {
        p->towpath |= VEIL_TOLD;
        p->fleet = NELL_PLAN;
        if (p->tracked == Q_WORKS && visitingSite(g) != STRANGER)
            trackQuest(g, Q_FLEET);
        g->sound = CHIME;
        g->save = 1;
        return "My gran Nell went to Osier! I copied her class wishes. Fold seven boats by our "
               "bridge. "
               "For the lights, a sky glass. For wax, a honeycomb.";
    }
    if (!afloat(p))
        return "Nell's teacher asked for wishes. Gran drew a sail under each one. Take the pages "
               "to the folding bench east of our bridge.";
    if (!(p->fleet & SHARED_LIGHT)) {
        p->fleet |= SHARED_LIGHT;
        g->save = 1;
        g->sound = BELL;
        gainExperience(p, 25);
        return (p->flags & DEED)
                   ? "We hung boats on a string above my bed. I made you a set. At your cottage "
                     "loom press X to make them sing."
                   : "We hung boats on a string above my bed. I made you a set! I'll keep them "
                     "safe till you have a roof of your own.";
    }
    if (p->lark & EIGHTH_LIGHT)
        return "I told Gran about the eighth window. She put on an old pair of glasses. "
               "'There! Do I look like her?'";
    if (heard(p) & JORY_BIT)
        return p->works & OSIER_FLOW
                   ? "Jory sent Gran a note on blue twine. 'Trout at our old landing. Bring your biggest hat.' "
                     "She took two. One for each of them."
                   : "Jory sent Gran a note. Blue twine, blue flower. 'Your seeds came up at Gannet.' "
                     "She tucked it behind her ear. The note, too.";
    return p->works & OSIER_FLOW ? "I took Nell's school book to the landing at Osier. For the "
                                   "first time I knew which way to face."
                                 : "Nell grew blue flowers in a little tin. I gave the last of her "
                                   "seeds to Gannet Farm. Now the water can reach them.";
}

static int folded(int mask, int slot, int shape) {
    int shift = 2 + 2 * slot;
    return (mask & ~(3 << shift)) | (shape << shift);
}

const char *launchVisit(Game *g) {
    Save *p = &g->p;
    if (!(p->works & MILL_FLOW))
        return sites[FOLDING_BENCH].line;
    if (!p->fleet)
        return "A name under the wood. Nell of Osier. The traveler on the far side of the bridge "
               "has a book with that name on it.";
    if (!afloat(p) && (!p->glass || !p->honey))
        return waitForWax(p) ? "Bring one sky glass and one honeycomb. Marn can wake you at dawn "
                               "for a fresh start, or try Vico's stall."
               : !p->glass ? "Look across the north bridge for blue rocks. Bring one sky glass and "
                             "one honeycomb in your pack."
                           : "Now you need wax. Try the hive east of the village. Bring one "
                             "honeycomb in your pack.";
    g->folds = (Launch){.design = p->fleet};
    if (!afloat(p))
        for (int i = 0; i < BOATS; i++)
            g->folds.design = folded(g->folds.design, i, classRoll[i].favorite);
    g->page = PAPER_FLEET;
    g->sound = UI;
    g->notice = 0;
    return NULL;
}

static void ringSail(Game *g, int i) {
    g->sound = TONE_LOW + sailFor(g->folds.design, i) - 1;
}

void fleetInput(Game *g, Cmd c) {
    Launch *l = &g->folds;
    int h = c.hit;
    if (l->launch) {
        int elapsed = LAUNCH_TICKS - l->launch;
        if (elapsed < SAIL_BEAT * BOATS && elapsed % SAIL_BEAT == 0)
            ringSail(g, elapsed / SAIL_BEAT);
        else if (elapsed == SAIL_BEAT * (BOATS + 1))
            g->sound = TONE_TOP; // the reply from the far bank
        if (!--l->launch || (h & (B | A))) {
            l->launch = 0;
            g->page = g->p.area == HOME ? WEAVING : PLAY;
            if (!(g->p.fleet & SHARED_LIGHT))
                note(g, "Seven sails  /  Tell Veil");
        }
        return;
    }
    if (h & B) {
        if (l->confirm)
            l->confirm = false;
        else
            g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (!l->confirm) {
        if (h & (UP | DOWN))
            l->pupil = (l->pupil + BOATS + (h & UP ? -1 : 1)) % BOATS;
        if (h & (LEFT | RIGHT)) {
            int sail = (sailFor(l->design, l->pupil) + (h & LEFT ? 1 : 0)) % 3 + 1;
            l->design = folded(l->design, l->pupil, sail);
        }
        if (h & (LEFT | RIGHT | UP | DOWN))
            ringSail(g, l->pupil);
        if (h & A)
            l->confirm = true;
        return;
    }
    if (!(h & A))
        return;
    Save next = g->p;
    bool first = !afloat(&next);
    if (first && (!changeStock(&next, SKY_GLASS, -1) || !changeStock(&next, COMB, -1))) {
        g->page = PLAY;
        note(g, "Bring sky glass and a honeycomb");
        return;
    }
    next.fleet = l->design;
    g->p = next;
    if (first) {
        train(g, CRAFT, 8);
        gainExperience(&g->p, 10);
    }
    g->save = 1;
    l->launch = LAUNCH_TICKS;
    l->confirm = false;
}
