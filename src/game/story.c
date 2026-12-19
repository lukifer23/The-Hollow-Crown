#include "game.h"
const Site sites[SITES] = {
    [KEEPER] = {FIELD, .7, -2, 0x356885, "Orrin  /  Bellkeeper",
                "That bell has no clapper. I buried it myself. Ask Talla for a blade. Something "
                "crossed the north bridge."},
    [SMITH] = {FIELD, 7, 1, 0xa3432d, "Talla  /  Smith",
               "Take my old sword, bow and spark staff. Switch with Left or Right. Follow the blue "
               "prints by the river."},
    [INNKEEPER] = {FIELD, -8, 0, 0xb7903e, "Marn  /  Innkeeper",
                   "My kettle is always hot. Bring two starblooms inside and brew some tea. Down "
                   "takes a sip."},
    [TRADER] = {FIELD, 5, -8, 0x764c94, "Vico  /  Fish buyer",
                "A road grew in the night! Now I can sell fish up north. Bring me a trout and I'll "
                "pay four coins."},
    [SHEPHERD] = {FIELD, -3, 19, 0x558651, "Len  /  Shepherd",
                  "Three lost lambs, all back at dawn. They smell of smoke and honey. Find me a "
                  "starbloom to settle them."},
    [PIP] = {FIELD, -4, -14, 0xd2772e, "Pip  /  Apprentice",
             "I saw blue sparks in the tower! Want a lesson? Open Pause and choose Field notes."},
    [SAGE] = {FIELD, 4, 16, 0x6c5799, "Una  /  Scholar",
              "The old clocks start at night. Moon first, then one last star. Only then does the "
              "sun rise."},
    [GUARD] = {FIELD, 2, 22, 0x406984, "Fen  /  Guard",
               "When stone turns red, move! Hold L1 to guard or dodge sideways. Your staff can "
               "reach across a clearing."},
    [HEALER] = {FIELD, -6, 10, 0x358574, "Ivi  /  Healer",
                "There. As good as new. I kept a lamp lit for three hundred winters. Today I "
                "planted a pear tree."},
    [STRANGER] = {FIELD, -9, 42, 0x463456, "Veil  /  Wayfarer",
                  "A crown is a circle. A lock is a circle too. Which do you think they left under "
                  "the capital?"},
    [TRACK] = {FIELD, 0, 33, 0x68faff, "Glass tracks",
               "Warm hoofprints under blue glass. Something dragged a brass chain toward the "
               "watchtower."},
    [TOWER] = {FIELD, 8, 63.6f, 0xffdf84, "Descend the watchtower", ""},
    [CHEST] = {FIELD, -15, 48, 0xffb632, "Open river chest", ""},
    [DOOR] = {FIELD, -12, .8f, 0xffcf62, "Enter the Copper Kettle", ""},
    [COTTAGE] = {FIELD, 10, -16, 0x99fadd, "Hillside cottage", ""},
    [FISH] = {FIELD, -6, 23.6, 0x6cceff, "Cast a line", ""},
    [HERB1] = {FIELD, 4, -18, 0x8bffff, "Gather starbloom", ""},
    [HERB2] = {FIELD, -6, -4, 0x8bffff, "Gather starbloom", ""},
    [HERB3] = {FIELD, -14, 17, 0x8bffff, "Gather starbloom", ""},
    [HERB4] = {FIELD, -4, 56, 0x8bffff, "Gather starbloom", ""},
    [GARDEN] = {FIELD, 5, -15, 0xcafb65, "Kitchen garden", ""},
    [SUN] = {VAULT, 4, -3, 0xffa94e, "Sun stone", ""},
    [MOON] = {VAULT, -4, -3, 0xb3c9ff, "Moon stone", ""},
    [STAR] = {VAULT, 0, 0, 0x50ffee, "Star stone", ""},
    [NEST] = {VAULT, 0, 11, 0x62ffee, "The humming nest", ""},
    [EXIT] = {VAULT, 0, -13, 0xffe98a, "Climb to daylight", ""},
    [HEARTH] = {INN, 0, 3, 0xff9955, "Brew tea  /  2 blooms", ""},
    [BED] = {HOME, -3, 2, 0xffb981, "Sleep until dawn", ""},
    [RETURN] = {INN, 0, -4, 0xffdf99, "Back to Brindlewick", ""},
    [STORE] = {HOME, 3, 2, 0x8beffe, "Tea cupboard", ""},
    [LEAVE] = {HOME, 0, -4, 0xffdf99, "Back to Brindlewick", ""},
    [LOOM] = {HOME, 0, 4, 0xffca55, "Choose cottage decor", ""},
    [BURROW] = {FIELD, -10, 21, 0xe79a55, "Reed the rabbit", ""},
    [LANTERN] = {FIELD, -21, 19, 0xff994e, "The flood lantern", ""}};
const Task arc[] = {{HEARD, KEEPER, "Find Orrin by the bell"},
                    {ARMED, SMITH, "Visit Talla at the forge"},
                    {PRINTS, TRACK, "Check tracks across the bridge"},
                    {WOOD, TOWER, "Defeat the stone hound on the road"},
                    {OPEN, TOWER, "Enter the old watchtower"},
                    {BOSS, NEST, "Wake and defeat the brass keeper"},
                    {HATCH, NEST, "Listen to the nest"},
                    {PAID, KEEPER, "Bring the news to Orrin"},
                    {DEED, COTTAGE, "Claim your hillside cottage"},
                    {0, -1, "Explore Hearthvale"}};
const Task *goal(const Game *g) {
    static const Task stones = {0, MOON, "Light moon, star, then sun"};
    static const Task combat = {0, NEST, "Defeat the brass keeper"};
    static const Task leave = {0, EXIT, "Climb back to the valley"};
    static const Task tower = {0, TOWER, "Go back beneath the tower"};
    static const Task outside[] = {{0, RETURN, "Leave the inn"}, {0, LEAVE, "Leave your cottage"}};
    static const Task wolf = {0, -2, "Defeat the stone hound"};
    Save p = g->p;
    if (p.area >= INN)
        return &outside[p.area - INN];
    if (p.area == VAULT) {
        if (p.flags & HATCH)
            return &leave;
        if (p.puzzle != 3)
            return &stones;
        if (!(p.flags & BOSS))
            return &combat;
        return &arc[6];
    }
    for (int i = 0; arc[i].flag; i++)
        if (!(p.flags & arc[i].flag)) {
            if (i == 3)
                return &wolf;
            if (i == 5 || i == 6)
                return &tower;
            return &arc[i];
        }
    return &arc[COUNT(arc) - 1];
}
const Weapon gear[] = {
    {SWORD, 19, 3, "Sunsteel"}, {BOW, 14, 16, "Ash bow"}, {STAFF, 24, 12, "Spark staff"}};
const Weapon *weapon(int id) {
    for (int i = 0; i < 3; i++)
        if (gear[i].id == id)
            return &gear[i];
    return NULL;
}
int damage(Game *g, int id) {
    return weapon(id)->damage + g->p.xp / 50 * 2 + ((g->p.flags & FORGED) && id == SWORD ? 9 : 0);
}
int nearest(Game *g) {
    Save p = g->p;
    float best = 2.65;
    int id = -1;
    for (int i = 0; i < SITES; i++) {
        Site s = sites[i];
        if (s.area != p.area || (i == CHEST && (p.flags & FOUND)) ||
            (i >= HERB1 && i <= HERB4 && (p.picked & (1 << (i - HERB1)))))
            continue;
        float d = dist(s.x - p.x, s.z - p.z);
        if (d < best && clear(p.area, p.x, p.z, s.x, s.z)) {
            id = i;
            best = d;
        }
    }
    return id;
}
static void enter(Game *g, int area, float x, float z) {
    g->p.area = area;
    g->p.x = x;
    g->p.z = z;
    g->p.yaw = g->face = area ? 0 : PI;
    g->pitch = .20f;
    g->vy = g->y = 0;
    g->dodge = g->beam = g->attack = g->cool = 0;
    g->invul = 70;
    g->save = 1;
    g->sound = CHIME;
}
static void award(Game *g, int flag, int coins, int xp) {
    g->p.flags |= flag;
    g->p.gold = clamp(g->p.gold + coins, 0, 9999);
    g->p.xp += xp;
    g->save = 1;
    g->sound = BELL;
}
void interact(Game *g, int i) {
    Save *p = &g->p;
    const char *line = sites[i].line;
    g->sound = UI;
    switch (i) {
    case KEEPER:
        if ((p->flags & (HEARD | ARMED | PRINTS | WOOD | HATCH)) ==
            (HEARD | ARMED | PRINTS | WOOD | HATCH)) {
            if (!(p->flags & PAID)) {
                award(g, PAID, 35, 40);
                line = "Hear that? A heartbeat, not a bell. Take 35 coins and the cottage south of "
                       "the forge. Welcome home.";
            } else
                line = (p->flags & COMPANION)
                           ? "That little dragon sings in its sleep. Our bell answers every note."
                           : "Look up! Our little bell dragon keeps watch. No more cold nights.";
        } else if (!(p->flags & HEARD))
            award(g, HEARD, 0, 5);
        else
            line = "Pip heard a second note under the hill. Your journal will show the way.";
        break;
    case SMITH:
        if (!(p->flags & ARMED)) {
            award(g, ARMED, 0, 5);
            p->weapon = SWORD;
        } else if (!(p->flags & FORGED)) {
            if (p->gold < 15)
                line = "I can sharpen Sunsteel for 15 coins. Nine more damage per swing.";
            else {
                g->page = CHOICE;
                g->dialog = i;
                g->row = 0;
                return;
            }
        } else
            line = "A sharp blade calls for a steady hand.";
        break;
    case SHEPHERD:
        if (p->flags & FAVOR)
            line = "The lambs have blue tongues now. But they sleep like stones!";
        else if (p->herbs) {
            p->herbs--;
            award(g, FAVOR, 10, 20);
            line = "Ten coins for that bloom! Look for Reed, my rabbit, west of the fishing spot.";
        }
        break;
    case BURROW:
        if (p->flags & REED)
            line = "Reed always comes back to this bank to listen for the lamps.";
        else if (!(p->flags & FAVOR))
            line = "A rabbit with a tiny brass collar! The tag says 'If lost, ask Len about the "
                   "lamps.'";
        else {
            award(g, REED, 0, 10);
            line = "Reed joins you! A tiny map on her collar shows a lantern farther west on this "
                   "bank. Bring two starblooms.";
        }
        break;
    case LANTERN:
        if (p->flags & BEACON)
            line =
                "Reed's lamp shines again. The bell now restores health to anyone resting nearby.";
        else if (!(p->flags & REED))
            line =
                "A print like a rabbit's paw seals the glass. Find its owner along this riverbank.";
        else if (p->herbs < 2)
            line = "Reed lifts the latch. Two starblooms could kindle this old lamp.";
        else {
            p->herbs -= 2;
            award(g, BEACON, 18, 40);
            line = "The bell sings back across the valley. Its light heals you now. Len left 18 "
                   "coins beneath the wick.";
        }
        break;
    case LOOM:
        g->page = CHOICE;
        g->dialog = i;
        g->row = 0;
        return;
    case HEALER:
        p->hp = 100;
        g->sound = CHIME;
        break;
    case TRADER:
        if (p->fish && p->gold <= 9995) {
            p->fish--;
            award(g, 0, 4, 0);
            line = "Four coins for a river trout. The old road is good for business!";
        }
        break;
    case TRACK:
        if (!(p->flags & PRINTS))
            award(g, PRINTS, 0, 10);
        break;
    case TOWER:
        p->flags |= OPEN;
        enter(g, VAULT, 0, -10);
        return;
    case EXIT:
        enter(g, FIELD, 8, 62);
        return;
    case DOOR:
        enter(g, INN, 0, -2);
        return;
    case RETURN:
        enter(g, FIELD, -12, 0);
        return;
    case LEAVE:
        enter(g, FIELD, 10, -17);
        return;
    case COTTAGE:
        if (!(p->flags & PAID))
            line = "A brass keyhole, shaped like the village bell.";
        else {
            p->flags |= DEED;
            enter(g, HOME, 0, -2);
            return;
        }
        break;
    case BED:
        p->clock = p->picked = 0;
        p->hp = 100;
        p->catchWait = 0;
        if (p->crop)
            p->crop = 3601;
        line = "Fresh light fills the valley. The starblooms have opened.";
        g->save = 1;
        break;
    case STORE:
        g->page = CHOICE;
        g->dialog = i;
        g->row = 0;
        return;
    case HEARTH:
        if (p->herbs >= 2 && p->tea < 99) {
            p->herbs -= 2;
            p->tea++;
            line = "Sun tea brewed. Press Down to restore 50 health.";
        } else
            line = "Bring two starblooms and room for tea.";
        break;
    case FISH:
        if (!p->catchWait && p->fish < 99) {
            p->fish++;
            p->catchWait = 1200;
            g->sound = SPLASH;
            line = "A silver trout! Vico buys fish near the southern gate.";
        } else
            line = "Let the water settle before casting again.";
        break;
    case CHEST:
        p->tea = clamp(p->tea + 2, 0, 99);
        award(g, FOUND, 12, 10);
        line = "Two teas and twelve coins. A note reads 'May the sun never find us.'";
        break;
    case GARDEN:
        if (!(p->flags & DEED))
            line = "A little plot belongs to the cottage.";
        else if (!p->crop && p->herbs) {
            p->herbs--;
            p->crop = 1;
            line = "Planted! Come back in a minute or sleep until dawn.";
        } else if (p->crop == 3601 && p->herbs <= 96) {
            p->crop = 0;
            p->herbs += 3;
            line = "Three fresh starblooms!";
        } else
            line = p->crop ? "Still growing, or your bag is full." : "Plant one starbloom here.";
        break;
    case HERB1:
    case HERB2:
    case HERB3:
    case HERB4:
        if (p->herbs < 99) {
            p->picked |= 1 << (i - HERB1);
            p->herbs++;
            g->sound = CHIME;
            note(g, "Starbloom collected");
        }
        return;
    case SUN:
    case MOON:
    case STAR: {
        int order[] = {MOON, STAR, SUN};
        if (p->puzzle == 3)
            line = "The seal stands open.";
        else if (i == order[p->puzzle]) {
            p->puzzle++;
            g->sound = BELL;
            g->save = 1;
            note(g, p->puzzle == 3   ? "The keeper wakes!"
                    : p->puzzle == 1 ? "Moon lit. One last star..."
                                     : "Star lit. What follows night?");
            return;
        } else {
            p->puzzle = 0;
            line = "The stones go dark. Night first, one last star, then dawn.";
        }
        break;
    }
    case NEST:
        if (p->flags & HATCH)
            line = "A curl of blue shell. Still warm.";
        else if (!(p->flags & BOSS))
            line = "Brass chains bind the shell. Three stones bear the signs of the sky.";
        else {
            g->page = CHOICE;
            g->dialog = NEST;
            g->row = 0;
            return;
        }
        break;
    }
    g->page = TALK;
    g->dialog = i;
    snprintf(g->msg, sizeof g->msg, "%s", line);
    g->notice = 0;
}
