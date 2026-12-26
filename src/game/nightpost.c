#include "game.h"

// One answer from each address in oldLetters. The reply goes to the
// dragon. The rider sees the other side of the glass for the first time.
_Static_assert((int)OLD_LETTERS == MAIL_STOPS && (int)KIND_COUNT == MAIL_STOPS, "six old letters");
const MailLeg mailLegs[MAIL_STOPS] = {
    {5, KIND_PARCEL, "The ferry steps",
     "Joss has ruled another line on the fare board. 'A dragon may pay by the smile. A post dragon with letters goes free.'",
     "Parcel reads it all the way through. He smiles anyway.",
     "The river's high. Cut in the glass below the old rider's lamp is a tide mark. How did the water get up there?",
     {-4,-9,-4,3,0}, {18,20,17,18,18}, {0,2,1}, {1,2,4}},
    {1, KIND_RUSTY, "The orchard wall",
     "Ama has drawn a pear. 'No pears in the post. We tried once. You may eat all the ones that drop over this wall.'",
     "Rusty puts his chin on the wall. Two fall at once.",
     "The glass here has a long scratch and a fleck of whitewash. It fits the top of the wall. Someone took this lamp down.",
     {6,12,3,-6,0}, {20,24,23,17,19}, {2,2,0}, {3,2,4}},
    {2, KIND_FIZZ, "The roof of the inn",
     "Hettie's wrapped hers in a strip of towel. 'Once round the stairs, twice round the chimney. Is that long enough?'",
     "Fizz takes the end in his teeth and goes round once more.",
     "There's soot on the hook. The last rider put the empty hook back. The lamp went on down the stairs.",
     {-3,-12,-4,6,1}, {12,16,23,18,12}, {2,1,0}, {1,6,4}},
    {3, KIND_SLEET, "The rope bridge",
     "Yara's tied knots all along a piece of string. 'One for every mile between us. Undo them as you get nearer.'",
     "Sleet undoes the last with one careful tooth.",
     "A hand on the glass. Inside it a smaller hand, with a mitten on. All along the bridge, boot prints in pairs.",
     {-9,-3,8,4,-6}, {22,14,18,26,19}, {1,0,2}, {3,6,4}},
    {4, KIND_NAN, "The lamplighter's stair",
     "Wick sends one match in a tin. 'I lit the first one. Pass it on.'",
     "Nan holds her breath. She's never brought a match home unlit before.",
     "On the back of the stair, a row of chalk ticks. At the height of a child's hand. One tick for each house.",
     {4,-7,1,12,3}, {12,18,26,19,13}, {2,0,1}, {1,3,6}},
    {0, KIND_BLUEBELL, "The bread oven",
     "Una has pressed blue shell into the wax. 'We heard it humming. The big basket's by the bread. There's room for another.'",
     "Bluebell curls around the basket. For a little while she hums back.",
     "Six lights, six different roads. They all went down to the doors of houses. There's a book under the very last lamp.",
     {-9,-1,10,-1,7}, {23,15,23,14,21}, {0,1,2}, {5,3,4}}
};

bool nightOpen(const Save *p) {
    return completed(p, Q_PEAK);
}
bool validNight(const Save *p) {
    const unsigned k = p->night;
    if (!k)
        return true;
    const int n = mailCount(p);
    const unsigned received = (1u << n) - 1;
    if (!(k & NIGHT_ASKED) || !nightOpen(p) || n > MAIL_STOPS || k & ~NIGHT_MASK)
        return false;
    if ((k / MAIL_FLOWN | k / MAIL_ESCORT) & MAIL_ALL & ~received)
        return false;
    if (n < MAIL_STOPS && k & (MAIL_WROTE | MAIL_CLEAR))
        return false;
    if (k & MAIL_FOUND && !(k & MAIL_WROTE))
        return false;
    // Until practice opens, a clean sweep needs all six actual guards.
    if ((k & MAIL_CLEAR) && !(k & MAIL_WROTE) && (k / MAIL_ESCORT & MAIL_ALL) != MAIL_ALL)
        return false;
    return true;
}
static const Chapter ask = {1, {0, EXPRESS, "Six replies for Express"},
    "There were six letters in the office when the sun came up. We delivered every one. Now somebody's written back.",
    "Find Express under the tower on Hop Hill. Bring the answers to the round table in the Sorting Office."};
static const Chapter fly = {1, {0, ROUND_MAP, "Take the replies up"},
    "The night run goes the other way. From the air we'll see the backs of the lamps the old riders used.",
    "Use the round table. Fly in the dark or turn the lamps for a relay. Change your mind at any stop. Guard duty is up to you."};
static const Chapter last = {1, {0, ROAD_END, "Read the riders' log"},
    "All six have got their answers. The last rider left a book at the far end of the old road.",
    "Go through the round door in the office and on past all nine lamps. Read the book at the edge and sign for the post."};
static const Chapter gone = {0, {0, -1, "All the Post Delivered"},
    "The riders took their lamps down and walked people home. They said they'd look for the dragons again in the morning.",
    "Read the last entry again on the Old Post Road. The round table keeps the replies, and you can always take the night run."};
const Chapter *nightChapter(const Save *p) {
    return !(p->night & NIGHT_ASKED) ? &ask : mailCount(p) < MAIL_STOPS ? &fly :
           !(p->night & MAIL_WROTE) ? &last : &gone;
}
const Task *nightTask(const Save *p, int quest) {
    if (quest != Q_NIGHT || completed(p, Q_NIGHT) || !nightOpen(p))
        return NULL;
    const Task *t = &nightChapter(p)->task;
    int to = sites[t->site].area;
    return p->area == to ? t : roadTo(p->area, to);
}
const char *nightHint(const Save *p, int quest) {
    return quest == Q_NIGHT && nightOpen(p) ? nightChapter(p)->hint : NULL;
}
const char *nightAsk(Game *g, int site) {
    Save *p = &g->p;
    if (site != EXPRESS || !nightOpen(p))
        return NULL;
    if (!(p->night & NIGHT_ASKED)) {
        p->night |= NIGHT_ASKED;
        g->sound = GUEST_CALL;
        g->save = 1;
        leadQuest(g, Q_NIGHT);
        return "Do you remember those six old letters? Six answers! One for each dragon. Take them up from the round table. The night run, if you please.";
    }
    if (p->night & MAIL_WROTE) {
        // Express advances this same counter when choosing an old
        // line. Advance exactly once, whichever reply goes to print.
        if (g->post.again % 3)
            return NULL;
        ++g->post.again;
        return p->night & MAIL_FOUND ?
            "I copied it out twice. 'They found us.' I've sent the other copy to Warm Rock. We do same-day delivery now." :
            "I wrote the date after 'We found them.' There hasn't been a date on that page for three hundred years.";
    }
    if (mailCount(p) == MAIL_STOPS)
        return "Do go and read it. Right at the end of the old road. I've kept a place on the last line for you.";
    return "There's a path in the dark and there's a relay by lamplight. Both go all the way. Your next post's marked on the round table.";
}
