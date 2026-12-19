#include "interface.h"
#include "rig.h"

// The bell tower roof. A low parapet leaves the weapon silhouette against
// the mountains, with a brass footwork circle below it.
static void roof(float t) {
    taper(0, -.25, 0, 4.75, 4.82, .229, 24, 0x625963);
    taper(0, -.03, 0, 2.88, 2.88, .021, 24, 0xdca455);
    taper(0, -.011, 0, 2.8, 2.8, .012, 24, 0x594758);
    taper(0, .001, 0, .742, .742, .012, 16, 0x3e3546);
    for (int i = 0; i < 24; i++) {
        float a = i * 2 * PI / 24;
        float x = 4.19f * sinf(a), z = 4.19f * cosf(a);
        if (z < -1.4f)
            continue;
        float b = a + 2 * PI / 24;
        limb((V){x, .594, z}, (V){4.19f * sinf(b), .594f, 4.19f * cosf(b)}, .09, .09, 5, 0x615568);
        taper(x, 0, z, .179, .123, .68, 6, 0x56485b);
        taper(x, .68, z, .153, .094, .11, 6, 0xc4894a);
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 3.51f, z = 1.98f;
        taper(x, 0, z, .144, .056, 3.77, 6, 0x3b344a);
        taper(x, 3.6, z, .145, 0, .426, 6, 0xffc86d);
        limb((V){x - s * .096f, 3.32, z}, (V){x + s * 1.072f, 3.32, z}, .06, .059, 5, 0xd29a52);
        Color flags[] = {0xaf3941, 0x6e2a3a, 0xe3bc71, 0x853342};
        for (int i = 0; i < 7; i++) {
            float a = .064f * sinf(t * 1.332f + .76f * i) * i;
            float b = .064f * sinf(t * 1.332f + .76f * (i + 1)) * (i + 1);
            float y = 3.33f - i * .31f;
            V l = {x + s * .167f, y, z + a}, r = {x + s * .95f, y, z + a};
            V ll = {l.x, y - .31f, z + b}, rr = {r.x, y - .31f, z + b};
            if (i == 6)
                tri(l, r, (V){x + s * .597f, y - .53f, z + b}, flags[2]);
            else
                quad(l, r, rr, ll, flags[i == 1 || i == 5 ? 2 : i < 3 ? 1 : 0]);
        }
    }
}

void demonstration(const Game *g) {
    yaw = 0;
    day = 1;
    pitch = .073f;
    eye = (V){0, 1.649f, -4.55f};
    if (g->lesson.form == SUNFALL) {
        eye.z = -5.247f;
        eye.y = 1.969f;
    }
    roof(g->poseTime * DT);
    Game actor = *g;
    int f = g->lesson.form, age = g->lesson.time / 3;
    bool parry = f == FORMS;
    if (parry)
        f = SWEEP_OUT;
    int id = f == KINDLE ? STAFF : f == DRAW_BOW ? BOW : SWORD;
    actor.p.weapon = id;
    actor.p.riding = 0;
    actor.p.yaw = PI - 1.02f + g->spin;
    actor.walk = actor.stride = actor.y = actor.vy = 0;
    actor.dodge = 0;
    actor.gait = (Locomotion){0};
    actor.shield = parry;
    actor.attackId = id;
    actor.fight.action.form = f;
    actor.attack = parry ? 0 : (int)fmaxf(0, forms[f].duration - age);
    traveler(&actor, (V){0, .025, 0}, actor.p.yaw);
    if (id != SWORD && age >= forms[f].contact) {
        const Weapon *w = weapon(id);
        float flight = (age - forms[f].contact) * (id == BOW ? 32.f : 21.f) * DT;
        float range = w->release + flight;
        float dx = sinf(actor.p.yaw), dz = cosf(actor.p.yaw);
        if (range <= w->reach && dz * range > eye.z + 1)
            projectile(.025f,
                       &(Missile){.x = dx * range,
                                  .z = dz * range,
                                  .dx = dx,
                                  .dz = dz,
                                  .weapon = id,
                                  .owner = -1,
                                  .left = w->reach - range,
                                  .rise = (w->height - 1.23f) * clamp(1 - flight / 3, 0, 1)});
    }
    stats.actors = 1;
}

void lessonPanel(const Game *g) {
    static const char *const prompt[] = {
        "Equip Sunsteel. Press X to sweep across your path.",
        "Press X again as the first swing ends, or hold X.",
        "Chain three swings to stun a small foe.",
        "Time L1 just before a hit. Then tap X to counter.",
        "Face your target. Press R2 or use X with the bow.",
        "Use R1 or press X with the staff. Mana refills over time.",
        "Hold L1 to guard. Watch your stamina."};
    int f = g->lesson.form;
    const char *name = f == FORMS ? "Guard" : forms[f].name;
    panel(16, 14, 608, 53);
    label(38, 28, 0, MUTED, "<   Move   %d / %d   >", f + 1, FORMS + 1);
    label(-325, 23, 1, GOLD, "%s", name);
    label(460, 28, 0, TEAL, "L1 / R1   Turn");
    panel(16, 389, 608, 77);
    label(-320, 398, 0, CREAM, "%s", prompt[f]);
    label(-320, 430, 0, GOLD, "A   Replay         Y   %s         B   Back",
          g->lesson.slow ? "Normal speed" : "Slow motion");
    if (f < FORMS) {
        int t = 3 * forms[f].duration;
        int now = g->lesson.time < t ? g->lesson.time : t;
        rect(33, 382, 574, 5, INK, 233);
        rect(33 + 574 * forms[f].contact / forms[f].duration, 382,
             574 * (1 + forms[f].through - forms[f].contact) / forms[f].duration, 5, TEAL, 255);
        rect(33 + 574 * now / t, 379, 4, 11, GOLD, 255);
    }
}

void armory(Game *g) {
    const Save *p = &g->p;
    const Weapon *w = gear + g->row;
    int power = damage(g, w->id), difference = power - damage(g, p->weapon);
    bool ready = w->id == p->weapon, forged = improved(p, w->id);
    panel(265, 21, 354, 88);
    label(-442, 31, 1, GOLD, "<     Pack     >");
    icon(291, 71, 22, I_CROWN, GOLD);
    label(319, 70, 0, CREAM, "Lv %d    %d XP", p->xp / 50 + 1, p->xp);
    icon(473, 71, 22, I_COIN, GOLD);
    label(503, 70, 0, CREAM, "%d", p->gold);
    panel(265, 118, 354, 299);
    for (int i = 0; i < COUNT(gear); i++) {
        int y = 130 + i * 42, id = gear[i].id;
        if (g->row == i)
            rect(277, y, 330, 38, SELECTED, 255);
        icon(286, y + 5, 27, i, GOLD);
        label(324, y + 7, 0, CREAM, "%s%s", gear[i].name, improved(p, id) ? " +" : "");
        if (id == p->weapon) {
            icon(503, y + 7, 24, I_CHECK, TEAL);
            label(531, y + 7, 0, TEAL, "Ready");
        }
    }
    rect(281, 266, 320, 1, GOLD, 133);
    label(285, 277, 0, CREAM, "%d damage", power);
    label(451, 277, 0, CREAM, "%.0f m reach", w->reach);
    if (ready)
        label(285, 308, 0, TEAL, "%s", forged ? "Talla's upgrade" : "Equipped");
    else
        label(285, 308, 0, difference >= 0 ? TEAL : RUST, "%+d damage per hit", difference);
    const char *tips[] = {"Hold X for three strikes. Guard just before a hit to counter.",
                          forged ? "R2 shoots an arrow. Lighter limbs draw faster."
                                 : "R2 shoots an arrow even with a different weapon ready.",
                          forged ? "R1 casts for 15 mana. Wait to recharge."
                                 : "R1 casts for 20 mana. Wait to recharge."};
    paragraph(tips[g->row], 285, 346, 309, MUTED);
    rect(18, 428, 604, 38, INK, 242);
    label(-320, 435, 0, CREAM, "A  Equip     X  Moves     Y  Supplies     B  Close");
}
