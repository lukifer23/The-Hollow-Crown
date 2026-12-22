#include "game.h"
#include "hoofbeat.h"

#define GO(text) {0, JOB_TARGET, text}
static const Job jobs[JOB_END] = {
    [COUGH_POT] = {GATHER, 8, "A pot of blue", "Ivi",
                   "Half the lane has a cough. I need three starblooms for the pot. Pick them or "
                   "buy them, I won't ask which.",
                   "Lovely and fresh. The whole lane will sleep tonight, even the snorers.",
                   STARBLOOM, 3, .step = {GO("Gather 3 starblooms")}},
    [SWEET_LOAF] = {GATHER, 9, "Honey for the ovens", "Marn",
                    "I promised honey loaf and I've no honey. Two combs, please. The bees by the "
                    "orchards don't mind if you ask nicely.",
                    "That's the stuff! First slice is yours when it cools.", COMB, 2,
                    .step = {GO("Gather 2 honeycombs")}},
    [WATCH_SUPPER] = {GATHER, 12, "The night watch is hungry", "Fen",
                      "Two trout would feed the night watch. I'd catch them myself, but the fish "
                      "hear my boots.",
                      "Still wriggling! The night watch salutes you. With forks.", TROUT, 2,
                      .step = {GO("Catch 2 river trout")}},
    [MILL_HINGES] = {DELIVER, 11, "Hinges for Gannet Farm", "Talla",
                     "I've left a box of hinges beside the forge. Take it up to the windmill. "
                     "Their door has been singing all week.",
                     "Quiet as a mouse, they say. Now they miss the singing.", 0, 2,
                     {{5, 3.5f}, {80, -63.5f}},
                     {GO("Pick up the box by the forge"), GO("Take the hinges to the windmill")},
                     {"Hinges packed   /   Gannet Farm", "Hinges at the mill door"}},
    [LENT_BOOK] = {DELIVER, 12, "A book going home", "Una",
                   "I borrowed this book nine years ago. Leave it at the Three Woods sign and "
                   "its owner will find it. Please don't mention the nine years.",
                   "Not a word about nine years? You're a true friend of the library.", 0, 2,
                   {{2.5f, 16.5f}, {-92, -27.5f}},
                   {GO("Pick up the book near Una"), GO("Leave it at the Three Woods")},
                   {"Book packed   /   Three Woods", "Book left by the sign"}},
    [CAMP_FLEECE] = {DELIVER, 13, "A warm fleece for the hill", "Len",
                     "It blows cold at the surveyor's camp. There's a rolled fleece by my gate. "
                     "Carry it up for whoever sleeps there next.",
                     "Somebody will wake up warm and never know why. Best kind of job.", 0, 2,
                     {{-1, 20.5f}, {99, -46}},
                     {GO("Pick up the fleece by the green"), GO("Take the fleece to the camp")},
                     {"Fleece packed   /   Surveyor's camp", "Fleece left at the camp"}},
    [QUIET_CORNERS] = {LOOKOUT, 8, "Three quiet corners", "Fen",
                       "Stand a moment in three corners of the village and tell me what you see. "
                       "Nothing is a very good answer.",
                       "Nothing, nothing and a hen? I'll write down the hen.", 0, 3,
                       {{-1, -37}, {16, -6}, {12, 18}},
                       {GO("Look out from the south fork"), GO("Look out from the east side"),
                        GO("Look out below the orchard")},
                       {"All quiet at the fork", "All quiet to the east", "One hen. All quiet."}},
    [DRY_LANE] = {LOOKOUT, 9, "Is the back lane dry?", "Hobb",
                  "I won't take a wheel down the back lane until someone has looked at it. Stop "
                  "in three places and check the ruts.",
                  "Dry all the way? Then there's no excuse left. I'll grease the axle.", 0, 3,
                  {{-28, -46.5f}, {-58, -41.5f}, {-75, -30}},
                  {GO("Check the ruts on the back lane"), GO("Check the ruts at the bend"),
                   GO("Check the ruts by the woods")},
                  {"Dry here", "Dry at the bend", "Dry all the way"}},
    [SAIL_COUNT] = {LOOKOUT, 10, "Which way the wind goes", "Una",
                    "Watch the grass from the old stone, the oat road and the mill. I want to "
                    "know if the wind takes the road or cuts the corner.",
                    "It cuts the corner! I knew it. Everybody does.", 0, 3,
                    {{22, -51.5f}, {54, -55}, {80, -63.5f}},
                    {GO("Watch the wind by the stone"), GO("Watch the wind on the oat road"),
                     GO("Watch the wind at the mill")},
                    {"The grass leans east", "It leans over the hill", "The sails lean back"}},
    [GOOSE_BISCUIT] = {ESCORT, 10, "Biscuit went for a walk", "Gannet Farm",
                 "Our goose Biscuit went up the cart track. She'll follow boots, any boots. "
                 "Walk her home, and don't hurry her.",
                 "She's telling the others about it now. It gets longer every time.", 0, 1,
                 .step = {GO("Find Biscuit on the track"), GO("Walk Biscuit to the farm"),
                          GO("Go back for Biscuit")}},
    [GOOSE_PROFESSOR] = {ESCORT, 11, "The Professor is lost", "Pip",
                   "That's a goose. He stares at Stone V as if he can read it. The farm wants "
                   "him home for supper. He walks better with company.",
                   "Did he say anything? He looks like he's about to, every time.", 0, 1,
                   .step = {GO("Find the Professor at the stone"), GO("Walk the Professor home"),
                            GO("Go back for the Professor")}},
    [GOOSE_PUDDLE] = {ESCORT, 11, "Mrs. Puddle is late", "Marn",
                    "Mrs. Puddle comes for crusts at noon, and she's stuck on the back lane. "
                    "Walk with her. She's a goose of firm habits.",
                    "In she marched, straight past me to the crusts. Not even a nod.", 0, 1,
                    .step = {GO("Find Mrs. Puddle on the lane"), GO("Walk Mrs. Puddle to town"),
                             GO("Go back for Mrs. Puddle")}},
    [OAT_WOLVES] = {HUNT, 13, "Grey shapes in the oats", "Fen",
                    "Two ash wolves came down from the hills. Give them a fright and they'll run "
                    "home. Nobody needs to be hurt, them included.",
                    "I saw them go. Tails like flags! The farm can sleep.", 0, 0,
                    .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}},
    [LANE_WOLVES] = {HUNT, 13, "Eyes by the back lane", "Hobb",
                     "The mules won't pass the back lane. There's two ash wolves in the grass "
                     "south of it. Send them back up the hill for me.",
                     "The mules walked by with their noses in the air. Much obliged.", 1, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}},
    [FOLD_WOLVES] = {HUNT, 14, "Something is watching", "Len",
                     "The flock won't settle. I found ash wolf prints out past the south lane. "
                     "Make some noise at them. They're shy, once you know.",
                     "All asleep in a heap. So was I, nearly. Thank you.", 2, 0,
                     .step = {GO("Scare off the ash wolves"), GO("Step back. They're hiding.")}}};
static const Task toBoard = GO("Collect your pay at the bell"), vico = GO("Vico has some to sell");

// The lanes follow the painted roads. The goose never leaves them.
typedef struct {
    int count;
    Point at[6];
} Lane;
static const Lane gooseLanes[] = {{4, {{98, -32}, {91, -54}, {80, -68}, {70, -67}}},
                             {4, {{23, -48}, {54, -57}, {80, -68}, {70, -67}}},
                             {5, {{-58, -43}, {-38, -51}, {-18, -45}, {0, -36}, {0, -27}}}};
_Static_assert(COUNT(gooseLanes) == GOOSE_PROFESSOR - GOOSE_BISCUIT + 2, "One lane for each goose");
_Static_assert(HUNT + 1 == JOB_SLOTS && JOB_END == 1 + JOB_SLOTS * JOB_POOL, "Fill each pool");
_Static_assert(COUNT(((Save *)0)->jobs) == JOB_SLOTS, "One saved word for each slot");

const Job *jobAt(int id) {
    return id > NO_JOB && id < JOB_END ? jobs + id : NULL;
}

// The word is job, progress and finished turns. Bit 18 is the saved needle
// and is only set while writing. See JOBS_BASE in the save file.
static uint32_t packed(int id, int progress, int turns) {
    return (uint32_t)(id | progress << 8 | turns << 19);
}
static uint32_t wordAt(const Save *p, int slot) {
    return (unsigned)slot < JOB_SLOTS ? p->jobs[slot] : 0;
}
static int turnsAt(const Save *p, int slot) {
    return wordAt(p, slot) >> 19 & 255;
}
int heldJob(const Save *p, int slot) {
    return wordAt(p, slot) & 255;
}
int jobProgress(const Save *p, int slot) {
    return wordAt(p, slot) >> 8 & 1023;
}
static void setProgress(Save *p, int slot, int progress) {
    p->jobs[slot] = packed(heldJob(p, slot), progress, turnsAt(p, slot));
}

// Nothing is stored for a slip nobody took. Every slot changes each morning,
// but two of them drift so the same five jobs don't always hang together.
static int offerAfter(const Save *p, int slot, int turns) {
    static const unsigned char step[] = {1, 1, 2, 1, 2}, drift[] = {0, 1, 2, 0, 0};
    int day = p->sunrises;
    return 1 + slot * JOB_POOL + (day * step[slot] + day / 3 * drift[slot] + turns) % JOB_POOL;
}
int offeredJob(const Save *p, int slot) {
    return offerAfter(p, slot, turnsAt(p, slot));
}
int shownJob(const Save *p, int slot) {
    int id = heldJob(p, slot);
    return id ? id : offeredJob(p, slot);
}

int jobGoal(int id) {
    const Job *j = jobAt(id);
    if (!j || j->kind == GATHER)
        return 0;
    return j->kind == ESCORT ? LANE_END : j->kind == HUNT ? (1 << WOLVES) - 1 : j->count;
}
bool jobReady(const Save *p, int slot) {
    const Job *j = jobAt(heldJob(p, slot));
    if (!j)
        return false;
    return j->kind == GATHER ? stock(p, j->item) >= j->count
                             : jobProgress(p, slot) == jobGoal(heldJob(p, slot));
}

bool validJobs(const Save *p) {
    for (int i = 0; i < JOB_SLOTS; i++) {
        int id = heldJob(p, i), progress = jobProgress(p, i);
        if ((p->jobs[i] & ~0x7fbffffu) || turnsAt(p, i) >= JOB_TURNS)
            return false;
        if (id ? id >= JOB_END || jobs[id].kind != i || progress > jobGoal(id) : progress != 0)
            return false;
    }
    if (!p->followWork)
        return true;
    return (unsigned)p->followWork <= JOB_SLOTS && heldJob(p, p->followWork - 1) &&
           !p->followFlag && !p->followPlace;
}

bool atBellBoard(const Game *g) {
    const Site *s = sites + NOTICEBOARD;
    return g->p.area == s->area && dist(g->p.x - s->x, g->p.z - s->z) < TALK_RANGE;
}

static int firstWolf(int id) {
    return ASH_WOLVES + jobs[id].item * WOLVES;
}
static void hidePack(Game *g) {
    g->labor.pack = false;
    for (int n = ASH_WOLVES; n < ENCOUNTERS; n++)
        g->enemy[n] = (Enemy){.x = encounters[n].x, .z = encounters[n].z, .toy = n};
}
void callPack(Game *g) {
    hidePack(g);
    int id = heldJob(&g->p, HUNT);
    if (!id || jobReady(&g->p, HUNT))
        return;
    int n = firstWolf(id), gone = jobProgress(&g->p, HUNT);
    for (int k = 0; k < WOLVES; k++)
        if (!(gone & (1 << k))) {
            g->enemy[n + k].hp = encounters[n + k].hp;
            g->enemy[n + k].yaw = PI;
        }
    g->labor.pack = true;
}

// The defeat only opens the way home. There is no body and no bounty here.
void routWolf(Game *g, int n) {
    int slot = HUNT, id = heldJob(&g->p, slot);
    if (!id || n < firstWolf(id) || n >= firstWolf(id) + WOLVES)
        return;
    setProgress(&g->p, slot, jobProgress(&g->p, slot) | 1 << (n - firstWolf(id)));
    bool done = jobReady(&g->p, slot);
    note(g, done ? "Both wolves ran for the hills!" : "It ran for the hills   /   One more");
    g->sound = done ? CHIME : RUSTLE;
    g->save = 1;
}

const char *jobProblem(const Game *g, int slot) {
    const Save *p = &g->p;
    const Job *j = jobAt(heldJob(p, slot));
    if (!j)
        return slot == HUNT && !(p->flags & ARMED) ? "Ask Talla for equipment first" : NULL;
    if (!jobReady(p, slot))
        return j->kind == GATHER ? "Bring the goods in your pack" : "This job isn't done yet";
    if (!atBellBoard(g))
        return "Collect your pay at the bell board";
    return p->gold > 9999 - j->pay ? "Make room in your purse first" : NULL;
}

void followJob(Game *g, int slot) {
    if (heldJob(&g->p, slot))
        pinDirection(g, WORK_PIN - slot);
}
bool acceptJob(Game *g, int slot) {
    if ((unsigned)slot >= JOB_SLOTS || heldJob(&g->p, slot) || jobProblem(g, slot))
        return false;
    g->p.jobs[slot] = packed(offeredJob(&g->p, slot), 0, turnsAt(&g->p, slot));
    if (slot == HUNT)
        hidePack(g);
    if (slot == ESCORT)
        g->labor.goosing = 0;
    if (slot == LOOKOUT)
        g->labor.looking = 0;
    followJob(g, slot);
    g->save = 1;
    return true;
}
static void clearSlot(Game *g, int slot) {
    if (workSlot(g) == slot)
        pinDirection(g, 0);
    if (slot == HUNT)
        hidePack(g);
    if (slot == ESCORT)
        g->labor.goosing = 0;
    if (slot == LOOKOUT)
        g->labor.looking = 0;
    g->save = 1;
}
void dropJob(Game *g, int slot) {
    if (!heldJob(&g->p, slot))
        return;
    g->p.jobs[slot] = packed(NO_JOB, 0, turnsAt(&g->p, slot));
    clearSlot(g, slot);
}

// Goods, coins and the next slip move together, or not at all. The slip is
// gone from the same copy that holds the pay, so it can't be claimed twice.
bool finishJob(Game *g, int slot) {
    int id = heldJob(&g->p, slot);
    if (!id || jobProblem(g, slot))
        return false;
    const Job *j = jobs + id;
    Save next = g->p;
    if (j->kind == GATHER && !changeStock(&next, j->item, -j->count))
        return false;
    next.gold += j->pay;
    int turns = turnsAt(&next, slot);
    do
        turns = (turns + 1) % JOB_TURNS;
    while (offerAfter(&next, slot, turns) == id);
    next.jobs[slot] = packed(NO_JOB, 0, turns);
    g->p = next;
    clearSlot(g, slot);
    return true;
}

float laneLength(int id) {
    const Lane *l = gooseLanes + id - GOOSE_BISCUIT;
    float d = 0;
    for (int i = 1; i < l->count; i++)
        d += dist(l->at[i].x - l->at[i - 1].x, l->at[i].z - l->at[i - 1].z);
    return d;
}
Point lanePoint(int id, float at) {
    const Lane *l = gooseLanes + id - GOOSE_BISCUIT;
    float left = clamp(at / LANE_END, 0, 1) * laneLength(id);
    for (int i = 1; i < l->count; i++) {
        Point a = l->at[i - 1], b = l->at[i];
        float d = dist(b.x - a.x, b.z - a.z);
        if (left <= d || i == l->count - 1) {
            float t = clamp(left / d, 0, 1);
            return (Point){a.x + t * (b.x - a.x), a.z + t * (b.z - a.z)};
        }
        left -= d;
    }
    return l->at[0];
}

static int nearestSource(const Save *p, int item) {
    int id = -1;
    float best = 1e6f;
    if (item == TROUT)
        return FISH;
    for (int i = 0; i < SITES; i++) {
        const Forage *f = sourceAt(i);
        bool herb = i >= HERB1 && i <= HERB4;
        if (sites[i].area != FIELD ||
            (item == STARBLOOM ? !herb || (p->picked & (1 << (i - HERB1)))
                               : !f || f->item != item || (p->harvest & f->bit)))
            continue;
        float d = dist(p->x - sites[i].x, p->z - sites[i].z);
        if (d < best) {
            best = d;
            id = i;
        }
    }
    return id;
}
static bool strayed(const Game *g, int id) {
    Point at = lanePoint(id, jobProgress(&g->p, ESCORT));
    return dist(g->p.x - at.x, g->p.z - at.z) > 9;
}
const Task *jobTask(const Game *g, int slot) {
    const Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id || jobReady(p, slot))
        return &toBoard;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot), step = 0;
    if (j->kind == GATHER && nearestSource(p, j->item) < 0)
        return &vico;
    if (j->kind == DELIVER || j->kind == LOOKOUT)
        step = progress;
    else if (j->kind == ESCORT)
        step = strayed(g, id) ? progress ? 2 : 0 : 1;
    else if (j->kind == HUNT)
        step = !g->labor.pack;
    return j->step + step;
}
bool jobPoint(const Game *g, int slot, Point *to) {
    const Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id)
        return false;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot);
    if (jobReady(p, slot)) {
        *to = (Point){sites[NOTICEBOARD].x, sites[NOTICEBOARD].z};
    } else if (j->kind == GATHER) {
        int source = nearestSource(p, j->item);
        Site s = liveSite(g, source < 0 ? TRADER : source);
        *to = (Point){s.x, s.z};
    } else if (j->kind == ESCORT) {
        // Lead along the lane, just past her beak. The farm itself would pull
        // a traveler off across the field and leave the goose behind.
        *to = lanePoint(id, strayed(g, id) ? progress : progress + 6 * LANE_END / laneLength(id));
    } else if (j->kind == HUNT) {
        int n = firstWolf(id) + (progress & 1);
        *to = (Point){g->enemy[n].x, g->enemy[n].z};
    } else
        *to = j->stop[progress];
    return true;
}

static void walkGoose(Game *g) {
    Save *p = &g->p;
    Labor *w = &g->labor;
    int id = heldJob(p, ESCORT);
    if (!id)
        return;
    if (w->goosing != id) {
        w->goosing = id;
        w->travel = jobProgress(p, ESCORT);
        w->goose = lanePoint(id, w->travel);
        Point next = lanePoint(id, w->travel + 9);
        w->yaw = atan2f(next.x - w->goose.x, next.z - w->goose.z);
        w->phase = w->pace = 0;
    }
    float dx = p->x - w->goose.x, dz = p->z - w->goose.z, gap = dist(dx, dz), speed = 0;
    float aim = atan2f(dx, dz);
    if (!jobReady(p, ESCORT) && gap < 9 && !g->gait.gliding) {
        Point next = lanePoint(id, w->travel + 9);
        aim = atan2f(next.x - w->goose.x, next.z - w->goose.z);
        float ahead = dx * sinf(aim) + dz * cosf(aim);
        // She likes to be a few steps in front, where she can be watched, and
        // looks back when nobody follows. Leave her room to pass on the lane.
        if (gap > .9f || ahead < 0)
            speed = clamp(g->gait.speed + .8f * (ahead + 2.6f), 0, 7) * clamp((9 - gap) * .7f, 0, 1);
        if (speed < .2f) {
            speed = 0;
            aim = atan2f(dx, dz);
        }
    }
    if (speed > 0) {
        int before = jobProgress(p, ESCORT);
        w->travel = fminf(LANE_END, w->travel + speed * DT * LANE_END / laneLength(id));
        int now = (int)w->travel;
        // Close enough is home, or somebody waiting on the very last step
        // would hold her there for ever.
        if ((LANE_END - w->travel) * laneLength(id) < 1.5f * LANE_END)
            now = LANE_END;
        if (now != before)
            setProgress(p, ESCORT, now);
        Point at = lanePoint(id, w->travel);
        w->phase = fmodf(w->phase + 5.4f * dist(at.x - w->goose.x, at.z - w->goose.z), 2 * PI);
        w->goose = at;
        if (now == LANE_END) {
            note(g, "Home safe!   Collect your pay at the bell");
            g->sound = CHIME;
            g->save = 1;
        } else if (before / 250 != now / 250)
            g->save = 1;
    }
    w->pace += .15f * (clamp(speed / 3.2f, 0, 1) - w->pace);
    if (gap < 24)
        w->yaw = remainderf(w->yaw + clamp(remainderf(aim - w->yaw, 2 * PI), -.09f, .09f), 2 * PI);
}

// One stop at a time. Walking there on foot, on Rowan or down from a glide
// all count, but a leap over the marker does not.
static void reachStop(Game *g, int slot) {
    Save *p = &g->p;
    int id = heldJob(p, slot);
    if (!id || jobReady(p, slot))
        return;
    const Job *j = jobs + id;
    int progress = jobProgress(p, slot);
    Point at = j->stop[progress];
    bool here = dist(p->x - at.x, p->z - at.z) < (slot == LOOKOUT ? 3 : 2.3f) && g->y < .4f &&
                !g->gait.gliding && !g->gait.over;
    if (slot == LOOKOUT) {
        g->labor.looking = here ? g->labor.looking + 1 : 0;
        if (g->labor.looking < LOOK_TICKS)
            return;
        g->labor.looking = 0;
    } else if (!here)
        return;
    setProgress(p, slot, progress + 1);
    note(g, j->done[progress]);
    g->sound = CHIME;
    g->save = 1;
}

void workStep(Game *g) {
    if (g->p.area != FIELD)
        return;
    reachStop(g, DELIVER);
    reachStop(g, LOOKOUT);
    walkGoose(g);
    // A pack never appears around somebody already standing in its den.
    int id = heldJob(&g->p, HUNT);
    if (id && !g->labor.pack && !jobReady(&g->p, HUNT)) {
        const Encounter *den = encounters + firstWolf(id);
        if (dist(g->p.x - den->x, g->p.z - den->z) > 26)
            callPack(g);
    }
}

void jobStatus(const Game *g, int slot, char *line, int size) {
    const Save *p = &g->p;
    int id = heldJob(p, slot), progress = jobProgress(p, slot);
    if (!id) {
        snprintf(line, size, slot == HUNT ? "Action   /   Bring a weapon" : "Peaceful work");
        return;
    }
    const Job *j = jobs + id;
    if (jobReady(p, slot))
        snprintf(line, size, atBellBoard(g) ? "Ready to pay" : "Done   /   Pay is at the bell");
    else if (j->kind == GATHER)
        snprintf(line, size, "%s   %d / %d", item(j->item)->name, stock(p, j->item), j->count);
    else if (j->kind == ESCORT)
        snprintf(line, size, progress ? "%d%% of the way home" : "Waiting on the road",
                 progress * 100 / LANE_END);
    else if (j->kind == HUNT)
        snprintf(line, size, "%d / %d wolves gone", __builtin_popcount(progress), WOLVES);
    else
        snprintf(line, size, "Stop   %d / %d", progress, j->count);
}

void jobInput(Game *g, unsigned h) {
    QuestList *list = &g->index;
    Save *p = &g->p;
    int slot = list->slip;
    if (h & Y) {
        list->work = false;
        list->reply = list->letGo = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (h & (UP | DOWN | L | R | LEFT | RIGHT)) {
        int d = h & (UP | L | LEFT) ? JOB_SLOTS - 1 : 1;
        list->slip = (slot + d) % JOB_SLOTS;
        list->reply = list->letGo = 0;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if ((h & X) && heldJob(p, slot)) {
        // Ask once. The second X takes the slip off your list.
        if (!list->letGo) {
            list->letGo = 1;
            g->notice = 0;
            g->sound = UI;
            return;
        }
        dropJob(g, slot);
        list->letGo = 0;
        note(g, "Back on the board");
        g->sound = RUSTLE;
        return;
    }
    if (!(h & A))
        return;
    list->letGo = 0;
    int id = heldJob(p, slot);
    if (!id) {
        list->reply = 0;
        const char *why = jobProblem(g, slot);
        if (why)
            note(g, why);
        else if (acceptJob(g, slot)) {
            note(g, "The needle knows the way");
            g->sound = CHIME;
        }
    } else if (jobReady(p, slot) && atBellBoard(g)) {
        const char *why = jobProblem(g, slot);
        if (why)
            note(g, why);
        else if (finishJob(g, slot)) {
            list->reply = id;
            g->notice = 0;
            g->sound = CHIME;
        }
    } else {
        followJob(g, slot);
        g->bookTab = QUESTS;
        g->row = 0;
        g->notice = 0;
        g->page = MAP;
        g->regionChart = g->peopleChart = false;
        if (!showJourney(g))
            g->page = PLAY;
        g->sound = RUSTLE;
    }
}
