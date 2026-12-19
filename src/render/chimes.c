#include "interface.h"

static const Color enamel[4] = {0x62c9dd, 0x98d76c, 0xffb955, 0xf88472};
static const char *const direction[4] = {"Down", "Left", "Right", "Up"};
static int number(int key) {
    return key == DOWN ? 0 : key == LEFT ? 1 : key == RIGHT ? 2 : 3;
}

void pipes(const Game *g) {
    const Recital *r = &g->recital;
    box3(-3, 2.77, -.43, .96, .122, .137, 0x583e42);
    for (int i = 0; i < 4; ++i) {
        float x = -3 + (i - 1.5f) * .457f;
        bool playing = g->page == CARILLON && r->key == i && r->flash;
        float lift = playing ? .12f * sinf(PI * r->flash / 24) : 0;
        float z = -.52f, y = 1.32f + .157f * i + lift, h = 2.611f - y;
        Color tint = playing ? 0xffffe4 : enamel[i];
        limb((V){x, 2.82, z}, (V){x, 2.583f + lift, z}, .034f, .034f, 5, 0xffc872);
        taper(x, y, z, .141f, .135f, h, 8, tint);
        taper(x, y, z, .176f, .182f, .093f, 8, 0xb2692a);
        taper(x, y + .093f, z, .184f, .141f, .063f, 8, 0xffd873);
        taper(x, y + h - .137f, z, .134f, .164f, .09f, 8, 0xe2a845);
        taper(x, y + h - .047f, z, .164f, .068f, .126f, 8, 0xffda79);
        for (int k = 0; k <= i; ++k)
            taper(x, y + .242f + k * .087f, z, .145f, .145f, .038f, 8, 0x573954);
        if (playing)
            for (int k = 0; k < 7; ++k) {
                float f = 1 - r->flash / 24.f, a = k * 2.4f + f;
                float u = x + .37f * f * sinf(a), v = z + .37f * f * cosf(a);
                taper(u, y - .27f * f + (k % 3) * .054f, v, .038f, .001f, .13f, 4, tint);
            }
    }
}

static void arrow(int x, int y, int i, Color color) {
    int vx = (i == 2) - (i == 1), vy = (i == 0) - (i == 3);
    for (int k = -9; k <= 9; ++k)
        rect(x + vx * k - 2, y + vy * k - 2, 5, 5, color, 255);
    for (int k = 0; k <= 8; ++k)
        for (int sign = -1; sign <= 1; sign += 2)
            rect(x + vx * (9 - k) + vy * k * sign - 1, y + vy * (9 - k) + vx * k * sign - 1, 4, 4,
                 color, 255);
}
void recitalPanel(Game *g) {
    const Recital *r = &g->recital;
    panel(101, 15, 438, 48);
    label(-320, 23, 1, GOLD, "A Song for the Mountain");
    if (r->clock == 1) {
        panel(52, 288, 536, 174);
        label(-320, 307, 0, CREAM, "A deep voice sings back from under the hill.");
        for (int i = 0; i < 2; ++i) {
            int x = 72 + 254 * i;
            rect(x, 350, 239, 47, g->row == i ? SELECTED : 0x21314c, 255);
            icon(x + 10, 358, 29, i ? I_MOON : I_SUN, i ? TEAL : GOLD);
            label(x + 51, 361, 0, g->row == i ? GOLD : CREAM, "%s",
                  i ? "Wait for night" : "Wait for dawn");
        }
        label(-320, 417, 0, CREAM, "A   Wait       X   Play freely       B   Leave");
        return;
    }
    for (int i = 0; i < 4; i++) {
        int x = 210 + 73 * i;
        bool hot = r->flash && r->key == i;
        Color fg = hot ? INK : enamel[i];
        rect(x - 34, 236, 68, 57, hot ? enamel[i] : INK, 238);
        arrow(x, 252, i, fg);
        label(-x, 265, 0, fg, "%s", direction[i]);
    }
    panel(50, 304, 540, 157);
    if (r->clock == 2) {
        label(-320, 327, 1, GOLD, "Your own music");
        label(-320, 374, 0, CREAM, "Use all four directions to play.");
        label(-320, 416, 0, TEAL, "B   Return to the bell");
        return;
    }
    int j = g->p.melody - !!r->delay;
    const Phrase *part = phrases + j;
    label(68, 317, 0, TEAL, "Verse %d / %d", j + 1, VERSES);
    label(245, 317, 0, GOLD, "%s",
          r->delay      ? "A perfect echo!"
          : r->playback ? "Listen to the pipes..."
          : r->error    ? "Try the next arrow again"
                        : "Your turn. Use the arrows.");
    for (int i = 0; i < part->count; i++) {
        int x = 320 + (2 * i + 1 - part->count) * 31;
        bool hot = r->playback ? (r->playback - 16) / 32 == i && r->flash : i == r->progress;
        int k = number(part->keys[i]);
        Color bg = i < r->progress ? SELECTED : 0x27354e;
        rect(x - 26, 355, 52, 41, bg, 255);
        if (hot)
            rect(x - 26, 396, 52, 4, GOLD, 255);
        if (r->show || i < r->progress || (r->playback && hot))
            arrow(x, 375, k, enamel[k]);
        else
            label(-x, 363, 0, MUTED, "?");
    }
    label(-320, 417, 0, CREAM, "%s       Y   %s arrows       B   Leave",
          r->playback ? "A   Skip" : "X   Listen", r->show ? "Hide" : "Show");
}
