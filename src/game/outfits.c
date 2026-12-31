#include "game.h"


const Outfit outfits[] = {
    {WAYFARER, -1, "Wayfarer", "Your embroidered cloak and your first pair of walking boots.",
     "Yours from the start"},
    {FEATHER_MAIL, Q_FEN, "Feather Guard", "Take 25% less damage. More time for a perfect guard.",
     "Earn all four feathers."},
    {POST_RIDER, Q_RIDE, "Windmere Post", "Sprint 12% faster on foot and spend 25% less stamina.",
     "Finish the mail run."},
    {GLASSBINDER, Q_LEDGER, "Glassbinder",
     "Sparks cost 4 less mana. The blue bar refills 50% faster.", "Find the empty crown."},
    {STORMWEAVE, Q_RIME, "Stormweave",
     "Dodge for 18 stamina instead of 25. Arrows do 4 more damage.", "Ring the storm gong."},
    {PATCHWORK, Q_QUILT, "Patchwork",
     "Sun tea also fills your stamina and mana. Pick patch colors in Friends.",
     "Stitch five stories with Pip."},
    {SUN_HERON, Q_VESPER, "Heron Mantle",
     "Perfect guards restore 8 health and dazzle nearby foes. Works outside practice.",
     "Free the bird beneath the Watch."},
    {MOSSCLOAK, Q_LISTENER, "Mosscloak",
     "Wild animals hardly hear your feet. Watch for the little tracks they leave behind.",
     "Follow the split prints in Blackroot."},
    {WARDEN_SASH, Q_TRACKS, "Warden's sash",
     "Dot stitched the pocket for a pencil. No tricks. It just looks very official.",
     "Read the prints on the lamp road."},
    {FERRY_COAT, Q_KEEPER, "Ferry coat",
     "Joss's spare. There is a paper boat in one pocket. No tricks. It just keeps the rain off.",
     "Help the keeper under the water."},
    {SMITH_APRON, Q_EMBER, "Smith's apron",
     "Ondra's second best. Four burn marks, one jam mark. No tricks. It just keeps the sparks off.",
     "Show Ondra the splinter."},
    {NIGHTCOAT, Q_DEEP, "Quilted nightcoat",
     "Every square is from somebody in Hushwater. No tricks. It just makes you want to sit down.",
     "Tell Nod how the song went."},
    {BEACH_COAT, Q_COAST, "Marram's good coat",
     "Sea-green, with five glass buttons. One is wonky. No tricks. There's sand in the pockets for ever.",
     "Find out whose chair it was."},
    {LAMP_CAPE, Q_CITY, "Lamplighter's cape",
     "Midnight blue, with little lit windows round the hem. People always know where you are.",
     "Tell Quill what you found."},
    {DAWN_COAT, Q_MEETING, "Dawn coat",
     "Every color the sky goes, from the hem up. Five neighbors sewed it. One sleeve is longer.",
     "Come home from the last meeting."},
    {STAR_CAPE, Q_STARS, "Star-finder's cape",
     "Midnight, with four small lights in the hem. Nought sewed it with the lights off. No tricks. It just twinkles.",
     "Help Nought on the Starless Isles."},
    {STORY_COAT, SECOND_ONLY, "Storyteller's coat",
     "Plum, with eight little lamps down the back. No tricks. People just start telling you things.",
     "Find eight lights on another dawn."},
    {BERRY_COAT, BY_HAND, "Winterberry coat",
     "Red wool, white cuffs, and a row of berry buttons. Made by hand. No tricks. It just fits.",
     "Make it at the Midwinter Fair shed."},
    {BEE_COAT, BY_HAND, "Honeybee coat",
     "Gold and brown stripes, and a very fluffy collar. Made by hand. No tricks. It just makes you hum.",
     "Make it at the Midwinter Fair shed."},
    {MOTH_COAT, BY_HAND, "Moonmoth coat",
     "Pale lilac, with a soft gray hem. Made by hand. No tricks. It just floats a bit.",
     "Make it at the Midwinter Fair shed."},
    {WARDEN_PLATE, FROM_BROCK, "Warden's plate",
     "A shield can hold a heavy blow. Dodging takes 7 more stamina. It's heavier than it looks.",
     "Find out who lit one lamp."}};
const int noutfits = COUNT(outfits);
int outfitRow(int id) {
    for (int i = 0; i < noutfits; i++)
        if (outfits[i].id == id)
            return i;
    return -1;
}
bool canWear(const Save *p, int id) {
    int i = outfitRow(id);
    if (i < 0)
        return false;
    if (broughtCoat(p, id))
        return true;
    if (outfits[i].quest == SECOND_ONLY)
        return p->again & SAT_DOWN;
    if (outfits[i].quest == FROM_BROCK)
        return lampTrail(p) == OWL_CARVED;
    if (outfits[i].quest == BY_HAND)
        for (int k = 0; k < HAND_SETS; k++)
            if (id == setCoats[k])
                return handMade(p, k * SET_PARTS + MADE_COAT);
    return outfits[i].quest < 0 || completed(p, outfits[i].quest);
}
void earnedOutfit(Game *g, int id) {
    if (!canWear(&g->p, id))
        return;
    g->newOutfit = outfitRow(id);
    g->outfitTimer = 202;
}
void wardrobe(Game *g, Cmd c) {
    unsigned h = c.hit;
    int d = !!(h & DOWN) - !!(h & UP);
    g->row = (g->row + noutfits + 1 + d) % (noutfits + 1); // The box of pretty things is last
    if (h & Y)
        g->spin = remainderf(g->spin + PI, 2 * PI);
    if (h & X)
        g->closeUp = !g->closeUp;
    if (!(h & A))
        return;
    if (g->row == noutfits) {
        openFinery(g, false);
        return;
    }
    const Outfit *item = &outfits[g->row];
    if (!canWear(&g->p, item->id) && item->quest <= SECOND_ONLY) {
        if (item->quest != BY_HAND || !wayToTheFair(g)) {
            g->page = PLAY;
            note(g, item->source);
        }
    } else if (!canWear(&g->p, item->id)) {
        int id = copyLead(g, item->quest);
        trackQuest(g, id);
        g->page = PLAY;
        note(g, id == item->quest ? item->source : questTitle(id));
    } else if (item->id != g->p.outfit) {
        g->p.outfit = item->id;
        g->save = 1;
        g->sound = CHIME;
    }
}
