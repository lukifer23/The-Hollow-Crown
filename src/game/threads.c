#include "conversations.h"

const Thread lostThings[THREADS] = {
    {SOCK_PEGS, JORY, "One blue sock",
     "ONE BLUE SOCK. Lost on the road out of Osier, by Jory, when he was seven. His mother had just darned the toe. Look for small pegs, at Owlhold.",
     "You take the blue sock off its peg, and fold it so it can't get cold. There's a note in crayon. 'If you know who it's for, you can TAKE it. - Dot.'",
     "That's my mother's darning. Look at it. I kept the other one, you know. All these years! They said, 'What for, Jory?' Well. For this."},
    {OSIER_SHELF, STRANGER, "Nell's shoes",
     "SMALL SHOES, WITH A BUCKLE. Left on a shelf to keep dry, under the March. There's a name inside. Nell. That's what Veil's gran is called.",
     "The smallest pair has a buckle, and NELL inside, in careful writing. Somebody's kept them polished. You move the others up, so there isn't a gap.",
     "Nell's my gran. She'll put these by the door. Then she'll look at them, and say, 'In or out?' Thank you. I'm going to run all the way there."},
    {HOLLIS, NIM, "The number a hundred",
     "THE NUMBER A HUNDRED. Nim got to ninety-nine, and then somebody had to go. Hollis meets a lot of people, what with being lost. Ask Hollis.",
     "Somebody who counts? I met him! I was lost at the time. He said, 'If you ever see anybody stuck on ninety-nine, tell them a hundred. From me.'",
     "Shh. Let me hear it drip. There. A HUNDRED. He finished it as well! So it's a holiday. I've never had one. What do people do? Is there cake?"},
    {KEEPER, IRIS_WAIN, "A pear, forty years late",
     "ONE PEAR. Owed by Hobb to Iris's mum, because he sat on her lunch. She still brings it up. Orrin always knows where there's a good pear.",
     "A pear, for a lunch that got sat on? Quite right too. Take that one. No, THAT one. I've been saving it, and now I know what for.",
     "A PEAR! From HOBB? Mum will laugh till she has to sit down. Then she'll eat it, and say it was a much better lunch. It's going on the next cart."},
    {TUCK, BOOM, "The other spoon",
     "A SPOON THAT WANTS ITS PARTNER. In Hushwater, Tuck bangs one spoon for Uncle Boom. He can't bang one back. You need two, for a chat.",
     "(whispering) He can HEAR it? All the way up there? Then he'd better have the other one. They're a pair. They've been a pair since he was small.",
     "TUCK'S OTHER SPOON! LISTEN! (CLANG!) Wait for it! Wait for it! (clink) THAT'S TUCK! WE'RE HAVING A CHAT! IT'S A LOVELY QUIET ONE!"},
    {DADS_HAT, JOSS, "Joss's dad's good hat",
     "A GOOD HAT. Joss's dad asked a pond in the Thornwild to hold still. It did, and he was so pleased that he walked off without his hat.",
     "It's a very good hat. A wren has had a nest in it, and she's left it tidy. The pond's still holding still. Nobody ever told it that it could stop.",
     "That's Dad's! He's got three just like it, and this is the only one he talks about. It's going in with the letter. I'll need a bigger envelope."},
    {SEDGE, TANSY, "A boat in a jar",
     "A BOAT IN A JAR. Sedge made it for her sister, up in Bellbough. It's never gone, because nobody's ever going that way. You are, though.",
     "You're going up to Bellbough? Then take her this! Mind the mast. It took me nine goes to get it in there. Tell her to put her ear to it.",
     "A boat in a JAR? Wait. (she puts her ear to it) She's shouted in it! She's shouted, and then put the lid on! Oh, that's the best thing anybody's sent me."},
    {THISTLE, ONDRA, "Somebody else's spoon",
     "A SPOON. Thistle lost one, and got two back. The other one's a stranger. There's a very small hammer on the handle, so somebody MADE it.",
     "The spoon that isn't mine? Take it. It's been looking at me. There's a tiny hammer on the handle. I've been stirring with it, but politely.",
     "That's one of MINE! See the dent? I made it the day we found Gran's boot, and I never saw it again. It smells of breakfast. It's had a lovely time."}};

const unsigned threadWool[THREADS] = {0x4f8fd0, 0xc4574a, 0xffd25a, 0x9cc45a, 0xf08a4b, 0x8a6fc0, 0x4fb3a8, 0xf0a0b8};

static bool bit(const Save *p, int first, int k) {
    return p->threads & (unsigned)first << k;
}
bool threadGot(const Save *p, int k) {
    return bit(p, THREAD_GOT, k);
}
bool threadHome(const Save *p, int k) {
    return bit(p, THREAD_HOME, k);
}
bool threadCarried(const Save *p, int k) {
    return threadGot(p, k) && !threadHome(p, k);
}
bool takingThread(const Game *g, int k) {
    return g->page == TALK && !strcmp(g->msg, lostThings[k].got);
}
int threadsHome(const Save *p) {
    int n = 0;
    for (int k = 0; k < THREADS; k++)
        n += threadHome(p, k);
    return n;
}
bool threadsTied(const Save *p) {
    return p->threads & THREADS_TIED;
}
bool validThreads(const Save *p) {
    unsigned t = p->threads, got = t / THREAD_GOT & 255, home = t / THREAD_HOME & 255;
    return !(t & ~(unsigned)THREAD_BITS) && (!t || t & DRAWER_OPEN) && !(home & ~got) && (!(t & THREADS_TIED) || home == 255);
}
bool threadsOpen(const Save *p, int site) {
    return site != DADS_HAT || (p->threads & DRAWER_OPEN && !threadGot(p, GOOD_HAT));
}
// Is there anybody, or anything, to walk up to yet?
static bool ready(const Save *p, int site) {
    if (!beenTo(p, farStopOf(sites[site].area)))
        return false;
    switch (site) {
    case OSIER_SHELF:
        return p->crypt;
    case SOCK_PEGS:
        return p->hold;
    case HOLLIS:
        return true;
    case NIM:
        return p->ledger;
    default:
        return isAbout(p, site);
    }
}
// Something in your bag first. Then the nearest thing that can go all the way.
int nextThread(const Save *p) {
    int best = -1;
    float near = 1e9f;
    for (int k = 0; k < THREADS; k++) {
        if (threadHome(p, k))
            continue;
        bool got = threadGot(p, k);
        int site = mateSite(p, got ? lostThings[k].to : lostThings[k].from);
        const Site *s = sites + site;
        if (!ready(p, lostThings[k].to) || (!got && !ready(p, lostThings[k].from)))
            continue;
        float d = mateArea(p, site) == p->area ? (site == WALK_MATE ? 0 : dist(s->x - p->x, s->z - p->z)) : 10000 + k;
        if (!got)
            d += 20000;
        if (d < near)
            near = d, best = k;
    }
    return best;
}
int threadSite(const Save *p) {
    int k = p->threads & DRAWER_OPEN && threadsHome(p) < THREADS ? nextThread(p) : -1;
    return k < 0 ? BOTTOM_DRAWER : mateSite(p, threadGot(p, k) ? lostThings[k].to : lostThings[k].from);
}
static void gather(Game *g, int k) {
    g->p.threads |= (unsigned)THREAD_GOT << k;
    g->save = 1;
    g->sound = RUSTLE;
    if (ready(&g->p, lostThings[k].to))
        followSpot(g, lostThings[k].to);
}
static void deliver(Game *g, int k) {
    Save *p = &g->p;
    p->threads |= (unsigned)THREAD_HOME << k;
    giveCoins(g, 15);
    gainExperience(p, 12);
    g->save = 1;
    g->sound = CHIME;
    followSpot(g, threadSite(p));
}
// Said once, by whoever has it or whoever it's for. Hello comes first, and so
// does anything they have to say about a place.
const char *tellThread(Game *g, int site) {
    Save *p = &g->p;
    if (!(p->threads & DRAWER_OPEN))
        return NULL;
    if ((site == GARDEN_MATE || site == INDOOR_MATE || site == WALK_MATE) && partnerOf(p) >= 0)
        site = JUNIPER + partnerOf(p);
    else if (!isAbout(p, site))
        return NULL;
    if (*speakerName(site) && !metBefore(p, site))
        return NULL;
    if ((site == SOCK_PEGS && !(p->hold & COUNTED_PEGS)) || (site == OSIER_SHELF && !(p->crypt & READ_SHELF)))
        return NULL;
    for (int k = 0; k < THREADS; k++)
        if (lostThings[k].to == site && threadCarried(p, k)) {
            deliver(g, k);
            return lostThings[k].home;
        }
    for (int k = 0; k < THREADS; k++)
        if (lostThings[k].from == site && !threadGot(p, k)) {
            gather(g, k);
            return lostThings[k].got;
        }
    return NULL;
}
const char *threadsVisit(Game *g, int site) {
    Save *p = &g->p;
    g->sound = RUSTLE;
    if (site != BOTTOM_DRAWER)
        return NULL;
    if (!(p->threads & DRAWER_OPEN)) {
        p->threads |= DRAWER_OPEN;
        g->save = 1;
        g->drawer = 0;
        return "It's full of labels, with nothing tied to them. Eight things that people lost, and nobody ever found. 'I can't throw them OUT,' says Mabel.";
    }
    if (threadsTied(p))
        return "It's empty. Mabel still opens it, just to look. 'I've never had an empty drawer,' she says. 'I don't know what to put in it. Isn't that nice?'";
    if (threadsHome(p) == THREADS) {
        p->threads |= THREADS_TIED;
        giveCoins(g, 80);
        gainExperience(p, 60);
        g->save = 1;
        g->sound = CHIME;
        return "Empty! Mabel's saved the string from all eight labels, and knitted you a blanket. The last label's on it. 'Somebody loves this.' It's on your bed.";
    }
    for (int i = 0; i < THREADS; i++) { // One label a time, round and round
        int k = (g->drawer + i) % THREADS;
        if (threadHome(p, k))
            continue;
        g->drawer = k + 1;
        int at = threadGot(p, k) ? lostThings[k].to : lostThings[k].from;
        if (ready(p, at)) {
            int site = mateSite(p, at);
            followSpot(g, site);
            if (at == HOLLIS && site == threadSite(p))
                g->noticeRoute = SIDE_THREADS + 1;
        }
        return lostThings[k].label;
    }
    return NULL;
}
void threadLine(const Save *p, char *out, int size) {
    int bag = 0, held = -1;
    for (int k = 0; k < THREADS; k++)
        if (threadCarried(p, k))
            bag++, held = k;
    if (threadsTied(p))
        snprintf(out, size, "All eight went home. The drawer's empty.");
    else if (bag == 1)
        snprintf(out, size, "In your bag: %s", lostThings[held].name);
    else
        snprintf(out, size, "%d of %d labels tied up. %d in your bag.", threadsHome(p), THREADS, bag);
}
