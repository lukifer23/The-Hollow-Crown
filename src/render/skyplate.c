#include "interface.h"
#include "dungeon.h"

// Keep the wave distinct from the blade on the standard icon sheet.
void tideGlyph(int x, int y, int size, int id, Color c) {
    if (id != I_RUSH) {
        icon(x, y, size, id, c);
        return;
    }
    for (int row = -1; row <= 1; row++)
        for (int i = 2; i < size - 2; i += 2) {
            float v = (float)(i - 2) / (size - 4);
            int h = y + size / 2 + row * (size / 4) + (int)roundf(2.6f * sinf((v - .14f) * 2 * PI));
            rect(x + i - 1, h - 1, 4, 3, c, 255);
        }
}
// Front elevation of the two shutters. The preview uses the very same
// north-up squares as the floor and map. An unturned wheel stays put.
static void shutter(const Game *g) {
    const SkyWork *v = &g->vault;
    unsigned w = g->p.skyworks;
    bool col = g->inspected == TIDE_COLUMN;
    label(-320, 41, 1, GOLD, "%s", col ? "The south shutter" : "The west shutter");
    int x0 = 83, y0 = 321, step = 53;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++) {
            int x = x0 + step * i, y = y0 - step * j;
            rect(x - 25, y - 25, 51, 51, (i + j) % 2 ? 0x2e4660 : 0x233954, 255);
            if (i == v->hand || j == v->bite)
                rect(x - 24, y - 24, 49, 49, i == v->hand ? GOLD : TEAL, 63);
        }
    int x = x0 + step * v->hand, y = y0 - step * v->bite;
    rect(x - 4, 85, 9, 284, GOLD, col ? 245 : 156);
    rect(36, y - 4, 284, 9, TEAL, col ? 156 : 245);
    rect(x - 23, y - 23, 47, 47, CREAM, 255);
    rect(x - 20, y - 20, 41, 41, INK, 255);
    icon(x - 12, 347, 24, I_SUN, col ? GOLD : MUTED);
    icon(29, y - 12, 24, I_MOON, col ? MUTED : TEAL);
    for (int i = 0; i < 3; i++) {
        StarWell s = starWells[i];
        if (i == 2 && !(w & CATS_EYE))
            continue;
        x = x0 + step * s.x;
        y = y0 - step * s.z;
        rect(x - 18, y - 18, 37, 37, INK, 255);
        tideGlyph(x - 15, y - 15, 30,
                  (w & s.fire) ? I_CHECK
                  : i == 0     ? I_BEZEL
                  : i == 1     ? I_RUSH
                               : I_PAW,
                  (w & s.fire) ? TEAL
                  : i == 1     ? 0x91dfff
                               : GOLD);
    }
    label(353, 86, 0, GOLD, "The two wells");
    for (int i = 0; i < 2; i++) {
        bool lit = w & starWells[i].fire;
        tideGlyph(351, 121 + 37 * i, 26, i ? I_RUSH : I_BEZEL, i ? TEAL : GOLD);
        label(387, 123 + 37 * i, 0, lit ? TEAL : CREAM, "%s", i ? "Wave" : "Diamond");
        if (lit)
            icon(538, 121 + 37 * i, 25, I_CHECK, TEAL);
    }
    const char *s = col ? "Slide the gold line left or right. The west wheel moves the other line."
                        : "Slide the blue line up or down. The south wheel moves the other line.";
    if (v->help)
        s = g->opt.mode == 0 ? "Cross both lines on a sign. Stand there until it rings. The second "
                               "sign needs both lines too."
                             : "Light needs a little weight to hold it in place. A pair of boots. "
                               "Even their shadow.";
    paragraph(s, 352, 208, 237, CREAM);
    label(352, 342, 0, TEAL, "Y   %s", v->help ? "Close hint" : "Read a hint");
    label(-320, 414, 0, CREAM, "%s    Slide         A   Set        B   Cancel",
          col ? "Left / Right" : "Up / Down");
}

static void spoke(int x, int y, float a, int start, int len, int width, Color c) {
    for (int k = start; k <= len; k += 2)
        rect(x + (int)roundf(k * sinf(a)) - width / 2, y - (int)roundf(k * cosf(a)) - width / 2,
             width, width, c, 255);
}

static void sundial(const Game *g) {
    const SkyWork *v = &g->vault;
    const int x = 189, y = 218;
    label(-320, 36, 1, GOLD, "The astronomer's seal");
    static const int marks[] = {I_MOON, I_LAMP, I_SUN, I_LEAF, I_SPARK, I_RUSH, I_BEZEL, I_HAMMER};
    static const char *const at[] = {"Moon", "Lamp", "Sunrise", "Leaf",
                                     "Star", "Wave", "Glass",   "Hammer"};
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        int u = x + (int)roundf(sinf(a) * 132), t = y - (int)roundf(cosf(a) * 132);
        spoke(x, y, a, 28, 115, 3, 0x53677d);
        tideGlyph(u - 15, t - 15, 30, marks[i], i == v->hand ? GOLD : i == v->bite ? TEAL : CREAM);
    }
    // A broken outer ring and a spurred gold hand. Shape and icon
    // carry the same information as the two colors.
    for (int i = 3; i <= 125; i++) {
        float a = (v->bite * 16 + i) * PI / 64;
        int u = x + (int)roundf(94 * sinf(a)), t = y - (int)roundf(94 * cosf(a));
        int s = i % 16 ? 6 : 11;
        rect(u - s / 2, t - s / 2, s, s, v->ring ? TEAL : 0x558986, 255);
    }
    float bite = v->bite * PI / 4;
    spoke(x, y, bite - .16f, 86, 108, 6, TEAL);
    spoke(x, y, bite + .16f, 86, 108, 6, TEAL);
    float h = v->hand * PI / 4;
    spoke(x, y, h, 0, 103, 9, v->ring ? 0xb47739 : GOLD);
    for (int i = -1; i <= 1; i += 2)
        spoke(x + (int)(104 * sinf(h)), y - (int)(104 * cosf(h)), h + PI + i * .53f, 0, 29, 6,
              GOLD);
    rect(x - 19, y - 19, 38, 38, INK, 255);
    icon(x - 17, y - 17, 34, I_CROWN, GOLD);
    for (int i = 0; i < 2; i++) {
        if (i == v->ring)
            rect(350, 86 + 44 * i, 236, 36, SELECTED, 255);
        label(359, 92 + 44 * i, 0, i ? TEAL : GOLD, "%s", i ? "Bite" : "Beak");
        label(440, 92 + 44 * i, 0, CREAM, "%s", at[i ? v->bite : v->hand]);
    }
    bool clue = g->p.skyworks & READ_SKY;
    const char *s = clue ? "The dragon takes the sunrise. The smith puts a thumb in the bite."
                         : "A star chart lies by the stairs below. A little arrow points to the "
                           "edge of the world.";
    if (v->help)
        s = g->opt.mode == 0
                ? "Turn Beak to Sunrise on the right. Turn Bite to Hammer on the upper left. Press "
                  "A."
                : "Find the rising sun in the east. The smith left a hammer beside the moon.";
    if (v->wrong)
        s = "It catches, then slips. Two parts must fit at once. Try the other ring.";
    paragraph(s, 352, 188, 237, v->wrong ? RUST : CREAM);
    label(352, 337, 0, TEAL, "Y   %s", v->help ? "Close hint" : "Read a hint");
    label(-320, 377, 0, CREAM, "Up / Down   Select        Left / Right   Turn");
    label(-320, 415, 0, GOLD, "A   Test seal             B   Back");
}
void skyPlate(const Game *g) {
    panel(20, 16, 600, 448);
    if (g->inspected == SKY_DIAL)
        sundial(g);
    else
        shutter(g);
}
