#include "conversations.h"
#include "table.h"

// These are saved as bits, so the order is for good. New people go on the end,
// and there are nine bits left. The second line is for when the hours went
// home. Without one, the first will do for either ending.
static const struct {
    int site;
    const char *line, *returned;
} news[NEWS_FOLK] = {
    // Brindlewick
    {KEEPER, "She's rung every morning since you did it! Nobody pulls the rope. I say, 'After you.' She says, 'Bong.'", NULL},
    {SMITH, "I'm making a hinge for every door in King's Rest. They've been shut for three hundred years. You should HEAR the squeak.", NULL},
    {TRADER, "I sold a sundial this morning! Somebody asked me if it was ticking. I've put the price up, and then I felt bad, and put it back.",
     "I sold forty blankets to King's Rest at half price. It's the worst trade I've ever done. I'm going back with more on Friday."},
    {INNKEEPER, "Somebody asked for a room with a VIEW. We've never had one of those before. I had to go and look out of all the windows.", NULL},
    {SHEPHERD, "Two lambs, this morning. Born in the light! They think it's always been like that. I haven't told them.", NULL},
    {PIP, "I've got a shadow, and it's TALLER than me! Only at breakfast. By lunch it's shorter, and I win.", NULL},
    {SAGE, "Children keep asking what the long night was like. I say, 'Dark.' Then I tell them about you. That bit takes longer.", NULL},
    {GUARD, "I've stood the night watch down to one lamp and a flask. The recruits asked what they should guard now. I said, 'The flask.'", NULL},
    {HEALER, "I've had nine people in with sunburned noses. Nine! I had to look it up. The book says 'hat'.", NULL},
    {STRANGER, "I've stopped looking over my shoulder. It took a week. There's a very nice view back there, now that I'm not checking it.", NULL},
    {HOBB, "I drove to King's Rest and back, and nobody stopped me at a single gate. I stopped at them all anyway. It's manners.", NULL},
    {IRIS_WAIN, "I've got a round to King's Rest and back now. Every second Tuesday. Penny rides up front, and tells the lamps they can go out.", NULL},
    {EDA, "Everybody wants their windows BIGGER. I've cut eleven this week. One man only wanted a hole. He says he likes the breeze.", NULL},
    {JORY, "Four more families have come home to Osier. We hung the washing out right across the street. You've never seen anything so pretty.", NULL},
    {BESS, "I've made a lamp for the DAYTIME. It doesn't do anything. It just looks nice with the sun behind it. I've sold six.", NULL},
    {KIT, "You can see the bottom of the pools now! I've carried salt over them for years. There's a whole TOWN of crabs down there.", NULL},
    {AMA, "The apples are coming in red on the sunny side. Rowan only eats that half. He turns them round with his nose.", NULL},
    {ORLA, "I take my lunch out on the wheel now, and go round with it. You get a bit of sun, a bit of shade and a bit of a splash.", NULL},
    {NIM, "I went upstairs! Only to count the clouds. I got to forty and one of them had turned into two. Nobody warned me about that.", NULL},
    {YARA, "I'm teaching bakers to climb, two at a time. They bring their own lunch. It's the best rope team I've ever had.",
     "The pass is so bright that I've had to knit us all eye shades. Rime wears hers on top of her head. She says it's a look."},
    {WICK, "Somebody asked me to turn a lamp OFF. In the wood! So they could see the stars. I've been smiling about it for days.", NULL},
    {RIME, "I flew the morning post in actual morning. I had to squint. I looked magnificent, but I had to squint.", NULL},
    // Further round
    {TANSY, "The pipe rang nine times yesterday, and it was only people saying good morning. I've had to put in a second pipe for hellos.", NULL},
    {JOSS, "I wrote to my dad at last. Nine pages, and most of it's boats. He wrote back! One line. 'Come for supper. Bring the boats.'", NULL},
    {BROCK, "I've added a page to the log. It's called 'Nothing happened'. I've filled in twelve lines, and enjoyed every one.", NULL},
    {DOT, "I've got a DAY badge now, as well as my night one. I made it out of a bottle top. Brock says they both count.", NULL},
    {SEDGE, "The water's green! I always thought it was black. I've been rowing about on it for years, and it was GREEN the whole time.", NULL},
    {POLLARD, "I've started doing a breakfast. Nobody ever knew when to have one before. There's a line of boats right back to the steps.", NULL},
    {THISTLE, "The hedges have come out in flowers. All of them, overnight. I went round and told each one that it's done very well. It took till lunch.", NULL},
    {HETTIE, "People come just to look at the falls with the sun on them. I've put out a second bench. One man cried. I gave him a bun.", NULL},
    {BRAM, "Bettany sent me her oldest sourdough. It's older than the inn! It's called Maurice. I've got to feed it twice a day, and talk to it.", NULL},
    {FIG, "I've written one about you. It's quite fast. I left your name out, so that anybody can be in it. I hum the bit where you ring the bell.", NULL},
    {ONDRA, "The forge hasn't gone out once. I've nothing to be cross with. I've started making spoons, just to have something to hit gently.", NULL},
    {NUB, "I went OUTSIDE. It goes all the way UP! I held on to Ondra, in case. Then I let go with one hand.", NULL},
    {SHALE, "It hums now, when it turns over. Two notes. I've written them down, and Fig knew the third one.", NULL},
    {NOD, "Somebody knocked, and they weren't lost. They'd just come to say hello. We didn't know what you do next. We gave them a sock.", NULL},
    {TUCK, "We had a letter from the palace. It says 'sorry' eleven times. The newts have eaten two of them. Two sorries, I mean.", NULL},
    {EIDER, "I sing it awake now, some mornings. Only a little bit awake. It opens one valley, has a look, and goes back to sleep.", NULL},
    {MARRAM, "I put a bit of every color in one window, and the sun came in and spilled all over the floor. I've been standing in it.", NULL},
    {BOOM, "I shout GOOD MORNING at King's Rest and they shout it BACK! All of them! At ONCE! My hat came off! It was MARVELOUS!", NULL},
    {POSY, "I've got a new job! I go round in the morning and turn all the lamps OFF. People give me toast. It's the best job there is.",
     "I made a snowman. A REAL one, with REAL snow! He's looking at the palace. I've told him nobody's in it, except Quill."},
    {BETTANY, "People come in the shop just to stand in the patch of sun by the door. I've put a bun there, so it's got something to do.", NULL},
    {QUILL, "I went to Hushwater, and I said sorry out loud. They gave me tea in a very quiet cup. I cried in it. They said that was fine.", NULL},
    {RIVER_WARDEN, "I came UP. Just to my shoulders. A boy in a boat said, 'Good morning, island.' I've decided to be one, on Wednesdays.", NULL},
    {THORN_THRONE, "I have a subject! It's a robin. I said it could go. It has come back every day since, all by itself. That's the good sort.", NULL},
    // Behind the doors
    {DILLY, "I've made a sweet that tastes of morning! It's mostly orange. You've got to eat it with your eyes shut, and then open them.", NULL},
    {TOR_SITE, "The sun comes right across my bed at ten past nine. I drew round it. Then it MOVED! I've drawn round it eleven times now.", NULL},
    {TIBB, "They've found the sunny patch. All of them. It goes round the room all day, and so do they. I just follow with the baskets.", NULL},
    {MABEL, "Somebody handed in a shadow. Well, that's what they said it was. It'd gone by lunch, but I'd already written the label.", NULL},
    {COBB, "The sun's four minutes slow. I've checked it against everything. I don't like to say anything. It's only just got back.", NULL},
    {JUNIPER, "Sunshine pie! It's an empty pie with a window in the lid. You put it on the sill till noon. It's warm all the way through.", NULL},
    {HOLLIS, "I got lost in BROAD DAYLIGHT. I'm so proud. Before, it was only ever because I couldn't see. Now it's real talent.", NULL},
    {PERRIN, "I played the sun up this morning. It came up anyway, but I like to think it came up better. A cow stood up.", NULL},
    {NETTLE, "They hung all the nets out to dry in the sun, and somebody thought it was a carnival. So now it's a carnival. Thursday.", NULL},
    {BRIM, "I've got a cold soup now, for hot days. We've never had a hot day before! I had to go and stand in one, to see what it needed.", NULL},
    {WINKLE, "Gerald's put in for a south-facing one. He wants to sit in the doorway with his lid off. HIM! I've had to sit down.", NULL},
    {EBB, "The tide left something. It's a chair! A little one. She got on it before I'd even put it down. I've got a spare throne now.", NULL},
    {MADDER, "I cut a hole in the ceiling. My floor. You know what I mean. The sun comes UP through it, and the buns rise to have a look.", NULL},
    {HARK, "I've got a new one in. It's your bell! It came in at dawn, very pleased with itself. I can't find where it's from. It's from everywhere.", NULL},
    {TWILL, "I'm making a rope with no job. It's just long. I thought I'd leave it in the sun, and see what it wants to be.", NULL},
    {POP, "I stood a slice in the window at noon. It went GOLD. No lever! No ting! I said 'ting' myself. I'm not sure how I feel.", NULL},
    {PURL, "The chimneys don't need hats in the sun. So I'm doing parasols. They're very small. The big one by the forge has asked for lace.", NULL},
    {SUDS, "Do you know what they do in the sunshine? They go every color there IS. I've been doing this all my life and I never knew.", NULL},
    {NIBBLE, "(very quietly) Somebody laughed in here on Monday. Right out loud. Nothing broke. We've put it on the menu.", NULL},
    {LULL, "We carried them all up to see the sun. All three newts, on a tray. Old Moss opened BOTH eyes. He's never done both.", NULL},
    {MUMBLE, "They've started a new chapter by themselves. The moon meets somebody on her walk, coming the other way. It's very bright. Shh.", NULL},
    {DAB, "I painted the REAL one. It took all day, because it kept moving. It's not blue at all! I've left the old one up, though. I like it.", NULL},
    {RATCHET, "Somebody brought in a toy bird that wouldn't sing. There was nothing wrong with it. I put it on the sill, and off it went.", NULL},
    {FUDGE, "People sit out on the steps with it now, in the sun. It goes all over their chins. I've never seen so many happy chins.",
     "I've put the chocolate in the snow, on a stick. You LICK it. There's a line all the way round the square. In their coats!"},
    // Out and about
    {IZZY_BARR, "Sunny! I said it'd be sunny. I've said it every day for eleven years. She laid an egg about it. I'm having it framed.", NULL},
    {FATHOM, "I can see them now, with the sun on the water. All of them, just below my float, looking at it. They've been laughing for forty years.", NULL},
    {BURDOCK, "The marrows are turning round to face the sun. I came out this morning and they'd all got their backs to me. I felt quite left out.", NULL},
    {VELVET_MOLE, "I'm told there's a great deal of daylight up there. It sounds very bright. I've taken one small jar of it, for the collection.", NULL},
    {POCKET, "I can see for MILES now! I saw a goat. I saw another goat. Ma says that isn't what lookouts are for, but she came to look at the goat.", NULL},
    {MA_STAND, "It dries in an HOUR, pet. I hang out one end, and the other end's done. I've washed everything twice. I've washed Pocket.", NULL}};
_Static_assert(NEWS_LAST <= 32 * NEWS_WORDS, "room for everybody");

static bool heard(const Save *p, int bit) {
    return p->news[bit / 32] >> (bit % 32) & 1;
}
static void hear(Save *p, int bit) {
    p->news[bit / 32] |= 1u << (bit % 32);
}
static int whoIs(int site) {
    static short known[SITES]; // Two more than the answer
    if ((unsigned)site >= SITES)
        return -1;
    if (!known[site]) {
        known[site] = 1;
        for (int i = 0; i < NEWS_FOLK; i++)
            if (news[i].site == site)
                known[site] = i + 2;
    }
    return known[site] - 2;
}
static bool firstNews(const Save *p, int site) {
    int i = journeyDone(p) ? whoIs(site) : -1;
    return i >= 0 && !heard(p, i);
}
bool hasNews(const Save *p, int site) { // Theirs, and then what they think of the sky
    return firstNews(p, site) || hasSky(p, whoIs(site));
}
bool newsFrom(const Save *p, int site) {
    int i = whoIs(site);
    return i >= 0 && heard(p, i);
}
const char *newsLine(const Save *p, int i) {
    return news[i].returned && !(p->table & SHARED_DAWN) ? news[i].returned : news[i].line;
}
int newsSite(int i) {
    return news[i].site;
}
int newsHeard(const Save *p) {
    int n = 0;
    for (int i = 0; i < NEWS_FOLK; i++)
        n += heard(p, i);
    return n;
}
// Where they are, if they're anywhere yet. Some have to be hired, or found,
// or made friends with, and one of them might be at your house.
bool isAbout(const Save *p, int site) {
    switch (site) {
    case HOBB:
    case IRIS_WAIN:
        return p->amber & AMBER_RETURN;
    case THORN_THRONE:
        return p->court & SENT_WORD;
    case POCKET:
    case MA_STAND:
        return gullySettled(p);
    case BRAM:
        return mended(p, MEND_KITCHEN);
    case FIG:
        return mended(p, MEND_HEARTH);
    case VELVET_MOLE:
        return p->flags & DEED;
    case JUNIPER:
    case HOLLIS:
    case PERRIN:
        return !livesWithYou(p) || partnerOf(p) != site - JUNIPER;
    default:
        return true;
    }
}
static int nextTelling(const Save *p, bool sky) {
    int best = -1;
    float nearest = 0;
    for (int i = 0; journeyDone(p) && i < NEWS_FOLK; i++) {
        const Site *s = sites + news[i].site;
        if ((sky ? !hasSky(p, i) : heard(p, i)) || !isAbout(p, news[i].site) || (s->area != p->area && !beenTo(p, farStopOf(s->area))))
            continue;
        // Here first, then through a door, then somewhere else altogether
        float far = s->area == p->area                              ? dist(s->x - p->x, s->z - p->z)
                    : farStopOf(s->area) == farStopOf(p->area) ? 3000 + i
                                                                    : 6000 + i;
        if (best < 0 || far < nearest)
            best = i, nearest = far;
    }
    return best;
}
int nextNews(const Save *p) {
    return nextTelling(p, false);
}
int nextSky(const Save *p) {
    return nextTelling(p, true);
}
// Said once, before anything else they had to say. It changes nothing, so
// whatever they usually do is still there on the next press.
const char *tellNews(Game *g, int site) {
    Save *p = &g->p;
    if ((site == GARDEN_MATE || site == INDOOR_MATE || site == WALK_MATE) && partnerOf(p) >= 0)
        site = JUNIPER + partnerOf(p);
    else if (!isAbout(p, site))
        return NULL;
    if (!hasNews(p, site) || (*speakerName(site) && !metBefore(p, site))) // Hello comes first
        return NULL;
    if (!firstNews(p, site))
        return tellSky(g, whoIs(site));
    hear(p, whoIs(site));
    gainExperience(p, 2);
    g->save = 1;
    g->sound = GUEST_CALL;
    int n = newsHeard(p);
    if (n == ENOUGH_NEWS || n == NEWS_FOLK) {
        giveCoins(g, 60);
        g->sound = CHIME;
    }
    return newsLine(p, whoIs(site));
}

// The chairs. Nobody arranged it. The first is the one from the last meeting.
static const struct {
    float face;
    const char *first;
} chairs[CHAIRS] = {
    {GREEN_CHAIR_ANGLE - PI, "You sit in the sixth chair. The coat's warm from the sun. There's a bun in front of you already. It's nice, being whoever comes next."},
    {0, "An apple crate, with a saddle blanket on it. FOR WHOEVER'S NEXT, says the card. You sit down. It smells of hay, and you can see for miles."},
    {0, "FOR WHOEVER'S NEXT. Orla made it out of a mill wheel. You sit down, and it turns round very slowly, so that you don't miss anything."},
    {0, "Half a small boat, standing on its end, with a cushion in it. FOR WHOEVER'S NEXT. You sit down. It's like being a very comfortable snail."},
    {0, "FOR WHOEVER'S NEXT. It's a sledge with a back on. Yara has knitted the seat, and the arms. You sit down. You're warm right to your socks."},
    {0, "A tree stump, with two branches left on for arms. FOR WHOEVER'S NEXT. You sit down. A leaf lands on you. It seems to be a hello."},
    {0, "A soup barrel, cut down and stuffed with straw. There's an owl on the back, in chalk. FOR WHOEVER'S NEXT. It isn't a throne. It nearly is."},
    {0, "A ferry seat, with the oars still on. FOR WHOEVER'S NEXT. You sit down, and row a bit without meaning to. You don't get anywhere. You don't mind."},
    {0, "An iron chair, and it's WARM. There's a hot brick under the seat. FOR WHOEVER'S NEXT. You sit down and say 'oooh'. Everybody does."},
    {0, "It's all cushions. There might be a chair in there somewhere. (for whoever's next) You sit down, and go on sitting down for quite a long time."},
    {0, "Driftwood, with green glass in the back. FOR WHOEVER'S NEXT. The sun comes through, and puts a small green window on your knees."},
    {0, "Posy painted it yellow. It's much smaller than the throne, and a lot more comfy. FOR WHOEVER'S NEXT. Somebody has left you a pear."}};

bool chairTried(const Save *p, int k) {
    return heard(p, CHAIR_BIT + k);
}
int chairsTried(const Save *p) {
    int n = 0;
    for (int k = 0; k < CHAIRS; k++)
        n += chairTried(p, k);
    return n;
}
bool chairOut(const Save *p, int k) {
    return (unsigned)k < CHAIRS && journeyDone(p);
}
float chairFace(int k) {
    return chairs[k].face;
}
Point chairPlace(int k) {
    if (!k) // Round the green table with the others
        return (Point){GREEN_TABLE_X + 1.78f * sinf(GREEN_CHAIR_ANGLE), GREEN_TABLE_Z + 1.78f * cosf(GREEN_CHAIR_ANGLE)};
    return (Point){sites[VISITOR_CHAIR + k].x, sites[VISITOR_CHAIR + k].z};
}
int chairAt(const Save *p, int area, float x, float z, float r) {
    for (int k = 1; k < CHAIRS; k++) // The table takes care of the first
        if (sites[VISITOR_CHAIR + k].area == area && chairOut(p, k) && dist(x - chairPlace(k).x, z - chairPlace(k).z) < r + .36f)
            return k;
    return -1;
}
int chairSat(const Game *g) {
    int k = g->dialog - VISITOR_CHAIR;
    return g->page == TALK && k >= 0 && k < CHAIRS ? k : -1;
}
int nextChair(const Save *p) {
    int far = -1;
    for (int k = 0; journeyDone(p) && k < CHAIRS; k++) {
        int area = sites[VISITOR_CHAIR + k].area;
        if (chairTried(p, k))
            continue;
        if (area == p->area && (area != FIELD || dist(p->x - chairPlace(k).x, p->z - chairPlace(k).z) < 200))
            return k;
        if (far < 0 && beenTo(p, farStopOf(area)))
            far = k;
    }
    return far;
}
// The first inscription is permanent. On a return, listen to this
// particular street. These are observations, never another daily reward.
static const char *streetSounds(const Save *p, int k) {
    static const char *const daylight[CHAIRS] = {
        "Three buns and six cups on the green. Bettany knows just how many times a bun will break. Health, stamina and mana restored.",
        "The apple crate smells of hay. From the white mill, a long, soft snore. Best ask Barley. Health, stamina and mana restored.",
        "Round you go. A waterfall, a mill, a washing line. How can there be so many odd socks? Health, stamina and mana restored.",
        "Two bowls on a sign. You can smell Brim's chowder all the way down to the boats. Health, stamina and mana restored.",
        "The sledge has a note from Yara. 'Mind the hole in the ice. Unless you've brought a rod.' Health, stamina and mana restored.",
        "Somewhere in the branches a bell rings. Three more answer. Twill must be testing the ropes. Health, stamina and mana restored.",
        "A drop of soup plops off the ladle. The chalk owl on the barrel looks briefly disappointed. Health, stamina and mana restored.",
        "Tar, rope and fresh shavings. Someone's mended the little ferry seat with a very big nail. Health, stamina and mana restored.",
        "A tap of iron. A second tap. The third one is you, tapping your boots on the brick. Health, stamina and mana restored.",
        "A ripple on the little lake. They say the fish here can hear a pin drop. Try a quiet cast. Health, stamina and mana restored.",
        "A bright spot jumps from the green glass to your hand. Out past the fishing spot, a ripple. Health, stamina and mana restored.",
        "A small warm thumbprint of chocolate on the yellow paint. You can smell Fudge's shop from here. Health, stamina and mana restored."};
    static const char *const evening[CHAIRS] = {
        "You sit down for a bit. Nobody wants anything. It's lovely. Health, stamina and mana restored.",
        "Apple pips knock about in a corner of the crate. Like a very small set of hooves. Health, stamina and mana restored.",
        "Close your eyes. Follow the sound of the water. You know just when the wheel will come round. Health, stamina and mana restored.",
        "A rope taps against the mast of a boat. You tap back. The two of you keep very good time. Health, stamina and mana restored.",
        "You count your toes through the knitting. Warm, all ten. The tiny sledge has earned its rest. Health, stamina and mana restored.",
        "A branch settles against the stump. The whole town creaks a little, the way a house does. Health, stamina and mana restored.",
        "The owl on the barrel is on duty. For once in your life you can shut both eyes. Health, stamina and mana restored.",
        "Water laps under the boards. The ferry seat sways. For a moment you could swear you were moving. Health, stamina and mana restored.",
        "The iron chair is warm long after the working day. You find a little boot print in the ash. Health, stamina and mana restored.",
        "A soft snore from somewhere under a cushion. You move over, just in case. Health, stamina and mana restored.",
        "The green glass has gone dark. You can hear pebbles rolling out and back with the water. Health, stamina and mana restored.",
        "Posy's yellow chair has a little moon on it. Someone's taken one bite out of the pear. Health, stamina and mana restored."};
    Weather w = weatherAt(p);
    if (k == 1 && (p->parlors & MOUSE_WOKEN))
        return "The sack goes up. The sack comes down. Nobody in it snores. Health, stamina and mana restored.";
    if (k == 2 && (p->parlors & SOCKS_PAIRED))
        return "The wheel turns you past Tumble's washing. Three pairs and not a single spare. Health, stamina and mana restored.";
    if (k == 4 && w.snow > .25f)
        return "You shake the snow off the seat. A little more falls on your nose. Yara hasn't knitted a cover for that. Health, stamina and mana restored.";
    if (k == 10 && w.fog > .25f)
        return "The sea has vanished. Your ears say it's still there. The green glass is wet with mist. Health, stamina and mana restored.";
    if (w.rain > .25f) {
        switch (k) {
        case 0: return "Drops ring in six cups on the green. One plays a rather flat note. Health, stamina and mana restored.";
        case 1: return "Rain drums on the apples. You tuck the blanket under your chin. It smells of wet pony. Health, stamina and mana restored.";
        case 2: return "The river's in a hurry. The wheel gives you a slow turn all the same. Health, stamina and mana restored.";
        case 3: return "Snug in your half of a boat, you listen to the rain on the hull. Health, stamina and mana restored.";
        case 5: return "The leaves make a fine roof. One fat drop finds the gap, and then your ear. Health, stamina and mana restored.";
        case 11: return "Rain on the yellow paint. All those years they waited for the sound. You sit and listen. Health, stamina and mana restored.";
        }
    }
    return w.sun > .3f ? daylight[k] : evening[k];
}

const char *chairVisit(Game *g, int site) {
    Save *p = &g->p;
    int k = site - VISITOR_CHAIR;
    p->hp = 100;
    g->mana = g->energy = 100;
    g->sound = WOOD_LOW;
    // Keep the first seat, its inscription and its reward. On a return
    // both winter settlements can leave something on this particular chair.
    if (chairTried(p, k) && sites[site].area == EMBERFALL && (p->palace & DAWN_PLATE)) {
        bool shared = p->table & SHARED_DAWN;
        if (p->palace & STREET_FIRES)
            return shared ? "Three names on the cart. A baker, a glass worker and a dragon. Three fresh bricks under the seat. Health, stamina and mana restored."
                          : "The cart has brought a jumper for whoever sits here. It's knitted round the arms of the chair. Health, stamina and mana restored.";
        return shared ? "The road crew left a shovel here. By the watch lamp you see a print in the handle. A dragon's thumb. Health, stamina and mana restored."
                      : "A knitting bag hangs by the watch lamp. Two rows in the dark wool, two in the light. Health, stamina and mana restored.";
    }
    if (chairTried(p, k))
        return streetSounds(p, k);
    hear(p, CHAIR_BIT + k);
    gainExperience(p, 10);
    g->save = 1;
    if (chairsTried(p) == CHAIRS) {
        giveCoins(g, 60);
        g->sound = CHIME;
    }
    return chairs[k].first;
}
// For the travels page
void newsLines(const Save *p, char *out, int size) {
    if (skyNamed(p))
        snprintf(out, size, "News %d/%d    Chairs %d/%d    Visitors %d/%d", newsHeard(p) + skiesTold(p), 2 * NEWS_FOLK, chairsTried(p), CHAIRS, outsMet(p), OUTING);
    else
        snprintf(out, size, "News  %d of %d     Chairs  %d of %d", newsHeard(p), NEWS_FOLK, chairsTried(p), CHAIRS);
}
bool validNews(const Save *p) {
    unsigned any = 0;
    for (int i = 0; i < NEWS_WORDS; i++)
        any |= p->news[i];
    return !any || (journeyDone(p) && !(p->news[NEWS_WORDS - 1] & ~catalogueMask(NEWS_LAST, NEWS_WORDS - 1)));
}
