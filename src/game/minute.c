#include "game.h"
#include "progress.h"

// The order came from a living emperor. The empty chair and the first
// letter Quill opened belong to a different day, three centuries later.
const CaseNote minuteNotes[MINUTE_NOTES] = {
    [MELT_ORDER] = {WEST_DESK, "The seal", "Look under the blotter on your desk.",
        "By order of the Emperor. Melt the winding key of my city clock. Return its weight in brass. Five ounces. Mark, a pierced star."},
    [BRASS_STAR] = {WEST_DIAL, "A drawer", "Set your little clock by the big one in the square. Then open the shutter.",
        "Inside the little clock, a key as long as my hand. A star cut right through the bow. CITY CLOCK. FIVE OUNCES."},
    [MINT_SLIP] = {MINT_TRAY, "The mint", "In the palace, take the left aisle past Quill. Look in the gold tray.",
        "Received, five ounces of brass. The man at the furnace picked black thread out of five little loops before melting it."},
    [COAT_SAMPLE] = {WEST_CUFF, "A sleeve", "The tailor kept a sample near Posy's warm pipe, on the way to the quay.",
        "Night porters only. Five brass buttons. Each weighs one ounce. A loop on the back for black thread. Very smart."},
    [DUTY_LIST] = {SHIFT_SLATE, "Last shift", "There's a slate in the right aisle of the Long Hall.",
        "Last shift of the year. No. 2, Edda. No. 7, Pella. No. 9, Isel. No names on the next page. No next page."},
    [BACK_OF_SIGN] = {BALLOON_TAG, "The balloon", "Go round behind the New Year notice in the square.",
        "On the back of a drawing of a balloon, a claim ticket. One coat, all five buttons missing. Night porter, No. 9."}
};
static const Chapter blue = {1, {0, WEST_DOOR, "Unlock the blue door"},
    "Quill's put my name on a door in the capital. One key in the latch. One missing from the palace.",
    "In King's Rest, west of the stopped clock. Look for blue shutters and a gold star."};
static const Chapter look[] = {
    {1, {0, WEST_DESK, "Look under the blotter"},
     "Who used to live in my room? A line of red wax sticks out from under the blotter.",
     "Try the desk by your window. Y in this journal opens the casebook too."},
    {1, {0, WEST_DIAL, "Set the little clock"},
     "The clock by the window is a lantern. There's a shutter where the face ought to be.",
     "Match the clock in the square. Five to midnight means 11.55. Put both hands at eleven, then try the shutter."},
    {1, {0, MINT_TRAY, "Look in the brass tray"},
     "Somebody returned five ounces of brass to the palace mint. Where did it come from?",
     "Follow the left row of pillars past Quill in the Long Hall."},
    {1, {0, WEST_CUFF, "Find the tailor's sample"},
     "Five tiny loops. The thread's a good clue. Who would work with thread all day?",
     "On the same side as your door. Walk from the warm pipe towards Posy."},
    {1, {0, SHIFT_SLATE, "Find the duty slate"},
     "Only three people were at work that night. The palace kept their numbers.",
     "The shift is on a black slate just inside the palace, on your right."},
    {1, {0, BALLOON_TAG, "Go behind the notice"},
     "Somebody had time to draw on the notice about New Year. What did they draw it on?",
     "Round the back of the sign in the square. Look for the balloon."}
};
static const Chapter joining = {1, {0, WEST_DESK, "Compare the notes"},
    "What survived? What went to the furnace instead? Who stood at the door? Three pairs of notes.",
    "Y here opens the book. Pin the seal to the drawer, the mint to the sleeve and the duty list to the balloon."};
static const Chapter signing = {1, {0, WEST_DESK, "A name for Quill"},
    "Somebody disobeyed. Quill left a fresh sheet for my answer under the blotter.",
    "Use X at the desk. Find the number on the coat ticket and look it up on the duty list."};
static const Chapter reading = {1, {0, WEST_DESK, "Finish the inscription"},
    "I've found the name. Now I have to decide how to remember it.",
    "Read the letter at the window. Either answer keeps the city clock just as it is."};
static const Chapter settled[] = {
    {0, {0, -1, "The night shift"}, "Isel kept the key. We've put up a plaque to the whole shift at the blue door.",
        "Read Isel's letter at the west window. Invite a friend to tea."},
    {0, {0, -1, "Isel, night porter"}, "Isel kept the key. Her name is up above the blue door, three hundred years late.",
        "Read Isel's letter at the west window. Invite a friend to tea."}
};

bool minuteOpen(const Save *p) {
    return (p->city & TOLD_QUILL) != 0;
}
int westGuest(const Save *p) { return p->minuteCase / MINUTE_GUEST & 7; }
int westCloth(const Save *p) { return p->minuteCase / MINUTE_CLOTH & 3; }
int westLamp(const Save *p) { return p->minuteCase / MINUTE_LAMP & 3; }
static bool got(unsigned k, int i) { return (k & (CASE_NOTE << i)) != 0; }

int minuteMatch(int a, int b) {
    if ((unsigned)a >= MINUTE_NOTES || (unsigned)b >= MINUTE_NOTES || (a ^ 1) != b)
        return 0;
    return LINK_STAR << (a / 2);
}
bool validMinute(const Save *p) {
    unsigned k = p->minuteCase;
    if (!k)
        return p->area != WEST_ROOM;
    if (!minuteOpen(p) || !(k & CASE_BEGUN) || (k & ~MINUTE_MASK))
        return false;
    for (int i = 0; i < MINUTE_NOTES; i += 2)
        if ((k & minuteMatch(i, i+1)) && !(got(k, i) && got(k, i+1)))
            return false;
    int hour = (k / MINUTE_HOUR) & 15, hand = (k / MINUTE_HAND) & 15;
    return hour < 12 && hand < 12 && (!got(k, BRASS_STAR) || (hour == 11 && hand == 11)) &&
           westGuest(p) <= 4 && westCloth(p) < 3 && westLamp(p) < 3 &&
           (!(k & TOOK_TEA) || westGuest(p)) &&
           (!(k & MINUTE_NAMED) || (k & ALL_LINKS) == ALL_LINKS) &&
           (!(k & MINUTE_DONE) || (k & MINUTE_NAMED)) &&
           (!(k & SIGN_BY_NAME) || (k & MINUTE_DONE));
}
const Chapter *minuteChapter(const Save *p) {
    unsigned k = p->minuteCase;
    if (!k)
        return &blue;
    if (k & MINUTE_DONE)
        return settled + !!(k & SIGN_BY_NAME);
    if (k & MINUTE_NAMED)
        return &reading;
    if ((k & ALL_LINKS) == ALL_LINKS)
        return &signing;
    static const enum MinuteNote order[] = {MELT_ORDER, BRASS_STAR, COAT_SAMPLE, BACK_OF_SIGN, DUTY_LIST, MINT_SLIP};
    _Static_assert(COUNT(order) == MINUTE_NOTES && COUNT(look) == MINUTE_NOTES, "A lead for each note");
    for (int i = 0; i < COUNT(order); ++i)
        if (!got(k, order[i]))
            return look + order[i];
    return &joining;
}
const Task *minuteTask(const Save *p, int quest) {
    if (quest != Q_MINUTE || !minuteOpen(p) || completed(p, quest))
        return NULL;
    const Task *to = &minuteChapter(p)->task;
    int a = sites[to->site].area;
    return a == p->area ? to : roadTo(p->area, a);
}
const char *minuteHint(const Save *p, int quest) {
    return quest == Q_MINUTE && minuteOpen(p) ? minuteChapter(p)->hint : NULL;
}
const char *minuteAsk(Game *g, int site) {
    // Keep Quill and all the witnesses free to answer about the table.
    if (site == QUAY_CAT && westGuest(&g->p) == 4 && (g->p.minuteCase & TOOK_TEA))
        return "One damp pawprint on your sleeve. One on the quay. The cat knows a shorter way home than you do.";
    return NULL;
}
bool minuteSite(const Save *p, int site) {
    return site >= WEST_DOOR && site <= BALLOON_TAG && minuteOpen(p) && (site == WEST_DOOR || p->minuteCase);
}
void minuteFile(Game *g, bool fromBook) {
    g->file = (FileView){.mode = FILE_NOTES, .kind = PALACE_FILE, .first = -1, .fromBook = fromBook};
    g->page = CASE_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
static void remember(Game *g, int i) {
    g->p.minuteCase |= CASE_NOTE << i;
    g->sound = CHIME;
    g->save = 1;
}
static void home(Game *g, int area, float x, float z, float yaw) {
    enter(g, area, x, z);
    g->face = g->p.yaw = yaw;
    g->pitch = .12f;
    g->save = 1;
    g->page = PLAY;
    g->sound = RUSTLE;
}
const char *minuteVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->minuteCase;
    if (!minuteSite(p, site))
        return NULL;
    if (site == WEST_DOOR) {
        if (!k) {
            p->minuteCase = CASE_BEGUN;
            leadQuest(g, Q_MINUTE);
        }
        home(g, WEST_ROOM, 0, -4.8f, 0);
        if (!k) {
            minuteFile(g, false);
            g->file.mode = FILE_START;
        } else if (k & MINUTE_DONE)
            note(g, k & SIGN_BY_NAME ? "Isel   /   The keeper of the key" : "They kept the key   /   The night shift");
        return NULL;
    }
    if (site == WEST_OUT) {
        home(g, KINGS_REST, -11.5f, .4f, PI/2);
        return NULL;
    }
    if (site == WEST_BED) {
        passTime(p, DAY_TICKS - p->clock);
        p->hp = g->energy = g->mana = 100;
        p->catchWait = 0;
        if (p->crop)
            p->crop = 3601;
        p->minuteCase |= WEST_NAP;
        g->save = 1;
        g->sound = CHIME;
        return westGuest(p) == 4 ? "The cat got all the quilt. You got a very warm cat. Breakfast time." :
               k & MINUTE_DONE ? "The city clock hasn't moved. Your little one has. Six good, clear notes and then the sound of plates downstairs." :
               "Daylight on the far wall. A little square of it is missing. The shape of a house with a crooked chimney.";
    }
    for (int i = MINT_SLIP; i < MINUTE_NOTES; ++i) {
        if (site != minuteNotes[i].site)
            continue;
        if (!got(k, i)) {
            remember(g, i);
            note(g, "In the casebook   /   Five to Midnight");
        }
        return minuteNotes[i].note;
    }
    minuteFile(g, false);
    FileView *f = &g->file;
    switch (site) {
    case WEST_DESK:
        if (!got(k, MELT_ORDER)) {
            remember(g, MELT_ORDER);
            f->mode = FILE_SHOW;
            f->text = 1;
        } else if (k & MINUTE_NAMED)
            f->mode = FILE_LETTER;
        break;
    case WEST_DIAL:
        f->mode = FILE_DIAL;
        f->point = k / MINUTE_HOUR & 15;
        f->step = k / MINUTE_HAND & 15;
        break;
    case WEST_QUILT:
        f->mode = FILE_ROOM;
        f->point = westLamp(p);
        f->step = westCloth(p);
        break;
    case WEST_HEARTH:
        f->mode = FILE_TEA;
        f->row = westGuest(p);
        break;
    case WEST_SEAT:
        f->mode = FILE_VISIT;
        if (westGuest(p) && !(k & TOOK_TEA)) {
            p->minuteCase |= TOOK_TEA;
            g->save = 1;
        }
        break;
    default: fileClose(g); break;
    }
    return NULL;
}

// The two hands of a lantern are cut from separate sheets of tin. Either
// can rest on a mark. Leaving stores the setting once, including a miss.
static void setHands(Game *g) {
    FileView *f = &g->file;
    unsigned *k = &g->p.minuteCase;
    unsigned next = (*k & ~(15u * MINUTE_HOUR | 15u * MINUTE_HAND)) |
                    (f->point * MINUTE_HOUR) | (f->step * MINUTE_HAND);
    if (next != *k) {
        *k = next;
        g->save = 1;
    }
}
static void lantern(Game *g, unsigned h) {
    FileView *f = &g->file;
    if (got(g->p.minuteCase, BRASS_STAR)) {
        if (h & (B | SELECT | A))
            fileClose(g);
        return;
    }
    if (h & (B | SELECT)) {
        setHands(g);
        fileClose(g);
        return;
    }
    if (h & (UP | DOWN))
        f->row ^= 1;
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if (d || (h & (UP | DOWN))) {
        int *hand = f->row ? &f->step : &f->point;
        *hand = (*hand + 12 + d) % 12;
        f->text = 0;
        g->sound = UI;
    }
    if (h & Y)
        f->text = 2;
    if (h & A) {
        if (f->step == 11 && f->point == 11) {
            setHands(g);
            remember(g, BRASS_STAR);
            f->text = 2;
            f->row = BRASS_STAR;
            fileTurn(g, FILE_SHOW);
            g->sound = TRUE_NOTE;
        } else {
            f->text = 1;
            g->sound = TONE_LOW;
        }
    }
}
static void chooseGuest(Game *g) {
    unsigned *k = &g->p.minuteCase;
    int guest = g->file.row;
    if (guest != westGuest(&g->p)) {
        *k = (*k & ~(7u * MINUTE_GUEST | TOOK_TEA)) | (guest * MINUTE_GUEST);
        g->save = 1;
    }
    fileClose(g);
    note(g, guest ? "At the table   /   Sit together" : "The table is yours");
}
static void clothes(Game *g, unsigned h, int d) {
    FileView *f = &g->file;
    if (h & (UP | DOWN))
        f->row ^= 1;
    if (h & (LEFT | RIGHT)) {
        int *item = f->row ? &f->step : &f->point;
        *item = (*item + d + 3) % 3;
        g->sound = RUSTLE;
    }
    if (h & A) {
        unsigned *k = &g->p.minuteCase;
        if (westLamp(&g->p) != f->point || westCloth(&g->p) != f->step) {
            *k = (*k & ~(3u * MINUTE_LAMP | 3u * MINUTE_CLOTH)) |
                 (f->point * MINUTE_LAMP) | (f->step * MINUTE_CLOTH);
            g->save = 1;
        }
        fileClose(g);
        note(g, "A light in the window");
    }
}
void minuteInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned *k = &g->p.minuteCase, h = c.hit;
    if (f->mode == FILE_DIAL) {
        lantern(g, h);
        return;
    }
    if (h & (B | SELECT)) {
        fileClose(g);
        return;
    }
    if (f->mode == FILE_PAIR || f->mode == FILE_NOTES) {
        if ((h & Y) || (*k & ALL_LINKS) != ALL_LINKS) {
            f->text = 0;
            fileTurn(g, FILE_SHOW);
        } else if (*k & MINUTE_DONE)
            fileTurn(g, FILE_LETTER);
        else if (f->fromBook) {
            f->text = 3;
            fileTurn(g, FILE_SHOW);
        } else {
            f->row = 0;
            fileTurn(g, *k & MINUTE_NAMED ? FILE_LETTER : FILE_NAME);
        }
        return;
    }
    int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (f->mode == FILE_ROOM) {
        clothes(g, h, d);
        return;
    }
    int n = f->mode == FILE_NAME ? 3 : f->mode == FILE_INSCRIPTION ? 2 : f->mode == FILE_TEA ? 5 : 0;
    if (n && d) {
        f->row = (f->row + n + d) % n;
        g->sound = RUSTLE;
    }
    if (!(h & A))
        return;
    switch (f->mode) {
    case FILE_TEA:
        chooseGuest(g);
        break;
    case FILE_VISIT:
    case FILE_START:
    case FILE_RETURN:
        fileClose(g);
        break;
    case FILE_NAME:
        if (f->row != 1) {
            f->text = f->row ? 5 : 4;
            fileTurn(g, FILE_SHOW);
        } else {
            *k |= MINUTE_NAMED;
            g->save = 1;
            fileTurn(g, FILE_LETTER);
        }
        break;
    case FILE_LETTER:
        f->row = 0;
        fileTurn(g, *k & MINUTE_DONE ? FILE_NOTES : FILE_INSCRIPTION);
        break;
    case FILE_INSCRIPTION:
        if ((*k & MINUTE_NAMED) && !(*k & MINUTE_DONE) && !f->fromBook && g->p.area == WEST_ROOM) {
            *k |= MINUTE_DONE | (f->row ? SIGN_BY_NAME : 0);
            gainExperience(&g->p, 110);
            train(g, EXPLORING, 8);
            g->save = 1;
        }
        fileTurn(g, FILE_RETURN);
        g->sound = CHIME;
        break;
    default:
        fileTurn(g, FILE_NOTES);
        break;
    }
}
static const char *visitor(const Save *p) {
    int k = westGuest(p);
    static const char *const before[] = {
        "One cup. You let it sit until you can wrap both hands round it. There's a very good view of all the places you've just been.",
        "Posy turns her cup to show you the light at the bottom. 'The innkeeper taught me. Even on the coldest mornings you could catch a lamp in a spoon.'",
        "Bettany has carried a cake upstairs. 'You cut it. I'm a professional. If I do it we shall each get a perfectly sensible slice.'",
        "Quill has brought a little red book. 'No, this one's mine. Every room in the capital with a nice view. May I put yours in?'",
        "The gray cat turns its back on you and washes one ear. Between one lick and the next, it begins to purr."
    };
    static const char *const after[] = {
        "One cup. The little clock goes on ticking. For a minute after it strikes you can hear people washing up all the way down the street.",
        "Posy brings five brass buttons. 'Off my own coat. I thought we could sew them on a new one and give it to the person on the door tonight.'",
        "Bettany cuts her cake into five stars. 'When I was small I used to lie in bed and think I'd lost a year. Just me. Come and have the middle.'",
        "Quill takes out a pen. 'I keep thinking how long she must have stood there, coat open, waiting to be caught.' The pen goes back in the pocket.",
        "The gray cat likes the little clock. It watches the pendulum for three quarters of an hour and then, very gently, stops it. You start it again."
    };
    if ((p->minuteCase & MINUTE_DONE) && k == 3 && !(p->minuteCase & SIGN_BY_NAME))
        return "Quill has found the names of the other two. 'I put them beside hers. In my own book. I take it out on the last day of every year.'";
    return (p->minuteCase & MINUTE_DONE ? after : before)[k];
}
const char *minuteText(const Game *g) {
    const Save *p = &g->p;
    const FileView *f = &g->file;
    switch (f->mode) {
    case FILE_START:
        return "Yours. Bed, kettle and all. I found the latch key in a rent book. The other key is a different matter. Look under the blotter.   - Quill";
    case FILE_VISIT: return visitor(p);
    case FILE_SHOW:
        switch (f->text) {
        case -1: return "Those two don't quite meet. Try matching a weight to a weight, a thread to a loop, or a number to a name.";
        case 1: return minuteNotes[MELT_ORDER].note;
        case 2: return minuteNotes[BRASS_STAR].note;
        case 3: return "Take your three comparisons to the desk at the west window. Quill has left you a pen.";
        case 4: return "Edda was number two. See what number the tailor wrote on the back of the drawing.";
        case 5: return "Pella was number seven. Who handed in a coat without any buttons?";
        default: return minuteChapter(p)->hint;
        }
    case FILE_PROOF:
        return f->text == LINK_STAR ? "The pierced star. It's the very key the emperor ordered melted down. Somebody kept it." :
               f->text == LINK_BUTTONS ? "Five ounces, five loops, five buttons on a coat. The night porter sent in the buttons instead." :
               "The porter claimed a coat under number nine. The duty list gives us a name.";
    case FILE_NAME: return "The porter who handed in the coat kept the winding key. What name shall I give Quill?";
    case FILE_LETTER:
        return "I told my little boy it was five minutes to next year. He asked me how long five minutes was. I couldn't do what they asked.   - Isel, night porter";
    case FILE_INSCRIPTION: return "Quill will hang a plaque over the door. Name Isel for keeping the key, or thank the whole night shift for keeping it safe?";
    case FILE_RETURN:
        return p->minuteCase & SIGN_BY_NAME ?
            "ISEL, NIGHT PORTER. Somebody has hung a small red balloon beside her name. Downstairs a child is counting the minutes." :
            "THE NIGHT SHIFT. Three cups on the windowsill, turned the right way up. One has a little brass button in it.";
    default: return "";
    }
}
