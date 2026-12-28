#include "game.h"

// Goals belong to the story. Take the closest working entrance from
// the room the player actually chose. The lift is a known way back
// only after seeing the table from above.
enum {
    BY_THE_BOARD,
    BY_THE_KEYS,
    LOFT_HOT,
    BREAD_HOT,
    LINEN_HOT,
    TO_FIRST,
    TO_SECOND,
    TO_THE_TABLE,
    TIME_TO_EAT,
    OUR_WINDOWS,
    OUR_WATCH
};

static const Chapter house[] = {
    {1,
     {0, WEST_FLUE, "Climb the chimney"},
     "Both keys turn. The tower has no front door. We have to go in from below.",
     "In the First Furnace, climb the chimney left of the shift board. Or take the relay cradle."},
    {1,
     {0, BRASS_CRADLE, "Take the cradle"},
     "Malka has sent a cradle for the workers. It goes to the palace.",
     "In the relay room, take the brass cradle opposite the key board."},
    {1,
     {0, LOFT_PIPE, "Rope loft pipe"},
     "I can see the table overhead. The houses share six fires. The loft has more than two.",
     "At the rope loft pipe send a fire to a room with one. Give each room two to lower the "
     "stair."},
    {1,
     {0, BREAD_PIPE, "Bakery pipe"},
     "I can see the table overhead. The houses share six fires. The bakery has more than two.",
     "At the bakery pipe send a fire to a room with one. Give each room two to lower the stair."},
    {1,
     {0, LINEN_PIPE, "Linen room pipe"},
     "I can see the table overhead. The houses share six fires. The linen room has more than two.",
     "At the linen pipe send a fire to a room with one. Give each room two to lower the stair."},
    {1,
     {0, LOWER_CREW, "Crews or red rail"},
     "The stair beyond the bakery is down. The lower regulator has four beats.",
     "Go up. Work with the crews on the left. Or defend the valves at the red rail on the right."},
    {1,
     {0, UPPER_CREW, "Crews or red rail"},
     "A second gear. A fifth tooth. The two stairways meet above it.",
     "Take the far stair. I can work with the crews or try the red rail, even if I switched."},
    {1,
     {0, SPEAKING_TABLE, "Speak for the fires"},
     "All three lines are clear. The key to the shutoff is on the table, under a glove.",
     "Use the table on the glass floor. Read both offers. I can leave before I sign."},
    {1,
     {0, BREAD_STOOL, "Sit with Winnow"},
     "There is no more work for me here. Somebody has saved me a seat.",
     "Back in Ashbank, sit on the stool in front of Winnow's bakery. Stay for breakfast."},
    {0,
     {0, -1, "A fire in each street"},
     "Each district keeps its own fire. In a cold week we promise each other hot bricks.",
     "The stool by the bakery is mine. I can ride the brick cart to the drying room at work time."},
    {0,
     {0, -1, "The public hearth"},
     "A common fire. It takes two stewards now to shut off a street. The watch runs all night.",
     "The stool by the bakery is mine. I can go up to the speaking table with the watch."}};

const Chapter *palaceChapter(const Save *p) {
    unsigned k = p->palace;
    if (!k)
        return house + (p->area == RELAY_ROOM || p->area == HIGH_WALK ? BY_THE_KEYS : BY_THE_BOARD);
    if (k & DAWN_PLATE)
        return house + (k & STREET_FIRES ? OUR_WINDOWS : OUR_WATCH);
    if (k & FAMILY_FIRE)
        return house + TIME_TO_EAT;
    if (palaceMethod(k, true))
        return house + TO_THE_TABLE;
    if (palaceMethod(k, false))
        return house + TO_SECOND;
    if ((k & FLUE_STATE) == FIRES_EVEN)
        return house + TO_FIRST;
    for (int i = 0; i < 3; i++)
        if (palaceFire(p, i) > 2)
            return house + LOFT_HOT + i;
    return house + TO_FIRST;
}

const Task *palaceTask(const Save *p, int q) {
    if (q != Q_WINTER || !palaceOpen(p) || (p->palace & DAWN_PLATE))
        return NULL;
    // The traveler chose the chain. On arrival show the reason to be
    // here, without making the tool a condition for leaving or climbing.
    static const Task weight = {0, HANG_WEIGHT, "Optional plummet"};
    if (p->area == PLUMB_CELLAR && !(p->palace & PLUMMET) && !palaceMethod(p->palace, true))
        return &weight;
    static const Task down = {0, PALACE_DOWN, "Lift to the court"};
    static const Task up = {0, PALACE_LIFT, "Lift to the table"};
    const Task *t = &palaceChapter(p)->task;
    int dest = sites[t->site].area;
    if (dest == p->area)
        return t;
    if (p->area == WINTER_TABLE && dest == ASHBANK)
        return &down;
    if (p->area == WINTER_COURT && dest == WINTER_TABLE && (p->palace & SEEN_TABLE))
        return &up;
    return roadTo(p->area, dest);
}

const char *palaceHint(const Save *p, int q) {
    if (q != Q_WINTER || !palaceOpen(p))
        return NULL;
    const Task *t = palaceTask(p, q);
    if (t) {
        switch (t->site) {
        case WEST_FLUE:
            return house[BY_THE_BOARD].hint;
        case BRASS_CRADLE:
            return house[BY_THE_KEYS].hint;
        case HANG_WEIGHT:
            return "Try the weight by the little stoves for an early warning. Or climb the chain "
                   "to go back.";
        case BACK_CHAIN:
            return "Take the chain back to the court. The gears are up the far stair.";
        case PALACE_DOWN:
            return "Ride the lift beside the glass floor. Take the chimney down to the works.";
        case PALACE_LIFT:
            return "The lift near the chimney is down. Take it up to the speaking table.";
        case FLUE_OUT:
            return "Climb down the chimney. Cross the First Furnace to the steps up to Kiln Yard.";
        case LOWER_CREW:
            return "Match four beats at the crew bench. Or try the red rail. Leave either to "
                   "switch.";
        case UPPER_CREW:
            return "Match five beats at the crew bench. Or defend the valves at the red rail.";
        case COURT_RISE:
            return "The stair has come down behind the bakery pipe. Take it up.";
        case LOWER_RISE:
            return "The lower gear turns. Climb the far stair to the upper gear.";
        case UPPER_RISE:
            return "The upper gear turns. Climb the far stair to the speaking table.";
        }
    }
    return palaceChapter(p)->hint;
}
