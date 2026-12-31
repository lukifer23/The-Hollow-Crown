#include "interface.h"
#include "dungeon.h"

// The telescope sits on top of the same tower the player just entered.
// Its quadrant follows the hillside. The player controls the azimuth.
void surveyCamera(const Game *g) {
    const Waymark *m = waymarks + LINTEL;
    eye = (V){m->x, ground(m->x, m->z) + 12.6f, m->z};
    yaw = g->survey.yaw;
    pitch = .158f;
    for (int k = 0; k < BEARINGS; k++) {
        const Waymark *to = waymarks + bearings[k].place;
        float distance = dist(to->x - eye.x, to->z - eye.z);
        float target = bridgeFloor(to->x, to->z) + bearings[k].height;
        float t = clamp((.43f - fabsf(remainderf(yaw - bearingAngle(k), 2 * PI))) * 3.2f, 0, 1);
        pitch += (atan2f(eye.y - target, distance) - pitch) * t * t * (3 - 2 * t);
    }
}

void surveyPanel(const Game *g) {
    const SurveyView *s = &g->survey;
    const Bearing *b = &bearings[s->lamp];
    bool aimed = linedUp(s);
    Color glint = s->result < 0 ? RUST : aimed ? TEAL : GOLD;
    // Brass octant. Keep the centre clear and darken only the glass rim.
    for (int i = 0; i < 40; ++i) {
        int y = i * 8, edge = 319 - (int)sqrtf(318 * 318 - (y - 156) * (y - 156));
        rect(0, 80 + y, edge + 25, 8, INK, 95);
        rect(0, 80 + y, edge + 10, 8, INK, 215);
        rect(edge + 8, 80 + y, 2, 8, 0xddac61, 225);
        rect(640 - edge - 25, 80 + y, edge + 25, 8, INK, 95);
        rect(640 - edge - 10, 80 + y, edge + 10, 8, INK, 215);
        rect(630 - edge, 80 + y, 2, 8, 0xddac61, 225);
    }
    for (int i = 0; i < 4; i++) {
        int x = 320 + (i & 1 ? 56 : -56), y = 240 + (i & 2 ? 57 : -57);
        rect(x - 3, y - 3, 7, 7, INK, 180);
        rect(x - 2, y - 2, 5, 5, glint, 255);
        rect(x + (i & 1 ? -17 : 0), y - 1, 18, 2, glint, 225);
        rect(x - 1, y + (i & 2 ? -17 : 0), 2, 18, glint, 225);
    }
    for (int k = 0; k < BEARINGS; k++) {
        float d = remainderf(bearingAngle(k) - s->yaw, 2 * PI);
        if (fabsf(d) > .41f)
            continue;
        int x = 320 + (int)roundf(435.2f * lensScale * tanf(d));
        bool lit = g->p.towpath & bearings[k].bit;
        rect(x - 16, 121, 33, 34, INK, 184);
        icon(x - 13, 123, 27, lit ? I_CHECK : I_LAMP, lit ? TEAL : GOLD);
        rect(x - 1, 155, 3, 14, GOLD, 255);
    }
    int header=TOUCH_UI ? 101 : 82;
    rect(0,0,640,header,INK,249);
    rect(0,header-2,640,2,GOLD,232);
    for (int i = 0; i < BEARINGS; i++) {
        bool lit = g->p.towpath & bearings[i].bit;
        int x = 53 + i * 188;
        if (TOUCH_UI) {
            touchBox(x-13,5,172,62,8,i==s->lamp ? SELECTED : lit ? INK : 0x1d334b,255);
            if (!lit && !s->hold) {
                touchCell(x-13,5,172,62,TOUCH_BEARING,i,0);
                touchName(bearings[i].name);
                touchStatus("Lamp",i==s->lamp);
            }
        } else if (i==s->lamp) rect(x-13,6,172,35,SELECTED,255);
        int y=TOUCH_UI ? 23 : 10;
        icon(x,y,25,lit ? I_CHECK : I_LAMP,lit ? TEAL : i==s->lamp ? GOLD : MUTED);
        label(x+37,y,0,lit ? TEAL : i==s->lamp ? GOLD : MUTED,"%s",bearings[i].name);
    }
    const char *riddle = b->place==SPLIT_MILL && (g->p.works&MILL_FLOW)
        ? "Where the old wheel remembers the river" : b->riddle;
    label(-320,TOUCH_UI ? 71 : 48,0,CREAM,"%s",s->help ? b->hint : riddle);
    const char *instructions = s->result < 0 ? "Try another view"
                               : s->result > 0
                                   ? roadOpen(&g->p) ? "The whole road shines!" : "A lamp wakes!"
                               : aimed               ? "A    Light the lamp"
                               : !s->help            ? "A    Try this view"
                               : bearingError(s) < 0 ? "Turn left"
                                                     : "Turn right";
    if (TOUCH_UI) {
        // Both fine taps and a sustained turn go through surveyInput.
        touchHoldButton(28,335,120,64,"Turn left",LEFT);
        touchHoldButton(492,335,120,64,"Turn right",RIGHT);
        if (!s->result)
            touchButton(164,335,312,64,aimed ? "Light the lamp" : "Try this view",A);
        else {
            panel(155,345,330,41);
            label(-320,353,0,glint,"%s",instructions);
        }
        if (s->help && !aimed && !s->result) {
            touchBox(215,285,210,41,8,INK,242);
            label(-320,294,0,glint,"%s",instructions);
        }
    } else {
        panel(155, 345, 330, 41);
        label(-320, 353, 0, glint, "%s", instructions);
    }
    rect(0,TOUCH_UI ? 406 : 397,640,TOUCH_UI ? 74 : 83,INK,245);
    rect(0,TOUCH_UI ? 406 : 397,640,2,GOLD,214);
    label(-320, 409, 0, GOLD, "Left / Right   Turn glass             X   Change lamp");
    label(-320, 441, 0, CREAM, "Y   %s hint                B   Step back",
          s->help ? "Hide" : "Show");
}

static void brass(float x, float y, float z, bool lit) {
    taper(x, y, z, .086f, .086f, 1.8f, 4, 0x774436);
    taper(x, y + 1.53f, z, .147f, .252f, .23f, 5, 0xaf6736);
    taper(x, y + 1.76f, z, .211f, .21f, .435f, 6, lit ? 0xfffcb6 : 0x343751);
    taper(x, y + 2.19f, z, .311f, .042f, .31f, 5, lit ? SUNLIT : 0x815362);
}

void towpathLights(const Game *g) {
    const Waymark *tower = waymarks + LINTEL;
    if (inView(tower->x, tower->z, 7) && dist(eye.x - tower->x, eye.z - tower->z) < 74) {
        float y = ground(tower->x, tower->z);
        for (int k = 0; k < BEARINGS; ++k) {
            float x = tower->x + (k - 1) * .848f, z = tower->z - 1.41f;
            brass(x, y + 1.081f, z, g->p.towpath & bearings[k].bit);
        }
    }
    if (!roadOpen(&g->p))
        return;
    for (int i = 0; i < nlanes; ++i) {
        if (!relitLane(i))
            continue;
        const Track *lane = lanes + i;
        for (int j = 0; j < lane->count; j++) {
            Point p = lane->path[j];
            if (dist(p.x - eye.x, p.z - eye.z) > 80 || !inView(p.x, p.z, 4))
                continue;
            int dir = j + 1 < lane->count ? 1 : -1;
            Point d = lane->path[j + dir];
            float k = (lane->radius + .47f) * dir / dist(p.x - d.x, p.z - d.z);
            float x = p.x + (p.z - d.z) * k, z = p.z + (d.x - p.x) * k;
            if (greyDepth(x, z) > 0)
                continue;
            brass(x, ground(x, z) - .18f, z, true);
        }
    }
}
