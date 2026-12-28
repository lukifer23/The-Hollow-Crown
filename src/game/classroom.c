#include "memories.h"

// The river route, the family's quilt and this page are independent.
// Seeing the house, copying the keel or hanging the glass are all leads.
bool schoolKnown(const Save *p) {
    return (p->placesRead & (1 << SHAREHOUSE)) || (p->lark & KEEL_PRINT) || schoolGlass(p);
}

bool schoolValid(const Save *p) {
    _Static_assert(GLASS_BITS == 12, "profile tag 235");
    if ((unsigned)p->lark >= (1u << GLASS_BITS))
        return false;
    if (p->tracked == Q_WINDOW && !hasLead(p, Q_WINDOW) && !schoolKnown(p))
        return false;
    if ((p->area == SCHOOLROOM || (p->lark & CHALK_MAP)) && !(p->placesRead & (1 << SHAREHOUSE)))
        return false;
    if ((p->lark & KEEL_PRINT) && !(p->placesRead & (1 << BARGE)))
        return false;
    if ((p->lark & ~BOTH_TRACES) && (p->lark & BOTH_TRACES) != BOTH_TRACES)
        return false;
    return !(p->lark & EIGHTH_LIGHT) || litRings(p) == SHUTTERS;
}

int classLead(const Save *p) {
    return (p->lark & BOTH_TRACES) == CHALK_MAP ? BARGE : SHAREHOUSE;
}

const Chapter *classChapter(const Save *p) {
    static const Chapter slate = {
        CHALK_MAP,
        {0, LARK_SLATE, "Read the blackboard"},
        "Seven open books. Eight stops on the rim. A stick of blue chalk lies under the "
        "window.",
        "Face the west wall, left of the round window. Look for a bird drawn in blue chalk."};
    static const Chapter arrival = {CHALK_MAP,
                                    {0, CLASS_TARGET, "Enter Willowwood School"},
                                    "Seven children left Osier. Who tied the eighth knot in the "
                                    "blue cord? The answer might be in the house in the trees.",
                                    "Look northwest of Brindlewick. At the school, press A then X. "
                                    "If someone answers, use Y to read the door first."};
    static const Chapter stamp = {KEEL_PRINT,
                                  {0, CLASS_TARGET, "Read the last barge"},
                                  "Miss Lark drew a bird on the board. She hid its parcel "
                                  "where she once stood to count her pupils.",
                                  "Cross to the southwest bank. At the barge, press A then Y. If "
                                  "Jory answers, use Y to inspect the boat first."};
    static const Chapter home = {EIGHTH_LIGHT,
                                 {0, CLASS_TARGET, "Back to the round window"},
                                 "The missing parcel is a little key! A shaft of "
                                 "light runs right through the middle.",
                                 "At the school door, press A then X to go in. Look for "
                                 "the round glass on the far wall."};
    static const Chapter open = {
        EIGHTH_LIGHT,
        {0, ROSE_GLASS, "Line up the glass"},
        "Seven small lamps. One dark pane. The light starts in the middle. Turn "
        "the three rings to carry it to the bird.",
        "Start at the gold hub. Join the bright ends of the line, one "
        "ring at a time. Y suggests a turn. A lights the lamp."};
    static const Chapter after = {0,
                                  {0, -1, "A place at the school"},
                                  "Seven little voices called back 'Eight!' Now Miss Lark has a "
                                  "window of her own. A wooden bird can carry parcels for you.",
                                  "The school cupboard shares supplies with your cottage. You can "
                                  "use it even before you get a house. Look outside after dark."};
    if (p->lark & EIGHTH_LIGHT)
        return &after;
    if (!(p->lark & CHALK_MAP))
        return p->area == SCHOOLROOM ? &slate : &arrival;
    if (!(p->lark & KEEL_PRINT))
        return &stamp;
    return p->area == SCHOOLROOM ? &open : &home;
}

const Task *classTask(const Save *p, int quest) {
    static const Task door = {0, CLASS_EXIT, "Out to Willowwood"};
    static const Task barge = {0, CLASS_EXIT, "Outside to the barge"};
    if (p->area == SCHOOLROOM) {
        if (quest != Q_WINDOW || (p->lark & EIGHTH_LIGHT))
            return &door;
        return classLead(p) == BARGE ? &barge : &classChapter(p)->task;
    }
    return p->area == FIELD ? &classChapter(p)->task : roadTo(p->area, FIELD);
}

const char *classHint(const Save *p, int quest) {
    int id = classTask(p, quest)->site;
    if (id == CLASS_EXIT && quest != Q_WINDOW)
        return "The red door on the south wall leads out to Willowwood.";
    if (p->area == SCHOOLROOM && id == CLASS_EXIT && !(p->lark & EIGHTH_LIGHT))
        return "Leave by the red door. The last barge lies across the river, far to the southwest.";
    return classChapter(p)->hint;
}

void enterClass(Game *g) {
    if (g->page != WAYSIDE || g->p.area != FIELD || g->inspected != SHAREHOUSE)
        return;
    enter(g, SCHOOLROOM, 0, -3.84f);
    g->page = PLAY;
    leadQuest(g, Q_WINDOW);
    note(g, "Willowwood School");
}

void rubKeel(Game *g) {
    if (g->page != WAYSIDE || g->p.area != FIELD || g->inspected != BARGE)
        return;
    Save *p = &g->p;
    bool first = !(p->lark & KEEL_PRINT);
    p->lark |= KEEL_PRINT;
    if (first) {
        leadQuest(g, Q_WINDOW);
        g->save = 1;
        g->sound = RUSTLE;
    }
    g->school.keel = !g->school.keel;
}

const char *keelNote(const Save *p) {
    const char *msg =
        p->lark & EIGHTH_LIGHT ? "The whole bird has turned gold. The lamp "
                                 "up at the school is shining all the way down here."
        : p->lark & CHALK_MAP
            ? "You press paper to the brass. A little key! It fits in the beak of the "
              "bird on the board. Try the round window."
            : "A brass mark low on the hull. You rub it onto paper. A bird carrying a "
              "key. 'Miss Lark, Willowwood School.'";
    return msg;
}

const char *classVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case CLASS_EXIT:
        enter(g, FIELD, waymarks[SHAREHOUSE].x, waymarks[SHAREHOUSE].z - 6.52f);
        note(g, "Willowwood");
        return NULL;
    case LARK_SLATE:
        if (!(p->lark & CHALK_MAP)) {
            p->lark |= CHALK_MAP;
            leadQuest(g, Q_WINDOW);
            g->save = 1;
            g->sound = RUSTLE;
        }
        if ((p->lark & EIGHTH_LIGHT) && picnicReady(p->picnic))
            return "Seven thumbprints. 'Miss Lark. We counted you every time.' Below a drawing "
                   "of a button, four little pawprints have signed up for geography.";
        if (p->lark & EIGHTH_LIGHT)
            return "Seven thumbprints, all in different colors. A message in the dust. "
                   "'Miss Lark. We counted you every time.'";
        if (p->lark & KEEL_PRINT)
            return "The mark from the keel fits Miss Lark's drawing. A bird with a little key. "
                   "Three circles around it, just like the window.";
        return "A bird in blue chalk. You copy it. 'What does it carry? Look on the side of "
               "our last boat.' Signed, Miss Lark.";
    case ROSE_GLASS:
        if (p->lark & EIGHTH_LIGHT)
            return "A warm pane of honey glass. In the middle of the bird's wing, a tiny door "
                   "shows a cupboard at the other end of the valley.";
        if (!(p->lark & CHALK_MAP))
            return "Three rings. Eight stops. Scraps of blue chalk are caught in the seams. A "
                   "matching mark is on the blackboard.";
        if (!(p->lark & KEEL_PRINT))
            return "A bird with an empty beak. The board says to try the last barge for "
                   "the missing parcel.";
        g->school = (SchoolView){0};
        g->school.ring = litRings(p) % SHUTTERS;
        g->page = ROSE_WINDOW;
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case CLASS_PANTRY:
        if (!(p->lark & EIGHTH_LIGHT))
            return "One door has no handle. A carved bird holds the key. 'When the "
                   "window wakes, so will I.'";
        openPantry(g);
        return NULL;
    }
    return NULL;
}
