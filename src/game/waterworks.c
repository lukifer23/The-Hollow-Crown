#include "game.h"

bool worksValid(const Save *p) {
    int w = p->works;
    if (!(w & UNDER_MILL))
        return !w && !p->skiff && !inWorks(p->area) &&
               (p->tracked != Q_WORKS || hasLead(p, Q_WORKS));
    if (!(p->placesRead & ((1 << SPLIT_MILL) | (1 << FOUNTAIN_HEAD))) || !legalLock(p->skiff))
        return false;
    if ((w & RAIN_RUNNING) && !(w & DRIFT_LIFTED))
        return false;
    if (p->skiff % POOLS == POST_POOL && !(w & POST_DELIVERED))
        return false;
    if (p->skiff % POOLS == DEN_POOL && !(w & PURL_FREE))
        return false;
    if ((p->area == FLOODGATE || (w & (ROLL_READ | BRIDGE_STEPS))) && !floodUnlocked(p))
        return false;
    if ((w & MILL_FLOW) == MILL_FLOW || ((w & MILL_FLOW) && !(w & ROLL_READ)))
        return false;
    return !(w & BED_PICKED) || (w & GANNET_FLOW);
}

const char *millEntrance(const Save *p, int mark) {
    switch (mark) {
    case SPLIT_MILL:
        return "Y   Under the wheel";
    case FOUNTAIN_HEAD:
        return "Y   Behind the falls";
    case DRY_SPAN:
        if (p->works & BRIDGE_STEPS)
            return "Y   To Branch House";
        break;
    case OSIER:
        if (p->works & OSIER_FLOW)
            return "Y   Fish at the school";
        break;
    case GOLDEN_MILL:
        if (p->works & GANNET_FLOW)
            return p->works & BED_PICKED ? "Blooms at dawn" : "Y   Pick two blooms";
        break;
    }
    return NULL;
}

static void arrive(Game *g, int area, float x, float z, float yaw) {
    enter(g, area, x, z);
    g->face = g->p.yaw = yaw;
    if(area==PUMP_HALL || area==FLOODGATE) g->pitch=.109f;
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
    follow(g);
    note(g, places[area].name);
}

void downMill(Game *g) {
    Save *p = &g->p;
    if (!millEntrance(p, g->inspected))
        return;
    dismount(g);
    if (g->inspected == OSIER) {
        g->page = PLAY;
        cast(g);
        return;
    }
    if (g->inspected == GOLDEN_MILL) {
        g->page = PLAY;
        if (p->works & BED_PICKED)
            note(g, "New blooms at sunrise");
        else if (!changeStock(p, STARBLOOM, 2))
            note(g, "Make room for two starblooms");
        else {
            note(g, "Gannet Farm   /   Two starblooms");
            p->works |= BED_PICKED;
            g->sound = CHIME;
            g->save = 1;
        }
        return;
    }
    if (!(p->works & UNDER_MILL)) {
        p->works |= UNDER_MILL;
        trackQuest(g, Q_WORKS);
    }
    if (g->inspected == SPLIT_MILL)
        arrive(g, PUMP_HALL, 0, -10, 0);
    else if (g->inspected == FOUNTAIN_HEAD)
        arrive(g, RAIN_STAIR, 0, 10, PI);
    else
        arrive(g, FLOODGATE, 8, 0, -PI / 2);
}

static void progress(Game *g, int fact, int xp) {
    g->p.works |= fact;
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = CHIME;
}

const char *worksVisit(Game *g, int site) {
    Save *p = &g->p;
    int w = p->works;
    switch (site) {
    case MILL_UP:
        arrive(g, FIELD, 152, 46, PI * .5f);
        break;
    case VEIL_UP:
        arrive(g, FIELD, 193.6f, 61, PI);
        break;
    case SPAN_UP:
        if (!(w & BRIDGE_STEPS))
            progress(g, BRIDGE_STEPS, 4);
        arrive(g, FIELD, 128, -18, PI);
        note(g, "Bridge of Reeds   /   A then Y to return");
        break;
    case LOCK_DOOR:
        arrive(g, PAPER_LOCK, 0, -10.74f, 0);
        break;
    case STAIR_DOOR:
        arrive(g, RAIN_STAIR, 0, -10, 0);
        break;
    case STAIR_BACK:
        arrive(g, PUMP_HALL, 8, 0, -PI / 2);
        break;
    case LOCK_BACK:
        arrive(g, PUMP_HALL, -8, 0, PI / 2);
        break;
    case SEAL_BACK:
        arrive(g, PUMP_HALL, 0, 10, PI);
        break;
    case HEART_PUMP:
        if (w & MILL_FLOW)
            return "The pump ticks once for every beat of your heart. Lay a hand on the pipe and "
                   "you can hear someone turning pages.";
        if (floodUnlocked(p))
            return "Two seals shine on the north gate. The little boat has a letter in it. It "
                   "smells of ink and wet wool.";
        return "A star for the school post. A moon for the tide. A note on the nose says "
               "'School business first. Crown business second.'";
    case ROYAL_SEAL:
        if (!floodUnlocked(p))
            return w & RAIN_RUNNING ? "One seal left. West to the Paper Lock. A paper boat must "
                                      "reach the school post."
                   : w & POST_DELIVERED
                       ? "One seal left. Go east up the Rain Stair. Set the river running again."
                       : "Two dry seals. Send the school post through the west lock. Open the "
                         "intake up the east stair. Either one can come first.";
        arrive(g, FLOODGATE, 0, -10, 0);
        break;
    case DRIFTWOOD:
        if (w & DRIFT_LIFTED)
            return "An empty net. The broken oar bears seven little handprints. One has a thumb on "
                   "the wrong side.";
        progress(g, DRIFT_LIFTED, 5);
        return "You lift a broken oar out of the net. A chain on the other bank jerks loose! "
               "Follow it up to the brass wheel.";
    case EAST_WHEEL:
        if (!(w & DRIFT_LIFTED))
            return "It sticks halfway. A chain under the water runs downhill to a tangle of wood "
                   "on the east bank.";
        if (w & RAIN_RUNNING)
            return "Fresh water for the pump. In the spray you hear the slow, low note of an "
                   "enormous bell.";
        progress(g, RAIN_RUNNING, 9);
        g->sound = SPLASH;
        return w & POST_DELIVERED
                   ? "The pump coughs, then roars. Both seals shine! Go north in the Pump Gallery."
                   : "The pump coughs, then roars. One more seal. There's a paper boat west of the "
                     "pump.";
    case HELM:
        g->pilot = (Helmsman){.from = p->skiff};
        g->page = LOCK_PILOT;
        break;
    case PURL_DEN:
        if (w & PURL_FREE)
            return "A wet trail leads up to the mill. The otter left a little pile of smooth "
                   "stones here. Each is shaped like a heart.";
        return "An otter! Her collar reads Purl. She tugs at a cord on the high blue dock. Sail "
               "the boat through the Den to trip the latch.";
    case POST_STAMP:
        return w & POST_DELIVERED
                   ? "Mum, the boat ran aground under the bridge! We forgot our clogs in the "
                     "rush. A cart took all seven of us on to the new school.  - Nell"
                   : "A slot the width of a folded letter. On the other side someone has left a "
                     "tiny school desk, with a fresh sheet of paper.";
    case SCHOOL_ROLL:
        if (!(w & ROLL_READ))
            progress(g, ROLL_READ, 10);
        return "Osier School. Seven children out by cart. By order of the palace, turn the river "
               "aside. Send the bell down the empty channel. No witnesses.";
    case CHANNEL_FORK:
        if (!(w & ROLL_READ))
            return "You need a seven-toothed key. A row of little brass bookmarks shines on the "
                   "desk in the northwest corner.";
        if (w & GANNET_FLOW)
            return "Water rushes into the farm pipe. Every morning two starblooms open under the "
                   "red sails at Gannet Farm.";
        if (w & OSIER_FLOW)
            return "Water washes the silt away from the old school landing. The trout can swim "
                   "right up to Osier again.";
        g->row = 0;
        g->pilot = (Helmsman){0};
        g->page = WATER_CHOICE;
        break;
    }
    return NULL;
}

void channelInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (!h)
        return;
    g->sound = UI;
    if (h & (B | SELECT | START)) {
        if (h == B && g->pilot.confirm)
            g->pilot.confirm = false;
        else
            g->page = PLAY;
        return;
    }
    if (h & (UP | DOWN | LEFT | RIGHT)) {
        g->pilot.confirm = false;
        g->row ^= 1;
        return;
    }
    if (!(h & A))
        return;
    if (!g->pilot.confirm) {
        g->pilot.confirm = true;
        return;
    }
    if ((g->p.works & (ROLL_READ | MILL_FLOW)) != ROLL_READ) {
        g->page = PLAY;
        return;
    }
    progress(g, g->row ? OSIER_FLOW : GANNET_FLOW, 32);
    train(g, EXPLORING, 8);
    g->page = PLAY;
    g->sound = BELL;
    note(g, "East stair   /   A shortcut to the bridge");
}
