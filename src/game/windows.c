#include "memories.h"

// The old roll still says Osier. It was the pupils who moved.
// Speak from the actual stop, including a late arrival after a conversation.
static bool beside(Point at, int id) {
    const Waymark *m = waymarks + id;
    return dist(at.x - m->x, at.z - m->z) < 7.f;
}

const char *familyGreeting(const Game *g, int site) {
    const Save *p = &g->p;
    Point at = g->folk[actorIndex(site)].at;
    if (site == EDA) {
        if (beside(at, BLUE_CART) && (p->lark & EIGHTH_LIGHT) && picnicReady(p->picnic))
            return "The little captain asked me for a round window. I cut the smallest one I "
                   "could. She wears it over one eye.";
        if (beside(at, BLUE_CART))
            return schoolGlass(p)
                       ? "Follow the blue twine back to the house. We hung a light there for you. "
                         "Try the steps when the owls come out."
                       : "This wheel made the round window in my school. Grandad lent me the "
                         "spokes. He still calls it a very slow cart.";
        if (beside(at, WICK_TRACE))
            return p->secondFire
                       ? "So the little flame has a name! Look, even here, my glass is full "
                         "of the light from Wick's windows."
                       : "The flame bends east. I held a scrap of glass up to it. I could see "
                         "warm windows in a city of trees.";
        if (beside(at, SHAREHOUSE)) {
            if (p->lark & EIGHTH_LIGHT)
                return "Eight lights! Grandad used to count up to seven, then turn round and "
                       "count the dark window under his breath.";
            if (p->lark & CHALK_MAP)
                return "I saw the bird on the board! Grandad says there's another on the "
                       "old boat. He used it as a step.";
            if (schoolGlass(p))
                return "Grandad tied the light up for us. Pick our patches in Friends to change "
                       "the colors. We set one aside for your cottage, too.";
            if (heard(p) & JORY_BIT)
                return "You know Grandad! Give me one more story and I can make the glass sing. "
                       "Try one of mine.";
            if (at.z > waymarks[SHAREHOUSE].z)
                return "Shh. Our owl comes to the back window. She likes to see her other "
                       "self. Sometimes I hear both of them call.";
            return sites[site].line;
        }
        return "See the blue thread? One end at the wagon, the other on the school door. "
               "In between, a knot for every tree.";
    }
    if ((p->lark & EIGHTH_LIGHT) && beside(at, SHAREHOUSE))
        return "She called out our seven names. When we called hers she laughed so hard her "
               "glasses slipped right off. Nell caught them.";
    if ((p->lark & EIGHTH_LIGHT) && picnicReady(p->picnic) && beside(at, BARGE))
        return "Saw four pawprints on the school board. I made four oars. Eda says they "
               "need pencils, so I sharpened the other ends.";
    if ((p->lark & KEEL_PRINT) && beside(at, BARGE))
        return "Teacher said the bird was the postman. Up and down the river, school to home, "
               "even when the water went away.";
    if (beside(at, BARGE))
        return "The shortest oar was mine. The longest was Nell's, so she could poke the bottom "
               "and warn us before we ran aground.";
    if (beside(at, SHAREHOUSE))
        return schoolGlass(p)
                   ? "I tied eight knots. That's one for each of us, teacher too. Rest on the "
                     "school steps as long as you like."
                   : "I came to sit on my old step. The house was our second school. No one "
                     "had ever seen a blackboard that big.";
    if (p->fleet & SHARED_LIGHT)
        return "I saw my wish on a little paper sail. Did you see the note I sent Veil? I "
               "tucked in a bit of the river. Blue twine, of course.";
    if (p->works & OSIER_FLOW)
        return "The reeds stood up! I took my oar down to the old landing. For the first "
               "time in years I had to roll up my trousers.";
    if (p->works & GANNET_FLOW)
        return "I sent a sack of grain to Gannet. A bag came back all sweet with starbloom. "
               "That's our old mill at work.";
    if (p->works & ROLL_READ)
        return "That list you found? I'm the last one. Jory. I had a terrible time writing "
               "my name with cold feet.";
    if (heard(p) & EDA_BIT)
        return "Eda is my granddaughter. She makes windows and I mend line. A story each ought "
               "to make a fine light for the school steps.";
    if (!beside(at, OSIER))
        return "I'm Jory. I still walk the way to school. Our teacher made us promise to look "
               "in on the windows. You could come too.";
    return sites[site].line;
}

const char *windowStory(const Save *p) {
    if (schoolGlass(p))
        return "A sun catcher on blue twine. A note from Eda and Jory. 'A seat for you, any "
               "hour. Turn our patches in Friends to change the glass.'";
    return heard(p) & EDA_BIT
               ? "A pane of glass sits on the step. 'I need Grandad's knot. "
                 "Ask Jory for a story. Look in the quilt under Friends.'"
               : "Eight knots in a loop of twine. 'My granddaughter Eda can fill "
                 "it with light. Ask for her story. Find her in the quilt under Friends.'";
}

// Skip to owl light or daybreak, whichever comes next. This is outdoor
// shelter. Healing and instant crop ripening still belong to the cottage.
enum { OWL_LIGHT = (19 * 60 + 30 - 6 * 60) * MINUTE_TICKS };
const char *windowSeat(const Save *p, int mark) {
    if (mark != SHAREHOUSE || p->area != FIELD || !schoolGlass(p))
        return NULL;
    return p->clock < OWL_LIGHT ? "Y   Wait for dusk" : "Y   Wait for dawn";
}

void waitOnSteps(Game *g) {
    Save *p = &g->p;
    if (g->page != WAYSIDE || !windowSeat(p, g->inspected))
        return;
    bool dusk = p->clock < OWL_LIGHT;
    passTime(p, (dusk ? OWL_LIGHT : DAY_TICKS) - p->clock);
    g->page = PLAY;
    updateNeighbors(g, true);
    placeWildlife(g);
    walkHart(g, true);
    tendFlock(g,true);
    g->target = nearest(g);
    updateCamera(g, true);
    note(g, dusk ? "A rustle in the branches" : "Light through the glass");
    g->sound = dusk ? TONE_LOW : TONE_HIGH;
    g->save = 1;
}
