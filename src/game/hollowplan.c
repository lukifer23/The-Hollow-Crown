#include "game.h"

// The four of them, and where the hay and the drains and the doors are. The map tools need this part too.
const Nuisance nuisances[HOLLOWS] = {
    [OLD_HARROW] =
        {"Old Harrow", "OLD HARROW. A plow. Somebody said 'do that corner, then you can stop', and never said which. Goes in straight lines. Can't turn. Hates hay. Windmere.",
         "Follow the furrow",
         {"A furrow, dead straight, through a hedge and out the other side. It didn't even slow down.",
          "Forty rows of turnips. Nobody planted them. They're all exactly the same distance apart.",
          "A gate with a hole in it, the shape of a plow. Somebody has hung up a sign. 'PLEASE STOP. The turnips.'"},
         "Old Harrow's in the book. You keep one tooth of it, for your belt. Anything you stagger stays staggered a bit longer.",
         "Old Harrow has stopped. This was the corner. There are daisies on it already.", WINDMERE, CROOKED_FIELD, LEAF_HARROW},
    [THE_SPOUT] =
        {"The Spout", "THE SPOUT. A pump that got left on. It's been looking for a bucket ever since. Water closes up when you hit it. Try it over a DRAIN, or FREEZE it. Bellwater.",
         "Follow the wet footprints",
         {"A puddle, on a dry day. Then a hop, and another puddle. Then a hop. Something's only got one foot.",
          "Six buckets, all in a row, all full to the brim. It must have been so pleased.",
          "The grass is squelching. Somewhere close by, something goes glug, glug, glug, and then sighs."},
         "The Spout's in the book. You keep its washer. It hums if you hold it, and Dot's song costs you less mana.",
         "The Spout has a bucket now. It fills it, tips it out, and fills it again.", BELLWATER, DRIPPING_POOL, LEAF_SPOUT},
    [THE_DRAUGHT] =
        {"The Draught", "THE DRAUGHT. Got shut out one night. It's tried every door since. It's wearing seven lost scarves, so you can see it. SHUT A DOOR on it. White Spine.",
         "Follow the cold",
         {"A door, on its own, on a mountain. It's open. There's nothing on the other side but the other side.",
          "Four candles, all blown out, and all leaning the same way. It sounds a bit sorry about it.",
          "One long red scarf goes by at about head height. There isn't anybody in it."},
         "The Draught's in the book. You keep the red scarf. It's always warm on one side, and you get your breath back sooner.",
         "The Draught has a cottage-shaped cushion against the door. It's inside at last. It isn't cold when it's asleep.", SPINE, DRAUGHTY_CORRIE, LEAF_DRAUGHT},
    [TANGLE_HARP] =
        {"The Tangle-Harp", "THE TANGLE-HARP. Somebody stopped in the middle of a tune, and it can't. JUMP the notes. Turn the peg that SHINES, three times over. Blackroot.",
         "Follow the tune",
         {"The mushrooms here are leaning left, then right, then left. You find you're doing it as well.",
          "A spider's web with four lines of music in it. The spider looks as if it hasn't slept.",
          "Plink. Plonk. Plink. Then it goes wrong, and starts again. It's been wrong for a hundred years."},
         "The Tangle-Harp's in the book. You keep a spare string, and it's the best bowstring you've ever had. Arrows land harder.",
         "Somebody found the end of the tune. The harp plays it now and then, quietly, to see if it's still there.", BLACKROOT, HUMMING_HOLLOW, LEAF_HARP}};
// Three of something in every hollow. Hay to run into, drains to stand on, doors to shut
const Point hollowProps[HOLLOWS][LAIR_PROPS] = {{{-6.4f, 1.6f}, {6.6f, 3.2f}, {-.6f, 10.6f}}, {{-5.6f, .6f}, {5.8f, 2.4f}, {0, 9.4f}}, {{-6, 2}, {6, 2}, {0, 9.6f}}, {{-9.4f, -2}, {9.6f, -1}, {0, 14}}};
const Point harpPegs[PEGS_ROUND] = {{-6.4f, 1}, {6.4f, 1}, {6.4f, 9.4f}, {-6.4f, 9.4f}};

int hollowOf(int area) {
    return area >= CROOKED_FIELD && area <= HUMMING_HOLLOW ? area - CROOKED_FIELD : -1;
}
bool hollowSolid(int area, float x, float z, float r, float height) {
    int k = hollowOf(area);
    if (k == OLD_HARROW)
        for (int i = 0; i < LAIR_PROPS && height < 1.7f; i++)
            if (dist(x - hollowProps[k][i].x, z - hollowProps[k][i].z) < 1.15f + r)
                return true;
    if (k == THE_DRAUGHT)
        for (int i = 0; i < LAIR_PROPS && height < 2.4f; i++)
            for (int s = -1; s <= 1; s += 2)
                if (dist(x - hollowProps[k][i].x - .85f * s, z - hollowProps[k][i].z) < .12f + r)
                    return true;
    if (k == TANGLE_HARP) {
        for (int i = 0; i < PEGS_ROUND && height < 1.4f; i++)
            if (dist(x - harpPegs[i].x, z - harpPegs[i].z) < .24f + r)
                return true;
        for (int i = 0; i < LAIR_PROPS && height < 2; i++)
            if (dist(x - hollowProps[k][i].x, z - hollowProps[k][i].z) < .8f + r)
                return true;
    }
    return k >= 0 && hollowBank(x, z, r, height);
}
// Two banks with a gap between them, on the gold line
bool hollowBank(float x, float z, float r, float height) {
    return height < 2.2f && fabsf(z - HOLLOW_LINE) < .6f + r && fabsf(x) > 4.4f - r;
}
