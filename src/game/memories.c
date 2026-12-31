#include "memories.h"

// Quilt positions can move. Save bits belong to a person for the life of the profile.
const Memory memories[PATCHES] = {
    {PIP_BIT,
     PIP,
     "Pip",
     {"We made a whole sky on our ceiling with holes in a bucket and one candle. I got to turn the "
      "bucket.",
      "At first I thought the sky was on fire. Then my patch of floor got warm and the cat came to "
      "sit in it."}},
    {2,
     TRADER,
     "Vico",
     {"I knew every road by the smell. Mint for home. Wet wool for the pass. Once, I followed a "
      "sheep for miles.",
      "My cart grew a twin! It slid over the verge, up a wall and right across a roof. My first "
      "shadow."}},
    {4,
     INNKEEPER,
     "Marn",
     {"I could tell who was at the door by the knock. Two taps and a scrape? Orrin, using his "
      "foot. Hands full of pears.",
      "I put all the chairs outside. Even the broken one. For once I wanted to eat breakfast with "
      "everybody else."}},
    {8,
     KEEPER,
     "Orrin",
     {"The bell went quiet years ago. I still climbed the steps to tell it the news. A bell likes "
      "to know its town.",
      "When the bell rang I ran all the way up in my socks. The rope was coiled. Someone had tied "
      "a bow in it."}},
    {16,
     SMITH,
     "Talla",
     {"Mother taught me to read hot iron by color. She said I could make a little morning any time "
      "I wanted.",
      "I caught the sun in a spoon. It shone on the wall and Pip chased it up and down like a "
      "kitten."}},
    {32,
     HEALER,
     "Ivi",
     {"We hung a lamp for each new baby. You could read a family's whole history in the lights "
      "over a door.",
      "I had kept a pear seed in my pocket for so long I'd worn it smooth. I dug the hole with my "
      "thumb."}},
    {64,
     SAGE,
     "Una",
     {"My first book had raised letters. I used to fall asleep with one finger on the word "
      "'elsewhere'.",
      "I went to look up the color of the sky. Imagine that! I had to shut the book and go outside "
      "again."}},
    {128,
     SHEPHERD,
     "Len",
     {"When I couldn't sleep I'd count the lambs. Three of them learned to jump the fence and join "
      "the line again.",
      "I saw a hill full of pink sheep. By the time I fetched a witness they were all white "
      "again."}},
    {256,
     GUARD,
     "Fen",
     {"At the end of my watch I'd whistle one note. Across the valley another guard would finish "
      "the tune.",
      "I could finally see my friend on the far ridge. All this time I'd been singing with a very "
      "large bird."}},
    {512,
     STRANGER,
     "Veil",
     {"Once a year, in the deep wood, every root would shine. The pattern looked like streets seen "
      "from a tower.",
      "Every tree cast its shadow west. The tallest one in Blackroot cast its shadow straight "
      "up."}},
    {1024,
     AMA,
     "Ama",
     {"Rowan knew the sound of a falling apple. Even in his sleep he'd open his mouth and take one "
      "step to the left.",
      "A beam of sun came through the barn wall. Rowan tried to step over it as if it were a "
      "fence."}},
    {2048,
     ORLA,
     "Orla",
     {"When I was small I thought the mill turned the stars. I worried about the sky every time "
      "the wheel stuck.",
      "The spray above the wheel broke into seven colors. I took off my glasses. Seven more!"}},
    {4096,
     NIM,
     "Nim",
     {"My brother and I counted drops from the ceiling. He called every hundredth one a holiday. "
      "We had thousands.",
      "No windows down here. I knew the sun was up when the fish came to hide in my shadow."}},
    {8192,
     YARA,
     "Yara",
     {"I knotted little bells into the pass rope. On a clear night you could hear the mail coming "
      "three hills away.",
      "There was a second mountain under the ice, upside down. I lay on my belly to wave to the "
      "girl on its summit."}},
    {EDA_BIT,
     EDA,
     "Eda",
     {"Grandad lent me his blue twine. I ran it from the broken wagon to the school, so he could "
      "find the door without a lamp.",
      "I'd spent a winter making one clear pane. When the sun came through, it put a window "
      "on the floor. I stood inside it."}},
    {JORY_BIT,
     JORY,
     "Jory",
     {"Nell and I sat in our socks. At every bump our teacher counted seven. We always "
      "called back 'Eight!' We counted her too.",
      "Eda told me the river had turned to tin. I tapped it with my oar. All that light "
      "came apart and went back together."}},
    {1 << 16,
     BESS,
     "Bess",
     {"Dad used to snip wicks above a saucer of milk. When he fell asleep, the cat "
      "came in with a white chin and two glorious black eyebrows.",
      "The loft filled up with rainbows. Every bit of glass I'd cut for other people "
      "made one. I shut the door and kept them for half an hour."}},
    {1 << 17,
     KIT,
     "Kit",
     {"Mum tied a long cord round us both. One tug for stop. Two for go. "
      "I used to tug three times and she'd send a dumpling down it.",
      "I thought the new road through the salt would be warm. By the time I had both "
      "boots off I'd found out what the long night kept in the stones."}},
    {1 << 18,
     HOBB,
     "Hobb",
     {"Iris could tell how far we were from home by the sound of the wheels. I kept driving over "
      "one drain so she'd laugh.",
      "Two shadows on the road. Mine went out in front. You'd think a fellow who lives in the dark "
      "would know his own hat."}},
    {1 << 19,
     IRIS_WAIN,
     "Iris",
     {"Dad thinks I knew every road by ear. I used to peek through a knot in the wood. There's one "
      "drain I know awfully well.",
      "Light came through my knot. It put a tiny picture of the road on the canvas. Upside down! "
      "Dad said his hat had run off."}},
    {TANSY_BIT,
     TANSY,
     "Tansy",
     {"When I was six we ran a pipe between our pillows. Sedge would whisper 'Are you asleep?' "
      "till I said yes. Then she could go to sleep.",
      "There was a coin of light on my wall with a leaf dancing in it. I yelled down both pipes "
      "to tell Sedge. The pipe said yes. For once, so did I."}},
    {JOSS_BIT,
     JOSS,
     "Joss",
     {"Last boat was always the quiet one. We oiled the rowlocks and took turns coughing so a "
      "little lad in a basket could get his sleep.",
      "I saw my boat on the bottom of the cut. Nearly broke my heart. Then the one under my feet "
      "gave a lurch and so did the other one."}},
    {BROCK_BIT,
     BROCK,
     "Brock",
     {"My first night on watch I lit every lamp in the fort. All forty. Dot came down in a "
      "blanket and asked if it was morning.",
      "I thought the sky was on fire. I got everyone up with buckets. We stood there in a row, "
      "holding them. It was the prettiest thing I ever saw."}},
    {DOT_BIT,
     DOT,
     "Dot",
     {"I used to think the dark had an edge and if I kept walking I'd find the door. Brock said "
      "maybe we could be the door.",
      "Dumpling sat in the road and watched it come up. So I sat next to her. Not very next. But "
      "next."}},
    {SEDGE_BIT,
     SEDGE,
     "Sedge",
     {"I'd put the blue cup out on the bow and count the lights along the shore. When one went "
      "out I'd say goodnight to it. By name, if I knew the house.",
      "Everything I'd ever mended was floating in the same gold puddle. I sat on the bow with my "
      "feet in it. I didn't fix a thing all morning."}},
    {POLLARD_BIT,
     POLLARD,
     "Pollard",
     {"I cooked by smell. You can tell an onion in the dark. You can tell a sad person too. They "
      "got two dumplings.",
      "I saw what color my stew was. Gray! Forty years of it. I threw in a carrot to celebrate and "
      "everybody cheered."}},
};

int memoryIndex(int site) {
    for (int i = 0; i < PATCHES; ++i)
        if (memories[i].site == site)
            return i;
    return -1;
}
int storyCount(int bits) {
    int n = 0;
    for (unsigned u = bits; u; u &= u - 1)
        ++n;
    return n;
}
static bool enough(const Save *p) {
    return (heard(p) & PIP_BIT) && storyCount(heard(p)) >= TO_WEAVE;
}
bool canWeave(const Save *p) {
    return !p->woven && enough(p);
}
bool validQuilt(const Save *p) {
    return !(p->bySun & ~p->dawnTales) && !(p->dawnTales & ~p->nightTales & ~p->bySun) &&
           (!p->woven || (enough(p) && p->crafting >= TO_WEAVE));
}

const Chapter *quiltChapter(const Save *p) {
    static const Chapter first = {1,
                                  {0, PIP, "Ask Pip for a story"},
                                  "Pip is saving scraps for a quilt. Each patch holds a story from "
                                  "before the sun came up or from that very first morning.",
                                  "Find Pip in People. Stand close, hold L1 and tap A. Or "
                                  "speak with A and press X for stories."};
    static const Chapter more[] = {
#define VISIT(site, name)                                                                          \
    {1,                                                                                            \
     {0, site, "Ask " name " for a story"},                                                        \
     "Gather five voices, including Pip's. Pick either memory. Anyone with a story can add a "     \
     "patch, even far from here.",                                                                 \
     "Hold L1 and tap A near a new friend. Tap A to hear a memory. The first story sets the "      \
     "color. X swaps it."}
        VISIT(TRADER, "Vico"),  VISIT(INNKEEPER, "Marn"), VISIT(KEEPER, "Orrin"),
        VISIT(SMITH, "Talla"),  VISIT(HEALER, "Ivi"),     VISIT(SAGE, "Una"),
        VISIT(SHEPHERD, "Len"),
#undef VISIT
    };
    static const Chapter last = {1,
                                 {0, PIP, "Finish the quilt with Pip"},
                                 "Five voices will do! Pip has enough scraps to sew a traveling "
                                 "coat. More patches can go on later.",
                                 "By Pip, hold L1 and tap A. Choose the third line to sew the "
                                 "coat. Wear it from the Outfits page."};
    static const Chapter done = {0,
                                 {0, -1, "Read the quilt in Friends"},
                                 "Pip can add more patches. Sun tea in your Patchwork "
                                 "coat will fill your stamina and mana too.",
                                 "Open Friends. Use Up or Down to reach the quilt. A reads a story "
                                 "and X picks which side shows."};
    if (p->woven)
        return &done;
    if (!(heard(p) & PIP_BIT))
        return &first;
    if (enough(p))
        return &last;
    for (int i = 0; i < COUNT(more); i++) {
        int idx = memoryIndex(more[i].task.site);
        if (idx >= 0 && !(memories[idx].bit & heard(p)))
            return &more[i];
    }
    return &first;
}

static void stitch(Game *g) {
    int i = g->stories.reader, d = g->stories.question;
    if (!heardStory(&g->p, i, d) || patchSide(&g->p, i) == d)
        return;
    g->p.bySun ^= memories[i].bit;
    g->save = 1;
    g->sound = RUSTLE;
}
void openAlbum(Game *g) {
    g->page = ALBUM;
    if ((unsigned)g->stories.reader >= PATCHES)
        g->stories.reader = 0;
    g->stories.question = patchSide(&g->p, g->stories.reader);
}
const char *albumAction(const Game *g) {
    if (!outside(g->p.area) && g->p.area != LEDGER && g->p.area != OWLHOLD)
        return NULL;
    int id=memories[g->stories.reader].site;
    if (id == IRIS_WAIN && !(g->p.amber & IN_YARD))
        return "Y   Caravan";
    if (id==NIM && !(g->p.mill & COUNTED))
        return "Y   River hint";
    return id==visitingSite(g) ? "Y   Clear" : "Y   Find";
}
static void leaf(Game *g, unsigned h) {
    if (h & B) {
        g->page = BOOK;
        return;
    }
    if ((h & Y) && albumAction(g)) {
        int id=memories[g->stories.reader].site;
        if (id == IRIS_WAIN && !(g->p.amber & IN_YARD)) {
            g->page = BOOK;
            g->bookTab = QUESTS;
            g->row = g->p.tracked;
            g->hint = 0;
            if (journalRow(&g->p, Q_AMBER) >= 0)
                g->row = Q_AMBER;
            else {
                openContents(g);
                showLeads(g);
                for (int i = 0; i < g->index.count; i++)
                    if (g->index.ids[i] == Q_AMBER)
                        g->index.cursor = i;
            }
            return;
        }
        if (id==NIM && !(g->p.mill & COUNTED)) {
            g->page=BOOK;
            g->bookTab=QUESTS;
            g->row=Q_LEDGER;
            g->hint=1;
            return;
        }
        pinDirection(g, visitingSite(g) == id ? 0 : nlandmarks + 1 + id);
        g->page=PLAY;
        note(g,g->pin ? findResident(id)->goal : "Visit cleared");
        return;
    }
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        int k = (h & (UP | DOWN)) ? ROW_LENGTH : h & RIGHT ? 1 : -1;
        g->stories.reader = patchAt((quiltCell(g->stories.reader) + PATCHES + k) % PATCHES);
        openAlbum(g);
    } else if (h & A)
        g->stories.question ^= 1;
    else if (h & X)
        stitch(g);
}

bool askForStory(Game *g, int site) {
#if defined(__APPLE__)
    if (crownPicked)
        crownPicked(g, site);
#endif
    int i = memoryIndex(site);
    if (i < 0)
        return false;
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = ASK;
    g->stories.reader = i;
    g->stories.question = heardStory(&g->p, i, 0) && !heardStory(&g->p, i, 1);
    if (site == PIP && canWeave(&g->p))
        g->stories.question = 2;
    g->speaking = 600;
    g->notice = 0;
    g->sound = UI;
    return true;
}

void storyInput(Game *g, unsigned h) {
    if (g->page == ALBUM) {
        leaf(g, h);
        return;
    }
    int mode = g->stories.mode;
    if (h & B || (mode == FINISHED_QUILT && h & A)) {
        if (g->stories.glassGift) {
            note(g, "A light at the house in the trees");
            g->stories.glassGift = false;
        }
        g->stories.mode = 0;
        g->page = PLAY;
        return;
    }
    if (mode == QUOTE) {
        if (h & A)
            askForStory(g, g->dialog);
        else if (h & X)
            stitch(g);
        return;
    }
    if (mode != ASK)
        return;
    Save *p = &g->p;
    int n = 2 + (g->dialog == PIP && canWeave(p));
    int d = !!(h & DOWN) - !!(h & UP);
    int side = g->stories.question = (g->stories.question + d + n) % n;
    if (!(h & A))
        return;
    g->speaking = 0;
    if (side == 2) {
        p->woven = 1;
        train(g, CRAFT, TO_WEAVE);
        gainExperience(p, 25);
        earnedOutfit(g, PATCHWORK);
        g->save = 1;
        g->sound = CHIME;
        g->stories.mode = FINISHED_QUILT;
        snprintf(g->msg, sizeof g->msg,
                 "I left a pocket on the inside. For a story you want to keep to yourself. Try it "
                 "on in Outfits!");
        return;
    }
    const Memory *m = &memories[g->stories.reader];
    snprintf(g->msg, sizeof g->msg, "%s", m->story[side]);
    g->stories.mode = QUOTE;
    if (heardStory(p, g->stories.reader, side))
        return;
    if ((m->bit & GLASS_PAIR) && !(heard(p) & m->bit) && (heard(p) & GLASS_PAIR))
        g->stories.glassGift = true;
    if (side) {
        if (!(p->nightTales & m->bit))
            p->bySun |= m->bit;
        p->dawnTales |= m->bit;
    } else
        p->nightTales |= m->bit;
    g->sound = side ? TONE_HIGH : TONE_LOW;
    g->save = 1;
}
