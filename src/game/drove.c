#include "game.h"

// Len is often busy with the village. Anyone may read the board and
// take this walk, including travelers who have never met the shepherd.
bool droveOpen(const Save *p) {
    (void)p;
    return true;
}
bool validDrove(const Save *p) {
    unsigned k = p->drove;
    if (!k)
        return p->area != TOOTH_GAP && (p->tracked != Q_TEETH || hasLead(p, Q_TEETH));
    if ((k & ~DROVE_RECORD) || !(k & DROVE_HEARD))
        return false;
    if ((k & DROVE_PIN) && (!(k & DROVE_REED) || (k & DROVE_SILENT)))
        return false;
    if ((k & DROVE_OPEN) && !(k & (DROVE_PIN | DROVE_SILENT)))
        return false;
    return !(k & DROVE_LOWER) || (k & DROVE_OPEN);
}

const Chapter *droveChapter(const Save *p) {
    static const Chapter path[] = {
        {1, {0, DROVE_SIGN, "Red gate west of Reed's lamp"},
         "Len can hear a wolf in the grass. The sheep keep trying to get closer.",
         "From Brindlewick go past the rabbit's lamp. Read the red sign with A."},
        {1, {0, WIND_REED, "Listen at the bent pipe"},
         "The gate thinks something wants the sheep. Where is that noise coming from?",
         "Try the pipe on the left, behind gold. Or face the watch across the line."},
        {1, {0, WIND_REED, "Turn the four bends"},
         "A cracked whistle howls in the wind. Send the air round it to the little bell.",
         "At the pipe, follow the air from the feather. Or cross gold for the watch."},
        {1, {0, HERD_GATE, "Swing the striped gate"},
         "All quiet. Two paths, one flock. Len will follow their tracks.",
         "Stay behind gold and press A at the stripes. Choose a path for the sheep."},
        {0, {0, -1, "The high grass"},
         "The flock went up to the ridge. Above the grass the sheep look like sails.",
         "Walk west of the rabbit's lamp in Brindlewick. Ring the gate for the flock."},
        {0, {0, -1, "The spring path"},
         "The flock went down to water. The white stones have little black knees.",
         "Walk west of the rabbit's lamp in Brindlewick. Ring the gate for the flock."}
    };
    unsigned k = p->drove;
    // The book and the star remember the unfinished work inside.
    // Only the next step should change when walking out to Brindlewick.
    if (k & DROVE_OPEN)
        return path + 4 + !!(k & DROVE_LOWER);
    if (!(k & DROVE_HEARD))
        return path;
    return path + (k & (DROVE_SILENT | DROVE_PIN) ? 3 : k & DROVE_REED ? 2 : 1);
}
const Task *droveTask(const Save *p, int quest) {
    if (quest != Q_TEETH || (p->drove & DROVE_OPEN))
        return NULL;
    static const Task gate = {0, DROVE_SIGN, "A at the red gate for the gap"};
    if (p->area == TOOTH_GAP)
        return &droveChapter(p)->task;
    if (p->area != FIELD)
        return roadTo(p->area, FIELD);
    return p->drove & DROVE_HEARD ? &gate : &droveChapter(p)->task;
}
const char *droveHint(const Save *p, int quest) {
    if (quest != Q_TEETH)
        return NULL;
    if (p->area != TOOTH_GAP && (p->drove & (DROVE_HEARD | DROVE_OPEN)) == DROVE_HEARD)
        return p->drove & (DROVE_SILENT | DROVE_PIN)
                   ? "Go in west of Reed's lamp. Swing the striped gate behind gold."
                   : "Go in west of Reed's lamp. Try the pipe on the left, behind gold.";
    return droveChapter(p)->hint;
}
const char *droveAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (site != SHEPHERD || !(p->drove & DROVE_OPEN) || p->tracked != Q_TEETH ||
        !(p->flags & REED))
        return NULL;
    if (p->drove & DROVE_LOWER)
        return "They all went down for a drink. The little one thought it had a twin. Tried to take its reflection a mouthful of grass.";
    return "Eleven white sails up on that ridge. Reed keeps getting up on her back feet to count them. Makes twelve if she sees her own tail.";
}

static void readGate(Game *g, int mode) {
    g->haul = (Haul){.mode = mode};
    g->page = HAUL_PAGE;
    g->sound = UI;
    g->notice = 0;
}

const char *droveVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->drove;
    switch (site) {
    case DROVE_SIGN:
        if (!(k & DROVE_HEARD)) {
            p->drove |= DROVE_HEARD;
            suggestQuest(g, Q_TEETH);
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER beyond the gold line. Three iron shepherds. No need to fight. Try the bent pipe on the near bank. Press A here again to go in.   - Len";
        }
        if (g->timed || runningCourse(p->riding))
            return "Finish the ride first. The sheep can wait.";
        // Reading alone leaves the player's errand intact. On a deliberate
        // second press take up this invitation under the ordinary rules.
        leadQuest(g, Q_TEETH);
        vaultArrival(g, DROVE_OUT, 0, 1);
        wakeWatch(g);
        g->pitch = .06f;
        note(g, k & DROVE_OPEN ? "The Tooth Gate   /   All quiet" :
                k & (DROVE_PIN | DROVE_SILENT) ? "Swing the striped gate" :
                "Danger past the gold line");
        return NULL;
    case DROVE_OUT:
        vaultArrival(g, DROVE_SIGN, 1, -1);
        note(g, "Brindlewick   /   Back on the lane");
        return NULL;
    case DROVE_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A patch of warm grass flattened into the shape of a shepherd. Health, stamina and mana restored.";
    case WATCH_MARK:
        return k & (DROVE_SILENT | DROVE_PIN)
                   ? "Inside the hurdle, a row of tiny marks. One for each lamb brought home."
                   : "Go round Wattle's shield. Step off Sower's line. When the brass ring passes to Hook, hit Hook before the swing. Get back behind gold to rest.";
    case WIND_REED:
        if (k & (DROVE_PIN | DROVE_SILENT))
            return k & DROVE_PIN ? "There. The wind is ringing the little bell." : "A split in the whistle. The wind howls through it like a hungry wolf.";
        if (!(k & DROVE_REED)) {
            p->drove |= DROVE_REED;
            g->save = 1;
            return following(p, HARE)
                ? "Reed puts one paw over the crack. The wolf stops howling. It's the WIND. Press A here to send it round to the little bell."
                : "You put a thumb over the crack. The wolf stops howling. It's the WIND. Press A here to send it round to the little bell.";
        }
        readGate(g, BEND_PIPE);
        return NULL;
    case HERD_GATE:
        if (!(k & (DROVE_SILENT | DROVE_PIN)))
            return "The catch jumps every time the wind howls. Try the bent pipe on the left. Or cross the gold line and face the watch.";
        if (k & DROVE_OPEN) {
            if (g->reedWatch.sheep)
                return k & DROVE_LOWER ? "Eleven through the gate. At the spring they'll count twenty-two, if you count reflections."
                                       : "Eleven up to the ridge. Ten with their noses in the grass, one with a geranium in its teeth.";
            g->reedWatch.sheep = -2 * FLOCK_TICKS;
            g->sound = BELL;
            note(g, k & DROVE_LOWER ? "Down to the spring" : "Up to the ridge");
        } else
            readGate(g, TAKE_FLOCK);
    }
    return NULL;
}

// The feather feeds the lower left corner from the west. Follow the air,
// marking each elbow it can pass. Elbows never branch. Four steps suffice
// even if the player makes a closed loop elsewhere on the board.
int breathPath(const Haul *w) {
    int ports[4], x = 0, y = 1, from = 3, passed = 0;
    for (int i = 0; i < 4; ++i)
        ports[i] = (1 << w->turn[i]) | (1 << ((w->turn[i] + 1) & 3));
    for (int i = 0; i < 4; ++i) {
        int at = y * 2 + x, bit = 1 << at;
        if (!(ports[at] & (1 << from)) || (passed & bit))
            break;
        passed |= bit;
        int to = w->turn[at] == from ? (from + 1) & 3 : w->turn[at];
        if (at == 3 && to == 1)
            return passed | 16;
        x += (to == 1) - (to == 3);
        y += (to == 2) - (to == 0);
        if ((unsigned)x > 1 || (unsigned)y > 1)
            break;
        from = (to + 2) & 3;
    }
    return passed;
}

void gateInput(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    if ((h & B) || p->area != TOOTH_GAP || inDanger(p)) {
        g->page = PLAY;
        return;
    }
    if (w->mode == BEND_PIPE && !(p->drove & (DROVE_PIN | DROVE_SILENT))) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            w->row = (h & (UP | DOWN) ? (w->row % 2) + 2 * !!(h & DOWN)
                                       : (w->row & 2) + !!(h & RIGHT));
            g->sound = UI;
        } else if (h & Y)
            w->score ^= 1;
        else if (h & A) {
            w->turn[w->row] = (w->turn[w->row] + 1) & 3;
            g->sound = WOOD_HIGH;
            if (breathPath(w) & 16) {
                p->drove |= DROVE_PIN;
                g->save = 1;
                g->page = PLAY;
                wakeWatch(g);
                g->sound = BELL;
                note(g, "A bell, not a howl!   /   Swing the gate");
            }
        }
        return;
    }
    if ((w->mode == TAKE_FLOCK || w->mode == CHECK_FLOCK) && (p->drove & (DROVE_PIN | DROVE_SILENT)) &&
        !(p->drove & DROVE_OPEN)) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            w->row = !!(h & (DOWN | RIGHT));
            w->mode = TAKE_FLOCK;
            g->sound = UI;
        } else if (h & A) {
            if (w->mode == TAKE_FLOCK) {
                w->mode = CHECK_FLOCK;
                g->sound = UI;
                return;
            }
            int xp = p->xp;
            p->drove |= DROVE_OPEN | (w->row ? DROVE_LOWER : 0);
            gainExperience(p, 70);
            g->save = 1;
            g->reedWatch.sheep = FLOCK_TICKS;
            g->sound = BELL;
            char line[72];
            if (p->xp != xp)
                snprintf(line, sizeof line, "The Tooth Gate   /   +%d XP", p->xp - xp);
            else
                snprintf(line, sizeof line, "The Tooth Gate   /   Sheep through");
            note(g, line);
            g->page = PLAY;
        }
        return;
    }
    g->page = PLAY;
}
