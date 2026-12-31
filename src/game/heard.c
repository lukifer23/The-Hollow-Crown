#include "conversations.h"
#include "roster.h"
#include <stdio.h>
#include <string.h>

// In the same order as news.c, and these are saved as bits, so it's for good.
// They can say what your stars are called. They never say what they look like,
// because you drew them.
static const char *const lines[HEARD_FOLK] = {
    // Brindlewick
    "I looked up last night and forgot to look down. I walked right into the bell. She said, 'Bong.' At midnight. Nobody minded a bit.",
    "Somebody wants a sky door. In the ROOF. With a hinge on it! I've never made a hinge for the sky. I've started with a small one.",
    "I've got telescopes in! They're only tubes. You look through one end, and you still see stars. I tell everybody that before they buy it.",
    "Somebody asked for a room with no roof on. I gave them the yard, and a blanket. They want to come back next week and bring their mother.",
    "I count sheep to get to sleep. Now the sheep are counting stars. We're all awake. It's very nice, though. We have a biscuit.",
    "There are nine NEW ones! They're called %s. I've told everybody that I know you. Nobody believed me. Then I told them again.",
    "I wrote that the old sky was gone for good. It's in ink, in a book. I've never been so pleased to cross something out.",
    "I was on watch when they all came out. I'm supposed to shout if anything happens. I shouted, 'OH!' It wasn't in the handbook.",
    "I've had eleven stiff necks in today. Eleven! I told them all to lie down on the grass. Then I went and lay down with them.",
    "I used to know the way by the dark bits. They've all been filled in. I've had to learn it again, the other way about. It's much prettier.",
    "The horse has stopped at every hill to look at %s. We were two hours late with the cabbages. Nobody was in. They were all on the hill.",
    "Penny counted every one, all the way to King's Rest. She got to nine hundred, and then a cow distracted her. We're starting again Tuesday.",
    "They want windows in the CEILING now. I told them you'd get rain in. One man said, 'Good.' I like him. I'm doing his first.",
    "We're lying on the roofs in Osier. It's what they're for! Nobody ever told us. The goose has got the best spot, and she won't move over.",
    "I made a lamp with a lot of very small holes in it. You put it out, and it does nothing. You light it, and you've got a sky.",
    "They're in the salt pools too! All of them, lying there on the water. I stepped over one. I know it wasn't real. I still stepped over it.",
    "Rowan's found out that you can see them from the top field. He stands there with his mouth open. It fills up with grass by itself.",
    "I've stopped the wheel at night, so that the pond keeps still. You get two skies that way. The ducks go right through the middle.",
    "I went up at night. On purpose! I had to know if there was a top. There isn't. I came down very, very pleased about it.",
    "You can climb by them now. No lamp! I took nine bakers up in the dark last night, and we only lost a bun.",
    "Nobody needs me to light the wood on a clear night. I go round anyway. I just say hello to each lamp, and we look up for a bit.",
    "I flew straight through the middle of %s. I didn't bump a single one. I did say, 'Excuse me.' Nine times. I have MANNERS.",
    // Further round
    "The pipe's no good for this. How do you say 'LOOK UP' down a pipe? I just blew it, and pointed. All the way down the line, they pointed.",
    "My dad's been to supper. We sat out on the boats, and I showed him %s. He said, 'Hm.' He says that about things he likes.",
    "I've had to add a page. It's called 'Things that are there'. It's stars. I've stopped at four hundred, and I've drawn a big arrow.",
    "I have a badge for STARS now. It's the back of my night one. Me and Brock played Ready or Not. I hid in the log. Not the wood sort.",
    "I row out to the middle and put the oars up. It's all stars, over and under. I don't know which way up I am, and I don't care.",
    "The lunch line comes at midnight now, with pillows. I do a midnight sandwich. It's a lunch sandwich, but you have to whisper to it.",
    "The hedges have been trying to grow up to them. I've had to be firm. I said, 'You're a HEDGE.' It's still got its arms up, though.",
    "The whole sky's in the pool under the falls, and it wobbles. I sold thirty buns to people who'd come to look at a wobble.",
    "Maurice rose at midnight! Right up over the edge of the jar, to have a look. I had to put a hat on him. He IS only flour and water.",
    "I've tried to write one about all of them. It's got too many verses. So I'm just humming, and you point at whichever one you want.",
    "Nub asked me to make her one. A star. I said nobody can make those. Then I made one, out of a horseshoe. She's got it over her bed.",
    "I went out in the DARK! I held on to Ondra again. There were so MANY! I let go with both hands, so that I could point at them all.",
    "It hums at them. Three notes now! Fig says that's nearly a tune. I say it's a very big thing, being polite.",
    "Somebody came to tell us that the sky was full. We said, 'What's a sky?' They took us up. We've had to sit down ever since. WELL.",
    "They're a LONG way up, aren't they? I threw a sock at one. I got it back. It's a very friendly sort of sky, then.",
    "I sang all of it, last night. It opened both valleys. I think it was looking at %s. Then it smiled, and somebody's shed fell over.",
    "The windows have little lights in them at night, and I haven't put them there. I've been round the back. It's just the sky, looking in.",
    "I shouted 'READY OR NOT!' off the wall, to see if it still works, and something shouted 'WE'RE OUT ALREADY!' I nearly fell IN!",
    "I did the lamps, and then I looked up, and somebody had done ALL of those! I'd like to meet them. I bet their feet hurt.",
    "I've put a tray of buns out on the step with nine currants on each. They're called %s buns. They've gone. I'll have to do some more.",
    "There's a line in the old rules that says, 'Nobody is to look up.' I read it out, very loudly. Then we ate it. It was only paper.",
    "They're reflected on me. I'm an island with STARS on. The boy in the boat said, 'Evening, island.' I've never felt so well dressed.",
    "The robin came at night! It wanted me to see them. It pulled my sleeve. I have a great many subjects now, and none of them has to bow.",
    // Behind the doors
    "I've done star drops. They're very small, and they go POP. You can't eat only nine. I've tried. I've tried about forty times.",
    "I'm not going to bed till I've counted them. Dad says that's fine. He says I'll be nine by then. I'll be nine ANYWAY.",
    "They all sleep on the windowsill now, in a row, with their noses on the glass. I can't get in there to dust. I haven't tried very hard.",
    "Nobody's ever handed in a star. I had a shelf ready, and a label with some string on. Then they all came back by themselves. Good.",
    "They're every one of them on time. I've been checking since they came out! Not one late. I had a little cry about it, to be honest.",
    "I've made a pie with holes in, all over the top, so you can see the filling twinkle. It's called %s pie. It's plum.",
    "I used %s to find my way home. I got to the wrong home! They were very nice about it. We looked at your stars, and had some soup.",
    "I've got a string for each of the nine now, and I play them in the order you put them. It's a funny tune. I can't stop humming it.",
    "We mended nets by starlight. I did a whole one. In the morning it had nine holes in it, just so. I'm leaving it as it is.",
    "It's starry soup. It's the same as Tuesday's, but I've cut the carrots up differently. They've ALL noticed. That's a good crowd.",
    "They've all moved their doors round to face up. It rains in. They don't care! Gerald's got the best view, and he's telling EVERYBODY.",
    "I thought the tide had left us a heap of stars. It was only the sky, lying in the puddles. She sat in it. She looked like a queen.",
    "I can see them through the hole in my floor! Your ceiling. So down here, they're under us. I'm very careful where I put my feet.",
    "I've got it! READY OR NOT, HERE I COME. It came in at midnight, with about twelve voices in it. I've put it on the top shelf.",
    "I had a rope with no job. Somebody's asked if it would reach. I've started on the other end. I've told them it might take a while.",
    "I did nine slices, all at once, and I put them on the sill the way YOU did it. Then I had to eat it. It's a shame. It was delicious.",
    "The chimneys stay up late now. The big one by the forge has asked me for a nightcap with a bobble. I said, 'Like YOUR one?'",
    "They go up at night, with the light on them. Then they pop, and there's a star behind. I tell people that's how you make them. Shh.",
    "(very quietly) We had everybody lying on the floor in a row, looking up through the window. It was the loudest nobody's ever been.",
    "Old Moss came OUT. All of him! He looked at the sky for an hour. Then he said, 'That's more like it.' The newts wrote it down.",
    "They're all reading the same page. It says, 'And then everybody came out.' They won't turn over. They don't want it to be finished.",
    "I've done them all, one dot at a time. It took nine pots of white. Then I got to %s, and I took my hat off, and did those very slowly.",
    "I made a little machine that points at %s. It's only a stick. You have to turn it by hand. It's the best one I've ever done.",
    "It's got little white dots of cream on now, and you have to find your favorite before you drink it. There's a boy who won't start.",
    // Out and about
    "Clear skies! ALL WEEK! I didn't guess it, I just looked. She's laid one with spots on. I'm not saying anything. I'm just showing people.",
    "They come up at night to look at the stars. All twenty kinds, with their noses out. I've put my line away. You don't do that to a friend.",
    "I've planted the sprouts in the order you put your stars. They've come up lovely. They're the only sprouts anybody has ever waved at.",
    "I hear they've let the stars out. I have a thing or two that sparkles myself. Mine don't go in at breakfast. I'm not jealous. I'm NOT.",
    "I've been on lookout ALL NIGHT and I've seen a hundred thousand things! Ma says they don't count. Ma's been up here since ten.",
    "I hung the big sheet out, pet, and the stars came through all the little holes. I was going to mend that. I shan't, now."};
_Static_assert((int)HEARD_FOLK == (int)NEWS_FOLK && HEARD_LAST <= 32 * HEARD_WORDS, "the same people, and room for them");

static bool have(const Save *p, int bit) {
    return p->heard[bit / 32] >> (bit % 32) & 1;
}
static void keep(Save *p, int bit) {
    p->heard[bit / 32] |= 1u << (bit % 32);
}
bool skyNamed(const Save *p) {
    return p->skyful & DREW_US;
}
const char *skyName(const Save *p) {
    int at[US_STARS], name;
    unpackUs(p, at, &name);
    return usNames[name];
}
bool skyTold(const Save *p, int i) {
    return have(p, i);
}
int skiesTold(const Save *p) {
    int n = 0;
    for (int i = 0; i < HEARD_FOLK; i++)
        n += have(p, i);
    return n;
}
static const char *naming(const Save *p, const char *line) { // With what you called them
    static char said[200];
    const char *gap = strstr(line, "%s");
    if (!gap)
        return line;
    snprintf(said, sizeof said, "%.*s%s%s", (int)(gap - line), line, skyName(p), gap + 2);
    return said;
}
const char *skyLine(const Save *p, int i) {
    return naming(p, lines[i]);
}
bool hasSky(const Save *p, int i) {
    return skyNamed(p) && i >= 0 && !have(p, i);
}
const char *tellSky(Game *g, int i) {
    Save *p = &g->p;
    keep(p, i);
    gainExperience(p, 3);
    g->save = 1;
    g->sound = GUEST_CALL;
    int n = skiesTold(p);
    if (n == ENOUGH_HEARD || n == HEARD_FOLK) {
        giveCoins(g, 60);
        g->sound = CHIME;
    }
    return skyLine(p, i);
}

// The day out. The teapot dropped them off, and it'll pick them up at six.
// What they say first, and what they say if you ask again.
static const struct {
    const char *first, *again[2];
} outing[OUTING] = {
    {"It's an OUTING! I'm in charge of it. I've counted everybody, and there's one of me. I've brought a bell, in case I get lost.",
     {"The grass goes round and round when the wind blows. Ours only goes round when it's Monday.", "I've had a go on the windmill. I'm not allowed another one. Fair enough."}},
    {"You keep your water in a HOLE? And it stays there? All night? Well. I've had a cup of tea by it, and it hasn't tried to join in once.",
     {"There's a bell under it, they say. We've got a plug under ours. I expect it comes to the same thing.", "I've brought my own cup. You never know what a cup's been told."}},
    {"I've come to look at your sea. It goes in and OUT! Ours went up. I've told the crab that. He had to go and tell somebody else.",
     {"PAAARP! Sorry. It does that when it sees a boat. It's never seen so many.", "I've asked if I can moor a teapot. There's no box for it on the form."}},
    {"It's cloud that's fallen DOWN! And they WALK on it! I've picked up as much as I can carry. Rumble's going to be a snowman. It's thrilled.",
     {"Nine sheep, and I've brought none of them. They'd never have come home. They'd have thought it was family.", "It's melted. I've got some more. It's melted."}},
    {"At LAST! Somebody who hangs their houses up properly. I've been in to see the bakery. We had a sit on the ceiling. I nearly moved in.",
     {"You're very good to stand there underneath it all, dear. I'd worry.", "GOODBYE! No, I'm not going yet. I just like how it sounds with trees."}},
    {"I found the... the thing with stairs in. The big stone hoot. They let me mend the... it goes ding. It goes DONG now. I've improved it.",
     {"There's an owl on everything! I knew the word straight off. OWL. It's a very good day.", "I've got my whistle. It turned out that it was off a kettle. The kettle's delighted."}},
    {"Listen. No, that's it. That's what I came for. Thirty-one children, and I've come to the quietest town there is. I may be some time.",
     {"I've marked a wall. It was very neat. Nine out of ten.", "I miss them. Don't tell them. I've only been here since breakfast."}},
    {"HOT dinners! Straight off a volcano! I've had to hold my ladle in both hands. I've asked if we can have one. A small one. For the kitchen.",
     {"They do a stew here that's older than I am. I've had a word with it.", "I've swapped them custard for lava. It's the same color. Do NOT mix them up."}},
    {"King's Rest! I've got it written down. I've got ALL of it written down, look. There are a great many streets. They've all got NAMES.",
     {"I'm putting your name at the top of the list. I know it by heart, but I like to look at it.", "Nobody here has forgotten anything. I checked. I only came to be sure."}}};
bool outingOn(const Save *p) {
    return skyNamed(p);
}
bool outMet(const Save *p, int k) {
    return have(p, OUT_BIT + k);
}
int outsMet(const Save *p) {
    int n = 0;
    for (int k = 0; k < OUTING; k++)
        n += outMet(p, k);
    return n;
}
bool supperOn(const Save *p) {
    return outsMet(p) == OUTING;
}
bool supperHad(const Save *p) {
    return have(p, SUPPER_BIT);
}
int nextOut(const Save *p) { // The nearest one, or whichever you can get to
    int far = -1;
    if (!outingOn(p))
        return -1;
    for (int k = 0; k < OUTING; k++) {
        const Site *s = sites + DAY_OUT + k;
        if (outMet(p, k))
            continue;
        if (s->area == p->area && (s->area != FIELD || dist(p->x - s->x, p->z - s->z) < 200))
            return DAY_OUT + k;
        if (far < 0 && beenTo(p, farStopOf(s->area)))
            far = DAY_OUT + k;
    }
    return far >= 0 ? far : supperOn(p) && !supperHad(p) ? SUPPER_GUEST : -1;
}
unsigned visitorsHere(const Save *p, int area) {
    if (!outingOn(p))
        return 0;
    unsigned here = roster(area)->visitors;
    if ((here & (1u << OUTING)) && !supperOn(p))
        here &= ~(1u << OUTING);
    return here;
}
bool outingBlocks(const Save *p, int area, float x, float z, float r) {
    unsigned visitors = visitorsHere(p, area);
    while (visitors) {
        const Site *s = &sites[DAY_OUT + takeFirst(&visitors)];
        if (dist(x - s->x, z - s->z) < r + .32f)
            return true;
    }
    return false;
}
bool heardSiteOpen(const Save *p, int site) {
    return site == SUPPER_GUEST ? supperOn(p) : outingOn(p);
}
const char *heardVisit(Game *g, int site) {
    static const char *const again[] = {"I like your door. It opens AND shuts.", "You can see %s from right here. I counted them. They're all there.",
                                        "I'm not hiding. I'm just sitting. I didn't know you could do that."};
    Save *p = &g->p;
    g->sound = GUEST_CALL;
    if (site == SUPPER_GUEST) {
        if (supperHad(p))
            return naming(p, again[g->tick / 60 % 3]);
        keep(p, SUPPER_BIT);
        gainExperience(p, 30);
        giveCoins(g, 90);
        g->sound = CHIME;
        g->save = 1;
        return "I came DOWN! Nobody's ever found me here, because nobody was looking. I've brought you what was down the back of my stool. It's 90 coins.";
    }
    int k = site - DAY_OUT;
    if (outMet(p, k))
        return outing[k].again[g->tick / 60 % 2];
    keep(p, OUT_BIT + k);
    gainExperience(p, 10);
    g->save = 1;
    if (supperOn(p))
        g->sound = CHIME;
    return outing[k].first;
}
bool validHeard(const Save *p) {
    unsigned any = 0;
    for (int i = 0; i < HEARD_WORDS; i++)
        any |= p->heard[i];
    return !any || (skyNamed(p) && !(p->heard[HEARD_WORDS - 1] & ~catalogueMask(HEARD_LAST, HEARD_WORDS - 1)) && (!supperHad(p) || supperOn(p)));
}
