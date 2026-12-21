#include "game.h"

// Holes punched through two surveying shutters meet on one square. A keeper
// may reset either rail without erasing light already stored under the floor.
const StarWell starWells[3] = {
    {4, 1, FIRED_GLASS, "Glass"}, {1, 4, FIRED_RIVER, "River"}, {2, 2, CATS_EYE, "The cat's eye"}};
int beamFire(unsigned w) {
    for (int i = 0; i < COUNT(starWells); i++)
        if (skyWheel(w, SKY_COL) == starWells[i].x && skyWheel(w, SKY_ROW) == starWells[i].z)
            return starWells[i].fire;
    return 0;
}
bool onAnvil(float x, float z) {
    return dist(x - sites[RISE_ANVIL].x, z - sites[RISE_ANVIL].z) < 1.51f;
}
bool skyBridge(unsigned w) {
    return (w & BOTH_WEST) == BOTH_WEST || (w & BOTH_EAST) == BOTH_EAST;
}

static bool match(int hand, int bite) {
    // A gold arrow at noon, a missing brass tooth in the southeast at
    // rest. Read the five-spoked plate from the stair, north at the top.
    return hand == 2 && bite == 7;
}
bool validSky(const Save *p) {
    unsigned w = p->skyworks;
    if (!(p->watch & ORDER_STAYED)) {
        return p->tracked != Q_ORBITS && !w && !inSkyworks(p->area);
    }
    if (!w)
        return !inSkyworks(p->area);
    if ((w & ~SKY_RECORDS) || !(w & SAW_ORRERY))
        return false;
    if (skyWheel(w, SKY_ROW) > 4 || skyWheel(w, SKY_COL) > 4)
        return false;
    if (!(w & SAW_CISTERN) &&
        (p->area == TIDE_GLASS || (w & (READ_TIDE | CATS_EYE | BOTH_WEST | (63u << SKY_COL)))))
        return false;
    if (!(w & SAW_RISE) && (p->area == EMBER_RISE || (w & (STORED_WIND | BOTH_EAST))))
        return false;
    if ((w & FIRED_LAMP) && !(w & FIRED_SMITH))
        return false;
    if (!(w & SAW_LOFT) && (p->area == POST_LOFT || (w & (READ_CRADLE | POST_OPEN))))
        return false;
    if ((w & READ_CRADLE) && !(w & CATS_EYE))
        return false;
    if ((w & SAW_LOFT) && !skyBridge(w))
        return false;
    if ((w & SKY_FOUR) != SKY_FOUR && (w & (FIRED_POST | (63u << SKY_HAND))))
        return false;
    return !(w & FIRED_POST) || match(skyWheel(w, SKY_HAND), skyWheel(w, SKY_BITE));
}

static void markFire(Game *g, unsigned bit, int xp) {
    if (g->p.skyworks & bit)
        return;
    g->p.skyworks |= bit;
    g->save = 1;
    if (xp > 0) {
        gainExperience(&g->p, xp);
        train(g, SORCERY, 6);
        g->vault.lit = bit;
        g->vault.chime = 100;
        g->sound = TRUE_NOTE;
    }
}

void vaultArrival(Game *g, int door, int dx, int dz) {
    const Site *s = sites + door;
    unsigned bit = s->area == ORRERY       ? SAW_ORRERY
                   : s->area == TIDE_GLASS ? SAW_CISTERN
                   : s->area == EMBER_RISE ? SAW_RISE
                   : s->area == POST_LOFT  ? SAW_LOFT
                                           : 0;
    float gap = door == TINY_BOOTS ? 2.82f : door == SUN_DAIS ? 2.79f : 3.13f;
    g->page = PLAY;
    enter(g, s->area, s->x + gap * dx, s->z + gap * dz);
    g->p.yaw = g->face = atan2f(dx, dz);
    if (s->area == ORRERY)
        g->pitch = door == SKY_STAIRS ? -.244f : .062f;
    if (door == SKY_STAIRS)
        g->p.yaw = -.154f;
    if (s->area == EMBER_RISE)
        g->pitch = door == RISE_OUT ? .047f : .315f;
    if (inMeridian(s->area)) {
        g->p.keeper |= SAW_HERON;
        g->pitch = s->area == MERIDIAN ? -.074f : .095f;
        leadQuest(g, Q_VESPER);
    }
    if (bit) {
        g->p.skyworks |= bit;
        leadQuest(g, Q_ORBITS);
    }
    g->target = nearest(g);
    note(g, places[s->area].name);
}
bool skyPass(const Game *g) {
    if (g->page != TALK || g->stories.mode)
        return false;
    if (g->p.area == ORRERY && g->dialog == SKY_DIAL)
        return g->p.skyworks & FIRED_POST;
    if (g->p.area == HOURWELL && (g->dialog == WING_SIGNAL || g->dialog == HORN_SIGNAL))
        return (g->p.keeper & HEARD_BOTH) && !(g->p.keeper & COURT_SIGNAL);
    return (g->p.area == GREAT_HALL && g->dialog == SUN_DAIS && (g->p.watch & ORDER_STAYED)) ||
           (g->p.area == WATCH_MESS && g->dialog == TINY_BOOTS && (g->p.skyworks & POST_OPEN));
}
void takeStair(Game *g) {
    if (!skyPass(g))
        return;
    if (g->p.area == HOURWELL) {
        visitWell(g);
        return;
    }
    if (g->dialog == SKY_DIAL)
        vaultArrival(g, DIAL_RETURN, 0, 1);
    else if (g->dialog == SUN_DAIS)
        vaultArrival(g, SKY_STAIRS, 0, 1);
    else
        vaultArrival(g, LOFT_LADDER, 0, -1);
    updateCamera(g, true);
    follow(g);
}

static void panelAt(Game *g, int id) {
    unsigned w = g->p.skyworks;
    SkyWork *v = &g->vault;
    v->ring = v->wrong = 0;
    v->help = false;
    v->hand = skyWheel(w, id == SKY_DIAL ? SKY_HAND : SKY_COL);
    v->bite = skyWheel(w, id == SKY_DIAL ? SKY_BITE : SKY_ROW);
    g->inspected = id;
    g->page = CLOCK_FACE;
    g->notice = 0;
    g->sound = UI;
}
static void detent(Game *g, int shift, int value) {
    unsigned w = g->p.skyworks;
    g->p.skyworks = (w & ~(7u << shift)) | ((unsigned)value << shift);
    if (w != g->p.skyworks)
        g->save = 1;
}
void turnSky(Game *g, Cmd c) {
    SkyWork *v = &g->vault;
    unsigned h = c.hit;
    bool dial = g->inspected == SKY_DIAL;
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h & Y) {
        v->help = !v->help;
        v->wrong = 0;
        g->sound = UI;
        return;
    }
    if (v->wrong > 0)
        --v->wrong;
    if (h & A) {
        g->page = PLAY;
        if (!dial) {
            bool col = g->inspected == TIDE_COLUMN;
            detent(g, col ? SKY_COL : SKY_ROW, col ? v->hand : v->bite);
            g->sound = GLASS_CALL;
            int kind = beamFire(g->p.skyworks);
            if (kind && !(g->p.skyworks & kind))
                note(g, "Step into the crossing light");
            else
                note(g, "The shutters hold");
        } else {
            detent(g, SKY_HAND, v->hand);
            detent(g, SKY_BITE, v->bite);
            if (!match(v->hand, v->bite)) {
                g->page = CLOCK_FACE;
                v->wrong = 108;
                g->sound = STEEL;
                return;
            }
            markFire(g, FIRED_POST, 40);
            g->sound = GUEST_CALL;
            g->dialog = SKY_DIAL;
            g->page = TALK;
            g->speaking = g->stories.mode = 0;
            snprintf(g->msg, sizeof g->msg,
                     "A brass wing opens. 'All carts down to the barley. Twelve guards with them.' "
                     "Under Last Watch, a little print. Three toes. One as long as my arm.");
        }
        return;
    }
    if (dial && (h & (UP | DOWN))) {
        v->ring ^= 1;
        v->wrong = 0;
        g->sound = UI;
        return;
    }
    int move = (h & RIGHT ? 1 : 0) - (h & LEFT ? 1 : 0);
    if (!dial && !move)
        move = (h & UP ? 1 : 0) - (h & DOWN ? 1 : 0);
    if (move) {
        int *pos = (dial ? v->ring : g->inspected == TIDE_ROW) ? &v->bite : &v->hand;
        int teeth = dial ? 8 : 5;
        *pos = (*pos + move + teeth) % teeth;
        v->wrong = 0;
        g->sound = GLASS_CALL;
    }
}

static bool holding(const Game *g) {
    return (g->p.skyworks & STORED_WIND) ||
           (g->shade.set && onAnvil(g->shade.foot.x, g->shade.foot.z));
}
const char *skyInteract(Game *g, int i) {
    SkyWork *v = &g->vault;
    unsigned w = g->p.skyworks;
    switch (i) {
    case SKY_STAIRS:
        vaultArrival(g, SUN_DAIS, -1, 0);
        break;
    case SKY_WEST:
        vaultArrival(g, TIDE_OUT, -1, 0);
        break;
    case SKY_EAST:
        vaultArrival(g, RISE_OUT, 1, 0);
        break;
    case TIDE_OUT:
        vaultArrival(g, SKY_WEST, 1, 0);
        break;
    case RISE_OUT:
        vaultArrival(g, SKY_EAST, -1, 0);
        break;
    case LOFT_LEFT:
        vaultArrival(g, TIDE_HATCH, 0, -1);
        break;
    case LOFT_RIGHT:
        vaultArrival(g, RISE_HATCH, 0, -1);
        break;
    case TIDE_HATCH:
    case RISE_HATCH:
        if (!skyBridge(w))
            return "Two locks share a wire. A stamp on the flap. 'Post resumes when one house "
                   "answers with both fires.'";
        if (i == TIDE_HATCH)
            vaultArrival(g, LOFT_LEFT, 1, 0);
        else
            vaultArrival(g, LOFT_RIGHT, -1, 0);
        break;
    case LOFT_LADDER:
        markFire(g, POST_OPEN, 0);
        vaultArrival(g, TINY_BOOTS, 0, -1);
        note(g, "Mail ladder open below the beds");
        break;
    case LOFT_CRADLE:
        if (!(w & CATS_EYE))
            return "The clasp is a little cat. On its nose, a bead of glass. A tag reads 'Leave me "
                   "in the very middle of the cistern.'";
        markFire(g, READ_CRADLE, 12);
        return "A rider's last letter. 'Mum, tell the others I'm walking down. My mount has taken "
               "my place. She won't let me stay.' A gold scale holds it shut.";
    case SKY_LOG:
        markFire(g, READ_SKY, 0);
        return "A drawing of a dragon taking the sunrise in her beak. The bite in the seal fits "
               "over the thumb of the smith. Under the drawing, 'Only one sun to share.'";
    case SKY_DIAL:
        if (w & FIRED_POST)
            return "'The riders went on foot.' Across the page, in the space where the last guard "
                   "should have signed, a print with three long toes.";
        if ((w & SKY_FOUR) != SKY_FOUR)
            return "Four dark rooms inside the ball. A river and a pane of glass to the west. A "
                   "hammer and a wick to the east. A wing folded over them all.";
        panelAt(g, i);
        break;
    case GLASS_STEP:
    case WAVE_STEP: {
        int bit = i == GLASS_STEP ? FIRED_GLASS : FIRED_RIVER;
        if (w & bit)
            return i == GLASS_STEP ? "The diamond is full of tiny scratches. A window held to the "
                                     "light every day, even when there wasn't any."
                                   : "Something far below is turning. I can feel the beat of a "
                                     "wheel in my heels.";
        if (beamFire(w) == bit)
            return "The light goes straight through me. I must stand still a moment. A shadow "
                   "might do it too.";
        return "Dull glass. Two grooves run straight through it. Can I get both shutters to shine "
               "here?";
    }
    case TIDE_TABLE:
        markFire(g, READ_TIDE, 0);
        return "Slide each shutter from its own wheel. Where the two lines cross, stand on the "
               "wave to store an hour in water. A diamond keeps one in glass.";
    case TIDE_ROW:
    case TIDE_COLUMN:
        panelAt(g, i);
        break;
    case RISE_ANVIL:
        if (w & STORED_WIND)
            return "A lead weight holds the bellows down. The brass doors up the stairs hang quite "
                   "still.";
        if (w & FIRED_SMITH)
            return "A line hammered across the plate. 'Look for the gaps in the wind. Or tie both "
                   "shutters with the high windlass.'";
        return "A boot print worked into the brass. Stand here and tap R1 to leave a shadow on the "
               "bellows. While it works, take a coal across the room.";
    case RISE_WIND:
        if (w & STORED_WIND)
            return "The windlass holds. No draught. A weight has taken the smith's place at the "
                   "bellows far below.";
        markFire(g, STORED_WIND, 0);
        g->guide = (GuidePath){0};
        g->sound = STEEL;
        note(g, "Wind stilled   /   Bellows held");
        break;
    case RISE_SPARK:
        if (w & FIRED_LAMP)
            return "A silver thread of flame runs all the way up the stairs. The forge is feeding "
                   "the lamp.";
        if (!(w & FIRED_SMITH) && !holding(g))
            return "The coals are cold. Leave a shadow on the brass plate opposite. Or wind up the "
                   "weights on the top floor.";
        markFire(g, FIRED_SMITH, 14);
        v->coal = 1;
        g->sound = TRUE_NOTE;
        note(g, (w & STORED_WIND) ? "Carry the coal to the lamp" : "Keep clear of the wind");
        break;
    case RISE_WICK:
        if (w & FIRED_LAMP)
            return "A shadow on the ceiling. A smith with a sore thumb, reaching up to hold the "
                   "edge of the sky.";
        if (!v->coal)
            return "An empty cup. The wick inside smells of oranges. 'Bring a live coal up the "
                   "stairs.'";
        markFire(g, FIRED_LAMP, 16);
        v->coal = 0;
        note(g, "The lamplighter answers");
        break;
    }
    return NULL;
}

void vaultStep(Game *g) {
    Save *p = &g->p;
    SkyWork *v = &g->vault;
    unsigned w = p->skyworks;
    if (inMeridian(p->area)) {
        heronStep(g);
        return;
    }
    if (v->chime)
        --v->chime;
    if (p->area == TIDE_GLASS) {
        int bit = beamFire(w);
        float x = starX(skyWheel(w, SKY_COL)), z = starZ(skyWheel(w, SKY_ROW));
        bool on = dist(p->x - x, p->z - z) < 1.09f && !g->y;
        bool shadow = g->shade.set && dist(g->shade.foot.x - x, g->shade.foot.z - z) < 1.09f;
        if (!(bit && !(w & bit) && (on || shadow))) {
            v->touch = 0;
            return;
        }
        if (++v->touch == WELL_TICKS) {
            markFire(g, bit, bit == CATS_EYE ? 0 : 15);
            g->sound = GLASS_CALL;
            impact(g, x, z, .18f, 0xffda73, 1);
            note(g, bit == CATS_EYE      ? "A little cat opens one eye"
                    : bit == FIRED_GLASS ? "The glass worker answers"
                                         : "The river keeper answers");
        }
    } else if (p->area == EMBER_RISE) {
        if (v->gust > 0)
            --v->gust;
        if (v->coal && !(w & STORED_WIND) &&
            ((fabsf(p->z + 1) < .65f && p->x > -2.5f) ||
             (fabsf(p->z - 5.5f) < .65f && p->x < 2.5f))) {
            v->coal = 0;
            v->gust = 78;
            g->sound = STEEL;
            note(g, "Out! Try the gaps or the windlass");
        }
    }
}
