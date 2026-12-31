#include "game.h"
#include "roadtime.h"
#include "table.h"

// Two lines each, for the day and the night, and a third for some of them later on.
// Nobody's here, so it's always about what they left.
const Milestone mileposts[] = {
    [STOP_RICK - FIRST_MILE] = {HAYRICK, 138.3f, -42.2f, 2.28f,
     "Half a hayrick. The ladder's still up, and so is a pitchfork, with a hat on it. Somebody means to come back.",
     "It's warm on this side. Something small has made a bed in the hay, and would rather you kept your voice down.",
     "Finished, and thatched. The hat's on top now, so the rick can wear it.", BAKERY_TRADE},
    [STOP_OAT_REST - FIRST_MILE] = {REFUGE, 157.8f, 3.5f, 1.4f,
     "A bench with a roof on. Cut into the back are eleven names and one very good drawing of a cow. You sit until your feet stop complaining.",
     "Somebody lit the lamp before you got here. You sit a while. Nobody comes, and that's all right too.", 0, -1},
    [STOP_LOGS - FIRST_MILE] = {WOODPILE, -94.4f, 42.2f, -2.27f,
     "Oak on the left, ash on the right. A slate says TAKE FOUR, LEAVE ONE FOR WHOEVER'S COLDER.",
     "The pile's lower than it was this morning. Four at a time, by the look of it.",
     "The slate's been wiped and written again. TAKE FOUR. It's the same hand. It doesn't say who's colder now.", -1},
    [STOP_WASH - FIRST_MILE] = {LAUNDRY, -98, -136.5f, .7f,
     "Three shirts, a tablecloth and one enormous pair of socks. They've been hung to face the view.",
     "They've taken the washing in. One sock's been left on the line, in case the other comes back.", 0, -1},
    [STOP_SKEPS - FIRST_MILE] = {SKEPS, 70.5f, -129.9f, 2.86f,
     "Three straw hives in a row. A card says to tell the bees your news. You tell them. They seem busy.",
     "All three are humming, very low, on the same note. You say goodnight three times, to be fair.", 0, -1},
    [STOP_FORD_WALL - FIRST_MILE] = {DRY_WALL, 105.4f, 63.2f, 2.72f,
     "Somebody's mending a wall without mortar. Every stone has to be turned over until it fits. There's a gap left for a hedgehog.",
     "A hedgehog comes through the gap, looks at you, and goes back to fetch somebody.",
     "The wall's finished. The gap's still there, with a very small lintel.", -1},
    [STOP_WIND_SEAT - FIRST_MILE] = {VIEW_BENCH, 135.7f, 82.2f, .88f,
     "A seat for two, worn in one place. On the arm it says FOR DELL, WHO LIKED TO KNOW WHO WAS COMING.",
     "You can see every lit window from here. The seat's worn in one place. You sit in the other.", 0, -1},
    [STOP_HIGH_LOGS - FIRST_MILE] = {WOODPILE, -88.5f, 187.5f, 2.7f,
     "Split wood, stacked bark side up to keep the rain off. The axe has been put to bed in the block.",
     "Frost on the bark, and none underneath. Somebody up here knows what they're doing.", 0, -1},
    [STOP_FALL_REST - FIRST_MILE] = {REFUGE, 204.1f, 102.5f, 2.93f,
     "A shelter with its back to the spray. A tin on a nail has two biscuits in it, and a note that says ONE. You rest.",
     "The falls are louder in the dark. In here there's a lamp, a blanket and a dry floor. You rest a while.", 0, -1},
    [STOP_FALL_NETS - FIRST_MILE] = {NET_RACK, 226.5f, 82, -2.19f,
     "Nets, drying. Somebody's mended the same hole three times, each time with a different color.",
     "The nets are wet again. Whoever it is fishes at night, and doesn't talk about it.",
     "The hole's been done a fourth time, in gold. They must have had a good month at the Second Bowl.", BOWL_TRADE},
    [STOP_BOAT - FIRST_MILE] = {TARRED_BOAT, -223.1f, 25.6f, 2.51f,
     "A rowing boat, upside down, with half a coat of tar. The road used to stop here for the water. Now the boat does.",
     "Knock on it and it sounds like a door. Nobody answers. It's only polite to wait.",
     "All tarred, and there's a name on it now. SOONER OR LATER.", -1},
    [STOP_CLAMP - FIRST_MILE] = {CLAMP, 124.3f, -122.9f, 2.51f,
     "Charcoal, cooking under turf. It has to be watched for three days. There's a stool with one leg, so the watcher can't nod off.",
     "It glows through the cracks. The one-legged stool has fallen over, and there's snoring in the ferns.", 0, -1},
    [STOP_RIDGE_WALL - FIRST_MILE] = {DRY_WALL, 150.6f, 130, 1.74f,
     "This wall used to have a gate in it, and a guard. The guard's hook is still there. Somebody's using the gate for a sheep pen.",
     "The wind can't get through it. You could stand here all night, and by the dent in the turf, somebody did.",
     "They've built it up to the hook, and hung a lantern there.", -1},
    [STOP_PANS - FIRST_MILE] = {SALT_PANS, -10.4f, -324, 1.83f,
     "Four shallow pans of sea. Wait long enough and it's four shallow pans of salt. The rake's for when you can't wait.",
     "There's a moon in every pan. You count them twice. Four.",
     "A new pan, bigger than the rest. The cocoa people have started buying it by the sack, which nobody expected.", COCOA_TRADE},
    [STOP_WINCH_CART - FIRST_MILE] = {LOOSE_WHEEL, -50.9f, -265, -1.14f,
     "A cart on three wheels. The fourth's leaning on a rock, with its spokes numbered in chalk, so they'll go back in the right order.",
     "The driver's gone for help. The donkey's gone along to see it's done properly.", 0, -1},
    [STOP_WICK_REST - FIRST_MILE] = {REFUGE, 36.1f, -267.4f, .79f,
     "The Lamplighters put this up, one a day's walk, for people the dark caught out. The bench is short. You rest.",
     "Nobody's allowed to blow this one out. It says so, in four sorts of handwriting. You rest a while in the light.", 0, -1},
    [STOP_GULL_NETS - FIRST_MILE] = {NET_RACK, -27.1f, -672, -.17f,
     "Nets and cork floats. A gull is guarding them, for a fee. The fee's in the bucket.",
     "The gull's asleep on one leg, still on duty. You take care not to look at the bucket.", 0, -1},
    [STOP_SALT_WASH - FIRST_MILE] = {LAUNDRY, -32.8f, -579.3f, -.74f,
     "Oilskins on a line, arms out, all leaning the same way. It looks like a very slow race.",
     "Somebody's pegged a lantern up with the oilskins, so they can see who's winning.", 0, -1},
    [STOP_OX_CART - FIRST_MILE] = {LOOSE_WHEEL, 235.2f, -48.7f, 2.53f,
     "A wheel off, a jack, and a tin of grease with a thumbprint in it. The load's been put under cloth and left. Nobody's touched it.",
     "Still here. Somebody's hung a light on it, so nobody walks into it in the dark.",
     "Four wheels, new spokes and fresh paint. It's got bread in it. They must have come by the Upside-Down way.", BAKERY_TRADE},
    [STOP_PASS_REST - FIRST_MILE] = {REFUGE, 414.8f, -121.4f, -1.77f,
     "Forty-three marks, cut low down where a child could reach, and one more above. Everybody who sheltered here got away. You rest.",
     "It's cold enough to hear the stars. Out of the wind, with the lamp lit, you rest a while.", 0, -1},
    [STOP_NOTCH_SEAT - FIRST_MILE] = {VIEW_BENCH, 286.4f, -35, -.9f,
     "The drovers' seat. You're supposed to count your sheep from here, then have a sandwich, then count them again.",
     "The road goes down both ways from here. From the seat you can't hear either of them.", 0, -1},
};
_Static_assert(COUNT(mileposts) == LAST_MILE - FIRST_MILE + 1, "One of each");
int milestoneCount(void) {
    return COUNT(mileposts);
}
bool milestoneDone(const Save *p, int k) {
    const Milestone *s = mileposts + k;
    return s->after && (s->trade < 0 ? (p->table & DAWN_CAME) != 0 : tradeShare(p, s->trade) > 0);
}
bool wetOut(const Save *p) {
    return weatherAt(p).rain > .25f;
}
// Whoever is already standing there can always walk out.
bool milestoneBlocks(const Save *p, int area, float x, float z, float r) {
    if (area != FIELD)
        return false;
    for (int k = 0; k < COUNT(mileposts); k++) {
        const Milestone *s = mileposts + k;
        if (dist(x - s->x, z - s->z) < r + 1.15f && dist(p->x - s->x, p->z - s->z) > 1.4f)
            return true;
    }
    return false;
}
void milestoneVisit(Game *g, int site) {
    const int k = site - FIRST_MILE;
    const Milestone *s = mileposts + k;
    if (s->kind == REFUGE || s->kind == VIEW_BENCH) { // A sit down does you good
        g->p.hp = 100;
        g->energy = g->mana = 100;
        g->sound = CHIME;
    }
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->dialog = site;
    g->notice = 0;
    const bool wet = wetOut(&g->p);
    snprintf(g->msg, sizeof g->msg, "%s", wet && s->kind == REFUGE ? "It's coming down all round you, and not on you. You rest until you've had enough of listening to it."
             : (wet && s->kind == LAUNDRY) || roadNight(localMinute(&g->p)) ? s->night : milestoneDone(&g->p, k) ? s->after : s->day);
}
