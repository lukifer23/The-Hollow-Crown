#include "game.h"

// Start in the paddock, cross the meadow, pass behind the sails and
// come back up the orchard path. A missed arch can be taken either way.
const Point circuit[GATES] = {{3.5f, 33.5f}, {-9, 36},   {-22, 30}, {-23, 14},
                              {-8, 12},      {7.5f, 12}, {8, 28},   {-3, 24}};

int nextApple(const Save *p) {
    float best = 10000;
    int result = -1;
    for (int id = APPLE_RED; id <= APPLE_GREEN; id++) {
        if (p->apples & (1 << (id - APPLE_RED)))
            continue;
        float d = dist(sites[id].x - p->x, sites[id].z - p->z);
        if (d < best) {
            best = d;
            result = id;
        }
    }
    return result;
}

void dismount(Game *g) {
    if (!g->p.riding)
        return;
    g->p.riding = 0;
    g->whistle = g->lapTicks = 0;
    g->timed = false;
    g->stride = 0;
    g->gait.tracks.held = 0;
}
static void saddle(Game *g, bool trial) {
    Save *p = &g->p;
    if (g->attack || g->dodge || g->y || solid(p->area, p->x, p->z, .49f) ||
        occupied(g,p->area, p->x, p->z, .49f)) {
        note(g, "Stand on open ground to ride");
        return;
    }
    p->riding = trial ? 2 : 1;
    g->timed = trial;
    g->lapTicks = 0;
    g->stride = 0;
    g->gait.tracks.held = 0;
    g->shield = 0;
    if (trial) {
        // The active course supplies its own goal. A replay must not
        // erase another quest or the map pin waiting at the finish.
        if (!(p->sunhart & COURIER))
            trackQuest(g, Q_RIDE);
        p->yaw = g->face = atan2f(circuit[0].x - p->x, circuit[0].z - p->z);
        g->pitch = .27f;
        g->notice = 0;
        g->save = 1;
    } else
        note(g, "Rowan   /   B to dismount");
    g->sound = CHIME;
}

void rideInput(Game *g, Cmd *cmd) {
    Save *p = &g->p;
    if (p->riding) {
        g->whistle = 0;
        if (cmd->hit & B) {
            bool trial = runningCourse(p->riding);
            dismount(g);
            cmd->hit &= ~B;
            note(g, trial ? "Try again with Rowan in the meadow" : "Hold Up to call Rowan again");
            g->sound = UI;
            if (trial)
                g->save = 1;
        } else if (cmd->hit & (X | R | SHOT))
            note(g, "B   Dismount before fighting");
        return;
    }
    if (!(p->sunhart & COURIER) || !(cmd->held & UP) || !outside(p->area)) {
        g->whistle = 0;
        return;
    }
    bool begin = (cmd->hit & UP) != 0;
#if defined(DF_IOS_PORT)
    begin |= (cmd->held & DF_ROWAN_CALL) != 0;
    cmd->held &= ~DF_ROWAN_CALL;
#endif
    if (begin)
        g->whistle = 1;
    else if (g->whistle && ++g->whistle == 25) {
        g->whistle = 0;
        saddle(g, false);
    }
}

void passGate(Game *g) {
    Save *p = &g->p;
    if (!runningCourse(p->riding))
        return;
    if (g->timed && g->lapTicks < 359999)
        ++g->lapTicks;
    Point at = circuit[p->riding - 2];
    if (dist(p->x - at.x, p->z - at.z) > 2.35f)
        return;
    g->sound = TONE_LOW + ((p->riding - 2) % 4);
    impact(g, at.x, at.z, 1.26f, 0xffec80, 2);
    if (++p->riding <= GATES + 1)
        return;
    bool first = !(p->sunhart & COURIER);
    bool best = g->timed && g->lapTicks < 359999 && (!p->bestLap || g->lapTicks < p->bestLap);
    if (best)
        p->bestLap = g->lapTicks;
    if (first) {
        p->sunhart |= COURIER;
        earnedOutfit(g, POST_RIDER);
        gainExperience(p, 45);
        train(g, EXPLORING, 12);
        note(g, "Rowan trusts you! Hold Up to call him");
    } else if (g->timed && g->lapTicks < 359999) {
        char line[96];
        if (best)
            snprintf(line, sizeof line, "New best!    %.2fs", g->lapTicks / 60.f);
        else
            snprintf(line, sizeof line, "Time  %.2fs     Best  %.2fs", g->lapTicks / 60.f,
                     p->bestLap / 60.f);
        note(g, line);
    } else
        note(g, "The post is through!");
    g->notice = 235;
    g->sound = BELL;
    g->timed = false;
    g->save = 1;
    p->riding = 1;
}

const char *orchard(Game *g, int site) {
    Save *p = &g->p;
    if (site >= APPLE_RED && site <= APPLE_GREEN) {
        int bit = 1 << (site - APPLE_RED);
        if (p->apples & bit)
            return NULL;
        p->apples |= bit;
        g->sound = CHIME;
        g->save = 1;
        if (p->apples == 7) {
            note(g, p->sunhart & MET_AMA ? "Three apples! Find Rowan west of here"
                                         : "Three apples! Ask Ama who eats them");
        } else
            note(g, site == APPLE_RED    ? "Red apple   /   Rowan's lunch"
                    : site == APPLE_GOLD ? "Golden apple   /   Rowan's lunch"
                                         : "Green apple   /   Rowan's lunch");
        return NULL;
    }
    if (site == AMA) {
        if ((p->sunhart & COURIER) && rowansChain(p))
            return "Two little cuts? I pulled a link like that off his foot. Makes a lovely apple corer. "
                   "Hold Up in open country and he'll find you.";
        if (p->sunhart & COURIER)
            return "He ran the post again! Listen for the bells on his antlers. Hold Up in open "
                   "country and he'll find you.";
        p->sunhart |= MET_AMA;
        leadQuest(g, Q_RIDE);
        g->save = 1;
        if (p->sunhart & FED_ROWAN)
            return "Eight arches mark the mail road. Ride to the gold flags. Rowan will wait as "
                   "long as you need.";
        if (p->apples == 7)
            return "Three kinds of apple! Rowan only eats them in threes. He's the sunhart in the "
                   "meadow to the west.";
        return sites[site].line;
    }
    if (!(p->sunhart & MET_AMA))
        return sites[site].line;
    leadQuest(g, Q_RIDE);
    if (p->apples != 7)
        return "A red leaf, a gold leaf and a green one hang from his antlers. He looks at the "
               "apple trees to the east.";
    if (!(p->sunhart & FED_ROWAN)) {
        p->sunhart |= FED_ROWAN;
        gainExperience(p, 10);
        g->save = 1;
        g->sound = CHIME;
        return "Crunch, crunch, crunch. Rowan kneels. One hoof has a chip like a bite out of an "
               "apple. Press A beside him to ride through eight "
               "gold gates. B gets you down.";
    }
    saddle(g, true);
    return NULL;
}

// Three pieces, in any order. Seeing the orchard or opening the
// tower alone doesn't identify the runner or the owner of the chain.
bool rowansChain(const Save *p) {
    return (p->sunhart & FED_ROWAN) && (p->flags & (PRINTS | BOSS)) == (PRINTS | BOSS);
}

// From the tower, over the bridge and out by the west road. Then through
// Windmere, past Ama, and as far as he could get from his own shadow.
int wayHome(int area, Stride at[STRIDES]) {
    static const Point village[] = {{7.4f, 60}, {4.6f, 50}, {.7f, 40}, {0, 33.9f}, {.5f, 20}, {.3f, 15}, {-4, 12.2f}, {-46, 12}},
                       orchard[] = {{47, 12}, {30, 12}, {20, 10.2f}, {6, 12.6f}, {-1.7f, 22.2f}};
    const Point *way = area == FIELD ? village : orchard;
    int bends = area == FIELD ? COUNT(village) : area == WINDMERE ? COUNT(orchard) : 0, count = 0;
    float left = 0;
    for (int i = 1; i < bends; i++) {
        float x = way[i].x - way[i - 1].x, z = way[i].z - way[i - 1].z, far = dist(x, z);
        for (; left < far && count < STRIDES; left += 2.35f) // Long ones. He was in a hurry
            at[count++] = (Stride){way[i - 1].x + x * left / far, way[i - 1].z + z * left / far, atan2f(x, z)};
        left -= far;
    }
    return count;
}
