#include "game.h"

// The two houses can answer in either order. Journal prose describes
// evidence in the traveller's hands, even after leaving the mountain.
const Chapter *orbitChapter(const Save *p) {
    static const Chapter stair = {SAW_ORRERY,
                                  {0, SUN_DAIS, "Down the stair under the sun"},
                                  "A child's no stopped the king. The seal has opened over a "
                                  "stair. Who kept watch once the guards had gone?",
                                  "In the great hall of the Last Watch, go up the steps to the "
                                  "sun. Press A at the seal, then Y to go below."};
    static const Chapter tide = {
        BOTH_WEST,
        {0, TIDE_COLUMN, "Bring light to the cistern"},
        "The kingdom measured dawn in hours. Below the hall there's a machine so big the mountain "
        "has to wear it like a hat. Can it still tell time?",
        "West of the Hanging Sky, two shutters shine on the glass. Cross the beams on the diamond "
        "and the wave. Stand still on each one."};
    static const Chapter west = {
        BOTH_WEST,
        {0, TIDE_COLUMN, "Fill both wells of light"},
        "One bright coal has found a lamp. The other half of the sky is still dark. Water runs "
        "through the west wall.",
        "The west wheel moves the blue line. The south wheel moves the gold one. Stand where they "
        "cross on each sign. A shadow can help."};
    static const Chapter east = {
        BOTH_EAST,
        {0, RISE_ANVIL, "Find the lamplighter's fire"},
        "Through the eastern door I can hear someone breathing hard. The whole sky shakes. Could "
        "it be a pair of bellows?",
        "In the east house put your shadow on the brass footprint. Take a coal up the slope, or "
        "still the wind with the high windlass first."};
    static const Chapter wick = {
        FIRED_LAMP,
        {0, RISE_SPARK, "Bring a coal to the high lamp"},
        "The forge is hot. The air below the lamp whistles like the mouth of a kettle. A coal "
        "might make it through between the gusts.",
        "Press A to take a coal. On the way up, go left through the first gap, right through the "
        "second. Or turn the windlass on the top left."};
    static const Chapter wheel = {FIRED_POST,
                                  {0, SKY_DIAL, "Give the sky its fifth fire"},
                                  "A sheet of glass. A wave. A hammer. A wick. All four have "
                                  "answered. Up in the Hanging Sky there is a great folded wing.",
                                  "Read the star chart near the stair to the great hall. The "
                                  "dragon needs the sunrise. The smith needs a place for a thumb."};
    static const Chapter record = {
        0,
        {0, -1, "A dragon took the last watch"},
        "Twelve guards went down the road to the barley. In their place the dragon post left a "
        "print big enough to stand in.",
        "The two houses share a post chute. One of the riders left a satchel up there."};
    unsigned w = p->skyworks;
    if (!(w & SAW_ORRERY))
        return &stair;
    if (w & FIRED_POST)
        return &record;
    bool river = (w & BOTH_WEST) != BOTH_WEST, coal = (w & BOTH_EAST) != BOTH_EAST;
    if (coal && (!river || p->area == EMBER_RISE || ((w & FIRED_SMITH) && p->area != TIDE_GLASS)))
        return (w & FIRED_SMITH) ? &wick : &east;
    if (river)
        return coal ? &tide : &west;
    return &wheel;
}

static const Task *cisternTask(const Save *p) {
    static const Task row = {0, TIDE_ROW, "Slide the west shutter"};
    static const Task column = {0, TIDE_COLUMN, "Slide the south shutter"};
    static const Task diamond = {0, GLASS_STEP, "Stand on the diamond"};
    static const Task river = {0, WAVE_STEP, "Stand on the wave"};
    unsigned w = p->skyworks;
    int i = w & FIRED_GLASS ? 1 : 0;
    if (!(w & FIRED_RIVER) && beamFire(w) == FIRED_RIVER)
        i = 1;
    if (skyWheel(w, SKY_COL) != starWells[i].x)
        return &column;
    if (skyWheel(w, SKY_ROW) != starWells[i].z)
        return &row;
    return i ? &river : &diamond;
}

const Task *skyTask(const Game *g, int quest) {
    const Save *p = &g->p;
    unsigned w = p->skyworks;
    static const Task stairs = {0, SUN_DAIS, "A then Y under the sun"};
    static const Task books = {0, INK_EAST, "Go east to the great hall"};
    static const Task loft = {0, TINY_BOOTS, "A then Y by the boots"};
    static const Task rise = {0, SKY_EAST, "East to the lamplighter"};
    static const Task tide = {0, SKY_WEST, "West to the cistern"};
    static const Task letter = {0, LOFT_LEFT, "West to the cistern"};
    static const Task passage = {0, LOFT_RIGHT, "East to the lamps"};
    static const Task table = {0, SKY_LOG, "Read the star chart"};
    static const Task wick = {0, RISE_WICK, "Light the lamp upstairs"};
    static const Task coal = {0, RISE_SPARK, "Take a coal from the forge"};
    static const Task print = {0, RISE_ANVIL, "R1 on the brass footprint"};
    static const Task exit[] = {{0, SKY_STAIRS, "Up to the great hall"},
                                {0, TIDE_OUT, "Return to the Hanging Sky"},
                                {0, RISE_OUT, "Return to the Hanging Sky"},
                                {0, LOFT_LADDER, "Climb to Twelve Beds"}};
    static const Task back = {0, DIAL_RETURN, "South to the sky wheel"};
    static const Task lift = {0, WELL_LIFT, "Lift to the court"};
    if (quest == Q_VESPER && !(p->keeper & COURT_SIGNAL))
        return vesperTask(g);
    if (p->area == MERIDIAN)
        return &back;
    if (p->area == HOURWELL)
        return &lift;
    bool west = (w & BOTH_WEST) != BOTH_WEST, east = (w & BOTH_EAST) != BOTH_EAST;
    if (!inSkyworks(p->area)) {
        if (w & FIRED_POST)
            return hallGoal(g, Q_ORBITS);
        if (p->area == GREAT_HALL)
            return &stairs;
        if (p->area == WATCH_MESS && (w & POST_OPEN) && (east || west))
            return &loft;
        if (p->area == SCRIPTORIUM)
            return &books;
        return hallGoal(g, Q_ORBITS);
    }
    if (quest != Q_ORBITS || (w & FIRED_POST))
        return exit + (p->area - ORRERY);
    switch (p->area) {
    case POST_LOFT:
        return !west && east ? &passage : &letter;
    case TIDE_GLASS:
        if (west)
            return cisternTask(p);
        return exit + 1;
    case EMBER_RISE:
        if (!east)
            return exit + 2;
        if (g->vault.coal)
            return &wick;
        return (w & (STORED_WIND | FIRED_SMITH)) ||
                       (g->shade.set && onAnvil(g->shade.foot.x, g->shade.foot.z))
                   ? &coal
                   : &print;
    default:
        if (west && !(east && (w & FIRED_SMITH)))
            return &tide;
        if (east)
            return &rise;
        return w & READ_SKY ? &orbitChapter(p)->task : &table;
    }
}

const char *skyHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (quest == Q_VESPER && !(p->keeper & COURT_SIGNAL))
        return vesperHint(g);
    switch (skyTask(g, quest)->site) {
    case DIAL_RETURN:
        return "Take the gold door behind the white line. It leads back up to the sky wheel.";
    case WELL_LIFT:
        return "The open cage below the well's east wall goes straight to the court.";
    case HALL_OUT:
    case MESS_OUT:
    case INK_OUT:
    case SHIELD_OUT:
        return hallHint(g, Q_ORBITS);
    case SUN_DAIS:
    case HALL_DOOR:
        return "Take the tall east door in the court. Climb to the sun, read the seal with A and "
               "press Y to go down.";
    case TINY_BOOTS:
        return "At the little boots under a bed, press A and then Y. The ladder drops into the "
               "post room.";
    case LOFT_LADDER:
        return "Follow the gold rungs at the north wall. The ladder leads under a bed in the mess.";
    case SKY_STAIRS:
        return "Take the gold arch in the south wall to the great hall. Your work will keep.";
    case RISE_OUT:
    case TIDE_OUT:
        return "The gold door on the lower floor opens into the Hanging Sky. Look for a pair of "
               "rings.";
    case TIDE_COLUMN:
    case TIDE_ROW:
        return "Turn a wheel with Left or Right. Stop the line on the sign you want with A. The "
               "other wheel moves the second line.";
    case WAVE_STEP:
    case GLASS_STEP:
        return "Stand still in both beams for a moment. You can also leave a shadow there and turn "
               "the wheels yourself.";
    case RISE_SPARK:
        return "Press A at the forge. Keep to the still air. You can stop the wind at the wheel "
               "above or come back for another coal.";
    default:
        return orbitChapter(p)->hint;
    }
}
