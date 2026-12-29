#include "roadtime.h"

bool lightOpen(const Save *p) {
    return p->lateCart & AVIS_HOME;
}

// Pictures come from people the traveler can actually know. New choices
// may arrive long after the first trip, and can still go on either lamp.
bool lightKnown(const Save *p, int shape) {
    switch (shape) {
    case TIN_CUP:
    case TIN_CRESCENT:
    case TIN_MITT: return true;
    case TIN_WHEEL: return p->wheel & GOODS_IN;
    case TIN_DUCK: return p->lid & MARN_FED;
    case TIN_LOAF: return (p->palace & DAWN_PLATE) && (p->palace & STREET_FIRES);
    case TIN_PAIR: return (p->palace & DAWN_PLATE) && (p->palace & WATCHED_FIRE);
    default: return false;
    }
}
const char *cutoutName(int shape) {
    static const char *const names[CUTOUTS] = {
        "Plain glass", "Cup", "Moon", "Mitten", "Wheel", "Duck", "Loaf", "Two lamps"
    };
    return names[shape];
}
const char *cutoutMaker(int shape) {
    static const char *const lines[CUTOUTS] = {
        "Dinah has left a slot for a piece of tin.",
        "Marn drew round her smallest cup. It holds a pint.",
        "Avis cut this with her good sewing scissors.",
        "Dinah's red mitten. She kept the pin holes for stars.",
        "Jemima's wheel, all the way back to market.",
        "Pip drew a duck in the steam on Marn's lid.",
        "Winnow sent bread on the cart of warm bricks.",
        "At the tower, a lamp for each watcher."
    };
    return lines[shape];
}
bool validLights(const Save *p) {
    unsigned k = p->roadLamps;
    if (p->tracked == Q_RUFUS && (!lightOpen(p) || (!k && !hasLead(p, Q_RUFUS))))
        return false;
    if (!k)
        return true;
    if (!lightOpen(p) || (k & ~WINDOW_BITS) || !(k & (LAMP_PASSED | LAMP_AGREED)))
        return false;
    int a = windowSign(k, 0), b = windowSign(k, 1);
    if ((a || b) && !(k & LAMP_AGREED))
        return false;
    if ((k & (NIGHT_RUN | RUFUS_EAST)) && !bothSigns(k))
        return false;
    return (!a || lightKnown(p, a)) && (!b || (lightKnown(p, b) && a != b));
}

const Chapter *lightChapter(const Save *p) {
    static const Chapter invite[] = {
        {1, {0, KETTLE_LIGHT, "Read the lamp by Marn"},
         "Rufus will take people home for nothing. There's just one thing about driving at night.",
         "South of the Kettle in Brindlewick, find a lamp tied with wool. Press A to read Rufus's note."},
        {1, {0, BELLWATER_LIGHT, "Find Hettie's lamp"},
         "Hettie has a note for you from one of the night drivers. It's pinned to a lamp.",
         "Look north of the inn in Bellwater. Press A at the tall lamp tied with wool."},
    };
    static const Chapter tin[] = {
        {1, {0, KETTLE_LIGHT, "Hang a sign by Marn"},
         "Dinah has made a lamp for each inn. Choose a different picture for each one.",
         "Press A at the tall lamp just south of the Kettle in Brindlewick. Pick a sign and press A."},
        {1, {0, BELLWATER_LIGHT, "Hang a sign by Hettie"},
         "Rufus needs to tell the inns apart. Give Hettie's lamp a picture of its own.",
         "Press A at the tall lamp just north of Bellwater inn. Pick a sign and press A."},
    };
    static const Chapter ride[] = {
        {1, {0, KETTLE_LIGHT, "Ride to Bellwater"},
         "Both lamps have faces. Rufus wants you beside him on the first run.",
         "A at the lamp south of the Kettle. Choose Hettie's sign. You can wait for dark there."},
        {1, {0, BELLWATER_LIGHT, "Ride to Brindlewick"},
         "Both lamps have faces. Rufus wants you beside him on the first run.",
         "A at the lamp north of Hettie's inn. Choose Marn's sign. You can wait for dark there."},
    };
    static const Chapter home =
        {0, {0, -1, "A seat beside Rufus"},
         "Rufus drives the night cart between the two inns. There's room for you on the box.",
         "Use either tall lamp for a free ride or to change a sign. No fare, even on market days."};
    unsigned k = p->roadLamps;
    int east = p->area == BELLWATER;
    if (k & NIGHT_RUN)
        return &home;
    if (!(k & LAMP_AGREED))
        return invite + east;
    if (bothSigns(k))
        return ride + east;
    return tin + (windowSign(k, east) ? !east : east);
}

const Task *lightTask(const Save *p, int quest) {
    if (quest != Q_RUFUS || !lightOpen(p) || (p->roadLamps & NIGHT_RUN))
        return NULL;
    const Task *goal = &lightChapter(p)->task;
    int area = sites[goal->site].area;
    return p->area == area ? goal : roadTo(p->area, area);
}
const char *lightHint(const Save *p, int quest) {
    return quest == Q_RUFUS && lightOpen(p) ? lightChapter(p)->hint : NULL;
}
const char *lightAsk(Game *g, int site) {
    const Save *p = &g->p;
    if (p->tracked != Q_RUFUS || !lightOpen(p) || (site != INNKEEPER && site != HETTIE))
        return NULL;
    int east = site == HETTIE;
    // Keep the first meeting, keys, sale and opening directions with
    // the innkeeper. Marn must be able to offer her ordinary dawn help.
    if ((east && (!(p->inn & MET_HETTIE) || !(p->inn & INN_OPENED) || dinahVisiting(p))) ||
        (!east && needsDawn(p)))
        return NULL;
    unsigned k = p->roadLamps;
    if (k & NIGHT_RUN)
        return east ? "He comes for the last two laundry girls now. They used to walk back in the dark, heels in their hands."
                    : "You should see the inn come closing time. Everybody getting their coats and asking, 'Has he lit the lamp?'";
    if (bothSigns(k))
        return "Try it out. Go to the tall lamp. Pick the picture from the other inn and ring for the cart.";
    if (windowSign(k, east))
        return east ? "That's one up. Go west to Brindlewick. Marn has the other lamp, just south of her."
                    : "Go east to Bellwater now. Find the lamp a few steps north of Hettie's inn.";
    return "See that lamp with the tall roof? That's where you can put in a picture.";
}

// The bench at the third bowl belongs to Avis. The invitation on the
// glass belongs to Rufus and the tinsmithing bench belongs to Dinah.
const char *lightAtTable(const Save *p) {
    unsigned k = p->lateCart, r = p->roadLamps;
    if (dinahVisiting(p))
        return "Avis pats the empty place. 'Dinah's at the inn in Bellwater. Hettie sent a note. Needs her for something small and round.'";
    if (p->turn & DRY_WALK)
        return "Avis sets a place for Corin. 'He cooks all night under that roof. Somebody ought to cook for him.'";
    if (p->turn & MAIL_COACH)
        return "Avis turns a glass over in her hands. 'Olwen made it out of a cracked window. It still lets the light in.'";
    if (r & NIGHT_RUN)
        return passengerRoute(k, 2) == VIA_GUARD
            ? "Avis has marked out a ring of white stones. 'Just like yours. Even in fog he can see where to pull in. Stay for supper?'"
            : "Avis has put a little shutter on her lamp. Three clicks. An answer from up the road. 'He's coming for me. Save you a seat?'";
    if (r & LAMP_AGREED)
        return bothSigns(r)
            ? "Two paper lanterns hang from Avis's spoon. 'They work! Try the cart from either inn. Sit up front for me.'"
            : "Avis holds a rag round Dinah's thumb. 'Tin's sharp. Will you hang those signs for us? Marn in town and Hettie in Bellwater.'";
    if (r & LAMP_PASSED)
        return "Avis makes room. 'Heard you'd other plans. The two lamps can wait. Have some pie. No strings.'";
    if (k & AVIS_WAIT)
        return "Avis tips the bench up. 'You told us to wait where it was dry. Rufus left you a note by Marn's lamp in town.'";
    if (k & AVIS_DAWN)
        return "Avis dozes until the spoons come out. 'It was a long night. Rufus left you a note on the lamp just south of the Kettle.'";
    if (passengerRoute(k, 2) == VIA_GUARD)
        return "Avis puts her lamp between your boots. 'I saw you in that circle. Aimed for you. Try Marn's lamp now. There's a note.'";
    return "Avis tucks the rug in. 'Such a little noise when the last pin fell. Rufus left you a note on the lamp south of the Kettle.'";
}

const char *lightVoice(const Save *p, int east) {
    unsigned r = p->roadLamps, k = p->lateCart;
    if (!(r & LAMP_AGREED)) {
        if (r & LAMP_PASSED)
            return r & LAMP_DAWN
                ? "I've been practising on the moon since you went. Only trouble is, the moon keeps moving."
                : "You said to leave it. That's all right. If you've a minute now, try these against the sky.";
        if (k & AVIS_DAWN)
            return "It was light by the time I was safe. What about the next night? Every window looks the same to me.";
        return passengerRoute(k, 1) == VIA_GUARD
            ? "I steered by the sound of your fight. It's very quiet between the inns. I need something I can see."
            : "I could see the holes in the shutter right through the rain. Reckon that would work on a lamp?";
    }
    if (!(r & NIGHT_RUN) && (r & LAMP_DAWN))
        return "The first bird's been and gone. I've kept your place on the box. We'll try again at dark.";
    if (p->turn & MAIL_COACH)
        return east ? "Corin brings the glass by day. I take the empty crates back. They rattle like a coach full of bones."
                    : "That day coach is quick. I still take the slow ones. They tell the best stories.";
    if (p->turn & DRY_WALK)
        return east ? "Smell that? Corin's supper. I stop under the roof for a bowl on the way home."
                    : "Olwen sewed this patch. Same stuff as the roof at Hares' Turn. I'm dry on one shoulder.";
    if (r & NIGHT_RUN)
        return east ? "Two for the mill and a basket that makes a little mewing noise. Coming?"
                    : "The last passenger went to sleep. Took her right to her own door. Mind the blanket.";
    if (!bothSigns(r))
        return east ? "I can pick this one out. Still need a sign by Marn, in Brindlewick to the west."
                    : "One up. The other lamp is by Hettie's inn in Bellwater. East along the road.";
    return passengerRoute(k, 1) == VIA_GUARD
        ? "I'd like you beside me on the first run. Just till we can see the other light. Leave your sword put away."
        : "Look through the tin. All those little holes, and not a drop getting in. Will you come with me?";
}

// Only one Rufus. The first lamp he tried is where he'll wait until
// called. The end of each journey becomes the next waiting place.
int lightDriver(const Save *p, int east) {
    unsigned k = p->roadLamps;
    if (!windowSign(k, east))
        return -1;
    return !bothSigns(k) || !!(k & RUFUS_EAST) == east ? 1 : -1;
}
static int nextTin(const Save *p, int used, int at, int step) {
    // Three stencils are always available. No selection can use both lamps.
    for (int i = 0; i < CUTOUTS; i++) {
        at = (at + CUTOUTS + step) % CUTOUTS;
        if (at != used && lightKnown(p, at))
            return at;
    }
    return TIN_CUP;
}
static void lampPage(Game *g, int mode) {
    int east = g->p.area == BELLWATER;
    g->haul = (Haul){.mode = mode};
    if (mode == LIGHT_CUT) {
        int on = windowSign(g->p.roadLamps, east);
        g->haul.row = on ? on : nextTin(&g->p, windowSign(g->p.roadLamps, !east), 0, 1);
    }
    g->page = HAUL_PAGE;
    g->notice = 0;
    g->sound = UI;
}

const char *lightVisit(Game *g, int site) {
    const Save *p = &g->p;
    if (!lightOpen(p) || (site != KETTLE_LIGHT && site != BELLWATER_LIGHT) || p->area != sites[site].area)
        return NULL;
    if (g->timed || runningCourse(p->riding))
        return "Finish the ride first. The night cart will wait.";
    unsigned k = p->roadLamps;
    lampPage(g, !(k & LAMP_AGREED) ? LIGHT_OFFER :
                windowSign(k, site == BELLWATER_LIGHT) ? LIGHT_BENCH : LIGHT_CUT);
    return NULL;
}

static void hangTin(Game *g, int east, int tin) {
    unsigned *k = &g->p.roadLamps;
    int unit = east ? AT_BELLWATER : AT_KETTLE;
    int old = windowSign(*k, east);
    if (old != tin) {
        if (!old && windowSign(*k, !east) && !east)
            *k |= RUFUS_EAST;
        *k = (*k & ~(7u * unit)) | (unsigned)(unit * tin);
        g->save = 1;
    }
    lampPage(g, LIGHT_BENCH);
    g->haul.score = old != tin;
    g->sound = CHIME;
}

static void takeCart(Game *g, int east) {
    Save *p = &g->p;
    const Site *s = &sites[east ? KETTLE_LIGHT : BELLWATER_LIGHT];
    bool first = !(p->roadLamps & NIGHT_RUN);
    int xp = p->xp;
    if (!roadNight(localMinute(p)))
        passTime(p, ticksToMinute(p, 18 * 60));
    passTime(p, CART_MINUTES * MINUTE_TICKS);
    if (first)
        gainExperience(p, 60);
    p->roadLamps |= NIGHT_RUN;
    if (east)
        p->roadLamps &= ~RUFUS_EAST;
    else
        p->roadLamps |= RUFUS_EAST;
    // A single checkpoint on the far side. Skipping the animation,
    // leaving the welcome screen or reloading never runs the fare again.
    dismount(g);
    enter(g, s->area, s->x - .95f, s->z + (east ? -1.63f : 1.63f));
    p->yaw = g->face = east ? .09f : PI;
    g->pitch = .072f;
    lampPage(g, LIGHT_CART);
    g->haul.xp = p->xp - xp;
    g->haul.score = first;
    g->sound = TONE_LOW;
}

void lightInput(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    unsigned k = p->roadLamps;
    int east = p->area == BELLWATER;
    if (w->mode == LIGHT_CART) {
        if (w->age >= CART_RIDE || (h & (A | B | SELECT | START))) {
            w->mode = LIGHT_WELCOME;
            w->age = 0;
            g->sound = BELL;
        } else if (w->age % 24 == 10)
            g->sound = w->age % 48 == 10 ? TONE_MIDDLE : TONE_LOW;
        return;
    }
    if (h & (B | SELECT | START)) {
        if (w->mode == LIGHT_CALL || (w->mode == LIGHT_CUT && windowSign(k, east)))
            lampPage(g, LIGHT_BENCH);
        else {
            g->page = PLAY;
            g->sound = UI;
        }
        return;
    }
    if (!h)
        return;
    if (w->mode == LIGHT_WELCOME) {
        if (h == A) {
            g->page = PLAY;
            g->sound = UI;
        }
    } else if (w->mode == LIGHT_OFFER) {
        if (h & (UP | DOWN | LEFT | RIGHT)) {
            w->row = !!(h & (DOWN | RIGHT));
            g->sound = UI;
        } else if (h == A) {
            if (w->row) {
                g->page = PLAY;
                p->roadLamps |= LAMP_PASSED;
                note(g, "Rufus will keep the tin for you.");
                g->sound = UI;
            } else {
                p->roadLamps |= LAMP_AGREED;
                leadQuest(g, Q_RUFUS);
                lampPage(g, LIGHT_CUT);
            }
            g->save |= k != p->roadLamps;
        }
    } else if (w->mode == LIGHT_BENCH) {
        if (h == Y)
            lampPage(g, LIGHT_CUT);
        else if (h == X && !(k & NIGHT_RUN)) {
            trackQuest(g, Q_RUFUS);
            g->page = PLAY;
            g->save = 1;
            g->sound = CHIME;
            note(g, "Following   /   A Light for Rufus");
        } else if (h == A && bothSigns(k)) {
            lampPage(g, LIGHT_CALL);
            // Start with the sign in front of us. Returning customers
            // already know the call but still confirm the trip and wait.
            g->haul.row = windowSign(k, k & NIGHT_RUN ? !east : east);
        }
    } else if (h & (LEFT | RIGHT | UP | DOWN)) {
        int step = h & (LEFT | UP) ? -1 : 1;
        // For a call every stencil is possible, including the local one.
        int used = w->mode == LIGHT_CUT ? windowSign(k, !east) : NO_CUTOUT;
        w->row = nextTin(p, used, w->row, step);
        w->score = 0;
        g->sound = UI;
    } else if (w->mode == LIGHT_CUT) {
        if (h == A)
            hangTin(g, east, w->row);
    } else if (w->mode == LIGHT_CALL) {
        if (h == Y)
            w->turn[0] ^= 1;
        else if (h == A) {
            if (w->row == windowSign(k, !east))
                takeCart(g, east);
            else {
                w->score = 1;
                g->sound = TONE_LOW;
            }
        }
    }
}
