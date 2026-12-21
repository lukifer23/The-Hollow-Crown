#include "game.h"
#include <stdio.h>

// The worn marks and the image use the same rigid transform. Return the
// moving glass to its old position, like the register on a printing press.
const Slide slides[SIGHT_COUNT] = {
    {"The fish that flew", "Two points on the tail. One sail above.",
     "The fisher children wanted a fish with wings. Then they could catch their supper from the "
     "top of a cart.",
     -3, 2, 1},
    {"The walking kettle", "Put the steam above the pot. Look for two boots.",
     "A kettle in walking boots. The cook said it ought to take its turn pulling the cart.", 2, -3,
     3},
    {"A postman's dragon", "The tail hooks down on the left. She carries a letter.",
     "There are three stamps on the letter. One for a rider, one for a dragon and one for whoever "
     "fed them.",
     3, 2, 2}};

bool validPrinter(const Save *p) {
    unsigned bits = p->printer;
    if ((bits & ~PRINTER_BITS) || ((p->area == NIGHT_ROOM || bits) && !(bits & SAW_NURSERY)))
        return false;
    if ((bits || hasLead(p, Q_PRINTER) || p->tracked == Q_PRINTER) && !(p->keeper & COURT_SIGNAL))
        return false;
    if (p->tracked == Q_PRINTER && !bits && !hasLead(p, Q_PRINTER))
        return false;
    if ((bits & PRINT_SET) && !(bits & BORROWED_GLASS))
        return false;
    if ((bits & RIDER_PRINT) && !(p->skyworks & SAW_LOFT))
        return false;
    if ((bits & SKY_MODEL) && picturesMade(p) < 2)
        return false;
    int favorite = favoriteSlide(p);
    return !favorite || ((p->flags & DEED) && (bits & SKY_MODEL) && hasSlide(p, favorite));
}

const Chapter *printerChapter(const Save *p) {
    static const Chapter page[] = {
        {1,
         {0, NIGHT_SHUTTER, "A shutter in the well"},
         "Something moved behind the west wall after the signal went up.",
         "In the Well of Hours, stand with your back to the lift. Walk straight across to a little "
         "shutter."},
        {1,
         {0, NIGHT_PRESS, "Try the night press"},
         "Someone made a printing room under the Watch. There's a pair of very small boots on the "
         "table.",
         "Walk up the broad steps to the press. The ribbon book to the left tells you who used "
         "it."},
        {1,
         {0, WATER_SIGHT, "Find two star pictures"},
         "The glass takes pictures of stars. Try the hanging tubes in the cistern, the "
         "lamplighter\'s room and the post loft. Any two will do.",
         "Visit any two stands. Move the loose stars onto the three brass marks and turn the "
         "glass. Y offers a hint."},
        {1,
         {0, POST_SIGHT, "Print a second sky"},
         "One picture is safe in the glass. I can try any of the other two tubes.",
         "The cistern and lamplighter's run both have doors to the loft. Press A at a tube to "
         "slide and turn the stars."},
        {1,
         {0, NIGHT_PRESS, "Press a pocket sky"},
         "There are enough pictures. The press can make a little sky out of them.",
         "Go through the sky wheel, past Vesper to the well. Take the west shutter. You can still "
         "come back for the last picture."},
        {0,
         {0, -1, "A ceiling full of stars"},
         "The astronomer lent a little sky to the families on the road. A pocket sky of my own "
         "came out of the press.",
         "At the cottage loom choose a small display spot. Put down Pocket sky and press A again. "
         "You can still make a missing picture."}};
    unsigned w = p->printer;
    return page + (!(w & SAW_NURSERY)      ? 0
                   : !(w & BORROWED_GLASS) ? 1
                   : w & SKY_MODEL         ? 5
                   : picturesMade(p) >= 2  ? 4
                   : picturesMade(p)       ? 3
                                           : 2);
}

const Task *printerTask(const Game *g) {
    const Save *p = &g->p;
    int a = p->area;
    static const Task exit = {0, NIGHT_EXIT, "Back to the well"};
    static const Task fromWell = {0, WELL_RETURN, "Up to the Noon Cage"};
    static const Task viaWheel = {0, DIAL_RETURN, "Back to the sky wheel"};
    static const Task inside = {0, NIGHT_SHUTTER, "Open the west shutter"};
    static const Task west = {0, SKY_WEST, "West to the cistern"};
    static const Task east = {0, SKY_EAST, "East to the lamplighter"};
    static const Task aisle[] = {{0, TIDE_HATCH, "Up to the post loft"},
                                 {0, RISE_HATCH, "Up to the post loft"}};
    static const Task lane[] = {{0, LOFT_LEFT, "Down to the cistern"},
                                {0, LOFT_RIGHT, "Down to the lamplighter"}};
    static const Task tube[] = {{0, WATER_SIGHT, "Look above the water"},
                                {0, FIRE_SIGHT, "Find the high balcony"},
                                {0, POST_SIGHT, "Look between the shelves"}};
    if (p->printer & SKY_MODEL) {
        if (a == NIGHT_ROOM)
            return &exit;
        return skyTask(g, Q_VESPER);
    }
    bool taking = (p->printer & BORROWED_GLASS) && picturesMade(p) < 2;
    if (a == NIGHT_ROOM)
        return taking ? &exit : &printerChapter(p)->task;
    if (a == HOURWELL)
        return taking ? &fromWell : &inside;
    if (taking) {
        if (a == MERIDIAN)
            return &viaWheel;
        bool water = p->printer & TIDE_PRINT;
        if (a == ORRERY)
            return water ? &east : &west;
        if (a == TIDE_GLASS || a == EMBER_RISE || a == POST_LOFT) {
            int n = a - TIDE_GLASS;
            if (!(p->printer & (TIDE_PRINT << n)))
                return tube + n;
            if (a == POST_LOFT)
                return lane + water;
            return aisle + n;
        }
    }
    return vesperTask(g);
}

const char *printerHint(const Game *g) {
    const Save *p = &g->p;
    if (p->area == NIGHT_ROOM && p->tracked != Q_PRINTER)
        return "The low doorway to the south leads back to the well. The lift there goes up to the "
               "court.";
    if (p->printer & SKY_MODEL)
        return printerChapter(p)->hint;
    switch (printerTask(g)->site) {
    case WATER_SIGHT:
        return "Use the tube in the northwest of the Cistern of Stars. Match the three brass "
               "rings. Y gives a hint.";
    case FIRE_SIGHT:
        return "Go up the left side of the Lamplighter's Run. The tube is on the top floor, west "
               "of the windlass.";
    case POST_SIGHT:
        return "In the loft, try the gap on the east side between the bookcases. You can enter it "
               "from the middle aisle.";
    case NIGHT_SHUTTER:
        return "In the Well of Hours, go west from the lift across the tiled floor. Look for the "
               "shutter with three holes.";
    case NIGHT_PRESS:
    case NIGHT_EXIT:
    case WELL_RETURN:
    case DIAL_RETURN:
    case TIDE_HATCH:
    case RISE_HATCH:
    case LOFT_RIGHT:
    case LOFT_LEFT:
    case SKY_WEST:
    case SKY_EAST:
        return printerChapter(p)->hint;
    default:
        return vesperHint(g);
    }
}

static void addEvidence(Game *g, unsigned bits) {
    if ((g->p.printer & bits) == bits)
        return;
    g->p.printer |= bits;
    leadQuest(g, Q_PRINTER);
    g->save = 1;
}
const char *printerInteract(Game *g, int site) {
    Save *p = &g->p;
    if (!(p->keeper & COURT_SIGNAL))
        return NULL;
    switch (site) {
    case NIGHT_SHUTTER:
        addEvidence(g, SAW_NURSERY);
        vaultArrival(g, NIGHT_EXIT, 0, 1);
        g->pitch = -.18f;
        return NULL;
    case NIGHT_EXIT:
        vaultArrival(g, NIGHT_SHUTTER, 1, 0);
        return NULL;
    case LOST_PLANS:
        if (p->printer & READ_PLANS)
            return "A little pair of boots. Both left feet. On the sole of one, a tiny note. 'She "
                   "was asleep before the kettle finished walking.'";
        addEvidence(g, READ_PLANS);
        return "A ribbon binds two pages. 'The carts leave at dusk. A girl asked me if we'd packed "
               "the stars. How do you tell her they'll have to stay behind?'";
    case NIGHT_PRESS:
        if (!(p->printer & BORROWED_GLASS)) {
            addEvidence(g, BORROWED_GLASS);
            g->sound = GLASS_CALL;
            return "A curved glass slips free. 'Catch me two pictures. Try the stars over the "
                   "water, the fire or the mail bags. I'll print a sky to fit in a pocket.'";
        }
        if (p->printer & SKY_MODEL) {
            if (picturesMade(p) == SIGHT_COUNT)
                return "Inside the press, a scrap of ribbon. 'We made forty-three little skies. "
                       "The driver wanted one too.'";
            return "There's still room in your glass. Try the third tube. Your lantern will show "
                   "the new picture too.";
        }
        if (picturesMade(p) < 2)
            return "Two pictures to a lantern. Look for a hanging tube in the cistern, the "
                   "lamplighter's room or the post loft.";
        addEvidence(g, SKY_MODEL);
        gainExperience(p, 45);
        g->sound = GUEST_CALL;
        if (!(p->flags & DEED))
            return p->keeper & RAISED_WING
                       ? "A lantern small enough to carry! A wing of stars shines inside. When you "
                         "have a cottage, the loom will let you set it on a shelf."
                       : "The gate horn answers the press. A gold snail stirs inside the lantern. "
                         "When you have a cottage, you can set it out at the loom.";
        return p->keeper & RAISED_WING
                   ? "A lantern small enough to carry! It prints a wing of stars on the ceiling. "
                     "Set out Pocket sky at your cottage loom. Press A there to look up."
                   : "The gate horn answers the press. A little gold snail! Set out Pocket sky at "
                     "your cottage loom. Press A there to see it climb the stars.";
    default:
        if (site < WATER_SIGHT || site > POST_SIGHT || !(p->printer & BORROWED_GLASS))
            return NULL;
        int n = site - WATER_SIGHT;
        if (hasSlide(p, n + 1))
            return slides[n].caption;
        g->scope = (Scope){.image = n};
        g->page = STAR_SCOPE;
        g->notice = 0;
        g->sound = GLASS_CALL;
        return NULL;
    }
}

bool alignedSlide(const Scope *s) {
    if ((unsigned)s->image >= SIGHT_COUNT)
        return false;
    const Slide *d = slides + s->image;
    return s->turn == d->turn && s->x == d->x && s->y == d->y;
}

static void skyAtHome(Game *g, unsigned h) {
    Scope *s = &g->scope;
    Save *p = &g->p;
    if (h & (A | B)) {
        if ((h & B) == 0 && s->image != favoriteSlide(p)) {
            p->printer = (p->printer & 127) | (s->image << FAVORITE_SHIFT);
            g->save = 1;
            note(g, "Pocket sky   /   Favorite saved");
        }
        g->sound = h & B ? UI : GLASS_CALL;
        g->page = ARRANGE;
        return;
    }
    if (h & (LEFT | RIGHT)) {
        int step = (h & RIGHT) ? 1 : -1;
        for (int k = 0; k <= SIGHT_COUNT; k++) {
            s->image = (s->image + SIGHT_COUNT + 1 + step) % (SIGHT_COUNT + 1);
            if (hasSlide(p, s->image))
                break;
        }
        g->sound = UI;
    }
}

void scopeInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    Scope *s = &g->scope;
    if (g->p.area == HOME) {
        skyAtHome(g, h);
        return;
    }
    if (s->flash > 0)
        --s->flash;
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h & Y) {
        s->help = !s->help;
        s->flash = 0;
        g->sound = UI;
        return;
    }
    if (h & A) {
        if (!alignedSlide(s)) {
            s->flash = 100;
            if (s->mistakes < 3)
                ++s->mistakes;
            if (g->opt.mode == 0 || s->mistakes >= 2)
                s->help = true;
            g->sound = RUSTLE;
            return;
        }
        addEvidence(g, TIDE_PRINT << s->image);
        g->page = TALK;
        g->dialog = WATER_SIGHT + s->image;
        g->speaking = g->stories.mode = 0;
        g->sound = GUEST_CALL;
        snprintf(g->msg, sizeof g->msg, "%s", slides[s->image].caption);
        return;
    }
    if (h & X) {
        s->turn = (s->turn + 1) % 4;
    } else if (h & (LEFT | RIGHT | UP | DOWN)) {
        s->x = (int)clamp(s->x + !!(h & RIGHT) - !!(h & LEFT), -PLATE_TRAVEL, PLATE_TRAVEL);
        s->y = (int)clamp(s->y + !!(h & DOWN) - !!(h & UP), -PLATE_TRAVEL, PLATE_TRAVEL);
    } else
        return;
    s->flash = 0;
    g->sound = alignedSlide(s) ? CHIME : UI;
}
