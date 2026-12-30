#include "palace_work.h"

bool practiceOpen(const Save *p) {
    return (p->palace & DAWN_PLATE) != 0;
}

bool validPractice(const Save *p) {
    unsigned k = p->watchfire;
    if (!k && !p->whiteTrip && !p->lastTrip)
        return true;
    if (!practiceOpen(p) || (k & ~WATCH_RECORD))
        return false;
    if (((k & WATCH_HONORS) >> 4) & ~k)
        return false;
    if (!(k & LOWER_STAMP) && ((k & (UPPER_STAMP | BELL_KEPT)) || p->lastTrip))
        return false;
    if ((k & BELL_KEPT) && !(p->palace & PLUMMET))
        return false;
    if ((k & WINTER_FRAME) && !(k & UPPER_STAMP))
        return false;
    if ((k & APPLE_SHELTER) && (!(k & WINTER_FRAME) || !(p->school & APPLE_TREE)))
        return false;
    if (((p->whiteTrip | p->lastTrip) & THREAD_MODE) && !(k & NEEDLE_KEPT))
        return false;
    if ((k & SOCKS_SENT) && !(k & LETTER_LANDED))
        return false;
    if ((k & LETTER_LANDED) && !(k & NEEDLE_KEPT))
        return false;
    if ((k & RESCUE_FIRST) && !(k & SLED_CLEAR))
        return false;
    if ((k & UPPER_STAMP) == SLED_CLEAR && !(k & RESCUE_FIRST))
        return false;
    Sleigh s;
    return (!p->whiteTrip || readTrip(false, p->whiteTrip, &s)) &&
           (!p->lastTrip || readTrip(true, p->lastTrip, &s));
}

const char *trialTitle(bool high, bool red) {
    return high ? "The Last Watchfire" : red ? "The Hollow Forge" : "The White Road";
}

// Do not appoint a new emergency at breakfast. The blue bench is the
// quiet default. Follow someone who trained at the rail to the next rail,
// unless they have since started a rescue on that floor.
const Chapter *practiceChapter(const Save *p) {
    static const Chapter trial[] = {
        {1,
         {0, LOWER_CREW, "The lower gear"},
         "Malka has made a wooden copy of the ridge. She wants to teach a second watch.",
         "Lower gear. Try the sled at the blue bench or spar at the red rail. Either will do."},
        {1,
         {0, LOWER_CREW, "My little sled"},
         "Two people of pine are waiting on the White Road. My sled is where I left it.",
         "Lower gear. A at the blue bench to carry on. X undoes a step. Y shows the rules."},
        {1,
         {0, UPPER_CREW, "The last watch"},
         "The upper watch will let me try a winter night. The wren has a very small hat.",
         "Upper gear. At the blue bench, take both figures to the house. Or spar at the red rail."},
        {1,
         {0, UPPER_RAIL, "The last watch"},
         "They have taken up the wide boards. Up here the armor has a mirror.",
         "Upper gear. Try the narrow boards at the red rail. Or take the sled at the blue bench."},
        {1,
         {0, UPPER_CREW, "Back to my sled"},
         "My sled is still on the upper ridge. Loaded sleds use extra coal in deep snow.",
         "Upper gear. A at the blue bench to carry on. X undoes a step. Y shows the rules."},
        {0,
         {0, -1, "Home by lamplight"},
         "We brought them both in. Malka has taught the new watch. Her boots are by the fire.",
         "Try either gear again. Bring the wren home or lose no tries to earn a star."},
        {0,
         {0, -1, "First relief"},
         "The armor rang like a bell. The next watch took the rail. Malka went home to bed.",
         "Try either gear again. Bring the wren home or lose no tries to earn a star."}};
    unsigned k = p->watchfire;
    if (k & UPPER_STAMP)
        return trial + (k & RESCUE_FIRST ? 5 : 6);
    if (k & LOWER_STAMP)
        return trial + (p->lastTrip ? 4 : k & ROAD_CLEAR ? 2 : 3);
    return trial + (p->whiteTrip ? 1 : 0);
}

const Task *practiceTask(const Save *p, int quest) {
    if (quest != Q_WATCHFIRE || !practiceOpen(p) || (p->watchfire & UPPER_STAMP))
        return NULL;
    const Task *t = &practiceChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}

const char *practiceHint(const Save *p, int quest) {
    if (quest != Q_WATCHFIRE || !practiceOpen(p))
        return NULL;
    const Task *t = practiceTask(p, quest);
    if (t) {
        switch (t->site) {
        case WEST_FLUE:
            return "In the First Furnace, take the chimney left of the shift board up to the "
                   "court.";
        case BRASS_CRADLE:
            return "Ride the brass cradle from the relay room to the palace court.";
        case COURT_RISE:
            return "Take the far stair behind the bakery pipe. Both gears still turn.";
        case BACK_CHAIN:
            return "Climb the chain back to the court. Take the far stair to the gears.";
        case RING_DESCENT:
            return "Climb down the stair by the speaking table to reach the upper gear.";
        case LOWER_RISE:
            return "Climb the far stair to the upper gear. There's a bench and a rail up there "
                   "too.";
        case UPPER_OUT:
            return "Down the near stair to the lower gear. Try either lesson there first.";
        }
    }
    return practiceChapter(p)->hint;
}

const char *practiceAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (!practiceOpen(p))
        return NULL;
    unsigned k = p->watchfire;
    if (site == MALKA && p->tracked == Q_WATCHFIRE) {
        if (k & WINTER_FRAME)
            return "My mother cut those branches from the orchard gates. I see you've put them to "
                   "work again.";
        if (k & UPPER_STAMP)
            return "Do you know what I did with my first day off? I woke at four. Then I went back "
                   "to sleep.";
        return "I could do with a second watch. Up the chimney, up the far stair. My sled is at "
               "the blue bench. The empty armor is at the red rail. You choose.";
    }
    return NULL;
}

void takeStamp(Game *g, bool red, bool honors) {
    Save *p = &g->p;
    bool high = p->area == UPPER_GEAR;
    if (!practiceOpen(p) || (!high && p->area != LOWER_GEAR) ||
        (high && !(p->watchfire & LOWER_STAMP)))
        return;
    unsigned bit = (red ? FORGE_CLEAR : ROAD_CLEAR) << (high ? 2 : 0);
    unsigned star = bit << 4;
    unsigned old = p->watchfire;
    unsigned changed = bit | (honors ? star : 0);
    if (high && !red && !(old & UPPER_STAMP))
        changed |= RESCUE_FIRST;
    int before = p->xp;
    if (changed & ~old) {
        p->watchfire |= changed;
        if (!(old & bit))
            gainExperience(p, high ? 90 : 55);
        g->save = 1;
    }
    Palace *w = &g->palace;
    w->lesson.award = !(old & bit);
    w->lesson.star = honors && !(old & star);
    w->result = p->xp - before;
    w->mode = WATCH_RESULT;
    w->advice = 0;
    w->age = 0;
    g->sound = changed & ~old ? TRUE_NOTE : CHIME;
}

void practiceInput(Game *g, unsigned h) {
    Palace *w = &g->palace;
    if (w->mode == WATCH_MARKS) {
        if (h & (A | B | X)) {
            w->mode = w->row;
            g->sound = UI;
        }
    } else if (w->mode == WATCH_RESULT) {
        if (h & (A | B))
            palaceLeave(g);
        else if (h & Y) {
            w->advice = !w->advice;
            g->sound = UI;
        }
    } else if (w->mode == BELL_FOUNDRY || w->mode == FRAME_BENCH)
        lostFound(g, h);
    else
        rescueInput(g, h);
}
