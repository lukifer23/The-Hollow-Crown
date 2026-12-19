#include "render.h"
#define CREAM 0xfff2d6
#define GOLD 0xffcc69
#define INK 0x10182d
#define TEAL 0x81e6d3
static void panel(int x, int y, int w, int h) {
    rect(x + 3, y + 4, w, h, 0x0a1023, 110);
    rect(x, y, w, h, INK, 230);
    rect(x, y, w, 2, GOLD, 230);
    rect(x, y + h - 2, w, 2, 0x967957, 255);
}
static void row(Game *g, int i, int x, int y, int w, const char *name) {
    bool hot = i == g->row;
    if (hot) {
        rect(x, y, w, 29, 0x336468, 255);
        rect(x, y, 4, 29, GOLD, 255);
    }
    label(x + 16, y + 3, 0, hot ? GOLD : CREAM, "%s", name);
}
static void wrap(const char *s, int x, int y, int len) {
    while (*s) {
        int n = strlen(s);
        if (n > len) {
            n = len;
            while (n && s[n] != ' ')
                n--;
            if (!n)
                n = len;
        }
        label(x, y, 0, CREAM, "%.*s", n, s);
        s += n;
        if (*s == ' ')
            s++;
        y += 25;
    }
}
static const char *places[] = {"Hearthvale", "The Hush Below", "Copper Kettle", "Hillside cottage"};
static void title(Game *g) {
    rect(0, 0, 640, 480, 0x142033, 60);
    if (g->page == TITLE) {
        for (int i = 0; i < 18; i++)
            rect(0, i * 9, 640, 9, INK, 170 - i * 9);
        logo();
        for (int j = -1; j <= 1; j += 2) {
            rect(320 + j * 122 - 55, 149, 110, 2, GOLD, 255);
            rect(320 + j * 70 - 3, 147, 6, 6, GOLD, 255);
        }
        label(-320, 138, 0, CREAM, "FIRST LIGHT");
    } else {
        panel(252, 64, 348, 118);
        label(-426, 82, 1, GOLD, "A road in the light");
        label(-426, 124, 0, CREAM, "The first dawn in 300 years.");
        label(-426, 148, 0, TEAL, "And a bell without a clapper.");
    }
    panel(g->page == TITLE ? 146 : 252, 251, 348, 171);
    if (g->page == TITLE) {
        for (int i = 0; i < 3; i++) {
            int r = g->slotState[i];
            char b[80];
            snprintf(b, sizeof b, "%d    %s", i + 1,
                     r == 0   ? "New journey"
                     : r < 0  ? "Protected save"
                     : r == 2 ? "Recover backup"
                              : places[g->slotArea[i]]);
            row(g, i, 156, 264 + i * 35, 328, b);
            if (r > 0)
                label(419, 268 + i * 35, 0, GOLD, "Lv %d", g->slotLevel[i]);
        }
        row(g, 3, 156, 374, 328, "Exit game");
    } else {
        label(-426, 263, 1, GOLD, "Choose your cloak");
        const char *names[] = {"Rowan red", "River teal", "Dusk violet"};
        for (int j = 0; j < 3; j++) {
            row(g, j, 264, 303 + j * 35, 324, names[j]);
            rect(546, 307 + j * 35, 24, 20, coats[j], 255);
        }
    }
    rect(76, 432, 488, 34, INK, 210);
    label(-320, 437, 0, CREAM, "A  /  Enter     Choose       Up or Down     Browse");
}
static void hudPlay(Game *g) {
    Save p = g->p;
    rect(13, 12, 171, 58, INK, 207);
    rect(22, 21, p.hp * 1.5, 11, 0xf47563, 255);
    rect(22, 37, g->energy * 1.5, 6, 0xb8e478, 255);
    rect(22, 48, g->mana * 1.5, 6, 0x67e2fa, 255);
    label(15, 73, 0, INK, "%s", p.weapon ? weapon(p.weapon)->name : "Traveler");
    label(14, 72, 0, CREAM, "%s", p.weapon ? weapon(p.weapon)->name : "Traveler");
    if (g->opt.guide) {
        const Task *q = goal(g);
        rect(199, 12, 428, 36, INK, 211);
        label(210, 18, 0, CREAM, "%s", q->goal);
        if (q->site != -1) {
            float x = q->site == -2 ? g->enemy[0].x : sites[q->site].x,
                  z = q->site == -2 ? g->enemy[0].z : sites[q->site].z;
            if (p.area == VAULT && p.puzzle < 3 && q->site == MOON) {
                int id = p.puzzle == 1 ? STAR : p.puzzle == 2 ? SUN : MOON;
                x = sites[id].x;
                z = sites[id].z;
            }
            float d = dist(x - p.x, z - p.z),
                  ang = remainderf(atan2f(x - p.x, z - p.z) - p.yaw, 2 * PI);
            label(535, 18, 0, GOLD, "%s %.0fm", ang < -.22 ? "<<" : ang > .22 ? ">>" : "^", d);
        }
    }
    if (p.area < 2) {
        Enemy e = g->enemy[p.area];
        if (e.hp > 0 && dist(e.x - p.x, e.z - p.z) < 13 && (!p.area || p.puzzle == 3)) {
            rect(217, 58, 206, 39, INK, 210);
            label(-320, 61, 0, e.wind ? GOLD : CREAM, "%s",
                  e.wind   ? e.pulse ? "Jump the wave!" : "Dodge or guard!"
                  : p.area ? "Brass keeper"
                           : "Stone hound");
            rect(225, 88, 190 * e.hp / (p.area ? 145 : 60), 5, 0xe96452, 255);
        }
    }
    if (g->target >= 0) {
        panel(124, 401, 392, 44);
        label(-320, 411, 0, GOLD, "A   %s", sites[g->target].name);
    } else if (g->tick < 420) {
        rect(96, 430, 448, 35, INK, 211);
        label(-320, 436, 0, CREAM, "Start   Field notes         Select   Journal + map");
    }
    if (g->shield) {
        rect(15, 101, 103, 30, INK, 205);
        label(23, 104, 0, GOLD, "Guarding");
    }
    if (g->invul > 32 && g->invul < 49 && p.hp < 100) {
        rect(0, 0, 640, 6, 0xe85a46, 200);
        rect(0, 474, 640, 6, 0xe85a46, 200);
    }
    if (g->saved) {
        rect(542, 377, 82, 30, INK, 212);
        label(551, 380, 0, TEAL, "Saved");
    }
}
static void book(Game *g) {
    Save p = g->p;
    panel(44, 33, 552, 413);
    label(-320, 49, 1, GOLD, "The Bell That Rang at Dawn");
    label(-320, 92, 0, TEAL, "%s", goal(g)->goal);
    label(76, 137, 0, CREAM, "Level %d     %d XP     %d coins     Health %d", p.xp / 50 + 1, p.xp,
          p.gold, p.hp);
    label(76, 171, 0, CREAM, "Sun tea %d     Starblooms %d     Trout %d", p.tea, p.herbs, p.fish);
    if (p.weapon)
        for (int i = 0; i < 3; i++) {
            Weapon w = gear[i];
            label(76, 213 + 29 * i, 0, w.id == p.weapon ? GOLD : CREAM,
                  "%-12s   %d damage    %.0fm   %s", w.name, damage(g, w.id), w.reach,
                  p.weapon == w.id ? "Ready" : "");
        }
    else
        label(76, 227, 0, GOLD, "Talla keeps spare gear by the forge.");
    wrap(
        p.flags & BEACON ? "Flood lantern lit. Rest near the village bell to recover health."
        : p.flags & REED
            ? "Follow the river west past the fishing spot. Bring two blooms to the flood lantern."
        : p.flags & FAVOR
            ? "Reed is west of the fishing spot. Follow the south riverbank."
            : "Len needs a starbloom for the lambs. Find him north of the bell, before the bridge.",
        76, 311, 46);
    label(-320, 405, 0, GOLD, "A   Map            B   Close");
}
static void map(Game *g) {
    panel(34, 27, 572, 425);
    label(-320, 40, 1, GOLD, "Hearthvale   /   North");
    rect(55, 85, 316, 314, 0x325b53, 255);
    rect(55, 224, 316, 15, 0x4583ac, 255);
    for (int j = -30; j < 68; j++)
        rect(206 + road(j) * 3, 310 - j * 3, 9, 4, 0xccab73, 255);
    for (int j = 0; j < nhouses; j++)
        rect(201 + houses[j].x * 3, 304 - houses[j].z * 3, 17, 17, 0x994740, 255);
    int ids[] = {KEEPER, SMITH, TRADER, SHEPHERD, TOWER, FISH, COTTAGE, DOOR};
    const char *tags[] = {"Bell",  "Forge",   "Market",  "Shepherd",
                          "Tower", "Fishing", "Cottage", "Inn"};
    for (int i = 0; i < 8; i++) {
        Site b = sites[ids[i]];
        label(205 + b.x * 3, 299 - b.z * 3, 0, GOLD, "%d", i + 1);
        label(400, 100 + i * 31, 0, CREAM, "%d   %s", i + 1, tags[i]);
    }
    if (!g->p.area)
        rect(206 + g->p.x * 3, 306 - g->p.z * 3, 9, 9, 0xffffff, 255);
    label(400, 363, 0, TEAL, "%s", g->p.area ? "Indoors" : "White   You");
    label(-320, 411, 0, GOLD, "B   Journal");
}
void hud(Game *g) {
    Save p = g->p;
    switch (g->page) {
    case TITLE:
    case CREATE:
        title(g);
        break;
    case PLAY:
        hudPlay(g);
        break;
    case BOOK:
        book(g);
        break;
    case MAP:
        map(g);
        break;
    case TALK:
        panel(31, 296, 578, 168);
        label(53, 308, 1, GOLD, "%s", sites[g->dialog].name);
        wrap(g->msg, 53, 350, 47);
        label(513, 430, 0, TEAL, "A   OK");
        break;
    case PAUSE: {
        panel(131, 92, 378, 286);
        label(-320, 110, 1, GOLD, "%s", places[p.area]);
        const char *items[] = {"Resume", "Field notes", "Save now", "Settings",
                               "Save and return to title"};
        for (int j = 0; j < 5; j++)
            row(g, j, 145, 164 + j * 39, 350, items[j]);
        break;
    }
    case OPTIONS: {
        Settings s = g->opt;
        panel(88, 31, 464, 422);
        label(-320, 40, 1, GOLD, "Settings");
        const char *keys[] = {"Difficulty",      "Guidance",      "Aim assist", "Look speed",
                              "Invert vertical", "Master volume", "Music",      "Effects",
                              "3D width",        "Performance"};
        const char *modes[] = {"Story", "Adventure", "Legend"};
        int vals[] = {0,        s.guide, s.assist,  s.speed,           s.invert,
                      s.volume, s.music, s.effects, resolution[s.res], s.stats};
        for (int i = 0; i < 10; i++) {
            row(g, i, 104, 84 + 32 * i, 432, keys[i]);
            char b[22];
            snprintf(b, sizeof b, "%d", vals[i]);
            label(393, 87 + 32 * i, 0, TEAL, "%s",
                  !i                                     ? modes[s.mode]
                  : i == 1 || i == 2 || i == 4 || i == 9 ? vals[i] ? "On" : "Off"
                                                         : b);
        }
        label(-320, 412, 0, CREAM, "Left / Right   Change       B   Save and back");
        break;
    }
    case HELP: {
        panel(56, 43, 528, 396);
        label(-320, 58, 1, GOLD, "Field notes");
        const char *lines[] = {"Left stick / WASD    Move      L2 / Shift    Run",
                               "Right stick / Mouse    Look      Up    Recenter",
                               "A / E    Talk or use       Y / Space    Jump",
                               "X / Click    Attack        B / Q    Dodge",
                               "L1 / F    Block        R1 / R    Magic",
                               "R2 / Right click    Bow      Down    Drink tea",
                               "Left / Right    Change weapon",
                               "Select / Tab    Journal      Start / Esc    Pause",
                               "B / Q    Back        Enter    Confirm"};
        for (int i = 0; i < 9; i++)
            label(83, 107 + 34 * i, 0, CREAM, "%s", lines[i]);
        break;
    }
    case CHOICE: {
        panel(60, 218, 520, 217);
        bool egg = g->dialog == NEST, smith = g->dialog == SMITH, loom = g->dialog == LOOM;
        label(-320, 237, 1, GOLD, "%s",
              loom    ? "Dress the cottage"
              : egg   ? "A dragon called Cinder"
              : smith ? "Temper Sunsteel?"
                      : "Tea cupboard");
        if (loom)
            label(83, 293, 0, CREAM, "Change any time. No coins needed.");
        else if (egg)
            wrap("A voice like a tiny bell. 'Will you take me with you? Or shall I warm your "
                 "village?'",
                 82, 282, 45);
        else if (smith)
            label(83, 293, 0, CREAM, "15 coins    Sword damage +9");
        else
            label(83, 293, 0, CREAM, "Packed %d        Stored %d", p.tea, p.stored);
        row(g, 0, 79, 343, 482,
            loom    ? "Lantern festival"
            : egg   ? "Travel with me"
            : smith ? "Sharpen my sword"
                    : "Store one tea");
        row(g, 1, 79, 385, 482,
            loom    ? "Summer meadow"
            : egg   ? "Watch over Brindlewick"
            : smith ? "Maybe later"
                    : "Take one tea");
        break;
    }
    }
    if (g->notice && g->page != TALK) {
        rect(62, 144, 516, 38, INK, 241);
        label(-320, 151, 0, GOLD, "%s", g->msg);
    }
    if (g->opt.stats && g->page == PLAY) {
        rect(6, 106, 315, 125, INK, 222);
        label(12, 111, 0, TEAL, "%.1f fps  %.2f ms   %d KiB", 1000 / fmaxf(.01, stats.frame),
              stats.frame, stats.rss);
        label(12, 134, 0, CREAM, "Sim %.2f    Draw %.2f", stats.sim, stats.render);
        label(12, 157, 0, CREAM, "Swap %.2f    %d actors", stats.present, stats.actors);
        label(12, 180, 0, CREAM, "%d tris   %d calls", stats.tris, stats.calls);
        label(12, 203, 0, CREAM, "%d cells   %d px   resident", stats.cells,
              resolution[g->opt.res]);
    }
}
