#include "game.h"
const Weapon gear[] = {
    {SWORD, 19, 3, "Sunsteel"}, {BOW, 14, 16, "Ash bow"}, {STAFF, 24, 12, "Spark staff"}};
const Weapon *weapon(int id) {
    for (int i = 0; i < 3; i++)
        if (gear[i].id == id)
            return &gear[i];
    return NULL;
}
int damage(Game *g, int id) {
    return weapon(id)->damage + (int)clamp(g->p.xp / 50, 0, 8) * 2 + mastery(&g->p, id) +
           ((g->p.flags & FORGED) && id == SWORD ? 9 : 0);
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
        if (d < best && visibleSite(p.x, p.z, i)) {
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
    gainExperience(&g->p, xp);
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
            train(g, CRAFT, 5);
            g->save = 1;
            line = "Sun tea brewed. Press Down for a warm sip when you are hurt.";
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
            g->save = 1;
            line = "Planted! Come back in a minute or sleep until dawn.";
        } else if (p->crop == 3601 && p->herbs <= 96) {
            p->crop = 0;
            p->herbs += 3;
            train(g, CRAFT, 3);
            g->save = 1;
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
