#include "game.h"
#include <math.h>
#include <stdio.h>

// The old post roads. Six letters, one very fast snail, and a road that's only
// there as far as the light goes.
#define TURN(words) words[g->post.again++ % COUNT(words)]

const OldLetter oldLetters[OLD_LETTERS] = {
    {SAGE, 0, 0, "Whoever minds the eggs, Hearthvale", "'Dear Egg Minder. This one hums. Is it meant to? I've put it by the bread, where it's warm. Please send a bigger basket.' Una's gone very pink.", "a bit of blue eggshell"},
    {AMA, 1, 1, "The orchard, Windmere", "'Dear Orchard. Thank you for the pears. The dragon ate them. Please send more pears. P.S. The dragon says hello. P.P.S. And pears.' Ama's laughing.", "a scale like a red leaf"},
    {HETTIE, 2, 2, "The Roadhouse, Bellwater", "'Dear Inn. We'll be late. Leave us the big bath, please, and a VERY long towel.' Hettie goes to look for a towel. It's only three hundred years late.", "a silver button"},
    {YARA, 0, 3, "The rope walk, the White Spine", "'I tied a knot in this for every mile, so you'd know how far away I'm waving from.' Yara counts them, twice. Then she waves back.", "a scale like frosted glass"},
    {WICK, 1, 4, "Any lamplighter, Blackroot", "'Lamps are going out all down the road. If you see this, light one. We can steer by one.' Wick doesn't say anything. Wick gets the matches.", "a scale as black as coal"},
    {JOSS, 2, 5, "The ferry, Bellbough", "'Do dragons pay by the leg, or by the wing? It wasn't on the sign.' Joss has a think. 'By the smile,' he says. He's writing back.", "a very small brass bell"}};
const signed char holeOrder[OLD_LETTERS] = {3, 5, 1, 0, 4, 2};
const bool crinkled[POST_LAMPS] = {false, false, true, false, true, false, true, true, false};

bool postOpen(const Save *p) { // Somebody who can light a lamp, and somebody who remembers the post
    return p->flags & DEED && lessonsPassed(p) && p->snow & WOKE_RIME;
}
int postFirst(const Save *p) { // Whichever story has to come before this one
    return postOpen(p) || p->post ? Q_POST : !(p->flags & DEED) || !(p->flags & HATCH) ? Q_BELL : !(p->snow & WOKE_RIME) ? Q_RIME : Q_POST;
}
int postLit(const Save *p) { // How far along
    int n = 0;
    while (n < POST_LAMPS && p->post & (unsigned)POST_LIT << n)
        n++;
    return n;
}
bool validPost(const Save *p) {
    // Entering sets the visit mark in the same step, before any save.
    // An edited location alone cannot start the story in the middle.
    if ((p->area == SORTING_ROOM && !(p->post & SAW_OFFICE)) ||
        (p->area == OLD_ROAD && !(p->post & SAW_OLD_ROAD)))
        return false;
    static const unsigned after[][2] = {{(unsigned)POST_BITS & ~(unsigned)ASKED_POST, ASKED_POST}, {MET_SORTER, SAW_OFFICE}, {SORTED_POST, MET_SORTER}, {SAW_OLD_ROAD, SORTED_POST},
                                        {EVERY_POST_LAMP, SAW_OLD_ROAD}, {EVERY_LETTER, EVERY_POST_LAMP}, {MAP_JOINED, EVERY_LETTER}, {LAMP_ANSWERED, MAP_JOINED}};
    const unsigned k = p->post;
    if (k & ~(unsigned)POST_BITS || (k && !postOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if (k & after[i][0] && (k & after[i][1]) != after[i][1])
            return false;
    return (k & EVERY_POST_LAMP) / POST_LIT == (1u << postLit(p)) - 1; // No gaps
}
float roadEnd(const Save *p) { // It isn't there after this
    const int n = postLit(p);
    return n == POST_LAMPS ? ROAD_DEEP : postLamps[n].z + 1.5f;
}
bool roadBlocks(const Save *p, int area, float x, float z, float r) {
    (void)x;
    return area == OLD_ROAD && z + r > roadEnd(p);
}
bool postSiteOpen(const Save *p, int site) {
    const unsigned k = p->post;
    if (site == OFFICE_DOOR)
        return k & ASKED_POST;
    if (site == SORT_TABLE)
        return k & MET_SORTER;
    if (site == LETTER_WALL)
        return k & SORTED_POST;
    if (site == ROAD_DOOR)
        return k & SORTED_POST;
    if (site == ROUND_MAP)
        return k & EVERY_LETTER;
    if (site >= POST_LAMP && site < POST_LAMP + POST_LAMPS)
        return site - POST_LAMP == postLit(p) && k & SAW_OLD_ROAD;
    if (site == ROAD_END)
        return postLit(p) == POST_LAMPS;
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, BILLOW, "See Auntie Billow"},
    "Auntie Billow leaves the lamps on for somebody. She says they still go out, somewhere. I want to know who.",
    "She's by the round hut on Hop Hill, over the stile from your back yard."};
static const Chapter door = {1, {0, OFFICE_DOOR, "Under the old tower"},
    "There used to be a post office in the bottom of the tower. Auntie Billow hasn't been in for years. She thinks she can hear a kettle.",
    "There's a small door on the west side of the tower, at the north end of Hop Hill."};
static const Chapter meet = {1, {0, EXPRESS, "Say hello to whoever that is"},
    "It IS a kettle. There's somebody in here. They're very small, and they've got a hat on.",
    "They're on the counter. Look down a bit."};
static const Chapter sort = {1, {0, SORT_TABLE, "Sort the last six letters"},
    "The post stopped on the first evening of the long night. Six letters never went out. Express has been looking after them ever since.",
    "Match the wax and the stamp to a pigeonhole. If it's the wrong one it only pops out again."};
static const Chapter lane = {1, {0, ROAD_DOOR, "The door to the old road"},
    "Letters go by road, and the road's gone out. All the lamps have. Express says it isn't there unless somebody can see it.",
    "It's the round door at the back of the post office. Bring your dragon."};
static const Chapter lamps = {1, {0, POST_LAMP, "Light the next lamp"},
    "The road comes back a bit at a time, one lamp's worth. We've got nine to do.",
    "Press A by a lamp, and she'll puff. If there's a crinkle asleep on it, the first puff wakes it up, and the second one's for the lamp."};
static const Chapter deliver = {1, {0, SAGE, "Deliver six old letters"},
    "The road's lit! Six letters, and only three hundred years late. The people they were for aren't there now. But somebody always is.",
    "Una, Ama, Hettie, Yara, Wick and Joss. Say hello, and you'll hand it over. Any order you like."};
static const Chapter join = {1, {0, ROUND_MAP, "Take the keepsakes to Express"},
    "Every family had kept something a post dragon left behind. Nobody knew what they were for. They've all got a bit of a line on the back.",
    "There's a round table in the post office with six dents in it."};
static const Chapter answer = {1, {0, ROAD_END, "Go to the end of the old road"},
    "Six roads, and they all go to the same place. It isn't on any map I've got. Express says it looks warm.",
    "Through the round door, and past the ninth lamp."};
static const Chapter done = {0, {0, -1, "Somebody put a lamp on"},
    "We lit ours, and a long way off, somebody lit theirs. Then another one. Then a whole row. They've been waiting for the post.",
    "Express is packing a very small bag."};
// clang-format on
int nextLetter(const Save *p) { // Somewhere you are already, if there is one
    int first = -1;
    for (int i = 0; i < OLD_LETTERS; i++)
        if (!(p->post & (unsigned)LETTER_GIVEN << i)) {
            if (sites[oldLetters[i].who].area == p->area)
                return i;
            first = first < 0 ? i : first;
        }
    return first;
}
const Chapter *postChapter(const Save *p) {
    static Chapter now;
    const unsigned k = p->post;
    if (k & SAW_OLD_ROAD && postLit(p) < POST_LAMPS) {
        now = lamps;
        now.task.site = POST_LAMP + postLit(p);
        return &now;
    }
    if (postLit(p) == POST_LAMPS && nextLetter(p) >= 0) {
        now = deliver;
        now.task.site = oldLetters[nextLetter(p)].who;
        return &now;
    }
    return !(k & ASKED_POST) ? &ask : !(k & SAW_OFFICE) ? &door : !(k & MET_SORTER) ? &meet : !(k & SORTED_POST) ? &sort : !(k & SAW_OLD_ROAD) ? &lane : !(k & MAP_JOINED) ? &join : !(k & LAMP_ANSWERED) ? &answer : &done;
}
const Task *postTask(const Save *p, int quest) {
    const bool here = p->area == SORTING_ROOM || p->area == OLD_ROAD;
    // Whatever you came in with, there's something to do in here
    if (here && postOpen(p) && !completed(p, Q_POST) && liveSite(NULL, postChapter(p)->task.site).area == p->area)
        quest = Q_POST;
    if (quest != Q_POST || completed(p, Q_POST) || postFirst(p) != Q_POST)
        return here ? roadTo(p->area, HOP_HILL) : NULL;
    static Task next;
    next = postChapter(p)->task;
    if (!postOpen(p)) // She'll want her to be able to light a lamp
        next = (Task){0, nextHop(p), "Auntie Billow's flying lessons"};
    const int to = liveSite(NULL, next.site).area;
    return to == p->area ? &next : roadTo(p->area, to);
}
const char *postHint(const Save *p, int quest) {
    return quest == Q_POST && postOpen(p) ? postChapter(p)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int xp, int sound, const char *said) {
    g->p.post |= fact;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_POST);
    return said;
}
const char *postAsk(Game *g) { // Auntie Billow, once there's nothing left to teach
    if (!postOpen(&g->p) || g->p.post & ASKED_POST)
        return NULL;
    note(g, "A new story   /   The Old Post Roads");
    return learn(g, ASKED_POST, 20, GUEST_CALL, "Who are the lamps for? The post dragons, love. Six went out the night it all went dark. There's an office under the tower. I can hear a KETTLE in there.");
}
// Anybody who's got a letter coming. It's waited long enough, so it goes first
const char *handLetter(Game *g, int site) {
    const Save *p = &g->p;
    if (postLit(p) < POST_LAMPS)
        return NULL;
    for (int i = 0; i < OLD_LETTERS; i++)
        if (oldLetters[i].who == site && !(p->post & (unsigned)LETTER_GIVEN << i)) {
            char said[100];
            const char *line = learn(g, (unsigned)LETTER_GIVEN << i, 25, CHIME, oldLetters[i].says);
            snprintf(said, sizeof said, "%s   /   %s", "You're given a keepsake", oldLetters[i].kept);
            note(g, nextLetter(p) < 0 ? "That's all six!   /   Back to the post office" : said);
            return line;
        }
    return NULL;
}
static const char *express(Game *g) {
    static const char *const early[] = {"I do the fast ones.", "The kettle's on. It's always on. It's item one on the list.", "I set off for the door once. I'd forgotten my hat, so I came back. That was a good year."};
    static const char *const late[] = {"I've nearly finished packing. I've done a sock.", "They've put their lamps on! I saw it. I was looking the right way and EVERYTHING."};
    const unsigned k = g->p.post;
    if (!(k & MET_SORTER))
        return learn(g, MET_SORTER, 20, GUEST_CALL, "Oh! A customer! Good evening. I'm Express. I do the fast ones. We've six letters left, and I've got them ALL the way to the table. Would you mind?");
    if (!(k & SORTED_POST))
        return "Wax and stamp, wax and stamp. Every letter has a hole that matches both. I'd point, but it would take me till Tuesday.";
    if (!(k & SAW_OLD_ROAD))
        return "Now they go down the road. It's the round door. The road's gone out, though. You'll want somebody with a bit of puff.";
    if (postLit(&g->p) < POST_LAMPS)
        return "Mind the crinkles. They're only moths. They eat the corners off envelopes, and then they feel dreadful about it.";
    if (!(k & MAP_JOINED))
        return nextLetter(&g->p) < 0 ? "Six keepsakes! Put them on the round table. It's got six dents in it. I thought it was for eggs." : "They never went without a proper address, you know. People had to sign for a dragon. They mostly gave them a bun.";
    return k & LAMP_ANSWERED ? TURN(late) : TURN(early);
}

// ---- The sorting table
static void openTable(Game *g) {
    g->page = SORT_PAGE;
    g->post.letter = g->post.hole = g->post.back = 0;
    g->post.sorted = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
void sortInput(Game *g, unsigned hit) {
    PostTrip *t = &g->post;
    t->back -= t->back > 0;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    const int turn = !!(hit & (RIGHT | R)) - !!(hit & (LEFT | L));
    if (turn)
        t->hole = (t->hole + OLD_LETTERS + turn) % OLD_LETTERS, g->sound = UI;
    if (!(hit & A))
        return;
    if (holeOrder[t->hole] != t->letter) { // Pop
        t->back = 40;
        g->sound = TONE_LOW;
        return;
    }
    t->sorted |= 1u << t->letter++;
    g->sound = CHIME;
    if (t->letter < OLD_LETTERS)
        return;
    const bool first = !(g->p.post & SORTED_POST);
    g->page = PLAY;
    if (first)
        learn(g, SORTED_POST, 60, BELL, NULL);
    note(g, first ? "All sorted!   /   Express would clap, but it takes a while" : "Six out of six   /   And quicker than last time");
}

static void through(Game *g, int area, float x, float z, float yaw) {
    const int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
const char *postVisit(Game *g, int site) {
    const unsigned k = g->p.post;
    if (site == OFFICE_DOOR || site == ROAD_BACK) {
        through(g, SORTING_ROOM, 0, site == ROAD_BACK ? 3.6f : -4.2f, site == ROAD_BACK ? PI : 0);
        if (!(k & SAW_OFFICE)) {
            learn(g, SAW_OFFICE, 20, BELL, NULL);
            note(g, "The Sorting Office   /   There IS a kettle");
        }
        return NULL;
    }
    if (site == OFFICE_OUT) {
        through(g, HOP_HILL, -3.9f, 17, -PI / 2);
        return NULL;
    }
    if (site == ROAD_DOOR) {
        through(g, OLD_ROAD, 0, -31.4f, 0);
        if (!(k & SAW_OLD_ROAD)) {
            learn(g, SAW_OLD_ROAD, 20, CHIME, NULL);
            note(g, "The Old Post Road   /   There isn't much of it yet");
        }
        return NULL;
    }
    if (site == EXPRESS)
        return express(g);
    if (site == SORT_TABLE) {
        openTable(g);
        return NULL;
    }
    if (site == LETTER_WALL) { // To read again, once they've been delivered
        g->sound = RUSTLE;
        // Leave all six original letters available, with each new
        // answer alongside the letter that started it.
        int count = mailCount(&g->p);
        if (count) {
            const int pos = g->post.again++ % (OLD_LETTERS + count);
            const int leg = pos < 2*count ? pos/2 : pos-count;
            if (pos < 2*count && pos%2)
                return mailLegs[leg].reply;
            return oldLetters[mailLegs[leg].letter].says;
        }
        for (int n = 0; n < OLD_LETTERS; n++) {
            const int i = g->post.again++ % OLD_LETTERS;
            if (k & (unsigned)LETTER_GIVEN << i)
                return oldLetters[i].says;
        }
        return "Six pigeonholes, and six letters. They've each got a bit of cobweb on, for luck.";
    }
    if (site == ROUND_MAP) {
        if (g->p.night & NIGHT_ASKED) {
            nightMap(g, false);
            return NULL;
        }
        if (nextLetter(&g->p) >= 0)
            return "A round table, with six dents in it. You try a keepsake. It fits! There are still some gaps.";
        if (k & MAP_JOINED)
            return "Six roads, and one place in the middle. Express has drawn a very small kettle on it.";
        g->post.joining = 240;
        return learn(g, MAP_JOINED, 80, TRUE_NOTE, "They all fit. The lines join up into six roads, and every one of them goes to the SAME place. There's no name on it. The table's warm just there.");
    }
    if (site >= POST_LAMP && site < POST_LAMP + POST_LAMPS) {
        puffRoad(g, site - POST_LAMP);
        return NULL;
    }
    if (site == ROAD_END) {
        if (mailCount(&g->p) == MAIL_STOPS) {
            nightMap(g, true);
            return NULL;
        }
        if (!(k & MAP_JOINED))
            return "The road stops here, and so does everything else. You can see a very long way. There's nobody there. Is there?";
        if (k & LAMP_ANSWERED)
            return "There they all are, in a row. Somebody's waving. It might be a wing.";
        g->post.answer = 420;
        return learn(g, LAMP_ANSWERED, 150, BELL, "It's dark, right out to the edge. Then somebody puts a lamp on. Then somebody else does. A whole ROW of them. They've been waiting for the post.");
    }
    return NULL;
}
// A puff of light. True if it was only somebody's bedtime
bool crinkleShooed(Game *g, int k) {
    if (!crinkled[k] || g->post.shooed & 1u << k)
        return false;
    g->post.shooed |= 1u << k;
    g->post.shoo = 90;
    g->sound = RUSTLE;
    note(g, "A crinkle!   /   Off it goes. Now puff again");
    return true;
}
void lightPost(Game *g, int k) {
    const bool last = k == POST_LAMPS - 1;
    learn(g, (unsigned)POST_LIT << k, last ? 60 : 10, last ? BELL : CHIME, NULL);
    note(g, last ? "The whole road!   /   Now it's only the letters" : "A bit more road");
}
void postTick(Game *g) {
    PostTrip *t = &g->post;
    t->shoo -= t->shoo > 0;
    t->joining -= t->joining > 0;
    t->answer -= t->answer > 0;
    if (g->p.area != OLD_ROAD)
        t->shooed = 0;
}
