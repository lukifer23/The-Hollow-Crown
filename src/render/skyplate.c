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
    bool compact=false;
#if defined(DF_IOS_PORT)
    compact=TOUCH_UI && appleDisplay.minTap>62;
#endif
    int inset=compact ? 34:0;
    label(-320, compact ? 18:41, 1, GOLD, "%s", col ? "The south shutter" : "The west shutter");
    int x0 = compact ? 64:TOUCH_UI ? 67 : 83;
    int y0 = compact ? 366:TOUCH_UI ? 356 : 321, step = compact ? 69:TOUCH_UI ? 62 : 53;
    int r = step/2-1;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++) {
            int x = x0 + step * i, y = y0 - step * j;
            rect(x-r, y-r, 2*r+1, 2*r+1, (i + j) % 2 ? 0x2e4660 : 0x233954, 255);
            if (i == v->hand || j == v->bite)
                rect(x-r+1, y-r+1, 2*r-1, 2*r-1, i == v->hand ? GOLD : TEAL, 63);
        }
    int x = x0 + step * v->hand, y = y0 - step * v->bite;
    rect(x - 4, TOUCH_UI ? y0-4*step-step/2+1 : 85, 9, TOUCH_UI ? 5*step-2 : 284, GOLD, col ? 245 : 156);
    rect(TOUCH_UI ? x0-step/2 : 36, y - 4, TOUCH_UI ? 5*step : 284, 9, TEAL, col ? 156 : 245);
    rect(x - 23, y - 23, 47, 47, CREAM, 255);
    rect(x - 20, y - 20, 41, 41, INK, 255);
    if (TOUCH_UI) {
        for (int i=0;i<5;++i) {
            int left=x0-step/2,top=y0-4*step-step/2;
            char name[24];
            snprintf(name,sizeof name,"%s %d",col ? "Column" : "Row",i+1);
            if (col) touchCell(left+step*i,top,step,step*5,TOUCH_SHUTTER,i,0);
            else touchCell(left,top+step*(4-i),step*5,step,TOUCH_SHUTTER,i,0);
            touchName(name);
            touchStatus("",i==(col ? v->hand : v->bite));
        }
        if (col) icon(x-12,compact ? 382:386,24,I_SUN,GOLD);
        else icon(compact ? 12:22,y-11,22,I_MOON,TEAL);
    } else {
        icon(x - 12, 347, 24, I_SUN, col ? GOLD : MUTED);
        icon(29, y - 12, 24, I_MOON, col ? MUTED : TEAL);
    }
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
    label(353+inset, 86, 0, GOLD, "The two wells");
    for (int i = 0; i < 2; i++) {
        bool lit = w & starWells[i].fire;
        tideGlyph(351+inset, 121 + 37 * i, 26, i ? I_RUSH : I_BEZEL, i ? TEAL : GOLD);
        label(387+inset, 123 + 37 * i, 0, lit ? TEAL : CREAM, "%s", i ? "Wave" : "Diamond");
        if (lit)
            icon(538+inset, 121 + 37 * i, 25, I_CHECK, TEAL);
    }
    const char *s = col ? "Slide the gold line left or right. The west wheel moves the other line."
                        : "Slide the blue line up or down. The south wheel moves the other line.";
    if (TOUCH_UI)
        s=col ? "Tap a column to move the gold line. The west wheel moves the blue one."
              : "Tap a row to move the blue line. The south wheel moves the gold one.";
    if (v->help)
        s = g->opt.mode == 0 ? "Cross both lines on a sign. Stand there until it rings. The second "
                               "sign needs both lines too."
                             : "Light needs a little weight to hold it in place. A pair of boots. "
                               "Even their shadow.";
    paragraph(s, 352+inset, 208, 237, CREAM);
    if (TOUCH_UI) {
        label(-320,426,0,GOLD,"Y   %s     A   Set     B   Cancel",v->help ? "Close hint" : "Hint");
        return;
    }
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
    const int x = TOUCH_UI ? 183 : 189, y = TOUCH_UI ? 233 : 218;
    label(-320, TOUCH_UI ? 28 : 36, 1, GOLD, "The astronomer's seal");
    static const int marks[] = {I_MOON, I_LAMP, I_SUN, I_LEAF, I_SPARK, I_RUSH, I_BEZEL, I_HAMMER};
    static const char *const at[] = {"Moon", "Lamp", "Sunrise", "Leaf",
                                     "Star", "Wave", "Glass",   "Hammer"};
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        int u = x + (int)roundf(sinf(a) * 132), t = y - (int)roundf(cosf(a) * 132);
        spoke(x, y, a, 28, 115, 3, 0x53677d);
        if (TOUCH_UI) {
            bool current=i==(v->ring ? v->bite : v->hand);
            touchBox(u-29,t-29,58,58,24,current ? (v->ring ? TEAL : GOLD) : 0x496c86,255);
            touchBox(u-27,t-27,54,54,22,current ? SELECTED : 0x1b3449,255);
            touchCell(u-31,t-31,62,62,TOUCH_DIAL_MARK,i,0);
            touchName(at[i]);
            touchStatus(i==v->hand && i==v->bite ? "Beak and bite" :
                        i==v->hand ? "Beak" : i==v->bite ? "Bite" : "",current);
        }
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
        if (TOUCH_UI) {
            const char *part=i ? "Bite" : "Beak";
            int top=76+i*69, tooth=i ? v->bite : v->hand;
            Color tint=i ? TEAL : GOLD;
            touchBox(352,top,248,62,12,i==v->ring ? tint : 0x496c86,255);
            touchBox(354,top+2,244,58,10,i==v->ring ? SELECTED : 0x1b3449,255);
            label(365,top+19,0,tint,"%s",part);
            tideGlyph(436,top+18,26,marks[tooth],tint);
            label(471,top+19,0,CREAM,"%s",at[tooth]);
            touchCell(352,top,248,62,TOUCH_DIAL_HAND,i,0);
            touchName(part);
            touchStatus(at[tooth],i==v->ring);
            continue;
        }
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
    if (TOUCH_UI) {
        if (v->help && !v->wrong && g->opt.mode==0)
            s="Turn Beak to Sunrise on the right. Turn Bite to Hammer on the upper left. Test the seal.";
        paragraph(s,354,220,241,v->wrong ? RUST : CREAM);
        label(354,370,0,TEAL,"Tap a part, then a sign.");
        label(-320,426,0,GOLD,"Y   %s     A   Test seal     B   Back",v->help ? "Close hint" : "Hint");
        return;
    }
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
