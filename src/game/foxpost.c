#include "game.h"

const WindFlower windFlowers[PETALS] = {{1, {-24, 38}, {-22, 29}, "Fox path", 0xffca55},
                                        {2, {5, 41}, {3, 34}, "Tree path", 0xff88ab},
                                        {4, {24, 31}, {25, 23}, "Well path", 0x6ef7fe}};
static const Chapter correspondence[] = {
    {1,
     {0, WICK, "Light four windows"},
     "A child called Fox sent a letter three hundred years into the future. A pressed flower "
     "sleeps inside.",
     "Play A Light at Every Door first. Wick lends you a Leafwing when you bring back the lights."},
    {2,
     {0, PETAL_TARGET, "Glide from the west lily"},
     "Three petals have escaped from a letter. Hold Y on an open lily and steer downhill into a "
     "petal with your Leafwing.",
     "Stand on the lily by the letterbox path. Face the floating gold petal. Hold Y and go "
     "forward."},
    {2,
     {0, PETAL_TARGET, "Glide from the tree lily"},
     "Fox asked if the sun looked like a drawing of a flower. Fly into the pink petal below the "
     "Oldest Tree.",
     "Face downhill from the pink lily at the bend. Hold Y and go forward. Try Up to face the "
     "petal with aim assist."},
    {2,
     {0, PETAL_TARGET, "Glide from the east lily"},
     "A sky-blue petal spins on the well path. Leap from the open lily and carry it on the edge of "
     "your Leafwing.",
     "Head for the well. Look downhill. Use Up on the blue lily with aim assist. Hold Y and move "
     "forward."},
    {4,
     {0, FOX_PERCH, "Write back to Fox"},
     "A flower for a child who never saw the sun. Place your drawing in the fox's letterbox. The "
     "roots carry more than water.",
     "The letterbox has two red ears. Look for it near the western hilltop."},
    {0,
     {0, -1, "Fox wrote back"},
     "A little note came back. Fox saw your picture of the sky and drew a new pattern for your "
     "wings.",
     "Fox kept your picture. In Skills, press Y and find the letter. "
     "Use Y to change your wings. Your letter stays the same."}};

const Chapter *petalChapter(const Save *p) {
    if (!p->secondFire)
        return correspondence;
    const WindFlower *f = nextLily(p);
    if (f)
        return correspondence + 1 + (f - windFlowers);
    return correspondence + (p->skyInk ? 5 : 4);
}
const WindFlower *onLily(const Save *p) {
    if (!p->secondFire || p->area != BLACKROOT || p->riding)
        return NULL;
    for (int i = 0; i < PETALS; i++) {
        const WindFlower *f = windFlowers + i;
        if (dist(p->x - f->bud.x, p->z - f->bud.z) < 1.48f)
            return f;
    }
    return NULL;
}
const WindFlower *nextLily(const Save *p) {
    // In any launch lane, keep the journal and the arrow on that
    // flower until the glide ends. A player can start on any hill.
    if (p->area == BLACKROOT) {
        for (int i = 0; i < PETALS; i++) {
            const WindFlower *f = windFlowers + i;
            if (p->petals & f->bit)
                continue;
            float dx = f->petal.x - f->bud.x, dz = f->petal.z - f->bud.z;
            float u = p->x - f->bud.x, v = p->z - f->bud.z;
            float t = clamp((u * dx + v * dz) / (dx * dx + dz * dz), 0, 1);
            if (dist(u - dx * t, v - dz * t) <= 3.85f)
                return f;
        }
    }
    for (int i = 0; i < PETALS; i++)
        if (!(p->petals & windFlowers[i].bit))
            return windFlowers + i;
    return NULL;
}
float petalHeight(const WindFlower *f) {
    return surface(BLACKROOT, f->bud.x, f->bud.z) + 3.31f;
}
void liftPetal(Game *g) {
    Save *p = &g->p;
    if (p->area != BLACKROOT || !g->gait.gliding || p->petals == SUN_FLOWER)
        return;
    for (int i = 0; i < PETALS; i++) {
        const WindFlower *f = windFlowers + i;
        if (p->petals & f->bit || dist(f->petal.x - p->x, f->petal.z - p->z) > 2.126f)
            continue;
        float wings = surface(p->area, p->x, p->z) + g->y + 1.246f;
        if (fabsf(wings - petalHeight(f)) > 1.56f)
            continue;
        p->petals |= f->bit;
        train(g, EXPLORING, 2);
        bool done = p->petals == SUN_FLOWER;
        note(g,
             done ? "Three petals! Take them to the fox's letterbox" : "A petal from Fox's letter");
        suggestQuest(g, Q_PETALS);
        g->save = 1;
        g->sound = done ? TRUE_NOTE : THREAD_ONE + i;
    }
}

const char *foxAnswer(int ink) {
    return ink == 1 ? "'Pink like my sister's cheeks. You sent the sun all the way back to me.'"
                    : "'Green like the underside of a leaf. Now I know what to paint.'";
}

// Tag 226 is the picture Fox has. Through format 25 the most recently
// selected picture was the only record. Preserve it when dyeing the wing.
int wingInk(const Save *p) {
    return p->otherWing && p->skyInk ? 3 - p->skyInk : p->skyInk;
}

void turnWing(Game *g) {
    if (g->p.skyInk) {
        g->p.otherWing ^= 1;
        g->save = 1;
        g->sound = CHIME;
    }
}

void writeLetter(Game *g, Cmd c) {
    if (c.hit & (B | START)) {
        g->page = PLAY;
        return;
    }
    if (c.hit & (LEFT | RIGHT | UP | DOWN)) {
        g->row ^= 1;
        g->sound = RUSTLE;
    } else if (c.hit & A) {
        Save *p = &g->p;
        if (p->petals != SUN_FLOWER || !p->secondFire || p->area != BLACKROOT) {
            g->page = PLAY;
            return;
        }
        bool first = !p->skyInk, same = wingInk(p) == 1 + g->row;
        g->sound = RUSTLE;
        if (first) {
            p->skyInk = 1 + g->row;
            gainExperience(p, 25);
            g->sound = BELL;
            g->save = 1;
        } else if (!same)
            turnWing(g);
        g->page = TALK;
        g->dialog = FOX_PERCH;
        g->speaking = 0;
        snprintf(g->msg, sizeof g->msg, "%s    %s", foxAnswer(p->skyInk),
                 first ? (p->xp == MAX_XP ? "Delivered   XP full" : "Delivered   +25 XP")
                 : same ? "Fox kept your picture."
                 : wingInk(p) == 1 ? "Pink wings. Same letter!"
                                   : "Green wings. Same letter!");
    }
}
