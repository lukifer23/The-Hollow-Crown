#include "memories.h"
#include "conversations.h"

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
     "Pip fitted brass chimes to the bell. A tune that survived in snatches and humming "
     "can ring out across the whole valley.",
     "Stand south of the bell. Echo one phrase at a time with the arrows. Y shows the whole tune."},
    {0,
     {0, CHIMES, "Choose dawn or night"},
     "When the last bell rang, a voice under the valley sang back. Everyone heard it. Nobody will "
     "admit it.",
     "Come back to the chimes whenever you want to wait for first light or watch the stars."},
};
// Each find is independent. Both routes use the same tower entrance, but
// there is no reason to search a room whose record is already in the book.
static const Chapter findChart = {
    TWO_RECORDS,
    {0, TOWER, "Find the height chart"},
    "The last page says the mountain fell still when the sun went away. Someone drew a line of "
    "tiny marks under the date.",
    "Under the watchtower, take the west door to Singing Rill. Cross the stones. Look left of "
    "the wheel on the far bank."};
static const Chapter findLog = {
    TWO_RECORDS,
    {0, TOWER, "Find the last page"},
    "Every mark on the wall says Cinder. A little tune runs down the margin. Has anyone else "
    "heard it?",
    "Under the watchtower, take the east door to the Lantern Archive. Look east of the entrance "
    "for the last page of the log."};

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
     "The last flare from Veil's patrol became a moth. It keeps calling for help long after "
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
     "The knots spell the names of the guards who came home. Fen wears the thread on patrol and taught "
     "you to run with a longer stride.",
     "Hold L2 or Shift to sprint. Long stride lets you travel farther on the same stamina."},
};
enum { FRUIT_READY = 8 };
static const Chapter mail[] = {
    {MET_AMA,
     {0, AMA, "Meet Ama in Windmere"},
     "At sunrise the post stopped coming. Somebody saw the post runner hiding among the apple "
     "trees west of Brindlewick.",
     "Take the west road from the village. The glass hoofprints go the same way. Turn north at "
     "the first orchard. Ama wears a broad straw hat."},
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
    if (quest == Q_PRINTER)
        return printerChapter(p);
    if (quest == Q_KNOCK)
        return knockChapter(p);
    if (quest == Q_LIGHT)
        return holdChapter(p);
    if (quest == Q_WATERBELL)
        return marchChapter(p);
    if (quest == Q_TRACKS)
        return trackChapter(p);
    if (quest == Q_KEEPER)
        return choirChapter(p);
    if (quest == Q_EMBER)
        return emberChapter(p);
    if (quest == Q_COAST)
        return coastChapter(p);
    if (quest == Q_MEETING)
        return meetingChapter(p);
    if (quest == Q_PEAK)
        return peakChapter(p);
    if (quest == Q_WINDS)
        return windChapter(p);
    if (quest == Q_KINDS)
        return kindChapter(p);
    if (quest == Q_WARM)
        return warmChapter(p);
    if (quest == Q_POST)
        return postChapter(p);
    if (quest == Q_SKYFUL)
        return skyfulChapter(p);
    if (quest == Q_UM)
        return umChapter(p);
    if (quest == Q_TOPSY)
        return topsyChapter(p);
    if (quest == Q_PLAY)
        return playChapter(p);
    if (quest == Q_WAVE)
        return seaChapter(p);
    if (quest == Q_TEAPOT)
        return teapotChapter(p);
    if (quest == Q_STARS)
        return islesChapter(p);
    if (quest == Q_CITY)
        return cityChapter(p);
    if (quest == Q_DEEP)
        return deepChapter(p);
    if (quest == Q_LISTENER)
        return listenerChapter(p);
    if (quest == Q_BASKET)
        return basketChapter(p);
    if (quest == Q_AMBER)
        return amberChapter(p);
    if (quest == Q_VESPER)
        return heronChapter(p);
    if (quest == Q_ORBITS)
        return orbitChapter(p);
    if (quest == Q_CART)
        return cartChapter(p);
    if (quest == Q_TOR)
        return windowChapter(p);
    if (quest == Q_SHADOW)
        return hallChapter(p);
    if (quest == Q_WINGS)
        return herdChapter(p);
    if (quest == Q_POTS)
        return potsChapter(p);
    if (quest == Q_TERN) return lampChapter(p);
    if (quest == Q_CABLE) return lineChapter(p);
    if (quest == Q_TABLE) return tableChapter(p);
    if (quest == Q_SHEEP) return flockPage(p);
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
    if (quest == Q_SCORE && p->histories == 1)
        return &findChart;
    if (quest == Q_SCORE && p->histories == 2)
        return &findLog;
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
StoryPages finishedStories(const Save *p) {
    StoryPages mask = {0};
    for (int k = 0; k < QUEST_COUNT; ++k)
        if (completed(p, k))
            addPage(&mask, k);
    return mask;
}

// A later chapter can't point anywhere from an old room with no road of its
// own. Then the room gets to answer, because it knows where its door is.
static const Task *ifKnown(const Task *t) {
    return t && t->site == -1 && t == roadTo(VAULT, FIELD) ? NULL : t;
}
const Task *localTask(const Game *g, int quest) {
    const Save *p = &g->p;
    const Chapter *c = chapter(p, quest);
    if (p->area == UNDERFAIR || (quest == Q_AMBER && p->area == FIELD))
        return fairGoal(g, quest);
    const Task *peak = ifKnown(peakTask(p, quest));
    if (peak)
        return peak;
    const Task *wind = ifKnown(windTask(p, quest));
    if (wind)
        return wind;
    const Task *kind = ifKnown(kindTask(p, quest));
    if (kind)
        return kind;
    const Task *warm = ifKnown(warmTask(p, quest));
    if (warm)
        return warm;
    const Task *post = ifKnown(postTask(p, quest));
    if (post)
        return post;
    const Task *skyful = ifKnown(skyfulTask(p, quest));
    if (skyful)
        return skyful;
    const Task *um = ifKnown(umTask(p, quest));
    if (um)
        return um;
    const Task *topsy = ifKnown(topsyTask(p, quest));
    if (topsy)
        return topsy;
    const Task *play = ifKnown(playTask(p, quest));
    if (play)
        return play;
    const Task *sea = ifKnown(seaTask(p, quest));
    if (sea)
        return sea;
    const Task *pot = ifKnown(teapotTask(p, quest));
    if (pot)
        return pot;
    const Task *isles = ifKnown(islesTask(p, quest));
    if (isles)
        return isles;
    const Task *table = ifKnown(tableTask(p, quest));
    if (table)
        return table;
    const Task *city = ifKnown(cityTask(p, quest));
    if (city)
        return city;
    const Task *shore = ifKnown(coastTask(p, quest));
    if (shore)
        return shore;
    const Task *under = ifKnown(deepTask(p, quest));
    if (under)
        return under;
    const Task *inside = ifKnown(emberTask(p, quest));
    if (inside)
        return inside;
    const Task *below = ifKnown(choirTask(p, quest));
    if (below)
        return below;
    if (quest == Q_TRACKS && (p->area == OWLHOLD || outside(p->area))) {
        const Task *t = trackTask(p, quest);
        if (t)
            return t;
    }
    if (p->area == MARCH || (quest == Q_WATERBELL && (p->area == OWLHOLD || outside(p->area))))
        return marchTask(p, quest);
    if (p->area == OWLHOLD || (quest == Q_LIGHT && outside(p->area)))
        return holdTask(p, quest);
    if (p->area == NIGHT_ROOM && quest != Q_PRINTER) {
        static const Task exit = {0, NIGHT_EXIT, "Return to the well"};
        return &exit;
    }
    if (quest == Q_PRINTER &&
        (p->area == NIGHT_ROOM || inSkyworks(p->area) || inCitadel(p->area) || outside(p->area)))
        return printerTask(g);
    if (inSkyworks(p->area) ||
        ((quest == Q_ORBITS || quest == Q_VESPER) && (inCitadel(p->area) || outside(p->area))))
        return skyTask(g, quest);
    if (inCitadel(p->area) || (quest == Q_SHADOW && outside(p->area)))
        return hallGoal(g, quest);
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
    if (quest == Q_TABLE && p->area == INN && invitedInside(p) && !p->breakfast) {
        static const Task jug = {0, BLUE_JUG, "Sit by the blue jug"};
        return &jug;
    }
    if (!c || (!outside(p->area) && quest != Q_SCORE))
        return NULL;
    if (quest == Q_KNOCK)
        return p->area == BELLBOUGH ? &c->task : roadTo(p->area, BELLBOUGH);
    if (quest == Q_LISTENER) {
        int home = p->listener & WINTER_WORD ? FIELD : BLACKROOT;
        return p->area == home ? &c->task : roadTo(p->area, home);
    }
    if (quest == Q_WINGS)
        return p->area == FIELD ? herdTask(g) : roadTo(p->area, FIELD);
    if (quest == Q_POTS || quest == Q_TERN || quest == Q_CABLE || quest == Q_TABLE ||
        quest == Q_QUILT || quest == Q_VANISHED || quest == Q_FLEET || quest == Q_GARLAND ||
        quest == Q_SHEEP || quest == Q_TOR || quest == Q_CART || quest == Q_AMBER ||
        quest == Q_BASKET)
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
        if (k < IVI_PAGES && closestDen(p, k) >= 0)
            return &c->task;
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
     "I run my thumb over those knots on the night watch. If I shut my eyes I can hear "
     "them all arguing over who should make tea."}};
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
            if (p->tracked == Q_SCORE && !completed(p, Q_SCORE)) {
                if (site == SAGE && !(p->tales & PIPES))
                    return "Take our notes to Pip. Four pipes are waiting for a tune! "
                           "The People page will show you where to go.";
                if (site == PIP || site == SAGE)
                    return "The pipes are on the hooks by the bell. Press A there and play back "
                           "what you hear. Y shows the whole tune.";
            }
            if (p->tracked == Q_ROAD && site == STRANGER && !(p->tales & STRIDER))
                return !(p->cleared & 1) ? "The millstone still guards the old road chest. "
                                           "Wait for it to strike, then swing."
                     : !(p->cleared & 2) ? "My last signal is a glasswing now. Try the bow on "
                                           "the north bank, east of the bridge."
                                         : "Every knot is a name. Show the thread to Fen. "
                                           "He'll know the one at the end.";
            const char *road = lostRoadDialogue(g, site);
            const char *bowl = rememberLadle(p,site);
            const char *news = homeWords(p, site);
            return road ? road : p->breakfast && news ? news : bowl ? bowl : news ? news : f->after;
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
    if (site == SAGE && (p->histories || p->tracked == Q_SCORE)) {
        if (p->histories == 1)
            return "I've seen those marks! Look for the height chart across Singing Rill. "
                   "Take the west door at the well.";
        if (p->histories == 2)
            return "A tune on a height chart? Look in the Lantern Archive. The last page of a log "
                   "lies just inside the door.";
        return "Each wing under the tower holds a clue. One beside a water wheel. One by the door "
               "to the archive.";
    }
    if (site == PIP && p->tracked == Q_SCORE)
        return p->histories == 3
                   ? "Two sets of marks! Ask Una what they mean. I'll fit the pipes to the hooks."
                   : "Those hooks take four pipes. If we had a tune, I could make them sing. "
                     "Una knows the old signs under the watchtower.";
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
    const char *road = lostRoadDialogue(g, site), *news = homeWords(p, site);
    return road ? road : news ? news : sites[site].line;
}
