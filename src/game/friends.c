#include "compass.h"
#include "memories.h"
#include "room.h"
#include "hoofbeat.h"

bool adopted(const Save *p, int kind) {
    return (p->flags & (kind == HARE ? REED : HATCH)) != 0;
}
bool watchesTown(const Save *p) {
    return (p->flags & (HATCH | COMPANION)) == HATCH;
}
bool following(const Save *p, int kind) {
    return adopted(p, kind) && !(p->resting & (1 << kind)) && (kind != BELLWING || !watchesTown(p));
}
int bond(const Save *p, int kind) {
    return kind == HARE ? p->rabbitBond : p->drakeBond;
}
int petName(const Save *p, int kind) {
    return kind == HARE ? p->rabbitName : p->drakeName;
}

// Like spreadsheet column names. All integers in the allowed range are
// valid names up to six letters. Zero means to use the story name.
void nameText(int name, char *buf) {
    char reverse[6];
    int n = 0;
    while (name > 0 && n < 6) {
        --name;
        reverse[n++] = name % 26;
        name /= 26;
    }
    for (int k = 0; k < n; k++)
        buf[k] = (k ? 'a' : 'A') + reverse[n - k - 1];
    buf[n] = 0;
}
static void editName(Game *g, unsigned h) {
    if (h & B) {
        g->page = BOOK;
        return;
    }
    int dx = !!(h & RIGHT) - !!(h & LEFT), dy = !!(h & DOWN) - !!(h & UP);
    g->letter = (g->letter % 9 + 9 + dx) % 9 + 9 * ((g->letter / 9 + 3 + dy) % 3);
    if (h & Y || ((h & A) && g->letter == 26)) {
        int *name = g->naming == HARE ? &g->p.rabbitName : &g->p.drakeName;
        *name = g->nickname;
        g->page = BOOK;
        g->sound = CHIME;
        g->save = 1;
    } else if (h & X) {
        if (g->nickname)
            g->nickname = (g->nickname - 1) / 26;
    } else if (h & A) {
        int64_t n = (int64_t)g->nickname * 26 + 1 + g->letter;
        if (n <= 321272406)
            g->nickname = (int)n;
    }
}

int petSite(int pet) {
    static const int homes[ALL_PETS] = {STELLUM, CLAUDE, SASHA, ANDARNA};
    return homes[pet];
}
// Somewhere to be sent, that is, and not somebody who's already come with you.
bool petFindable(const Save *p, int pet) {
    if (pet == ANDARNA_PET)
        return metPet(p, pet) || beenTo(p, MAP_COAST) || (p->deep & SANG_LOW);
    return p->flags & DEED && !(pet == STELLUM_PET && p->pets & ON_SHOULDER) && !(pet == SASHA_PET && p->pets & WALKIES);
}
// A friend can be behind a locked door. Remember the invitation while
// working on the prerequisite, then the particular visit when requested.
// Only stable pet numbers go on the card, never a position in sites[].
_Static_assert(STELLUM_PET == 0 && CLAUDE_PET == 1 && SASHA_PET == 2 &&
               ANDARNA_PET == 3 && ALL_PETS == 4, "keep saved invitations stable");
int friendStory(int pet) {
    return pet == ANDARNA_PET ? Q_COAST : Q_BELL;
}
bool validFriendTrail(const Save *p) {
    if (!p->followFriend)
        return true;
    if (p->followFriend > ALL_PETS || p->followNotice || p->followFlag || p->followWork ||
        p->followPlace)
        return false;
    int pet = p->followFriend - 1;
    if (p->followArea)
        return sites[petSite(pet)].area + 1 == p->followArea && petFindable(p, pet);
    if (pet != ANDARNA_PET)
        return p->tracked == Q_BELL;
    switch (p->tracked) {
    case Q_KNOCK: case Q_LIGHT: case Q_WATERBELL:
    case Q_KEEPER: case Q_EMBER: case Q_DEEP:
        return true;
    default: return false;
    }
}

void handleFriends(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (g->page == NAMING) {
        editName(g, h);
        return;
    }
    if (h & (UP | DOWN)) {
        static const int order[FRIEND_PAGES] = {HARE, BELLWING, FIRST_LODGER, FIRST_LODGER + 1, FIRST_LODGER + 2, FIRST_LODGER + 3, PETS};
        int at = 0;
        while (at < FRIEND_PAGES - 1 && order[at] != g->row)
            at++;
        g->row = order[(at + (h & UP ? FRIEND_PAGES - 1 : 1)) % FRIEND_PAGES];
        g->notice = 0;
        g->respond = 0;
        return;
    }
    Save *p = &g->p;
    int k = g->row;
    if (k == PETS) {
        if (h & A)
            openAlbum(g);
        return;
    }
    if (k >= FIRST_LODGER) {
        int pet = k - FIRST_LODGER;
        if (h & A && petFindable(p, pet)) {
            followSpot(g, petSite(pet));
            g->page = PLAY;
            note(g, "The needle knows the way");
            g->sound = RUSTLE;
        } else if ((h & A) && !metPet(p, pet)) {
            int story = friendStory(pet);
            if (story != Q_BELL)
                story = copyLead(g, story);
            trackQuest(g, story);
            p->followFriend = pet + 1;
            g->save = 1;
            g->page = PLAY;
            note(g, questTitle(story));
            g->sound = RUSTLE;
        } else if (h & X && metPet(p, pet)) { // Only saying hello. It's a book.
            static const int voices[ALL_PETS] = {SQUAWK, PURR, WOOF, CHIME};
            g->respond = 100;
            g->sound = voices[pet];
        }
        return;
    }
    if (!adopted(p, k)) {
        if (h & A) {
            trackQuest(g, k == HARE ? Q_LAMP : Q_BELL);
            g->page = PLAY;
            note(g, questTitle(p->tracked));
            g->sound = RUSTLE;
        }
        return;
    }
    if (h & Y) {
        g->naming = k;
        g->page = NAMING;
        g->nickname = petName(p, k);
        g->letter = 0;
        g->notice = 0;
        return;
    }
    bool guard = k == BELLWING && watchesTown(p);
    if (h & A) {
        if (guard) {
            note(g, "Cinder guards Brindlewick");
            return;
        }
        p->resting ^= 1 << k;
        g->save = 1;
        g->sound = BELL;
        note(g, following(p, k) ? "Ready to explore" : "Resting in Hearthvale");
        return;
    }
    if (h & SHOT && k == BELLWING && p->hop & STOOD_TALL) { // Big or little, whenever they like
        growCinder(g, !cinderGrown(p));
        g->respond = 100;
        note(g, cinderGrown(p) ? "Taller than the door!" : "Just the size for a nest");
        return;
    }
    if (h & X) {
        if (guard && (p->area != FIELD || dist(p->x + 3, p->z - 1) > 20)) {
            note(g, "Visit the bell to give a treat");
            return;
        }
        if (!guard && !following(p, k) && p->area != HOME) {
            note(g, "Call your friend first");
            return;
        }
        int *level = k == HARE ? &p->rabbitBond : &p->drakeBond;
        if (*level >= 5) {
            g->respond = 100;
            g->sound = k == HARE ? BIRD : BELL;
            note(g, k == HARE ? "A happy leap!" : "A song for you!");
        } else if (changeStock(p, k == HARE ? STARBLOOM : TROUT, -1)) {
            ++*level;
            g->respond = 100;
            g->sound = CHIME;
            g->save = 1;
            note(g, "A favorite treat!  +1 heart");
        } else
            note(g, k == HARE ? "Find a blue starbloom" : "Catch a river trout");
    }
}

static void remember(Party *party, Point where) {
    if (party->length) {
        Point last = party->path[party->start];
        if (dist(last.x - where.x, last.z - where.z) < .191f)
            return;
    }
    party->start = (party->start + 1) % COUNT(party->path);
    party->path[party->start] = where;
    if (party->length < COUNT(party->path))
        party->length++;
}
static Point past(const Party *a, int n) {
    return a->path[(a->start + COUNT(a->path) - n) % COUNT(a->path)];
}
static bool pathFree(int area, Point a, Point b) {
    // Keep a small radius even for the flying animal. Avoid cutting
    // through furniture, hexagonal trunks or the edge of the bridge.
    float x = b.x - a.x, z = b.z - a.z;
    int n = (int)(dist(x, z) * 3) + 1;
    for (int i = 1; i <= n; i++)
        if (solid(area, a.x + x * i / n, a.z + z * i / n, .18f))
            return false;
    return true;
}
// At the Kettle, make room for the two people passing the soup.
// Use the usual tests for walls, crowds and the other followers.
static bool atSupper(const Save *p) {
    return p->area == FIELD && (p->lid & LID_LEVEL) && !p->riding &&
           dist(p->x - sites[ONION_BENCH].x, p->z - sites[ONION_BENCH].z) < 3.45f;
}

static Point offsetOf(const Game *g, int kind, Point origin) {
    const Save *p=&g->p;
    float s = sinf(p->yaw), c = cosf(p->yaw);
    float w = (kind == HARE ? 1.16f : cinderGrown(p) ? -1.62f : -1.054f) * (p->riding ? 1.37f : 1);
    if (p->braid & WALK_CLOSE)
        w *= .8f;
    // With a full party the two taller companions take the back rank.
    float ahead = kind == HARE && walkingWithYou(p) ? .96f :
                  kind == BELLWING && p->pets & WALKIES ? (cinderGrown(p) ? 1.48f : 1.09f) : .574f;
    static const float offset[] = {1, .74f, -.94f, .43f, -.42f, 0, 1.36f, -1.36f};
    bool guest = kind == BELLWING && atSupper(p);
    for (int j = guest ? -2 : 0; j < COUNT(offset); j++) {
        float forward = j < 0 ? -.23f : j == 5 ? ahead + .66f : j >= 6 ? .04f : ahead;
        float side = j < 0 ? (j == -2 ? -2.1f : 2.1f) : w * offset[j];
        Point pt = {origin.x + c*side + forward*s, origin.z - s*side + forward*c};
        if (!pathFree(p->area, origin, pt) || occupied(g,p->area,pt.x,pt.z,.215f))
            continue;
        // The mirrored fallback used to put both pets on a single spot
        // when a fence or a bystander blocked the usual shoulder.
        const Buddy *reed=g->party.pet+HARE;
        if (kind==BELLWING && reed->active && dist(pt.x-reed->x,pt.z-reed->z)<.82f)
            continue;
        if (p->pets & WALKIES && g->pets.area==p->area &&
            dist(pt.x-g->pets.dog.x,pt.z-g->pets.dog.z)<.85f)
            continue;
        if (walkingWithYou(p) && g->together.area==p->area &&
            dist(pt.x-g->together.x,pt.z-g->together.z)<.83f)
            continue;
        return pt;
    }
    return origin;
}

// One glance when asked for lights. Reed listens first, a lone Cinder
// banks before settling, Sasha turns at heel. Never send them through
// scenery or let a request take the lead away from the fox hunt.
bool companionGlance(const Game *g, int who, float x, float z, float *yaw) {
    const Save *p = &g->p;
    int age = LIGHTS_FOR - g->next.lights;
    if (age >= 210 || !steadyTrail(g) || g->page != PLAY || g->moving || g->target >= 0 ||
        g->braid.ahead || g->fight.conflict || g->attack || g->shield || g->dodge ||
        g->y || g->gait.gliding || g->gait.over || p->riding || drawing(g) || rowing(g) ||
        (who != FIND_REED && following(p, HARE)) ||
        (who == FIND_DOG && following(p, BELLWING)))
        return false;
    int id = goal(g)->site;
    if ((unsigned)id >= SITES || !couldBeIn(id, p->area) || !siteStands(g, id))
        return false;
    Site s = liveSite(g, id);
    float gap = dist(p->x - s.x, p->z - s.z);
    if (s.area != p->area || gap < 2.5f || gap > 8 || dist(x - p->x, z - p->z) > 3 ||
        !visibleSite(g, p->x, p->z, id) || !visibleSite(g, x, z, id))
        return false;
    *yaw = atan2f(s.x - x, s.z - z);
    return true;
}

// A howling pipe, on the safe bank. Reed has long ears and enough
// sense to stop listening once we've found the crack. No change of goal.
static bool hearPipe(const Game *g, const Buddy *b, float *heading) {
    const Save *p = &g->p;
    if (p->area != TOOTH_GAP || p->drove & (DROVE_REED | DROVE_PIN | DROVE_SILENT) ||
        g->page != PLAY || g->moving || !storyGuide(g) || g->pin ||
        (g->target >= 0 && g->target != HERD_GATE) ||
        inDanger(p) || g->fight.conflict || g->attack || g->shield || g->dodge ||
        g->y || b->still > 205 || dist(b->x - p->x, b->z - p->z) > 3)
        return false;
    const Site *pipe = &sites[WIND_REED];
    if (dist(pipe->x - b->x, pipe->z - b->z) > 8 ||
        !visibleSite(g, b->x, b->z, WIND_REED))
        return false;
    *heading = atan2f(pipe->x - b->x, pipe->z - b->z);
    return true;
}

static void walkWith(const Game *g, Party *a, int kind, Point origin) {
    const Save *p=&g->p;
    Buddy *b = a->pet + kind;
    // Reed comes to hear the whistle, then waits behind the hurdle
    // while the traveler goes through. Keep clear of the flock's run.
    if (p->area == TOOTH_GAP) {
        if (origin.z > -10.6f && b->active) {
            b->speed = 0;
            return;
        }
        origin.z = fminf(origin.z, -12.2f);
    }
    Point pt;
    if (!finderStep(g, kind + FIND_REED, &pt) || !pathFree(p->area, origin, pt))
        pt = offsetOf(g, kind, origin);
    if (p->area == TOOTH_GAP)
        pt.z = fminf(pt.z, -11.52f);
    if (!b->active || b->stuck >= 120 || dist(origin.x - b->x, origin.z - b->z) > 10.7f) {
        *b = (Buddy){.active = true, .x = pt.x, .z = pt.z, .yaw = p->yaw};
        return;
    }
    Point here = {b->x, b->z};
    if (!pathFree(p->area, here, pt)) {
        // Breadcrumbs belong to the player. Search from newest to
        // oldest for a visible point that rounds the obstruction.
        for (int j = 0; j < a->length; j += 2) {
            Point next = past(a, j);
            if (pathFree(p->area, here, next)) {
                pt = next;
                break;
            }
        }
    }
    float x = pt.x - b->x, z = pt.z - b->z, d = dist(x, z);
    float stride = fminf(d * 5.8f, p->riding ? 14.1f : 9.49f) * DT;
    if (d > .067f)
        slide(p->area, &b->x, &b->z, stride * x / d, stride * z / d, .18f);
    float moved = dist(b->x - here.x, b->z - here.z);
    b->stuck = d > .52f && moved < .003f ? b->stuck + 1 : 0;
    bool quiet = d <= .29f && moved < .002f && !g->moving && !g->fight.conflict && !p->riding &&
                 g->y == 0 && !g->attack;
    if (quiet) {
        if (b->still < 240)
            ++b->still;
    } else
        b->still = 0;
    // A pause to read a sign is shorter than a rest. Let a bellwing
    // settle over the last half second, then spring up on the first step.
    if (kind == BELLWING)
        b->settled = clamp(b->settled + (b->still > (atSupper(p) ? 9 : 135) ? 1 / 43.f : -1 / 15.f), 0, 1);
    else {
        bool listen = b->still > 66 && b->still < 172;
        b->settled = clamp(b->settled + (listen ? 1 / 29.f : -1 / 13.f), 0, 1);
    }
    float heading = d > .29f ? atan2f(x, z) : p->yaw;
    if (b->still > 74) {
        // Look back to the traveler first, then greet the other animal.
        const Buddy *other = &a->pet[kind == HARE ? BELLWING : HARE];
        bool greet =
            b->still > 166 && other->active && dist(b->x - other->x, b->z - other->z) < 2.79f;
        Point face = greet ? (Point){other->x, other->z} : origin;
        heading = atan2f(face.x - b->x, face.z - b->z);
    }
    if (d <= .29f && p->area==FIELD && !g->moving && !g->fight.conflict) {
        // Point out unfamiliar wildlife without moving off the player's path.
        float best = kind==HARE ? 10.f : 14.f;
        for(int n=0;n<g->wild.count;n++) {
            int animal=homeOf(&g->wild,n)->kind;
            if(animal<IVI_PAGES || sketched(p,animal)) continue;
            Point pt=g->wild.animal[n].at;
            float gap=dist(pt.x-b->x,pt.z-b->z);
            if(gap<best && clear(p->area,b->x,b->z,pt.x,pt.z)) {
                best=gap;
                heading=atan2f(pt.x-b->x,pt.z-b->z);
            }
        }
    }
    bool pointing = b->still > (kind == HARE ? 24 : 44) &&
                    (companionGlance(g, kind + FIND_REED, b->x, b->z, &heading) ||
                     watchNeighbor(g, kind + FIND_REED, b->x, b->z, &heading) ||
                     (kind == HARE && hearPipe(g, b, &heading)));
    float speed = b->still > 74 || pointing ? .048f : .196f;
    float turn = clamp(remainderf(heading - b->yaw, 2 * PI), -speed, speed);
    b->yaw = remainderf(b->yaw + turn, 2 * PI);
    float lean = pointing && kind == BELLWING ? 2.66f * (1 - b->settled)
                                               : clamp(b->speed * .62f, 0, 2.66f);
    b->bank += clamp(-turn * lean - b->bank, -.041f, .041f);
    b->speed = clamp(b->speed + .27f * (moved / DT - b->speed), 0, 10);
    b->phase = kind == HARE ? nextBound(b->phase, moved, REED_SIZE, b->speed)
                            : fmodf(b->phase + moved * 2.411f, 2 * PI);
}
void follow(Game *g) {
    Party *a = &g->party;
    Save *p = &g->p;
    if (a->area != p->area)
        *a = (Party){.area = p->area};
    if (!(p->flags & (HATCH | REED)))
        return;
    Point origin=g->gait.over?g->gait.lastGround:(Point){p->x,p->z};
    remember(a, origin);
    for (int k = 0; k < PETS; k++) {
        Buddy *b = &a->pet[k];
        bool resting = adopted(p, k) && !following(p, k);
        if (k == BELLWING && watchesTown(p)) {
            *b = (Buddy){.active = p->area == FIELD,
                         .x = -3,
                         .z = -1.11,
                         .yaw = PI + .5f * sinf(g->tick * .015f)};
        } else if (adopted(p, k) && p->area == HOME &&
                   placedAt(p, k == HARE ? HARE_BASKET : WING_NEST)) {
            // The stationary pet belongs to the furniture. Its follower
            // resumes on walkable ground outside unless asked to stay.
            *b = (Buddy){0};
        } else if (resting && p->area == HOME) {
            *b = (Buddy){.active = true,
                         .settled = 1,
                         .x = k == HARE ? -2.66f : 2.88f,
                         .z = -1.42f,
                         .yaw = PI - .271f};
        } else if (resting && p->area == FIELD && !(p->flags & DEED)) {
            *b = (Buddy){.active = true,
                         .x = k == HARE ? sites[BURROW].x : -3,
                         .z = k == HARE ? sites[BURROW].z : -1.11,
                         .yaw = PI};
        } else if (following(p, k) && (outside(p->area) || p->area == HOME || p->area == INN ||
                                       (k == HARE && p->area == TOOTH_GAP) ||
                                       p->area == SCHOOLROOM || (p->area == SNOW_FAIR && p->braid) ||
                                       // A bellwing can follow the raft over the water. The palace is still indoors.
                                       (k == BELLWING && p->area == KINGS_REST))) {
            walkWith(g, a, k, origin);
        } else
            b->active = false;
    }
}
