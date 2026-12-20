#include "memories.h"

// A chapter names the next fact that will let the story move on. Facts
// come from the world, so a discovery made before a conversation counts.
enum { TWO_RECORDS = 16, TUNE_LEARNED = 32, NOTE_FOUND = 64, IMP_QUIET = 128, MOTH_QUIET = 256 };
static const Chapter song[] = {
    {TWO_RECORDS,
     {0, TOWER, "Find two hidden records"},
     "Somebody once taught a dragon to sing. Una thinks its music is still in the two wings under "
     "the watchtower.",
     "Look on the far bank of the Singing Rill and by the south door of the Lantern Archive."},
    {SCORE,
     {0, SAGE, "Show Una the records"},
     "The old chart shows a Cinder taller than a door. The page about the stolen sun bears "
     "the same little marks. Did one person write both?",
     "Una studies the clocks at the foot of the north hill in Brindlewick, just east of the road."},
    {PIPES,
     {0, PIP, "Take the song to Pip"},
     "The marks are notes. The dragons sing to the sleeping mountain. Each hatchling learns the "
     "tune and takes the name Cinder.",
     "Pip in the orange coat works south of the inn. Look for the empty hooks at the bell."},
    {TUNE_LEARNED,
     {0, CHIMES, "Play the listening bell"},
     "Pip made a set of chimes. You can play a song that no human has played in three hundred "
     "years.",
     "Stand south of the bell. Echo one phrase at a time with the arrows. Y shows the whole tune."},
    {0,
     {0, CHIMES, "Choose dawn or night"},
     "When the last bell rang, a voice under the valley sang back. Everyone heard it. Nobody will "
     "admit it.",
     "Come back to the chimes whenever you want to wait for first light or watch the stars."},
};
static const Chapter patrol[] = {
    {NOTE_FOUND,
     {0, CHEST, "Find the old road chest"},
     "Fen's family guarded the ford. One winter a patrol went missing. A copper chest is still out "
     "there among the trees.",
     "Go west along the north bank. Walk uphill past Veil, the traveler with the dark coat."},
    {LETTER,
     {0, STRANGER, "Ask Veil about the note"},
     "May the sun never find us. Somebody wrote the words on a piece of bark. A thin silver thread "
     "runs along its edge.",
     "Veil stands southeast of the chest. The silver thread looks just like the trim on that "
     "cloak."},
    {IMP_QUIET,
     {0, -8, "Stop the millstone imp"},
     "Veil kept the old patrol safe inside a hollow tree. A little millstone still circles the "
     "chest, guarding the wrong secret.",
     "Wait for the imp to raise its arms. Tap guard just before the blow, then strike while it "
     "rests."},
    {MOTH_QUIET,
     {0, -9, "Stop the glasswing"},
     "The last flare from Fen's patrol became a moth. It keeps calling for help long after "
     "everyone has gone home.",
     "Follow the north bank east. The moth fires where its red line points. Step away and use the "
     "bow."},
    {STRIDER,
     {0, GUARD, "Return to Fen"},
     "The road has gone quiet. Veil sent a silver thread for Fen. A tiny knot for each guard who "
     "came back alive.",
     "Find the blue coat by the south end of the bridge. Fen knows a way to run farther."},
    {0,
     {0, -1, "Long stride learned"},
     "The knots spell the names of the missing guards. Fen wears the thread on patrol and taught "
     "you to run with a longer stride.",
     "Hold L2 or Shift to sprint. Long stride lets you travel farther on the same stamina."},
};
enum { FRUIT_READY = 8 };
static const Chapter mail[] = {
    {MET_AMA,
     {0, AMA, "Meet Ama in Windmere"},
     "At sunrise the post stopped coming. Somebody saw the post runner hiding among the apple "
     "trees west of Brindlewick.",
     "Take the west road from the village. Turn north at the first orchard. Ama wears a broad "
     "straw hat."},
    {FRUIT_READY,
     {0, -10, "Find three kinds of apple"},
     "Rowan saw his own shadow on the road. It chased him all the way home. Ama thinks he might "
     "like some lunch.",
     "Look for three glints beneath the orchard trees. One red apple in the south, gold in the "
     "middle and green to the north."},
    {FED_ROWAN,
     {0, ROWAN, "Bring Rowan his lunch"},
     "Three apples for a sunhart. Ama says his kind used to run the post all the way to the White "
     "Spine.",
     "Go west from the apple trees. Look for the high golden antlers in the meadow between the "
     "orchard and the mill."},
    {COURIER,
     {0, ROWAN, "Ride the post road"},
     "A bell hangs from each antler. Show Rowan that daylight can be safe. Take him around the old "
     "mail route.",
     "Use A beside Rowan to mount. Ride between the bright flags. Hold L2 or Shift to gallop. "
     "There's no deadline."},
    {0,
     {0, ROWAN, "Ride the circuit again"},
     "The letters have gone out at last. Rowan knows you now. Wherever you whistle, he comes "
     "running.",
     "Hold Up in open country to call Rowan. B gets you down. Start another round in the meadow to "
     "beat your best."},
};
static int facts(const Save *p) {
    return p->tales | (p->histories == 3 ? TWO_RECORDS : 0) |
           (p->melody == VERSES ? TUNE_LEARNED : 0) | (p->flags & FOUND ? NOTE_FOUND : 0) |
           (p->cleared & 1 ? IMP_QUIET : 0) | (p->cleared & 2 ? MOTH_QUIET : 0);
}
const Chapter *chapter(const Save *p, int quest) {
    if (quest == Q_GARLAND) return garlandPage(p);
    if (quest == Q_WINDOW) return classChapter(p);
    if (quest == Q_FLEET) return fleetChapter(p);
    if (quest == Q_WORKS)
        return worksChapter(p);
    if (quest == Q_VANISHED)
        return towpathChapter(p);
    if (quest == Q_PETALS)
        return petalChapter(p);
    if (quest == Q_ROOTS)
        return forestChapter(p);
    if (quest == Q_QUILT)
        return quiltChapter(p);
    if (quest == Q_SIGNALS)
        return signalChapter(p);
    if (quest == Q_SKY)
        return skyChapter(p);
    if (quest == Q_FEN)
        return watchChapter(p);
    if (quest == Q_RIME)
        return winterChapter(p);
    if (quest == Q_LEDGER)
        return ledgerChapter(p);
    if (quest == Q_RIVER)
        return riverChapter(p);
    if (quest == Q_WILD)
        return pages(p);
    if (quest == Q_RIDE) {
        const Chapter *m = mail;
        int done = p->sunhart | (p->apples == 7 ? FRUIT_READY : 0);
        while (m->condition & done)
            ++m;
        return m;
    }
    const Chapter *c = quest == Q_SCORE ? song : quest == Q_ROAD ? patrol : NULL;
    if (c) {
        int done = facts(p);
        while (c->condition & done)
            ++c;
    }
    return c;
}
bool completed(const Save *p, int quest) {
    const Chapter *c = chapter(p, quest);
    if (c)
        return !c->condition;
    return (p->flags & (quest == Q_LAMP ? BEACON : DEED)) != 0;
}

// Derived on resume and after a successful checkpoint. Never serialized.
unsigned finishedStories(const Save *p) {
    _Static_assert(QUEST_COUNT <= 32, "story bitset");
    unsigned mask = 0;
    for (int k = 0; k < QUEST_COUNT; ++k)
        if (completed(p, k))
            mask |= 1u << k;
    return mask;
}

const Task *localTask(const Game *g, int quest) {
    const Save *p = &g->p;
    const Chapter *c = chapter(p, quest);
    if (p->area == SCHOOLROOM || (quest == Q_WINDOW && outside(p->area)))
        return classTask(p, quest);
    if (inWorks(p->area) || (quest == Q_WORKS && p->area == FIELD))
        return worksTask(p, quest);
    if (quest == Q_WORKS && outside(p->area))
        return roadTo(p->area, FIELD);
    if (p->area == KITE_SEA) {
        static const Task descend = {0, -1, "Return to the White Spine"};
        return quest == Q_SKY ? &c->task : &descend;
    }
    if (p->area == LEDGER || (outside(p->area) && quest == Q_LEDGER))
        return ledgerGoal(p, quest);
    if (p->area == TRAINING || (quest == Q_FEN && outside(p->area)))
        return watchTask(g, quest);
    if (!c || (!outside(p->area) && quest != Q_SCORE))
        return NULL;
    if (quest == Q_QUILT || quest == Q_VANISHED || quest == Q_FLEET || quest == Q_GARLAND)
        return p->area == FIELD ? &c->task : roadTo(p->area, FIELD);
    if (p->area == BLACKROOT && quest == Q_PETALS && !p->secondFire)
        return &forestChapter(p)->task;
    if (quest == Q_PETALS && p->area == BLACKROOT && p->riding && c->task.site == PETAL_TARGET) {
        static const Task dismount = {0, PETAL_TARGET, "B   Dismount to glide"};
        return &dismount;
    }
    if (quest == Q_ROOTS || quest == Q_PETALS)
        return p->area == BLACKROOT ? &c->task : roadTo(p->area, BLACKROOT);
    if (quest == Q_SIGNALS)
        return signalTask(p);
    if (quest == Q_SKY && p->area == SPINE && !(p->snow & RANG_GONG))
        return &winterChapter(p)->task;
    if (quest == Q_RIME || quest == Q_SKY)
        return p->area == SPINE ? &c->task : roadTo(p->area, SPINE);
    if (quest == Q_RIVER)
        return p->area == BELLWATER ? &c->task : roadTo(p->area, BELLWATER);
    if (quest == Q_WILD) {
        int k = unseenKind(p);
        int area = k == IVI_PAGES ? FIELD : kinds[k].area;
        return area == p->area ? &c->task : roadTo(p->area, area);
    }
    if (quest == Q_RIDE) {
        static const Task lap = {0, -11, "Ride to the gold flags"};
        if (p->area == WINDMERE)
            return runningCourse(p->riding) ? &lap : &c->task;
        return roadTo(p->area, WINDMERE);
    }
    if (p->area == FIELD) {
        static const Task equipment = {0, SMITH, "Ask Talla for weapons"};
        if (quest == Q_ROAD && p->cleared != 3 && !p->weapon)
            return &equipment;
        return &c->task;
    }
    if (quest == Q_SCORE && p->histories != 3) {
        static const Task water = {0, WATER_WAY, "Search Singing Rill"};
        static const Task light = {0, LIGHT_WAY, "Search the archive"};
        static const Task chart = {0, TALLY, "Read the height chart"};
        static const Task book = {0, MEMORY, "Read the last page"};
        if (p->area == HUSH)
            return p->histories & 2 ? &light : &water;
        if (p->area == RILL && !(p->histories & 2))
            return &chart;
        if (p->area == ARCHIVE && !(p->histories & 1))
            return &book;
    }
    return NULL;
}

typedef struct {
    int site, condition;
    int xp, coins;
    const char *line, *after;
} Favor;
static const Favor neighbors[] = {
    {SAGE, SCORE, 15, 0,
     "That's a song! Every Cinder sings it to keep the mountain asleep. Here, take the notes to "
     "Pip. We can play it too.",
     "My gran hummed it as she baked. She never knew why. Can you imagine a dragon the size of "
     "this hill?"},
    {PIP, PIPES, 10, 0,
     "Four brass pipes, four hooks. They fit! Go to the bell and play Una's tune. I'll listen from "
     "here.",
     "I made the lowest chime out of a soup ladle. Don't tell Marn."},
    {STRANGER, LETTER, 10, 0,
     "My patrol came home. Our signal flares never did. Still the millstone and the glasswing. "
     "Give Fen this thread.",
     "When I was young, we sent messages in knots. This one has taken the long way home."},
    {GUARD, STRIDER, 30, 16,
     "Those knots! That's my family. Take 16 coins. Here's our long stride. Bend a knee, lean "
     "forward. Run farther now!",
     "I took my first patrol past the chest this morning. The whole wood was singing."}};
const char *villageRequest(Game *g, int site) {
    Save *p = &g->p;
    if (site == GUARD && p->tracked == Q_SIGNALS && chapter(p, Q_ROAD)->condition != STRIDER)
        return p->signals == KINGFISHER
                   ? "Three voices, just like when I was little. My sister was the one who always "
                     "said she was home. Even when she wasn't."
                   : "In the fog, we sent arrows made of light. The birds rang back. Go west to a "
                     "sun in the road. Draw your bow until it sings.";
    for (int n = 0; n < COUNT(neighbors); ++n) {
        const Favor *f = &neighbors[n];
        if (site != f->site)
            continue;
        if (p->tales & f->condition) {
            const char *road = lostRoadDialogue(g, site);
            return road ? road : f->after;
        }
        int quest = site == SAGE || site == PIP ? Q_SCORE : Q_ROAD;
        if (chapter(p, quest)->condition == f->condition) {
            p->tales |= f->condition;
            p->gold = clamp(p->gold + f->coins, 0, 9999);
            gainExperience(p, f->xp);
            g->save = 1;
            g->sound = CHIME;
            if (site == STRANGER && (p->cleared & 3) == 3)
                return "My patrol came home. You put our last lost flares to rest. Take this "
                       "thread to Fen. Count the knots.";
            if (site == STRANGER && (p->cleared & 1))
                return "My patrol came home. One last flare turned into a glasswing. Quiet it, "
                       "then take this thread to Fen.";
            if (site == STRANGER && (p->cleared & 2))
                return "My patrol came home. One last flare hides inside a millstone. Quiet it, "
                       "then take this thread to Fen.";
            return f->line;
        }
    }
    if (site == SAGE && (p->histories || p->tracked == Q_SCORE))
        return "Each wing under the tower holds a clue. One beside a water wheel. One by the door "
               "to the archive.";
    if (site == GUARD && p->tracked == Q_ROAD) {
        if (p->tales & LETTER)
            return p->cleared & 1
                       ? "Veil's thread! There's still a glasswing on the north bank. "
                         "Come back when our last signal stops flashing."
                       : "Veil's thread! That millstone imp still thinks it's on patrol. "
                         "Look beside the old chest on the north bank.";
        if (p->flags & FOUND)
            return "You found a note? Veil wears just that shade of silver. "
                   "Try the road beyond the north bridge.";
        return "Look for the chest northwest of here. If you find a note, take it to the traveler "
               "by the old road.";
    }
    const char *road = lostRoadDialogue(g, site);
    return road ? road : sites[site].line;
}
