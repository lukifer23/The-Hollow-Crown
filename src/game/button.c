#include "game.h"

// A whole ocean in a school trough. A hole at each end of the button
// for the rope, one for each passenger. Even the heaviest can go alone.
const Passenger passengers[MICE] = {
    [CHIVE] = {"Chive", "cheese", 2, 0x8dc44f},
    [SKEIN] = {"Skein", "rug", 3, 0x64d9ed},
    [TEACAKE] = {"Teacake", "cup", 1, 0xf3a142},
    [PICKLES] = {"Pickles", "pie", 2, 0xed6198},
};

static const Chapter crossing[] = {
    {1,
     {0, BUTTON_TUB, "Find the goose west of school"},
     "A goose has drawn a map of a very small sea. Look west of Willowwood School for a flag.",
     "Walk round the left side of the school from the blue doors. Press A by the big brass "
     "button."},
    {1,
     {0, BUTTON_TUB, "Ferry the other mice"},
     "One mouse is over. The next one has brought a rug. Plimsoll draws another island.",
     "Slide the spool toward the HIGH side. Press A when the boat is level. Try a second mouse "
     "too."},
    {1,
     {0, BUTTON_TUB, "Two more mice to go"},
     "Two mice have landed on the far bank of the school trough. Plimsoll is measuring the tide.",
     "Use Up or Down for a second passenger. Left or Right slides the spool. Press A when level."},
    {1,
     {0, BUTTON_TUB, "Ferry the last mouse"},
     "Three mice have made it. One is still waiting. Plimsoll is shading in the deep bits.",
     "Just one passenger this time. Slide the spool to the right to balance the mouse. Press A."},
    {0,
     {0, -1, "A sea on the school hill"},
     "All four made it. The mice brought a picnic for Plimsoll. She put a little cross on the map.",
     "Visit the trough west of Willowwood School. You can try the crossing again, just for fun."},
};

// The front mouse always goes. One friend can join from anywhere in
// the queue. A receipt is the landed mask and the count of full trips.
bool validPicnic(const Save *p) {
    unsigned k = p->picnic;
    if (!k)
        return p->tracked != Q_BUTTON || hasLead(p, Q_BUTTON);
    unsigned mask = k & MICE_OVER, trips = k / FIRST_SAIL;
    // At least the first n mice are across after n trips. The rest
    // must each have shared one of those crossings.
    if (trips < 1 || trips > MICE)
        return false;
    unsigned front = (1u << trips) - 1;
    return (mask & front) == front && seatsTaken(k) <= (int)(2 * trips);
}
const Chapter *buttonChapter(const Save *p) {
    return crossing + seatsTaken(p->picnic);
}
const Task *buttonTask(const Save *p, int quest) {
    if (quest != Q_BUTTON || picnicReady(p->picnic))
        return NULL;
    return p->area == FIELD ? &buttonChapter(p)->task : roadTo(p->area, FIELD);
}
const char *buttonHint(const Save *p, int quest) {
    return quest == Q_BUTTON ? buttonChapter(p)->hint : NULL;
}
const char *buttonAsk(Game *g, int site) {
    if (site != BUTTON_TUB || g->p.picnic || hasLead(&g->p, Q_BUTTON))
        return NULL;
    copyLead(g, Q_BUTTON);
    g->sound = GOOSE_CALL;
    return "'I charted this ocean,' says the goose. 'I have no idea how to cross it.' A mouse "
           "offers you a blue spool. Press A at the flag to help.";
}

unsigned buttonLog(const Game *g) {
    return g->page == BUTTON_PAGE && g->tub.again ? g->tub.practice : g->p.picnic;
}
static void boardButton(Game *g) {
    unsigned k = buttonLog(g);
    int pilot = 0;
    while (pilot < MICE && (k & (1u << pilot)))
        ++pilot;
    if (pilot == MICE)
        return;
    g->tub = (ButtonBoat){.mode = AT_THE_QUAY,
                          .haul = g->tub.mode == AT_FAR_BANK,
                          .pilot = pilot,
                          .guest = MICE,
                          .again = g->tub.again,
                          .practice = g->tub.practice,
                          .wet = weatherAt(&g->p).rain > .25f};
}
void openButton(Game *g) {
    g->tub = (ButtonBoat){.mode = picnicReady(g->p.picnic) ? TEA_FOR_FIVE : PLIMSOLLS_MAP,
                          .pilot = MICE,
                          .guest = MICE};
    g->page = BUTTON_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
static void chooseMate(Game *g, int step) {
    ButtonBoat *b = &g->tub;
    unsigned used = buttonLog(g) | (1u << b->pilot);
    for (int j = 0; j <= MICE; ++j) {
        b->guest = (b->guest + step + MICE + 1) % (MICE + 1);
        if (b->guest == MICE || !(used & (1u << b->guest)))
            break;
    }
}

static void landButton(Game *g) {
    ButtonBoat *b = &g->tub;
    unsigned before = buttonLog(g);
    unsigned riders = 1u << b->pilot;
    if (b->guest != MICE)
        riders |= 1u << b->guest;
    if (riders & before)
        return;
    unsigned next = (before | riders) + FIRST_SAIL;
    b->mode = AT_FAR_BANK;
    g->sound = SQUEAK;
    if (b->again) {
        b->practice = next;
        return;
    }
    g->p.picnic = next;
    if (picnicReady(next)) {
        int xp = g->p.xp;
        gainExperience(&g->p, 80);
        b->xp = g->p.xp - xp;
        g->sound = CHIME;
    }
    g->save = 1;
}

static float settle(float value, float goal, float speed) {
    return value + clamp(goal - value, -speed, speed);
}
void buttonInput(Game *g, Cmd cmd) {
    ButtonBoat *b = &g->tub;
    unsigned hit = cmd.hit;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (b->mode == PLIMSOLLS_MAP || b->mode == TEA_FOR_FIVE) {
        if (hit == X && b->mode == PLIMSOLLS_MAP) {
            trackQuest(g, Q_BUTTON);
            g->save = 1;
            g->page = PLAY;
            note(g, buttonChapter(&g->p)->task.goal);
        } else if (hit == A) {
            b->again = b->mode == TEA_FOR_FIVE;
            b->practice = 0;
            boardButton(g);
            g->sound = SQUEAK;
        }
        return;
    }
    if (b->mode == AT_FAR_BANK) {
        if (hit == A) {
            if (picnicReady(buttonLog(g)))
                openButton(g);
            else
                boardButton(g);
        }
        return;
    }
    if (b->mode == AT_THE_QUAY) {
        int previous = b->bobbin, passenger = b->guest;
        if (hit) {
            b->lean = false;
            g->sound = UI;
        }
        if (hit & (LEFT | RIGHT))
            b->bobbin = (int)clamp(b->bobbin + (hit & RIGHT ? 1 : -1), -3, 3);
        else if (hit & (UP | DOWN))
            chooseMate(g, hit & DOWN ? 1 : -1);
        else if (hit == Y)
            b->hint = !b->hint;
        else if (hit == A) {
            if (listToRight(b))
                b->lean = true;
            else {
                b->mode = CAST_OFF;
                b->age = 0;
                g->sound = SQUEAK;
            }
        }
        if (b->bobbin != previous || b->guest != passenger) {
            int side = listToRight(b);
            g->sound = side < 0 ? TONE_LOW : side > 0 ? TONE_HIGH : TONE_MIDDLE;
        }
    }
    if (b->mode == CAST_OFF) {
        ++b->age;
        if (b->age == TIE_OFF)
            g->sound = SPLASH;
        if (b->age == ALL_ASHORE) {
            landButton(g);
            return;
        }
    }
    b->haul = settle(b->haul, 0, .068f);
    b->spindle = settle(b->spindle, b->bobbin, .12f);
    b->tilt = settle(b->tilt, clamp(listToRight(b) * .105f, -.32f, .32f), .019f);
    // One seat per side. Let the old guest hop back before the new
    // one jumps in, even if we flick quickly through all three choices.
    bool clear = true;
    for (int i = 0; i < MICE; ++i) {
        if (i == b->guest || i == b->pilot)
            continue;
        b->board[i] = settle(b->board[i], 0, .078f);
        clear &= b->board[i] == 0;
    }
    b->board[b->pilot] = settle(b->board[b->pilot], 1, .046f);
    if (b->guest != MICE && clear)
        b->board[b->guest] = settle(b->board[b->guest], 1, .071f);
}
