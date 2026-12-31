#include "interface.h"
#include "animal.h"
#include "naturalist.h"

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
    rect(41, 237, 5, 92, q->reply ? 0x2a936d : 0xc97b47, 255);
    paragraph(q->reply ? j->thanks : j->ask, 55, 245, 524, 0x362738);
    if (q->reply)
        label(48, 336, 0, GOLD, "%s   /   Paid %d coins", j->client, j->pay);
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
          : !held  ? "A   Accept + follow          B   Back"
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

// Only the current stop exists. An idle board adds nothing to a frame.
void workScene(const Game *g) {
    const Save *p = &g->p;
    int area = p->area;
    if (g->page <= CREATE)
        return;
    float t = g->poseTime * DT;
    for (int slot = DELIVER; slot <= LOOKOUT; slot++) {
        Point at;
        if (!heldJob(p, slot) || jobReady(p, slot) || workArea(g, slot) != area || !jobPoint(g, slot, &at))
            continue;
        float d = dist(eye.x - at.x, eye.z - at.z);
        if (d > 46 || d < .8f || !inView(at.x, at.z, 1.6f))
            continue;
        V foot = {at.x, surface(area, at.x, at.z), at.z};
        if (slot == DELIVER && !jobProgress(p, slot))
            parcel(foot);
        else
            stake(foot, t, slot == DELIVER ? 0xe85a46 : 0x32b9ec);
        if (showNeedle(g) && workSlot(g) == slot)
            goalMarker(foot.x, foot.y + 2.2f + .1f * sinf(t * 3), foot.z, 0xffce38);
    }
    const Labor *w = &g->labor;
    int pal = heldJob(p, ESCORT);
    if (pal && w->goosing && laneArea(pal) == area) {
        float x = w->goose.x, z = w->goose.z, d = dist(eye.x - x, eye.z - z);
        if (d > 42 || d < .81f || !inView(x, z, 1.56f))
            return;
        float y = surface(area, x, z);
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
        if (showNeedle(g) && workSlot(g) == ESCORT && !jobReady(p, ESCORT))
            goalMarker(x, y + 2 + .1f * sinf(t * 3), z, 0xffce38);
        ++stats.actors;
    }
}

void lookMeter(const Game *g) {
    int n = g->labor.looking;
    if (n < 6 || g->fight.conflict)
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
        // The column stops short of the needle, the client short of the pay.
        if (textWidth(j->title, 0) > 376 - 87 || textWidth(j->client, 0) > 536 - 407) {
            fprintf(stderr, "Job %d is too wide: %s / %s\n", id, j->title, j->client);
            return false;
        }
        for (int k = 0; k < JOB_STOPS; k++)
            if (j->step[k].goal && textWidth(j->step[k].goal, 0) > 300) {
                fprintf(stderr, "Job %d goal is too wide: %s\n", id, j->step[k].goal);
                return false;
            }
    }
    fprintf(stderr, "PASS %d work slips, replies and goals fit\n", JOB_END - 1);
    return true;
}
