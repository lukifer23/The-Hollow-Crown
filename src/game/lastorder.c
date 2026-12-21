#include "game.h"

const Chapter *heronChapter(const Save *p) {
    static const Chapter wings = {SAW_HERON,
                                  {0, SKY_DIAL, "Follow the long toes"},
                                  "A dragon took the last watch. On the far side of her print I "
                                  "can make out the steps of a bird. Why did it need two guards?",
                                  "At the top of the Hanging Sky press A at the wheel, then Y. You "
                                  "can come back up any time."};
    static const Chapter fight[] = {
        {1,
         {0, MOON_SOCKET, "Return a beam at the moon"},
         "The astronomer made a heron to keep watch over the sun. Someone has put three royal "
         "locks on her wings.",
         "Stand on the west moon and tap R1. Step aside and let Vesper fire a single beam at your "
         "shadow. Or hit the lock just after she fires."},
        {1,
         {0, STAR_SOCKET, "Return a beam at the star"},
         "One clasp fell off. Under it someone has scratched a word into the brass. 'Let'.",
         "Hold L1 against the fan of light. Leave a shadow with R1 on the east star. Only the "
         "single beam will open a mirror."},
        {1,
         {0, SUN_SOCKET, "Return a beam at the sun"},
         "Two clasps loose. 'Let them'. Vesper folds her wings around the last one.",
         "Jump or guard the low wave. Put a shadow on the north sun with R1. You can also stand "
         "there holding L1 to turn back the beam."}};
    static const Chapter well = {HEARD_BOTH,
                                 {0, WELL_GATE, "Go north past the heron"},
                                 "'Let them sleep.' Vesper was holding on to an hour of dark. I "
                                 "hear two bells answering each other below.",
                                 "Follow the footprints to the north gate. The lift below takes "
                                 "you straight back to the court."};
    static const Chapter listen = {HEARD_BOTH,
                                   {0, RELIEF_BELL, "Listen to both bells at once"},
                                   "One bell was made to carry news to the palace. The other "
                                   "carried the king's answer. Can I make them talk?",
                                   "Tap R1 under either bell. Leave your shadow there and stand "
                                   "under the other bell until both of them ring."};
    static const Chapter send = {
        COURT_SIGNAL,
        {0, WING_SIGNAL, "Choose a signal for the road"},
        "The driver said every last passenger was safe. Why was the king still asking for the "
        "hour? The Watch kept one last signal for travelers.",
        "North of the well, compare the two levers with A. Choose gold wings for night or a horn "
        "for fog. Press Y to keep your choice."};
    static const Chapter gold = {0,
                                 {0, -1, "A wing over the road"},
                                 "All forty-three reached the barley. The palace kept asking for "
                                 "the hour. Now gold wings mark the way home.",
                                 "You can wear Vesper's mantle. Look for the lift in the southeast "
                                 "corner of the court if you want to hear the bells again."};
    static const Chapter brass = {
        0,
        {0, -1, "A voice in the fog"},
        "All forty-three reached the barley. The palace kept asking for the hour. Now a horn on "
        "the pass answers for the Watch.",
        "You can wear Vesper's mantle. The east side of the court has a lift back to the bells."};
    unsigned k = p->keeper;
    if (k & COURT_SIGNAL)
        return k & RAISED_WING ? &gold : &brass;
    if (k & HEARD_BOTH)
        return &send;
    if (!(k & SAW_HERON))
        return &wings;
    if (unbound(p) < FREE_WINGS)
        return fight + unbound(p);
    return (p->area == HOURWELL || (k & (HEARD_BARLEY | HEARD_THRONE | LIFT_OPEN))) ? &listen
                                                                                    : &well;
}

const Task *vesperTask(const Game *g) {
    const Save *p = &g->p;
    static const Task way[] = {{0, SKY_DIAL, "A then Y at the sky wheel"},
                               {0, TIDE_OUT, "Back to the Hanging Sky"},
                               {0, RISE_OUT, "Back to the Hanging Sky"},
                               {0, LOFT_LEFT, "Through the cistern"},
                               {0, WELL_GATE, "Go north past Vesper"}};
    static const Task lift = {0, COURT_LIFT, "Take the lift down"},
                      entry = {0, SUN_DAIS, "A then Y under the sun"},
                      side = {0, INK_EAST, "Go east to the hall"},
                      note = {0, WING_TRACT, "Read the astronomer's notes"},
                      other = {0, SUMMON_BELL, "Stand at the palace bell"},
                      driver = {0, RELIEF_BELL, "Stand at the barley bell"},
                      choose = {0, HORN_SIGNAL, "Choose the horn or wing"};
    if (p->area == FIELD && (p->keeper & LIFT_OPEN))
        return &lift;
    if (p->area == GREAT_HALL)
        return &entry;
    if (p->area == SCRIPTORIUM)
        return &side;
    if (!inSkyworks(p->area))
        return hallGoal(g, Q_VESPER);
    if (p->area == HOURWELL) {
        if (p->keeper & HEARD_BOTH)
            return p->x > 0 ? &choose : &heronChapter(p)->task;
        if (g->shade.set) {
            if (atMirror(RELIEF_BELL, g->shade.foot.x, g->shade.foot.z))
                return &other;
            if (atMirror(SUMMON_BELL, g->shade.foot.x, g->shade.foot.z))
                return &driver;
        }
        if ((p->keeper & (HEARD_BARLEY | HEARD_THRONE)) == HEARD_BARLEY)
            return &other;
        return &heronChapter(p)->task;
    }
    if (p->area == MERIDIAN && unbound(p) != FREE_WINGS) {
        if (!(p->keeper & READ_TRACT) && !seekingDawn(p))
            return &note;
        return &heronChapter(p)->task;
    }
    return way + (p->area - ORRERY);
}
const char *vesperHint(const Game *g) {
    const Save *p = &g->p;
    switch (vesperTask(g)->site) {
    case COURT_LIFT:
        return "The lift you opened from below is southeast of the sun in the court. Look for a "
               "blue circle.";
    case HALL_DOOR:
    case HALL_OUT:
    case MESS_OUT:
    case SHIELD_OUT:
        return hallHint(g, Q_VESPER);
    case SUN_DAIS:
    case INK_EAST:
        return "Climb to the high sun in the great hall. Press A, then Y to descend to the Hanging "
               "Sky.";
    case TIDE_OUT:
    case RISE_OUT:
    case LOFT_LEFT:
        return "Return by the gold door on the low floor of either house. Both lead to the Hanging "
               "Sky.";
    case SKY_DIAL:
        return "Go around the brass wing and up the north slope. Press A at the wheel, then Y.";
    case WING_TRACT:
        return "The notes are on a stand to the left of the entrance. Vesper cannot reach you "
               "behind the white line.";
    case WELL_GATE:
        return "Walk north past Vesper. There's a second door across the floor, beyond the sun "
               "mirror.";
    default:
        return heronChapter(p)->hint;
    }
}
