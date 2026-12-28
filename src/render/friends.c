#include "interface.h"
#include "animal.h"
#include "room.h"

bool visiting(const Game *g) {
    return g->page == KEEPSAKES || g->page == FIELD_GUIDE || g->page == NAMING ||
           (g->page == BOOK && g->bookTab == FRIENDS);
}
void portraitPet(Game *g) {
    int k = g->row;
    float t = g->poseTime * DT;
    eye = (V){.732f, 1.486f, -2.911f};
    pitch = .159f;
    yaw = 0;
    furnishings(g);
    if (k >= FIRST_LODGER) {
        petSitting(g, k - FIRST_LODGER);
        return;
    }
    if (k == PETS || (k == BELLWING && !adopted(&g->p, k)))
        return;
    float angle = PI - .371f + .19f * sinf(t * 1.712f);
    V v = {-.462f, 0, 0};
    contact(HOME, v.x, v.z, .611f, .439f, 144);
    if (k == HARE) {
        float h = g->respond ? fabsf(sinf(g->respond * .095f)) : 0;
        v.y = .025f;
        hare(v, angle, t, 1.62f, PI, h, showing(g, RABBIT_PLACE));
    } else {
        float call = g->respond ? .727f + .242f * sinf(t * 9) : .083f;
        v.y = .357f + .194f * call;
        v.y -= cinderGrown(&g->p) ? .16f : 0;
        drake(v, angle, t, cinderGrown(&g->p) ? .62f : .579f, .495f, call, showing(g, BELLWING_PLACE));
    }
    stats.actors++;
}
void partyMembers(Game *g) {
    float t = g->poseTime * DT;
    for (int k = 0; k < PETS; k++) {
        const Buddy *b = g->party.pet + k;
        float d = dist(b->x - eye.x, b->z - eye.z);
        // A full wing can pass through the eye even when the body is
        // outside the lens. Include its span in the first-person cut.
        float near = k == BELLWING && g->opt.firstPerson ? 2.43f * (cinderGrown(&g->p) ? 1.5f : 1) : cinderGrown(&g->p) ? 1.7f : 1.173f;
        if (!b->active || d < near || d > 32 || !inView(b->x, b->z, 1.32f))
            continue;
        float y = surface(g->p.area, b->x, b->z);
        if (k == HARE) {
            contact(g->p.area, b->x, b->z, .31, .379, 170);
            trailHare(b, g->p.area, y, t, showing(g, RABBIT_PLACE));
        } else {
            bool bell = g->p.area == FIELD && !following(&g->p, k);
            if (!bell)
                contact(g->p.area, b->x, b->z, .95f * cinderSize(&g->p), .76f * cinderSize(&g->p), 99);
            trailDrake(b, g->p.area, y, t, cinderSize(&g->p), bell, showing(g, BELLWING_PLACE));
            if (canLight(&g->p) && day < .62f) // Lesson three
                glowPool(g->p.area, b->x, b->z, 2.6f, (int)(150 * clamp((.62f - day) * 5, 0, 1)), 0xffcf7a);
        }
        stats.actors++;
    }
}

static void namePanel(Game *g) {
    rect(0, 0, 640, 480, INK, 139);
    panel(67, 43, 506, 396);
    label(-320, 62, 1, GOLD, "A name for %s", g->naming ? "Cinder" : "Reed");
    char name[7];
    nameText(g->nickname, name);
    for (int i = 0; i < 6; i++) {
        int x = 161 + 54 * i;
        rect(x, 115, 48, 44, i == (int)strlen(name) ? SELECTED : 0x22314a, 255);
        if (i < (int)strlen(name))
            label(-x - 24, 119, 1, CREAM, "%c", name[i]);
    }
    label(-320, 169, 0, MUTED, "An empty name restores the original.");
    for (int i = 0; i < 27; i++) {
        int x = 91 + (i % 9) * 51, y = 213 + (i / 9) * 48;
        bool hot = i == g->letter;
        rect(x, y, 47, 43, hot ? SELECTED : 0x22314a, 255);
        if (hot)
            rect(x, y, 47, 3, GOLD, 255);
        if (i == 26)
            icon(x + 9, y + 7, 29, I_CHECK, TEAL);
        else
            label(-x - 23, y + 8, 0, hot ? GOLD : CREAM, "%c", 'A' + i);
    }
    label(-320, 380, 0, CREAM, "A   Add     X   Erase     Y   Keep     B   Back");
}

static void lodgerPanel(const Game *g, int pet) {
    static const char *const names[ALL_PETS] = {"Stellum", "Claude", "Sasha", "Andarna"};
    static const char *const kinds[ALL_PETS] = {"Macaw", "Cat", "Dog", "Dragon"};
    static const char *const clues[ALL_PETS] = {"Somebody loud lives in your cottage. Follow the paw prints on the floor.",
                                                "Somebody flat lives in your cottage. Look for the warmest place.",
                                                "Somebody HUGE lives in your back yard. There's a door in the big room.",
                                                "On the Glass Coast, walk past Marram's kiln. Look for a blue flag on a sunny rock."};
    static const char *const about[ALL_PETS] = {"Loves nuts, dancing and the last word.",
                                                "Loves the brush, the sun and your chair.",
                                                "Loves dinner, the red ball and you.",
                                                "Knows three things worth knowing."};
    const Save *p = &g->p;
    bool known = metPet(p, pet);
    panel(24, 403, 257, 51);
    label(40, 416, 0, CREAM, "Up / Down    Pets & quilt");
    panel(288, 86, 328, 371);
    bool named = known || pet == ANDARNA_PET;
    label(-452, 100, 0, TEAL, "Up / Down    %s", named ? kinds[pet] : "Somebody new");
    static const char *const signs[HOUSE_PETS] = {"A blue feather", "A small brush", "A red ball"};
    label(-452, 133, 1, GOLD, "%s", named ? names[pet] : signs[pet]);
    if (!known && !petFindable(p, pet)) {
        paragraph(pet == ANDARNA_PET
                      ? "She's on the Glass Coast. Finish this story, then look here for the next step."
                      : "You'll need a cottage first. Check Friends once you've stepped inside.",
                  307, 185, 290, CREAM);
        paragraph(questTitle(leadFirst(p, friendStory(pet))), 307, 295, 290, GOLD);
        label(307, 359, 0, TEAL, "A   Follow this story");
        label(307, 406, 0, MUTED, "B   Close");
        return;
    }
    if (!known) {
        paragraph(clues[pet], 313, 197, 283, CREAM);
        label(313, 359, 0, TEAL, "A   Show me the way");
        label(313, 406, 0, MUTED, "B   Close");
        return;
    }
    int most = pet == ANDARNA_PET ? ALL_LESSONS : BEST_OF_FRIENDS, have = pet == ANDARNA_PET ? lessonsLearned(p) : petBond(p, pet);
    for (int i = 0; i < most; i++)
        icon(452 - 41 * most / 2 + 41 * i + 4, 174, 33, pet == ANDARNA_PET ? I_SUN : I_HEART, i < have ? pet == ANDARNA_PET ? GOLD : RUST : 0x475772);
    paragraph(about[pet], 306, 212, 294, CREAM);
    bool along = (pet == STELLUM_PET && p->pets & ON_SHOULDER) || (pet == SASHA_PET && p->pets & WALKIES);
    label(-451, 268, 0, TEAL, "%s", along ? "Traveling together" : pet == ANDARNA_PET ? "On the Glass Coast" : have == most ? "Best friends" : pet == SASHA_PET ? "In the back yard" : "In the big room");
    rect(304, 301, 297, 1, GOLD, 125);
    if (petFindable(p, pet))
        label(309, 314, 0, CREAM, "A   Show me the way");
    else
        label(309, 314, 0, MUTED, pet == STELLUM_PET ? "On your shoulder" : "Right beside you");
    label(309, 346, 0, CREAM, "X   Say hello");
    label(309, 413, 0, MUTED, "B   Close");
}

void friendPanel(Game *g) {
    if (g->page == NAMING) {
        namePanel(g);
        return;
    }
    int k = g->row;
    if (k == PETS) {
        quiltPreview(g);
        return;
    }
    if (k >= FIRST_LODGER) {
        lodgerPanel(g, k - FIRST_LODGER);
        return;
    }
    Save *p = &g->p;
    panel(24, 403, 257, 51);
    label(40, 416, 0, CREAM, "Up / Down    Pets & quilt");
    bool known = adopted(p, k);
    bool guard = k == BELLWING && watchesTown(p);
    int treat = k == HARE ? STARBLOOM : TROUT;
    int hearts = bond(p, k);
    char name[7];
    nameText(petName(p, k), name);
    panel(288, 86, 328, 371);
    label(-452, 100, 0, TEAL, "Up / Down    %s", k ? "Bellwing" : "Rabbit");
    label(-452, 133, 1, GOLD, "%s", known && *name ? name : k == HARE ? "Reed" : known ? "Cinder" : "A new friend");
    if (!known) {
        const char *clue = k == BELLWING ? "A tiny voice in the darkness. Where did the bell's echo go?"
                         : p->flags & FAVOR ? "From the fishing spot, walk west on the same bank. Look for a little bell with rabbit ears."
                         : p->herbs ? "Take a starbloom to Len in Hearthvale. Look for a green hat by the bridge."
                         : p->picked == 15 ? "Wait for dawn with Marn at the inn. Pick a blue starbloom for Len by the bridge."
                         : "Pick a blue starbloom in Hearthvale. Give it to Len, the shepherd, to hear about Reed.";
        paragraph(clue, 307, 187, 290, CREAM);
        label(307, 359, 0, TEAL, "A   Follow the story");
        label(313, 406, 0, MUTED, "B   Close");
        return;
    }
    for (int i = 0; i < 5; i++)
        icon(352 + 41 * i, 174, 33, I_HEART, i < hearts ? RUST : 0x475772);
    bool sleeping = p->area == HOME && placedAt(p, k == HARE ? HARE_BASKET : WING_NEST);
    const char *skill = k == HARE ? "Helps you catch your breath."
                        : guard   ? "Restores health near the bell."
                                  : "Speeds up mana recovery.";
    paragraph(hearts ? skill : "Give a treat to earn a heart.", 306, 212, 294, CREAM);
    if (g->notice)
        label(-451, 268, 0, GOLD, "%s", g->msg);
    else
        label(-451, 268, 0, TEAL, "%s",
              guard             ? "Keeping the village warm"
              : sleeping        ? (following(p, k) ? "Coming along outside" : "Resting at home")
              : following(p, k) ? "Traveling together"
                                : "Resting in Hearthvale");
    rect(304, 301, 297, 1, GOLD, 125);
    if (guard)
        label(309, 314, 0, MUTED, "Guards the bell");
    else
        label(309, 314, 0, CREAM, "A   %s",
              following(p, k) ? (sleeping ? "Stay home" : "Rest in town") : "Come with me");
    if (hearts >= 5)
        label(309, 346, 0, CREAM, "X   Play");
    else
        label(309, 346, 0, CREAM, "X   Give %s    %d", item(treat)->name, stock(p, treat));
    label(309, 378, 0, CREAM, "Y   Choose a nickname");
    if (k == BELLWING && p->hop & STOOD_TALL)
        label(452, 413, 0, CREAM, "R2   %s", cinderGrown(p) ? "Be little" : "Be big");
    label(309, 413, 0, MUTED, "B   Close");
}
