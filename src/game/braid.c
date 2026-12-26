#include "game.h"
#include <math.h>
#include <stdio.h>

static const Chapter pockets[] = {
    {1, {0, BRAID_RACK, "Bobbin's little loom"},
     "A fox has come apart at the seams. Bobbin sent me the tail. It's got a keyhole.",
     "Up the lane behind the cottage. Look for a loom inside the red shed at the Midwinter Fair."},
    {1, {0, MITTEN_TUFT, "Wool by the sledges"},
     "We need a strand to match his tail. Loose wool at the sledges will do. Or take a bloom or comb to the loom.",
     "Look east as you come up the lane. On the Friends page press L2. A friend can help with the search."},
    {1, {0, BRAID_RACK, "Make a finder's loop"},
     "Bobbin is holding two ends. I have a third. I can try a pattern without spending anything.",
     "Back to the red shed. Slip a strand over the middle one at each notch. Check the cost before tying."},
    {1, {0, FOX_CURL, "A curl of red thread"},
     "Pockets used to run to the sound of a snowball hitting a tin man. Someone should look there.",
     "Between the tin men and the fire. Open Friends and press L2 to send someone ahead."},
    {1, {0, FOX_SOLE, "One square foot"},
     "One foot is square. Which way did he go? There's something under the great tree.",
     "Look just west of the tree. Or pick Pockets in the Finders list on the Friends page."},
    {1, {0, FOX_DEN, "Where the snow ticks"},
     "Square, round, round, round. The prints go past the castle. The tail's begun to tick.",
     "Listen or watch the three signs. Answer from left to right with the arrows. A friend can take the last turn."},
    {1, {0, BRAID_RACK, "A fox in my coat"},
     "He was looking after something. It's still in his pocket. Take him to Bobbin's little loom.",
     "Back to the red shed at the fair. The loom is to the left of the door."},
    {0, {0, -1, "Someone to look for"},
     "Pockets knows the way now. So do we. He keeps the little shoe in his tummy, just in case.",
     "L2 on Friends finds supplies in Hearthvale. Try another game with Pockets at the loom."}
};
bool braidOpen(const Save *p) {
    return (p->flags & DEED) != 0;
}
bool validBraid(const Save *p) {
    unsigned k = p->braid;
    if (!k)
        return true;
    if (!braidOpen(p) || !(k & FOX_MISSING) || (k & ~BRAID_MASK))
        return false;
    if (loopDye(k) == 1 && !(k & FOX_WOOL))
        return false;
    if ((k & FOX_TUCK && !loopDye(k)) || (k & FOX_PRINT && !(k & FOX_TUCK)) ||
        (k & FOX_FOUND && !(k & FOX_PRINT)) || (k & FOX_HOME && !(k & FOX_FOUND)))
        return false;
    if ((hidAgain(k) || (k & (FOX_CHAT | FOX_STAR))) && !(k & FOX_HOME))
        return false;
    return foundWith(k) < FIND_KINDS && (!foundWith(k) || (k & FOX_FOUND));
}
const Chapter *braidChapter(const Save *p) {
    unsigned k = p->braid;
    return pockets + (!k ? 0 : k & FOX_HOME ? 7 : k & FOX_FOUND ? 6 : k & FOX_PRINT ? 5 :
                      k & FOX_TUCK ? 4 : loopDye(k) ? 3 : k & FOX_WOOL ? 2 : 1);
}
const Task *braidTask(const Save *p, int q) {
    if (q != Q_POCKETS || !braidOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &braidChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}
const char *braidHint(const Save *p, int q) {
    return q == Q_POCKETS && braidOpen(p) ? braidChapter(p)->hint : NULL;
}
const char *braidAsk(Game *g, int site) {
    Save *p = &g->p;
    if (site != BOBBIN || !braidOpen(p))
        return NULL;
    if (!p->braid) {
        p->braid = FOX_MISSING;
        leadQuest(g, Q_POCKETS);
        g->save = 1;
        return "I'm Bobbin. Mind the pins! I made a fox when I was six, to find children in the snow. Off he went this morning. His tail came back. Come to my little loom?";
    }
    if ((p->braid & FOX_HOME) && !(p->braid & FOX_CHAT)) {
        p->braid |= FOX_CHAT;
        g->save = 1;
        return "There's a new seam in my apron. Look. One tight little square stitch. He sat up last night and mended me.";
    }
    return NULL;
}
bool braidSite(const Save *p, int i) {
    if (!braidOpen(p))
        return false;
    unsigned k = p->braid;
    if (i == BRAID_RACK)
        return true;
    if (i == MITTEN_TUFT)
        return k && !(k & FOX_WOOL) && !loopDye(k);
    if (i < FOX_CURL || i > FOX_DEN)
        return false;
    return hidAgain(k) ? i == FOX_CURL + hidAgain(k) - 1 :
           loopDye(k) && !(k & FOX_FOUND) && i == braidChapter(p)->task.site;
}
int activeFinder(const Save *p, int who) {
    if (who == OWN_FEET)
        return true;
    if ((!outside(p->area) && p->area != SNOW_FAIR) || p->riding || p->area == STARLESS)
        return false;
    switch (who) {
    case FIND_REED: return following(p, HARE);
    case FIND_CINDER: return following(p, BELLWING);
    case FIND_DOG: return !!(p->pets & WALKIES);
    case FIND_MATE: return walkingWithYou(p);
    case FIND_BIRD: return !!(p->pets & ON_SHOULDER);
    default: return false;
    }
}
void finderName(const Save *p, int who, char out[48]) {
    static const char *const names[] = {"On my own", "Reed", "Cinder", "Sasha", "My friend", "Stellum"};
    if (who == FIND_REED || who == FIND_CINDER) {
        nameText(petName(p, who - FIND_REED), out);
        if (*out)
            return;
    }
    int n = partnerOf(p);
    snprintf(out, 48, "%s", who == FIND_MATE && (unsigned)n < NEWCOMERS ? newNames[n] : names[who]);
}
static int helper(const Game *g) {
    const Save *p = &g->p;
    if (g->braid.goal && activeFinder(p, g->braid.scout))
        return g->braid.scout;
    for (int who = 1; who < FIND_KINDS; ++who)
        if (activeFinder(p, who))
            return who;
    return OWN_FEET;
}
int finderRows(const Save *p) {
    return p->school & BED_LESSON ? SEEK_COUNT : SEEK_PIP;
}
int braidTarget(const Game *g, int row) {
    const Save *p = &g->p;
    if (row == SEEK_FOX) {
        if (hidAgain(p->braid))
            return FOX_CURL + hidAgain(p->braid) - 1;
        if (p->braid & FOX_HOME)
            return BRAID_RACK;
        return braidChapter(p)->task.site;
    }
    if (row == SEEK_WIRE && loopDye(p->braid) && curtainOpen(p)) {
        if (p->area == FIELD)
            return OSIER_STEPS;
        if (p->area == OSIER_TOWN)
            return p->curtain & (SAW_COUNTER | HAS_SPOOL) ? DIVER_JETTY : SPOOL_STAND;
    }
    if (row == SEEK_PIP && loopDye(p->braid) && (p->school & BED_LESSON) && p->area == WINDMERE)
        return APPLE_PIP;
    if (row == SEEK_HOME)
        return COTTAGE;
    if (!loopDye(p->braid) || p->area != FIELD || row < SEEK_BLOOM || row > SEEK_GLASS)
        return -1;
    return nearestSource(p, row == SEEK_GLASS ? SKY_GLASS : row == SEEK_COMB ? COMB : STARBLOOM);
}
void openFinders(Game *g) {
    Braid *b = &g->braid;
    b->helper = helper(g);
    b->mode = RACK_PACK;
    b->row = loopDye(g->p.braid) && g->p.area == FIELD ? SEEK_BLOOM : SEEK_FOX;
    g->page = BRAID_PAGE;
    g->notice = b->miss = 0;
    g->sound = RUSTLE;
}
int braidMove(int kind, int turn) {
    static const int weaving[LOOP_KINDS][LOOP_TURNS] = {
        {LEFT, RIGHT, LEFT, LEFT, RIGHT}, {RIGHT, RIGHT, LEFT, RIGHT, LEFT}, {LEFT, RIGHT, RIGHT, LEFT, LEFT}};
    return weaving[kind][turn];
}
int strandAt(int kind, int woven, int slot) {
    // Pull the chosen outer strand across the middle one. Unpick from the
    // newest row to trace a strand back to the peg it started on.
    while (woven > 0) {
        int from = braidMove(kind, --woven) == LEFT ? 0 : 2;
        if (slot == from)
            slot = 1;
        else if (slot == 1)
            slot = from;
    }
    return slot;
}
int foxCall(int den, int turn) {
    static const int keys[][3] = {{LEFT, UP, RIGHT}, {UP, LEFT, LEFT}, {RIGHT, UP, UP}, {UP, RIGHT, LEFT}};
    return keys[den][turn];
}
const char *loopColour(int kind) {
    static const char *const names[] = {"Wool", "Starbloom", "Honeycomb"};
    return names[kind];
}

static void openRack(Game *g, int mode) {
    Braid *b = &g->braid;
    b->mode = mode;
    b->moves = b->miss = b->answer = g->notice = 0;
    b->row = 0;
    g->page = BRAID_PAGE;
    g->sound = RUSTLE;
}
static void finishRack(Game *g) {
    g->page = PLAY;
    g->sound = RUSTLE;
    g->notice = 0;
}
const char *braidVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!braidSite(p, site) || sites[site].area != p->area)
        return NULL;
    if (site == BRAID_RACK) {
        if (!p->braid) {
            p->braid = FOX_MISSING;
            leadQuest(g, Q_POCKETS);
            g->save = 1;
            openRack(g, RACK_FIRST);
        } else if (p->braid & FOX_HOME)
            openRack(g, RACK_SLEEP);
        else if (p->braid & FOX_FOUND) {
            p->braid |= FOX_HOME;
            gainExperience(p, 65);
            train(g, EXPLORING, 4);
            g->save = 1;
            openRack(g, RACK_RETURN);
            g->sound = CHIME;
        } else
            openRack(g, loopDye(p->braid) ? RACK_WORN : RACK_CHOICE);
        return NULL;
    }
    if (site == MITTEN_TUFT) {
        p->braid |= FOX_WOOL;
        g->save = 1;
        g->sound = RUSTLE;
        if (helper(g) == FIND_DOG)
            return "Sasha digs twice, sneezes and produces a whole ball of wool. It's still attached to the mitten. Just the loose bit for us.";
        return "Somebody's mitten has been down the hill without them. There's enough loose wool to take a strand back to the loom.";
    }
    if (site == FOX_DEN || hidAgain(p->braid)) {
        g->braid.helper = helper(g);
        openRack(g, RACK_CALL);
        return NULL;
    }
    g->save = 1;
    g->sound = site == FOX_CURL ? TONE_LOW : TONE_HIGH;
    if (site == FOX_CURL) {
        p->braid |= FOX_TUCK;
        return "A red stitch, and a dent. Three round paw prints. One square. The tree has bits of white stuffing underneath it.";
    }
    p->braid |= FOX_PRINT;
    return "The square one's a shoe. There's another little shoe just like it sewn on the tail. Something's ticking beyond the castle.";
}

static void finders(Game *g, unsigned h) {
    Save *p = &g->p;
    Braid *b = &g->braid;
    if (h & (B | SELECT)) {
        g->page = h & B ? BOOK : PLAY;
        g->sound = RUSTLE;
        return;
    }
    if (h & (UP | DOWN)) {
        int rows = finderRows(p);
        b->row = (b->row + (h & UP ? rows - 1 : 1)) % rows;
    } else if (h & (LEFT | RIGHT)) {
        do {
            b->helper = (b->helper + (h & LEFT ? FIND_KINDS-1 : 1)) % FIND_KINDS;
        } while (!activeFinder(p, b->helper));
    } else if (h & Y) {
        p->braid ^= WALK_CLOSE;
        g->save = 1;
        g->sound = BELL;
        return;
    } else if (h & A) {
        int site = braidTarget(g, b->row);
        if (site < 0) {
            g->sound = WEIGHT;
            return;
        }
        finishRack(g);
        if (!activeFinder(p, b->helper))
            b->helper = OWN_FEET;
        b->scout = b->helper;
        b->goal = site + 1;
        b->arrived = 0;
        followSpot(g, site);
        if (b->helper == FIND_BIRD) {
            g->sound = SQUAWK;
            note(g, "Stellum calls the way");
        } else if (b->helper == FIND_DOG) {
            g->sound = WOOF;
            note(g, "Sasha has the scent");
        } else if (b->helper)
            note(g, "Watch who moves ahead");
        else
            note(g, "Follow the needle");
        return;
    } else
        return;
    g->sound = UI;
}
static bool canTie(const Save *p, int kind) {
    return kind == SCRAP_LOOP ? (p->braid & FOX_WOOL) != 0 :
        stock(p, kind == WAX_LOOP ? COMB : STARBLOOM) > 0;
}
static void tie(Game *g) {
    Braid *b = &g->braid;
    Save *p = &g->p;
    if (loopDye(p->braid) || !canTie(p, b->row))
        return;
    if (b->row != SCRAP_LOOP && !changeStock(p, b->row == WAX_LOOP ? COMB : STARBLOOM, -1))
        return;
    p->braid |= (b->row + 1) * LOOP_DYE;
    gainExperience(p, 25);
    g->save = 1;
    openRack(g, RACK_WORN);
    g->sound = CHIME;
}
static void foundFox(Game *g) {
    Save *p = &g->p;
    int who = g->braid.helper;
    finishRack(g);
    if (hidAgain(p->braid)) {
        p->braid = (p->braid & ~(3u * FOX_PLAY)) | FOX_STAR;
        note(g, "Pockets awards you a star!");
    } else {
        p->braid |= FOX_FOUND | (who * FOX_HELP);
        note(g, "Take him to the little loom");
    }
    g->sound = CHIME;
    g->save = 1;
}
void braidInput(Game *g, Cmd c) {
    Braid *b = &g->braid;
    Save *p = &g->p;
    unsigned h = c.hit;
    if (b->mode == RACK_PACK) {
        finders(g, h);
        return;
    }
    if (h & (B | SELECT)) {
        if ((h & B) && (b->mode == RACK_WEAVE || b->mode == RACK_ASK)) {
            b->mode = RACK_CHOICE;
            b->miss = b->moves = 0;
            g->sound = RUSTLE;
        } else
            finishRack(g);
        return;
    }
    // Listen once. A traveler who can already read the arrows can answer
    // straight away. X plays the same three notes again. No timeout.
    if (b->mode == RACK_CALL && !b->moves && b->answer < FOX_BEAT*FOX_TAPS) {
        if (++b->answer % FOX_BEAT == 6) {
            int key = foxCall(hidAgain(p->braid), b->answer / FOX_BEAT);
            g->sound = key == LEFT ? TONE_LOW : key == RIGHT ? TONE_HIGH : TONE_MIDDLE;
        }
    }
    switch (b->mode) {
    case RACK_CHOICE:
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            b->row = (b->row + (h & (UP | LEFT) ? LOOP_KINDS-1 : 1)) % LOOP_KINDS;
            b->miss = 0;
            g->sound = UI;
        } else if (h & A) {
            if (!canTie(p, b->row)) {
                b->miss = 1;
                g->sound = WEIGHT;
                break;
            }
            b->mode = RACK_WEAVE;
            b->moves = b->miss = 0;
            g->sound = RUSTLE;
        }
        break;
    case RACK_WEAVE:
    case RACK_CALL: {
        bool call = b->mode == RACK_CALL;
        int turn = call ? foxCall(hidAgain(p->braid), b->moves) : braidMove(b->row, b->moves);
        if (h & X) {
            b->answer = b->moves = b->miss = 0;
            g->sound = FOOT;
            break;
        }
        if (call && b->moves == 2 && b->helper && (h & Y)) {
            foundFox(g);
            break;
        }
        if (h & (LEFT | RIGHT | UP | DOWN)) {
            if ((h & (LEFT | RIGHT | UP | DOWN)) != (unsigned)turn) {
                b->miss = 1;
                g->sound = WEIGHT;
            } else {
                b->moves++;
                b->miss = 0;
                g->sound = turn == LEFT ? TONE_LOW : turn == RIGHT ? TONE_HIGH : TONE_MIDDLE;
                if (call && b->moves == 3)
                    foundFox(g);
                else if (!call && b->moves == LOOP_TURNS)
                    b->mode = RACK_ASK;
            }
        }
        break;
    }
    case RACK_ASK:
        if (h & A)
            tie(g);
        break;
    case RACK_SLEEP:
        if ((h & Y) && !hidAgain(p->braid)) {
            int den = (p->sunrises + g->tick / 60) % 3 + 1;
            p->braid |= den * FOX_PLAY;
            g->save = 1;
            finishRack(g);
            g->sound = TONE_TOP;
            note(g, "L2 on Friends to find him");
        } else if (h & A)
            finishRack(g);
        break;
    case RACK_FIRST:
        if (h & A)
            openRack(g, RACK_CHOICE);
        break;
    default:
        if (h & A)
            finishRack(g);
        break;
    }
}

// Read the same first clear turn as the brass needle, never the straight line
// through a stall. Looking at the map or changing leaders cannot spend a turn.
void scoutTick(Game *g) {
    Braid *b = &g->braid;
    const Save *p = &g->p;
    b->ahead = false;
    if (!b->goal || g->page != PLAY)
        return;
    int site = b->goal - 1;
    // The second bark can fall a step after the needle clears. Stop
    // the pair if the traveler changes course or trouble starts.
    if (b->arrived < 0) {
        if ((g->pin && spotPin(g)!=site) || sites[site].area!=p->area ||
            g->fight.conflict || !activeFinder(p,FIND_DOG))
            b->arrived = 1;
        else if (!++b->arrived) {
            b->arrived = 1;
            if (!g->sound)
                g->sound = WOOF;
        }
    }
    if (spotPin(g) != site) {
        if (g->pin || sites[site].area != p->area || dist(sites[site].x-p->x, sites[site].z-p->z) > 3)
            b->goal = 0;
        return;
    }
    if (g->fight.conflict || g->gait.over || g->gait.gliding ||
        !b->scout || !activeFinder(p, b->scout))
        return;
    Point turn;
    float left;
    if (!guideTurn(g, &turn, &left))
        return;
    float x = turn.x-p->x, z = turn.z-p->z, d = dist(x, z);
    if (left < 4 && !b->arrived && p->area==sites[site].area && !g->sound) {
        b->arrived = b->scout == FIND_DOG ? -18 : 1;
        if (!g->notice)
            note(g, b->scout == FIND_BIRD ? "Stellum says, 'Here, HERE!'" :
                    b->scout == FIND_CINDER ? "A warm draft. Very close!" :
                    b->scout == FIND_REED ? "Both ears are up!" :
                    b->scout == FIND_DOG ? "Two little barks. Nearly!" : "Your friend points ahead");
        g->sound = b->scout == FIND_BIRD ? SQUAWK : b->scout == FIND_DOG ? WOOF : TONE_HIGH;
    }
    if (d < 1.6f || b->scout == FIND_BIRD)
        return;
    float side = b->scout == FIND_REED || b->scout == FIND_MATE ? .81f : -.88f;
    float n = fminf(d-.47f, p->braid & WALK_CLOSE ? 2.19f : 3.03f);
    float r = b->scout == FIND_DOG ? .42f : b->scout == FIND_MATE ? .36f : .24f;
    // Keep the leading animal clear of the two rows at heel. If a cart
    // or doorway blocks one shoulder, try the other one, then the path.
    if (n < 1.94f)
        return;
    for (int i=0;i<3;i++) {
        float arm = i==0 ? side : i==1 ? -side : 0;
        float sx=p->x+(x*n+z*arm)/d, sz=p->z+(z*n-x*arm)/d;
        if (!solid(p->area,sx,sz,r) && !occupied(g,p->area,sx,sz,r)) {
            b->x=sx;
            b->z=sz;
            b->ahead=true;
            break;
        }
    }
}
static bool shoulderClear(const Game *g, Point here, Point to, float radius) {
    float h=surface(g->p.area,g->p.x,g->p.z);
    for (int i=1;i<=5;i++) {
        float x=here.x+(to.x-here.x)*i*.2f;
        float z=here.z+(to.z-here.z)*i*.2f;
        if (solid(g->p.area,x,z,radius) || fabsf(surface(g->p.area,x,z)-h)>=.8f)
            return false;
    }
    return !occupied(g,g->p.area,to.x,to.z,radius);
}
bool finderStep(const Game *g, int who, Point *pt) {
    const Braid *b = &g->braid;
    if (who<FIND_REED || who>FIND_MATE || !b->ahead || b->scout != who || g->page != PLAY || !b->goal || spotPin(g) != b->goal-1)
        return false;
    *pt = (Point){b->x, b->z};
    // Taking the lead from directly behind used to leave the walker
    // stuck at heel. Round the traveler on a short arc. The usual grade
    // and obstacle checks still apply to each step of the detour.
    const Save *p=&g->p;
    Point here;
    if (who==FIND_MATE)
        here=(Point){g->together.x,g->together.z};
    else if (who==FIND_DOG)
        here=(Point){g->pets.dog.x,g->pets.dog.z};
    else {
        const Buddy *pet=g->party.pet+(who-FIND_REED);
        if (!pet->active)
            return true;
        here=(Point){pet->x,pet->z};
    }
    float dx=b->x-here.x, dz=b->z-here.z, d2=dx*dx+dz*dz;
    float u=p->x-here.x, v=p->z-here.z;
    if (d2<.01f || dist(u,v)<.62f)
        return true;
    float t=clamp((u*dx+v*dz)/d2,0,1);
    if (t>0 && dist(u-t*dx,v-t*dz)<.94f) {
        float a=atan2f(-u,-v), turn=remainderf(atan2f(b->x-p->x,b->z-p->z)-a,2*PI);
        float radius=who==FIND_DOG?.42f:who==FIND_MATE?.36f:.24f;
        const float rings[]={1.51f,1.22f};
        // Check the whole arc before setting off. Checking only its first
        // step can make a companion alternate sides forever beside a stall.
        float arcs[]={turn, turn>0 ? turn-2*PI : turn+2*PI};
        for (int side=0;side<2;side++) {
            int steps=(int)ceilf(fabsf(arcs[side])/.88f);
            for (int j=0;j<COUNT(rings);++j) {
                Point from=here, first=here;
                bool clear=true;
                for (int i=1;i<steps && clear;++i) {
                    float t=a+arcs[side]*i/steps;
                    Point next={p->x+rings[j]*sinf(t),p->z+rings[j]*cosf(t)};
                    clear=shoulderClear(g,from,next,radius);
                    if (i==1)
                        first=next;
                    from=next;
                }
                if (steps>1 && clear && shoulderClear(g,from,*pt,radius)) {
                    *pt=first;
                    return true;
                }
            }
        }
        return false;
    }
    return true;
}
