#include "interface.h"

Color gemTint(int mark) {
    static const Color light[] = {[BLADES] = 0xff6659,    [ARCHERY] = 0xffad28,
                                  [SORCERY] = 0x4aff9e,   [DEFENSE] = 0x36e6ff,
                                  [EXPLORING] = 0xb88aff, [CRAFT] = 0xff9abb};
    _Static_assert(COUNT(light) == SKILL_COUNT, "all Sunmark gems");
    int skill = markSkill(mark);
    return skill < 0 ? 0x91c6d9 : light[skill];
}

static void socketRow(const Game *g, int slot) {
    bool hot = g->markSlot == slot;
    int y = 277 + slot * 41;
    int skill = markSkill(slot ? g->p.moonMark : g->p.sunMark);
    rect(53, y, 534, 37, hot ? SELECTED : 0x1d3047, 239);
    if (hot)
        rect(53, y, 4, 37, GOLD, 255);
    icon(70, y + 5, 27, slot ? I_MOON : I_SUN, slot ? TEAL : GOLD);
    label(106, y + 7, 0, CREAM, "%s", slot ? "Moon" : "Sun");
    if (skill < 0) {
        label(240, y + 7, 0, MUTED, "Empty");
        return;
    }
    icon(201, y + 4, 29, I_RUSH + skill, TEAL);
    icon(402, y + 7, 23, I_SPARK, gemTint(marks[skill].id));
    label(240, y + 7, 0, TEAL, "%s", marks[skill].name);
    label(435, y + 7, 0, CREAM, "%s", disciplines[skill].name);
}

void marksPanel(const Game *g) {
    const Save *p = &g->p;
    int k = g->row;
    const Inscription *m = marks + k;
    const Discipline *d = disciplines + k;
    int level = rank(p, k);
    _Static_assert(I_STOVE - I_RUSH + 1 == SKILL_COUNT, "one inscription per skill");
    panel(25, 19, 590, 443);
    label(49, 35, 1, GOLD, "Sunmarks");
    label(291, 42, 0, CREAM, "Wear two. Switch for free.");
    label(50, 98, 0, GOLD, "<");
    label(576, 98, 0, GOLD, ">");
    for (int i = 0; i < SKILL_COUNT; i++) {
        bool learned = rank(p, i) > 0;
        int x = 108 + 85 * i;
        Color dye = i == k ? GOLD : learned ? TEAL : 0x7895b1;
        if (i == k)
            rect(x - 36, 75, 72, 70, SELECTED, 229);
        icon(x - 33, 77, 66, I_BEZEL, dye);
        icon(x - 17, 93, 34, I_RUSH + i, dye);
        if (bears(p, marks[i].id))
            icon(x + 15, 76, 20, I_CHECK, TEAL);
        else if (!learned)
            icon(x + 14, 76, 19, I_LOCK, MUTED);
    }
    label(53, 156, 1, GOLD, "%s", m->name);
    label(330, 163, 0, level ? TEAL : MUTED, "%s    Rank %d", d->name, level);
    paragraph(m->action, 54, 202, 531, CREAM);
    socketRow(g, 0);
    socketRow(g, 1);
    int active = g->markSlot ? p->moonMark : p->sunMark;
    const char *verb = active == m->id   ? "Remove"
                       : bears(p, m->id) ? "Swap"
                       : active          ? "Replace"
                                         : "Wear";
    if (g->notice)
        label(-320, 370, 0, GOLD, "%s", g->msg);
    else if (!level)
        label(-320, 370, 0, MUTED, "Rank 1 needed. %s", d->practice);
    else
        paragraph(m->tip, 54, 360, 532, MUTED);
    rect(49, 410, 542, 1, GOLD, 110);
    label(-320, 420, 0, CREAM, "Up / Down   Slot    A   %s    X   Roll    B   Back",
          level ? verb : "Check");
}

// A pair of wind feathers opens at each boot and folds on the descent.
static void feather(V root, float x, float z, float t, int sign) {
    float w = sinf(PI * t);
    for (int i = 0; i < 3; i++) {
        float q = w * (1 - i * .2f);
        V tip = {root.x + sign * x * (q + .195f), root.y + q * .825f - i * .078f,
                 root.z + sign * z * (q + .195f)};
        V elbow = {root.x + sign * x * (q * .57f + .19f), root.y + q * .113f - i * .037f,
                   root.z + sign * z * (q * .57f + .19f)};
        limb(root, elbow, .007f, .056f * q, 4, 0x8fffe6);
        limb(elbow, tip, .086f * q, .003f, 4, i ? 0x82ffeb : 0xffecb5);
    }
}

void showMarks(const Game *g) {
    if (!g->gait.updraft && !g->fight.healing && !g->fight.ward)
        return;
    float x = g->p.x, z = g->p.z;
    float y = surface(g->p.area, x, z) + g->y;
    if (g->fight.ward) {
        float t = 1 - g->fight.ward / 42.f, r = .38f + 1.78f * clamp(6 * t, 0, 1);
        float wave = .196f * sinf(t * 9);
        for (int i = 0; i < 18; i++) {
            float a = PI * (i / 9.f + t * .86f), b = a + PI * .084f;
            V left = {x + sinf(a) * r, y + .82f + wave, z + cosf(a) * r};
            V right = {x + sinf(b) * r, y + .82f + wave, z + cosf(b) * r};
            limb(left, right, .046f * (1 - t), .032f * (1 - t), 3, i % 3 ? 0x6cebe8 : 0xffecac);
        }
    }
    if (g->fight.healing) {
        float t = 1 - g->fight.healing / 38.f;
        for (int i = 0; i < 13; i++) {
            float a = 2.4f * i + 3.31f * t;
            float u = clamp(t * 1.44f - .071f * (i % 6), 0, 1);
            float k = sinf(PI * u), radius = .36f + .52f * k;
            if (k < .01f)
                continue;
            float cx = x + sinf(a) * radius, cz = z + cosf(a) * radius;
            float h = y + .15f + 1.93f * u, s = .096f * k;
            taper(cx, h - s, cz, 0, s * .68f, s, 4, 0x3bf8ad);
            taper(cx, h, cz, s * .68f, 0, s * 1.7f, 4, 0xffefaa);
        }
    }
    if (g->gait.updraft) {
        V root = {g->p.x, y + .122f, g->p.z};
        for (int s = -1; s <= 1; s += 2)
            feather(root, cosf(g->face), -sinf(g->face), 1 - g->gait.updraft / 27.f, s);
    }
}
