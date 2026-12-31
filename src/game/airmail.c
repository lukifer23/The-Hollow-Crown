#include "game.h"

const Perch perches[PERCHES] = {
    [PEAR_WATCH] = {{-49, 28, -12}, "Frost Orchard", 0x89ffc7},
    [TWIN_MILLS] = {{46, 21, -25}, "The Twin Mills", 0xff855a},
    [GOLD_ROOST] = {{51, 35, 43}, "The Gilded Nest", 0xffd75e},
    [SKY_HEARTH] = {{-24, 45, 62}, "The First Hearth", 0x90dafa},
    [WIND_DOOR] = {{0, 14, -72}, "South Gate", 0xf1edcf},
};
// The seal order deliberately differs from the order on the flight chart.
const Letter letters[POST_BAG] = {
    {"A pinch of flour",
     "To my little brother. The sun has gone. Take the sails off one mill for blankets. Leave the "
     "other one turning. We still need bread.  - Tess",
     "A scrap of red cloth tumbles free. On it, one word stitched in a child's careful hand. Warm.",
     TWIN_MILLS},
    {"A tiny scale",
     "For the keepers of the brass eggs. The tax men are coming. Let the little ones out under "
     "cover of night. Tell them to fly low.  - Linn",
     "From inside the empty shells, a choir of tiny voices. We made it! We made it to the sea!",
     GOLD_ROOST},
    {"A white blossom",
     "Gran, the emperor is counting our fires. Hide a spark in every third pear. He never looks up "
     "into the branches.  - Moss",
     "A silver pear opens like a lantern. An old voice laughs. I hid one in every pear, dear.",
     PEAR_WATCH},
};

const char *firstLightStory(const Save *p) {
    if (p->secondFire)
        return "We put the sun to bed so the emperor could never take it. You found Wick's fire "
               "too! Listen. The two are singing together.";
    return "We put the sun to bed so the emperor could never take it. Another fire sleeps "
           "in the oldest tree in Blackroot.";
}

const Chapter *skyChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, AERIE, "Wake the dragon post"},
         "Yara found three letters in a bag of snow. The addresses have washed away. Their seals "
         "are still bright.",
         "Follow Three Little Suns in the White Spine. Ring the gong and visit the brass sun on "
         "the north ridge."},
        {2,
         {0, AERIE, "Meet Rime at the sun door"},
         "A great wing brushes the gate of the wind sanctuary. Rime knows the way to the last "
         "homes above the clouds.",
         "Head for the north ridge above Mirror Lake. Ask Rime for a ride at the brass sun."},
        {4,
         {0, -1, "Deliver three lost letters"},
         "There were people living here when the sky went dark. Something of them is still "
         "listening at each of the post bells.",
         "X opens the letters. Y shows an address. Choose a post on the map. Fly forward and use A "
         "above its bell."},
        {8,
         {0, -1, "Light the First Hearth"},
         "Three replies, each with a spark of warmth. Carry them to the hearth at the highest "
         "point in the Kite Sea.",
         "Pin the First Hearth on the northern rim of the map. Press A when you see the blue "
         "brazier."},
        {0,
         {0, -1, "First fire lit"},
         "When the emperor tried to take every fire, the keepers put the sun to bed. The oldest "
         "tree in Blackroot kept the next flame.",
         "Return to the sanctuary whenever you want to fly again. Look between the islands for "
         "twelve blue feathers."}};
    if (p->firstFire)
        return pages + 4;
    if (!(p->snow & RANG_GONG))
        return pages;
    if (p->area != KITE_SEA)
        return pages + 1;
    return pages + (p->sent == ALL_SENT ? 3 : 2);
}
bool skyValid(const Save *p) {
    if ((p->area == KITE_SEA || p->firstFire || p->sent || p->feathers) && !(p->snow & RANG_GONG))
        return false;
    if (p->firstFire && p->sent != ALL_SENT)
        return false;
    if (p->area != KITE_SEA)
        return !p->altitude;
    return isfinite(p->x) && isfinite(p->z) && dist(p->x, p->z) <= FLIGHT_LIMIT + .004f &&
           p->altitude <= FLIGHT_TOP * 1000 && p->altitude >= 1000 * cloudFloor(p->x, p->z) - 2;
}

int postAt(const Save *p) {
    if (p->area != KITE_SEA)
        return -1;
    for (int i = 0; i < PERCHES; i++) {
        SkyPoint where = perches[i].sky;
        if (dist(where.x - p->x, where.z - p->z) < 13 && p->altitude <= 1000 * (where.y + 11))
            return i;
    }
    return -1;
}

int blueFeathers(const Save *p) {
    int n = 0;
    for (int i = 0; i < PLUMES; ++i)
        n += (p->feathers >> i) & 1;
    return n;
}

static int nextStop(const Save *p) {
    if (p->firstFire)
        return WIND_DOOR;
    int best = SKY_HEARTH;
    float distance = 999;
    for (int i = 0; i < POST_BAG; ++i) {
        if (p->sent & (1 << i))
            continue;
        SkyPoint pos = perches[i].sky;
        float d = dist(p->x - pos.x, p->z - pos.z);
        if (d < distance) {
            distance = d;
            best = i;
        }
    }
    return best;
}

void inviteRide(Game *g) {
    g->page = AIRMAIL;
    g->flight = (Flight){.card = WIND_READY};
    g->speaking = 0;
    g->notice = 0;
    g->sound = BELL;
}
void skyResume(Game *g) {
    g->flight = (Flight){.altitude = .001f * g->p.altitude, .goal = nextStop(&g->p)};
    g->pitch = .238f;
    g->target = -1;
}
void flyHome(Game *g) {
    g->p.altitude = 0;
    enter(g, SPINE, 0, 59.2f);
    g->face = g->p.yaw = PI;
    g->flight = (Flight){0};
    g->page = PLAY;
    g->target = nearest(g);
    updateCamera(g, true);
    note(g, "Back at the Sanctuary of the Wind");
}
static void launch(Game *g) {
    enter(g, KITE_SEA, 0, -58);
    trackQuest(g, Q_SKY);
    g->p.altitude = 19200;
    skyResume(g);
    g->flight.takeoff = 56;
    g->page = PLAY;
    g->sound = BELL;
}

// A may open the bag at a post or in open air. Only a matching address
// commits a delivery, so a guess can never discard a quest item.
void checkMail(Game *g, bool read) {
    Save *p = &g->p;
    Flight *f = &g->flight;
    int post = postAt(p);
    f->reveal = f->wrong = false;
    if (!read && post == WIND_DOOR) {
        f->card = GATE_RETURN;
    } else if (!read && post == SKY_HEARTH) {
        if (p->sent != ALL_SENT) {
            note(g, "The hearth needs three replies");
            return;
        }
        if (!p->firstFire) {
            p->firstFire = 1;
            gainExperience(p, 45);
            train(g, EXPLORING, 9);
            g->save = 1;
            f->goal = WIND_DOOR;
            f->petals = 66;
        }
        f->card = FIRST_LIGHT;
    } else {
        f->card = read || post < 0 ? MAIL_READ : MAIL_CHOOSER;
        if (f->card == MAIL_CHOOSER && (p->sent & (1 << post))) {
            for (int i = 0; i < POST_BAG; i++)
                if (letters[i].to == post)
                    f->paper = i;
            f->card = MAIL_REPLY;
        } else if (p->sent != ALL_SENT) {
            for (int i = 0; i < POST_BAG && (p->sent & (1 << letters[f->paper].to)); ++i)
                f->paper = (f->paper + 1) % POST_BAG;
        }
    }
    g->notice = 0;
    g->page = AIRMAIL;
    g->sound = f->card == FIRST_LIGHT ? BELL : RUSTLE;
    f->speed = f->climb = f->turn = 0;
    f->steer = false;
}
void skyMenu(Game *g, Cmd c) {
    Flight *f = &g->flight;
    Save *p = &g->p;
    // Holding a page stills the saddle, while the hover stroke and the
    // messenger's flag carry on. Only pilot input advances the journey.
    if (p->area == KITE_SEA) {
        f->beat = fmodf(f->beat + DT * 4.91f, 2 * PI);
        f->bank *= .91f;
        f->angle *= .91f;
        if (f->petals)
            --f->petals;
    }
    int h = c.hit;
    if (!h)
        return;
    g->sound = UI;
    if (h & (START | B | SELECT)) {
        g->page = PLAY;
        if (h & START) {
            g->page = PAUSE;
            g->row = 0;
        }
        return;
    }
    if (f->card == WIND_READY || f->card == GATE_RETURN) {
        if (h & A) {
            if (f->card == WIND_READY)
                launch(g);
            else
                flyHome(g);
        }
        return;
    }
    if (f->card == MAIL_REPLY || f->card == FIRST_LIGHT) {
        if (h & A)
            g->page = PLAY;
        return;
    }
    int d = !!(h & (RIGHT | R)) - !!(h & (LEFT | L));
    if (d) {
        f->paper = (f->paper + d + POST_BAG) % POST_BAG;
        f->wrong = f->reveal = false;
        return;
    }
    if (h & Y) {
        f->reveal = !f->reveal;
        return;
    }
    if (!(h & A))
        return;
    const Letter *l = letters + f->paper;
    if (f->card == MAIL_READ) {
        f->goal = l->to;
        f->looking = 0;
        f->steer = true;
        g->page = PLAY;
        return;
    }
    if (postAt(p) != l->to) {
        f->wrong = true;
        g->sound = RUSTLE;
        return;
    }
    if (!(p->sent & (1 << l->to))) {
        p->sent |= 1 << l->to;
        f->aimless = 0;
        gainExperience(p, 12);
        train(g, EXPLORING, 3);
        f->goal = nextStop(p);
        f->petals = 43;
        g->save = 1;
    }
    f->card = MAIL_REPLY;
    g->sound = CHIME;
}
