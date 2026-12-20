#include "game.h"

// The player can enter either wing first. The local goal follows the wing
// being explored, then the exit that leads toward the next unfinished task.
const Chapter *worksChapter(const Save *p) {
    static const Chapter drift = {DRIFT_LIFTED,
                                  {0, DRIFTWOOD, "Untangle the drift net"},
                                  "An oar has jammed the east intake. Somebody tried to cut it "
                                  "loose. The knife is the size of a child's finger.",
                                  "Find the drift net on the lower east bank. Follow the chain "
                                  "across the water to the wheel."};
    static const Chapter wheel = {
        RAIN_RUNNING,
        {0, EAST_WHEEL, "Open the rain intake"},
        "Seven little hands on an oar. The pump is waiting for a drink.",
        "Walk round either end of the channel. Turn the wheel high on the west bank."};
    static const Chapter sail = {POST_DELIVERED,
                                 {0, HELM, "Sail to the school post"},
                                 "The pump needs two seals. One belongs to the river. The other "
                                 "belongs to a school that went missing from the maps.",
                                 "At the helm, move the paper boat between matching water levels. "
                                 "A turns a lift. Y shows the next move."};
    static const Chapter registerBook = {
        ROLL_READ,
        {0, SCHOOL_ROLL, "Read the school register"},
        "The paper boat says all seven left Osier together. Where did the river go? Someone kept "
        "the school register under lock and key.",
        "In the Branch House, look for the reading desk on the left. Seven bookmarks fit together "
        "to make a key."};
    static const Chapter choose = {MILL_FLOW,
                                   {0, CHANNEL_FORK, "Choose a waterway"},
                                   "The palace sent a bell down an empty river. The pumps can now "
                                   "feed one channel. What would the children have picked?",
                                   "Take the key to the river compass. Read both choices. A twice "
                                   "confirms a permanent change. B backs out."};
    static const Chapter farm = {0,
                                 {0, -1, "Water for the fields"},
                                 "The split wheel turns again. Under the windmill at Gannet Farm, "
                                 "a bed of starblooms has sprung up in the new water.",
                                 "Press A then Y at Gannet Farm for two blooms every dawn. The "
                                 "east stair in the Branch House opens a way to the bridge."};
    static const Chapter osier = {0,
                                  {0, -1, "Water for the school"},
                                  "The split wheel turns again. In Osier the silt clears from the "
                                  "old school landing. Trout leap through the willow leaves.",
                                  "Press A then Y at the Osier ruin to fish. The east stair in the "
                                  "Branch House opens a way to the bridge."};
    int w = p->works;
    if ((p->area == PAPER_LOCK || (w & RAIN_RUNNING)) && !(w & POST_DELIVERED))
        return &sail;
    if (!(w & DRIFT_LIFTED))
        return &drift;
    if (!(w & RAIN_RUNNING))
        return &wheel;
    if (!(w & ROLL_READ))
        return &registerBook;
    if (!(w & MILL_FLOW))
        return &choose;
    return w & OSIER_FLOW ? &osier : &farm;
}

const Task *worksTask(const Save *p, int quest) {
    static const Task mill = {0, WORKS_TARGET, "A then Y at the split wheel"};
    static const Task retreat = {0, MILL_UP, "Up to the split wheel"};
    static const Task west = {0, LOCK_DOOR, "West to the Paper Lock"};
    static const Task east = {0, STAIR_DOOR, "East to the Rain Stair"};
    static const Task north = {0, ROYAL_SEAL, "North to the Branch House"};
    static const Task fromLock = {0, LOCK_BACK, "Back to the pump"};
    static const Task fromStair = {0, STAIR_BACK, "Down to the pump"};
    static const Task toBridge = {0, SPAN_UP, "Up to the Bridge of Reeds"};
    bool active = quest == Q_WORKS && !(p->works & MILL_FLOW);
    switch (p->area) {
    case FIELD:
        return &mill;
    case PUMP_HALL:
        if (!active)
            return &retreat;
        if (!(p->works & RAIN_RUNNING))
            return &east;
        return floodUnlocked(p) ? &north : &west;
    case RAIN_STAIR:
        if (!active || (p->works & RAIN_RUNNING))
            return &fromStair;
        break;
    case PAPER_LOCK:
        if (!active || (p->works & POST_DELIVERED))
            return &fromLock;
        break;
    case FLOODGATE:
        if (!active)
            return &toBridge;
        break;
    }
    return &worksChapter(p)->task;
}
const char *worksHint(const Save *p, int quest) {
    switch (worksTask(p, quest)->site) {
    case WORKS_TARGET:
        return "Take the lane northeast from the bridge over grass. Press A then Y near the split "
               "wheel or behind Greywater Veil.";
    case MILL_UP:
        return "Walk south round the pump and out under the gold arch.";
    case LOCK_DOOR:
        return "Follow the paper boat west of the pump. The helm is just inside the door.";
    case STAIR_DOOR:
        return "Head for the blue arch east of the pump. You can hear rushing water on the other "
               "side.";
    case ROYAL_SEAL:
        return "Both seals are lit. Walk around the pump to the door under the twin lights.";
    case LOCK_BACK:
        return "Pass the helm. The door in the south wall takes you to the Pump Gallery.";
    case STAIR_BACK:
        return "Follow the water downhill. Go through the gold arch at the foot of the slope.";
    case SPAN_UP:
        return "The stair at the east wall leads straight to the bridge over grass. You can also "
               "return south past the pump.";
    default:
        return worksChapter(p)->hint;
    }
}
