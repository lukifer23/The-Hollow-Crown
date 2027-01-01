#include "interface.h"
#include "animal.h"
#include "manners.h"
#include "thicket.h"
#include "dungeon.h"
#if defined(DF_IOS_PORT)
#include "DFWolves.h"
#endif

static const int slotIcon[JOB_SLOTS] = {I_LEAF, I_PACK, I_COMPASS, I_PAW, I_SHIELD};

void workPanel(const Game *g) {
    const QuestList *q = &g->index;
    const Save *p = &g->p;
    bool east = eastward(p);
    rect(0, 0, 640, 480, INK, 155);
    panel(17, 12, 606, 456);
    icon(41, 29, 36, I_BELL, GOLD);
    label(86, 26, 1, GOLD, "%s", east ? "Wardens' board" : "Bell board");
    label(east ? 335 : 288, 32, 0, TEAL, "Work");
    if (TOUCH_UI) touchButton(397, 24, 94, 42, "Notices", Y);
    else label(424, 32, 0, GOLD, "Y   Notices");
    rect(41, 70, 556, 1, GOLD, 150);
    for (int i = 0; i < JOB_SLOTS; i++) {
        bool receipt = i == q->slip && q->reply;
        int id = receipt ? q->reply : shownJob(p, i);
        const Job *j = jobAt(id);
        int y = 76 + i * 31;
        touchCell(41, y, 554, 31, TOUCH_JOB, i, 0);
        touchName(j->title);
        bool hot = i == q->slip, held = heldJob(p, i), ready = receipt || jobReady(p, i);
        rect(41, y, 554, 29, hot ? SELECTED : 0x1a273e, 255);
        if (hot)
            rect(41, y, 4, 29, GOLD, 255);
        icon(51, y + 2, 25, ready ? I_CHECK : id == SOFT_PRINTS ? I_PAW : slotIcon[i],
             ready ? TEAL : hot ? GOLD : MUTED);
        label(87, y + 3, 0, hot ? GOLD : CREAM, "%s", j->title);
        if (held)
            icon(376, y + 3, 23, workSlot(g) == i ? I_PIN : I_BOOK, TEAL);
        label(407, y + 3, 0, TEAL, "%s", j->client);
        char pay[16];
        snprintf(pay, sizeof pay, "%d", j->pay);
        label(561 - textWidth(pay, 0), y + 3, 0, GOLD, "%s", pay);
        icon(566, y + 3, 22, I_COIN, GOLD);
    }
    const Job *j = jobAt(q->reply ? q->reply : shownJob(p, q->slip));
    bool held = heldJob(p, q->slip), pay = jobReady(p, q->slip) && atBellBoard(g);
    rect(41, 237, 555, 92, 0xf8e0b0, 255);
    rect(41, 237, 5, 92, q->reply && !q->wrong ? 0x2a936d : 0xc97b47, 255);
    int id = q->reply ? q->reply : shownJob(p, q->slip);
    bool question = !q->reply && pay && jobMethod(id) == WITNESSING;
    if (question) {
        // Your own notes, while you make up your mind.
        for (int k = 0; k < j->count; k++)
            label(55, 247 + 26 * k, 0, 0x362738, "%s", commissionAt(id)->clue[jobVariant(p, q->slip)][k]);
    } else
        paragraph(!q->reply ? jobAsk(p, q->slip, id) : q->wrong ? commissionAt(id)->wrong : j->thanks,
                  55, 245, 524, 0x362738);
    if (q->choosing) {
        for (int k = 0; k < REPLIES; k++) {
            bool hot = q->answer == k + 1;
            const char *word = commissionAt(id)->answer[k];
            rect(41 + 187 * k, 338, 181, 40, hot ? SELECTED : 0x1a273e, 255);
            if (hot)
                rect(41 + 187 * k, 374, 181, 4, GOLD, 255);
            label(41 + 187 * k + (181 - textWidth(word, 0)) / 2, 345, 0, hot ? GOLD : CREAM, "%s", word);
        }
        label(-320, 397, 0, MUTED, "Left / Right   Choose");
        label(-320, 425, 0, CREAM, held ? "A   That's my answer          B   Not yet" : "A   Take this one          B   Not yet");
        return;
    }
    if (q->reply)
        label(48, 336, 0, GOLD, "%s   /   Paid %d coins", j->client, q->wrong ? j->pay / 2 : j->pay);
    else if (held)
        label(48, 336, 0, GOLD, "%s", jobTask(g, q->slip)->goal);
    else
        label(48, 336, 0, CREAM, "On the board until sunrise");
    char line[80];
    jobStatus(g, q->slip, line, sizeof line);
    if (g->notice)
        label(48, 364, 0, GOLD, "%s", g->msg);
    else if (q->letGo)
        label(48, 364, 0, RUST, "Give this job back? You can take it again.");
    else
        label(48, 364, 0, TEAL, "%s", q->reply ? "A new slip is up" : line);
    char purse[32];
    snprintf(purse, sizeof purse, "Purse   %d", p->gold);
    label(582 - textWidth(purse, 0), 364, 0, MUTED, "%s", purse);
    if (TOUCH_UI) touchButton(495, 24, 100, 42, "Quests", SHOT);
    else label(-320, 397, 0, MUTED, "Up / Down   Pick          R2   Quest list");
    label(-320, 425, 0, CREAM,
          q->reply ? "A   Read next slip          B   Back"
          : q->letGo ? "X   Yes, give it back          B   Back"
          : !held  ? mayChooseWork(p) ? "A   Accept + follow        X   Another slip        B   Back" : "A   Accept + follow          B   Back"
          : question ? "A   Say who it was        X   Give back        B   Back"
          : pay    ? "A   Collect pay        X   Give back        B   Back"
                   : "A   Show the way        X   Give back        B   Back");
}

// A strip of ribbon on a short stake, seen from the road.
static void stake(V at, float t, Color cloth) {
    taper(at.x, at.y - .1f, at.z, .07f, .05f, 1.62f, 5, 0x764a43);
    V a = {at.x, at.y + 1.46f, at.z}, last = a;
    for (int i = 1; i <= 4; i++) {
        V next = {a.x + .2f * i, a.y - .035f * i + .06f * sinf(t * 4 - i), a.z + .05f * sinf(t * 3 - i)};
        limb(last, next, .075f, .06f, 4, cloth);
        last = next;
    }
}
static void parcel(V at) {
    box3(at.x, at.y, at.z, .46f, .4f, .36f, 0xb97a4b);
    box3(at.x, at.y, at.z, .1f, .42f, .38f, 0xffe8b3);
    box3(at.x, at.y, at.z, .48f, .42f, .08f, 0xffe8b3);
}

// Two posts and a rail, with one end down. It comes up with your hands.
static void looseRail(V at, float lift, bool line) {
    for (int k = -1; k < 2; k += 2) {
        taper(at.x + 1.35f * k, at.y - .1f, at.z, .1f, .075f, 1.24f, 6, 0x764a43);
        taper(at.x + 1.35f * k, at.y + 1.12f, at.z, .11f, .02f, .12f, 6, 0xa8714f);
    }
    V fixed = {at.x - 1.4f, at.y + .82f, at.z}, loose = {at.x + 1.4f, at.y + .16f + .94f * lift, at.z - .08f};
    if (!line) {
        limb(fixed, loose, .075f, .065f, 5, 0xb97a4b);
        limb((V){fixed.x, fixed.y - .42f, fixed.z}, (V){loose.x, at.y + .4f, at.z}, .06f, .06f, 5, 0x9a6242);
        return;
    }
    V last = fixed;
    for (int i = 1; i <= 6; i++) {
        float t = i / 6.f;
        V next = {fixed.x + 2.8f * t, fixed.y - .5f * (1 - lift) * sinf(PI * t), fixed.z};
        limb(last, next, .03f, .03f, 4, 0x7fe0e8);
        last = next;
    }
    taper(at.x + 1.35f, at.y + .62f, at.z - .18f, .17f, .17f, .16f, 8, 0xd9a05c);
}
// Knotted cord over a hoop, with somebody's ears showing.
static void oldNet(V at, float t) {
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3, b = a + PI / 3;
        V low = {at.x + .62f * sinf(a), at.y + .04f, at.z + .62f * cosf(a)}, top = {at.x + .1f * sinf(a), at.y + .72f + .02f * sinf(t * 5), at.z + .1f * cosf(a)};
        V next = {at.x + .62f * sinf(b), at.y + .04f, at.z + .62f * cosf(b)};
        V mid = {(low.x + top.x) / 2 * 1.f + .12f * sinf(a), (low.y + top.y) / 2 + .1f, (low.z + top.z) / 2 + .12f * cosf(a)};
        limb(low, mid, .025f, .025f, 4, 0xc9b27a);
        limb(mid, top, .025f, .025f, 4, 0xc9b27a);
        limb(low, next, .03f, .03f, 4, 0xa58d58);
    }
}
// Between your hands, and tipping as far as the meter says.
void carefulLoad(const Game *g, V left, V right) {
    float t = g->poseTime * DT, tip = .0022f * g->labor.spill * sinf(t * 9);
    V m = scaleV(addV(left, right), .5f);
    float s = sinf(g->face), c = cosf(g->face);
    m.x += .05f * s;
    m.z += .05f * c;
    V lean = {c * tip, 0, -s * tip};
    if (heldJob(&g->p, DELIVER) == FULL_JUG) {
        limb((V){m.x, m.y - .17f, m.z}, (V){m.x + lean.x * .5f, m.y + .05f, m.z + lean.z * .5f}, .13f, .17f, 9, 0x4c8fa8);
        limb((V){m.x + lean.x * .5f, m.y + .05f, m.z + lean.z * .5f}, (V){m.x + lean.x, m.y + .22f, m.z + lean.z}, .17f, .115f, 9, 0x5aa3bb);
        limb((V){m.x + lean.x, m.y + .22f, m.z + lean.z}, (V){m.x + lean.x, m.y + .245f, m.z + lean.z}, .105f, .1f, 9, 0x9bd3f5);
        limb((V){m.x - .15f * c, m.y + .16f, m.z + .15f * s}, (V){m.x - .23f * c, m.y + .02f, m.z + .23f * s}, .024f, .024f, 5, 0x3d7389);
        limb((V){m.x - .23f * c, m.y + .02f, m.z + .23f * s}, (V){m.x - .15f * c, m.y - .08f, m.z + .15f * s}, .024f, .024f, 5, 0x3d7389);
    } else {
        limb((V){m.x, m.y - .16f, m.z}, (V){m.x, m.y - .12f, m.z}, .14f, .14f, 9, 0xd9a05c);
        int first = nv;
        limb((V){m.x, m.y - .12f, m.z}, (V){m.x + lean.x * .5f, m.y + .08f, m.z + lean.z * .5f}, .09f, .15f, 9, 0xbfeaff);
        limb((V){m.x + lean.x * .5f, m.y + .08f, m.z + lean.z * .5f}, (V){m.x + lean.x, m.y + .36f, m.z + lean.z}, .15f, .07f, 9, 0xd9f4ff);
        aglow(first);
    }
}
static void lineman(const Game *g, V at) {
    static Game him;
    const Save *p = &g->p;
    float face = atan2f(p->x - at.x, p->z - at.z);
    him.p = (Save){.area = p->area, .hp = 100, .x = at.x, .z = at.z, .yaw = face, .skin = 2, .hair = 2, .style = 1, .features = 3, .coat = 4, .outfit = MOTH_COAT};
    him.page = PLAY;
    him.opt = g->opt;
    him.tick = g->tick;
    him.poseTime = g->poseTime;
    Manners m = {.face = face, .weight = 1, .habit = WAVING, .age = g->poseTime * DT, .who = -1, .carry = -1, .nod = .12f};
    guestManners = &m;
    traveler(&him, at, face);
    guestManners = NULL;
    ++stats.actors;
}
static void linePost(V at) {
    taper(at.x, at.y - .1f, at.z, .15f, .1f, 3.1f, 7, 0x8a5a45);
    for (int k = 0; k < 4; k++)
        limb((V){at.x - .32f, at.y + .6f + .55f * k, at.z}, (V){at.x + .32f, at.y + .6f + .55f * k, at.z}, .035f, .035f, 4, 0xd9a05c);
    limb((V){at.x - .7f, at.y + 2.8f, at.z}, (V){at.x + .7f, at.y + 2.8f, at.z}, .06f, .06f, 5, 0xb97a4b);
    taper(at.x, at.y + 2.96f, at.z, .46f, .46f, .07f, 8, 0xb97a4b); // Somewhere to stand, just about
}
static void lostOne(const Game *g, int id, float t) {
    const Labor *w = &g->labor;
    float x = w->pal.x, z = w->pal.z, d = dist(eye.x - x, eye.z - z);
    if (d > 42 || d < .81f || !inView(x, z, 1.2f))
        return;
    float y = surface(g->p.area, x, z);
    contact(g->p.area, x, z, .5f, .46f, 149);
    if (id == BELL_LAMB)
        wildModel(FOLD_LAMB, (V){x, y, z}, w->palYaw, t, w->palPhase, w->palPace, .72f, footing(g->p.area, x, z, w->palYaw, .72f), 0);
    else
        otterCub((V){x, y, z}, w->palYaw, t, w->palPhase, w->palPace);
    ++stats.actors;
}

// Only the current stop exists. An idle board adds nothing to a frame.
void workScene(const Game *g) {
    const Save *p = &g->p;
    int area = p->area;
    if (g->page <= CREATE)
        return;
    float t = g->poseTime * DT;
    for (int slot = DELIVER; slot <= LOOKOUT; slot++) {
        Point at;
        Method method = jobMethod(heldJob(p, slot));
        if (method == FINDING && !jobReady(p, slot) && g->labor.palArea == area)
            lostOne(g, heldJob(p, slot), t);
        if (method == FINDING && !jobStage(p, slot))
            continue;
        if (!heldJob(p, slot) || jobReady(p, slot) || workArea(g, slot) != area || !jobPoint(g, slot, &at))
            continue;
        float d = dist(eye.x - at.x, eye.z - at.z);
        if (d > 46 || d < .8f || !inView(at.x, at.z, 1.6f))
            continue;
        V foot = {at.x, surface(area, at.x, at.z), at.z};
        if (method == MENDING)
            looseRail(foot, g->labor.lift, heldJob(p, slot) == LOOSE_LINES);
        else if (slot == DELIVER && !jobStage(p, slot))
            parcel(foot);
        else
            stake(foot, t, slot == DELIVER ? 0xe85a46 : 0x32b9ec);
        if (showNeedle(g) && workSlot(g) == slot)
            goalMarker(foot.x, foot.y + 2.2f + .1f * sinf(t * 3), foot.z, 0xffce38);
    }
    int hunt = heldJob(p, HUNT);
    if (jobMethod(hunt) == TROUBLE && !jobReady(p, HUNT) && jobAt(hunt)->where[0] == area) {
        Point at = jobAt(hunt)->stop[0];
        float d = dist(eye.x - at.x, eye.z - at.z);
        if (d < 46 && d > .8f && inView(at.x, at.z, 1.8f)) {
            V foot = {at.x, surface(area, at.x, at.z), at.z};
            contact(area, at.x, at.z, .8f, .8f, 149);
            if (hunt == OLD_NET) {
                otterCub(foot, .6f, t, 0, 0);
                oldNet(foot, t);
            } else {
                linePost(foot);
                lineman(g, (V){foot.x, foot.y + 3.03f, foot.z});
            }
        }
    }
    const Labor *w = &g->labor;
    int pal = heldJob(p, ESCORT);
    if (pal && w->goosing && laneArea(pal) == area) {
        float x = w->goose.x, z = w->goose.z, d = dist(eye.x - x, eye.z - z);
        if (d > 42 || d < .81f || !inView(x, z, 1.56f))
            return;
        float y = surface(area, x, z);
#if defined(DF_IOS_PORT)
        if (pal != KEVIN_HOME || !dfDrawWolf(g,5))
#endif
        {
            contact(area, x, z, .6f, .55f, 149);
            if (pal == KEVIN_HOME) {
                float size = pupSize(pupStage(p));
                WolfPose q = {.yaw = w->yaw, .awake = 1, .sit = w->pace < .05f, .stride = w->phase, .pace = w->pace, .joy = 1};
                denWolf((V){x, y, z}, &q, t, size, footing(area, x, z, w->yaw, size), 4);
            } else if (pal == BUTTON_HOME || pal == SPOON_HOME)
                otterCub((V){x, y, z}, w->yaw, t, w->phase, w->pace);
            else
                valleyAnimal(BARLEY_GOOSE, (V){x, y, z}, w->yaw, t, w->phase, w->pace, 1,
                         footing(area, x, z, w->yaw, 1), 0, 0);
        }
        if (showNeedle(g) && workSlot(g) == ESCORT && !jobReady(p, ESCORT))
            goalMarker(x, y + 2 + .1f * sinf(t * 3), z, 0xffce38);
        ++stats.actors;
    }
}

void lookMeter(const Game *g) {
    int n = g->labor.looking;
    if (g->fight.conflict)
        return;
    const Labor *w = &g->labor;
    Point lost;
    float far;
    if (w->hoist) {
        float mark = mendMark(g), room = mendRoom(g);
        rect(170, 350, 300, 42, INK, 214);
        label(-320, 355, 0, CREAM, "Let go at the mark");
        rect(189, 380, 262, 7, 0x536075, 255);
        rect(189 + (int)(262 * (mark - room)), 378, (int)(524 * room), 11, 0x2a936d, 255);
        rect(187 + (int)(262 * w->lift), 375, 5, 17, GOLD, 255);
        return;
    }
    if (w->spill > 2) {
        rect(170, 350, 300, 42, INK, 214);
        label(-320, 355, 0, w->spill > 60 ? RUST : CREAM, w->spill > 60 ? "Walk! It's going over!" : "Careful");
        rect(189, 382, 262, 5, 0x536075, 255);
        rect(189, 382, (int)(2.62f * w->spill), 5, w->spill > 60 ? RUST : GOLD, 255);
        return;
    }
    if (n < 6 && lostNear(g, &lost, &far)) {
        int bars = 1 + (far < 34) + (far < 22) + (far < 12) + (far < 6);
        rect(170, 350, 300, 42, INK, 214);
        label(-320, 355, 0, CREAM, far < 12 ? "Very close" : far < 26 ? "Closer" : "Somewhere about");
        for (int k = 0; k < 5; k++)
            rect(189 + 54 * k, 382, 46, 5, k < bars ? GOLD : 0x536075, 255);
        return;
    }
    if (n < 6)
        return;
    rect(170, 350, 300, 42, INK, 214);
    label(-320, 355, 0, CREAM, "Take a good look");
    rect(189, 382, 262, 5, 0x536075, 255);
    rect(189, 382, 262 * n / LOOK_TICKS, 5, GOLD, 255);
}

// Every slip and every thank you has to fit its paper and its column.
bool proofWork(void) {
    for (int id = 1; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        const char *words[] = {j->ask, j->thanks};
        for (int k = 0; k < 2; k++)
            if (proofParagraph(words[k], 55, 245, 524, 0x362738) > 245 + 3 * 25) {
                fprintf(stderr, "Job %d overflows its slip: %s\n", id, words[k]);
                return false;
            }
        const Commission *c = commissionAt(id);
        for (int v = 0; c && v < VARIANTS; v++) {
            const char *more[] = {c->ask[v], c->wrong};
            for (int k = 0; k < 2; k++)
                if (more[k] && proofParagraph(more[k], 55, 245, 524, 0x362738) > 245 + 3 * 25) {
                    fprintf(stderr, "Job %d overflows its slip: %s\n", id, more[k]);
                    return false;
                }
            for (int k = 0; k < JOB_STOPS; k++)
                if (c->clue[v][k] && textWidth(c->clue[v][k], 0) > 524) {
                    fprintf(stderr, "Job %d clue is too wide: %s\n", id, c->clue[v][k]);
                    return false;
                }
            if (c->answer[v] && textWidth(c->answer[v], 0) > 171) {
                fprintf(stderr, "Job %d answer is too wide: %s\n", id, c->answer[v]);
                return false;
            }
        }
        // The column stops short of the needle, the client short of the pay.
        if (textWidth(j->title, 0) > 376 - 87 || textWidth(j->client, 0) > 536 - 407) {
            fprintf(stderr, "Job %d is too wide: %s / %s\n", id, j->title, j->client);
            return false;
        }
        for (int k = 0; k < JOB_STOPS; k++)
            if (j->step[k].goal && textWidth(j->step[k].goal, 0) > (c ? 262 : 300)) {
                fprintf(stderr, "Job %d goal is too wide: %s\n", id, j->step[k].goal);
                return false;
            }
    }
    fprintf(stderr, "PASS %d work slips, replies and goals fit\n", JOB_END - 1);
    return true;
}
