#include "memories.h"
#include "conversations.h"

typedef struct {
    int kind;
    const char *line;
} Evidence;

typedef struct {
    int tick;
    Point pos;
} CartStop;
#include "osier.inc"

bool cluePlace(int mark) {
    return (unsigned)mark < NMARKS && evidence[mark].kind;
}

int roadClues(const Save *p) {
    // The school register names Osier in full, even if the player
    // arrived via the falls before seeing the first milestone.
    int facts = ((p->towpath & VEIL_TOLD) || (p->works & ROLL_READ)) ? INSCRIPTION : 0;
    for (unsigned bits = p->placesRead; bits; bits &= bits - 1) {
        int mark = __builtin_ctz(bits);
        if (cluePlace(mark))
            facts |= evidence[mark].kind;
    }
    return facts;
}

bool roadKnown(const Save *p) {
    return roadClues(p) != 0;
}

// The first fifteen stories share a shelf. Later pages use stable
// save IDs even when earlier discoveries are missing from the book.
static int riverShelf(const Save *p) {
    if (p->works & MILL_FLOW) return Q_FLEET + 1;
    if (p->works & UNDER_MILL) return Q_WORKS + 1;
    return roadKnown(p) ? Q_VANISHED + 1 : Q_VANISHED;
}
// A lead copied into a traveler's book is independent of evidence. The
// world, recap, contacts and rewards only consult the original facts.
static StoryPages discoveredPages(const Save *p) {
    StoryPages pages = firstPages(riverShelf(p));
    if (schoolKnown(p))
        addPage(&pages, Q_WINDOW);
    if (garlandKnown(p))
        addPage(&pages, Q_GARLAND);
    if (flockKnown(p))
        addPage(&pages, Q_SHEEP);
    if (tableKnown(p))
        addPage(&pages, Q_TABLE);
    if (p->line)
        addPage(&pages, Q_CABLE);
    if (p->lamps)
        addPage(&pages, Q_TERN);
    if (potKnown(p))
        addPage(&pages, Q_POTS);
    if (sailKnown(p))
        addPage(&pages, Q_WINGS);
    if (p->watch)
        addPage(&pages, Q_SHADOW);
    if (p->hillside)
        addPage(&pages, Q_TOR);
    if (p->carriage)
        addPage(&pages, Q_CART);
    if (p->watch & ORDER_STAYED)
        addPage(&pages, Q_ORBITS);
    if (p->skyworks & FIRED_POST)
        addPage(&pages, Q_VESPER);
    if (p->amber)
        addPage(&pages, Q_AMBER);
    if (basketKnown(p))
        addPage(&pages, Q_BASKET);
    if (p->printer)
        addPage(&pages, Q_PRINTER);
    if (listenerKnown(p))
        addPage(&pages, Q_LISTENER);
    if (p->knock & ENTERED_BOUGH)
        addPage(&pages, Q_KNOCK);
    if (p->hold)
        addPage(&pages, Q_LIGHT);
    if (p->march & ENTERED_MARCH)
        addPage(&pages, Q_WATERBELL);
    if (p->tracks)
        addPage(&pages, Q_TRACKS);
    if (p->choir)
        addPage(&pages, Q_KEEPER);
    if (p->ember)
        addPage(&pages, Q_EMBER);
    if (p->deep)
        addPage(&pages, Q_DEEP);
    if (p->coast)
        addPage(&pages, Q_COAST);
    if (p->city)
        addPage(&pages, Q_CITY);
    if (p->table)
        addPage(&pages, Q_MEETING);
    if (p->isles)
        addPage(&pages, Q_STARS);
    if (p->teapot)
        addPage(&pages, Q_TEAPOT);
    if (p->wave)
        addPage(&pages, Q_WAVE);
    if (p->playtime)
        addPage(&pages, Q_PLAY);
    if (p->topsy)
        addPage(&pages, Q_TOPSY);
    if (p->um)
        addPage(&pages, Q_UM);
    if (p->skyful)
        addPage(&pages, Q_SKYFUL);
    if (p->post)
        addPage(&pages, Q_POST);
    if (p->warm)
        addPage(&pages, Q_WARM);
    if (p->kinds)
        addPage(&pages, Q_KINDS);
    if (p->winds)
        addPage(&pages, Q_WINDS);
    if (p->peak)
        addPage(&pages, Q_PEAK);
    return pages;
}
StoryPages pendingStories(const Save *p) {
    // Some people post only after their household is back together.
    StoryPages posted = firstPages(QUEST_COUNT);
    if (!(p->knock & RETURN_WIRE))
        posted = withoutPages(posted, onePage(Q_LIGHT));
    if (!(p->hold & OWL_BADGE))
        posted = withoutPages(posted, joinPages(onePage(Q_WATERBELL), onePage(Q_TRACKS)));
    if (!(p->march & CARRIED_WORD))
        posted = withoutPages(posted, onePage(Q_KEEPER));
    if (!(p->choir & HEARD_BREATHER))
        posted = withoutPages(posted, onePage(Q_EMBER));
    if (!(p->ember & PULLED_SPLINTER))
        posted = withoutPages(posted, onePage(Q_DEEP));
    if (!(p->deep & SANG_LOW))
        posted = withoutPages(posted, onePage(Q_COAST));
    if (!(p->coast & TOLD_MARRAM))
        posted = withoutPages(posted, onePage(Q_CITY));
    if (!(p->city & TOLD_QUILL))
        posted = withoutPages(posted, onePage(Q_MEETING));
    if (!journeyDone(p) || !(p->snow & WOKE_RIME))
        posted = withoutPages(posted, onePage(Q_STARS));
    if (!potOpen(p))
        posted = withoutPages(posted, onePage(Q_TEAPOT));
    if (!waveOpen(p))
        posted = withoutPages(posted, onePage(Q_WAVE));
    if (!playOpen(p))
        posted = withoutPages(posted, onePage(Q_PLAY));
    if (!topsyOpen(p))
        posted = withoutPages(posted, onePage(Q_TOPSY));
    if (!umOpen(p))
        posted = withoutPages(posted, onePage(Q_UM));
    if (!skyfulOpen(p))
        posted = withoutPages(posted, onePage(Q_SKYFUL));
    if (!postOpen(p))
        posted = withoutPages(posted, onePage(Q_POST));
    if (!warmOpen(p))
        posted = withoutPages(posted, onePage(Q_WARM));
    if (!kindsOpen(p))
        posted = withoutPages(posted, onePage(Q_KINDS));
    if (!windsOpen(p))
        posted = withoutPages(posted, onePage(Q_WINDS));
    if (!peakOpen(p))
        posted = withoutPages(posted, onePage(Q_PEAK));
    if (!(p->keeper & COURT_SIGNAL))
        posted = withoutPages(posted, onePage(Q_PRINTER));
    if (!(p->amber & AMBER_RETURN))
        posted = withoutPages(posted, onePage(Q_BASKET));
    return withoutPages(posted, discoveredPages(p));
}
StoryPages activeLeads(const Save *p) {
    return anyPages(p->leads) ? withoutPages(p->leads, discoveredPages(p)) : (StoryPages){0};
}
bool hasLead(const Save *p, int id) {
    return hasPage(p->leads, id);
}
// A locked lead directs the traveler to its prerequisite instead.
StoryPages availableLeads(const Save *p) {
    StoryPages blocked = firstPages(Q_VANISHED);
    addPage(&blocked, Q_FLEET);
    addPage(&blocked, Q_ORBITS);
    addPage(&blocked, Q_VESPER);
    if (!(p->knock & RETURN_WIRE))
        addPage(&blocked, Q_LIGHT);
    if (!(p->hold & OWL_BADGE)) {
        addPage(&blocked, Q_WATERBELL);
        addPage(&blocked, Q_TRACKS);
    }
    if (!(p->march & CARRIED_WORD))
        addPage(&blocked, Q_KEEPER);
    if (!(p->choir & HEARD_BREATHER))
        addPage(&blocked, Q_EMBER);
    if (!(p->ember & PULLED_SPLINTER))
        addPage(&blocked, Q_DEEP);
    if (!(p->deep & SANG_LOW))
        addPage(&blocked, Q_COAST);
    if (!(p->coast & TOLD_MARRAM))
        addPage(&blocked, Q_CITY);
    if (!(p->city & TOLD_QUILL))
        addPage(&blocked, Q_MEETING);
    if (!journeyDone(p) || !(p->snow & WOKE_RIME))
        addPage(&blocked, Q_STARS);
    if (!potOpen(p))
        addPage(&blocked, Q_TEAPOT);
    if (!waveOpen(p))
        addPage(&blocked, Q_WAVE);
    if (!playOpen(p))
        addPage(&blocked, Q_PLAY);
    if (!topsyOpen(p))
        addPage(&blocked, Q_TOPSY);
    if (!umOpen(p))
        addPage(&blocked, Q_UM);
    if (!skyfulOpen(p))
        addPage(&blocked, Q_SKYFUL);
    if (!postOpen(p))
        addPage(&blocked, Q_POST);
    if (!warmOpen(p))
        addPage(&blocked, Q_WARM);
    if (!kindsOpen(p))
        addPage(&blocked, Q_KINDS);
    if (!windsOpen(p))
        addPage(&blocked, Q_WINDS);
    if (!peakOpen(p))
        addPage(&blocked, Q_PEAK);
    if (!(p->keeper & COURT_SIGNAL))
        addPage(&blocked, Q_PRINTER);
    if (!(p->amber & AMBER_RETURN))
        addPage(&blocked, Q_BASKET);
    if (!(p->tales & PIPES))
        addPage(&blocked, Q_TABLE);
    return withoutPages(firstPages(QUEST_COUNT), blocked);
}
StoryPages bookPages(const Save *p) {
    return joinPages(discoveredPages(p), p->leads);
}
int journalCount(const Save *p) {
    return pageCount(bookPages(p));
}
int journalId(const Save *p,int row) {
    if ((unsigned)row < Q_VANISHED)
        return row;
    return pageAtRow(bookPages(p), row);
}
int journalRow(const Save *p,int id) {
    if ((unsigned)id < Q_VANISHED)
        return id;
    return pageRow(bookPages(p), id);
}

// Only shown when the reader asks and every visible story is finished.
// A rumor is never evidence. Leave the journal, chart and pin untouched.
const char *loosePage(const Save *p) {
    switch (riverShelf(p)) {
    case Q_FLEET + 1:
        if (schoolKnown(p) && garlandKnown(p)) {
            if (!flockKnown(p))
                return "A strand of pink wool. 'I saw them behind the barley barn, just south of Gannet Farm. Ask Len.'";
            if (!tableKnown(p) && (p->tales & PIPES))
                return "A scrap from the Kettle. 'Whose spoon is that ringing in the bell?' "
                       "Try R1 for Questions when you talk to Marn or Pip.";
            if (!p->line)
                return "A copper shaving. 'Follow the deep tracks south from the wedding tree. Try "
                       "Y at the west windlass.'";
            if (!p->lamps)
                return "A gold feather. 'On the steps south of the salt gate, a bird still waits "
                       "by the toll bowl. Give his bell a ring.'";
            if (!potKnown(p))
                return "A wet scrap of paper. 'West of Saltwake my teapot walked away sideways. I "
                       "was still drinking out of it.'";
            if (!sailKnown(p))
                return "The corner of a map. 'East past the charcoal hollow. Three toes, big as my "
                       "boot. I heard a kid bleating in the birches.'";
            if (!p->watch)
                return "The edge of a seal. 'The Watch still keeps a place by the door.' Try the "
                       "hall at the top of the Laurel Stair.";
            if (!p->hillside)
                return "A feather. 'Could you draw me a goose?' Try the barley barn south of "
                       "Gannet Farm.";
            if (p->nightlight && !p->carriage)
                return "A little brass shoe. 'Six bends, six notes. My cart's up by the big gate "
                       "at Last Watch.   - Vico'";
            if ((p->amber & AMBER_RETURN) && !basketKnown(p))
                return "A strand of orange flax. 'She's asleep on my best coil again.' Ask Iris "
                       "about bedding at the wagon.";
            if (!p->amber && (p->keeper & COURT_SIGNAL))
                return "A bright twist of rope. 'I left the west road marked with beetles. If you "
                       "see my father, tell him I took the small lamp.   - Iris'";
            if ((p->dispatch & PENNY_REST) && !listenerKnown(p))
                return "A split print in green ink. 'The roots north of Wick's lamps make a "
                       "beautiful sound. Can you play them?   - Ivi'";
            if ((p->keeper & COURT_SIGNAL) && !p->printer && !hasLead(p, Q_PRINTER))
                return "A bit of punched ribbon. 'After the signal a shutter slid back in the "
                       "Well of Hours. Take a look opposite the lift.   - Fen'";
            if ((p->keeper & COURT_SIGNAL) && !p->knock && !hasLead(p, Q_KNOCK))
                return "A loop of copper. 'Someone is speaking through the pipes in Bellbough. "
                       "Go east past Wick in Blackroot.'";
            if ((p->knock & RETURN_WIRE) && !p->hold && !hasLead(p, Q_LIGHT))
                return "A square of gray wool with an owl on it. 'Lamps wanted. Follow the path "
                       "east from the Common Tree in Bellbough.   - Dot'";
            if ((p->hold & OWL_BADGE) && !(p->march & ENTERED_MARCH) && !hasLead(p, Q_WATERBELL))
                return "A bootlace with a cup handle on it. 'The east doors at Owlhold open for "
                       "anyone with an owl. The blue light is still blinking.   - Brock'";
            if ((p->hold & OWL_BADGE) && !p->tracks && !hasLead(p, Q_TRACKS))
                return "A page torn from a very small notebook. 'Lamps are going missing. It is NOT "
                       "wolves. See my log at Owlhold.   - Dot'";
            if (completed(p, Q_WATERBELL) && !p->choir && !hasLead(p, Q_KEEPER))
                return "A ferry ticket, still a bit damp. 'One seat. Red steps, going down. Pay with "
                       "a tale. I'm under the Common Tree in Bellbough.   - Joss'";
            if (completed(p, Q_KEEPER) && !p->ember && !hasLead(p, Q_EMBER))
                return "A hinge, wrapped in warm paper. 'Not frostbitten yet? Path east of the lake on the White Spine. The crack with "
                       "no snow in it.   - Ondra'";
            if (completed(p, Q_EMBER) && !p->deep && !hasLead(p, Q_DEEP))
                return "A tiny note in blue wool. 'You fixed the sore bit! Thank you! (That was me shouting.) There's a round lid by "
                       "the lift in the mine. Knock softly.   - Nod'";
            if (journeyDone(p) && p->snow & WOKE_RIME && !p->isles && !hasLead(p, Q_STARS))
                return "A page with frost on it. 'There's a bit of the night with no stars in. Rime won't stop looking at it. Come up?   - Yara'";
            if (peakOpen(p) && !p->peak && !hasLead(p, Q_PEAK))
                return "A napkin from the inn, a bit damp. 'GRUMBLE,' it says. 'GRUMBLE. (That's what it sounds like.) Please come.   - Marn'";
            if (windsOpen(p) && !p->winds && !hasLead(p, Q_WINDS))
                return "A forecast, crossed out, and crossed out again. At the bottom it says, 'STUCK. Come and see me. Bring wings.   - Izzy'";
            if (kindsOpen(p) && !p->kinds && !hasLead(p, Q_KINDS))
                return "A page with one word on it. 'DRAGON.' And on the back: 'There's more to it than that. Come and see me?   - Ivi'";
            if (warmOpen(p) && !p->warm && !hasLead(p, Q_WARM))
                return "An inky thumbprint, and under it: 'I've written back! Come to the ferry at Bellbough, and don't squash it.   - Joss'";
            if (postOpen(p) && !p->post && !hasLead(p, Q_POST))
                return "A very old envelope. It says 'PLEASE FORWARD', and there's a small hot pawprint on the back. 'Come up to the hill?   - Auntie Billow'";
            if (skyfulOpen(p) && !p->skyful && !hasLead(p, Q_SKYFUL))
                return "A page with nine small holes in it. If you hold it up to the light, it says 'WHERE'S EVERYBODY ELSE?' Come up, and bring your loud voice.   - Nought";
            if (umOpen(p) && !p->um && !hasLead(p, Q_UM))
                return "A page with nothing on it. You turn it over. 'I had something to tell you. It was important. It began with... um. Come up, and I'll have remembered.   - Nought'";
            if (topsyOpen(p) && !p->topsy && !hasLead(p, Q_TOPSY))
                return "A page, pinned on upside down. You have to stand on your head. 'That arrow's been RIGHT all along. Come up. Or down.   - Nought'";
            if (playOpen(p) && !p->playtime && !hasLead(p, Q_PLAY))
                return "A page with a jam thumbprint on it. 'Number six can hear a bell that ISN'T ringing. Come up and I'll point you at it. Bring a snack.   - Nought'";
            if (waveOpen(p) && !p->wave && !hasLead(p, Q_WAVE))
                return "A page that's wet right through. 'Number six went somewhere with SPLASHING in it. Come up and I'll tell you which way. Bring a towel.   - Nought'";
            if (potOpen(p) && !p->teapot && !hasLead(p, Q_TEAPOT))
                return "A page that keeps floating off. 'HELLO DOWN THERE. They all want to know where the others are. I've had an idea. It's about my house.   - Nought'";
            if (completed(p, Q_CITY) && !p->table && !hasLead(p, Q_MEETING))
                return "A very neat page. 'They have all written back. ALL of them. I would be glad of your help with the chairs. Number five, please.   - Quill'";
            if (completed(p, Q_COAST) && !p->city && !hasLead(p, Q_CITY))
                return "A page in very big pencil. 'I FOUND ANOTHER BATHTUB! The raft will reach King's Rest! BRING YOUR LETTER!   - Uncle Boom'";
            if (completed(p, Q_DEEP) && !p->coast && !hasLead(p, Q_COAST))
                return "A page with sand in the fold. 'Somebody's opened a door in my cliff! Was it you? Come and see the beach. Mind the "
                       "gull.   - Marram'";
            return NULL;
        }
        if (schoolKnown(p))
            return "Two lines from Ama. 'At the honey reeds, southwest of town, my gentlest sunhart waits for a wedding.'";
        return
            "A length of blue twine. 'Seven pupils, eight windows. Look for the schoolhouse in the woods northwest of town.'";
    case Q_VANISHED:
        return "Pip left a rubbing of a stone marked V. Take the left fork south of Brindlewick. Who scratched the name out?";
    case Q_WORKS:
        return "A note from Vico. 'A dry mill east of the Toll House. No door. I heard water running under the broken wheel.'";
    default:
        return NULL;
    }
}

bool roadOpen(const Save *p) {
    return (p->towpath & TOWPATH_LIT) == TOWPATH_LIT;
}

static bool ready(const Save *p) {
    return roadClues(p) == (INSCRIPTION | SPYGLASS | MOORING | LANTERNS);
}

bool roadValid(const Save *p) {
    if ((p->towpath & TOWPATH_LIT) && !ready(p))
        return false;
    if ((p->towpath & ROAD_PASS) && !roadOpen(p))
        return false;
    return (p->tracked != Q_VANISHED || hasLead(p, Q_VANISHED)) || roadKnown(p);
}

int roadLead(const Save *p) {
    int clues = roadClues(p);
    if (!(clues & INSCRIPTION))
        return FIRST_STONE;
    if (!(clues & SPYGLASS))
        return OLD_SURVEY;
    if (!(clues & MOORING))
        return DRY_SPAN;
    return LINTEL;
}

const Chapter *towpathChapter(const Save *p) {
    static const Chapter named = {INSCRIPTION,
                                  {0, ROAD_TARGET, "Read the south milestone"},
                                  "Every royal distance starts from a town. But someone scratched "
                                  "the name off the stone on the south road.",
                                  "Go south from Brindlewick. Turn left at the fork. Try the first "
                                  "pillar, or ask Veil beyond the north bridge."};
    static const Chapter lens = {SPYGLASS,
                                 {0, ROAD_TARGET, "Find a survey glass"},
                                 "Osier. A village off the maps. The surveyors who measured the "
                                 "King's Road camped near a windmill.",
                                 "Search the little camp east of Gannet Farm. A second glass "
                                 "traveled west on a blue wagon."};
    static const Chapter tied = {MOORING,
                                 {0, ROAD_TARGET, "Study the dry bridge"},
                                 "Three pictures on the rim of a glass. A sheaf, a reed and a "
                                 "wheel. What grows in the middle of a road?",
                                 "Go east from the camp to the bridge over grass. Look for signs "
                                 "of water. Try the split wheel or the falls too."};
    static const Chapter focus = {LANTERNS,
                                  {0, ROAD_TARGET, "Fit glass at Toll House"},
                                  "Osier's road was a river! Someone turned it aside. The Toll "
                                  "House lamps once guided people along the bank.",
                                  "Take the dry path east out of Brindlewick. Press A at the Toll "
                                  "House, then X. Match each lamp to its view."};
    static const Chapter route = {ROAD_PASS,
                                  {0, TRADER, "Invite Vico to the road"},
                                  "A line of lamps leads out of town. There's room for carts on "
                                  "the old towpath. Vico could take a market out there.",
                                  "Talk to Vico at the purple stall in Brindlewick. Follow the "
                                  "lights west from the Toll House."};
    static const Chapter home = {0,
                                 {0, -1, "The carts run again"},
                                 "Osier is on Vico's route book again. He left space beside the "
                                 "name for a ferry. Who closed the gates at the mill?",
                                 "Press Y with Vico for a free cart east. At the Toll House press "
                                 "A then X to ride home. Both trips take 25 minutes."};
    static const Chapter restored = {0, {0,-1,"The carts run again"},
        "Vico's carts follow the three lights to the Toll House. The river has a voice again. The first thing it said was the note of a bell.",
        "Press Y with Vico for a free cart east. At the Toll House press A then X to ride home. Both trips take 25 minutes."};
    if (p->towpath & ROAD_PASS)
        return p->works & MILL_FLOW ? &restored : &home;
    if (roadOpen(p))
        return &route;
    switch (roadLead(p)) {
    case FIRST_STONE:
        return &named;
    case OLD_SURVEY:
        return &lens;
    case DRY_SPAN:
        return &tied;
    default:
        return &focus;
    }
}

const char *inscription(const Save *p, int mark) {
    if (mark == HIGH_WINCH && (p->line & WIRE_BRAKE))
        return wireReady(p) ? "The spokes sing under your hand. There's a note in a child's "
                              "writing. 'Always stand up when you cross. You see more.'"
                            : "The brake holds. Across the valley three blue panes wait for the "
                              "singers' tune.";
    if (mark == LAMP_HOUSE && (p->line & WIRE_LIGHT))
        return "The three lamps are lit again. The post cradle has a rail just the height of the "
               "first mark on the door.";
    if (mark == HUSH_CAVE && (p->line & GLASS_WORDS) == GLASS_WORDS)
        return "Rain. A star. A house with a peaked roof. Even on the foggiest morning you could "
               "have found your way by ear.";
    if (mark==BARLEY) return barnWords(p);
    if (southernMark(mark)) return garlandWords(p, mark);
    if (mark == SHAREHOUSE && (heard(p) & GLASS_PAIR))
        return windowStory(p);
    if ((p->works & MILL_FLOW) && mark == SPLIT_MILL)
        return p->works & GANNET_FLOW ?
            "The wheel turns. A brass pipe runs under the road toward Gannet Farm. Fresh starblooms open there each morning." :
            "The wheel turns. A brass pipe hums beneath your feet. It carries fresh water all the way to the school at Osier.";
    if ((p->works & GANNET_FLOW) && mark==GOLDEN_MILL)
        return "The miller's note reads 'Take two at a time. Leave the rest for the bees.' A bed of starblooms glows under the sails.";
    if ((p->works & OSIER_FLOW) && mark==OSIER)
        return "Seven desks, no children. In the reeds where a school boat used to tie up, you can see seven trout in a row.";
    if ((p->works & BRIDGE_STEPS) && mark==DRY_SPAN)
        return "A stair leads from the old moorings to the Branch House. The same bell is stamped on every step.";
    if (mark == LINTEL && roadOpen(p))
        return (p->towpath & ROAD_PASS)
                   ? "Vico pinned a new slate above the fares. Market cart to Brindlewick. One "
                     "seat reserved for the keeper of the lamps."
                   : "The lamps wake. A slate slides open. 'By order of the palace. Divert the "
                     "King's Road at the split wheel. Let no boats return.'";
    if (mark == LINTEL && ready(p))
        return "The glass fits! In the rim, the three pictures have turned dark. Each one covers a "
               "tiny burn in the shape of a lamp.";
    return cluePlace(mark) ? evidence[mark].line : waymarks[mark].line;
}

const char *wayAction(const Save *p, int mark) {
    if (mark==BARLEY && !(p->fold&WOOL_GIFT)) return "X   Track A Hill of Pink Sheep";
    if (southernMark(mark)) return garlandAction(p, mark);
    if (mark == SHAREHOUSE)
        return "X   Enter school";
    if (mark == LINTEL && (p->towpath & ROAD_PASS))
        return "X   Cart to town   /   25 min";
    if (mark == LINTEL && ready(p) && !roadOpen(p))
        return "X   Use survey glass";
    if (cluePlace(mark) && !(p->towpath & ROAD_PASS))
        return "X   Track The Road That Vanished";
    return "Recorded on the valley map";
}

const char *lostRoadDialogue(Game *g, int site) {
    Save *p = &g->p;
    if (site == STRANGER) {
        if(p->works&MILL_FLOW) return familyStory(g);
        if (p->works & ROLL_READ) {
            if (!(p->towpath & VEIL_TOLD)) {
                p->towpath |= VEIL_TOLD;
                g->save=1;
            }
            return "Osier School? My gran Nell was one of those seven! She always said the river ran out before the lessons did. I thought it was a joke.";
        }
        if (roadOpen(p))
            return "I can see a light from here. I put my thumb over it, let go, put it "
                   "back. Like playing peekaboo with an old friend.";
        if (!(p->towpath & VEIL_TOLD)) {
            p->towpath |= VEIL_TOLD;
            g->save = 1;
            return "My gran went to school by boat. Osier, she said. My map only shows a road. "
                   "Find the survey camp east of the windmill.";
        }
    }
    if (site == PIP && (p->table & RANG_HOME))
        return NULL; // There's newer news than any of this
    if (site == PIP && (p->works & ROLL_READ) && (p->march & NAMED_BELL))
        return "It WAS a bell on that sledge! It went all the way to the March, on runners! Did anybody "
               "get to ride on it? I'd have asked to ride on it.";
    if (site == PIP && (p->works & ROLL_READ) && seenPlace(p, BELL_RUNNER))
        return "A ring of green dust on the sledge! Brass does that. I've got a green nose "
               "from trying to tune the pipes by ear. See?";
    if (site == PIP && (p->works & ROLL_READ))
        return "The bell went down a dry canal? On runners! Like a sledge. Imagine trying to steer a bell. Imagine trying to stop.";
    if (site == PIP && roadOpen(p))
        return "I found Osier on the back of a music book. Three little lamps and a blue line that "
               "runs right through the palace bell.";
    if (site == TRADER && roadOpen(p)) {
        if (!(p->towpath & ROAD_PASS)) {
            p->towpath |= ROAD_PASS;
            gainExperience(p, 25);
            g->sound = BELL;
            g->save = 1;
            return "A pass for free cart rides! Look for Tippet near the Toll House. My little "
                   "brass bird will carry the shop to Gannet Farm.";
        }
        if (!p->fish)
            return "First delivery to the Toll House? Seven pairs of boots. There's mud in the old "
                   "school. Hang on tight if you're coming!";
    }
    return NULL;
}

bool relitLane(int i) {
    for (int k = 0; k < COUNT(lampRoads); ++k)
        if (i == lampRoads[k])
            return true;
    return false;
}

void marketCart(Game *g) {
    if (!(g->p.towpath & ROAD_PASS))
        return;
    bool east = g->page == TALK;
    passTime(&g->p, 25 * MINUTE_TICKS);
    dismount(g);
    enter(g, FIELD, east ? 82.f : 3.3f, east ? 10.8f : -8.f);
    g->p.yaw = g->face = east ? .30f : PI / 2;
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
    follow(g);
    note(g, east ? "Market cart   /   Toll House" : "Market cart   /   Brindlewick");
}

float bearingAngle(int i) {
    const Waymark *pole = &waymarks[LINTEL], *m = &waymarks[bearings[i].place];
    return atan2f(m->x - pole->x, m->z - pole->z);
}

int nextBearing(int mask, int selected, int delta) {
    for (int i = 0; i < BEARINGS; i++) {
        selected = (selected + BEARINGS + delta) % BEARINGS;
        if (!(mask & bearings[selected].bit))
            return selected;
    }
    return -1;
}

void wayInput(Game *g) {
    Save *p = &g->p;
    if (lineStation(g->inspected) && p->line && !(p->line & WIRE_LETTER)) {
        trackQuest(g, Q_CABLE);
        g->page = PLAY;
        note(g, questTitle(Q_CABLE));
        return;
    }
    if (g->inspected==BARLEY && !(p->fold&WOOL_GIFT)) {
        trackQuest(g,Q_SHEEP);
        g->page=PLAY;
        note(g,questTitle(Q_SHEEP));
        return;
    }
    if (southernMark(g->inspected)) {
        garlandInput(g);
        return;
    }
    if (g->inspected == SHAREHOUSE) {
        enterClass(g);
        return;
    }
    if (g->inspected == LINTEL) {
        if (p->towpath & ROAD_PASS) {
            marketCart(g);
            return;
        }
        if (ready(p) && !roadOpen(p)) {
            g->survey = (SurveyView){.yaw = 2.74f, .lamp = nextBearing(p->towpath, -1, 1)};
            g->page = SURVEY_GLASS;
            g->sound = MAGIC;
            return;
        }
    }
    if (cluePlace(g->inspected) && !(p->towpath & ROAD_PASS)) {
        trackQuest(g, Q_VANISHED);
        g->page = PLAY;
        note(g, questTitle(Q_VANISHED));
    }
}

float bearingError(const SurveyView *s) {
    return remainderf(bearingAngle(s->lamp) - s->yaw, 2 * PI);
}

bool linedUp(const SurveyView *s) {
    return fabsf(bearingError(s)) <= .085f;
}

void surveyInput(Game *g, Cmd c) {
    SurveyView *s = &g->survey;
    if (c.hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (s->hold) {
        if (!--s->hold) {
            if (roadOpen(&g->p)) {
                g->page = WAYSIDE;
                g->sound = BELL;
                return;
            }
            if (s->result > 0)
                s->lamp = nextBearing(g->p.towpath, s->lamp, 1);
            s->result = 0;
        }
        return;
    }
    if (c.hit & Y)
        s->help = !s->help;
    if (c.hit & X) {
        g->sound = UI;
        s->lamp = nextBearing(g->p.towpath, s->lamp, 1);
        return;
    }
    unsigned buttons = c.held | c.hit;
    float direction = !!(buttons & (RIGHT | R)) - !!(buttons & (LEFT | L));
    float turn = clamp(c.turn + c.x + direction, -1, 1);
    s->yaw = remainderf(s->yaw + turn * .026f, 2 * PI);
    if (!(c.hit & A))
        return;
    if (!linedUp(s)) {
        s->hold = 36;
        s->result = -1;
        g->sound = RUSTLE;
        return;
    }
    s->yaw = bearingAngle(s->lamp);
    g->p.towpath |= bearings[s->lamp].bit;
    s->hold = 54;
    s->result = 1;
    train(g, EXPLORING, 4);
    g->save = 1;
    g->sound = CHIME;
}

// Travel on the authored centreline even while the player is on another
// road. The clock is the only state this schedule needs after a reload.
static Point deliveryAt(int ticks) {
    int period = deliveries[COUNT(deliveries) - 1].tick;
    ticks = (ticks + 2 * period) % (2 * period);
    if (ticks > period)
        ticks = 2 * period - ticks;
    for (int i = 1; i < COUNT(deliveries); i++) {
        const CartStop *a = deliveries + i - 1, *b = a + 1;
        if (ticks > b->tick)
            continue;
        float f = (ticks - a->tick) / (float)(b->tick - a->tick);
        return (Point){a->pos.x + (b->pos.x - a->pos.x) * f, a->pos.z + (b->pos.z - a->pos.z) * f};
    }
    return deliveries[0].pos;
}
bool courierAt(const Save *p, Courier *out) {
    if (p->area != FIELD || !(p->towpath & ROAD_PASS))
        return false;
    out->position = deliveryAt(p->clock);
    Point before = deliveryAt(p->clock - 48), after = deliveryAt(p->clock + 48);
    float x = after.x - before.x, z = after.z - before.z;
    // The waiting pose faces along the street. Ease in and out as the
    // short baseline slows near a stop, including both turnarounds.
    float speed = clamp(dist(x, z) / 1.22f, 0, 1);
    out->yaw = PI / 2;
    if (speed > 0)
        out->yaw += remainderf(atan2f(x, z) - PI / 2, 2 * PI) * speed * speed * (3 - 2 * speed);
    return true;
}

bool canTradeOutside(const Save *p) {
    Courier c;
    return courierAt(p, &c) && dist(c.position.x - p->x, c.position.z - p->z) < 4.25f;
}
