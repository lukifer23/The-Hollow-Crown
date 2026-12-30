#include "game.h"
#include "earnings.h"
#include "conversations.h"

enum { EMPTY_CHAIR_CUT = 39 }; // The small chair's own woodcut
bool atTable(const Save *p) {
    return (p->table & SIXTH_SET) && !(p->table & DAWN_CAME);
}
bool validTable(const Save *p) {
    static const unsigned after[][2] = {
        {(unsigned)TABLE_BITS & ~(unsigned)ASKED_CHAIRS, ASKED_CHAIRS},
        {TABLE_SET, ENTERED_ROUND | ALL_GUESTS},
        {TOOK_CHAIR, TABLE_SET},
        {SIXTH_SET, TOOK_CHAIR},
        {KING_WOKE, SIXTH_SET},
        {ANSWERED, KING_WOKE},
        {ANSWERED << 1, ANSWERED},
        {ANSWERED << 2, ANSWERED << 1},
        {KING_UP, ALL_ANSWERED},
        {ENTERED_STORE | HEARD_SHARED | HEARD_RETURNED, KING_UP},
        {DAWN_CAME, ENTERED_STORE | HEARD_SHARED | HEARD_RETURNED},
        {ENTERED_WINTER, READ_WINTER},
        {SAW_SNOWLING | SAW_FLURRY | SAW_WINTER | SLEDGE_HOARD, ENTERED_WINTER},
        {BEAT_SNOWLING, SAW_SNOWLING},
        {BEAT_FLURRY, SAW_FLURRY},
        {BEAT_WINTER, SAW_WINTER},
        {LAST_ICICLE, BEAT_WINTER},
    };
    unsigned k = p->table;
    if (k & ~(unsigned)TABLE_BITS)
        return false;
    bool there = p->area >= ROUND_ROOM && p->area <= BAD_WINTER;
    if (!k)
        return !there && (p->tracked != Q_MEETING || hasLead(p, Q_MEETING));
    if (!(p->city & TOLD_QUILL))
        return false; // Nobody had written to anybody yet.
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & DAWN_CAME) == DAWN_CAME || ((k & RANG_HOME) && !(k & DAWN_CAME)))
        return false;
    return p->area == ROUND_ROOM   ? (k & ENTERED_ROUND) != 0
           : p->area == SUN_STORE  ? (k & ENTERED_STORE) != 0
           : p->area == BAD_WINTER ? (k & ENTERED_WINTER) != 0
                                   : true;
}
static bool guestIn(const Save *p, int i) { // Waiting in the square, until you've said hello
    return (p->table & ASKED_CHAIRS) && !(p->table & (unsigned)MET_GUEST << i);
}
bool tableOpen(const Save *p, int site) {
    unsigned k = p->table;
    if (site >= SQUARE_GUEST && site < SQUARE_GUEST + FIRES)
        return guestIn(p, site - SQUARE_GUEST);
    if (site >= PLACE_SEAT && site < PLACE_SEAT + FIRES)
        return (k & ALL_GUESTS) == ALL_GUESTS;
    switch (site) {
    case QUILL:
    case BETTANY:
        return !atTable(p);
    case QUILL_STAND:
    case BETTANY_STAND:
        return atTable(p);
    case ROUND_DOOR:
    case WINTER_DOOR:
        return k & ASKED_CHAIRS;
    case RIME_QUAY:
        return k & ASKED_CHAIRS;
    case SIXTH_PLACE:
        return k & ENTERED_ROUND;
    case STORE_STAIRS:
        return k & KING_UP;
    case TOWN_ROPE:
        return k & DAWN_CAME;
    case SNOWDROP:
        return k & BEAT_WINTER;
    case STOVE:
    case STOVE + 1:
    case STOVE + 2:
    case STOVE + 3:
        return !(k & BEAT_WINTER);
    default:
        return true;
    }
}

// People, one dragon, and nobody at all once they've gone in.
bool companyAt(const Save *p, int area, float x, float z, float r) {
    if (chairAt(p, area, x, z, r) >= 0)
        return true;
    if (area == FIELD) // Six chairs and a table, for good
        return p->table & RANG_HOME && dist(x - GREEN_TABLE_X, z - GREEN_TABLE_Z) < GREEN_TABLE_RADIUS + r;
    if (area == ROUND_ROOM)
        return atTable(p) && dist(fabsf(x) - 7, z + 5) < r + .33f;
    if (!(p->table & ASKED_CHAIRS))
        return false;
    if (fabsf(x + 16.6f) < 3.8f + r && fabsf(z + 18.6f) < 1.5f + r)
        return true;
    for (int i = 0; i < FIRES; i++)
        if (guestIn(p, i) && dist(x - sites[SQUARE_GUEST + i].x, z - sites[SQUARE_GUEST + i].z) < r + .33f)
            return true;
    return false;
}

static const Chapter begin = {1, {0, QUILL, "Ask Quill about the chairs"},
                              "Quill wrote to all five valleys and said sorry. Now somebody has to work out where everybody is going to sit.",
                              "Quill's desk is in the long hall, on the left-hand side. The big raft on the Glass Coast goes to King's Rest."};
static const Chapter room = {1, {0, ROUND_DOOR, "Try the little door"},
                             "They've all said yes! All five! There's a little door by the curtain that Quill has never dared to open.",
                             "The little door is at the far end of the long hall, on the left of the big gold chair."};
static const Chapter hello[FIRES] = {
    {1, {0, SQUARE_GUEST, "Say hello to Sedge"}, "Rime is flying everybody in. Five neighbors, and every one of them has brought a chair.",
     "Sedge has come for the river. Look near the quay, on the right."},
    {1, {0, SQUARE_GUEST + 1, "Say hello to Yara"}, "Rime is flying everybody in. Five neighbors, and every one of them has brought a chair.",
     "Yara has come for the wing. Look near the dragon. It's hard to miss."},
    {1, {0, SQUARE_GUEST + 2, "Say hello to Marram"}, "Rime is flying everybody in. Five neighbors, and every one of them has brought a chair.",
     "Marram has come for the glass, and is standing somewhere near the buns."},
    {1, {0, SQUARE_GUEST + 3, "Say hello to Nod"}, "Rime is flying everybody in. Five neighbors, and every one of them has brought a chair.",
     "Nod has come for the lamps. Try near the warm pipe, where it's quiet."},
    {1, {0, SQUARE_GUEST + 4, "Say hello to Ondra"}, "Rime is flying everybody in. Five neighbors, and every one of them has brought a chair.",
     "Ondra has come for the hammer. Look up by the palace steps."}};
static const Chapter seats = {1, {0, PLACE_SEAT, "Sort out the seats"},
                              "The table is much older than the palace. It has five marks round the edge, but most of them have worn away.",
                              "The marks go round in the same order as the warm pipe. River, wing, glass, lamp, hammer. The river is nearest the door, on the left."};
static const Chapter chair = {1, {0, GOLD_CHAIR, "Fetch the small chair"},
                              "Five neighbors and five chairs. There's a sixth place, a small one, and I know exactly where its chair is.",
                              "It's inside the big gold one, in the long hall. Nobody will mind. It was never his."};
static const Chapter sixth = {1, {0, SIXTH_PLACE, "Put the small chair back"},
                              "It came out quite easily. It's very light. I think it has been waiting to go home.",
                              "Through the little door. The small place is the one nearest the way in."};
static const Chapter wake = {1, {0, SIXTH_PLACE, "Look who's sitting there"},
                             "I put the chair down, and all the gold light in the room came and sat on it. It's shaped like somebody tired.",
                             "He's in the small chair. He isn't cross. Go and say hello."};
static const Chapter answers[] = {
    {1, {0, PLACE_SEAT + LAMP_SEAT, "Who can answer him?"}, "He says the light was only lying about in the ground, and it wasn't anybody's. Somebody here knows better.",
     "Who lives right beside the one it was taken from? Nod has a yellow lamp on the back of the chair."},
    {1, {0, QUILL_STAND, "Who can answer him?"}, "He says nobody ever asked him to stop. Not once. Somebody here stamped forty-one letters.",
     "Quill is standing up, on the left. Quill said they'd rather."},
    {1, {0, PLACE_SEAT + WING_SEAT, "Who can answer him?"}, "He says that if he stops, the winter will come back. Somebody here lives in the snow.",
     "Yara has a white wing on the back of the chair."}};
static const Chapter warm = {1, {0, SIXTH_PLACE, "Tell him it's warm"},
                             "He asked who will keep them all warm. Everybody at the table put a hand up. I remember what it said on his note.",
                             "'I will get up when it is warm.' It's warm. Somebody ought to tell him."};
static const Chapter hearTwo[] = {
    {1, {0, BETTANY_STAND, "Hear Bettany's idea"}, "He said thank you. He folded his coat and got up, and then it was only sunshine. There's still all that light downstairs.",
     "Bettany is on the right, with the buns. Hear both ideas before you choose."},
    {1, {0, PLACE_SEAT + LAMP_SEAT, "Hear Nod's idea"}, "Bettany would share it, every winter, for ever. That means every road kept open, and never missing a meeting.",
     "Nod has a yellow lamp on the back of the chair. Hear both ideas before you choose."}};
static const Chapter store = {1, {0, STORE_STAIRS, "Down to the sunlight store"},
                              "It's three votes each. The sixth chair is for whoever lives here next year, and they all looked at me.",
                              "The stairs are at the back of the round room. Looking doesn't choose anything."};
static const Chapter choose = {1, {0, SHARED_WHEEL, "Choose a wheel. No hurry"},
                               "Two wheels. One shares the light every winter. One gives it all back. Both are kind, and both are hard work.",
                               "Bettany's wheel is on the left. Nod's is on the right. Each one tells you what it costs, and asks you twice."};
static const Chapter home = {1, {0, RIME_QUAY, "Fly home with Rime"},
                             "The lid came off, and everybody in King's Rest stood in the street with their mouths open. Now I want to go home.",
                             "Rime is waiting on the quay. She says there's something the matter with the bell. A good something."};
static const Chapter ring = {1, {0, TOWN_ROPE, "Ring the bell"},
                             "Somebody has untied the rope. Nobody will say who. It's hanging there, just the right height.",
                             "The bell is in the middle of Brindlewick, across from Orrin. The rope is on the side by the Copper Kettle."};
static const Chapter shared = {0, {0, -1, "The Shared Dawn   /   Same time next spring"},
                               "We share the light, a bit each, every winter. We keep the roads open, and every spring we meet and argue about it.",
                               "There's one empty chair at the table. It's for whoever lives here next year."};
static const Chapter returned = {0, {0, -1, "The Returned Hours   /   All of it, home again"},
                                 "We gave back every hour. King's Rest is learning to knit. Winter comes, and then it goes, and nobody minds as much as they thought.",
                                 "There's one empty chair at the table. It's for whoever lives here next year."};
const Chapter *meetingChapter(const Save *p) {
    unsigned k = p->table;
    if (!(k & ASKED_CHAIRS))
        return &begin;
    if (!(k & ENTERED_ROUND))
        return &room;
    for (int i = 0; i < FIRES; i++)
        if (guestIn(p, i))
            return hello + i;
    if (!(k & KING_UP))
        return !(k & TABLE_SET)    ? &seats
               : !(k & TOOK_CHAIR) ? &chair
               : !(k & SIXTH_SET)  ? &sixth
               : !(k & KING_WOKE)  ? &wake
               : !(k & ANSWERED)   ? answers
               : !(k & ANSWERED << 1) ? answers + 1
               : !(k & ANSWERED << 2) ? answers + 2
                                      : &warm;
    if (!(k & DAWN_CAME))
        return !(k & HEARD_SHARED)     ? hearTwo
               : !(k & HEARD_RETURNED) ? hearTwo + 1
               : p->area != SUN_STORE  ? &store
                                       : &choose;
    if (!(k & RANG_HOME)) // From the quay, or anywhere else you wandered off to
        return p->area >= KINGS_REST && p->area <= BAD_WINTER ? &home : &ring;
    return k & SHARED_DAWN ? &shared : &returned;
}
static bool collectingGuests(const Save *p, int quest) {
    return quest == Q_MEETING && (p->table & ENTERED_ROUND) && (p->table & ALL_GUESTS) != ALL_GUESTS;
}
const Task *tableTask(const Save *p, int quest) {
    static const Task up = {0, STORE_UP, "Up to the round room"}, out = {0, ROUND_OUT, "Out to the long hall"},
                      warmUp = {0, WINTER_OUT, "Out to the warm"};
    if (p->area == BAD_WINTER)
        return &warmUp;
    bool mine = quest == Q_MEETING && !completed(p, Q_MEETING);
    const Task *next = &meetingChapter(p)->task;
    if (mine && !(p->city & TOLD_QUILL) && p->area != SUN_STORE && p->area != ROUND_ROOM)
        return cityTask(p, Q_CITY);
    if (collectingGuests(p, quest)) {
        static const Task guests[] = {{0, ROUND_OUT, "Out to meet the guests"},
                                      {0, PALACE_OUT, "Meet guests in square"}};
        if (p->area == ROUND_ROOM || p->area == LONG_HALL)
            return &guests[p->area == LONG_HALL];
    }
    if (mine && next->site >= 0) {
        int to = sites[next->site].area;
        return to == p->area ? next : roadTo(p->area, to);
    }
    return p->area == SUN_STORE ? &up : p->area == ROUND_ROOM ? &out : NULL;
}
const char *tableHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == BAD_WINTER)
        return p->table & BEAT_WINTER ? "It's spring in here now. The little ones still like to hop about. The way out is at the south end."
                                      : "Everything in here is cold. There are four stoves. What happens if you light them? Going home is allowed.";
    const Task *t = tableTask(p, quest);
    int site = t ? t->site : -1;
    if (collectingGuests(p, quest)) {
        if (site == ROUND_OUT)
            return "You found the room! The guests are in the square. Go out the little door, then south through the hall.";
        if (site == PALACE_OUT)
            return "Rime has brought the guests. Go south through the palace doors and say hello in the square.";
    }
    return site == STORE_UP      ? "The stairs up are at the south side of the store."
           : site == ROUND_OUT   ? "The little door is at the south side of the round room."
           : site == ROUND_DOOR  ? "The little door is at the far end of the long hall, on the left of the big gold chair."
           : site == PALACE_OUT  ? "The doors are at the south end of the hall."
           : site == PALACE_DOOR ? "The palace doors are at the top of the square."
           : p->city & TOLD_QUILL ? meetingChapter(p)->hint
                                  : cityHint(g, Q_CITY);
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.table |= fact;
    g->sound = sound;
    leadQuest(g, Q_MEETING);
    g->save = 1;
    return line;
}
static bool shares(const Save *p) {
    return p->table & SHARED_DAWN;
}
// What King's Rest says, now that there's something to say. NULL leaves it to the city.
const char *tableWords(Game *g, int site) {
    const Save *p = &g->p;
    unsigned k = p->table;
    bool dawn = k & DAWN_CAME, home = k & RANG_HOME, odd = p->sunrises & 1;
    if (site == QUILL && (p->city & TOLD_QUILL) && !(k & ASKED_CHAIRS))
        return learn(g, ASKED_CHAIRS, GUEST_CALL,
                     "They've said yes! All five! The dragon post is QUICK. They'll be here in a minute. Where will they SIT? There's a little door I've never tried. Would you?");
    if (!(k & ASKED_CHAIRS))
        return NULL;
    switch (site) {
    case QUILL:
        return !dawn && p->sunrises % 3 == 1 ? "Dear Hushwater. I am so sorry. No, that's not enough. Dear Hushwater, I am coming to say so myself."
               : !dawn && p->sunrises % 3 == 2 ? "I can't just switch it off. There's a thousand people in their socks. It has to be all of us, at one table. I've counted the chairs twice."
               : !dawn ? "I've sharpened nine pencils. I've never been to a meeting. Do I say something? I'll just write down what everybody else says."
               : !home ? "I'm writing it down. 'The sun came up.' I've put the time. I've put 'lovely'. Is that allowed? I'm leaving it in."
               : odd ? "I answer letters now. You open them FIRST. It makes such a difference."
                     : "The queue ropes are bunting. Bettany's idea. And the sign says NOW SERVING EVERYBODY. That was mine.";
    case BETTANY:
        return !dawn       ? "Five sorts of bun, one for each valley. I've had to guess about Emberfall. I've gone with 'burnt'."
               : !home     ? "It's BLUE. All of it. I've left six trays in the oven and I don't even care. Look at it!"
               : shares(p) ? odd ? "Emberfall sent coal and Gannet Farm sent flour. We sent buns. I think we did best out of that, but don't say so."
                                 : "It was my turn to clear the pass road. I've never been so cold in my life. I had a LOVELY time."
               : odd ? "The oven runs on wood now. I burned eleven loaves. The twelfth was the best thing I've ever made."
                     : "First frost this morning. I was so frightened. Then everybody came round to mine with a blanket.";
    case POSY:
        return !(k & ALL_GUESTS)  ? "There's a DRAGON on the quay! She's flying everybody in, and home again for tea, and back. I waved. She waved BACK."
               : !dawn            ? "Everybody's gone in to talk. I'm keeping the window lit, so they can find their way out again."
               : !home            ? "That's the REAL one? The real sun? Is it going to stay like that? Can I stay up and check?"
               : odd ? "It gets dark, and then it gets LIGHT. All by itself! I still do the lamps. Now people say 'ooh'."
                     : "I went to sleep, and when I woke up it was a DIFFERENT DAY. Did you know about this?";
    case CITY_CLOCK:
        return home ? "Tick. Somebody has wound it up. It says it's next year, and it sounds very proud of itself."
               : dawn ? "Tick. Then, after a bit, tock. It sounds as surprised as anybody."
                      : NULL;
    case TAKE_NUMBER:
        return home ? "NOW SERVING EVERYBODY, says the sign. The machine still gives you a number. You get 1. So does everybody." : NULL;
    case YEAR_NOTICE:
        return dawn ? "NEW YEAR: TONIGHT! BRING A BALLOON. The very small person in the drawing has been given a very big smile." : NULL;
    case VOICE_HORN:
        return !(k & KING_UP) ? NULL : "It's quiet. Somebody has put a pot of flowers in it. If you listen hard, you can hear a bee.";
    case LETTER_HOLES:
        return dawn ? "They've all been opened. Every one has an answer pinned to it. The answers are quite long, and most of them start with 'sorry'." : NULL;
    case WARM_PIPE:
        return !dawn ? NULL
               : shares(p) ? "All five marks are shining, and there's a tap on it now. OPEN IN WINTER, says a label. CLOSE IN SPRING. THAT MEANS YOU, POSY."
                           : "It's cold, and there's a row of flowerpots along the top. Somebody has knitted it a scarf anyway.";
    case GOLD_CHAIR:
        return !(k & TABLE_SET)    ? NULL
               : !(k & TOOK_CHAIR) ? learn(g, TOOK_CHAIR, WOOD_LOW,
                                           "You take hold of the small chair and lift. All that gold, and it isn't even nailed down. You put his coat over your arm, too.")
                                   : "A very big gold chair with a hole in the middle. There's gray fur on the cushion. The cat from the quay has been trying it out.";
    default:
        return NULL;
    }
}

// Word gets home before the traveler does. Three mornings in every four, so
// that nobody forgets whatever else they had to say.
const char *homeWords(const Save *p, int site) {
    if (!(p->table & RANG_HOME) || (p->sunrises & 3) == 3)
        return NULL;
    bool one = shares(p), odd = p->sunrises & 1;
    switch (site) {
    case KEEPER:
        return odd ? "That was YOU on the rope? I was halfway up to the bell in one sock. I sat down on the squeaky step, and I stayed there till she stopped."
                   : "I told the bell all about it. King's Rest, the little chair, the lot. She already knew. She was there, in a way. She rang.";
    case INNKEEPER:
        return odd ? "I always kept a chair by the window for nobody. Turns out that's what it was for. Sit in it, then. You're somebody."
                   : "I sat down for breakfast this morning. WITH everybody. Pip burned the toast. It was the best toast I've ever had.";
    case SAGE:
        return odd ? "Three hundred years of wrong guesses in these books. I've started a new page. It just says 'Somebody went and asked'."
                   : "I had eleven ideas about who sat on that throne. 'Nobody' wasn't one of them. I'm thrilled. I've had to buy more ink.";
    case PIP:
        return odd ? "Nobody in the chair! I guessed a very big owl. Can I see the bell rope? I only want to look. I'm holding my hands behind my back."
                   : "I've made a sundial out of a frying pan. It's lunch o'clock. It's nearly always lunch o'clock. I might have put it on crooked.";
    case STRANGER:
        return odd ? "A crown is a circle, I said. I never guessed it was a ring of chairs. I've tied a knot for it. Six loops. One's empty."
                   : "People ask me the way to King's Rest now. I tell them to follow the road until somebody offers them a bun.";
    case WICK:
        return odd ? "You rang the bell! Every lamp on my model jumped. I lit the high windows first, then I sat on my ladder and watched the sun do the rest."
                   : NULL;
    case BROCK:
        return odd ? "So the tired voice was only going round. All those lamps put out, and nobody there. I've written it in the log, and I've lit every one."
                   : "The sun came up over the fort, and I still lit the lamps at seven. The wolves like the dark just as much as they ever did. So do I, nearly.";
    case DOT:
        return odd ? NULL : "You told the voice it could stop! I'd have told it too. I'd have said please. Then I'd have said bedtime.";
    case SEDGE:
        return odd ? "Nod wrote to me! One line. 'It is very quiet, are you all right?' I wrote back in capitals."
                   : "I sat at that table dripping, and nobody said a word about the puddle. That's how I knew it would be all right.";
    case YARA:
        return one ? "A baker cleared half my road! In slippers! I gave her a rope and a hat. She's coming again on Tuesday."
                   : "I took the city my spare jumpers. They'd got them on upside down. They looked so proud that I left it.";
    case MARRAM:
        return odd ? "My glass chair's in a palace! It's a bit wonky. The small one sits right next to it. I think they like each other."
                   : "I waved a lamp at King's Rest last night. Somebody waved one back. That's two more of us than there used to be.";
    case NOD:
        return odd ? "I said something out loud. In front of people. I've been thinking about it all week. I might say something else."
                   : one ? "A bit of the light came home. Only a bit, and they asked first. That's all we ever wanted. Asking."
                         : "The light came home. All of it. It was so bright that we had to go and find hats.";
    case ONDRA:
        return odd ? "They're still using my stool. A smith's stool in a palace! It leaves a round mark on the carpet. I'm told it's an honor."
                   : one ? "We sent King's Rest some coal, and they sent a cake back. I'd call that a proper trade."
                         : "King's Rest wrote to ask how you light a stove. I sent a stove. And Shale, to explain it quietly.";
    default:
        return NULL;
    }
}

static const char *const comes[FIRES] = {
    "Sedge has brought a boat seat, and is still dripping. 'I came by dragon, and I STILL got wet. Is there tea? Which way's the table?'",
    "Yara has a chair on her back and rope round her middle. 'Rime says I scream. I sing. It's different. Lead on, then!'",
    "Marram is eating a bun. 'There are bits of MY window in that lamp! I've brought a glass chair. Nobody breathe on it.'",
    "Nod whispers. 'You did it. You put it in somebody's hand. I've brought the other forty-one, in case. And a cushion.'",
    "Ondra puts down an iron stool, and the street shakes. 'Yours would fit in a bag. Mine won't. Mind, it's still warm. Where do you want me?'"};
static const char *const badge[FIRES] = {"Sedge   /   A blue river", "Yara   /   A white wing", "Marram   /   A green glass", "Nod   /   A yellow lamp",
                                         "Ondra   /   A red hammer"};
static const char *seat(Game *g, int i) {
    char line[72];
    g->sound = WOOD_LOW;
    bool right = swapChair(&g->seating, i);
    if (seatedWell(&g->seating)) {
        learn(g, TABLE_SET, TRUE_NOTE, "");
        note(g, "Everybody fits!   /   And there's one place left");
        return NULL;
    }
    if (right)
        g->sound = CHIME;
    snprintf(line, sizeof line, "%s%s", badge[g->seating.at[i]], right ? "   /   That's it!" : "");
    note(g, line);
    return NULL;
}
// Three things he says, and the one person who can answer each of them.
static const char *speakUp(Game *g, int who) { // 0 to 4 are the seats, then Quill, then Bettany
    static const int knows[] = {LAMP_SEAT, FIRES, WING_SEAT};
    // Preserve one page and one input. Each speaker finishes before the king replies.
#define ANSWER(first, rest) {first " " rest, sizeof(first)}
    static const struct {
        const char *page;
        uint8_t voice;
    } say[] = {
        ANSWER("'It was somebody's,' says Nod, quite loudly. 'You hurt the sleeper.'",
               "The light goes still. 'Oh, no. Nobody ever asked me to stop. I would have.'"),
        ANSWER("'Hushwater did,' says Quill. 'Forty-two times. I stamped forty-one. I'm so sorry.'",
               "The king shivers. 'But if I stop, the winter will come back.'"),
        ANSWER("'Every year!' says Yara. 'You put on a jumper. Then it goes!'",
               "'It... goes?' he says. 'Who'll keep them warm?' Nod puts a hand up. Then everybody does.")};
#undef ANSWER
    static const char *const nudge[][FIRES + 2] = {
        {"'It ran warm past my boat,' says Sedge. 'But I don't know where it came from. Who lives nearest the one asleep?'",
         "'Not from the snow, I can tell you that,' says Yara. 'Try somebody from under the ground.'",
         "'We only had the crumbs,' says Marram. 'Ask somebody who was there. Somebody quiet.'", "",
         "'I saw the splinter,' says Ondra. 'But it's Nod who sat up with the patient. Go on, Nod.'",
         "'That one isn't in my files,' says Quill. 'But there's somebody here who wrote a letter about it.'",
         "'I never knew it was anybody's,' says Bettany. 'Look at the one with the lamp. They've gone pink.'"},
        {"'I shouted,' says Sedge. 'Does that count? Somebody must have had it in writing.'", "'We sent it by post,' says Yara. 'Who opens the post?'",
         "'We wrote,' says Marram. 'Everybody wrote. Who had all the letters?'", "Nod only points, very politely, at Quill. The clerk in blue studies the floor.",
         "'We sent a plate,' says Ondra. 'A big iron one. Ask whoever has the stamp.'", "",
         "'Don't look at me, love,' says Bettany. 'Look at the one trying to hide behind a pencil.'"},
        {"'We mostly get rain,' says Sedge. 'You want somebody who knows about snow.'", "",
         "'It's only windy, at the beach,' says Marram. 'Who has the woolliest hat?'", "'We don't have weather,' whispers Nod. 'It sounds lovely.'",
         "'It's always hot at mine,' says Ondra. 'Ask the one with a snowball in her pocket.'",
         "'I have a form about winter,' says Quill. 'It's blank. Is there anybody who's been in one?'",
         "'That's what I was scared of, too,' says Bettany. 'I'd like to hear from somebody who's done it.'"}};
    unsigned k = g->p.table;
    int round = !(k & ANSWERED) ? 0 : !(k & ANSWERED << 1) ? 1 : 2;
    if (who != knows[round]) {
        if (round == 1 && who == LAMP_SEAT)
            g->roomVoice = 1; // Nod only points.
        return nudge[round][who];
    }
    g->roomVoice = say[round].voice;
    if (who == WING_SEAT)
        g->offerLeft = OFFER_TICKS;
    return learn(g, (unsigned)ANSWERED << round, round == 2 ? TRUE_NOTE : DEEP_BELL, say[round].page);
}
const DawnVote dawnVotes[TABLE_VOTES] = {
    [RIVER_SEAT] = {true, "Sedge", "A river is for sharing.",
                    "'Share it,' says Sedge. 'A river's no good if everybody keeps their own bit.'"},
    [WING_SEAT] = {true, "Yara", "I'll keep the pass open.",
                   "'Share it,' says Yara. 'I'll do the pass road. I do it anyway.'"},
    [GLASS_SEAT] = {false, "Marram", "Sunshine ought to be let out.",
                    "'Give it back,' says Marram. 'It was sunshine. It ought to be let out.'"},
    [LAMP_SEAT] = {false, "Nod", "Let the sleeper keep its light.",
                   "'Give it back. All of it. Then nobody is owed. It costs, too. Real winters here, stoves to build, and the first year will be hard.'"},
    [HAMMER_SEAT] = {false, "Ondra", "I'll teach them to build stoves.",
                     "'Give it back,' says Ondra. 'I'll teach them stoves. Good stoves. No splinters.'"},
    [BAKER_VOTE] = {true, "Bettany", "Warm bread for everyone in winter.",
                    "'Share it. Everybody warm, every winter. It costs, mind. Every road kept open, for ever, by all of us. And nobody EVER misses the spring meeting.'"},
};

static const char *bettanySays(Game *g) {
    unsigned k = g->p.table;
    if ((k & KING_WOKE) && !(k & ALL_ANSWERED & ANSWERED << 2))
        return speakUp(g, FIRES + 1);
    if (!(k & KING_UP))
        return "'Is that HIM?' whispers Bettany. 'He looks like my grandad. Somebody ought to go and say hello.'";
    if (!(k & HEARD_SHARED))
        return learn(g, HEARD_SHARED, CHIME, dawnVotes[BAKER_VOTE].speech);
    return "'Mine's the wheel on the left. Sharing's lovely, but it's never finished. That's all I'm saying. Bun?'";
}
static const char *quillSays(Game *g) {
    unsigned k = g->p.table;
    if ((k & KING_WOKE) && !(k & ALL_ANSWERED & ANSWERED << 2))
        return speakUp(g, FIRES);
    return !(k & KING_UP) ? "'I'll stand,' says Quill. 'We've been sitting on everybody else's chairs for three hundred years.'"
                          : "'That's three for sharing and three for giving it back,' says Quill. 'I've counted twice. It's you, I'm afraid. No hurry.'";
}
static const char *neighborSays(Game *g, int i) {
    unsigned k = g->p.table;
    static const char *const waiting[FIRES] = {"'It rocks a bit,' says Sedge, very pleased. 'Just like home.'", "'Best seat in the house,' says Yara. 'I can see who's got the biscuits.'",
                                               "'Nobody lean back,' says Marram.", "'It's nice to be asked,' whispers Nod.",
                                               "'The sixth stool's for a visitor to sit on,' says Ondra. 'And the sixth hook's for a visitor's COAT. All this time!'"};
    static const char *const later[FIRES] = {
        "Sedge has left a cushion on the chair. It's shaped like a fish.", "There's a jumper on the back of Yara's chair, for whoever's cold.",
        "Marram's chair has a small sign on it. DO NOT LEAN BACK.", "Nod's chair has a night light under it. It's on.",
        "Ondra's stool has stopped being warm. Somebody has written NICE STOOL on it in chalk."};
    if (k & DAWN_CAME)
        return later[i];
    if (!(k & KING_WOKE))
        return waiting[i];
    if (!(k & ANSWERED << 2))
        return speakUp(g, i);
    if (!(k & KING_UP)) {
        g->roomVoice = 1;
        return "Everybody has a hand up. Even Nod. Especially Nod.";
    }
    if (i != LAMP_SEAT)
        return dawnVotes[i].speech;
    if (!(k & HEARD_SHARED))
        return "'Hear Bettany first,' whispers Nod. 'It's harder for them. Then I'll say mine.'";
    if (!(k & HEARD_RETURNED))
        return learn(g, HEARD_RETURNED, CHIME, dawnVotes[i].speech);
    return "'Mine's the wheel on the right,' whispers Nod. 'I'll still be your friend if it's the other one.'";
}
static const char *smallChair(Game *g) {
    unsigned k = g->p.table;
    if (!(k & TOOK_CHAIR))
        return "A small place, with nothing worn away at all. FOR WHOEVER LIVES HERE NEXT YEAR. It needs a chair. You know where there is one.";
    if (!(k & SIXTH_SET))
        return learn(g, SIXTH_SET, TONE_LOW,
                     g->p.ledger & KEYSTONE
                         ? "You put the small chair down. It fits. Five faces shine in your hollow band. The light slips down the walls and sits in the sixth place."
                         : "You put the small chair down. It fits. And all the gold light in the palace comes quietly down the walls, and sits on it.");
    if (!(k & KING_WOKE))
        return learn(g, KING_WOKE, DEEP_BELL,
                     "'Have I kept them warm?' He's made of old sunshine, and so tired. 'There was plenty. It was only lying in the ground. It wasn't anybody's.'");
    if (!(k & ANSWERED))
        return "'It was only lying in the ground,' he says. 'It wasn't anybody's.' Look round the table. Somebody can tell him.";
    // The order is the traveler's evidence. Hearing it is optional.
    if (!(k & ANSWERED << 1) && (g->p.choir & HEARD_ORDER))
        return "'Nobody ever asked me to stop.' You repeat his words. 'Leave no witnesses.' He looks down at his hands. 'I gave that order. Who tried to tell me?'";
    if (!(k & ANSWERED << 1))
        return "'But nobody ever asked me to stop,' he says. 'Not once. I would have.' Look round the table. Somebody can tell him.";
    if (!(k & ANSWERED << 2))
        return "'If I stop, the winter will come back,' he says. His hands shake. Look round the table. Somebody can tell him.";
    if (!(k & KING_UP)) {
        g->kingRising = true;
        return learn(g, KING_UP, TRUE_NOTE,
                     "'It's warm,' you say. 'You can get up now.' 'So it is. Thank you.' He folds his coat. And he gets up.");
    }
    g->kingRising = false;
    if (!(k & DAWN_CAME))
        return "The chair is empty again. It's still a bit warm. Everybody is looking at you, in a kind way.";
    return "FOR WHOEVER LIVES HERE NEXT YEAR. It's empty. That's how you know it's working.";
}

static void arrive(Game *g, int door, int dx, int dz) {
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    vaultArrival(g, door, dx, dz);
    wakeWinter(g);
    if (!(g->p.table & TABLE_SET))
        muddle(&g->seating);
    g->pin = pin;
    g->pitch = .05f;
    note(g, places[g->p.area].name);
}
static void refresh(Game *g) {
    g->p.hp = 100;
    g->mana = g->energy = 100;
    g->sound = RUSTLE;
}
// The light goes home first thing. If it's dark out, it isn't for long.
static void untilMorning(Save *p, bool always) {
    enum { HOUR = 60 * MINUTE_TICKS, EIGHT = 2 * HOUR };
    if (!always && p->clock >= HOUR && p->clock < 11 * HOUR)
        return;
    if (p->clock > EIGHT)
        passTime(p, DAY_TICKS - p->clock);
    passTime(p, EIGHT - p->clock);
}
static void look(Game *g, int plan) {
    g->page = DAWN_CHOICE;
    g->row = plan;
    g->dawnSure = g->dawnVotes = false;
    g->notice = 0;
    g->sound = UI;
}
void dawnInput(Game *g, unsigned h) {
    if (!h)
        return;
    if (h & (B | SELECT | START)) {
        if (h != B || (!g->dawnSure && !g->dawnVotes))
            g->page = PLAY;
        g->dawnSure = g->dawnVotes = false;
        g->sound = UI;
        return;
    }
    if (h & X) {
        // Coming back from the tally always gives you the cost and
        // both decisions again, even if you were about to turn it.
        g->dawnVotes = !g->dawnVotes;
        g->dawnSure = false;
        g->sound = UI;
        return;
    }
    if (g->dawnVotes || h != A)
        return;
    g->sound = UI;
    if (!g->dawnSure) {
        g->dawnSure = true;
        return;
    }
    Save next = g->p;
    next.table |= g->row ? RETURNED_HOURS : SHARED_DAWN;
    untilMorning(&next, true);
    g->page = PLAY;
    if (!valid(&next))
        return;
    g->p = next;
    g->dawnTurn = DAWN_TICKS;
    g->save = 1;
    g->sound = TRUE_NOTE;
    leadQuest(g, Q_MEETING);
    note(g, g->row ? "The Returned Hours   /   Here it comes!" : "The Shared Dawn   /   Here it comes!");
}
static const char *stoveLit(Game *g, int i) {
    if (g->stovesLit >> i & 1)
        return NULL;
    g->stovesLit |= 1 << i;
    g->sound = OVEN_DOOR;
    int lit = 0;
    for (int k = 0; k < STOVES; k++)
        lit += g->stovesLit >> k & 1;
    // Anybody small and cold comes to warm their hands.
    for (int n = WINTER_FOES; n < WINTER_FOE; n++) {
        Enemy *e = g->enemy + n;
        if (e->hp > 0 && dist(e->x - stoves[i].x, e->z - stoves[i].z) < 7) {
            e->hp = 0;
            e->fading = STILL_TICKS;
            winterWon(g, n);
        }
    }
    Enemy *big = g->enemy + WINTER_FOE;
    if (lit == STOVES && big->hp > 0) {
        big->hp = 0;
        big->fading = STILL_TICKS;
        winterWon(g, WINTER_FOE);
        return NULL;
    }
    if (big->hp > 0) {
        big->stun = 70;
        big->wind = big->drive = 0;
    }
    note(g, lit == 1 ? "It's lit!   /   The winter got smaller" : lit == 2 ? "Two stoves!   /   It's dripping" : "Three stoves!   /   One more");
    return NULL;
}
const char *tableVisit(Game *g, int site) {
    g->roomVoice = 0;
    Save *p = &g->p;
    unsigned k = p->table;
    if (site >= SQUARE_GUEST && site < SQUARE_GUEST + FIRES) {
        int who = site - SQUARE_GUEST;
        const char *line = comes[who];
        if (who == HAMMER_SEAT && !(p->ember & TOLD_ONDRA))
            line = "Ondra sets down an iron stool. 'Mind, it's still warm. The fire hasn't gone out once! Come by the forge when we're home. I've got something for you.'";
        return learn(g, (unsigned)MET_GUEST << who, GUEST_CALL, line);
    }
    if (site >= PLACE_SEAT && site < PLACE_SEAT + FIRES)
        return k & TABLE_SET ? neighborSays(g, site - PLACE_SEAT) : seat(g, site - PLACE_SEAT);
    if (site >= STOVE && site < STOVE + STOVES)
        return stoveLit(g, site - STOVE);
    switch (site) {
    case RIME_QUAY:
        if (!(k & DAWN_CAME) && !(p->snow & WOKE_RIME))
            return "'Sixteen trips,' says the dragon. 'SIXTEEN. I'm Rime. I was having a nap. And one of them brought a stool made of iron.' She's enjoying herself enormously.";
        if (!(k & DAWN_CAME))
            return "'Sixteen trips,' says Rime. 'SIXTEEN. And one of them brought a stool made of iron.' She's enjoying herself enormously.";
        if (!(k & RANG_HOME))
            untilMorning(p, false);
        enter(g, FIELD, sites[TOWN_ROPE].x - 1.4f, sites[TOWN_ROPE].z - 3);
        g->p.yaw = g->face = .4f;
        if (!(k & RANG_HOME))
            leadQuest(g, Q_MEETING);
        g->sound = RUSTLE;
        note(g, "Home again   /   Rime has gone for her breakfast");
        return NULL;
    case ROUND_DOOR:
        p->table |= ENTERED_ROUND;
        g->save |= !(k & ENTERED_ROUND);
        if (!(k & ENTERED_ROUND))
            leadQuest(g, Q_MEETING);
        arrive(g, ROUND_OUT, 0, 1);
        if (!(k & ENTERED_ROUND) && collectingGuests(p, p->tracked) && !g->pin)
            note(g, "Room found!   /   Meet the guests in the square");
        return NULL;
    case ROUND_OUT:
        arrive(g, ROUND_DOOR, 0, -1);
        return NULL;
    case ROUND_WORDS:
        return "Round the wall, in very old letters: WHAT WE BORROW, WE BRING BACK. IF YOU CAN'T REACH THE TABLE, WE'LL MOVE THE TABLE.";
    case SIXTH_PLACE:
        return smallChair(g);
    case QUILL_STAND:
        return quillSays(g);
    case BETTANY_STAND:
        return bettanySays(g);
    case STORE_STAIRS:
        p->table |= ENTERED_STORE;
        g->save |= !(k & ENTERED_STORE);
        arrive(g, STORE_UP, 0, 1);
        return NULL;
    case STORE_UP:
        arrive(g, STORE_STAIRS, 0, -1);
        return NULL;
    case SUN_TANK:
        return !(k & DAWN_CAME) ? "Five tanks of old sunshine, one for each valley. Three hundred years of mornings. It's like standing next to a very big cat."
               : shares(p)      ? "The tanks are half full. There's a chart on the wall with five colors on it, and somebody's sum, and somebody else's better sum."
                                : "The tanks are empty, and very clean. Somebody has put a goldfish in one. It has the best house in Avarra.";
    case SHARED_WHEEL:
    case RETURN_WHEEL:
        if (k & DAWN_CAME)
            return (site == RETURN_WHEEL) == !shares(p) ? "This is the one you turned. There are six handprints on it, and one of them is yours."
                                                        : "This one stays still. Somebody has hung their hat on it.";
        if (!(k & HEARD_SHARED) || !(k & HEARD_RETURNED))
            return "Two big wheels, side by side. It wouldn't be fair to touch them until you've heard both ideas. Bettany has one, and so does Nod.";
        look(g, site == RETURN_WHEEL);
        return NULL;
    case TOWN_ROPE:
        g->bellSwing = SWING_TICKS;
        if (k & RANG_HOME) {
            g->sound = DEEP_BELL;
            note(g, "Dong!   /   Somebody, somewhere, looks up");
            return NULL;
        }
        untilMorning(p, false);
        gainExperience(p, 150);
        p->table |= RANG_HOME;
        earnedOutfit(g, DAWN_COAT);
        leadQuest(g, Q_MEETING);
        g->save = 1;
        g->sound = DEEP_BELL;
        g->endingFrom = 0;
        g->page = FINALE;
        g->row = 0;
        g->notice = 0;
        return NULL;
    case WINTER_DOOR:
        if (!(k & READ_WINTER))
            return learn(g, READ_WINTER, TONE_LOW,
                         "DANGER. The bad winter. The one he was so frightened of. It's still in here, and it doesn't listen to anybody. You never need to go in.");
        p->table |= ENTERED_WINTER;
        g->save |= !(k & ENTERED_WINTER);
        arrive(g, WINTER_OUT, 0, 1);
        note(g, "The Bad Winter   /   Danger past the gold line");
        return NULL;
    case WINTER_OUT:
        arrive(g, WINTER_DOOR, -1, 0);
        return NULL;
    case WINTER_LAMP:
        refresh(g);
        return "A lamp, a blanket and somebody's mittens on a string. The snow never comes this side. Health, stamina and mana restored.";
    case SLEDGE_CHEST: {
        if (k & SLEDGE_HOARD)
            return "Just the sledge. It has 'MINE' scratched on the bottom, in very old, very small letters.";
        const char *wait = packFind(p, 60, SKY_GLASS, 3,
                                    "There's something good in here, but your bag is full. It'll keep.");
        if (wait)
            return wait;
        p->table |= SLEDGE_HOARD;
        g->save = 1;
        g->sound = CHIME;
        return "A sledge, all snowed in. Tied on the back are 60 coins and three bits of sky glass. Somebody meant to come back for this.";
    }
    case SNOWDROP:
        if (k & LAST_ICICLE)
            return "One snowdrop. Then you look again, and there are about a hundred.";
        p->table |= LAST_ICICLE;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "Where the winter was, there's a snowdrop, and one small icicle that doesn't melt. You may have it. Frost will hold on a bit longer now.";
    default:
        return NULL;
    }
}

// What happened next. One page at a time, and the last page has your name on it.
int finaleCount(const Save *p) {
    (void)p;
    return FINALE_PAGES;
}
// Collect the text and any further news in one pass over earned outcomes.
StoryCard finaleCard(const Save *p, int i, int *extra) {
    if (extra)
        *extra = 0;
    static char line[220];
    bool one = shares(p);
    StoryCard card = {.plate = ROPE_PLATE, .quest = Q_MEETING, .title = "Dong!",
                      .memory = "It rang all the way to the sea. In the Underdeep somebody turned over, and smiled. Nobody ever did find out who untied the rope."};
    if (i == 0 || i >= MY_ROAD) {
        int count = myRoad(p, i - MY_ROAD, i ? &card : NULL);
        if (extra)
            *extra = count;
    } else if (i == 1)
        card = one ? (StoryCard){SHARED_PLATE, Q_MEETING, "The Shared Dawn",
                                 "Everybody put a bit of light in, and everybody took a bit out. The first winter, the pass road was cleared by a baker, a "
                                 "glass worker and a dragon.",
                                 NULL}
                   : (StoryCard){RETURNED_PLATE, Q_MEETING, "The Returned Hours",
                                 "Every borrowed morning went home. That first winter was a hard one. There were a great many stoves, and a great many "
                                 "jumpers, and nobody was by themselves.",
                                 NULL};
    else if (i == 2)
        card = (StoryCard){TABLE_PLATE, Q_MEETING, "And every spring",
                           one ? "Five neighbors carry five chairs up a very long hill, and argue until teatime. Then they do the sums again, and go home friends."
                               : "Five neighbors carry five chairs up a very long hill. There's nothing left to share out. They come for the buns.",
                           NULL};
    else if (i == MEANWHILE || i >= FINALE_PAGES) {
        int count = homeNews(p, i == MEANWHILE ? 0 : i - FINALE_PAGES + 1, &card);
        if (extra)
            *extra = count;
    } else if (i == 4)
        card = (StoryCard){EMPTY_CHAIR_CUT, Q_MEETING, "And the sixth chair",
                           "It's empty. It always will be. It's for whoever lives here next year, and that's a very good reason to leave things nice.", NULL};
    else if (i == 5) {
        char name[32];
        travelerName(p, name);
        snprintf(line, sizeof line, "The end. Except that Avarra is still here, and it's morning, and there's a road. Thank you%s%s.", p->name[0] ? ", " : "", p->name[0] ? name : "");
        card = (StoryCard){0, Q_MEETING, "The Hollow Crown", line, NULL};
    }
    return card;
}
// Reading never calls the bell, pays the reward or retries a save.
static void closeEnding(Game *g, unsigned h) {
    g->page = h & (START | SELECT) ? PLAY : RECAP;
    g->row = g->page == PLAY ? g->oldRow : g->endingFrom - 1;
    g->endingFrom = 0;
    g->sound = RUSTLE;
}
void finaleInput(Game *g, unsigned h) {
    if (g->endingFrom && (h & (START | SELECT | X))) {
        closeEnding(g, h);
    } else if (g->endingFrom && g->row >= FINALE_PAGES) {
        bool personal = g->row >= MY_ROAD;
        int first = personal ? MY_ROAD : FINALE_PAGES;
        int back = personal ? 0 : MEANWHILE;
        if (h & (B | Y))
            g->row = back;
        else if (h & (LEFT | L))
            g->row = g->row == first ? back : g->row - 1;
        else if (h & (A | RIGHT | R)) {
            int count = personal ? myRoad(&g->p, 0, NULL) : homeNews(&g->p, 0, NULL);
            g->row = g->row + 1 >= first + count ? back : g->row + 1;
        } else
            return;
        g->sound = RUSTLE;
    } else if (g->endingFrom && h == Y) {
        if (!g->row && myRoad(&g->p, 0, NULL))
            g->row = MY_ROAD;
        else if (g->row == MEANWHILE && homeNews(&g->p, 0, NULL))
            g->row = FINALE_PAGES;
        else
            return;
        g->sound = RUSTLE;
    } else if (h & (B | LEFT | L)) {
        if (g->row) {
            g->row--;
            g->sound = RUSTLE;
        } else if (g->endingFrom)
            closeEnding(g, h);
    } else if (h & (A | RIGHT | R)) {
        g->sound = RUSTLE;
        if (++g->row < FINALE_PAGES)
            return;
        if (g->endingFrom) {
            closeEnding(g, h);
            return;
        }
        g->row = 0;
        g->page = PLAY;
        g->bellSwing = SWING_TICKS;
        g->sound = BELL;
        if (g->card != CARD_OK)
            g->save = 1;
        note(g, "Good morning   /   The road goes on");
    }
}

// The bad winter. Everything in it is only cold.
bool winterFoe(int n) {
    return n >= WINTER_FOES && n < WINTER_END;
}
void wakeWinter(Game *g) {
    g->stovesLit = 0;
    g->winterCold = (g->p.table & BEAT_WINTER) ? 0 : 1;
    for (int n = WINTER_FOES; n < WINTER_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != BAD_WINTER || (n == WINTER_FOE && (g->p.table & BEAT_WINTER));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
int stovesBurning(const Game *g) {
    int n = 0;
    for (int i = 0; i < STOVES; i++)
        n += g->stovesLit >> i & 1;
    return n;
}
int winterBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (inLight(g, e->x, e->z)) // A bit of warmth goes a long way in here.
        amount += amount / 2;
    if (encounters[n].kind == BAD_WINTER_FOE)
        amount += amount * stovesBurning(g) / 4;
    return amount;
}
static int leafOf(int kind) {
    return kind == SNOWLING ? LEAF_SNOWLING : kind == FLURRY ? LEAF_FLURRY : LEAF_WINTER;
}
void winterWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    char line[80];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    p->table |= (unsigned)(SAW_SNOWLING | BEAT_SNOWLING) << (kind - SNOWLING);
    bookmark(g, leafOf(kind));
    if (kind == BAD_WINTER_FOE) {
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        for (int i = WINTER_FOES; i < WINTER_FOE; i++) // And everybody else notices it's spring.
            if (g->enemy[i].hp > 0) {
                g->enemy[i].hp = 0;
                g->enemy[i].fading = STILL_TICKS;
            }
        gainExperience(p, 110);
        giveCoins(g, 75);
        g->sound = TRUE_NOTE;
        snprintf(line, sizeof line, "%s", stovesBurning(g) == STOVES ? "It's spring!" : "It was only a winter");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        gainExperience(p, 4);
        giveCoins(g, 1);
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s", kind == SNOWLING ? "Snowling goes to get warm" : "Flurry blows over");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// A great slow swipe, snow off the roof, and a ring of frost along the floor.
void winterMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = turn == 2 && d < 9;
    e->move = turn == 1 || (turn == 2 && !e->pulse) || d > 4.4f ? e->pulse ? 0 : BLOTS : 0;
}
void tableTick(Game *g) {
    Save *p = &g->p;
    if (g->page != TALK)
        g->roomVoice = 0;
    if (g->offerLeft) {
        // A resumed traveler already has everyone volunteering. A quick
        // reader sees the hands rise in play, without a wait for input.
        bool reading = g->page == TALK && g->dialog == PLACE_SEAT + WING_SEAT && g->roomVoice > 1;
        if (p->area != ROUND_ROOM || (p->table & KING_UP && !g->kingRising))
            g->offerLeft = 0;
        else if (!g->kingRising && (g->page == PLAY || g->page == TALK) && (!reading || g->speaking > NOD_OFFERS))
            --g->offerLeft;
    }
    if (g->kingRising && (g->page != TALK || g->dialog != SIXTH_PLACE))
        g->kingRising = false;
    if (g->dawnTurn)
        --g->dawnTurn;
    if (g->bellSwing)
        --g->bellSwing;
    if (g->page != PLAY || p->area != BAD_WINTER)
        return;
    // Ease the thaw on the clock, even if a frame is skipped or drawn twice.
    // Two steps keep 96% of the old difference at the original cadence.
    float cold = (p->table & BEAT_WINTER) ? 0 : 1 - stovesBurning(g) / (float)STOVES;
    g->winterCold += (cold - g->winterCold) * .0202041f;
    for (int n = WINTER_FOES; n < WINTER_END; n++) {
        const Enemy *e = g->enemy + n;
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_SNOWLING << (kind - SNOWLING);
        if (e->hp <= 0 || (p->table & saw) || dist(e->x - p->x, e->z - p->z) > 9 || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        p->table |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}
