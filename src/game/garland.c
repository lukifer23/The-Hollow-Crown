#include "game.h"

bool southernMark(int mark) {
    return mark == BEELINE || mark == RELAY || mark == LONELY_BEECH;
}

bool garlandKnown(const Save *p) {
    return p->placesRead & ((1 << BEELINE) | (1 << RELAY) | (1 << LONELY_BEECH));
}

bool garlandValid(const Save *p) {
    _Static_assert(SOUTH_FRACTION == 16384 && FULL_WREATH == 4095 && FAMILY_RING == 7,
                   "Keep the bounds of tags 236..238 in sync");
    if (p->tracked == Q_GARLAND && !hasLead(p, Q_GARLAND) && !garlandKnown(p))
        return false;
    if (p->garland > HONEY_REST && !(p->placesRead & (1 << BEELINE)))
        return false;
    if (p->garland > HAWK_REST && !(p->placesRead & (1 << RELAY)))
        return false;
    if (p->garland > BEECH_REST && !(p->placesRead & (1 << LONELY_BEECH)))
        return false;
    if (p->garland < WAKING_WOOD && p->wreath)
        return false;
    if ((p->garland >= VOWS_ALIGHT) != (p->wreath == FULL_WREATH))
        return false;
    if (p->garland >= VOWS_ALIGHT)
        return p->hoof < MAIL_PERIOD;
    return !p->hoof || followsLane(p);
}

int sprigCount(const Save *p) {
    return __builtin_popcount((unsigned)p->wreath);
}

Point sprigAt(int i) {
    const Waymark *tree = waymarks + LONELY_BEECH;
    float a = i * (2 * PI / SPRIGS);
    return (Point){tree->x + sinf(a) * 4.66f, tree->z + cosf(a) * 4.66f};
}

int garlandMark(const Save *p) {
    return p->garland == HONEY_REST    ? BEELINE
           : p->garland <= HAWK_REST   ? RELAY
           : p->garland <= WAKING_WOOD ? LONELY_BEECH
                                       : -1;
}

Point garlandGoal(const Save *p) {
    if (p->garland == WAKING_WOOD) {
        Point best = {0};
        float nearest = 1e6f;
        for (int k = 0; k < SPRIGS; k++) {
            if (p->wreath & (1 << k))
                continue;
            Point at = sprigAt(k);
            float d = dist(at.x - p->x, at.z - p->z);
            if (d < nearest) {
                best = at;
                nearest = d;
            }
        }
        return best;
    }
    if (followsLane(p))
        return mailPoint(p->garland == SEEK_BEECH, p->hoof);
    int mark = garlandMark(p);
    if (mark < 0)
        return (Point){sites[JORY].x, sites[JORY].z};
    const Waymark *m = waymarks + mark;
    // Approach the clue from the path. The center may be a solid trunk.
    return p->garland == HONEY_REST  ? (Point){m->x + 2.8f, m->z + .9f}
           : p->garland == HAWK_REST ? (Point){m->x + 1.8f, m->z + 4.8f}
                                     : (Point){m->x - 1.5f, m->z - 3.6f};
}

const Chapter *garlandPage(const Save *p) {
    static const Chapter pages[] = {
        [HONEY_REST] =
            {1,
             {0, HART_TARGET, "Find the honey trail"},
             "A wedding bell in the hollow reeds. Who sent a white sunhart on a road nobody uses?",
             "Take the west fork south of town. Turn south before the river. Press A by the "
             "humming reeds, then X to call Mallow."},
        [SEEK_HAWK] = {1,
                       {0, HART_TARGET, "Walk with Mallow"},
                       "Mallow carries two baskets of flowers and wears a brass bell. She "
                       "knows the road to the South Relay.",
                       "Keep near the white sunhart. If you lose her, follow the arrow back. She "
                       "waits. You can ride Rowan too."},
        [HAWK_REST] =
            {1,
             {0, HART_TARGET, "Open the hawk's map"},
             "Mallow stopped at the relay. A roll of maps waits in a tube under the stone hawk's "
             "wing.",
             "Press A by the stone hawk. Press X to take the spool of blue twine."},
        [SEEK_BEECH] = {1,
                        {0, HART_TARGET, "Follow the blue twine"},
                        "One wedding has no mark in the post book. Two names are sewn into a "
                        "ribbon. Blue twine keeps it tightly rolled.",
                        "Follow Mallow back to the fork and south around the hill. She will take "
                        "you to an old beech."},
        [BEECH_REST] = {1,
                        {0, HART_TARGET, "Read the wedding tree"},
                        "Eleven pairs of initials. Mallow listens for a twelfth bell. The bees "
                        "have settled on her basket.",
                        "Step close to the trunk. Press A, then X to unroll the twine."},
        [WAKING_WOOD] = {1,
                         {0, HART_TARGET, "Circle the beech"},
                         "We promised to leave no scar. Make a ring of living flowers around the "
                         "tree. The bees will follow your steps.",
                         "Walk around the trunk in either direction. Step near each golden bud. If "
                         "you leave, the flowers stay open."},
        [VOWS_ALIGHT] = {1,
                         {0, JORY, "Tell Jory about the ring"},
                         "Jory and Nessa. Two names stitched into a wedding ribbon. One belongs to "
                         "a ferryman from Osier.",
                         "Look in the woods near the school or by the sunken orchard. The People "
                         "page can show you where Jory is now."},
        [FAMILY_RING] = {0,
                         {0, -1, "Mallow carries the post"},
                         "Jory and Nessa planted seeds instead of carving their names. The wedding "
                         "tree wears their flowers. Mallow carries a ring to every stop.",
                         "Visit the tree after dusk. The flowers glow. Look for the matching "
                         "wreath inside your cottage."}};
    return &pages[p->garland];
}

const char *garlandWords(const Save *p, int mark) {
    if (p->garland >= VOWS_ALIGHT) {
        if (mark == BEELINE)
            return "Now the reeds hum with a dozen voices. Every six hours a pale sunhart shakes "
                   "the sleeves of pollen from her knees.";
        if (mark == RELAY)
            return "A fresh line on the map. Twelve rings. A loop of blue thread around the South "
                   "Relay. Mail service restored.";
        return "The ribbon reads Jory and Nessa. Underneath, in tiny stitches, 'If ever we "
               "see the sun, let's get married all over again.'";
    }
    if (mark == BEELINE)
        return p->garland == HONEY_REST
                   ? "A white sunhart! The tag on her basket reads 'Mallow. Wedding post.' Her "
                     "ears turn toward a hollow reed at your feet."
                   : "Warm grass and hoofprints. Mallow knows the way. If you lose "
                     "her, the journal can show you where she stopped.";
    if (mark == RELAY)
        return p->garland < HAWK_REST
                   ? "A stone hawk. Its map tube is locked. The drawing on the lid shows a "
                     "sunhart asleep in the humming reeds northwest of here."
               : p->garland == HAWK_REST
                   ? "Mallow taps the stone. The hawk spreads its wings. A wedding map, a blue "
                     "spool "
                     "and a note. 'Tie the twelfth ring without a knife.'"
                   : "A picture of a beech above a meadow. Eleven rings cut into the bark. The "
                     "mapmaker drew one last ring in flowers.";
    return p->garland < BEECH_REST
               ? "Eleven rings of carved initials. At the foot of the tree, a brass bee points "
                 "northwest. 'Wedding post. Ask for Mallow at the honey trail.'"
           : p->garland == BEECH_REST
               ? "The bees unroll a wedding ribbon. 'No knife. Walk our wedding ring around "
                 "this tree when the sun comes back.'"
               : "Walk the circle of gold buds around the tree. Look for any unopened flowers "
                 "under the branches.";
}

const char *garlandAction(const Save *p, int mark) {
    if (p->garland >= FAMILY_RING)
        return "Mallow's wedding post";
    if (garlandMark(p) == mark) {
        if (p->garland == HONEY_REST)
            return "X   Call Mallow";
        if (p->garland == HAWK_REST)
            return "X   Take the spool";
        if (p->garland == BEECH_REST)
            return "X   Unroll the twine";
    }
    return "X   Track The Twelfth Ring";
}

void garlandInput(Game *g) {
    Save *p = &g->p;
    int mark = g->inspected;
    if (p->area != FIELD || g->page != WAYSIDE || !southernMark(mark) ||
        !(p->placesRead & (1 << mark)) || p->garland >= FAMILY_RING)
        return;
    bool act = garlandMark(p) == mark &&
               (p->garland == HONEY_REST || p->garland == HAWK_REST || p->garland == BEECH_REST);
    if (act) {
        ++p->garland;
        g->sound = TONE_HIGH;
        leadQuest(g, Q_GARLAND);
        note(g, p->garland == WAKING_WOOD ? "Walk a ring around the tree"
                                          : "Follow Mallow   /   She waits for you");
    } else {
        trackQuest(g, Q_GARLAND);
        note(g, "Following The Twelfth Ring");
    }
    g->page = PLAY;
    g->save = 1;
}

const char *garlandVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == JORY && p->garland == VOWS_ALIGHT) {
        p->garland = FAMILY_RING;
        gainExperience(p, 40);
        train(g, EXPLORING, 6);
        g->save = 1;
        g->sound = BELL;
        return "Nessa and I planted those seeds on our wedding day. All those years they waited "
               "for light! Here, a ring for your own door.";
    }
    if (site == EDA && p->garland == VOWS_ALIGHT)
        return "Nessa was my gran! Go tell Grandad. Ask for Jory on the People page. He still "
               "carries a bit of that ribbon.";
    if (site == JORY && p->tracked == Q_GARLAND && p->garland == FAMILY_RING)
        return "I put my good jacket on and went to see the flowers. Just as I got there, twelve "
               "bees landed on my sleeve.";
    return NULL;
}
