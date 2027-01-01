#include "interface.h"
#include "animal.h"
#include "room.h"
#include "friends.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#include "DFSight.h"
#include "DFCompanions.h"
#endif

bool visiting(const Game *g) {
    return g->page == KEEPSAKES || g->page == FIELD_GUIDE || g->page == NAMING ||
           (g->page == BOOK && g->bookTab == FRIENDS);
}
void portraitPet(Game *g) {
    int k = g->row;
    float t = renderPose(g) * DT;
    eye = (V){.732f, 1.486f, -2.911f};
    pitch = .159f;
#if defined(DF_IOS_PORT)
    if (dfFriendPage(g)) dfFriendCamera(g);
#endif
    yaw = 0;
    furnishings(g);
    if (k >= FIRST_LODGER) {
        petSitting(g, k - FIRST_LODGER);
        return;
    }
    if (k == PETS || (k == BELLWING && !adopted(&g->p, k)))
        return;
    float angle = PI - .371f + .19f * sinf(t * 1.712f);
#if defined(DF_IOS_PORT)
    if (dfFriendPortrait(g)) angle-=g->spin;
#endif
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
    float t = renderPose(g) * DT;
    for (int k = 0; k < PETS; k++) {
        const Buddy *b = g->party.pet + k;
        float d = dist(b->x - eye.x, b->z - eye.z);
#if defined(__APPLE__)
        float size=k==BELLWING ? cinderSize(&g->p) : REED_SIZE;
        float span=k==BELLWING ? fmaxf(1.32f,2.76f*size) : 1.32f;
        if (!b->active || d>32 || !inView(b->x,b->z,span)) continue;
#else
        // A full wing can pass through the eye even when the body is
        // outside the lens. Include its span in the first-person cut.
        float near = k == BELLWING && g->opt.firstPerson ? 2.43f * (cinderGrown(&g->p) ? 1.5f : 1) : cinderGrown(&g->p) ? 1.7f : 1.173f;
        if (!b->active || d < near || d > 32 || !inView(b->x, b->z, 1.32f))
            continue;
#endif
        float y = renderedFloor(g->p.area, b->x, b->z);
        if (k == HARE) {
            contact(g->p.area, b->x, b->z, .31, .379, 170);
#if defined(__APPLE__)
            DFSight sight=dfFriendBegin();
#endif
            trailHare(b, g->p.area, y, t, showing(g, RABBIT_PLACE));
#if defined(__APPLE__)
            dfFriendEnd(sight,g,(V){b->x,y+.38f*size,b->z},.35f*size,0);
#endif
        } else {
            bool bell = g->p.area == FIELD && !following(&g->p, k);
            if (!bell)
                contact(g->p.area, b->x, b->z, .95f * cinderSize(&g->p), .76f * cinderSize(&g->p), 99);
#if defined(__APPLE__)
            DFSight sight=dfFriendBegin();
#endif
            trailDrake(b, g->p.area, y, t, cinderSize(&g->p), bell, showing(g, BELLWING_PLACE));
#if defined(__APPLE__)
            dfFriendEnd(sight,g,transform(drakeSaddle(),(V){0,.84f,0}),.75f*size,size);
            if (canLight(&g->p) && day < .62f)
                dfLanternGlow(clamp((.62f-day)*5,0,1),t);
#endif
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

static const char *cue(unsigned key) {
    return key == UP ? "Up" : key == LEFT ? "Left" : key == RIGHT ? "Right" : "Down";
}

static void notesPanel(const Game *g) {
    FriendNote n = friendNote(&g->p, g->row);
    int k = trickOnPage(g), next = nextOnPage(g);
    rect(304, 175, 297, 1, GOLD, 125);
    if (k >= 0) {
        const Trick *t = petTricks + k;
        label(-452, 185, 0, TEAL, "%s", t->name);
        // Keep learned trick directions together as a single readable sequence.
        char sequence[96];
        snprintf(sequence,sizeof sequence,"%s   %s   %s",cue(t->signal[0]),cue(t->signal[1]),cue(t->signal[2]));
        if (TOUCH_UI) drawText(-452,220,0,GOLD,sequence,294);
        else label(-452,220,0,GOLD,"%s",sequence);
        paragraph(t->done, 306, 260, 294, CREAM);
    } else {
        label(-452, 185, 0, TEAL, "%s", n.title);
        int y = paragraph(n.memory, 306, 223, 294, CREAM);
        paragraph(n.next, 306, y + 13, 294, GOLD);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfPetNotes(g,k,next);
        return;
    }
#endif
    rect(304, 397, 297, 1, GOLD, 125);
    label(307, 411, 0, MUTED, "B   Back");
    if (next >= 0)
        label(422, 411, 0, CREAM, "%s", k < 0 ? "X   Show a trick" : k == next ? "X   Again" : "X   Next trick");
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
    bool named = known || pet == ANDARNA_PET;
    static const char *const signs[HOUSE_PETS] = {"A blue feather", "A small brush", "A red ball"};
#if defined(__APPLE__)
    if (TOUCH_UI)
        dfFriendTitle(named ? names[pet] : signs[pet],named ? kinds[pet] : "Somebody new");
    else
#endif
    {
        panel(288, 86, 328, 371);
        label(-452, 100, 0, TEAL, "Up / Down    %s", named ? kinds[pet] : "Somebody new");
        label(-452, 133, 1, GOLD, "%s", named ? names[pet] : signs[pet]);
    }
    if (!known && !petFindable(p, pet)) {
        paragraph(pet == ANDARNA_PET
                      ? "She's on the Glass Coast. Finish this story, then look here for the next step."
                      : "You'll need a cottage first. Check Friends once you've stepped inside.",
                  307, 185, 290, CREAM);
        paragraph(questTitle(leadFirst(p, friendStory(pet))), 307, 295, 290, GOLD);
#if defined(__APPLE__)
        if (TOUCH_UI) return dfFriendLead(g,"Follow this story");
#endif
        label(307, 359, 0, TEAL, "A   Follow this story");
        label(307, 406, 0, MUTED, "B   Close");
        return;
    }
    if (!known) {
        paragraph(clues[pet], 313, 197, 283, CREAM);
#if defined(__APPLE__)
        if (TOUCH_UI) return dfFriendLead(g,"Show me the way");
#endif
        label(313, 359, 0, TEAL, "A   Show me the way");
        label(313, 406, 0, MUTED, "B   Close");
        return;
    }
    if (g->hint) {
        notesPanel(g);
        return;
    }
    int most = pet == ANDARNA_PET ? ALL_LESSONS : BEST_OF_FRIENDS, have = pet == ANDARNA_PET ? lessonsLearned(p) : petBond(p, pet);
    for (int i = 0; i < most; i++)
        icon(452 - 41 * most / 2 + 41 * i + 4, 174, 33, pet == ANDARNA_PET ? I_SUN : I_HEART, i < have ? pet == ANDARNA_PET ? GOLD : RUST : 0x475772);
    paragraph(about[pet], 306, 212, 294, CREAM);
    bool along = (pet == STELLUM_PET && p->pets & ON_SHOULDER) || (pet == SASHA_PET && p->pets & WALKIES);
    bool mounted = pet == STELLUM_PET && along && p->riding;
    label(-451, 268, 0, TEAL, "%s", mounted ? "Back when you get off" : along ? "Traveling together" :
          pet == ANDARNA_PET ? "On the Glass Coast" : pet == SASHA_PET ? "In the back yard" : "In the big room");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!petFindable(p,pet)) drawText(309,305,0,MUTED,mounted ? "Riding Rowan" :
                                          pet==STELLUM_PET ? "On your shoulder" : "Right beside you",290);
        dfLodgerCommands(g,pet);
        return;
    }
#endif
    rect(304, 301, 297, 1, GOLD, 125);
    if (petFindable(p, pet))
        label(309, 314, 0, CREAM, "A   Show me the way");
    else
        label(309, 314, 0, MUTED, mounted ? "Riding Rowan" : pet == STELLUM_PET ? "On your shoulder" : "Right beside you");
    label(309, 346, 0, CREAM, "X   Say hello");
    label(309, 413, 0, MUTED, "B   Close");
}

void friendPanel(Game *g) {
    if (g->page == NAMING) {
#if defined(__APPLE__)
        if (TOUCH_UI) return dfNamePanel(g);
#endif
        namePanel(g);
        return;
    }
    int k = g->row;
#if defined(__APPLE__)
    if (TOUCH_UI) dfFriendPages(g);
#endif
    if (k == PETS) {
        quiltPreview(g);
        return;
    }
    if (!TOUCH_UI) {
        bool notes = friendKnown(&g->p, k);
        panel(24, 403, 257, 51);
        const char *caption = notes ? (g->hint ? "Start  Back" : "Start  Notes") : "Up / Down";
        label(-152, 416, 0, CREAM, "%s%s", caption, g->p.braid ? "   L2 Finders" : notes ? "" : "    Pets & quilt");
    }
    if (k >= FIRST_LODGER) {
        lodgerPanel(g, k - FIRST_LODGER);
        return;
    }
    Save *p = &g->p;
    bool known = adopted(p, k);
    bool guard = k == BELLWING && watchesTown(p);
    int treat = k == HARE ? STARBLOOM : TROUT;
    int hearts = bond(p, k);
    char name[7];
    nameText(petName(p, k), name);
    const char *who = known && *name ? name : k == HARE ? "Reed" : known ? "Cinder" : "A new friend";
#if defined(__APPLE__)
    if (TOUCH_UI) dfFriendTitle(who,k ? "Bellwing" : "Rabbit");
    else
#endif
    {
        panel(288, 86, 328, 371);
        label(-452, 100, 0, TEAL, "Up / Down    %s", k ? "Bellwing" : "Rabbit");
        label(-452, 133, 1, GOLD, "%s", who);
    }
    if (!known) {
        const char *clue = k == BELLWING ? "A tiny voice in the darkness. Where did the bell's echo go?"
                         : p->flags & FAVOR ? "From the fishing spot, walk west on the same bank. Look for a little bell with rabbit ears."
                         : p->herbs ? lenWithBloom(g)
                         : p->picked == 15 ? "Wait for dawn with Marn at the inn. Pick a blue starbloom for Len, the shepherd."
                         : "Pick a blue starbloom in Hearthvale. Give it to Len, the shepherd, to hear about Reed.";
        paragraph(clue, 307, 187, 290, CREAM);
#if defined(__APPLE__)
        if (TOUCH_UI) return dfFriendLead(g,"Follow the story");
#endif
        label(307, 359, 0, TEAL, "A   Follow the story");
        label(313, 406, 0, MUTED, "B   Close");
        return;
    }
    if (g->hint) {
        notesPanel(g);
        return;
    }
    for (int i = 0; i < 5; i++)
        icon(352 + 41 * i, 174, 33, I_HEART, i < hearts ? RUST : 0x475772);
    const char *first = beforeTreat(p, k);
    bool home = p->flags & DEED;
    paragraph(friendDetail(p, k), 306, 212, 294, CREAM);
    label(-451, 268, 0, g->notice ? GOLD : TEAL, "%s", g->notice ? g->msg : friendWhere(p, k));
#if defined(__APPLE__)
    if (TOUCH_UI) return dfPetCommands(g,first);
#endif
    rect(304, 301, 297, 1, GOLD, 125);
    if (guard)
        label(309, 314, 0, MUTED, "Guards the bell");
    else
        label(309, 314, 0, CREAM, "A   %s",
              !following(p, k) ? "Come with me" : home ? "Rest at home" : k == HARE ? "Rest at the burrow" : "Rest by the bell");
    if (first)
        label(309, 346, 0, MUTED, "%s", first);
    else if (hearts >= 5)
        label(309, 346, 0, CREAM, "X   Play");
    else if (!stock(p, treat))
        label(309, 346, 0, CREAM, "X   Where to find %s", k == HARE ? "blooms" : "trout");
    else
        label(309, 346, 0, CREAM, "X   Give %s    %d", item(treat)->name, stock(p, treat));
    label(309, 378, 0, CREAM, "Y   Choose a nickname");
    if (k == BELLWING && p->hop & STOOD_TALL)
        label(452, 413, 0, CREAM, "R2   %s", cinderGrown(p) ? "Be little" : "Be big");
    label(309, 413, 0, MUTED, "B   Close");
}
