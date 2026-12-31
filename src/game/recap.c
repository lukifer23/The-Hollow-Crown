#include "recap.h"
#include "room.h"
#include "memories.h"
#include "conversations.h"
#include "challenges.h"

// The book files memories by subject. Nothing infers the order in which
// two independent stories happened, or adds a new save flag for reading.
enum Plate {
    SUNRISE,
    CHIME_PLATE,
    TOWPATH,
    FORK,
    PUPILS,
    DIADEM_PLATE,
    DRAGON_POST,
    DOORS,
    FOX_MAIL,
    FIRST_MEAL,
    THE_LOAD,
    WAYLIGHT,
    SHELL_HOUSE,
    GOLDEN_CROOK,
    GUEST_SEAT,
    SKY_PRINT,
    SATCHEL_PRINT,
    HERON_PRINT,
    SIX_FEET_PRINT,
    LISTENER_PRINT,
    PRESS_PRINT,
    COPPER_PRINT,
    ROAD_PRINT,
    BELL_PRINT,
    OTTER_PLATE,
    KEEPER_PLATE,
    SLEEPER_PLATE,
    FROST_PLATE,
    BRIAR_PLATE,
    INN_PLATE = THORN_PLATE + 1,
    COPPER_PLATE,
    EMBER_PLATE,
    SPLINTER_PLATE,
    DIGGER_PLATE,
    WHISPER_PLATE,
    LOW_PLATE,
    DIM_PLATE,
    TIDE_PLATE,
    CHAIR_PLATE,
    MIRROR_PLATE,
    WINDOW_PLATE,
    VOICE_PLATE,
    COAT_PLATE,
    FIRST_RETURN = CUTTINGS_PLATE + 1,
    EARLY_RETURNS = 15,
    LATER_RETURNS = FIRST_RETURN + EARLY_RETURNS,
    PLATES = LATER_RETURNS + (QUEST_COUNT - Q_HAMMER)
};
_Static_assert(BRIAR_PLATE + 1 == THORN_PLATE, "The Thornwild follows Old Hedge");
_Static_assert(COAT_PLATE + 1 == TABLE_PLATE, "The last five follow on");
_Static_assert((int)PLATES == STORY_PRINTS, "Every memory has its own woodcut");

_Static_assert(STORY_PRINTS <= 64 * PRINT_WORDS, "One bit for every woodcut");
// Completion is owned by the journal. The sketch stays the same across
// choices. Its inscription follows this traveler's route home.
static const struct {
    int quest;
    const char *title, *memory, *question;
} returns[] = {
    {Q_LAMP, "A second wick",
     "I lit the lamp. The bell rang back. There was money under the wick. I think Len must have very good tongs.",
     "When I'm hurt, I can rest by the bell."},
    {Q_ROAD, "Guard duty",
     "I thought a patrol kept count of the people who went out. Fen showed me the knots. They counted the ones who came home.",
     "Knee bent, lean forward. I can go farther now."},
    {Q_RIDE, "Eight gates",
     "The first time the sun came out, a shadow chased Rowan all the way home. We went round the post road together. It had to run behind.",
     "He knows my whistle now."},
    {Q_WILD, "Between the beds",
     "Ivi put up my four pages. Each time the children tell the stories, a different animal gets to be the hero.",
     "I learned to tread softly by watching the fawn."},
    {Q_FEN, "Gold leaf",
     "I won a feather from the Captain. It's gold. I held it up to see myself in it. My face was there before I looked.",
     "I can turn the hourglass and try again."},
    {Q_SIGNALS, "Kingfisher",
     "I stood beside Fen. Three birds sang. Fen knew their voices. I knew them by the little blue feathers that settled on my bow.",
     "If I stand here long enough, will they sing again?"},
    {Q_QUILT, "Inside pocket",
     "Pip stitched a pocket into the lining. I could put a whole story in there and go about all day without anybody knowing.",
     "There's still room for another patch."},
    {Q_GARLAND, "Wedding flowers",
     "Two people planted seeds on their wedding day. The seeds waited for the sun. I like to think of all those years still in the flowers.",
     "Mallow takes a ring to every stop."},
    {Q_SHEEP, "Pink, after all",
     "I took the wool to Len. Now even someone who missed the sheep can see what color they were. Rowan wears the evidence.",
     "Three bells. I shall hear the blanket coming."},
    {Q_RIVER, "Five voices",
     "I turned the wheel backwards. The river climbed. Five, four, three, two. I whispered one. The lock opened.",
     "I know where the stair goes down."},
    {Q_RIME, "Warm mittens",
     "Three little suns slipped under the ice. I caught them. The dragon woke up. My mittens smelled of bread for days.",
     "When I hear the gong I look up."},
    {Q_FLEET, "Seven sails",
     "We sent seven little boats down the river. Veil showed me how to string them on a thread. A whole river for my cottage.",
     "If I blow very gently, the boats move."},
    {Q_TOR, "A new window",
     "We gave Tor a paper lamp. Dark used to come in through the window. Now an animal looks out.",
     "I can see it above Ivi's door by the pear tree."},
    {Q_CART, "The barley stop",
     "Vico got his blanket back. Now the drivers stop at the barley so the little ones can watch the sails. I hope they wake the tall ones too.",
     "Gran's music box came home with me."},
    {Q_BASKET, "Counting feet",
     "One, two, three, four, five, six. All tucked in and Penny went to sleep. I had no idea a beetle could hum.",
     "Iris made me a lamp to take home."},
    {Q_HAMMER, "Paid in heels",
     "We found a bit of Dot's boot in the works. Talla gave her a new heel and the day off. For once I heard just one hammer.",
     "I can feel the spring give a little, then push back."},
    {Q_THURSDAY, "The audience",
     "Knot watched the whole fair. He has a job now. He's the audience. I suppose if he ever has a day off I'll have to go.",
     "Where will the fair turn up next?"},
    {Q_VOYAGE, "Beyond the bow",
     "We sailed until I couldn't see home. I had a place at the long table. I put the brick in the lift. And we came back.",
     "The night watch is still there if I want it."},
    {Q_TALLRAIN, "Nine minutes",
     "It takes nine minutes longer to get home. We wrapped three bell tongues in cloth. On the sheet beside the first boat, a little orange sun.",
     "Pinda's mum brought the last ferry in."},
    {Q_SUNDRIFT, "One minute",
     "The lamp keepers knelt to see the first flowers. People kept coming down from the market, wiping their hands on their aprons.",
     "I can hear the water under the glass."},
    {Q_TRESTLE, "A long name",
     "I tried to say the whole name of the boat without taking a breath. I couldn't. I haven't heard a sailor miss out a single bit.",
     "Names travel farther on water."},
    {Q_FARSTEP, "Wait for me",
     "Small feet in bigger footprints. I stood very still and watched a whole wood go for a walk.",
     "How long before my footprints fill with leaves?"},
    {Q_SLEEVE, "The far end",
     "Nettle left a sleeve at every landing. I used to look along the rope to see who was coming. Now it could be anybody.",
     "A glass button can keep a little light."},
    {Q_SUPPER, "Under the pears",
     "We pulled out one more chair. Whoever comes off watch can have supper under the pears. There's always somebody waiting.",
     "I stayed to see who stayed."},
    {Q_ASHBANK, "Waste heat",
     "A pipe used to put all its warmth into the snow. We brought Turnspit home. Winnow put the warmth into bread.",
     "Two little handprints in the flour on the door."},
    {Q_BELLOWS, "The count",
     "Pellen takes the strip from door to door. A longer round, but nobody with cold hands has to go out to hear the count.",
     "I found a stool by every door."},
    {Q_DEBT, "One line",
     "The clerk put one line through the sum. Sivren lifted his son. I heard the pen go down. The boy slept through the whole thing.",
     "Nobody owes Glass Abbey another night."},
    {Q_FURNACE, "The east wheel",
     "I set the new jaws. At six in the morning the arms start to turn. On my way back a sleeve waved at me from the line.",
     "In Kiln Yard the drying room is warm until noon."},
    {Q_AUDIENCE, "The second hand",
     "Malka kept the key. At the tower there has to be somebody with her to see every turn. I remember the weight of that promise.",
     "The hands that turn a key matter as much as the key."},
    {Q_WINTER, "Six o'clock",
     "A second lamp went up beside the first. It takes two stewards now to shut off a street. I waited for the windows to go dark. They didn't.",
     "One hearth, a watch all night. Then breakfast."},
    {Q_WATCHFIRE, "Off watch",
     "The armor rang. Somebody else took the rail. The part I keep thinking about is Malka going home to bed.",
     "It was my turn. Then it was somebody else's."},
    {Q_WHEEL, "The runaway",
     "A wheel got to market before the cart. Now Vico can bring the honey cordial through. I saw Jemima count the wheels twice.",
     "I wonder how many times she counts them now."},
    {Q_LID, "A little duck",
     "We set another bowl on the table. The lid has a duck for a handle. Marn gets a hot supper now. In fact, Marn gets the first helping.",
     "Who used to keep supper hot for the cook?"},
    {Q_TEETH, "White sails",
     "The flock went up to the ridge. I could only see the tops of the sheep. A little fleet sailing across a green sea.",
     "I know where the path goes above the barley."},
    {Q_DRIVER, "The flagged bowl",
     "Dot put a flag in the last bowl. The person who drove still has to see to the horses. I might be the last one in some night.",
     "Even if I'm late, there's a hot supper."},
    {Q_ADDRESS, "An order for bees",
     "Shutters for the bees. Bells for Hettie. The press takes orders again. I never thought of bees as customers before.",
     "I wonder who signs for a hive."},
    {Q_BUTTON, "A very small sea",
     "The goose had a chart of the ocean and no idea how to cross it. The mice brought a picnic. All four made it.",
     "Plimsoll marked the spot with a little cross."},
    {Q_LAST_CART, "The last one in",
     "Three carts came out of the cut. There was a note under Avis's bowl. The woman who always comes last was served first.",
     "Marn knew which supper to keep hot."},
    {Q_RUFUS, "Beside the driver",
     "I used to look for the light of the night cart. Now there's room for me up on the box beside Rufus.",
     "Two inns, one road. I can ride it either way."},
    {Q_TURN, "The last mile",
     "We signed for the coach. Corin looked at all the doors along the road. Olwen still puts a blanket in the box.",
     "Both gates are open. The coach carries the mail."},
    {Q_POSTSCRIPT, "Two breakfasts",
     "Two innkeepers sat down to breakfast together. Neither had to do the washing up. I think that took nearly all the roads in Avarra.",
     "Somebody kept a place for me."},
};
_Static_assert(FIRST_RETURN + COUNT(returns) == PLATES, "One print for each return");

// The bell always gets six pages. In the book, Y at Meanwhile opens
// the rest of this traveler's news. Index zero is the original page.
// Rebuild from today's save, including the names and the inn sign.
int homeNews(const Save *p, int index, StoryCard *card) {
    if (!(p->table & RANG_HOME) && (index || !card))
        return 0;
    static char line[220];
    const char *did[4];
    int n = 0;
    char name[8], response[52], step[56];
    if (p->flags & HATCH) {
        nameText(petName(p, BELLWING), name);
        snprintf(response, sizeof response, "%s %s", *name ? name : "Cinder",
                 watchesTown(p) ? "answers from the belfry." :
                 cinderGrown(p) ? "sings a note lower than the bell." : "tries to sing the low note.");
        did[n++] = response;
    }
    if (p->court & SENT_WORD)
        did[n++] = "The Briar King grows roses.";
    else if (p->court & BEAT_KING)
        did[n++] = "The Briar King is listening.";
    if (p->inn & INN_OPENED) {
        snprintf(step, sizeof step, "Boots line the step at %s.", innTitle(p));
        did[n++] = step;
    }
    // At least one place remains on the first page. The same rule
    // chooses the four headlines and every note that didn't fit.
    const struct {
        bool earned;
        int plate;
        const char *title, *headline, *detail;
    } local[] = {
        {p->deep & BEAT_BIG_DIM, DIM_PLATE, "Lights out", "The Big Dim sleeps with its lamp on.",
         "The Big Dim sleeps with its lamp on. Sometimes a little fish sleeps in the light."},
        {p->coast & BEAT_LOOKING, MIRROR_PLATE, "On reflection", "The Tall Mirror tells everybody they look nice.",
         "The Tall Mirror tells everybody they look nice. A gull has been back eleven times."},
        {p->city & BEAT_ARMOR, COAT_PLATE, "Gauntlets", "The Empty Armor has taken up gardening.",
         "The Empty Armor has taken up gardening. Every evening it tips the earth out of its boots."},
        {p->table & BEAT_WINTER, TABLE_PLATE, "Under the snow", "There are snowdrops in the palace.",
         "There are snowdrops in the palace. The first one came up between two paving stones."}
    };
    int count = 0;
    for (int i = 0; i < COUNT(local); i++) {
        if (!local[i].earned)
            continue;
        if (n < 4)
            did[n++] = local[i].headline;
        else {
            count++;
            if (count == index && card)
                *card = (StoryCard){local[i].plate, Q_MEETING, local[i].title, local[i].detail, NULL};
        }
    }
    if (index == 0 && card) {
        if (n < 4)
            did[n++] = "Orrin has stopped wearing his boots indoors.";
        if (n < 4)
            did[n++] = "Marn sat down for breakfast.";
        line[0] = 0;
        for (int j = 0; j < n; j++)
            snprintf(line + strlen(line), sizeof line - strlen(line), "%s%s", j ? " " : "", did[j]);
        *card = (StoryCard){UP_PLATE, Q_MEETING, "Meanwhile", line, NULL};
    }
    if (!(p->table & RANG_HOME))
        return 0;

    static const struct {
        int quest;
        const char *title, *message;
    } letters[] = {
        {Q_WHEEL, "Four", "Jemima counts the wheels before she sets out. Four. At the first bend she leans out and counts again."},
        {Q_LID, "First helping", "The duck on the lid faces Marn's chair. Turn it round at supper and somebody always turns it back."},
        {Q_BUTTON, "To scale", "Plimsoll has drawn the picnic on her chart. The crumbs took all afternoon."},
        {Q_WATCHFIRE, "Off duty", "Malka slept through the change of watch. There was a time when nobody could have let her."},
        {Q_POSTSCRIPT, "Another morning", "Two innkeepers have found a rare thing. A table where they can sit until the tea goes cold."}
    };
    _Static_assert(FINALE_PAGES + COUNT(local) - 1 + COUNT(letters) <= MY_ROAD, "Leave room for all the news");
    for (int i = 0; i < COUNT(letters); i++) {
        int q = letters[i].quest;
        if (!completed(p, q))
            continue;
        count++;
        if (count == index && card)
            *card = (StoryCard){LATER_RETURNS + q - Q_HAMMER, q, letters[i].title, letters[i].message, NULL};
    }
    return count;
}

// What you did with your time, if you did it. Each of these asks the save
// for one plain fact. None of them says what came first, because it can't.
enum { LAMPPOST_PLATE = FIRST_RETURN, BARLEY_PLATE = FIRST_RETURN + 13, HAMMER_PLATE = LATER_RETURNS };
static const char *lastTime(const Save *p) {
    static const char *const kept[SOUVENIRS] = {"a wooden spoon", "a paper boat", "a glass button", "a very small chair"};
    static char line[180];
    bool was = p->again & LAST_SHARED, now = p->table & SHARED_DAWN;
    snprintf(line, sizeof line, "I've heard that bell before. Last time we %s. This time we %s. I've still got %s to prove it.",
             was ? "shared the light" : "gave the hours back",
             was == now ? now ? "shared it again" : "gave them back again" : now ? "shared the light" : "gave the hours back",
             kept[souvenirOf(p)]);
    return line;
}
int lifePage(const Save *p, int index, StoryCard *card) {
    static char line[180];
    char name[48];
    const struct {
        bool earned;
        int plate;
        const char *title;
    } page[] = {
        {p->inn & INN_OPENED, INN_PLATE, "Boots on the step"},
        {wardenRank(p) > 0, OTTER_PLATE, "On the list"},
        {p->flags & HATCH, GOLDEN_CROOK, "Mind your head"},
        {knowsFrost(p), FROST_PLATE, "Cold hands"},
        {improved(p, SWORD) && improved(p, BOW) && improved(p, STAFF), HAMMER_PLATE, "Talla's bench"},
        {(p->tackle & MET_FATHOM) && fishKnown(p) >= FLOAT_AT, PRESS_PRINT, "Same bank"},
        {p->club & PRESIDENT, BARLEY_PLATE, "Muddy knees"},
        {(p->arms & SAW_CELLAR) && treasuresFound(p) >= ODDITIES / 2, DRAWER_PLATE, "Under the rug"},
        {folkCount(p) >= ENOUGH_FOLK, FOUND_PLATE, "Hello, hello"},
        {stoodUp(p), HERON_PRINT, "Six feathers"},
        {lampTrail(p) == OWL_CARVED, LAMPPOST_PLATE, "One lamp"},
        {!ledgerGuessed(p) && !p->travels[LEDGER_FOES], LEGS_PLATE, "Open hands"},
        {p->again, AGAIN_PLATE, "Twice round"},
    };
    _Static_assert(COUNT(page) == LIFE_PAGES, "Count the pages");
    int n = 0, at = -1;
    for (int i = 0; i < LIFE_PAGES; ++i)
        if (page[i].earned && n++ == index)
            at = i;
    if (!card || at < 0)
        return n;
    *card = (StoryCard){.plate = page[at].plate, .quest = Q_MEETING, .title = page[at].title, .memory = line};
    switch (at) {
    case 0:
        snprintf(line, sizeof line, "I've got an inn. It's called %s. %s", innTitle(p),
                 mendedCount(p) == REPAIRS ? "I've mended everything in it. I keep checking." : "There's always something else to mend.");
        break;
    case 1:
        snprintf(line, sizeof line, "At Owlhold I'm a %s. I've got a knitted owl to prove it. The wolves weren't impressed. They wanted their ears scratched.", rankName(p));
        break;
    case 2:
        nameText(petName(p, BELLWING), name);
        if (!*name)
            snprintf(name, sizeof name, "Cinder");
        snprintf(line, sizeof line, cinderGrown(p) ? "%s is bigger than I am now. Nobody's told %s. I'm not going to be the one."
                                                   : "%s is still quite small. I've been told not to say so in front of %s.", name, name);
        break;
    case 3:
        card->memory = "I put one hand in Joss's tub and learned Frost. I still count my fingers after I've used it. Ten. It's always been ten.";
        break;
    case 4:
        card->memory = "My sword, my bow and my staff have all been on Talla's bench. The sword came back sharper. The bow came back with better manners.";
        break;
    case 5:
        snprintf(line, sizeof line, "There are %d kinds of fish in my book. Fathom has forty years in his, and no fish. We're both having a lovely time.", fishKnown(p));
        break;
    case 6:
        card->memory = "I'm President of the Muddy Knees Club. People bring me carrots and ask what's wrong with them. Usually it's nothing. They're just shy.";
        break;
    case 7:
        snprintf(line, sizeof line, "There's a cellar under my rug, with %d odd things in it. I go down there to look at them. Sometimes I think they've moved.", treasuresFound(p));
        break;
    case 8:
        snprintf(line, sizeof line, "I've said hello to %d people. It takes me all morning to get down the street.", folkCount(p));
        break;
    case 9:
        card->memory = p->rival & HELD_FLOOR
            ? "Captain Clack got out her best cap for me. I took six feathers off it, and never the same way twice running."
            : "Tick took six feathers off the Captain's best cap. I stood at the rail and did the shouting. It was very good shouting.";
        break;
    case 10:
        card->memory = "Somebody lit one lamp, and stayed behind. Nobody wrote down their name. There's an owl for them at Owlhold now. I say goodnight to it.";
        break;
    case 11:
        card->memory = "I went all that way, and I never beat anybody in a fight. I'm not saying I wasn't cross. I'm saying I went round.";
        break;
    case 12:
        card->memory = lastTime(p);
        break;
    }
    return n;
}
// Things the traveler could tell someone on the doorstep. Nothing here
// asserts which came first, or assumes today's companions came to the vote.
// Pass no card for a count. The other path writes just the requested leaf.
int myRoad(const Save *p, int index, StoryCard *card) {
    if (!(p->table & RANG_HOME))
        return 0;
    int lesson = distinction(p) - 1;
    if (!trainedFor(p, lesson)) {
        // A worn discipline title chooses its own page. Otherwise print
        // a well-practiced lesson, never an invented order of learning.
        lesson = SKILL_COUNT;
        for (int i = 0; i < SKILL_COUNT; ++i)
            if (trainedFor(p, i) && (lesson == SKILL_COUNT || training(p, i) > training(p, lesson)))
                lesson = i;
    }
    const bool earned[] = {
        p->flags & DEED, adopted(p, HARE), petBond(p, SASHA_PET) == BEST_OF_FRIENDS,
        p->amber & IN_YARD, lesson < SKILL_COUNT
    };
    _Static_assert(COUNT(earned) == ROAD_PRINTS, "One woodcut for each leaf");
    int n = 0, print = -1;
    for (int i = 0; i < COUNT(earned); i++)
        if (earned[i] && n++ == index)
            print = STEP_PRINT + i;
    if (print < 0)
        return n + lifePage(p, index - n, card);
    if (!card)
        return n + lifePage(p, 0, NULL);
    int all = n + lifePage(p, 0, NULL);

    static char line[180];
    *card = (StoryCard){.plate = print, .quest = Q_MEETING};
    switch (print) {
    case STEP_PRINT:
        card->title = "My key";
        card->memory = placedAt(p, BOOK_STAND)
            ? "My key fits the cottage with the blue roof. Inside, the big book lies open on its stand. I can spend an hour there turning pages."
            : "Orrin gave me a key. I used to look for the blue roof. Now I know the creak of my own front step.";
        break;
    case EAR_PRINT: {
        char name[48];
        finderName(p, FIND_REED, name);
        card->title = "Two ears";
        snprintf(line, sizeof line, "I can pick out one little bell in all of Hearthvale. Sometimes %s sits so still I have to look for the tips of two ears.", name);
        card->memory = line;
        break;
    }
    case PAW_PRINT:
        card->title = "On duty";
        card->memory = "Sasha and I are best friends. She takes the long way round to check the fence. I take the short way. We inspect the same bit twice.";
        break;
    case LANTERN_PRINT:
        card->title = "After dark";
        card->quest = Q_AMBER;
        card->memory = p->partnership == RUNS
            ? "At Six Feet Trading we have a rope maker, a carter and a lamp beetle. Only Penny can check the wheels in the dark."
            : p->partnership
            ? "I have a share in the orange wagon. Iris painted our stops. In the dark Penny makes them glow, one at a time."
            : p->dispatch & PENNY_REST
            ? "Iris knows when Penny is asleep. The basket starts to hum. I press my ear to a wheel. The whole wagon hums with her."
            : "Iris and Penny are out of the freight works. I saw a light under the wagon and bent down to look. Six little feet, all busy.";
        break;
    case FOLD_PRINT: {
        static const char *const trick[] = {
            [BLADES] = "The thorn catches if I chop straight down. If I draw the edge towards me, the whole hedge lets go.",
            [ARCHERY] = "I shut my eyes after the arrow flies. One clear note tells me I hit the bell.",
            [SORCERY] = "The ice only has to hold until the last wheel is across. I like to watch the river take it back.",
            [DEFENSE] = "One end in the ground. My shoulder against the other. Now the wind has to move the hill.",
            [EXPLORING] = "I followed a rabbit under a hedge. I came out two lanes over.",
            [CRAFT] = "I tapped the pin flat and spread the tip. All that weight on a pin the length of my thumb."
        };
        _Static_assert(COUNT(trick) == SKILL_COUNT, "One lesson per paper boat");
        card->title = "Paper boat";
        snprintf(line, sizeof line, "%s. %s", cartLessons[lesson].name, trick[lesson]);
        card->memory = line;
        break;
    }
    }
    return all;
}

static StoryCard homeward(const Save *p, int plate) {
    int i = plate - FIRST_RETURN;
    StoryCard page = {plate, returns[i].quest, returns[i].title, returns[i].memory, returns[i].question};
    switch (page.quest) {
    case Q_RIDE:
        if (rowansChain(p))
            page.question = "The chip in his hoof. The two cuts in the link. Now I know.";
        break;
    case Q_VOYAGE:
        if (p->passage & BOW_COMPASS)
            page.memory = "I lost sight of home. From the bow, Nip read north. Two whistles for right. I caught myself whistling at corners on dry land.";
        break;
    case Q_TALLRAIN:
        if (p->tallrain & CAUGHT_ECHO)
            page.memory = "I caught the keeper's echo. He set the bells to the new course. It's nine minutes longer. Nine minutes to wait for someone I love.";
        break;
    case Q_SUNDRIFT:
        if (p->sundrift & SUN_GARDEN) {
            page.memory = "In the market everybody stopped for a minute. We watched the first flowers open. Nobody tried to sell them.";
            page.question = "A thread of water runs up to the awning.";
        }
        break;
    case Q_TRESTLE:
        if (p->quay & NAME_OARS)
            page.memory = "The rowers read their oars before casting off. With every stroke a name goes under water. Up again, shining.";
        break;
    case Q_FARSTEP:
        if (p->farstep & HORN_TRAIL) {
            page.memory = "A small voice in a stone. The first time the horn called, the great trees stopped and waited. I'd have waited too.";
            page.question = "How far does a little tree have to walk?";
        }
        break;
    case Q_SUPPER:
        if (p->pearYard & LATE_TRAY) {
            page.title = "Four for supper";
            page.memory = "We send the last tray out to the person on watch. Four people went with it. There must have been a very good story.";
            page.question = "How many does it take to carry a tray?";
        }
        break;
    case Q_ASHBANK:
        if (p->ashbank & COURAGE_COVER)
            page.memory = "I held the ridge. Sennet brought the post through. A pipe nobody wanted gives Winnow the heat to bake two loaves.";
        break;
    case Q_BELLOWS:
        if (p->bellows & LEFT_LETTER) {
            page.memory = "We left the strip up at the bakery. The runners kept their round. Every evening somebody copies the count.";
            page.question = "How much flour can a piece of paper hold?";
        }
        break;
    case Q_DEBT:
        if (p->debt & ALL_THE_NAMES) {
            page.title = "Here";
            page.memory = "One line through each name. A boy in a wool coat read out his own. He stayed to the end. So did I.";
        }
        break;
    case Q_FURNACE:
        if (chosenRepair(p) == OLD_FLOAT) {
            page.memory = "We put the old float back to work. All night it rocks in its tank. All night there are blankets drying.";
            page.question = "Kiln Yard is warm from six at night to six in the morning.";
        } else if (chosenRepair(p) == OPEN_SEAM) {
            page.memory = "We cut a channel to the hot rock. I was expecting steam. I wasn't expecting crocuses.";
            page.question = "In Kiln Yard the drying room is warm from noon to six.";
        }
        break;
    case Q_AUDIENCE:
        if (p->audience & ON_THE_STREET)
            page.memory = "Malka gave her key to the street. The people above the pipes will take turns on watch. I remember the weight of that promise.";
        if ((p->audience & ANSWER_VESKA) == SEALED_REPLY * ANSWER_STEP)
            page.question = "I sent back the invitation. The seal was still whole.";
        break;
    case Q_WINTER:
        if (p->palace & STREET_FIRES) {
            page.memory = "I counted windows at six. One, two, three. They stayed bright. A cart rattled under the rope loft. Each street keeps its own fire.";
            page.question = "We promised each other hot bricks in a cold week.";
        }
        break;
    case Q_WATCHFIRE:
        if (p->watchfire & RESCUE_FIRST)
            page.memory = "We brought them both in by lamplight. Malka taught the new watch. At last I saw her boots standing empty beside the fire.";
        break;
    case Q_WHEEL:
        if (p->wheel & WATER_MUSIC)
            page.question = "Now when it rains, the buckets play three notes.";
        else if (p->wheel & TALLA_ORDER)
            page.question = "Talla's three hooks are ready for the stall.";
        break;
    case Q_TEETH:
        if (p->drove & DROVE_LOWER) {
            page.title = "White stones";
            page.memory = "I looked down at the white stones by the spring. One got up on little black knees. The flock had reached the water.";
            page.question = "I know the way down to the spring now.";
        }
        break;
    case Q_TURN:
        if (p->turn & DRY_WALK) {
            page.memory = "We signed for the covered walk. The neighbors look after the roof. A road goes all the way to a door, as Olwen says.";
            page.question = "Both gates are open. Corin brings the supper pot.";
        }
        break;
    }
    return page;
}

static void saw(Prints *b, int plate) {
    b->w[plate / 64] |= 1ull << plate % 64;
}
static Prints oldPrints(const Save *p) {
    Prints pages = {{1ull << SUNRISE}};
    if (p->histories)
        saw(&pages, CHIME_PLATE);
    if (roadKnown(p))
        saw(&pages, TOWPATH);
    if (p->works & UNDER_MILL)
        saw(&pages, FORK);
    if (schoolKnown(p) || p->fleet)
        saw(&pages, PUPILS);
    if (p->ledger & (WEIGHED | KEYSTONE))
        saw(&pages, DIADEM_PLATE);
    if (p->snow & WOKE_RIME)
        saw(&pages, DRAGON_POST);
    if (p->wick || p->windows)
        saw(&pages, DOORS);
    if (p->petals || p->skyInk)
        saw(&pages, FOX_MAIL);
    if (p->breakfast)
        saw(&pages, FIRST_MEAL);
    if (p->line)
        saw(&pages, THE_LOAD);
    if (p->lamps)
        saw(&pages, WAYLIGHT);
    if (potKnown(p))
        saw(&pages, SHELL_HOUSE);
    if (sailKnown(p))
        saw(&pages, GOLDEN_CROOK);
    if (p->watch)
        saw(&pages, GUEST_SEAT);
    if (p->skyworks & SAW_ORRERY)
        saw(&pages, SKY_PRINT);
    if (p->skyworks & READ_CRADLE)
        saw(&pages, SATCHEL_PRINT);
    if (p->keeper & SAW_HERON)
        saw(&pages, HERON_PRINT);
    if (p->amber & MET_IRIS)
        saw(&pages, SIX_FEET_PRINT);
    if (p->listener & WHITE_SKETCH)
        saw(&pages, LISTENER_PRINT);
    if (p->printer & BORROWED_GLASS)
        saw(&pages, PRESS_PRINT);
    if (p->knock & ENTERED_BOUGH)
        saw(&pages, COPPER_PRINT);
    if (p->hold)
        saw(&pages, ROAD_PRINT);
    if (p->march & ENTERED_MARCH)
        saw(&pages, BELL_PRINT);
    if (p->tracks)
        saw(&pages, OTTER_PLATE);
    if (p->choir & ENTERED_CHOIR)
        saw(&pages, KEEPER_PLATE);
    if (p->choir & HEARD_BREATHER)
        saw(&pages, SLEEPER_PLATE);
    if (p->frost & FROST_KNOWN)
        saw(&pages, FROST_PLATE);
    if (p->briar & ENTERED_BRIAR)
        saw(&pages, BRIAR_PLATE);
    if (p->wild & ENTERED_WILD)
        saw(&pages, THORN_PLATE);
    if (p->inn & OWN_INN)
        saw(&pages, INN_PLATE);
    if (p->inn & SAW_COPPER)
        saw(&pages, COPPER_PLATE);
    if (p->ember & ENTERED_EMBER)
        saw(&pages, EMBER_PLATE);
    if (p->ember & HEARD_MOUNTAIN)
        saw(&pages, SPLINTER_PLATE);
    if (p->ember & SAW_COLOSSUS)
        saw(&pages, DIGGER_PLATE);
    if (p->deep & ENTERED_DEEP)
        saw(&pages, WHISPER_PLATE);
    if (p->deep & MET_EIDER)
        saw(&pages, LOW_PLATE);
    if (p->deep & SAW_BIG_DIM)
        saw(&pages, DIM_PLATE);
    if (p->coast & MET_MARRAM)
        saw(&pages, TIDE_PLATE);
    if (p->coast & SAW_PICTURE)
        saw(&pages, CHAIR_PLATE);
    if (p->coast & SAW_LOOKING)
        saw(&pages, MIRROR_PLATE);
    if (p->city & MET_POSY)
        saw(&pages, WINDOW_PLATE);
    if (p->city & GAVE_LETTER)
        saw(&pages, VOICE_PLATE);
    if (p->city & SAW_THRONE)
        saw(&pages, COAT_PLATE);
    if (p->table & TABLE_SET)
        saw(&pages, TABLE_PLATE);
    if (p->table & KING_UP)
        saw(&pages, UP_PLATE);
    if (p->table & SHARED_DAWN)
        saw(&pages, SHARED_PLATE);
    if (p->table & RETURNED_HOURS)
        saw(&pages, RETURNED_PLATE);
    if (p->table & RANG_HOME)
        saw(&pages, ROPE_PLATE);
    if (p->again)
        saw(&pages, AGAIN_PLATE);
    if (p->isles & LIT_HOMEWARD)
        saw(&pages, GAP_PLATE);
    if (p->isles & STARS_UP)
        saw(&pages, FOUND_PLATE);
    if (p->teapot & KETTLE_ON)
        saw(&pages, POT_PLATE);
    if (p->teapot & FOUND_FIFTH)
        saw(&pages, LEGS_PLATE);
    if (p->wave & RAIN_TUNE)
        saw(&pages, SPOUT_PLATE);
    if (p->wave & FOUND_SIXTH)
        saw(&pages, HARBOR_PLATE);
    if (p->playtime & IN_LINE)
        saw(&pages, QUEUE_PLATE);
    if (p->playtime & FOUND_SEVENTH)
        saw(&pages, DING_PLATE);
    if (p->topsy & SAID_HELLO)
        saw(&pages, HELLO_PLATE);
    if (p->topsy & FOUND_EIGHTH)
        saw(&pages, LANTERN_PLATE);
    if (umBack(p))
        saw(&pages, UM_PLATE);
    if (p->um & FOUND_NINTH)
        saw(&pages, FIRST_PLATE);
    if (p->skyful & COUNTED_TEN)
        saw(&pages, TEN_PLATE);
    if (p->skyful & DREW_US)
        saw(&pages, US_PLATE);
    if (p->post & SORTED_POST)
        saw(&pages, LATE_PLATE);
    if (p->post & LAMP_ANSWERED)
        saw(&pages, LAMP_PLATE);
    if (p->warm & MET_SCORCH)
        saw(&pages, TOAST_PLATE);
    if (p->warm & LAMPS_SEEN)
        saw(&pages, SMILE_PLATE);
    if (p->kinds & EVERY_NOTE)
        saw(&pages, KINDS_PLATE);
    if (p->kinds & KINDS_DRAWN)
        saw(&pages, STILL_PLATE);
    if (p->winds & EVERY_LABEL)
        saw(&pages, ROUND_PLATE);
    if (p->winds & WINDS_TOLD)
        saw(&pages, DRAWER_PLATE);
    if (p->peak & SAW_PEAK)
        saw(&pages, PEAK_PLATE);
    if (p->peak & BOOM_CALM)
        saw(&pages, COUNT_PLATE);
    if (p->loft & FURL_FOUND)
        saw(&pages, KITE_PLATE);
    if (p->loft & REEDS_SING)
        saw(&pages, REED_PLATE);
    if (roostBuilt(p))
        saw(&pages, SLATE_PLATE);
    if (roostStays(p))
        saw(&pages, KEY_PLATE);
    if (mailCount(p))
        saw(&pages, FERRY_GLASS_PLATE);
    if (p->night & MAIL_WROTE)
        saw(&pages, SIGNED_PLATE);
    if (p->riverCase & CASE_KEY)
        saw(&pages, ONLY_KEY_PLATE);
    if (p->riverCase & CASE_SOLVED)
        saw(&pages, LITTLE_RIVER_PLATE);
    if (p->minuteCase & (CASE_NOTE << BRASS_STAR))
        saw(&pages, STAR_BOW_PLATE);
    if (p->minuteCase & MINUTE_DONE)
        saw(&pages, PORTER_PLATE);
    if (yardScores(p->trials))
        saw(&pages, YARD_PLATE);
    if (p->trials & HALL_SIGNED)
        saw(&pages, TWO_HANDLES_PLATE);
    if (loopDye(p->braid))
        saw(&pages, BRAID_PLATE);
    if (p->braid & FOX_HOME)
        saw(&pages, POCKETS_PLATE);
    if (p->thirdCup & WEIGHED_IN)
        saw(&pages, PIPE_PLATE);
    if (p->thirdCup & DOOR_HUNG)
        saw(&pages, NOTCH_PLATE);
    if (p->curtain & SAW_STAGE)
        saw(&pages, HELMET_PLATE);
    if (p->curtain & GAVE_SHOW)
        saw(&pages, LAST_SEAT_PLATE);
    if ((p->school & SCHOOL_LESSONS) == SCHOOL_LESSONS)
        saw(&pages, THREE_HANDS_PLATE);
    if (p->school & WATER_RIGHT)
        saw(&pages, CUTTINGS_PLATE);
    return pages;
}
Prints witnessed(const Save *p) {
    Prints pages = oldPrints(p);
    for (int i = 0; i < COUNT(returns); i++)
        if (completed(p, returns[i].quest))
            saw(&pages, FIRST_RETURN + i);
    return pages;
}

bool printKnown(const Save *p, int plate) {
    if ((unsigned)plate >= PLATES)
        return false;
    // Jigsaws use the original prints. No need to resolve the later returns.
    Prints pages = plate < FIRST_RETURN ? oldPrints(p) : witnessed(p);
    return pages.w[plate / 64] >> plate % 64 & 1;
}
int recapCount(const Save *p) {
    return printTotal(witnessed(p));
}
int printTotal(Prints pages) {
    int n = 0;
    for (int i = 0; i < PRINT_WORDS; i++)
        n += __builtin_popcountll(pages.w[i]);
    return n;
}

static StoryCard sunrise(const Save *p) {
    int f = p->flags;
    StoryCard page = {SUNRISE, Q_BELL, "The first morning",
                      "After three hundred years of dark, the sun came up. In Brindlewick a bell "
                      "rang all by itself. I was just passing through.",
                      "Did anyone see who rang the bell?"};
    if (f & HATCH) {
        page.memory = f & COMPANION ? "A dragon hatched under the tower. I asked Cinder to come "
                                      "with me. That tiny voice could fill a bell tower."
                                    : "A dragon hatched under the tower. I gave Cinder a home in "
                                      "the belfry. On cold days the village chimneys glow.";
        page.question = !(f & HEARD)  ? "Will the bellkeeper believe me?"
                        : !(f & PAID) ? "What will Orrin make of a bell that sings?"
                        : !(f & DEED) ? "Orrin left me a key. Which house has a blue roof?"
                                      : "I have my own front door now. What else woke up?";
    } else if (f & OPEN) {
        page.memory = f & BOSS ? "Below the tower, I stopped a brass giant. Two little cuts in each link "
                                 "of its chain. I heard a small voice from the nest."
                               : "I found a hall under the watchtower. Water and light wind an old "
                                 "clock. Something stirs beyond it.";
        page.question = "What does the sound under the tower have to do with the bell?";
    } else if (f & PRINTS) {
        page.memory = "Blue glass over warm hoofprints on the far side of the village bridge. "
                      "Something had dragged a heavy chain along from the watchtower.";
        page.question = p->sunhart & FED_ROWAN ? "It was Rowan, running from his own shadow! Then whose was the chain?"
                                              : "What crossed the bridge at first light?";
    } else if (f & HEARD) {
        page.memory = "Orrin buried the clapper himself. Yet the minute the sun came up, the empty "
                      "bell rang. Something crossed the bridge.";
        page.question = "How does an empty bell make a sound?";
    }
    if (rowansChain(p) && (!(f & HATCH) || (f & DEED)))
        page.question = "Two cuts in the link by the bridge. So Rowan ran home trailing the keeper's chain!";
    return page;
}

static StoryCard chimes(const Save *p) {
    StoryCard page = {
        CHIME_PLATE, Q_SCORE, "A tune in the dark",
        "A height chart and the last page of a log. Someone drew the very same marks on both.",
        "What would Una make of those marks?"};
    if (completed(p, Q_SCORE)) {
        page.memory = "The log says the mountain went quiet when the sun went out. I played the "
                      "dragons' song on Pip's chimes. A voice sang back.";
        page.question = p->firstFire ? "The keepers hid the sun from the emperor. Did they know "
                                       "what was sleeping underneath us?"
                                     : "If it heard the music, is it still asleep?";
    } else if (p->tales & SCORE) {
        page.memory = "Una read the marks as notes. Each little dragon learns a song to keep the "
                      "mountain asleep. Each is called Cinder.";
        page.question = p->tales & PIPES ? "What will happen when I play it at the bell?"
                                         : "Could Pip make something to play it on?";
    } else if (p->histories == 1) {
        page.memory = "A page in the Lantern Archive says someone took the sun away. By noon the "
                      "mountain had stopped moving.";
        page.question = "Do the marks under the date appear in the other wing?";
    } else if (p->histories == 2) {
        page.memory = "I found a height chart beside the Singing Rill. Every line says Cinder. The "
                      "last one is higher than a door.";
        page.question = "Who kept the records in the other wing?";
    }
    return page;
}

static StoryCard towpath(const Save *p) {
    int clues = roadClues(p);
    StoryCard page = {TOWPATH, Q_VANISHED, "A road with no road",
                      "Somebody surveyed a road across a field. The evidence is still there, but "
                      "the road itself is gone.",
                      "What did the surveyors see?"};
    if (p->towpath & ROAD_PASS) {
        page.memory = "Three lamps guide Vico's carts to the Toll House again. The road was a "
                      "towpath. Boats once went to Osier along it.";
        page.question = p->works & ROLL_READ
                            ? "Someone wanted Osier off the map. Who kept its name alive?"
                            : "Who moved a whole river?";
    } else if (roadOpen(p)) {
        page.memory = "Through the old glass I lined up three lamps. All the way from town to the "
                      "Toll House, a towpath came to light.";
        page.question = "Could Vico fit a market cart along that path?";
    } else if (clues & INSCRIPTION) {
        page.memory = "I have a name for the place the road forgot. Osier. The surveyors who "
                      "measured this valley left their tools behind.";
        page.question = "Why would anyone leave a village off a map?";
    }
    return page;
}

static StoryCard millRecord(const Save *p) {
    StoryCard page = {FORK, Q_WORKS, "Beneath the mill",
                      "I found the workings of a whole river under a broken mill. Two seals guard "
                      "the way to the Branch House.",
                      "Why put a lock on a river?"};
    if (p->works & ROLL_READ) {
        page.memory = p->works & GANNET_FLOW
                          ? "The palace emptied the river to send a bell down it. I turned the "
                            "water to Gannet Farm. Blue flowers grow under the windmill."
                      : p->works & OSIER_FLOW
                          ? "The palace emptied the river to send a bell down it. I sent the water "
                            "back to Osier. Trout leap by the school landing."
                          : "The register says seven children escaped by cart. The palace ordered "
                            "the river emptied and a bell sent down the channel.";
        page.question =
            !(p->works & MILL_FLOW)
                ? "One river, two channels. Where would the children have sent the water?"
            : p->march & READ_HEART ? "The tracks ended in the Drowned March. Does the river remember?"
            : seenPlace(p, BELL_RUNNER) ? "Could that great sledge have carried the bell south?"
            : p->secondFire             ? "Is that the bell I saw in Wick's drowned city?"
                                        : "Where do the tracks of a bell end?";
    } else if (p->works & POST_DELIVERED) {
        page.memory = "A paper boat found the school post. Seven children got out together. The "
                      "register is still in the Branch House.";
        page.question = "Who was keeping count?";
    }
    return page;
}

static StoryCard pupils(const Save *p) {
    bool school = schoolKnown(p);
    StoryCard page = {PUPILS, school ? Q_WINDOW : Q_FLEET, "Roll call",
                      "In Willowwood there's a house where the children from Osier went to school. "
                      "The lesson never quite ended.",
                      "Where does the little glass bird belong?"};
    if (p->lark & EIGHTH_LIGHT) {
        page.memory = "Seven children counted themselves and called out 'Eight!' The last window "
                      "at Willowwood School belongs to Miss Lark.";
        page.question = p->fleet & SHARED_LIGHT ? "Did she hear the seven boats singing?"
                                                : "Who else remembers their teacher?";
    } else if (p->lark && (p->tracked == Q_WINDOW || !p->fleet || (p->fleet & SHARED_LIGHT))) {
        if ((p->lark & BOTH_TRACES) == BOTH_TRACES) {
            page.memory = "The key I rubbed off the last barge fits the bird on Miss Lark's "
                          "blackboard. Three circles surround it, just like her window.";
            page.question = "Can I get the light in the middle to reach the key?";
        } else if (p->lark & KEEL_PRINT) {
            page.memory = "The old barge carries a bird with a key in its beak. I made a copy. "
                          "It's signed by Miss Lark at Willowwood School.";
            page.question = "Is there another bird at the school?";
        } else {
            page.memory = "Miss Lark drew a bird on her blackboard. The beak is empty. She "
                          "left her class a question about their last boat.";
            page.question = "What does the bird carry on the barge?";
        }
    } else if (p->fleet) {
        page.memory = afloat(p) ? "I put seven wishes out on the river. A light and a note for "
                                  "each child. From the far bank came one more note."
                                : "Veil's gran Nell was one of the seven. Her school book still "
                                  "has a wish in each child's hand. We can make them float.";
        page.question = afloat(p) ? "Who played the eighth note?" : "What would Nell wish for now?";
        if (!(p->fleet & SHARED_LIGHT))
            page.quest = Q_FLEET;
    }
    return page;
}

static StoryCard band(const Save *p) {
    if (p->ledger & KEYSTONE)
        return (StoryCard){
            DIADEM_PLATE, Q_LEDGER, "A circle of people",
            "The first crown was a circle of people. Each kept a piece of dawn. The emperor shut "
            "their light in gold. I carry that hollow band.",
            p->table & RANG_HOME ? "Are the other three shining at home, in their own valleys?"
            : (p->firstFire && p->secondFire)
                ? "Snow and leaf are singing. Whose voices belong in the other three windows?"
                : "There are five windows in the band. Who kept those fires?"};
    return (StoryCard){DIADEM_PLATE, Q_LEDGER, "Borrowed hours",
                       "Behind the falls, Nim has kept count through the long night. The city "
                       "borrowed five hours of daylight. Iron took less than glass.",
                       "What did the last counter leave in the tower?"};
}

static StoryCard flight(const Save *p) {
    if (p->firstFire)
        return (StoryCard){DRAGON_POST, Q_SKY, "The first fire",
                           "We carried three letters to the sky. At the First Hearth I heard why "
                           "the keepers hid the sun. The emperor wanted it all.",
                           p->secondFire ? "Why do snow and leaf sing the same tune?"
                           : p->histories & 1
                               ? "Did hiding the sun also quiet the mountain?"
                               : "A second fire in a tree. How did it burn for so long?"};
    if (p->sent == ALL_SENT)
        return (StoryCard){DRAGON_POST, Q_SKY, "Three replies",
                           "A blanket, an egg, a pear in the snow. Rime and I brought every letter "
                           "home. At each bell something answered.",
                           "What will their three sparks light at the First Hearth?"};
    if (p->sent)
        return (StoryCard){DRAGON_POST, Q_SKY, "A reply from the sky",
                           "Rime knew the way above the clouds. We took mail to a house from the "
                           "long night. Its post bell answered!",
                           "Will the other bells remember, too?"};
    if (p->snow & RANG_GONG)
        return (StoryCard){DRAGON_POST, Q_SKY, "Letters in the snow",
                           "A bell answered the storm gong from behind the clouds. Rime can carry "
                           "me up through the sun door. Three letters still need delivering.",
                           "Who could be waiting for a letter that old?"};
    return (StoryCard){DRAGON_POST, Q_RIME, "A dragon wakes",
                       "Three little suns for breakfast! Rime woke by the frozen lake. She wants "
                       "her family to know she is home.",
                       "How far can the storm gong carry?"};
}

static StoryCard doors(const Save *p) {
    if (p->secondFire)
        return (StoryCard){DOORS, Q_ROOTS, "The second fire",
                           p->march & READ_HEART
                               ? "The four lamps brought a street map to life. Wick showed me a drowned city with a "
                                 "bell in the middle. I know her name now. Osier."
                               : "The four lamps brought a street map to life. Wick showed me a drowned "
                           "city with a palace bell that still rings under water.",
                           p->works & ROLL_READ
                               ? "Was the city already under water when the bell arrived?"
                               : "Can anyone down there hear us?"};
    return (StoryCard){DOORS, Q_ROOTS, "The streets below",
                       p->wick ? "At dawn Wick put out the lamps in Blackroot. The roots lost "
                                 "their way. I can carry sparks to the windows by leaf."
                               : "When fire reached a window in Blackroot, the road beneath it "
                                 "began to glow. There are four doors on the hillside.",
                       p->windows == EVERY_DOOR ? "Who rang a bell as the last fire caught?"
                                                : "Where do the roots lead?"};
}

static StoryCard post(const Save *p) {
    if (p->skyInk)
        return (StoryCard){FOX_MAIL, Q_PETALS, "A letter answered",
                           p->skyInk == 1
                               ? "I drew a pink sky for Fox. An answer came back across three "
                                 "hundred years. Pink like a sister's cheeks."
                               : "I sent Fox a green sky. An answer came back across three hundred "
                                 "years. Green like the underside of a leaf.",
                           "What else can the roots carry across time?"};
    return (StoryCard){FOX_MAIL, Q_PETALS, "A letter in bloom",
                       "A child called Fox left a flower in a letter for someone who would see the "
                       "sun. Petals drift in the wind above the lilies.",
                       "If a letter can wait three hundred years, can I still answer?"};
}

static StoryCard meal(const Save *p) {
    return (StoryCard){FIRST_MEAL, Q_TABLE, "A seat for Pip",
                       "Pip used a ladle to tune the pipes. A new bowl from Talla and a very short "
                       "apology put the four of us round a table at the Kettle.",
                       p->breakfast == TABLE_DOOR
                           ? "Can you see the little door we stamped into the brass?"
                           : "Where has the duck on Marn's ladle been swimming today?"};
}

static StoryCard letter(const Save *p) {
    StoryCard page = {THE_LOAD, Q_CABLE, "The last load",
                      "A wire runs across Bellcut. Light on one side. A brake on the other. Who "
                      "sent their letters straight over the valley?",
                      "Can the three painted pipes tell us where the post went?"};
    if (knowsTheShoes(p)) {
        page.title = "Two school shoes";
        page.memory = "Bess wrote the letter. Her father walked to the salt gate to find her, "
                      "shoes round his neck. They made a home above the loft.";
        page.question = "He found her. Who else was missing from the palace books?";
    } else if (rescuedBirds(p)) {
        page.memory = "Bess got two fire-tern chicks out of the load. She carried them up her "
                      "sleeves so nobody would hear their cries.";
        page.question = "Did her father ever find her?";
    } else if (metWriter(p)) {
        page.memory = "Bess recognized the writing and a little bit of jam. The child who hid in "
                      "the last load grew up to make lamps in Saltwake.";
        page.question = "What made Bess climb back inside?";
    } else if (p->line & WIRE_LETTER) {
        page.memory = "A child wrote to Dad from the wire. 'They wrote EMPTY on the last load.' "
                      "The load rang when the child sneezed.";
        page.question = "Who makes lamps south of the salt gate? Would they know the address?";
    } else if (wireReady(p)) {
        page.memory = "Light on both hills. The copper post is ready to cross the valley again.";
        page.question = "What keeps sliding under the floorboards?";
    } else if ((p->line & GLASS_WORDS) == GLASS_WORDS) {
        page.question = "Rain, star, home. What happens if we light the signal at the wick house?";
    }
    return page;
}

static StoryCard coast(const Save *p) {
    StoryCard page = {WAYLIGHT, Q_TERN, "A road in fog",
                      "Someone left a bird to watch a lamp on the salt steps. On foggy days even "
                      "the salt runners lose the road.",
                      "Who is waiting across from the toll bowl?"};
    if (p->lamps >= TERN_SENT) {
        page.memory = "Brass the fire-tern carries a spark from one nest to the next. I ring the "
                      "low bell and he sings the high note.";
        page.question = "Can we take the light all the way back to town?";
    }
    if (p->lamps >= LOFT_LIT) {
        page.memory = "Three lamps burn between the toll and the harbor. A salt cart can get "
                      "through in fog. Brass is home.";
        page.question = p->lamps < LAMPS_KEPT ? "The lamp maker left a message. Where's Bess?"
                        : p->teaSet
                            ? "Do you remember what we painted on the cups at the loft?"
                            : "The little bird lamp is ours. Who else visits the loft at midday?";
    }
    return page;
}

static StoryCard shellHouse(const Save *p) {
    return (StoryCard){SHELL_HOUSE, Q_POTS, "China on the move", chapter(p, Q_POTS)->story,
                       (p->borrowers & HULL_LIT) ? "Where could I put that lamp at home?"
                       : (p->borrowers & POT_TAPPED)
                           ? "How many homes could I make with just one pot?"
                           : "Why leave a hole at the bottom of a teapot?"};
}

static StoryCard shepherd(const Save *p) {
    return (StoryCard){GOLDEN_CROOK, Q_WINGS, "The dragon's herd", herdChapter(p)->story,
                       (p->room.read & NINTH_TALE) ? "Would Len tell that story the same way?"
                       : hasLenToy(p)              ? "What else can a wooden sailback do at home?"
                       : (p->sail & WING_CALL)     ? "Has Len ever heard that call?"
                       : (p->sail & CUT_LOOSE)
                           ? "Could there be more than one little one?"
                           : "What could make a dragon circle one patch of grass?"};
}
static StoryCard lastWatch(const Save *p) {
    unsigned w = p->watch;
    StoryCard card = {GUEST_SEAT, Q_SHADOW, "The place by the door",
                      "Old glass at the Watch keeps a copy of my shadow. If I leave it on a ring I "
                      "can be in two places at once.",
                      "Who else has the glass kept safe?"};
    if (w & SAW_DAIS) {
        card.memory =
            "The king needs light. His voice is still asking for an hour. He says all five agreed.";
        card.question = "How long can a voice last in a piece of glass?";
    }
    if (w & MOULD_FREE) {
        card.memory = "A smith cut a bite out of a seal so the king couldn't copy it. Even a cup "
                      "could tell you which stamp was real.";
        card.question = "Did the smith leave anything in the Writing House?";
    }
    if (w & FIVE_STAMPS) {
        card.memory = "Along the bottom of an order, five identical signatures. The same little "
                      "hook on every Y. The throne let one hand speak for all.";
        card.question = w & MOULD_FREE ? "Would the king count a voice without a seal?"
                                       : "Is there a mark the king couldn't copy?";
    }
    if (w & ORDER_STAYED) {
        card.memory = "One small voice by the door stopped the king's order. The Watch kept a "
                      "place for a guest. Under the sun a stair opened.";
        card.question = w & TWELVE_BEDS
                            ? "The Watch pulled the carts. Did the children get down safely?"
                            : "Where did the Watch go? Was anybody left behind?";
    }
    return card;
}

static StoryCard almanac(const Save *p) {
    return (StoryCard){SKY_PRINT, Q_ORBITS, "The Hanging Sky", orbitChapter(p)->story,
                       p->skyworks & FIRED_POST ? "Whose foot was big enough to leave that mark?"
                       : (p->skyworks & SKY_FOUR) == SKY_FOUR
                           ? "Which way does a dragon look at dawn?"
                           : "If there's only one sun, what are the five fires for?"};
}
static StoryCard cradle(const Save *p) {
    return (StoryCard){SATCHEL_PRINT, Q_ORBITS, "The undelivered letter",
                       "A rider went down on foot. Her mount stayed up here on duty. The flap was "
                       "still stuck down with a scale when I found it.",
                       (p->skyworks & FIRED_POST)
                           ? "I know who held the last watch. Did her rider get home?"
                           : "What was she guarding all alone?"};
}

static StoryCard heronMemory(const Save *p) {
    unsigned k = p->keeper;
    StoryCard card = {
        HERON_PRINT, Q_VESPER, "The long watch",
        "Three royal clasps held Vesper to her post. The astronomer made her to guard the hours.",
        "What was she trying to tell me?"};
    if (unbound(p) == FREE_WINGS) {
        card.memory = "When the last clasp fell off I could read the words hidden under all three. "
                      "'Let them sleep.' Vesper kept an hour of darkness.";
        card.question = "Who was supposed to be asleep?";
    }
    if (k & HEARD_BOTH) {
        card.memory = "All forty-three people on the carts were safe. The palace kept asking for "
                      "the hour. Even the king's cough was the same each time.";
        if (k & COURT_SIGNAL)
            card.memory =
                k & RAISED_WING
                    ? "All forty-three reached the barley. The king's voice kept repeating, cough "
                      "and all. I chose gold wings to guide people at night."
                    : "The palace kept asking for the hour after all forty-three were safe. I "
                      "chose the horn so travelers could hear the way through fog.";
        card.question = p->city & TOLD_QUILL ? "Quill opens the letters now. Who will write one to Vesper?"
                        : (p->knock & FALSE_RECEIPT)
                            ? "The stamp knew my three marks. Did the voice hear them too?"
                            : "What if we sent the palace a message it had never heard?";
    }
    return card;
}
static StoryCard sixFeet(const Save *p) {
    bool home = p->amber & IN_YARD;
    return (StoryCard){SIX_FEET_PRINT, Q_AMBER, "A very small lamp",
                       p->partnership == RUNS ? "I went into business with a rope maker, a carter and a "
                                                "lamp beetle. That's why it's called Six Feet Trading."
                       : p->partnership ? "I backed the orange wagon. Iris painted our stops. "
                                          "One foot for each, Penny. Plenty to spare."
                       : p->dispatch & PENNY_REST ? "Iris tucked the short wool round six little feet. "
                                                    "I never knew a beetle could hum."
                       : home ? "Iris and Penny made it out of the Underfair. There's room for "
                                "both of them beside the wagon."
                              : "I found Iris under the road. She went down there to help a little "
                                "light that was caught in the freight works.",
                       p->partnership ? "What could we carry for each other on the next trip?"
                       : home         ? "What's Iris going to do with all that rope?"
                                      : "How can I get them both home?"};
}
static StoryCard whiteStag(const Save *p) {
    if (p->listener & WINTER_WORD)
        return (StoryCard){LISTENER_PRINT, Q_LISTENER, "Borrowed winter",
                           "The root kept a voice. A family would lend one winter of warmth if "
                           "someone came back in spring to ask again.",
                           p->knock & FALSE_RECEIPT ? "Did that family ever get to say no again?"
                                                    : "Did anybody go back in spring?"};
    return (StoryCard){
        LISTENER_PRINT, Q_LISTENER, "A listening stag",
        "The white stag stood still long enough for a sketch. Then he set off among the old trees.",
        "What can he hear through the roots?"};
}
static StoryCard nurserySky(const Save *p) {
    return (StoryCard){PRESS_PRINT, Q_PRINTER, "Paper stars",
                       (p->printer & SKY_MODEL)
                           ? "The press in the Watch can put a sky on a scrap of paper. Now I can "
                             "have stars in my cottage even on a cloudy night."
                           : "An old press under the Watch needs star pictures. I can fit the "
                             "little glass into the hanging tubes.",
                       picturesMade(p) == 3 ? "Which sky shall I light at home?"
                                            : "What do the stars look like from the other rooms?"};
}
static StoryCard secondKnock(const Save *p) {
    unsigned k = p->knock;
    StoryCard card = {COPPER_PRINT, Q_KNOCK, "The copper line",
                      "A village inside one enormous tree. A copper pipe runs out across the cut, "
                      "all the way to the horn on the hill.",
                      "I wonder who is on the other end."};
    if (k & MET_TANSY) {
        card.memory = "Tansy gets the same three words down the pipe whatever she asks her sister. "
                      "'I say yes.'";
        card.question = "What did her sister actually say?";
    }
    if (k & DRUM_LIVE)
        card.memory = "The glass drum held a promise to keep every roof warm. A tired voice asked "
                      "for an hour from every house.";
    if (k & REED_LIVE) {
        card.memory = "A voice said no. I heard it myself at the reed pipe. A clunk and somebody "
                      "else saying 'I say yes.'";
        card.question = "Could the same thing happen to my voice?";
    }
    if (k & FALSE_RECEIPT) {
        card.memory = "I said no and signed with three knocks. The exchange stamped my own marks "
                      "on a yes. It can do that to a brand new message.";
        card.question = "Can I get past the stamp to the person at the other end?";
    }
    if (k & HEARD_SEDGE) {
        card.memory =
            k & SENT_SUPPER
                ? "The exchange turned my no into a yes. I went round the stamp and heard Sedge "
                  "ask for the burnt bit of supper. There's a bell under her boat."
                : "The exchange stamped my no as a yes. I got past it. Sedge still has her blue "
                  "cup. A great bell rings under the boats in the Drowned March.";
        card.question = k & RETURN_WIRE && p->march & FOUND_BELL ? "The ground breathes and the bell hums. Who is breathing?"
                        : k & RETURN_WIRE ? "How do you ring a bell under water?"
                                        : "How will Tansy take the news?";
    }
    return card;
}

static StoryCard nightRoad(const Save *p) {
    unsigned k = p->hold;
    StoryCard card = {ROAD_PRINT, Q_LIGHT, "The night road",
                      "Brock and Dot look after an old fort on the forest road. When the lamps "
                      "went out the wolves came to sleep on the path.",
                      "Where does the road go?"};
    if (k & LONG_LIT)
        card.memory = "I set the lamps so that people have light and the wolves have their dark. "
                      "Everybody got to go home.";
    if (k & READ_LOG) {
        card.memory = "A tired voice told the old wardens to put out the lamps and see nothing. A "
                      "bell as big as a house went by in the dark. They wrote it down.";
        card.question = "Where do you take a bell that size?";
    }
    if (k & TURNED_PAGE) {
        card.memory = "The bell went one way. Seven children in socks went the other. One warden "
                      "lit one lamp for them and signed with an owl.";
        card.question = "Does anyone remember that lamp?";
    }
    if (k & ROAD_OPEN && lampTrail(p) == OWL_CARVED) {
        card.memory = "The road is lit down to the Drowned March. Whoever lit that lamp stayed behind until the cart was gone. Dot carved them an owl.";
        card.question = "Does anyone remember that lamp? We do.";
    } else if (k & ROAD_OPEN) {
        card.memory = k & SENT_GOODNIGHT
                          ? "The road is lit down to the Drowned March. I blinked goodnight with "
                            "the great lamp and a blue light said goodnight back."
                          : "The road is lit down to the Drowned March. I blinked all clear with "
                            "the great lamp and a blue light laughed back.";
        card.question = p->knock & HEARD_SEDGE ? "Is that a lamp in a blue cup?"
                                               : "Who lives out there on the water?";
    }
    return card;
}

static StoryCard bellInWater(const Save *p) {
    unsigned k = p->march;
    StoryCard card = {BELL_PRINT, Q_WATERBELL, "The bell in the water",
                      "The road ends in a town with water in its streets. The boats are roped "
                      "together. Pull one up and another goes down.",
                      "Who's blinking that blue light?"};
    if (k & MET_SEDGE) {
        card.memory = p->knock & RETURN_WIRE
                          ? "I found Sedge. She mends boats and keeps a candle in the blue cup so "
                            "that anyone awake can see it. She misses her sister."
                          : "I found the person behind the blue light. Sedge mends boats. She has "
                            "a sister in Bellbough she hasn't seen for a long time.";
        card.question = "Why does her soup jump out of the cup?";
    }
    if (k & FOUND_BELL) {
        card.memory = "There's a bell as big as a house under the March, hung on ropes. Somebody "
                      "filed the name off the front.";
        card.question = "Whose bell is it?";
    }
    if (k & READ_HEART) {
        card.memory = "Whoever filed the name off never looked inside. It says Osier made it, to "
                      "ring for everyone who sleeps by the river.";
        card.question = "What happened to the people it rang for?";
    }
    if (k & CARRIED_WORD) {
        card.memory = "Osier's bell was hidden in the March on purpose. Sedge painted the name a "
                      "yard high. Tansy has her sister back, and I have a small blue cup.";
        card.question = "What takes a breath before the water climbs?";
    }
    return card;
}

static StoryCard nobodyTrod(const Save *p) {
    unsigned k = p->tracks;
    StoryCard card = {OTTER_PLATE, Q_TRACKS, "Nobody trod on anybody",
                      "Dot counts the road lamps every morning. Some mornings there are fewer. She "
                      "has written it all down, very neatly.",
                      "Who borrows a lamp and never says so?"};
    if (k & READ_POST) {
        card.memory = "There are webbed prints under the last lamp. They go east, right past the "
                      "wolves' den, and they don't step on a single tail.";
        card.question = "What has webbed feet and wants a lamp?";
    }
    if (k & READ_BEND) {
        card.memory = "One big set of feet and some very small ones, side by side. Through the fort, "
                      "out of the east doors and along the water.";
        card.question = "Where do they all sleep?";
    }
    if (k & FOUND_HOLT) {
        card.memory = "An otter and three cubs live under the old slipway. The water came into "
                      "their house. The cubs won't sleep without a light.";
        card.question = "What would a Nightwarden do?";
    }
    if (k & BEEN_KIND)
        card.memory = k & HUNG_LOW
                          ? "Three otter cubs couldn't sleep without a light, so I hung one just "
                            "for them, low down, where a small paw can reach it."
                          : "Three otter cubs couldn't sleep without a light, so they can keep "
                            "Dot's three small lamps. There are plenty of others.";
    if (k & JUNIOR)
        card.question = "The water is coming up. Who else had to move house?";
    return card;
}

static StoryCard riverKeeper(const Save *p) {
    unsigned k = p->choir;
    StoryCard card = {KEEPER_PLATE, Q_KEEPER, "The keeper under the water",
                      "Joss's ferry goes down the red steps to a hall under the March. The lamps "
                      "are lit. The water breathes in and out.",
                      "Who sweeps the floor of a drowned hall?"};
    if (k & MET_WARDEN) {
        card.memory = "The River Warden is as big as a mill and keeps house at the bottom of the "
                      "river. They hung Osier's bell there. They drink from a very small cup.";
        card.question = "Why would anyone hang a bell so low?";
    }
    if (k & READ_WATERLIGHT) {
        card.memory = "The wall says they hung the bell low so the deep would hear her sing and "
                      "sleep. They never took her. They only kept her company.";
        card.question = "Then who gave the order to move her?";
    }
    if (k & BELL_CHOSEN) {
        card.memory = k & BELL_HOME
                          ? "The River Warden carried Osier's bell home along the bottom of the "
                            "river. The March has a small bell now. It's very proud."
                          : "Osier's bell stayed to sing the deep to sleep. At the old landing the "
                            "River Warden cut five letters back into the stone. Osier.";
        card.question = k & TOLD_JOSS ? "Who has been listening to the bells all this time?"
                                      : "Will Joss believe where his boat has been?";
    }
    return card;
}
static StoryCard deepSleeper(const Save *p) {
    StoryCard card = {SLEEPER_PLATE, Q_KEEPER, "Two voices",
                      "The palace pipe said the same words twice, with the same cough. Nobody was "
                      "there. Under the grating something enormous was really breathing.",
                      "What sleeps under the river, and what hurts it?"};
    if (p->choir & BELL_CHOSEN)
        card.question = "What would help something that big feel better?";
    return card;
}

// Some memories are of things the traveler found for themselves. A link
// to a nearby story could tell them to leave the very place they needed.
StoryCard activityNotes(const Save *p, int plate) {
    StoryCard note = {.plate = plate, .quest = -1};
    switch (plate) {
    case FROST_PLATE:
        note.title = "Frost on a walk";
        note.memory = "Find pale rings in a row on the water. Stand by the first and press A. "
                      "The little white stones will wait for the walk home.";
        note.question = "In a fight, hold L1 and tap A to slow a foe.";
        break;
    case BRIAR_PLATE:
        note.title = "Briar Edge";
        note.memory = "Look for the red sign in the northwest of Blackroot. Beyond it lies danger. "
                      "Brock keeps a safe lamp on this side of the gold line.";
        note.question = p->briar & BRAMBLE_STEP ? "Bramble step snags a foe when I dodge up close." :
                        p->briar & BEAT_OLD_HEDGE ? "Go to the roses on Old Hedge and press A." :
                        "Take a look at Brock's log by the lamp.";
        break;
    case THORN_PLATE:
        note.title = "The Thornwild";
        if (p->court & SENT_WORD) {
            note.memory = "The Briar King sleeps. I wear his rose crown. A guard just as a blow "
                          "lands gives me a little health back.";
            note.question = (p->court & PAID_KING) && p->huntPay ? "Captain! My pay is in the hunt book at Owlhold." :
                            p->court & PAID_KING ? "Brock wrote my name at the top. Captain!" :
                            "Write the last page in the hunt book at Owlhold.";
        } else if (p->court & BEAT_KING) {
            note.memory = "The cords are down for good. I can go back through the crowned door "
                          "at the north end of the Thornwild.";
            note.question = "The king is waiting. Press A by the throne.";
        } else if (p->area == THORN_COURT) {
            note.memory = "On this side of the gold line I'm safe. I can rest by the lamp or go back "
                          "through the door. Fighting is up to me.";
            note.question = p->court & (READ_KEEP_ORDER | SAW_KING) ?
                            "Past the line, three cords hold up the king." :
                            "Press A by the root west of the door.";
        } else if (huntsPaid(p) == QUARRIES) {
            note.memory = "The crowned door at the north end of the Thornwild opens for me. "
                          "It's dangerous in there. I can leave by the lamp.";
            note.question = "Go past Old Hedge's roses to reach the wood.";
        } else {
            note.memory = "Go past Old Hedge's roses to reach the camp. Beyond the gold line "
                          "there's danger. Follow three signs for each hunt.";
            note.question = !(p->wild & READ_HUNTS) ? "Read the hunt book at Owlhold to begin a trail." :
                            huntBookDue(p) ? "Go back to the hunt book at Owlhold for my pay." :
                            "Write up each hunt in the book at Owlhold.";
        }
        break;
    case INN_PLATE:
        note.title = innTitle(p);
        note.memory = "My inn is on the east bank at Bellwater Falls. Press A at the desk, "
                      "then turn the pages with L1 and R1.";
        note.question = mendedCount(p) == REPAIRS ? "On Looks I can change the sign and the shelf." :
                        p->inn & INN_OPENED ? "Work lists the things still to mend." :
                        "Look on Work. Mend any three things to open.";
        break;
    case COPPER_PLATE:
        note.title = "The cellar hatch";
        if (p->inn & BEAT_COPPER) {
            note.memory = "The Big Copper's back on duty. I can put the lid up on the shelf. "
                          "Go to the inn desk at Bellwater Falls and press A.";
            note.question = "Turn to Looks with L1 or R1 and pick the lid.";
        } else {
            note.memory = "The hatch is by the back wall of my inn at Bellwater Falls. "
                          "Downstairs I'm safe behind the gold line. The inn can run without the cellar.";
            note.question = "Mind the lid. It comes back.";
        }
        break;
    }
    return note;
}

static StoryCard holdStill(const Save *p) {
    unsigned k = p->frost;
    StoryCard card = {FROST_PLATE, -1, "Say please to the water",
                      "Joss put my hand on a tub of rain and told me to breathe out. The water "
                      "held still. A paper boat stopped in the middle, looking pleased.",
                      "What else might hold still, if I asked it nicely?"};
    if (k & (MARCH_ICE | POND_ICE)) {
        card.memory = "I ask the water to hold still, and white stones come up one behind the "
                      "other. Ferrymen left things on the far side for whoever learned next.";
        card.question = "Who will I leave something for?";
    }
    return card;
}
static StoryCard crossHedges(const Save *p) {
    unsigned k = p->briar;
    StoryCard card = {BRIAR_PLATE, -1, "The hedges that woke up cross",
                      "Past the red sign in Blackroot a garden has got up and started walking. "
                      "Brock lights a lamp there. Everything behind the gold line is safe.",
                      "What would make a hedge so angry?"};
    if (k & BEAT_OLD_HEDGE) {
        card.memory = "Old Hedge sat down at last and came out in roses. He wasn't wicked, only "
                      "worn out. One of his thorns had been cut into a little crown.";
        card.question = p->court & SENT_WORD ? "There's a bud where the little crown used to be." :
                        p->court & SAW_KING ? "I found another crown, deep in the wood." :
                        "Who has been telling the hedges what to do?";
    }
    return card;
}
static StoryCard oneWord(const Save *p) {
    StoryCard card = {THORN_PLATE, -1, "Three pages in the hunt book",
                      "Past Old Hedge's roses the wood goes on. Three things in there want settling, and none of them "
                      "is an animal. A small camp keeps the kettle on, just in case.",
                      "Who else has their eye on that hunt book?"};
    if (p->court & SENT_WORD) {
        card.title = "One word";
        card.memory = "A king made of briars was told to guard until word came. Nobody ever sent it. So I did. He "
                      "laughed until he flowered, and now he's asleep.";
        card.question = p->city & SAW_THRONE ? "It was the same tired voice as the pipe. Who else was still waiting for word?"
                                             : "Whose voice was it, down in the roots?";
    } else if (p->court & BEAT_KING) {
        card.title = "A listening king";
        card.memory = "I cut the cords. The Briar King laid his crown down. All the wood went quiet. "
                      "Even the leaves are listening.";
        card.question = "What shall I say to him?";
    } else if (huntsPaid(p) == QUARRIES) {
        card.memory = "Spoons, a cold lamp and a very tall hat hang on the board at Owlhold. I'm a Thorn Warden now. "
                      "There's a door at the north end with a crown on it.";
        card.question = "What has been waiting behind it?";
    }
    return card;
}

static StoryCard bootsOnTheStep(const Save *p) {
    StoryCard card = {INN_PLATE, -1, "My name on the key",
                      "Hettie Larch kept the inn at Bellwater for forty years. She wanted somebody who sits in the "
                      "chairs. She gave me the key, and one pony.",
                      "What shall I mend first?"};
    if (mendedCount(p) == REPAIRS) {
        card.memory = "Fire, stove, beds, garden, pony. All five mended, and there are boots on the step every "
                      "morning. Hettie counts them. She says it sounds like an inn again.";
        card.question = "Who will come in by the road tonight?";
    } else if (p->inn & INN_OPENED) {
        card.memory = "The inn at Bellwater is open. People came in out of the dark and sat down as if they always "
                      "had. The till fills up while I'm out walking. It never minds waiting.";
        card.question = "What else could do with mending?";
    }
    return card;
}
static StoryCard bigCopper(const Save *p) {
    StoryCard card = {COPPER_PLATE, -1, "Something in the cellar",
                      "The pots under the inn have gone funny. The biggest one throws its lid. The inn does very well "
                      "without anybody going down there.",
                      "What does a cross pot want?"};
    if (p->inn & BEAT_COPPER) {
        card.title = "Best pot on the road";
        card.memory = "Forty suppers wide, and somebody went and bought a pan for eggs. It took that very badly. Now "
                      "it's back on the stove, and it sings when it boils.";
        card.question = "Can a pot learn the low part?";
    }
    return card;
}

static StoryCard warmWalls(const Save *p) {
    StoryCard card = {EMBER_PLATE, Q_EMBER, "The town with warm walls",
                      "Inside the White Spine there's a town of smiths. The walls are warm and the forge keeps going "
                      "out. Ondra says it happens whenever the mountain winces.",
                      "Can a mountain wince?"};
    if (p->ember & TOLD_ONDRA) {
        card.memory = p->table & RANG_HOME
                          ? "Five hinges and a little stool, all from one tooth of the palace drill. I can put the stool in my cottage. Ondra took a much heavier one to King's Rest."
                          : "Ondra made five hinges and one small stool out of the tooth. They always make one extra in "
                            "Emberfall. Nobody remembers why. I can put it in my cottage.";
        card.question = p->table & RANG_HOME ? "The sixth hook was for a visitor's coat. Whose coat is on it today?"
                                             : "Who was the sixth hook for?";
    } else if (p->ember & LIT_FORGE) {
        card.memory = "I worked the big bellows and the forge went gold. There's steam in the pipes and the lift is "
                      "awake. Emberfall smells of hot iron and toast.";
        card.question = "What does Shale hear down there?";
    }
    return card;
}
static StoryCard whatTheCupHeard(const Save *p) {
    StoryCard card = {SPLINTER_PLATE, Q_EMBER, "What the cup heard",
                      "Shale gave me a tin cup and I put it to the wall. In, and out. It isn't a noise inside the "
                      "mountain. It is the mountain. Something's sticking in it.",
                      "How do you help somebody that big?"};
    if (p->ember & PULLED_SPLINTER) {
        card.title = "The splinter";
        card.memory = "It was a tooth off an old palace drill. I pulled only when the mountain breathed out. It said "
                      "'ahhh' and all the lamps leaned over. It was never cross. It was sore.";
        card.question = p->city & SAW_THRONE ? "He only wanted everybody warm. Did he know that it hurt?"
                                             : "Who told the machines to keep digging?";
    }
    return card;
}
static StoryCard stillDigging(const Save *p) {
    StoryCard card = {DIGGER_PLATE, Q_EMBER, "Still digging",
                      "Past Nub's red sign the old machines never stopped. The biggest one has a furnace for a tummy. "
                      "Nobody ever has to go in there.",
                      "Who would tell it that it's allowed to stop?"};
    if (p->ember & BEAT_COLOSSUS) {
        card.title = "A very big sit down";
        card.memory = "It dug for a hundred thousand days, because nobody told it not to. Now it's having a rest. Nub put "
                      "a blanket on its knee.";
        card.question = "What do you dream about, if you're a drill?";
    }
    return card;
}

static StoryCard townOfWhispers(const Save *p) {
    StoryCard card = {WHISPER_PLATE, Q_DEEP, "The town that whispers",
                      "Under the mine there's a town where nobody shouts, not even at dinner. It isn't a rule. Somebody very "
                      "big is asleep next door.",
                      "What happens if a pan falls?"};
    if (p->deep & READ_LETTERS) {
        card.title = "Forty-one letters";
        card.memory = "The palace took the light out of the rock and the sleeper rolled. Hushwater wrote to say please "
                      "stop. Forty-one times. Every letter came back. 'He will send word.'";
        card.question = p->city & GAVE_LETTER ? "I carried letter forty-two myself. What will Nod write next?"
                        : (p->deep & TOLD_NOD) || (p->coast & ENTERED_COAST) ? "Who can I give letter forty-two to?"
                                                                             : "Who will carry letter forty-two?";
    } else if (p->deep & LIT_LAKE) {
        card.memory = "The lake went dark when the palace took its light. We woke it up, one nudge at a time. Nod is "
                      "sixty-four and had never seen it blue.";
        card.question = "Why did they need the light so badly?";
    }
    return card;
}
static StoryCard theLowSong(const Save *p) {
    StoryCard card = {LOW_PLATE, Q_DEEP, "Somebody singing low",
                      "Eider hums to the sleeper all night so that it won't wake and roll on anybody. Eider's gran did it, "
                      "and hers. Nobody has ever had a night off.",
                      "Can two people share a song?"};
    if (p->deep & SANG_LOW) {
        card.title = "It turned over";
        card.memory = "I hummed when it breathed out. One gold eye opened and looked at me. It wasn't cross. It was only "
                      "checking. Then it rolled over, and Eider went to bed.";
        card.question = "What's making that light, out by the sea?";
    }
    return card;
}
static StoryCard afraidOfTheDark(const Save *p) {
    StoryCard card = {DIM_PLATE, Q_DEEP, "Three of it",
                      "The palace took the light out of the old rooms and left the dark behind. It's huge, and it keeps "
                      "hiding. Nobody ever has to go in there.",
                      "What does a shadow want?"};
    if (p->deep & BEAT_BIG_DIM) {
        card.title = "Afraid of the dark";
        card.memory = "It had been putting out lamps because it wanted one and didn't know how to hold it. Tuck gave it a "
                      "small one. It's about the size of a cushion now.";
        card.question = "Do shadows sleep with the light on?";
    }
    return card;
}
static StoryCard theSeaGivesBack(const Save *p) {
    StoryCard card = {TIDE_PLATE, Q_COAST, "The sea gives it back",
                      "There was a window here as big as a barn. When the palace took too much light the sea jumped and broke it. "
                      "Marram has been picking it up for nineteen years.",
                      "Where would a gull hide something shiny?"};
    if (p->coast & WINDOW_WHOLE) {
        card.title = "Five colors";
        card.memory = "Blue from a crab, white from a gull, yellow from a cave, red from the tide and one we made. They all went "
                      "back in. The wonky one is my favorite.";
        card.question = "What was it a window for?";
    }
    return card;
}
static StoryCard theSmallChair(const Save *p) {
    StoryCard card = {CHAIR_PLATE, Q_COAST, "The sixth chair",
                      "Five neighbors, five fires, five chairs. And a small one with nobody in it, for whoever lives here next year. "
                      "They kept it empty on purpose.",
                      "Who sat down in it?"};
    if (p->table & DAWN_CAME)
        card.question = "Who will it be for next year?";
    else if (p->coast & SAW_KINGS_REST)
        card.question = "Why is it dark over King's Rest?";
    return card;
}
static StoryCard niceToLookAt(const Save *p) {
    StoryCard card = {MIRROR_PLATE, Q_COAST, "Nobody to look at",
                      "The palace mirrors are still in the rooms behind the caves. They've gone a bit strange. Nobody ever has to go in there.",
                      "What does a mirror look at?"};
    if (p->coast & BEAT_LOOKING) {
        card.title = "It looks very nice";
        card.memory = "The tall mirror kept showing off because nobody ever said anything. So I did. It went pink round the edges.";
        card.question = "What do I look like when I'm not looking?";
    }
    return card;
}

static StoryCard oneLitWindow(const Save *p) {
    StoryCard card = {WINDOW_PLATE, Q_CITY, "One lit window",
                      "It's always evening in King's Rest. Posy keeps one window lit, in case anybody ever comes. Then I came.",
                      "Why is everybody so worried about being cold?"};
    if (p->city & MET_BETTANY)
        card.question = "Whose warmth is it?";
    if (p->table & DAWN_CAME) {
        card.memory = "It used to be evening all day long in King\'s Rest. Posy kept one window lit, in case anybody ever came. Then I came. So did the sun.";
        card.question = "What does Posy do with the lamps now?";
    }
    return card;
}
static StoryCard theSameCough(const Save *p) {
    StoryCard card = {VOICE_PLATE, Q_CITY, "Letter forty-two",
                      "I put it in Quill's hand, and Quill read it out loud. Nobody had ever opened one before. They only stamped them.",
                      "Who's talking behind the curtain?"};
    if (p->city & SAME_COUGH) {
        card.title = "The same cough";
        card.memory = "The voice said it would keep everyone warm. Then it said it again, with the same cough in the same place. "
                      "It's only going round.";
        card.question = "Then who's in the chair?";
    }
    return card;
}
static StoryCard behindTheCurtain(const Save *p) {
    StoryCard card = {COAT_PLATE, Q_CITY, "Behind the curtain",
                      "We let one stripe of sun in, and there was nobody there. Just a coat, a cold cup and a note. He was frightened of "
                      "one bad winter.",
                      "Why did nobody switch it off?"};
    if (p->city & TOLD_QUILL) {
        card.memory = "There was nobody there. Everybody thought somebody else was allowed to stop it. Quill has put the stamp in a "
                      "drawer and is writing back to everyone.";
        card.question = p->table & DAWN_CAME ? "We asked everybody. Why did nobody think of that before?"
                                             : "How do you keep everybody warm, and be fair?";
    }
    return card;
}
static StoryCard fiveChairs(const Save *p) {
    StoryCard card = {TABLE_PLATE, Q_MEETING, "Five chairs, and one more",
                      "They all came. Every one of them had carried a chair. The table is older than the palace, and there's a small place left over.",
                      "Whose is the small place?"};
    if (p->table & KING_UP) {
        card.title = "The hollow crown";
        card.memory = "Five people round a table. One small place left for next year. I used to think a crown had to fit on one head.";
        card.question = p->table & DAWN_CAME ? "Who will be here next spring?" : "Who gets the light?";
    } else if (p->table & SIXTH_SET)
        card.question = "Who has come to sit in the small chair?";
    return card;
}
static StoryCard heGotUp(const Save *p) {
    StoryCard card = {UP_PLATE, Q_MEETING, "He got up",
                      "He was made of old sunshine and one frightened order. Three people told him the truth, and nobody shouted. Then he got up.",
                      "What do you do with three hundred years of mornings?"};
    if (p->table & DAWN_CAME)
        card.question = "The chair is empty. That's how you know it's working.";
    return card;
}
static StoryCard sharedDawn(const Save *p) {
    return (StoryCard){SHARED_PLATE, Q_MEETING, "The Shared Dawn",
                       p->table & RANG_HOME ? "We put it all together, and share it out every winter. It's never finished. Somebody has to clear the road. We take turns."
                                            : "We'll put it all together, and share it out every winter. It won't ever be finished. Somebody will have to clear the road. We'll take turns.",
                       "Whose turn is it next?"};
}
static StoryCard returnedHours(const Save *p) {
    return (StoryCard){RETURNED_PLATE, Q_MEETING, "The Returned Hours",
                       p->table & RANG_HOME ? "Every borrowed morning went home. King's Rest is having its first real winter. Everybody came round with blankets."
                                            : "Every borrowed morning is going home. King's Rest will have a real winter now. Everybody says they'll come round with blankets.",
                       "Did you know that snow squeaks?"};
}
static StoryCard untiedRope(const Save *p) {
    (void)p;
    return (StoryCard){ROPE_PLATE, Q_MEETING, "Somebody untied the rope",
                       "A long time ago somebody tied up our bell, with a very neat bow. Now somebody has untied it. I rang it as hard as I could.",
                       "Who was it? Nobody will say. I like that."};
}
static StoryCard sameRoad(const Save *p) {
    StoryCard card = {AGAIN_PLATE, Q_BELL, "I know this road",
                      "I've walked it before. I'm nearly sure. Everybody is just where I left them, and nobody knows my name yet.",
                      "Who keeps leaving little lights about?"};
    if (p->table & RANG_HOME)
        card.memory = "I\'ve walked it before. I\'m nearly sure. Everybody was just where I left them, and I got to learn their names all over again.";
    if (p->again & SAT_DOWN)
        card.question = "It was me. I left them for me.";
    else if ((p->again & ALL_LIGHTS) == ALL_LIGHTS)
        card.question = "Eight lights on a hill. What are they waiting for?";
    return card;
}
static StoryCard gapInTheStars(const Save *p) {
    StoryCard card = {GAP_PLATE, Q_STARS, "A gap in the stars",
                      "There's a bit of the night with nothing in it. Three friends stopped what they were building and helped me make a lamp for a dragon.",
                      "Who lives where there aren't any stars?"};
    if (p->isles & HEARD_COUNT)
        card.question = "If you're the best at hiding, who comes to find you?";
    return card;
}
static StoryCard readyOrNot(const Save *p) {
    StoryCard card = {FOUND_PLATE, Q_STARS, "Ready or not",
                      "The stars never went out. They were playing hide-and-seek, and nobody came to look. I found three, and the last one got to ten.",
                      "Can you see them from home?"};
    if (p->isles & LOOKED_UP)
        card.question = "There are four now. Where are the others hiding?";
    return card;
}
static StoryCard notAHouse(const Save *p) {
    StoryCard card = {POT_PLATE, Q_TEAPOT, "It isn't a house",
                      "Nought has lived under a tea cozy for three hundred years. We put the kettle on, and the cozy came off, and it was a TEAPOT. It flies.",
                      "Where do you go in a flying teapot?"};
    if (p->teapot & SAW_HALFWAY)
        card.question = "What is Halfway Rock halfway to?";
    return card;
}
static StoryCard fiveLegs(const Save *p) {
    StoryCard card = {LEGS_PLATE, Q_TEAPOT, "Count the legs",
                      "Mizzle has six cloud sheep. I brought seven of them home. One, two, three, four, FIVE. It had been a sheep for three hundred years.",
                      "Will Nought believe it?"};
    if (p->teapot & FIFTH_UP)
        card.question = "Five stars are up. The signpost has four arrows. Which way first?";
    return card;
}
static StoryCard middleHighLow(const Save *p) {
    StoryCard card = {SPOUT_PLATE, Q_WAVE, "Middle, high, low",
                      "At Drip End the sea fell UP, and it's stayed on the ceiling. I turned three gutters till the drips played Tiddle's tune, and a waterspout came down to listen.",
                      "What's at the bottom of a sea that's at the top?"};
    if (p->wave & SAW_HIGH_TIDE)
        card.question = "Who fills the harbor light?";
    return card;
}
static StoryCard inCaseSomebodyCame(const Save *p) {
    StoryCard card = {HARBOR_PLATE, Q_WAVE, "In case somebody came",
                      "The harbor light was number six. It had shone for three hundred years, in case somebody was coming. Then I came, on a jellyfish.",
                      "Can Bilge manage with a candle?"};
    if (p->wave & SIXTH_UP)
        card.question = "Six stars are up. There are three arrows left. Which way next?";
    return card;
}
static StoryCard whoStandsBehindWhom(const Save *p) {
    StoryCard card = {QUEUE_PLATE, Q_PLAY, "Who stands behind whom",
                      "Playtime at Dawdle started three hundred years ago. I got six small clouds into one line, with a very small one at the end, and they made me a paper crown.",
                      "So why didn't the bell ring?"};
    if (windSettled(p))
        card.question = "Has the Headwind learned to whisper yet?";
    return card;
}
static StoryCard tryingNotToLaugh(const Save *p) {
    StoryCard card = {DING_PLATE, Q_PLAY, "Trying not to laugh",
                      "Number seven was the ding. It knew that if it dinged, playtime would be over, and everybody was having such a nice time. Then I went past on a seesaw.",
                      "Does a spoon make a good bell?"};
    if (p->playtime & SEVENTH_UP)
        card.question = "Seven stars are up. Two arrows left, and one's upside down. Which way next?";
    return card;
}
static StoryCard startingWithTheWashingUp(const Save *p) {
    StoryCard card = {HELLO_PLATE, Q_TOPSY, "Starting with the washing up",
                      "Topsy hangs from the bottom of a rock, and so does everybody in it. I had supper there. We did the washing up first, and hello last. Then I turned over.",
                      "Which of us is the wrong way up?"};
    if (p->topsy & DANCED)
        card.question = "I've danced with a Chandelier. Who else has never been asked?";
    return card;
}
static StoryCard veryGoodLantern(const Save *p) {
    StoryCard card = {LANTERN_PLATE, Q_TOPSY, "A very good lantern",
                      "Upsy hung six lanterns on the high street, and there were seven. Number eight had been one for ages. It winked, so I knew.",
                      "Has it stopped hanging upside down yet?"};
    if (p->topsy & EIGHTH_UP)
        card.question = "Eight stars are up. One's still out there, and nobody remembers it. How do you look for that?";
    return card;
}
static StoryCard kitesBoatsTrainsAndCake(const Save *p) {
    StoryCard card = {UM_PLATE, Q_UM, "Kites, boats, trains, cake",
                      "There was an island that everybody had forgotten, and it had gone gray. I turned over cards till it remembered. It came back a quarter at a time.",
                      "How do you forget a whole cake?"};
    if (p->um & NAMED_BUNNY)
        card.question = "I read out a label, and a rabbit remembered who it was. Who sewed it on?";
    return card;
}
static StoryCard theOneWhoWentFirst(const Save *p) {
    StoryCard card = {FIRST_PLATE, Q_UM, "The one who went first",
                      "Number nine went first, and all the others followed it. Then nobody looked to see who was in front. It had been in a box ever since, giggling.",
                      "What do you say to somebody everybody forgot?"};
    if (p->um & NINTH_UP)
        card.question = "Nine stars. That's everybody. It's gone very quiet up there. What are they waiting for?";
    return card;
}
static StoryCard readyOrNotHereICome(const Save *p) {
    StoryCard card = {TEN_PLATE, Q_SKYFUL, "Ready or not, here I come",
                      "We counted to ten, all of us, with a foghorn and a bell and a whistle and some thunder. Then we said the last bit. The whole sky came out.",
                      "How loud is as loud as you can?"};
    if (p->skyful & TOLD_SHUSH)
        card.question = "Even the Shush shouted. It had been saving it up. What else does it know?";
    return card;
}
static StoryCard theOnesThatAreUs(const Save *p) {
    static char said[160];
    int at[US_STARS], name;
    unpackUs(p, at, &name);
    snprintf(said, sizeof said, "They wanted to know how I'd ever find them again. So I joined up nine of them, and gave them a name. It's '%s'.", usNames[name]);
    return (StoryCard){US_PLATE, Q_SKYFUL, "The ones that are us", said, "Who's looking up at it right now?"};
}
static StoryCard slightlyLate(const Save *p) {
    StoryCard card = {LATE_PLATE, Q_POST, "Six letters, slightly late",
                      "There was a kettle on under the old tower. A snail called Express had been looking after six letters, for three hundred years. We sorted them.",
                      "Who would you write to, if it took that long?"};
    if ((p->post & EVERY_LETTER) == EVERY_LETTER)
        card.question = "They've all been delivered. Joss is writing back. Who's going to carry it?";
    return card;
}
static StoryCard somebodyLitTheirs(const Save *p) {
    (void)p;
    return (StoryCard){LAMP_PLATE, Q_POST, "Somebody lit theirs",
                       "Six old roads, and they all go to one warm place that isn't on the map. We lit our lamps. A long way off, a whole row of somebodies lit theirs.",
                       "Who do you think is over there?"};
}
static StoryCard warmAsToast(const Save *p) {
    StoryCard card = {TOAST_PLATE, Q_WARM, "Warm as toast",
                      "Six post dragons couldn't see the way home in the dark, so they stopped somewhere warm. It was only meant to be for the evening.",
                      "Three baths, five eggs and one very small class. Where would you start?"};
    if ((p->warm & EVERY_CLASS) == EVERY_CLASS)
        card.question = "Up, Fetch and Mind the Curtains. What would YOU teach a very small dragon?";
    return card;
}
static StoryCard byTheSmile(const Save *p) {
    (void)p;
    return (StoryCard){SMILE_PLATE, Q_WARM, "By the smile, there and back",
                       "I read them Joss's letter, and then I read it again. Then we all looked at nine little lamps, a long way off. They'd thought we'd all gone.",
                       "Can somebody have two homes?"};
}
static StoryCard moreToItThanThat(const Save *p) {
    StoryCard card = {KINDS_PLATE, Q_KINDS, "More to it than that",
                      "Ivi had six pages that only said DRAGON. They're not all the same. You find that out if you sit down, keep quiet, and wait to see what they do.",
                      "Who do you know who's one of a kind?"};
    if ((p->kinds & EVERY_NOTE) == EVERY_NOTE)
        card.question = "Bun, scarf, hedgehog, rake, towel, knot. Who did each one belong to?";
    return card;
}
static StoryCard nobodyKeptStill(const Save *p) {
    (void)p;
    return (StoryCard){STILL_PLATE, Q_KINDS, "Nobody kept still",
                       "Six dragons in a row on Hop Hill, and all they had to do was keep still. Rusty sneezed. Ivi says it's the best page in the book.",
                       "Is a picture better when it goes a bit wrong?"};
}
static StoryCard allTheWayRound(const Save *p) {
    StoryCard card = {ROUND_PLATE, Q_WINDS, "All the way round",
                      "On top of the cloud there's a road made of nothing at all. The post dragons used to fly it every morning, with the weather in a bag.",
                      "Which way would you go first?"};
    if ((p->winds & EVERY_LABEL) == EVERY_LABEL)
        card.question = "Geese, a picnic, a weathercock and a very small cloud. Who had which label?";
    return card;
}
static StoryCard everythingInItsPlace(const Save *p) {
    (void)p;
    return (StoryCard){DRAWER_PLATE, Q_WINDS, "Everything in its place",
                       "There's a cupboard in the fifth cloud along, with all the weather folded up in it. Except the fog. You can't fold fog.",
                       "What weather would you have tomorrow?"};
}
static StoryCard aBitOfAMood(const Save *p) {
    return (StoryCard){PEAK_PLATE, Q_PEAK, "A storm with a name",
                       "It stood on the peak for six days, and it grew. The old riders called it Dudgeon. Nobody had gone up to meet it in three hundred years.",
                       muttersDone(p) == MUTTERS ? "Which of the five would you least like to meet again?" : "What would you bring indoors first?"};
}
static StoryCard oneElephant(const Save *p) {
    return (StoryCard){COUNT_PLATE, Q_PEAK, "From the flash to the thunder",
                       p->peak & BOOM_KINDLY ? "Five. Then three. Then one. The middle of the storm went over your head, and it was open, and there was the sky."
                                             : "It closed, and it opened, and your dragon still had one breath left. It was enough.",
                       "Next time there's thunder, count. How far away is it?"};
}
static StoryCard aRedBow(const Save *p) {
    return (StoryCard){KITE_PLATE, Q_CROSS, "The other end of the string",
                       "The kite had its tail round a mouse. The mouse had both arms round the tail. There was just room on your collar.",
                       p->loft & BY_THE_LEE ? "Who taught the dragon the sheltered way?" : "How high do you think Wobble got?"};
}
static StoryCard threeStops(const Save *p) {
    return (StoryCard){REED_PLATE, Q_CROSS, "High, low, middle",
                       "Every house has a door. Furl's house had three notes too, so the riders could find their way home even in fog.",
                       p->loft & REED_SECRET ? "Where does the thread go when nobody's looking?" : "What would your house sound like?"};
}
static StoryCard theBlueSlates(const Save *p) {
    return (StoryCard){SLATE_PLATE, Q_ROOST, "A pawprint in the roof",
                       "Two tiles from a windmill. A little of the fire from the first morning at Warm Rock. Six beds, and enough room for the wings.",
                       p->peak & BOOM_KINDLY ? "What did the storm leave behind?" : "What became of the other tiles?"};
}
static StoryCard aTideMark(const Save *p) {
    return (StoryCard){FERRY_GLASS_PLATE, Q_NIGHT, "A tide mark",
                       "Joss sent a ticket to Parcel. At the landing we found river mud on the inside of a light that hung high over the ferry.",
                       mailCount(p) > 1 ? "Where else did these lamps go?" : "How high could a river come?"};
}
static StoryCard theLastLine(const Save *p) {
    return (StoryCard){SIGNED_PLATE, Q_NIGHT, "In the morning",
                       p->night & MAIL_FOUND ? "The riders walked the last mile with their lamps held low. In the log, three hundred years below the last line, you wrote 'They found us.'"
                                            : "The riders walked the last mile with their lamps held low. In the log, three hundred years below the last line, you wrote 'We found them.'",
                       "Who was the last person you walked home?"};
}
static StoryCard theOnlyKey(const Save *p) {
    return (StoryCard){ONLY_KEY_PLATE, Q_CASE, "Washing ink",
                       "There was a sun on the key. Dace said she'd gone into the river with it in her pocket. The paper was dry and we could count every ray.",
                       p->riverCase & CASE_ROUTE ? "Why would Dace tell us that?" : "Where did those wet footprints go?"};
}
static StoryCard theLittleRiver(const Save *p) {
    return (StoryCard){LITTLE_RIVER_PLATE, Q_CASE, "On both bridges",
                       p->riverCase & CASE_CART ?
                         "We put Tor's little river on wheels. Every morning it comes to his window. People along the lane listen for the squeak." :
                         "We put the river under Tor's window. He points out the little people who stop to look. We stop too.",
                       "Which part of Avarra would you put in a box for a friend?"};
}
static StoryCard noDeliveries(const Save *p) {
    return (StoryCard){KEY_PLATE, Q_ROOST, "A key by every bed",
                       "Parcel knows how long it takes a letter to go round the world. Tonight he found out how long a story takes.",
                       roostStays(p) == ROOST_STAYS ? "Which of the six snores the most?" : "Who else needs a night off?"};
}
static StoryCard brassStar(const Save *p) {
    return (StoryCard){STAR_BOW_PLATE, Q_MINUTE, "Five to midnight",
        "We set the little hands to the time in the square. A drawer slid out. Whoever lived here before me had put a winding key away for the day it might be wanted.",
        p->minuteCase & LINK_BUTTONS ? "Who handed in a coat without any buttons?" : "What did the furnace take instead?"};
}
static StoryCard isel(const Save *p) {
    return (StoryCard){PORTER_PLATE, Q_MINUTE, "Five minutes",
        p->minuteCase & SIGN_BY_NAME ?
            "Isel, night porter. The name is over the door now. I think of her waiting in the cold with her little boy. At least one of them had a coat that did up." :
            "We put a plaque up to the whole shift. Edda, Pella and Isel stood the last watch of the year. Somebody took them three cups of tea.",
        "How long is five minutes when you're waiting for somebody?"};
}
static StoryCard firstCrossing(const Save *p) {
    return (StoryCard){YARD_PLATE, Q_TRIALS, "Velvet antlers",
        p->trials & BOUT_MARK ?
            "The Stag wore velvet all over, even on his antlers. He said he was quite safe to practise on. I still got out of the way." :
            "When I stood on the moon, Dot could walk across the bridge. When she stood on the other moon I could walk across too.",
        "Why would the wardens practise getting home?"};
}
static StoryCard bothEnds(const Save *p) {
    (void)p;
    return (StoryCard){TWO_HANDLES_PLATE, Q_TRIALS, "Two handles",
        "Each time two wardens come home together, they ring the bell. I asked Dot what happens if only one comes back. She said everybody goes out.",
        "Who would you go looking for?"};
}
static StoryCard aLooseEnd(const Save *p) {
    return (StoryCard){BRAID_PLATE, Q_POCKETS, "Never two ends",
        loopDye(p->braid)==1 ?
            "I found the end of a mitten. Bobbin found the end of a tail. By the time we had them woven together they had no ends at all." :
            "We made a loop that would find things. Bobbin said the thread knew it was a loop because it could find its own tail.",
        "What would you send your loop to find?"};
}
static StoryCard aSmallShoe(const Save *p) {
    return (StoryCard){POCKETS_PLATE, Q_POCKETS, "Just the one",
        p->braid & FOX_STAR ?
            "A clockwork fox gave me a star for finding him. I sewed it to the front of his pocket, where he can see it whenever he likes." :
            "Pockets brought back a shoe that Bobbin lost when she was six. She said she'd given up looking for it. Pockets hadn't.",
        "What else might he have in his pocket?"};
}
static StoryCard theLongPipe(const Save *p) {
    (void)p;
    return (StoryCard){PIPE_PLATE, Q_THIRD, "Down sixteen",
        "We found Maud at the bottom of the lift by her voice. She could hear every word we said up above her. Including the bit about the spare slice.",
        "What would you send down first?"};
}
static StoryCard upOnHisShoulders(const Save *p) {
    return (StoryCard){NOTCH_PLATE, Q_THIRD, "The tallest mark",
        p->thirdCup & OLD_ABOVE ?
            "We hung the door up sideways. No hook for our coats was ever high enough for Bess. She told us about the last birthday with her dad." :
            "Bess let us write our names on her door. The top line was out of reach. It was the last time her dad had carried her on his shoulders.",
        "Who was there the last time you grew?"};
}
static StoryCard aHouseOfAir(const Save *p) {
    return (StoryCard){HELMET_PLATE, Q_CURTAIN, "A house of air",
        p->curtain & PROMPT_CARD ?
            "I found a page of stage directions on the balcony. Even after all that time the little arrows were still pointing down." :
            "I came down on a string. I could see all the way up to the underside of a boat. The noise was coming from the theater.",
        "How do the oars look from below?"};
}
static StoryCard threeHands(const Save *p) {
    (void)p;
    return (StoryCard){THREE_HANDS_PLATE, Q_SCHOOL, "Three pairs of hands",
                       "Joss had cold fingers. Tuck's smelled of washing up. Cress made me take "
                       "off my gloves so we could see what the roots were doing.",
                       "Can you feel something grow?"};
}
static StoryCard twoThousand(const Save *p) {
    return (StoryCard){CUTTINGS_PLATE, Q_SCHOOL, "The first one up",
                       p->school & SHELL_WINS
                           ? "Whorl took the first watch. He kept so still that one of the new "
                             "willows tried to take root in his shell."
                           : "I shut my eyes. The wheel was turning, but underneath that noise I "
                             "could hear two thousand tiny roots going down into the bank.",
                       "How big a sound does one root make?"};
}
static StoryCard oneChairBackwards(const Save *p) {
    return (StoryCard){LAST_SEAT_PLATE, Q_CURTAIN, "The last seat",
        p->curtain & TOOK_SEAT ?
            "I sat with my back to the stage. I was the only person who could see everybody laugh." :
            "We left a seat for the one who counts everybody out. When the lights came up, there was a feather on it.",
        "Who waits by the door for you?"};
}
StoryCard storyCard(const Save *p, int row) {
    return readCard(p, witnessed(p), row);
}

// New prints append to the sheet. In the book put the fifteen village and
// road stories after first light and the linked traveler's second dawn.
static int atLeaf(int i) {
    if (!i || i >= LATER_RETURNS)
        return i;
    if (i == 1)
        return AGAIN_PLATE;
    if (i < 2 + EARLY_RETURNS)
        return FIRST_RETURN + i - 2;
    int old = i - EARLY_RETURNS - 1;
    return old < AGAIN_PLATE ? old : old + 1;
}
static bool onPage(Prints pages, int plate) {
    return pages.w[plate / 64] >> plate % 64 & 1;
}
static int part(int plate) {
    if (plate >= LATER_RETURNS)
        return plate < LATER_RETURNS + Q_ASHBANK - Q_HAMMER ? 6 :
               plate < LATER_RETURNS + Q_WHEEL - Q_HAMMER ? 7 : 8;
    if (plate == SUNRISE || plate == AGAIN_PLATE || plate >= FIRST_RETURN)
        return 0;
    if (plate >= FROST_PLATE && plate <= COPPER_PLATE)
        return 9;
    return plate < SKY_PRINT ? 1 : plate < FROST_PLATE ? 2 : plate < GAP_PLATE ? 3 :
           plate < KINDS_PLATE ? 4 : 5;
}
const char *storyPart(int plate) {
    static const char *const names[] = {"First light", "Old roads", "The March", "The crown",
                                        "The sky", "Dragon roads", "Far shore", "The ash", "Living roads", "Byways"};
    return names[part(plate)];
}
bool severalParts(Prints pages) {
    for (int i = 1; i < PLATES; i++)
        if (onPage(pages, i) && part(i))
            return true;
    return false;
}
static int nextPart(Prints pages, int row) {
    int current = -1;
    for (int i = 0, n = 0; i < PLATES; i++) {
        int plate = atLeaf(i);
        if (!onPage(pages, plate))
            continue;
        if (n == row)
            current = part(plate);
        else if (current >= 0 && current != part(plate))
            return n;
        n++;
    }
    return 0;
}

StoryCard readCard(const Save *p, Prints pages, int row) {
    static StoryCard (*const compose[])(const Save *) = {
        sunrise, chimes,      towpath, millRecord, pupils,     band,       flight,    doors,
        post,    meal,        letter,  coast,      shellHouse, shepherd,   lastWatch, almanac,
        cradle,  heronMemory, sixFeet, whiteStag,  nurserySky, secondKnock,
        nightRoad, bellInWater, nobodyTrod, riverKeeper, deepSleeper, holdStill, crossHedges, oneWord, bootsOnTheStep, bigCopper,
        warmWalls, whatTheCupHeard, stillDigging, townOfWhispers, theLowSong, afraidOfTheDark, theSeaGivesBack, theSmallChair, niceToLookAt, oneLitWindow, theSameCough, behindTheCurtain, fiveChairs, heGotUp, sharedDawn, returnedHours, untiedRope, sameRoad, gapInTheStars, readyOrNot, notAHouse, fiveLegs, middleHighLow, inCaseSomebodyCame, whoStandsBehindWhom, tryingNotToLaugh, startingWithTheWashingUp, veryGoodLantern, kitesBoatsTrainsAndCake, theOneWhoWentFirst, readyOrNotHereICome, theOnesThatAreUs, slightlyLate, somebodyLitTheirs, warmAsToast, byTheSmile, moreToItThanThat, nobodyKeptStill, allTheWayRound, everythingInItsPlace, aBitOfAMood, oneElephant, aRedBow, threeStops, theBlueSlates, noDeliveries, aTideMark, theLastLine, theOnlyKey, theLittleRiver, brassStar, isel, firstCrossing, bothEnds, aLooseEnd, aSmallShoe, theLongPipe, upOnHisShoulders, aHouseOfAir, oneChairBackwards, threeHands, twoThousand};
    _Static_assert(COUNT(compose) == FIRST_RETURN, "One story per illustration");
    for (int i = 0; i < PLATES; ++i) {
        int plate = atLeaf(i);
        if (onPage(pages, plate) && row-- == 0)
            return plate < FIRST_RETURN ? compose[plate](p) : homeward(p, plate);
    }
    return sunrise(p);
}

void turnStory(Game *g, unsigned h) {
    if (g->storyNotes) {
        if (h & (START | SELECT))
            g->storyNotes = false;
        else {
            if (h & (A | B)) {
                g->storyNotes = false;
                g->sound = RUSTLE;
            }
            return;
        }
    }
    if (h & (B | START | SELECT)) {
        g->row = g->oldRow;
        g->page = h & (START | SELECT) ? PLAY : PAUSE;
    } else if (h == Y) {
        Prints pages = witnessed(&g->p);
        if (severalParts(pages)) {
            g->row = nextPart(pages, g->row);
            g->sound = RUSTLE;
        }
    } else if (h == X && (g->p.table & RANG_HOME)) {
        g->endingFrom = g->row + 1;
        g->page = FINALE;
        g->row = 0;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT | L | R | UP | DOWN)) {
        int n = recapCount(&g->p);
        g->row = (g->row + n + (h & (L | LEFT | UP) ? -1 : 1)) % n;
        if (n > 1)
            g->sound = RUSTLE;
    } else if (h & A) {
        int quest = storyCard(&g->p, g->row).quest;
        if (quest < 0) {
            g->storyNotes = true;
            g->sound = RUSTLE;
            return;
        }
        g->row = quest;
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->hint = g->notice = 0;
        g->sound = RUSTLE;
    }
}
