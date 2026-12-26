#include "conversations.h"
#include "memories.h"

// Keep the facing pages useful after the rescue. A player can still ask
// for the other two notes, listen at the hatch and compare the last pair.
const CaseNote cupNotes[CUP_NOTES] = {
    {COLD_CUP, "A pencil", "By the loft in Saltwake. Look just east of the tea stools.",
     "A pencil under Maud's cup and a strip of paper. Short lines up one side. SAVE THE TOP. Kit's "
     "writing."},
    {KIT, "Kit", "Kit rakes salt and flies the big fish. At midday try the lantern loft.",
     "'Mum takes cake to the fish before the noon horn. A second slice means she's working through "
     "dinner.'"},
    {WEIGHT_BOOK, "Two numbers", "Tide court, on the east side. Maud keeps the scales there.",
     "Last load in Maud's hand. Oak, down sixteen. Return nine. Those are the weights for the big "
     "lift."},
    {BESS, "Bess", "Look for the lamp maker. The loft is west of the two copper chimneys.",
     "'Dad marked my height on the loft door every birthday. Kit took it off to cut it down. We'd "
     "words.'"},
    {KITE_CRUMB, "Two slices", "Look under Saltwake's flying fish. Somebody's left a tin.",
     "Cake crumbs in both halves of the tin. A little flag for noon. It never went up. She'd taken "
     "work home."},
    {SALT_HATCH, "Copper pipe",
     "Walk round to the back of the drying house. Look for the blue hatch.",
     "A voice in the pipe. 'All right down here! Stuck!' Nine knocks, a pause, then sixteen. A "
     "heavy chain rattles."},
};
int cupMatch(int a, int b) {
    if (a > b)
        return cupMatch(b, a);
    if (a == KIT_SAID && b == KITE_SALT)
        return TWO_CAKES;
    if (a == CUP_RIM && b == BESS_SAID)
        return OLD_OAK;
    return a == LEDGER_CHALK && b == COPPER_TAP ? LIFT_BELL : 0;
}
static bool written(unsigned k, int note) {
    return (k & (CASE_NOTE << note)) != 0;
}
bool thirdOpen(const Save *p) {
    return p->lamps == LAMPS_KEPT;
}
bool validCup(const Save *p) {
    unsigned k = p->thirdCup;
    if (p->area == WEIGH_HOUSE && !(k & WEIGHED_IN))
        return false;
    if (!k)
        return true;
    if (!thirdOpen(p) || !(k & CASE_BEGUN) || k & ~CUP_MASK)
        return false;
    if ((k & TWO_CAKES) && (!written(k, KIT_SAID) || !written(k, KITE_SALT)))
        return false;
    if ((k & OLD_OAK) && (!written(k, CUP_RIM) || !written(k, BESS_SAID)))
        return false;
    if ((k & LIFT_BELL) && (!written(k, LEDGER_CHALK) || !written(k, COPPER_TAP)))
        return false;
    if (((k & FOUND_HOIST) && cupLinks(k) < 2) ||
        ((k & WEIGHED_IN) && (!(k & FOUND_HOIST) || !written(k, COPPER_TAP))) ||
        ((k & BOTH_THREADS) && !(k & WEIGHED_IN)) ||
        ((k & (LOWER_PIN | LOAD_MASK)) && (k & BOTH_THREADS) != BOTH_THREADS))
        return false;
    if (((k & MAUD_SAFE) && (!(k & LOWER_PIN) || !cupReady(k))) ||
        ((k & MAUD_SAID) && !(k & MAUD_SAFE)) ||
        ((k & TEA_TOGETHER) && (!(k & MAUD_SAID) || !written(k, CUP_RIM))) ||
        ((k & DOOR_HUNG) && !(k & TEA_TOGETHER)))
        return false;
    return !(k & (OLD_ABOVE | DAYS_DONE | BESS_THANKS | KIT_THANKS)) || (k & DOOR_HUNG);
}
enum ChapterIndex {
    MISSED,
    GET_KIT,
    GET_BESS,
    GET_FISH,
    GET_BOOK,
    GET_PIPE,
    PUT_TOGETHER,
    GO_DOWN,
    RED_END,
    BLUE_END,
    LIFT,
    GREET,
    MEET,
    HANG,
    ENOUGH
};
static const Chapter leaf[] = {
    [MISSED] =
        {1,
         {0, COLD_CUP, "The empty tea stool"},
         "There's always a cup for Kit's mum at the lantern loft. Maud didn't turn up. Bess and "
         "Kit aren't speaking.",
         "Help Brass light the salt steps first. Find the third cup east of the loft in Saltwake."},
    [GET_KIT] = {1,
                 {0, KIT, "Ask Kit about Maud"},
                 "I found a pencil under Maud's cup. Kit might know where she went.",
                 "Kit visits the flying fish in the morning. Try the loft at tea. Or press Y on "
                 "this page to choose a clue."},
    [GET_BESS] = {1,
                  {0, BESS, "The lamp maker"},
                  "Bess has taken the long way round the pans all week. What happened at the loft?",
                  "The lamp maker works at the loft and the tide court. Try the bank by the Stitch "
                  "in the evening."},
    [GET_FISH] = {1,
                  {0, KITE_CRUMB, "Up with the fish"},
                  "Maud takes a piece of cake to the big fish every day. Did she make it there?",
                  "There's a tin just west of the flying fish at Saltwake. Look on the ground."},
    [GET_BOOK] =
        {1,
         {0, WEIGHT_BOOK, "Read the weighing book"},
         "If Maud had another job on, she would have written it down. She keeps a book of weights.",
         "East side of the tide court. Press Y on this page to compare notes whenever you like."},
    [GET_PIPE] = {1,
                  {0, SALT_HATCH, "Copper speaking pipe"},
                  "There's a sound coming up the pipe at the back of the drying house.",
                  "At the blue hatch south of the chimneys. Compare notes with Y on this page."},
    [PUT_TOGETHER] =
        {1,
         {0, COLD_CUP, "Y   Open the casebook"},
         "Who took the door? Where did Maud go after the kite? Two pairs of notes should be "
         "enough.",
         "Press Y here. Pick two notes with A. Find two pairs and use X to say where she went."},
    [GO_DOWN] = {1,
                 {0, SALT_HATCH, "The blue hatch"},
                 "Maud's in the weigh house under the pans. The lift's stuck. She has air, cake "
                 "and ten days' worth of tea.",
                 "The little blue hatch below the two chimneys, round the back of the drying "
                 "house. Go in and look for the ropes."},
    [RED_END] =
        {1,
         {0, SCALE_LEFT, "The left rope"},
         "Two ropes have come loose. Find a handle for each before we try to lift Maud out.",
         "Walk to the left winch with the round handle. Hook it on. You can go back out at any "
         "time."},
    [BLUE_END] =
        {1,
         {0, SCALE_RIGHT, "The right rope"},
         "We're missing the right handle. It's got a square hole.",
         "By the winch on the right as you come in. There's a bell tied on with a bit of string."},
    [LIFT] = {1,
              {0, SCALE_DRUM, "Balance the lift"},
              "The load needs to stop twice. First by the safety pin. Then level with the floor.",
              "Wind the ropes at the middle wheel. Press Y at the wheel for a hand. A wrong turn "
              "just goes round again."},
    [GREET] = {1,
               {0, MAUD, "Ask Maud"},
               "She's out. She went straight back to work. Why was there a door in the lift?",
               "Look in the weigh house. Maud walks from the table to the ropes and back."},
    [MEET] =
        {1,
         {0, COLD_CUP, "Tea for three"},
         "Kit wants to keep the marks on the door. Bess doesn't know. It's time we all had a word "
         "at the loft.",
         "Find the cup by the lantern loft. You can wait there until both friends are at tea."},
    [HANG] = {1,
              {0, LONG_DOOR, "The tallest mark"},
              "They're speaking again. Bess wants to find a home for the door. She'd like me to "
              "come too.",
              "The door's leaning against the far wall on the left in the weigh house. Come in "
              "under the pans."},
    [ENOUGH] = {0,
                {0, -1, "Everybody's day"},
                "A mark for every birthday. Even the one at the very top. They've set a place for "
                "me in the weigh house.",
                "Come back to the table under the drying house at Saltwake. There are three "
                "birthdays to keep."}};
const Chapter *thirdChapter(const Save *p) {
    unsigned k = p->thirdCup;
    int i = k & DOOR_HUNG            ? ENOUGH
            : k & TEA_TOGETHER       ? HANG
            : k & MAUD_SAID          ? MEET
            : k & MAUD_SAFE          ? GREET
            : k & WEIGHED_IN         ? !(k & LEFT_THREAD)    ? RED_END
                                       : !(k & RIGHT_THREAD) ? BLUE_END
                                                             : LIFT
            : k & FOUND_HOIST        ? GO_DOWN
            : cupLinks(k) >= 2       ? PUT_TOGETHER
            : !written(k, CUP_RIM)   ? MISSED
            : !written(k, KIT_SAID)  ? GET_KIT
            : !written(k, BESS_SAID) ? GET_BESS
            : !written(k, KITE_SALT) ? GET_FISH
            : __builtin_popcount(k / CASE_NOTE & CASE_NOTES) >= 4 && written(k, LEDGER_CHALK) &&
                    written(k, COPPER_TAP)
                ? PUT_TOGETHER
            : !written(k, LEDGER_CHALK) ? GET_BOOK
                                        : GET_PIPE;
    return &leaf[i];
}
const Task *thirdTask(const Save *p, int q) {
    if (q != Q_THIRD || !thirdOpen(p) || completed(p, q))
        return NULL;
    const Task *t = &thirdChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}
const char *thirdHint(const Save *p, int q) {
    return q == Q_THIRD && thirdOpen(p) ? thirdChapter(p)->hint : NULL;
}
static void begin(Game *g) {
    if (!g->p.thirdCup) {
        g->p.thirdCup = CASE_BEGUN;
        leadQuest(g, Q_THIRD);
        g->save = 1;
    }
}
static void keep(Game *g, int clue) {
    begin(g);
    if (!written(g->p.thirdCup, clue)) {
        g->p.thirdCup |= CASE_NOTE << clue;
        g->save = 1;
        g->sound = CHIME;
    }
}
const char *thirdAsk(Game *g, int site) {
    Save *p = &g->p;
    if ((site != KIT && site != BESS) || !thirdOpen(p) || (!p->thirdCup && p->tracked != Q_THIRD))
        return NULL;
    bool bess = site == BESS;
    unsigned k = p->thirdCup, thanks = bess ? BESS_THANKS : KIT_THANKS;
    int clue = bess ? BESS_SAID : KIT_SAID;
    if ((k & DOOR_HUNG) && !(k & thanks)) {
        p->thirdCup |= thanks;
        g->save = 1;
        return bess ? "Kit brought a pencil this morning. We did one mark for each of us. Kit "
                      "stood on a box. I didn't say anything."
                    : "Bess said to make the mark very straight. I had to. I'd been standing on "
                      "the cake tin and the lid was going in.";
    }
    if (written(k, clue))
        return NULL;
    keep(g, clue);
    if (k & MAUD_SAFE)
        return bess ? "It was the top mark I was worried about. Dad put me on his shoulders. Kit "
                      "had taken the door right off."
                    : "We found both slices of cake in Mum's apron. She takes two to the fish if "
                      "there's a job to do over dinner.";
    if (bess)
        return "Kit took the loft door off. To cut it down, Kit said. Dad marked my height on it "
               "every birthday. I wouldn't listen. Now Maud's gone too.";
    return "Mum missed her tea. She goes to the flying fish before the noon horn. Takes a slice of "
           "cake. Two if there's a job that'll keep her over dinner.";
}

void maudTick(Game *g, bool place) {
    Neighbor *m = &g->maud;
    if (place)
        *m = (Neighbor){0};
    if (!(g->p.thirdCup & MAUD_SAFE))
        return;
    routine(g, MAUD, m, place, -.44f);
    float x = g->p.x - m->at.x, z = g->p.z - m->at.z;
    bool close = x * x + z * z < 7 && !m->moving;
    float yaw = close ? atan2f(x, z) : m->heading;
    m->facing += clamp(atan2f(sinf(yaw - m->facing), cosf(yaw - m->facing)), -.08f, .08f);
}
bool thirdSite(const Save *p, int site) {
    if (site < COLD_CUP || site > BIRTH_TABLE || !thirdOpen(p))
        return false;
    if (site <= SALT_HATCH)
        return true;
    unsigned k = p->thirdCup;
    if (!(k & WEIGHED_IN))
        return false;
    switch (site) {
    case SCALE_LEFT:
    case SCALE_RIGHT:
    case SCALE_DRUM:
        return !(k & MAUD_SAFE);
    case MAUD:
        return (k & MAUD_SAFE) != 0;
    case LONG_DOOR:
        return (k & TEA_TOGETHER) != 0;
    case BIRTH_TABLE:
        return (k & DOOR_HUNG) != 0;
    default:
        return site == SCALE_OUT;
    }
}
enum CupLine { NO_PAIR = -1, DIRECTIONS = 1, ANOTHER_PAIR, THE_HATCH, READ_MORE };
static void openAt(Game *g, int mode) {
    g->file = (FileView){.kind = SALT_FILE, .first = -1};
    g->page = CASE_PAGE;
    g->notice = 0;
    fileTurn(g, mode);
}
void cupFile(Game *g, bool fromBook) {
    openAt(g, FILE_NOTES);
    g->file.fromBook = fromBook;
}
bool lookForHatch(const FileView *f) {
    return f->mode == FILE_SHOW && f->text == THE_HATCH;
}
static void show(Game *g, int text) {
    g->file.text = text;
    fileTurn(g, FILE_SHOW);
}
static void goThrough(Game *g, int area, float x, float z, float yaw) {
    enter(g, area, x, z);
    g->face = g->p.yaw = yaw;
    g->pitch = .12f;
    g->save = 1;
    g->page = PLAY;
    g->sound = RUSTLE;
}
const char *thirdVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!thirdSite(p, site))
        return NULL;
    unsigned k = p->thirdCup;
    switch (site) {
    case COLD_CUP:
        keep(g, CUP_RIM);
        if ((k & MAUD_SAID) && !(k & TEA_TOGETHER)) {
            openAt(g, FILE_MEET);
            return NULL;
        }
        if (!written(k, CUP_RIM))
            return "Kit's pencil. A strip of paper, one edge ruled with little lines. Maud's cup "
                   "is cold. There's salt in the bottom. Open this case with Y in the journal.";
        cupFile(g, false);
        return NULL;
    case KITE_CRUMB:
        keep(g, KITE_SALT);
        return "A noon flag rolled round a cake tin. A trail of crumbs leads out of both sides. "
               "Maud's name is scratched inside the lid.";
    case WEIGHT_BOOK:
        keep(g, LEDGER_CHALK);
        return "Oak. Down sixteen. Return nine. Signed and checked with a second tick. Maud's last "
               "load was too big for these scales.";
    case SALT_HATCH:
        keep(g, COPPER_TAP);
        if (!(k & FOUND_HOIST)) {
            if (!written(k, COPPER_TAP))
                return "Nine knocks, a gap, sixteen. 'Plenty of air! Can't get back up! The "
                       "weights, mind the weights!' Half the town's joined by these speaking "
                       "pipes.";
            cupFile(g, false);
            g->file.row = COPPER_TAP;
            return NULL;
        }
        p->thirdCup |= WEIGHED_IN;
        goThrough(g, WEIGH_HOUSE, -2.87f, -6.783f, .193f);
        if (!(k & WEIGHED_IN))
            openAt(g, FILE_START);
        return NULL;
    case SCALE_OUT:
        goThrough(g, FIELD, 71.58f, -608.53f, PI);
        return NULL;
    case SCALE_LEFT:
    case SCALE_RIGHT: {
        unsigned bit = site == SCALE_LEFT ? LEFT_THREAD : RIGHT_THREAD;
        if (!(k & bit)) {
            p->thirdCup |= bit;
            g->save = 1;
            g->sound = CHIME;
        }
        openAt(g, FILE_THREAD);
        g->file.row = site == SCALE_RIGHT;
        return NULL;
    }
    case SCALE_DRUM:
        if ((k & BOTH_THREADS) != BOTH_THREADS)
            return "A pair of empty sockets. 'Hook up the ropes at the sides,' calls Maud. 'I'll "
                   "manage the brake!'";
        openAt(g, FILE_PANS);
        return NULL;
    case MAUD:
        if (!(k & MAUD_SAID)) {
            p->thirdCup |= MAUD_SAID;
            g->save = 1;
            return "Kit wanted a NEW frame cut down to fit the old door. Bess thought we meant "
                   "her dad's marks. Will you get them talking again? Try my cup.";
        }
        if (!(k & DOOR_HUNG))
            return k & TEA_TOGETHER ? "They've got the door up against the far wall. Not much room "
                                      "to swing it. Mind my knees."
                                    : "They both go up for tea. One at each end. Wait by my stool "
                                      "at the lantern loft and you'll find them together.";
        if ((k & DAYS_DONE) == DAYS_DONE)
            return "I weighed my apron this morning. Four candles, eight crumbs and two whole "
                   "invitations in the pocket. You can come again, you know.";
        return !(k & BESS_DAY) ? "Bess used to climb a box to see her dad's pencil marks. I think "
                                 "she'd like to stand up there again."
               : !(k & KIT_DAY)
                   ? "For once Kit would like to get to the kite without me asking for something "
                     "on the way."
                   : "The nicest sound in the world? Somebody else doing the weighing.";
    case LONG_DOOR:
        if (!(k & DOOR_HUNG)) {
            openAt(g, FILE_MEASURE);
            return NULL;
        }
        return k & OLD_ABOVE ? "Above the pegs, the whole door lies on its side. Each little cut "
                               "is a hook for a birthday ribbon. The highest one has two."
                             : "The door swings in a frame all its own. Bess has pencilled MAUD "
                               "and KIT beside her name. Underneath there's space for one more.";
    case BIRTH_TABLE:
        openAt(g, FILE_TABLE);
        for (int i = 0; i < CELEBRANTS; i++)
            if (!(k & (BESS_DAY << i))) {
                g->file.row = i;
                break;
            }
        return NULL;
    default:
        return NULL;
    }
}

// The left rope moves both pans one notch. The right rope goes through
// a double block. Its second pan moves twice. The two ropes can reach
// every pair of positions. A hint describes one shortest forward step.
int hoistHint(unsigned k) {
    int a = panMark(k, 0) - panLoad(k, 0), b = panMark(k, 1) - panLoad(k, 1);
    int east = (b - a + 8) % 4, west = (a - east + 8) % 4;
    return west ? LEFT : east ? RIGHT : A;
}
static void weigh(Game *g, unsigned h) {
    if (!h)
        return;
    FileView *f = &g->file;
    unsigned *k = &g->p.thirdCup;
    unsigned old = *k;
    if (h & Y) {
        f->text = 1;
        g->sound = RUSTLE;
        return;
    }
    f->text = 0;
    if (h & X) {
        *k &= ~LOAD_MASK;
        if (*k & LOWER_PIN)
            *k |= 2 * LEFT_DRUM | 3 * RIGHT_DRUM;
    } else if (h & (LEFT | RIGHT)) {
        int left = (panLoad(old, 0) + 1) % 4, right = (panLoad(old, 1) + (h & LEFT ? 1 : 2)) % 4;
        *k = (*k & ~LOAD_MASK) | (left * LEFT_DRUM) | (right * RIGHT_DRUM);
    } else if (h & A) {
        if (!cupReady(old)) {
            f->text = 2;
            g->sound = WEIGHT;
            return;
        }
        if (old & LOWER_PIN) {
            *k |= MAUD_SAFE;
            maudTick(g, true);
            fileTurn(g, FILE_RETURN);
        } else
            *k |= LOWER_PIN;
    } else
        return;
    if (*k != old) {
        f->age = 0;
        g->save = 1;
        g->sound = h & A ? TRUE_NOTE : h & X ? RUSTLE : h & LEFT ? TONE_LOW : TONE_HIGH;
    }
}

const char *birthdayName(int n) {
    static const char *const names[] = {"Bess", "Kit", "Maud"};
    return names[n];
}
const char *birthdayPick(int n, int option) {
    static const char *const ideas[][3] = {
        {"A new pencil", "A tall box", "Wax for the wood"},
        {"Fly the fish", "Mend the cart", "A proper hat"},
        {"Count the sacks", "Polish the pans", "Take over the scales"}};
    return ideas[n][option];
}
int birthdayAnswer(int n) {
    static const int answer[] = {1, 0, 2};
    return answer[n];
}
// No day passes and nothing in the pack is spent. The box, the fish
// and the weights can all be tried again after the candles are lit.
// A short activity belongs to this visit. Only its result goes on disk.
int birthdayHint(const Game *g) {
    const FileView *f = &g->file;
    if (!f->point && (g->p.thirdCup & OLD_ABOVE))
        return f->row < 3 ? RIGHT : f->row > 3 ? LEFT : A;
    if (!f->point)
        return f->row < 3 ? UP : f->row > 3 ? DOWN : A;
    if (f->point == 1)
        return f->step >= 3 ? A : f->step == 1 ? RIGHT : LEFT;
    int shortBy = cargoWeight(f) - f->row;
    if (!shortBy)
        return A;
    if (shortBy < 0 || (shortBy < 5 && shortBy % 2))
        return X;
    return shortBy % 2 ? RIGHT : LEFT;
}
static void finishBirthday(Game *g) {
    FileView *f = &g->file;
    unsigned day = BESS_DAY << f->point;
    f->second = (g->p.thirdCup & day) != 0;
    if (!f->second) {
        g->p.thirdCup |= day;
        g->save = 1;
    }
    fileTurn(g, FILE_GIFT);
    g->sound = TRUE_NOTE;
}
static void helpOut(Game *g, unsigned h) {
    FileView *f = &g->file;
    if (!h)
        return;
    int help = birthdayHint(g);
    f->text = 0;
    if (h & Y) {
        f->text = 1;
        g->sound = RUSTLE;
    } else if (h & X) {
        f->row = 0;
        if (f->point == 1)
            f->step = 0;
        f->age = 0;
        g->sound = RUSTLE;
    } else if (h & A) {
        if (help != A) {
            g->sound = WEIGHT;
            f->text = 2;
        } else if (f->point == 2 && !f->step) {
            f->row = f->age = 0;
            ++f->step;
            g->sound = CHIME;
        } else
            finishBirthday(g);
    } else if (!f->point) {
        bool across = g->p.thirdCup & OLD_ABOVE;
        int change = across ? !!(h & RIGHT) - !!(h & LEFT) : !!(h & UP) - !!(h & DOWN);
        if (change && (unsigned)(f->row + change) <= 4) {
            f->row += change;
            f->age = 0;
            g->sound = change > 0 ? TONE_HIGH : TONE_LOW;
        }
    } else if (f->point == 1 && (h & (LEFT | RIGHT)) && f->step < 3) {
        if ((h & (LEFT | RIGHT)) == (unsigned)help) {
            ++f->step;
            f->age = 0;
            g->sound = CHIME;
        } else {
            g->sound = RUSTLE;
            f->text = 2;
        }
    } else if (f->point == 2 && (h & (LEFT | RIGHT))) {
        int amount = h & LEFT ? 2 : 5;
        if (f->row + amount <= cargoWeight(f)) {
            f->row += amount;
            f->age = 0;
            g->sound = amount == 2 ? TONE_HIGH : TONE_LOW;
        } else {
            g->sound = WEIGHT;
            f->text = 2;
        }
    }
}
static void dayOut(Game *g, int d, unsigned h) {
    FileView *f = &g->file;
    if (d) {
        f->row = (f->row + d + CELEBRANTS) % CELEBRANTS;
        f->text = 0;
        g->sound = RUSTLE;
    } else if (h & A) {
        if (f->mode == FILE_TABLE) {
            f->point = f->row;
            f->row = f->text = 0;
            fileTurn(g, FILE_DAY);
        } else if (f->row != birthdayAnswer(f->point)) {
            f->text = 1;
            g->sound = RUSTLE;
        } else {
            f->row = f->step = f->text = 0;
            fileTurn(g, FILE_HELP);
        }
    }
}
void cupInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit;
    unsigned *k = &g->p.thirdCup;
    int d = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    if (h & (B | SELECT)) {
        if ((h & B) && (f->mode == FILE_DAY || f->mode == FILE_HELP || f->mode == FILE_GIFT)) {
            f->row = f->point;
            f->text = 0;
            fileTurn(g, FILE_TABLE);
        } else if ((h & B) && (f->mode == FILE_PROOF || f->mode == FILE_SHOW ||
                               f->mode == FILE_WHERE || f->mode == FILE_LETTER))
            fileTurn(g, FILE_NOTES);
        else
            fileClose(g);
        return;
    }
    switch (f->mode) {
    case FILE_NOTES:
    case FILE_PAIR:
        if (h & Y)
            show(g, DIRECTIONS);
        else if (*k & DOOR_HUNG)
            fileTurn(g, FILE_LETTER);
        else if (*k & FOUND_HOIST)
            show(g, READ_MORE);
        else if (cupLinks(*k) < 2)
            show(g, ANOTHER_PAIR);
        else {
            f->row = f->text = 0;
            fileTurn(g, FILE_WHERE);
        }
        break;
    case FILE_WHERE:
        if (d) {
            f->row = (f->row + d + 3) % 3;
            f->text = 0;
            g->sound = RUSTLE;
        } else if (h & A) {
            if (f->row != 1) {
                f->text = 1;
                g->sound = WEIGHT;
            } else {
                *k |= FOUND_HOIST;
                g->save = 1;
                show(g, THE_HATCH);
                g->sound = CHIME;
            }
        }
        break;
    case FILE_SHOW:
    case FILE_PROOF:
    case FILE_LETTER:
        if (h & A) {
            if (lookForHatch(f)) {
                fileClose(g);
                g->page = PLAY;
                followSpot(g, SALT_HATCH);
            } else
                fileTurn(g, FILE_NOTES);
        }
        break;
    case FILE_THREAD:
    case FILE_START:
    case FILE_RETURN:
    case FILE_END:
        if (h & A)
            fileClose(g);
        break;
    case FILE_PANS:
        weigh(g, h);
        break;
    case FILE_MEET:
        if (h & A) {
            gatherForTea(g);
            g->page = CASE_PAGE;
            g->notice = 0;
            if (!coastalTea(g)) {
                fileClose(g);
                note(g, "Give them a little room");
                break;
            }
            if (!(*k & TEA_TOGETHER)) {
                *k |= TEA_TOGETHER;
                g->save = 1;
            }
            fileTurn(g, FILE_END);
        }
        break;
    case FILE_MEASURE:
        if (d) {
            f->row ^= 1;
            g->sound = RUSTLE;
        } else if ((h & A) && !(*k & DOOR_HUNG)) {
            *k |= DOOR_HUNG | (f->row ? OLD_ABOVE : 0);
            gainExperience(&g->p, 105);
            train(g, EXPLORING, 4);
            g->save = 1;
            fileTurn(g, FILE_END);
            g->sound = TRUE_NOTE;
        }
        break;
    case FILE_TABLE:
    case FILE_DAY:
        dayOut(g, d, h);
        break;
    case FILE_HELP:
        helpOut(g, h);
        break;
    case FILE_GIFT:
        if (h & A) {
            f->row = (f->point + 1) % CELEBRANTS;
            f->text = 0;
            fileTurn(g, FILE_TABLE);
        }
        break;
    default:
        break;
    }
}

const char *cupWords(const Game *g) {
    const FileView *f = &g->file;
    unsigned k = g->p.thirdCup;
    switch (f->mode) {
    case FILE_START:
        return "'Maud?' A voice comes up through the boards. 'Lovely of you to come. Would you "
               "mind getting me out of the lift? There's a loose rope each side.'";
    case FILE_SHOW:
        switch (f->text) {
        case NO_PAIR:
            return "Those two don't quite fit. Try a different note. The pencil's still good.";
        case ANOTHER_PAIR:
            return "Two pairs will do. Start with the cake tin and Kit, or the pencil and Bess. "
                   "Press A on a question mark to look for the note.";
        case THE_HATCH:
            return "Under the pans! The only lift big enough for a whole door is under the drying "
                   "house. There's a blue hatch round the back.";
        case READ_MORE:
            return thirdChapter(&g->p)->story;
        default:
            return "Maud took a load at noon. The lamp loft has a ladder. The court has little "
                   "scales. The drying house has a big lift. Match two pairs with A. Try your "
                   "answer with X.";
        }
    case FILE_PROOF:
        if (f->text == OLD_OAK)
            return "Each little line on Kit's paper matches a birthday. There's a note to save the "
                   "highest one. Why take such trouble over a door you mean to cut down?";
        if (f->text == TWO_CAKES)
            return "Two slices. Maud was back at work before the noon horn. She'd have taken a "
                   "heavy load below the pans. That's the only place with a lift.";
        return "The numbers in the pipe are the weights in the book, backwards. Someone's trapped "
               "at the bottom of the big lift under the pans.";
    case FILE_WHERE:
        return f->text ? "A ladder at the loft. Little scales at the court. Where would you take a "
                         "whole door?"
                       : "Which way would Maud take a heavy load at noon?";
    case FILE_LETTER:
        return (k & DAYS_DONE) == DAYS_DONE
                   ? "A fourth chair, and on it a note. 'Whenever you'd like your birthday to be, "
                     "we'd like to be there. Love, the three of us.'"
                   : "One parcel for the tallest mark, one for the fish flier and one to give Mum "
                     "a day off. Come to the table under the pans. Any day will do.   - Kit";
    case FILE_THREAD:
        return f->row ? "The square handle fits. 'That's the quick one. Moves us both one notch. "
                        "Then my side, the RIGHT, goes up one more.'"
                      : "The round handle fits. Maud calls up through the pipe. 'That one moves "
                        "BOTH sides up one. After three it comes round to zero.'";
    case FILE_RETURN:
        return "'Lovely.' A yellow apron comes bobbing up into the light. 'Save some cake for me.' "
               "You hear the catch fall into place.";
    case FILE_MEET:
        return coastalTea(g)
                   ? "Bess and Kit are sitting back to back. Put Maud's cup down between them?"
                   : "Bess and Kit come to the loft for tea. Wait until they're both here? It may "
                     "be tomorrow. You can come back another time.";
    case FILE_MEASURE:
        return "'You said cut it down.'   'The frame! I should've asked.' Bess rubs the top mark. "
               "'I should've listened. Can we put it here, where everyone has a birthday?'";
    case FILE_END:
        if (k & DOOR_HUNG)
            return k & OLD_ABOVE ? "They turn it sideways over the pegs. Bess ties two ribbons to "
                                   "the tallest mark. One for her. One for the man who held her up."
                                 : "Kit holds the door while Bess puts in the last screw. It "
                                   "opens. It goes nowhere at all. They take turns going through.";
        return "'It's the new frame Mum was cutting,' says Kit. 'I kept the top mark.' Bess turns "
               "round. They sit there a long time. 'Come and help us hang it?'";
    case FILE_DAY:
        if (f->point == 0)
            return f->text ? "Bess looks up. 'There was a time my head touched the ceiling.' She "
                             "stands on tiptoe."
                           : "Bess would like to be as tall as she was at six. What shall we bring "
                             "to the party?";
        if (f->point == 1)
            return f->text ? "'Could we leave the cart here?' Kit is watching the sky."
                           : "Kit wants a whole morning up in the wind. What shall we all do "
                             "before the cake?";
        return f->text ? "'Off,' Maud says kindly. 'I would like the day OFF.'"
                       : "A job for you. Maud wants to sit down while the boats come in. What will "
                         "let her rest?";
    case FILE_GIFT:
        if (f->point == 0)
            return "Bess stands on the box. Still an inch short. 'My turn to be the inch,' says "
                   "Kit. Bess laughs. 'There. Both of us together.'";
        if (f->point == 1)
            return "The fish rises. Then the string goes slack. It's come right down and is "
                   "hanging above Kit's head. Its tail is tied in a bow.";
        return "Maud hands you her pencil. You call the weights. Kit checks them twice. "
               "Maud sits down to a perfectly unsalted piece of cake.";
    default:
        return "";
    }
}
