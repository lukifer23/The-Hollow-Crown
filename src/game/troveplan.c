#include "game.h"

// The cellar on paper. Eight pillars, twelve stands, a fountain, and enough
// room between any two of them for somebody to swing a sock.
const CryptWall trovePillars[] = {{-6.9f, -7, .42f, .42f}, {6.9f, -7, .42f, .42f}, {-6.9f, -2.2f, .42f, .42f}, {6.9f, -2.2f, .42f, .42f},
                                  {-6.9f, 1.8f, .42f, .42f}, {6.9f, 1.8f, .42f, .42f}, {-6.9f, 6.4f, .42f, .42f}, {6.9f, 6.4f, .42f, .42f}};
const int trovePillarCount = COUNT(trovePillars);
bool troveSolid(float x, float z, float r, float height) {
    for (int i = 0; i < trovePillarCount; i++)
        if (dist(x - trovePillars[i].x, z - trovePillars[i].z) < trovePillars[i].wide + r)
            return true;
    for (int i = 0; i < ODDITIES && height < 1.1f; i++)
        if (dist(x - sites[PLINTH + i].x, z - sites[PLINTH + i].z) < .5f + r)
            return true;
    if (height < 1.1f && dist(x, z) < 1.95f + r)
        return true;
    if (height < 1.1f && fabsf(fabsf(x) - 11.7f) < .95f + r && (fabsf(fabsf(z) - 7.4f) < 1.3f + r)) // Chests and other corners
        return true;
    return height < 1 && fabsf(x - 5) < .75f + r && fabsf(z + 9.4f) < .42f + r; // The keeper's desk
}
int propAsks(int prop) {
    static const char asks[PROPS] = {ASKS_ROUND, ASKS_HOPS, ASKS_FROST, ASKS_RING, ASKS_STILL, ASKS_HOPS,
                                     ASKS_GLOW, ASKS_ROUND, ASKS_RING, ASKS_GLOW, ASKS_FROST, ASKS_STILL,
                                     ASKS_FROST, ASKS_FROST, ASKS_FROST, ASKS_GLOW, ASKS_GLOW, ASKS_GLOW,
                                     ASKS_RING, ASKS_RING, ASKS_RING, ASKS_FROST, ASKS_GLOW, ASKS_RING};
    return (unsigned)prop < PROPS ? asks[prop] : -1;
}
// Frozen for good, once anybody has asked nicely.
bool poolBlocks(const Save *p, float x, float z, float r) {
    int pool = 0;
    for (int i = 0; i < PROPS; i++) {
        if (propAsks(i) != ASKS_FROST)
            continue;
        const Site *s = sites + ODD_PLACE + i;
        bool ice = p->oddities & (unsigned)FROZEN_POOL << pool++;
        if (s->area == p->area && dist(x - s->x, z - s->z) < (ice ? POOL_ROCK : POOL_WIDE) + r)
            return true;
    }
    return false;
}

// Here, and not with the rules, because a full stand is called after what's on it
// and the map tools read the names of places too.
const Oddity oddities[ODDITIES] = {
    [LEFT_BOOT] = {"Sir Nearly's Left Boot", "One very smart boot, buried up to the ankle. There's a label. MARCH ROUND ME ONCE. PROPERLY. NO CORNERS.",
                   "Sir Nearly's Left Boot! He was nearly at every battle. It steps out of the way by itself, so your dodges take less puff."},
    [LAST_SUMMER] = {"A Jar of Last Summer", "A molehill, very neatly kept. There's a tiny sign. DOORBELL BROKEN. PLEASE JUMP THREE TIMES.",
                     "A jar pops up, still warm. A Jar of Last Summer! Something in it is humming. Sun tea does you more good from now on."},
    [KNOWING_FISH] = {"The Fish Who Knew", "Something shines, out in the middle. The water won't hold still for long enough to see what. Joss, in Bellbough, can teach you to ask it.",
                      "The Fish Who Knew! She's brass, and she knows the answer. She won't say what to. She hums, and your mana comes back quicker."},
    [PROUD_PEBBLE] = {"A Pebble with Ambitions", "This rock's cracked right down the middle, and something inside is shouting. You'd need a very big hammer. Talla makes one.",
                      "A Pebble with Ambitions! It's told everybody that it's a mountain. It's lending you some of the weight. Your maul hits harder."},
    [SPARE_EAR] = {"An Owl's Spare Ear", "Two round eyes in a hollow log. STAND STILL, say the eyes. Then they say, NO, STILLER THAN THAT.",
                   "An Owl's Spare Ear! It's brass, and it hears where an arrow would like to go. Your arrows hit harder. The eyes say, SHH."},
    [ACORN_NO] = {"The Acorn That Said No", "There's an acorn stuck under this root, and it's sulking. The root looks springy. Three good jumps ought to do it.",
                  "The Acorn That Said No! They told it to be a tree. It has all that growing left over, so your stamina comes back quicker."},
    [OLD_BISCUIT] = {"The Emergency Biscuit", "A bare white stone. If you squint, somebody has drawn on it in something that doesn't show. Tuck, in Hushwater, knows about light.",
                     "It's a picture of a cupboard, and there's a real one behind it. The Emergency Biscuit! When you're badly hurt, it mends you a little at a time."},
    [HALF_TICKET] = {"Half a Ferry Ticket", "WAIT HERE FOR THE FERRY, says the post. WALK ROUND ONCE TO KEEP WARM. The ferry stopped running before your gran was born.",
                     "Half a Ferry Ticket! Three coins at sunrise for the delay. Travel an hour by the town clock to earn the next three."},
    [BOTTLED_SNEEZE] = {"A Sneeze in a Bottle", "A cracked rock. It smells of pepper. Something in there is trying very hard not to go off. A bell maul would let it out.",
                        "A Sneeze in a Bottle! The big digger saved it for a special occasion. Your staff's sparks go off with more of a bang."},
    [POCKET_DARK] = {"A Pocketful of Dark", "A bare white stone. There's something on it that only shows in the right sort of light. Tuck could teach you the right sort.",
                     "It's a picture of nothing at all, and it's lovely. A Pocketful of Dark! Light likes to have something to push on, so your Glow lasts longer."},
    [STAYED_WAVE] = {"The Wave That Stayed", "There's one small wave in this pool, going round and round. It won't stop to be picked up. Joss's Frost might ask it to.",
                     "The Wave That Stayed! It's about the size of a cat. The others all went home. It helps, and your Frost lasts longer."},
    [ROYAL_LIST] = {"The King's Shopping List", "It isn't a drain, it's a very nervous letterbox. It'll only open if nobody MOVES. It's had a fright.",
                    "The King's Shopping List! Eggs. String. Something nice for the others. It has manners, so everybody you beat pays one coin more."}};
bool treasured(const Save *p, int k) {
    return p->oddities >> k & 1;
}
