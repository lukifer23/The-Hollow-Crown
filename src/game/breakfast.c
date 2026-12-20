#include "conversations.h"
#include "memories.h"

const Chapter *tableChapter(const Save *p) {
    static const Chapter askPip = {1,
                                   {0, PIP, "Ask about the low note"},
                                   "Marn's soup ladle is missing its bowl. Somebody left a note "
                                   "that ends before the apology. Pip built the pipes at the bell.",
                                   "Find Pip in People. Hold L1 and press A for Stories, then R1 "
                                   "for Questions. Ask about the lowest note."};
    static const Chapter askMarn = {
        2,
        {0, INNKEEPER, "Ask about the ladle"},
        "Pip made a chime out of Marn's soup ladle without asking. What happened to the handle?",
        "Talk to Marn outside the Copper Kettle. Press R1 for Questions. Let Pip do the "
        "explaining."};
    static const Chapter smith = {3,
                                  {0, SMITH, "Ask Talla to help"},
                                  "The bowl is ringing out over the village. Marn has the handle. "
                                  "A smith could make a new bowl without spoiling the music.",
                                  "Find Talla in People. Hold L1, press A, then R1 for Questions. "
                                  "You can ask even when the forge is open."};
    static const Chapter bowl = {
        4,
        {0, INNKEEPER, "Take the bowl to Marn"},
        "Talla has made a new bowl for the ladle. Pip still has to finish that apology.",
        "At the Copper Kettle, speak with Marn outside. Press R1 and offer the new bowl."};
    static const Chapter jug = {5,
                                {0, DOOR, "Breakfast at the inn"},
                                "Marn has set four places for breakfast. Talla will bring Pip. "
                                "There is an empty stool for you.",
                                "Inside the Copper Kettle, turn right toward the blue jug. Press A "
                                "to choose a morning meal. You can wait there."};
    static const Chapter done = {0,
                                 {0, -1, "Breakfast at the Kettle"},
                                 "Pip finished the note. Marn has a ladle again, the bell has its "
                                 "chime and everyone got to eat at the same time.",
                                 "Join your friends again by the blue jug in the Copper Kettle."};
    int steps = tableSteps(p);
    if (p->breakfast)
        return &done;
    if (steps & 8)
        return &jug;
    if (steps & 4)
        return &bowl;
    if ((steps & 3) == 3)
        return &smith;
    return steps & 1 ? &askMarn : &askPip;
}

// An invitation sets aside four real seats. The guests are reconstructed at
// the table only during this conversation. Leaving it keeps the aisle and
// the ordinary village schedule clear. The player never saves on a stool.
static void leaveTable(Game *g) {
    g->stories.mode = 0;
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
}
static void say(Game *g, int who, const char *s) {
    g->dialog = who;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", s);
}

void pullUpChair(Game *g) {
    if (g->p.area != INN || !invitedInside(&g->p))
        return;
    g->page = TALK;
    g->stories.mode = TABLE_INVITE;
    g->stories.course = 0;
    g->stories.returningGuest = g->p.breakfast != 0;
    g->stories.stamp = TABLE_DUCK;
    g->notice = 0;
    bool tomorrow = g->p.clock >= 120 * MINUTE_TICKS;
    say(g, BLUE_JUG,
        tomorrow ? "Wait here until seven tomorrow morning? Pip, Talla and Marn will join you for "
                   "breakfast."
        : g->p.clock < 60 * MINUTE_TICKS
            ? "Wait here until seven this morning? Pip, Talla and Marn will join you for breakfast."
            : "Breakfast is ready. Sit down with Pip, Talla and Marn?");
}

enum { APPEAL, ADMISSION, RESPONSE, STAMP, PRESENT, CHAIR, SEATED };
bool tableChoice(const Game *g) {
    return g->stories.mode == AT_TABLE && g->stories.course == STAMP;
}
static void apology(Game *g) {
    switch (g->stories.course) {
    case APPEAL:
        say(g, INNKEEPER,
            "Pip, I found your note. It said 'I'm'. Then a big wet hole in the paper. Would you "
            "like to finish?");
        break;
    case ADMISSION:
        say(g, PIP,
            "I'm sorry. I made the low chime out of your ladle. I wanted to hear the sound you "
            "make when you tap the pot to call us in.");
        break;
    case RESPONSE:
        say(g, INNKEEPER,
            "You could have asked. I might have said yes. I might have said, 'Use the one with the "
            "hole in it.'");
        break;
    case STAMP:
        say(g, SMITH, "Pick a mark for the handle. Pip, hold it steady.");
        break;
    case PRESENT:
        say(g, SMITH,
            g->stories.stamp == TABLE_DUCK
                ? "A duck, like Pip's first crooked nail. I kept that one on the anvil a week "
                  "before Pip asked for it back."
                : "An open door. Won't ever have to ask which side of it you belong on. Here's a "
                  "little one for your house, too.");
        break;
    case CHAIR:
        say(g, PIP,
            g->stories.stamp == TABLE_DUCK
                ? "I made you a little duck, too. Now Marn, give me the bowl. It's my turn to "
                  "serve. Sit down. Please?"
                : "Marn, I was thinking. If I do the washing up and Talla serves the bowls, you'd "
                  "get to sit down with us.");
        break;
    case SEATED:
        say(g, INNKEEPER,
            "Oh. I had a whole speech saved up for you. I think I'll just sit here till my tea "
            "goes cold.");
        break;
    }
}

// Further visits draw on things the guests have actually done together.
// No currency, experience, materials or second brass ornament.
static void again(Game *g) {
    int n = g->stories.course;
    Save outside = g->p;
    outside.area = FIELD;
    outside.x = sites[DOOR].x;
    outside.z = sites[DOOR].z;
    bool rain = weatherAt(&outside).rain > .24f;
    bool duck = g->p.breakfast == TABLE_DUCK;
    if (n == 0)
        say(g, INNKEEPER,
            rain ? "Wet through? There's a warm brick for your boots under the table. Talla "
                   "brought it in her apron."
            : duck
                ? "The children want to call the duck something. So far the popular choice is Soup."
                : "There's somebody knocking. Two taps and a scrape. Bet you a pear I know who "
                  "that is.");
    else if (n == 1)
        say(g, SMITH,
            rain ? "I've had an idea about that leak over the stove. Have we got a round piece of "
                   "brass anywhere?"
            : duck ? "Soup. Fine name. Easy to stamp on a very small duck."
                   : "That's Orrin. He's got both hands full again. I'll get the door.");
    else
        say(g, PIP,
            rain   ? "No. No we haven't. Here, put my bucket under it."
            : duck ? "If you call out 'Soup!' everyone comes running. You'd have to be ready to "
                     "feed them."
                   : "If it's pears, I know how to get the skins off in one long curl. I've been "
                     "practising.");
}

void tableInput(Game *g, unsigned h) {
    Save *p = &g->p;
    if (h & B) {
        leaveTable(g);
        return;
    }
    if (tableChoice(g) && (h & (LEFT | RIGHT | UP | DOWN))) {
        g->stories.stamp = g->stories.stamp == TABLE_DUCK ? TABLE_DOOR : TABLE_DUCK;
        return;
    }
    if (!(h & A))
        return;
    if (g->stories.mode == TABLE_INVITE) {
        int wait = 60 * MINUTE_TICKS - p->clock;
        if (p->clock >= 120 * MINUTE_TICKS)
            wait += DAY_TICKS;
        if (wait > 0)
            passTime(p, wait);
        g->stories.mode = AT_TABLE;
        g->sound = RUSTLE;
        g->save = 1;
    } else {
        if (tableChoice(g) && !p->breakfast) {
            // The stamp is permanent once confirmed. A tired player can
            // leave the closing exchange without losing the keepsake.
            p->breakfast = g->stories.stamp;
            gainExperience(p, 18);
            g->sound = CHIME;
            g->save = 1;
        }
        ++g->stories.course;
        if (g->stories.course >= (g->stories.returningGuest ? 3 : SEATED + 1)) {
            p->hp = 100;
            g->mana = g->energy = 100;
            g->save = 1;
            g->sound = CHIME;
            leaveTable(g);
            note(g, "Breakfast at the Kettle   /   Rested");
            return;
        }
    }
    if (g->stories.returningGuest)
        again(g);
    else
        apology(g);
}
