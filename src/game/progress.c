#include "game.h"
#include <stddef.h>

const Discipline disciplines[SKILL_COUNT] = {
    [BLADES] = {"Blades", "Land sword strikes.", "+2 sword damage per rank"},
    [ARCHERY] = {"Archery", "Hit your mark with a bow.", "+2 arrow damage per rank"},
    [SORCERY] = {"Magic", "Land spark spells.", "+2 spell damage per rank"},
    [DEFENSE] = {"Defense", "Block, dodge or jump a shock wave.", "Spend less stamina blocking"},
    [EXPLORING] = {"Exploration", "Find new places in Hearthvale.", "Run longer on a full bar"},
    [CRAFT] = {"Crafting", "Brew tea, grow herbs and work at the forge.",
               "+5 health from tea per rank"}};

// Runtime addresses are independent of the explicit IDs used on disk.
static const size_t statsOffset[SKILL_COUNT] = {
    [BLADES] = offsetof(Save, blades),         [ARCHERY] = offsetof(Save, archery),
    [SORCERY] = offsetof(Save, magic),         [DEFENSE] = offsetof(Save, defense),
    [EXPLORING] = offsetof(Save, exploration), [CRAFT] = offsetof(Save, crafting)};
static const int threshold[] = {5, 15, 35, 60, 100};

int training(const Save *p, int skill) {
    if ((unsigned)skill >= SKILL_COUNT)
        return 0;
    return *(const int *)((const unsigned char *)p + statsOffset[skill]);
}
int rank(const Save *p, int skill) {
    int n = training(p, skill), level = 0;
    while (level < COUNT(threshold) && n >= threshold[level])
        level++;
    return level;
}
int nextRank(int level) {
    return (unsigned)level < COUNT(threshold) ? threshold[level] : 0;
}
void train(Game *g, int skill, int amount) {
    if ((unsigned)skill >= SKILL_COUNT || amount <= 0)
        return;
    Save *p = &g->p;
    int *points = (int *)((unsigned char *)p + statsOffset[skill]);
    int before = rank(p, skill);
    *points += amount > 100 - *points ? 100 - *points : amount;
    if (before != rank(p, skill)) {
        g->skillUp = skill;
        g->skillTimer = 156;
        g->sound = CHIME;
        g->save = 1;
    }
}
int discipline(int id) {
    return id == SWORD ? BLADES : id == BOW ? ARCHERY : id == STAFF ? SORCERY : -1;
}
int mastery(const Save *p, int id) {
    return 2 * rank(p, discipline(id));
}
int teaHealing(const Save *p) {
    return 50 + 5 * rank(p, CRAFT);
}
void gainExperience(Save *p, int xp) {
    if (xp > 0)
        p->xp += xp > 9999 - p->xp ? 9999 - p->xp : xp;
}

// Flags stay fixed when the order on a map changes.
const Landmark landmarks[] = {
    {1, KEEPER, "Brindlewick", "The bronze bell rang for the first time in three centuries."},
    {2, SMITH, "Talla's forge", "The village smith tempers sunsteel for fifteen coins."},
    {4, DOOR, "Copper Kettle", "Brew two starblooms into a cup of healing sun tea."},
    {8, TRADER, "Market cross", "Vico follows the old roads and pays for river trout."},
    {16, FISH, "Minnow bend", "Cast from the grassy bank on the west of the bridge."},
    {32, SHEPHERD, "The fold", "Len keeps lambs here. They wear tiny bells like Orrin's."},
    {64, LANTERN, "Flood lantern", "The old lamps shared their warmth with the village."},
    {128, TRACK, "Glass ford", "Blue marks in the stones point toward the watchtower."},
    {256, STRANGER, "Veil's hollow", "Ask the stranger why the old kings needed a crown."},
    {512, CHEST, "A hidden cache", "Somebody left their travel money here in a hurry."},
    {1024, TOWER, "The watchtower", "A blue light still shines over the old imperial road."},
    {2048, COTTAGE, "Hillside cottage", "A garden, a tea cupboard and a warm bed for a traveler."},
    {4096, HEALER, "Pear tree yard", "Ivi tends to wounded travelers for free."},
    {8192, SAGE, "Clockmaker hill", "Una reads the signs on the imperial clocks."}};
const int nlandmarks = COUNT(landmarks);
void chart(Game *g) {
    Save *p = &g->p;
    if (p->area != FIELD || g->tick % 6)
        return;
    for (int i = 0; i < nlandmarks; i++) {
        const Landmark *l = landmarks + i;
        if (p->discoveries & l->flag)
            continue;
        const Site *site = sites + l->site;
        if (dist(site->x - p->x, site->z - p->z) > 3.1f ||
            !clear(FIELD, p->x, p->z, site->x, site->z))
            continue;
        p->discoveries |= l->flag;
        g->found = i;
        g->foundTimer = 144;
        train(g, EXPLORING, 5);
        break;
    }
}
