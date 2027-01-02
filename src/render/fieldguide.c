#include "interface.h"
#include "animal.h"
#include "manners.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#include "DFPoseClock.h"
#endif

Point footing(int area, float x, float z, float yaw, float size) {
    float s = sinf(yaw), c = cosf(yaw);
    float l = .55f * size, w = .26f * size;
    float forward = renderedFloor(area, x + s * l, z + c * l) - renderedFloor(area, x - s * l, z - c * l);
    float side = renderedFloor(area, x + c * w, z - s * w) - renderedFloor(area, x - c * w, z + s * w);
    return (Point){clamp(side / (2 * w), -.37f, .37f), clamp(forward / (2 * l), -.51f, .51f)};
}

// The same lit paper dial goes on the guide table and in the south
// gable beside Ivi's pear tree. Only the small cutout turns inside it.
static void lampDial(int k, V center, float size, float t) {
    V back = center, face = center;
    back.z += size * .18f;
    limb(back, face, size, size * .93f, 12, 0x674049);
    back.z = face.z;
    face.z -= size * .095f;
    limb(back, face, .86f * size, .806f * size, 12, 0xffac4e);
    back.z = face.z;
    face.z -= .025f * size;
    int first = nv;
    limb(back, face, .767f * size, .735f * size, 12, 0xffec92);
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
    V animal = {face.x, center.y - (k == KETTLE_CRAB ? .345f : .535f) * size, face.z - .18f * size};
    first = nv;
    float scale = (k == KETTLE_CRAB    ? .77f
                   : k == LOCKET_OWL   ? 1.09f
                   : k == BARLEY_GOOSE ? .82f
                                       : .58f) *
                  size;
    float turn =
        k == LOCKET_OWL || k == KETTLE_CRAB ? PI + .29f * sinf(t) : PI * .48f + .18f * sinf(t);
#if defined(DF_IOS_PORT)
    // The paper dial flattens and recolors ordinary stream vertices.
    // A retained live figure would bypass both operations.
    if (k == KETTLE_CRAB)
        suppingCrab(animal, scale, turn, t, 0, 1, (V){0}, 0, 0);
    else
#endif
        valleyAnimal(k, animal, turn, t, t, 0, scale, (Point){0}, 0, 0);
    for (int i = first; i < nv; i++) {
        Vertex *v = verts + i;
        v->z = animal.z + (v->z - animal.z) * .17f;
        bool bright = (v->b > 218 && v->g > 222) || (v->r > 151 && v->g > 119 && v->b < 111);
        v->r = bright ? 237 : 76;
        v->g = bright ? 149 : 36;
        v->b = bright ? 56 : 68;
        v->a = 0;
    }
}

// Benchmark the actual submissions and the narrower set whose body
// centres land on the screen. This does not presume a GPU depth test.
bool faunaFramed(float x, float y, float z) {
    float u = x - eye.x, v = z - eye.z, h = y - eye.y;
    float along = u * sinf(yaw) + v * cosf(yaw);
    float side = u * cosf(yaw) - v * sinf(yaw);
    float depth = along * cosf(pitch) - h * sinf(pitch);
    float up = h * cosf(pitch) + along * sinf(pitch);
    return depth > .1f && fabsf(side) * 1.36f * lensScale < depth &&
           fabsf(up) * 1.8133f * lensScale < depth;
}

void showWildlife(const Game *g) {
    const int area = g->p.area;
    float t = g->tick * DT;
    if (area == FIELD && g->p.nightlight) {
        House b = houses[4];
        if (dist(eye.x - b.x, eye.z - b.z) < 25 && eye.z < b.z - b.d && inView(b.x, b.z - b.d, 2))
            lampDial(lampKind(&g->p), (V){b.x, ground(b.x, b.z) + b.h + .914f, b.z - b.d - .218f},
                     .836f, t);
    }
    for (int n = 0; n < g->wild.count; n++) {
        const Habitat *h = homeOf(&g->wild, n);
        if (h->area != area)
            continue;
        const Animal *a = g->wild.animal + n;
        float x = a->at.x, z = a->at.z, d = dist(eye.x - x, eye.z - z);
        // An empty roost must stay behind when the owl leaves the camera.
        if (h->kind == LOCKET_OWL && dist(eye.x-h->den.x,eye.z-h->den.z)<28 &&
            inView(h->den.x,h->den.z,1.12f)) {
            float u = h->den.x, v = h->den.z, y = ground(u, v);
            taper(u, y - .36f, v, .159f, .115f, 2.048f, 6, 0x613e44);
            box3(u, y + 1.585f, v, .713f, .178f, .147f, 0x764a43);
            for (int j = -1; j <= 1; j += 2) {
                limb((V){u, y + 1.18f, v}, (V){u + j * .454f, y + 1.6f, v}, .062f, .068f, 5,
                     0xbe8555);
                taper(u + .567f * j, y + 1.458f, v, .105f, .092f, .362f, 6, 0x22bbc1);
            }
        }
        if (g->p.outfit == MOSSCLOAK && d < 15 && !g->wild.progress && !g->wild.glass) {
            Point end = a->at;
            for (int i = 0; i < a->trackCount; ++i) {
                Point at = a->prints[i];
                if (inView(at.x, at.z, .35f) && (i || dist(x - at.x, z - at.z) > .2f))
                    hoofMark(area, at, atan2f(end.x - at.x, end.z - at.z), .151f * h->size,
                             shade(0xfff28d, 1 - .143f * i), h->kind == MEADOW_HARE ? 3 : 2);
                end = at;
            }
        }
        if (d > 23 || d < .81f || !inView(x, z, 1.56f))
            continue;
        float r = kinds[h->kind].radius;
        int first = nv;
#if defined(DF_IOS_PORT)
        float face=dfAnimalFacing(g,n);
#else
        float face = turnTo(g, 4000 + (int)(h->den.x * 97 + h->den.z * 8191), a->face);
#endif
        if (stats.census && faunaFramed(x, renderedFloor(area, x, z) + a->lift + r * h->size, z))
            stats.wildFramed++;
        contact(area, x, z, r * 1.46f, r * 1.34f, a->lift > 0 ? 78 : 149);
        if (h->kind >= IVI_PAGES)
            valleyAnimal(h->kind, (V){x, renderedFloor(area, x, z) + a->lift, z}, face,
                         t + h->key * 2.43f, a->phase, a->pace, h->size,
                         h->kind == LOCKET_OWL ? (Point){0} : footing(area, x, z, face, h->size),
                         a->flight, a->forage);
        else
            wildModel(h->kind, (V){x, renderedFloor(area, x, z) + a->lift, z}, face,
                      t + h->key * 2.43f, a->phase, a->pace, h->size,
                      (h->kind == WIND_FAWN || h->kind == FOLD_LAMB || h->kind == MEADOW_HARE)
                          ? footing(area, x, z, face, h->size)
                          : (Point){0},
                      a->forage);
        stats.wildTris += (nv - first) / 3;
        stats.wildDrawn++;
        stats.actors++;
    }
    if (!g->wild.progress)
        showWings(g);
}
void guidePortrait(Game *g) {
    int kind = g->row;
    float t = g->poseTime * DT;
    eye = (V){.824f, 1.39f, -2.88f};
    pitch = .159f;
    yaw = 0;
    furnishings(g);
    if (g->wild.binding) {
        lampDial(kind, (V){-.346f, .966f, 0}, .841f, t);
        return;
    }
    if (kind >= KINDS || g->folioView != LEAF_MODEL || !sketched(&g->p, kind))
        return;
    static const float sizes[KINDS] = {1.559f, 1.224f, .59f, .833f, 1.145f, 1.35f, .742f, .966f};
    V at = {kind == KETTLE_CRAB ? -.373f : -.456f, kind == SKIMMER ? .981f : 0, 0};
    contact(HOME, at.x, at.z, .741f, .561f, 149);
    float phase = t;
#if defined(DF_IOS_PORT)
    if (kind == KETTLE_CRAB)
        phase = 0; // This sitter does not travel sideways.
#endif
    wildModel(kind, at, PI - .675f + .283f * sinf(t * 1.11f), t, phase, .0f, sizes[kind],
              (Point){0}, 0);
    stats.actors++;
}
static const char *pattern(const Save *p, int k) {
    if (lampKind(p) == k)
        return lampStory(k);
    switch (k) {
    case BARLEY_GOOSE:
        return "Fold a wing over each side. When the lamp turns, the goose will dive for crumbs on "
               "Tor's plate.";
    case KETTLE_CRAB:
        return "Use a curl of gold paper for the handle. Fold out the six legs so Tor can count "
               "them in the lamplight.";
    case LOCKET_OWL:
        return "Cut two round eyes in the paper. The owl can watch over Tor when the room goes "
               "dark.";
    default:
        return "Trace the horns first. Leave space below the hooves for Tor to draw a mountain of "
               "his own.";
    }
}
static void lampPanel(const Game *g) {
    const Save *p = &g->p;
    int k = g->row, lit = lampKind(p);
    bool ready = sketched(p, k);
    label(86, 37, 1, GOLD, "Tor's Window");
    if (p->nightlight)
        icon(386, 42, 27, I_CHECK, TEAL);
    label(-506, 43, 0, TEAL, "%s", p->nightlight ? "Quest complete" : "Hang one lamp");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int pitch=appleDisplay.minTap>62 ? appleDisplay.minTap:62;
        for (int n=IVI_PAGES;n<KINDS;++n) {
            int y=341-(KINDS-n)*pitch;
            int center=y+(pitch-2)/2;
            bool have=sketched(p,n), sel=n==k;
            const char *state=lit==n ? "Hanging" : have ? "Ready" : "Draw first";
            touchBox(283,y,333,pitch-2,9,sel?GOLD:0x486780,255);
            touchBox(285,y+2,329,pitch-6,7,sel?SELECTED:INK,245);
            icon(295,center-13,26,lit==n ? I_LAMP:have?I_CHECK:I_PAW,have?GOLD:MUTED);
            drawText(328,center-12,0,sel?GOLD:CREAM,kinds[n].name,169);
            drawText(501,center-12,0,have?TEAL:MUTED,state,109);
            touchRegion(283,y,333,pitch,n,0,0);
            touchName(kinds[n].name);
        }
        panel(24,346,592,60);
        paragraph(ready?pattern(p,k):kinds[k].habitat,38,350,562,CREAM);
        touchBox(24,413,262,60,9,INK,236);
        drawText(-155,431,0,TEAL,ready?(lit==k?"In Tor's window":"Ready to hang"):"Hold Guard near it",246);
        touchButton(293,413,196,60,ready?(lit==k?"Keep lamp":"Hang lamp"):"Find animal",A);
        touchButton(496,413,120,60,"Back",B);
        return;
    }
#endif
    panel(283, 96, 333, 363);
    for (int n = IVI_PAGES; n < KINDS; n++) {
        int y = 111 + (n - IVI_PAGES) * 37;
        bool have = sketched(p, n), selected = n == k;
        if (selected) {
            rect(296, y, 307, 34, SELECTED, 255);
            rect(296, y, 4, 34, GOLD, 255);
        }
        icon(305, y + 4, 25,
             lit == n ? I_LAMP
             : have   ? I_CHECK
                      : I_PAW,
             lit == n ? GOLD
             : have   ? TEAL
                      : MUTED);
        label(338, y + 5, 0, selected ? GOLD : CREAM, "%s", kinds[n].name);
        label(492, y + 5, 0,
              lit == n ? GOLD
              : have   ? TEAL
                       : MUTED,
              "%s",
              lit == n ? "Hanging"
              : have   ? "Ready"
                       : "Draw first");
    }
    rect(305, 264, 288, 2, GOLD, 119);
    paragraph(ready ? pattern(p, k) : kinds[k].habitat, 305, 273, 289, CREAM);
    rect(305, 378, 288, 2, GOLD, 119);
    label(306, 385, 0, TEAL, "Up / Down     Choose");
    label(306, 418, 0, CREAM, "A   %s    B   Back",
          !ready     ? "Find animal"
          : lit == k ? "Keep lamp"
                     : "Hang lamp");
    panel(25, 366, 242, 93);
    label(-146, 378, 0, GOLD, "%s", kinds[k].name);
    label(-146, 412, 0, TEAL, "%s",
          !ready     ? "Hold L1 near it"
          : k == lit ? "In Tor's window"
                     : "Ready to hang");
}

void guidePanel(Game *g) {
    if (!g->wild.binding && g->folioView != LEAF_MODEL) {
        fieldBookPanel(g);
        return;
    }
    int i = g->row;
    const AnimalKind *a = &kinds[i];
    panel(24, 24, 592, 63);
    icon(43, 39, 34, I_PAW, TEAL);
    if (g->wild.binding) {
        lampPanel(g);
        return;
    }
    bool found = sketched(&g->p, i);
    label(86, 37, 1, GOLD, "Ivi's field guide");
    label(448, 43, 0, CREAM, "Page   %d / %d", i + 1, KINDS);
    panel(283, 96, 333, 363);
    label(-449, 111, 1, GOLD, "%s", a->name);
    label(306, 155, 0, TEAL, "%s", found ? "Sketch complete" : "Where to look");
    paragraph(found ? a->notes : a->habitat, 306, 189, 287, CREAM);
    if (!found)
        paragraph(g->p.riding ? "B to dismount first. Face it and hold L1 to draw."
                              : "Face it. Stand still and hold L1 to draw.",
                  306, 292, 287, GOLD);
    if (!TOUCH_UI && found && i >= IVI_PAGES)
        label(306, 338, 0, GOLD, "%s",
              g->p.area == FIELD ? "X   Call       Y   Find Ivi" : "X   Imitate the call");
    if (!TOUCH_UI) {
        rect(306, 368, 289, 2, GOLD, 119);
        label(306, 377, 0, TEAL, "L2   Back to the book");
    }
    const char *action = i < IVI_PAGES && !g->p.softStep ? "Track quest"
                         : fieldPin(g) == i              ? "End trail"
                         : outside(g->p.area)            ? "Find animal"
                                                         : "Return";
    if (TOUCH_UI) {
        if (found && i>=IVI_PAGES) {
            bool call=g->p.area==FIELD;
            touchButton(297,341,call?127:302,60,call?"Call":"Imitate the call",X);
            if (call) touchButton(430,341,169,60,"Find Ivi",Y);
        }
        touchButton(24,412,235,60,"Back to the book",SPRINT);
        touchButton(266,412,200,60,action,A);
        touchButton(473,412,143,60,"Back",B);
    } else label(306, 412, 0, CREAM, "A   %s     B   Back", action);
    int top=TOUCH_UI?363:416;
    for (int n = 0; n < KINDS; n++) {
        int gap = 230 / (KINDS - 1);
        int x = 37 + n * gap;
        rect(x, top, gap - 2, 37, INK, 222);
        if (n == i)
            rect(x, top, gap - 2, 3, GOLD, 255);
        bool ink = sketched(&g->p, n);
        icon(x + (gap - 26) / 2, top+6, 25, ink ? I_CHECK : I_PAW, ink ? TEAL : MUTED);
    }
}
void sketchView(const Game *g) {
    if (g->stag.glass) {
        Point a = g->stag.at;
        float x = a.x - g->p.x, z = a.z - g->p.z, d = dist(x, z);
        // The tips of the boughs rise a metre above Rowan's saddle rack.
        float focus = surface(BLACKROOT, a.x, a.z) + 1.87f, r = fminf(5.49f, d);
        eye.x = a.x - x * r / d;
        eye.z = a.z - z * r / d;
        eye.y = fmaxf(focus + .11f, surface(BLACKROOT, eye.x, eye.z) + .85f);
        yaw = atan2f(x, z);
        pitch = atan2f(eye.y - focus, r);
        lensScale = r / 5.52f;
        return;
    }
    if (neighborInView(g)) {
        neighborLens(g);
        return;
    }
    if (g->wild.road) {
        roadLens(g);
        return;
    }
    if (g->wild.glass) {
        const Bloom *b = nectarBeds + g->wild.glass - 1;
        float dx = b->at.x - g->p.x, dz = b->at.z - g->p.z;
        float d = dist(dx, dz), r = fminf(d, 2.03f);
        float y = renderedFloor(g->p.area, b->at.x, b->at.z);
        float focus = y + (b->host == SILVER_REED    ? 1.23f
                           : b->host == HUMMING_FERN ? 1.095f
                                                     : .82f);
        eye.x = b->at.x - dx * r / d;
        eye.z = b->at.z - dz * r / d;
        eye.y = fmaxf(focus + .61f, renderedFloor(g->p.area, eye.x, eye.z) + .63f);
        yaw = atan2f(dx, dz);
        pitch = atan2f(eye.y - focus, r);
        lensScale = .71f * r;
        return;
    }
    int n = g->wild.subject;
    const Animal *a = g->wild.animal + n;
    const Save *p = &g->p;
    float dx = a->at.x - p->x, dz = a->at.z - p->z;
    float d = dist(dx, dz);
    float height[KINDS] = {.42f, .58f, .96f, .10f, .659f, .526f, .979f, .44f};
    float width[KINDS] = {1.89f, 2.28f, 3.487f, 2.781f, 2.64f, 2.49f, 3.41f, 2.42f};
    const Habitat *h = homeOf(&g->wild, n);
    int k = h->kind;
    // Keep the eyes and feet inside the corners for kids and adults alike.
    // When very close, step back only through clear space. A wider lens
    // still fits the whole subject with a wall at the traveler's back.
    float size = h->size, goal = width[k] * size;
    float r = fmaxf(.98f, fminf(d, goal));
    if (r < goal && clear(p->area, p->x, p->z, a->at.x - dx * goal / d, a->at.z - dz * goal / d))
        r = goal;
    lensScale = clamp(r / goal, .47f, 1);
    eye.x = a->at.x - dx * r / d;
    eye.z = a->at.z - dz * r / d;
    float focus = renderedFloor(p->area, a->at.x, a->at.z) + height[k] * size + a->lift;
    eye.y = fmaxf(focus + size * (k == BARLEY_GOOSE ? 1.06f : .4f),
                  renderedFloor(p->area, eye.x, eye.z) + .76f);
    yaw = atan2f(dx, dz);
    pitch = atan2f(eye.y - focus, r);
}
void sketchMeter(const Game *g) {
    if (g->stag.glass) {
        bool ink = g->p.listener & WHITE_SKETCH;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            const char *stage=!ink ? "Drawing" : stagBend(&g->p)==LAST_STOP ? "Listening" : "Lift Guard to follow";
            dfStudyMeter("White stag",stage,ink ? STAG_WATCH : g->stag.still,STAG_WATCH,TEAL,false);
            return;
        }
#endif
        rect(110, 408, 420, 54, INK, 214);
        label(-320, 414, 0, CREAM, "%s",
              !ink                           ? "White stag   /   Drawing"
              : stagBend(&g->p) == LAST_STOP ? "White stag   /   Listening"
                                             : "White stag   /   Release L1 to follow");
        rect(189, 446, 262, 5, 0x536075, 255);
        rect(189, 446, ink ? 262 : 262 * g->stag.still / STAG_WATCH, 5, TEAL, 255);
        return;
    }
    if (g->wild.road || neighborInView(g)) {
        int hold = g->wild.still, k = neighborInView(g) ? LEAF_BADGER + haunts[g->neighbors.looking - 1].kind : LEAF_TOAST + g->wild.road - 1;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            bool asleep=neighborInView(g) && !upAndAbout(&g->p,haunts[g->neighbors.looking-1].kind);
            dfStudyMeter(folio[k].name,hold>=FLOWER_STUDY ? "Field note" : asleep ? "Fast asleep" : "Watch",
                         hold,FLOWER_STUDY,TEAL,false);
            return;
        }
#endif
        rect(132, 408, 376, 54, INK, 214);
        label(-320, 414, 0, CREAM, "%s    /    %s", folio[k].name,
              hold >= FLOWER_STUDY ? "Field note" : neighborInView(g) && !upAndAbout(&g->p, haunts[g->neighbors.looking - 1].kind) ? "Fast asleep" : "Watch");
        rect(189, 446, 262, 5, 0x536075, 255);
        rect(189, 446, 262 * hold / FLOWER_STUDY, 5, TEAL, 255);
        return;
    }
    if (g->wild.glass) {
        const Bloom *b = nectarBeds + g->wild.glass - 1;
        int k = insectAt(b, localMinute(&g->p));
        int hold = g->wild.still;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfStudyMeter(folio[LEAF_FAN+k].name,hold>=FLOWER_STUDY ? "Field note" : "Watch",
                         hold,FLOWER_STUDY,GOLD,k==HUSH_MOTH);
            return;
        }
#endif
        rect(132, 408, 376, 54, INK, 214);
        label(-320, 414, 0, CREAM, "%s    /    %s", folio[LEAF_FAN + k].name,
              hold >= FLOWER_STUDY ? "Field note" : "Watch");
        if (k == HUSH_MOTH) {
            for (int i = 0; i < 3; i++) {
                int x = 263 + i * 56, y = i ? 441 : 448;
                rect(x - 20, y, 40, 6, hold >= 59 + i * 23 ? GOLD : 0x6a7386, 255);
            }
        } else {
            rect(189, 446, 262, 5, 0x536075, 255);
            rect(189, 446, 262 * hold / FLOWER_STUDY, 5, GOLD, 255);
        }
        return;
    }
    if (g->stag.active && storyGuide(g) && !(g->p.listener & WHITE_SKETCH) && !g->wild.progress &&
        !g->notice && !g->attack && !g->fight.conflict) {
        float dx = g->stag.at.x - g->p.x, dz = g->stag.at.z - g->p.z;
        float d = dist(dx, dz);
        bool close = d < 2.45f;
        if (close || (d < 12 && dx * sinf(g->p.yaw) + dz * cosf(g->p.yaw) > .817f * d &&
                      clear(BLACKROOT, g->p.x, g->p.z, g->stag.at.x, g->stag.at.z))) {
#if defined(__APPLE__)
            if (TOUCH_UI) {
                dfPlayMessage(-1,CREAM,close ? "Take two steps back" : g->p.riding ? "Dismount to sketch" :
                              g->stag.alert ? "Wait for his ears to drop" : "Stand still and hold Guard",NULL,333);
                return;
            }
#endif
            rect(127, 282, 386, 36, INK, 211);
            label(-320, 288, 0, CREAM, "%s",
                  close           ? "Take two steps back"
                  : g->p.riding   ? "Dismount to sketch"
                  : g->stag.alert ? "Wait for his ears to drop"
                                  : "Stand still and hold L1");
            return;
        }
    }

    int n = g->wild.subject;
    if (n < 0 || !outside(g->p.area))
        return;
    if (!g->wild.progress) {
        if (!storyGuide(g))
            return;
        const Animal *a = &g->wild.animal[n];
        bool close = homeOf(&g->wild, n)->kind >= IVI_PAGES &&
                     dist(a->at.x - g->p.x, a->at.z - g->p.z) < 5.7f;
        if (!close && fieldPin(g) < 0 && (g->p.tracked != Q_WILD || g->p.softStep) &&
            !wantsPortrait(&g->p, homeOf(&g->wild, n)->kind))
            return;
    }
    const AnimalKind *k = kinds + homeOf(&g->wild, n)->kind;
    if (g->wild.progress) {
        for (int k = -1; k <= 1; k += 2)
            for (int j = -1; j <= 1; j += 2) {
                int x = 320 + 238 * k, y = 230 + 154 * j;
                rect(x - (k > 0 ? 27 : 0), y, 30, 3, CREAM, 215);
                rect(x, y - (j > 0 ? 27 : 0), 3, 30, CREAM, 215);
            }
        if (!TOUCH_UI) rect(157, 404, 326, 49, INK, 219);
        int species = homeOf(&g->wild, n)->kind;
        bool copy = heldJob(&g->p, HUNT) == SOFT_PRINTS && (species == MEADOW_HARE || species == FOLD_LAMB);
        const char *progress=g->wild.progress<SKETCH_TIME ? k->name : !copy ? "Added to the field guide" :
                             jobReady(&g->p,HUNT) ? "Both pictures ready" : "One picture for Ivi";
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfStudyMeter(progress,NULL,g->wild.progress,SKETCH_TIME,GOLD,false);
            if (g->saved) dfPlayMessage(-1,TEAL,"Saved",NULL,112);
            return;
        }
#endif
        label(-320,410,0,CREAM,"%s",progress);
        rect(177, 439, 286, 6, 0x394954, 245);
        rect(177, 439, 286 * g->wild.progress / SKETCH_TIME, 6, GOLD, 255);
        if (g->saved)
            label(521, 416, 0, TEAL, "Saved");
        return;
    }
    if (g->notice)
        return;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchStartPrompt(411);
        label(-320,411,0,CREAM,"Hold L1   Hold to sketch %s",k->name);
        return;
    }
#endif
    rect(157, 282, 326, 49, INK, 211);
    label(-320, 288, 0, CREAM, "Hold L1     %s", k->name);
    rect(177, 317, 286, 6, 0x394954, 245);
    rect(177, 317, 286 * g->wild.progress / SKETCH_TIME, 6, GOLD, 255);
}
