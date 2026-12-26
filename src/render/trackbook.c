#include "interface.h"
#include "printshape.h"

static void round8(Point o, float w, float h, int tone, PrintFace face, void *to) {
    Point last = {o.x + w, o.z};
    for (int i = 1; i <= 8; i++) {
        Point next = {o.x + w * cosf(i * PI / 4), o.z + h * sinf(i * PI / 4)};
        face(o, last, next, tone, to);
        last = next;
    }
}
static void strip(Point a, Point b, float w, int tone, PrintFace face, void *to) {
    float x = b.x - a.x, z = b.z - a.z, d = hypotf(x, z);
    Point n = {-z * w / d, x * w / d};
    face((Point){a.x - n.x, a.z - n.z}, (Point){b.x, b.z}, (Point){a.x + n.x, a.z + n.z}, tone, to);
}
void printShape(int kind, int side, PrintFace face, void *to) {
    if (kind == WEB_FOOT) {
        // Skin between the toes is the whole point, so it's as wide as it can be.
        static const Point toe[] = {{-.83f, .16f}, {-.5f, .68f}, {0, .9f}, {.5f, .68f}, {.83f, .16f}};
        for (int i = 0; i < 4; i++) {
            Point dip = {(toe[i].x + toe[i + 1].x) * .37f, .02f + (toe[i].z + toe[i + 1].z) * .37f};
            face((Point){0, -.25f}, toe[i], dip, PRINT_WEB, to);
            face((Point){0, -.25f}, dip, toe[i + 1], PRINT_WEB, to);
        }
        for (int i = 0; i < 5; i++)
            round8(toe[i], .16f, .2f, PRINT_TOE, face, to);
        round8((Point){0, -.38f}, .43f, .36f, PRINT_PAD, face, to);
    } else if (kind == WOLF_PAW) {
        static const Point toe[] = {{-.6f, .22f}, {-.25f, .64f}, {.25f, .64f}, {.6f, .22f}};
        for (int i = 0; i < 4; i++) {
            round8(toe[i], .19f, .27f, PRINT_TOE, face, to);
            strip((Point){toe[i].x, toe[i].z + .27f}, (Point){toe[i].x * 1.1f, toe[i].z + .5f}, .06f,
                  PRINT_TOE, face, to);
        }
        round8((Point){0, -.3f}, .48f, .3f, PRINT_PAD, face, to);
        round8((Point){-.24f, -.5f}, .24f, .22f, PRINT_PAD, face, to);
        round8((Point){.24f, -.5f}, .24f, .22f, PRINT_PAD, face, to);
    } else if (kind == BIRD_TOES) {
        for (int i = -1; i <= 1; i++)
            strip((Point){0, -.36f}, (Point){.72f * i, i ? .55f : .98f}, .085f, PRINT_TOE, face, to);
        strip((Point){0, -.3f}, (Point){.1f * side, -.9f}, .07f, PRINT_TOE, face, to);
        round8((Point){0, -.34f}, .13f, .13f, PRINT_PAD, face, to);
    } else {
        // A small boot, with a bar across the sole.
        round8((Point){.05f * side, .37f}, .42f, .58f, PRINT_PAD, face, to);
        round8((Point){0, -.68f}, .31f, .27f, PRINT_PAD, face, to);
        for (int i = 0; i < 3; i++) {
            float z = .06f + .27f * i;
            face((Point){-.24f, z}, (Point){.3f, z}, (Point){.3f, z + .11f}, PRINT_WEB, to);
            face((Point){-.24f, z}, (Point){.3f, z + .11f}, (Point){-.24f, z + .11f}, PRINT_WEB, to);
        }
    }
}

typedef struct {
    float x, y, size, sin, cos;
    Color tone[3];
    int alpha;
} Stamp;
static void inkPrint(Point a, Point b, Point c, int tone, void *to) {
    const Stamp *s = to;
    Point p[3] = {a, b, c};
    for (int i = 0; i < 3; i++) {
        float x = p[i].x * s->size, z = p[i].z * s->size;
        p[i] = (Point){s->x + x * s->cos + z * s->sin, s->y + x * s->sin - z * s->cos};
    }
    inkFace(p[0], p[1], p[2], s->tone[tone], s->alpha);
}
// The three ages differ in shape as well as shade. Wet prints carry a bright
// edge, last night's are crisp and old ones have crumbs and leaves in them.
static void stamp(int kind, int side, float x, float y, float size, float turn, int age, bool stone) {
    static const Color mud[3][3] = {{0x2b4457, 0x35566b, 0x223848},
                                    {0x4a3029, 0x5e3f33, 0x3f2823},
                                    {0x6d4d3c, 0x755543, 0x68493a}};
    static const Color floor[3][3] = {{0x2c4a66, 0x3b6180, 0x24405a},
                                      {0x4d4457, 0x5d5468, 0x443b4e},
                                      {0x6c6373, 0x736a7b, 0x675e6e}};
    const Color *tone = (stone ? floor : mud)[age];
    Stamp s = {x, y, size, sinf(turn), cosf(turn), {tone[0], tone[1], tone[2]}, 255};
    printShape(kind, side, inkPrint, &s);
    if (age == JUST_NOW) {
        // Light on the water that is still lying in it.
        for (int i = 0; i < 2; i++) {
            float u = size * (-.2f + .3f * i), v = size * (.34f - .3f * i);
            inkFace((Point){x + u - size * .16f, y + v}, (Point){x + u, y + v - size * .09f},
                    (Point){x + u + size * .16f, y + v}, 0xbfeaff, 255);
        }
    } else if (age == DAYS_AGO) {
        for (int i = 0; i < 4; i++) {
            float a = i * 2.4f + x, r = size * (.3f + .17f * i);
            Point o = {x + r * cosf(a), y + r * sinf(a)};
            float q = size * .16f;
            inkFace((Point){o.x - q, o.z}, (Point){o.x, o.z - q * .6f}, (Point){o.x + q, o.z + q * .3f},
                    i % 2 ? 0xd9843f : 0xc8a04e, 255);
        }
    }
}
static float headingTurn(int way) {
    return way * PI * .5f;
}
// North is up, as it is on every map in the journal.
static void compassArrow(int x, int y, int way, int size, Color c) {
    float a = headingTurn(way), s = sinf(a), k = cosf(a);
#define AT(u, v) (Point){x + size * ((u)*k + (v)*s), y + size * ((u)*s - (v)*k)}
    inkFace(AT(0, 1), AT(.6f, .1f), AT(-.6f, .1f), c, 255);
    inkFace(AT(-.2f, .15f), AT(.2f, .15f), AT(.2f, -.9f), c, 255);
    inkFace(AT(-.2f, .15f), AT(.2f, -.9f), AT(-.2f, -.9f), c, 255);
#undef AT
}

static void groundTile(const TrackPage *page, int print) {
    bool stone = page->site == TRACK_HALL || page->site == TRACK_ROW || page->site == TRACK_STAIR;
    rect(44, 62, 262, 218, stone ? 0x4d475b : 0x553a2e, 255);
    rect(48, 66, 254, 210, stone ? 0x8f8593 : 0xa87c58, 255);
    for (int i = 0; i < 9; i++)
        if (stone)
            rect(48 + (i % 3) * 86 + (i / 3 % 2) * 34, 66 + (i / 3) * 70, 2, 70, 0x7a7080, 255);
        else
            rect(60 + i * 53 % 222, 74 + i * 71 % 188, 18, 2, 0x94694a, 255);
    if (stone)
        for (int i = 1; i < 3; i++)
            rect(48, 66 + i * 70, 254, 2, 0x7a7080, 255);
    float turn = headingTurn(page->heading);
    // The big one walks in the middle, with the small ones to each side.
    static const float across[] = {0, -62, 58, 26}, back[] = {8, -28, -46, 58};
    for (int i = page->walkers - 1; i >= 0; i--) {
        float size = i ? 21 : 43;
        for (int k = 0; k < 2; k++) {
            float u = across[i] + (k ? 1 : -1) * size * .52f;
            float v = back[i] + (k ? 1 : -1) * size * (i ? 1.15f : .93f);
            stamp(WEB_FOOT, k ? 1 : -1, 175 + u * cosf(turn) + v * sinf(turn),
                  171 + u * sinf(turn) - v * cosf(turn), size, turn, page->age, stone);
        }
    }
    if (page->site == TRACK_ROW)
        for (int k = 0; k < 4; k++)
            stamp(BIRD_TOES, k % 2 ? 1 : -1, 92 + 51 * k, 212 - 31 * k, 25, .95f, JUST_NOW, true);
    if (page->site == TRACK_STAIR)
        for (int k = 0; k < 4; k++) {
            // Lamp oil, all the way down.
            int x = 260 + k % 2 * 9, y = 92 + 45 * k;
            inkFace((Point){x - 6, y}, (Point){x + 6, y}, (Point){x, y - 11}, 0xf2b83f, 255);
            rect(x - 6, y, 12, 6, 0xf2b83f, 255);
        }
    rect(270, 66, 32, 38, INK, 200);
    label(-286, 66, 0, GOLD, "N");
    compassArrow(286, 95, WAY_NORTH, 7, GOLD);
    (void)print;
}

static void choice(const TrackPage *page, const TrackQuestion *q, int i, int x, int w, bool on,
                   Color c) {
    static const char *const ways[] = {"North", "East", "South", "West"};
    static const char *const ages[] = {"Just now", "Last night", "Days ago"};
    static const char *const feet[] = {[WOLF_PAW] = "Wolf", [WEB_FOOT] = "Webbed", [BIRD_TOES] = "Bird",
                                       [SMALL_BOOT] = "Boot"};
    int mid = x + w / 2;
    rect(x + 3, 291, w - 6, 65, 0xf1dcad, 255);
    switch (q->kind) {
    case ASK_WHO:
        stamp(q->pick[i], 1, mid, 323, 27, 0, LAST_NIGHT, false);
        label(-mid, 361, 0, c, "%s", feet[q->pick[i]]);
        break;
    case ASK_WAY:
        compassArrow(mid, 323, i, 25, on ? 0xa54632 : 0x6d4a3c);
        label(-mid, 361, 0, c, "%s", ways[i]);
        break;
    case ASK_AGE:
        stamp(WEB_FOOT, 1, mid, 324, 28, 0, i, false);
        label(-mid, 361, 0, c, "%s", ages[i]);
        break;
    default:
        for (int k = 0; k < q->pick[i]; k++)
            stamp(WEB_FOOT, 1, mid + (k - (q->pick[i] - 1) * .5f) * 37, k ? 331 : 320, k ? 13 : 21, 0,
                  LAST_NIGHT, false);
        label(-mid, 361, 0, c, "%d", q->pick[i]);
    }
    (void)page;
}

static void giftPage(const Game *g) {
    const TrackPanel *t = &g->track;
    static const char *const title[] = {"Let them keep the lamps", "Hang a lamp just for them"};
    static const char *const why[] = {"Three small lamps, one for each cub. Dot has thirty seven more.",
                                      "One lamp, low down, where a small paw can reach. Dot gets her three back."};
    label(-320, 66, 0, CREAM, "Three cubs, three lamps and one very tired mother.");
    label(-320, 92, 0, CREAM, "What would a Nightwarden do?");
    for (int i = 0; i < 2; i++) {
        int y = 128 + i * 116;
        bool on = t->pick == i;
        rect(46, y, 548, 104, on ? SELECTED : 0x26304c, 255);
        if (on)
            rect(46, y, 5, 104, GOLD, 255);
        for (int k = 0; k < (i ? 1 : 3); k++)
            icon((i ? 76 : 60) + k * 26, y + (i ? 25 : 33 + k % 2 * 9), i ? 52 : 34, I_LAMP,
                 on ? GOLD : MUTED);
        label(162, y + 12, 0, on ? GOLD : CREAM, "%s", title[i]);
        paragraph(why[i], 162, y + 40, 415, on ? CREAM : MUTED);
    }
    label(-320, 374, 0, TEAL, "Both are kind. Pick the one you like.");
    label(-320, 422, 0, CREAM, "Up / Down   Choose      A   Do it      B   Think about it");
}

void trackPanel(const Game *g) {
    const TrackPanel *t = &g->track;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    icon(48, 25, 28, I_PAW, GOLD);
    icon(564, 25, 28, I_LAMP, TEAL);
    if (t->gift) {
        label(-320, 24, 1, GOLD, "Under the old slipway");
        giftPage(g);
        return;
    }
    const TrackPage *page = trackPages + t->print;
    const TrackQuestion *q = page->question + t->step;
    label(-320, 24, 1, GOLD, "Reading the prints");
    groundTile(page, t->print);
    label(322, 66, 0, TEAL, "Print %d of %d", t->print + 1, PRINTS_READ);
    for (int i = 0; i < ASKED; i++)
        rect(470 + 58 * i, 74, 50, 5, i < t->step || (i == t->step && t->right) ? TEAL
                                      : i == t->step ? GOLD : 0x4c5a74, 255);
    paragraph(q->ask, 322, 96, 270, GOLD);
    if (t->right) {
        icon(322, 154, 25, I_CHECK, TEAL);
        paragraph(q->right, 354, 155, 240, CREAM);
    } else if (t->help) {
        icon(322, 154, 25, I_SPARK, GOLD);
        paragraph(q->wrong, 354, 155, 240, CREAM);
    } else if (t->wait) {
        icon(322, 154, 25, I_COMPASS, RUST);
        paragraph(q->wrong, 354, 155, 240, RUST);
    } else
        paragraph("Look at the ground first. Then pick the drawing that fits.", 322, 155, 270, MUTED);
    int n = trackChoices(q), w = 548 / n;
    for (int i = 0; i < n; i++) {
        int x = 46 + i * w;
        bool on = i == t->pick, star = t->help && i == q->answer;
        rect(x, 287, w - 6, 101, on ? t->right ? 0x2a7d68 : SELECTED : 0x26304c, 255);
        if (on) {
            rect(x, 287, w - 6, 3, GOLD, 255);
            rect(x, 385, w - 6, 3, GOLD, 255);
        }
        choice(page, q, i, x, w - 6, on, on ? GOLD : CREAM);
        if (star || (t->right && on))
            icon(x + w - 36, 293, 25, t->right ? I_CHECK : I_SPARK, t->right ? 0x18574f : 0xb8482f);
    }
    label(-320, 397, 0, CREAM, "%s", t->right ? "A   Go on" : "Left / Right   Choose      A   That one");
    label(-320, 427, 0, TEAL, "%s", t->right ? "B   Close the book" : "Y   Hint      B   Close the book");
}

// Every question, answer and hint has to stay inside its column.
bool proofTracks(void) {
    for (int i = 0; i < PRINTS_READ; i++)
        for (int k = 0; k < ASKED; k++) {
            const TrackQuestion *q = trackPages[i].question + k;
            if (proofParagraph(q->ask, 322, 96, 270, GOLD) > 155 || proofParagraph(q->right, 354, 155, 240, CREAM) > 287 ||
                proofParagraph(q->wrong, 354, 155, 240, CREAM) > 287) {
                fprintf(stderr, "Print %d question %d overflows its column\n", i + 1, k + 1);
                return false;
            }
        }
    fprintf(stderr, "PASS %d prints and %d questions fit\n", PRINTS_READ, PRINTS_READ * ASKED);
    return true;
}
