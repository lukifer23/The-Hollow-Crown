#include "interface.h"
#include <stdio.h>
#include <stdlib.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// The whole world, painted on one sheet of paper. Not to scale. Fox says
// nobody ever got lost by a map being too friendly.
static void blob(int x, int y, int rx, int ry, Color c, int a) {
    for (int j = -ry; j <= ry; j += 3) {
        float u = (float)j / ry;
        int w = rx * sqrtf(fmaxf(0, 1 - u * u)) + 5 * sinf(j * .37f + x);
        if (w > 0)
            rect(x - w, y + j, 2 * w, 3, c, a);
    }
}
static void peak(int x, int y, int s, Color rock) {
    inkFace((Point){x - s, y}, (Point){x, y - s * 1.4f}, (Point){x + s, y}, rock, 255);
    inkFace((Point){x, y - s * 1.4f}, (Point){x + s, y}, (Point){x + s * .2f, y}, 0x62708f, 255);
    inkFace((Point){x - s * .36f, y - s * .9f}, (Point){x, y - s * 1.4f}, (Point){x + s * .36f, y - s * .9f}, 0xf6fbff, 255);
}
static void pine(int x, int y, Color c) {
    rect(x - 1, y - 2, 3, 6, 0x6a4a3a, 255);
    for (int i = 0; i < 2; i++)
        inkFace((Point){x - 8 + i * 2, y - 2 - i * 7}, (Point){x, y - 15 - i * 6}, (Point){x + 8 - i * 2, y - 2 - i * 7}, c, 255);
}
static void bramble(int x, int y) {
    for (int i = 0; i < 4; i++)
        inkFace((Point){x + i * 7, y}, (Point){x + i * 7 + 4, y - 11 + (i & 1) * 4}, (Point){x + i * 7 + 9, y}, i & 1 ? 0x5d3f63 : 0x74496d, 255);
}
static void wave(int x, int y) {
    for (int i = 0; i < 3; i++)
        rect(x + i * 6, y + (i & 1) * 2, 6, 2, 0xd9f6ff, 170);
}
static void trodden(const FarStop *a, const FarStop *b, bool known) {
    int n = fmaxf(abs(a->x - b->x), abs(a->y - b->y)) / 8;
    for (int i = 1; i < n; i++) {
        int x = a->x + (b->x - a->x) * i / n, y = a->y + (b->y - a->y) * i / n;
        rect(x - 2, y - 2, known ? 5 : 3, known ? 5 : 3, known ? 0x7a4a2c : 0xa58a68, known ? 255 : 170);
    }
}
static const unsigned char badges[FAR_STOPS] = {
    [MAP_VALE] = I_BELL, [MAP_WINDMERE] = I_LEAF, [MAP_BELLWATER] = I_FISH, [MAP_SPINE] = I_FAR, [MAP_BLACKROOT] = I_LAMP,
    [MAP_BELLBOUGH] = I_BELL, [MAP_OWLHOLD] = I_SHIELD, [MAP_MARCH] = I_FISH, [MAP_CHOIR] = I_BELL, [MAP_CRYPT] = I_LOCK,
    [MAP_BRIAR] = I_BLADE, [MAP_WILD] = I_PAW, [MAP_COURT] = I_CROWN, [MAP_INN] = I_HOME, [MAP_CELLAR] = I_STOVE,
    [MAP_EMBER] = I_HAMMER, [MAP_MINE] = I_COMPASS, [MAP_WORKINGS] = I_HAMMER, [MAP_HUSHWATER] = I_MOON, [MAP_PILLOW] = I_HEART,
    [MAP_UNLIT] = I_MOON, [MAP_COAST] = I_SUN, [MAP_LOOKING] = I_SPARK, [MAP_CITY] = I_CROWN, [MAP_PALACE] = I_SUN,
    [MAP_ARMORY] = I_SHIELD, [MAP_WINTER] = I_FAR, [MAP_GULLY] = I_PAW, [MAP_ISLES] = I_SPARK, [MAP_OSIER] = I_HOME, [MAP_HALFWAY] = I_TEA, [MAP_DAWDLE] = I_BELL, [MAP_TOPSY] = I_FAR, [MAP_UM] = I_BOOK};

static void paper(void) {
    rect(22, 48, 596, 288, 0x8a5f3c, 255);
    rect(25, 51, 590, 282, 0xf1ddb0, 255);
    blob(180, 224, 74, 40, 0xb9cf7f, 255); // The vale and the wheat
    blob(84, 232, 50, 34, 0xe9cc6a, 255);
    blob(272, 218, 46, 32, 0x9fcf9a, 255);
    blob(90, 140, 52, 34, 0xe6eef5, 255); // Snow
    blob(396, 224, 88, 36, 0x6fa470, 255); // The big trees
    blob(414, 298, 100, 26, 0x9c7f8c, 255); // Thorns
    blob(566, 262, 46, 60, 0x82bccb, 255); // The March
    blob(540, 112, 74, 58, 0x79c3dd, 255); // The sea
    blob(150, 292, 26, 15, 0x82bccb, 255); // Osier, and its lake
    blob(262, 112, 160, 46, 0xb59a94, 255); // Inside the mountain
    blob(556, 104, 34, 34, 0xd8c39a, 255);
    const int hills[][3] = {{52, 134, 17}, {118, 118, 15}, {130, 146, 12}, {206, 70, 11}, {350, 72, 11}, {278, 72, 9}};
    for (int i = 0; i < COUNT(hills); i++)
        peak(hills[i][0], hills[i][1], hills[i][2], 0x8b98b4);
    const int trees[][2] = {{326, 212}, {384, 206}, {334, 254}, {396, 252}, {412, 226}, {464, 246}, {476, 206}, {222, 196}, {140, 250}, {304, 246}};
    for (int i = 0; i < COUNT(trees); i++)
        pine(trees[i][0], trees[i][1], i % 2 ? 0x2f6b52 : 0x3f8160);
    bramble(374, 322), bramble(438, 324), bramble(320, 318);
    const int seas[][2] = {{484, 74}, {500, 116}, {470, 120}, {544, 212}, {556, 270}, {590, 206}, {588, 264}, {596, 84}};
    for (int i = 0; i < COUNT(seas); i++)
        wave(seas[i][0], seas[i][1]);
}
void farMapPanel(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfWorldPanel(g,badges);
        return;
    }
#endif
    const Save *p = &g->p;
    int here = farStopOf(p->area), to = pinnedStop(g);
    rect(0, 0, 640, 480, INK, 190);
    panel(12, 6, 616, 466);
    label(34, 14, 1, GOLD, "%s", g->far.ring ? "Ring for where?" : "The world");
    if (TOUCH_UI) {
        touchButton(276,9,48,41,"<",L);
        touchName("Previous place");
        touchButton(331,9,48,41,">",R);
        touchName("Next place");
    } else label(-320, 20, 0, CREAM, "L1 / R1   Places");
    char count[40];
    int found = farFound(p);
    snprintf(count, sizeof count, "%d %s found", found, found == 1 ? "place" : "places");
    label(604 - textWidth(count, 0), 20, 0, TEAL, "%s", count);
    paper();
    int states[FAR_STOPS];
    farStates(p, states);
    for (int i = 0; i < FAR_STOPS; i++)
        if (farStops[i].from >= 0 && states[i] != PLACE_HIDDEN)
            trodden(farStops + farStops[i].from, farStops + i, states[i] == PLACE_BEEN);
    for (int i = 0; i < FAR_STOPS; i++) {
        const FarStop *s = farStops + i;
        int state = states[i];
        if (state == PLACE_HIDDEN)
            continue;
        bool hot = g->far.at == i;
        touchCell(s->x-21, s->y-21, 42, 42, TOUCH_FAR, i, 0);
        touchName(i == MAP_INN ? (p->inn & OWN_INN ? innTitle(p) : "The old inn") : places[s->area].name);
        int r = s->danger ? 11 : 14;
        if (hot) {
            rect(s->x - r - 5, s->y - r - 5, 2 * r + 10, 2 * r + 10, INK, 255);
            rect(s->x - r - 4, s->y - r - 4, 2 * r + 8, 2 * r + 8, 0xffffff, 255);
        }
        rect(s->x - r - 1, s->y - r - 1, 2 * r + 2, 2 * r + 2, hot ? 0xd23c4e : 0x5b3826, 255);
        rect(s->x - r + 1, s->y - r + 1, 2 * r - 2, 2 * r - 2, state == PLACE_NEW ? 0xf7e3a4 : s->danger ? 0x8e3b45 : 0x24505c, 255);
        if (state == PLACE_NEW)
            label(-s->x, s->y - 12, 0, 0xb0362f, "!");
        else
            icon(s->x - r + 2, s->y - r + 2, 2 * r - 4, badges[i], s->danger ? 0xffe3c0 : GOLD);
        if (g->far.ring && state == PLACE_BEEN && i != here) // The bell there hums back
            icon(s->x + r - 7, s->y - r - 9, 17, I_BELL, 0xb0362f);
    }
    int story = p->area, quest = completed(p, p->tracked) ? nextStory(p, 0) : p->tracked;
    const Task *deed = quest >= 0 ? journeysEnd(g, quest, &story) : NULL;
    int star = deed ? farStopOf(story) : -1;
    if (star >= 0 && states[star] != PLACE_HIDDEN) {
        // Attach the star to this badge. The western islands are too close
        // together to leave it floating between the island and the gully.
        int sx = farStops[star].x - 13, sy = farStops[star].y - 15;
        if (!g->opt.steady)
            sy += (int)(1.7f * sinf(g->poseTime * DT * 2.4f));
        for (int k = 0; k < 2; k++) { // Eight points, red round gold
            int r = k ? 7 : 9;
            Color c = k ? 0xffcf4a : 0xb0362f;
            inkFace((Point){sx - r, sy}, (Point){sx, sy - r - 3}, (Point){sx + r, sy}, c, 255);
            inkFace((Point){sx - r, sy}, (Point){sx + r, sy}, (Point){sx, sy + r + 3}, c, 255);
            rect(sx - r * 2 / 3, sy - r * 2 / 3, r * 4 / 3 + 1, r * 4 / 3 + 1, c, 255);
        }
        rect(sx - 1, sy - 5, 3, 6, 0xb0362f, 255);
        rect(sx - 1, sy + 3, 3, 3, 0xb0362f, 255);
    }
    if (to >= 0 && states[to] != PLACE_HIDDEN) {
        int x = farStops[to].x + 8, y = farStops[to].y;
        icon(x - 12, y - 33, 24, I_PIN, INK);
        icon(x - 10, y - 31, 20, I_PIN, 0xf95449);
    }
    // A small flag for you, that waves about a bit.
    float t = g->opt.steady ? 0 : g->poseTime * DT;
    int x = farStops[here].x + 12, y = farStops[here].y + (here == to ? 14 : -12) + (int)(2 * sinf(t * 3));
    rect(x, y - 16, 2, 20, INK, 255);
    inkFace((Point){x + 2, y - 16}, (Point){x + 18, y - 11}, (Point){x + 2, y - 5}, 0xff5a4e, 255);

    const FarStop *s = farStops + g->far.at;
    int state = states[g->far.at];
    int at = g->far.at;
    bool hereNow = at == here, pinned = at == to, ring = g->far.ring;
    bool newPlace = state == PLACE_NEW, visit = !ring && !newPlace;
    bool current = at == star && quest == p->tracked && !completed(p, quest);
    bool offer = at == star && !current;
    const char *title = at != MAP_INN ? places[s->area].name
                        : p->inn & OWN_INN ? innTitle(p) : "The old inn";
    const char *tag = s->danger ? "Optional danger"
                      : hereNow && pinned ? "Here with your pin"
                      : hereNow ? "You are here"
                      : pinned ? "Your pin"
                      : current ? "Your story"
                      : offer ? "A story to try"
                      : newPlace ? "Somewhere new!"
                      : ring ? bellName(at) : "";
    label(34, 341, 1, GOLD, "%s", title);
    label(604 - textWidth(tag, 0), 347, 0, s->danger ? RUST : pinned ? GOLD : TEAL, "%s", tag);

    // Two lines, with a single owner for each. Replies from the bell have
    // priority over the inscription, even if the latter fills both lines.
    if (g->notice)
        paragraph(g->msg, 34, 377, 570, GOLD);
    else {
        const char *words = ring && hereNow ? bellWords(p, here)
                            : newPlace ? s->news
                            : at == MAP_INN && !(p->inn & OWN_INN)
                                ? "An old inn with a very good kettle. The price is on the board outside."
                                : s->words;
        int next = paragraph(words, 34, 377, 570, CREAM);
        if (next < 408) {
            if (pinned) {
                icon(34, 402, 22, I_PIN, GOLD);
                const char *name = pinTitle(g);
                label(62, 402, 0, GOLD, "%s", textWidth(name, 0) <= 542 ? name : "Your map pin");
            } else if (at == star) {
                icon(34, 402, 22, I_SPARK, GOLD);
                const char *name = current ? deed->goal : questTitle(quest);
                label(62, 402, 0, GOLD, "%s", textWidth(name, 0) <= 542 ? name : questTitle(quest));
            } else if (!newPlace) {
                for (int k = 0; k < SIDE_NOTICES; k++)
                    if (sideOpen(p, k) && farStopOf(sideArea(p, k)) == at) {
                        label(34, 402, 0, GOLD, "On the board:   %s", sideNotice(k)->title);
                        break;
                    }
            }
        }
    }
    const char *action = ring && hereNow ? ""
                         : ring && !newPlace ? "A  Ring!      "
                         : pinned ? "A  Follow pin      "
                         : ring ? "A  Walk there      "
                         : hereNow ? (p->area == s->area ? "A  Find bell      " : "")
                         : "A  Pin area      ";
    label(-320, 437, 0, CREAM, "D-pad  Move      %s%sB  %s", action,
          visit ? "X  Closer      " : "", ring ? "Let go" : "Back");
}

// Two lines under the map for each place, three on the paper for each notice.
bool proofMap(void) {
    for (int i = 0; i < FAR_STOPS; i++) {
        const FarStop *s = farStops + i;
        Save there = {.bells = 1, .city = ENTERED_CITY}; // Been about a bit
        const char *said[] = {s->words, s->news, bellWords(&there, i)};
        for (int k = 0; k < 3; k++)
            if (proofParagraph(said[k], 34, 377, 570, CREAM) > 377 + 2 * 25) {
                fprintf(stderr, "%s has too much to say: %s\n", places[s->area].name, said[k]);
                return false;
            }
    }
    for (int k = 0; k < SIDE_NOTICES; k++) {
        const SideNotice *n = sideNotice(k);
        if (proofParagraph(n->paper, 55, 240, 524, 0x362738) > 240 + 3 * 25 || textWidth(n->action, 0) > 545 || textWidth(n->title, 0) > 280) {
            fprintf(stderr, "The notice doesn't fit: %s\n", n->title);
            return false;
        }
    }
    for (int i = 0; i < FINERY_COUNT; i++)
        if (proofParagraph(finery[i].words, 284, 329, 321, CREAM) > 329 + 2 * 25 || textWidth(finery[i].name, 0) > 205) {
            fprintf(stderr, "The label doesn't fit: %s\n", finery[i].name);
            return false;
        }
    fprintf(stderr, "PASS %d places, %d side notices and %d pretty things fit\n", FAR_STOPS, SIDE_NOTICES, FINERY_COUNT);
    return true;
}
