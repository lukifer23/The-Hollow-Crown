#include "game.h"

static void turnPage(Game *g, int mode) {
    g->haul = (Haul){.mode = mode, .age = mode == MILL_STOP ? 61 : 0};
    g->page = HAUL_PAGE;
    g->sound = UI;
    g->notice = 0;
}
static void setDown(Game *g) {
    g->page = PLAY;
    g->sound = UI;
}

static void mark(Game *g, unsigned flag) {
    if (flag & ~g->p.wheel) {
        g->p.wheel |= flag;
        g->save = 1;
    }
}

static bool takeWheel(Game *g, int method) {
    if (rimFrom(g->p.wheel) || method <= NO_RIM || method >= RIMS)
        return false;
    mark(g, RIM_UNIT * method);
    if (spotPin(g) == BENT_RUT || spotPin(g) == MILL_RIM)
        followSpot(g, JEMIMA_CART);
    suggestQuest(g, Q_WHEEL);
    g->sound = TRUE_NOTE;
    return true;
}

static void found(Game *g, int method) {
    turnPage(g, FOUND_RIM);
    takeWheel(g, method);
}

// A wheel is its own little windmill until somebody stops it. You can
// see the knot from the road with Glow, reach it in the reeds with
// Growing or cool the iron at close quarters. No menu owns a spell.
bool rimTarget(const Game *g, int hand) {
    if (g->p.area != WINDMERE || rimFrom(g->p.wheel) || !handLearned(g->p.school, hand))
        return false;
    float reach = hand == BRIGHT_HAND ? 8.8f : hand == ICE_HAND ? 4.2f :
                  g->p.school & ROOT_REACH ? 6.4f : 3.4f;
    return nearRune(g, MILL_RIM, reach) && visibleSite(g, g->p.x, g->p.z, MILL_RIM);
}

void stillRim(Game *g, int hand) {
    if (!rimTarget(g, hand) || !takeWheel(g, COOL_RIM + hand))
        return;
    if (hand == ICE_HAND) {
        g->sound = FROST_SOUND;
        note(g, "Cold iron! Wheel lifted   /   Back to the cart");
    } else if (hand == BRIGHT_HAND) {
        g->sound = MAGIC;
        note(g, "A hidden tow rope! Wheel in hand   /   Back uphill");
    } else {
        g->sound = RUSTLE;
        note(g, "Roots lift the wheel   /   Take it up to the cart");
    }
}

const char *wheelVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site < JEMIMA_CART || site > BUCKET_STALL || sites[site].area != p->area ||
        !wheelStands(g, site))
        return NULL;
    if (site == JEMIMA_CART)
        turnPage(g, rimFrom(p->wheel) ? SEND_CART : CART_STOP);
    else if (site == BENT_RUT) {
        mark(g, BENT_RUSH);
        turnPage(g, TRACK_STOP);
    } else if (site == MILL_RIM) {
        if (p->wheel & HEARD_SPIN)
            found(g, APPLE_RIM);
        else
            turnPage(g, MILL_STOP);
    } else if (site == RAIN_CUPS)
        turnPage(g, THREE_CUPS);
    else if (site == HOOP_SIGN)
        turnPage(g, p->wheel & GOODS_IN ? RACK_OFFER : YARD_STOP);
    else if (p->wheel & GOODS_IN)
        turnPage(g, AFTER_HAUL);
    else
        turnPage(g, ON_WAY);
    return NULL;
}

// The painted stripe may run through any of four sockets. Match what
// the player sees, including a stripe away from the middle.
int hubOffset(const Haul *w, int lane) {
    return (w->turn[lane] + 3 - lane) % 4;
}

static bool moveRow(Game *g, unsigned h, int n) {
    int d = !!(h & DOWN) - !!(h & UP);
    if (!d)
        return false;
    g->haul.row = (g->haul.row + d + n) % n;
    g->sound = UI;
    return true;
}

static void rack(Game *g, unsigned h, bool order) {
    Haul *w = &g->haul;
    if (h & B)
        turnPage(g, order ? AFTER_HAUL : CART_STOP);
    else if (moveRow(g, h, 3))
        return;
    else if (h & (LEFT | RIGHT)) {
        w->turn[w->row] = (w->turn[w->row] + (h & RIGHT ? 1 : 3)) % 4;
        w->score = 0;
        g->sound = order ? TONE_LOW + w->turn[w->row] : TONGS;
    } else if (h & A) {
        for (int i = 0; i < 3; ++i) {
            if (order ? w->turn[i] != i : hubOffset(w, i) != hubOffset(w, 0)) {
                w->score = i + 1;
                g->sound = FOOT;
                return;
            }
        }
        if (order) {
            mark(g, WATER_MUSIC);
            turnPage(g, RING_PAILS);
            g->sound = BELL;
        } else
            found(g, CRATE_RIM);
    }
}

// No deductions on a preview or a stale confirmation. Every saved
// outcome is complete on its own, including a wheel found before Jemima.
static void offer(Game *g, unsigned h) {
    Haul *w = &g->haul;
    if (h & B)
        setDown(g);
    else if (moveRow(g, h, 4))
        return;
    else if (h & A) {
        if (w->row == 3) {
            setDown(g);
            return;
        }
        mark(g, MET_JEMIMA);
        if (w->row == 0) {
            setDown(g);
            trackQuest(g, Q_WHEEL);
            g->save = 1;
            note(g, "Go downhill   /   Read the track or ask Ama");
        } else if (w->row == 1)
            turnPage(g, SAW_RIM);
        else
            turnPage(g, BUY_RIM);
    }
}

static void sendCart(Game *g) {
    if (!rimFrom(g->p.wheel) || (g->p.wheel & ON_AXLE))
        return;
    mark(g, MET_JEMIMA | ON_AXLE);
    if (spotPin(g) == JEMIMA_CART)
        followSpot(g, BUCKET_STALL);
    suggestQuest(g, Q_WHEEL);
    setDown(g);
    g->sound = TONGS;
    note(g, "East to Brindlewick   /   Meet Jemima by Vico");
}

static void meet(Game *g) {
    Save *p = &g->p;
    if (!(p->wheel & ON_AXLE) || p->area != FIELD || (p->wheel & GOODS_IN))
        return;
    int left = CART_TICKS - cartAge(p->wheel);
    if (left > 0) {
        passTime(p, left);
        // Just like walking in after the delivery. The empty table didn't
        // count as saying hello and the previous speaker could be anybody.
        sayHello(g, BUCKET_STALL);
        g->save = 1;
        g->sound = WHIRL;
        g->haul.age = 0;
        return;
    }
    int xp = p->xp;
    mark(g, GOODS_IN);
    gainExperience(p, 70);
    turnPage(g, CART_PAY);
    g->haul.xp = p->xp - xp;
    g->sound = TRUE_NOTE;
}

static void playRain(Game *g) {
    int t = g->haul.age % 144;
    if (t == 1 || t == 25 || t == 49 || t == 85 || t == 97)
        g->sound = t == 1 ? TONE_LOW : t == 25 || t == 97 ? TONE_MIDDLE : t == 85 ? TONE_TOP : TONE_HIGH;
}

void haulInput(Game *g, Cmd c) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    unsigned h = c.hit;
    w->age = (w->age + 1) % 360000;
    if (w->mode >= GOOSE_PICKUP) {
        letterInput(g, h);
        return;
    }
    if (w->mode >= TURN_ENTRY) {
        harePostInput(g, h);
        return;
    }
    if (w->mode >= LIGHT_OFFER) {
        lightInput(g, h);
        return;
    }
    if (w->mode >= CHOOSE_SLATE) {
        slateInput(g, h);
        return;
    }
    if (w->mode >= BEND_PIPE) {
        gateInput(g, h);
        return;
    }
    if (w->mode >= TAKE_COVER) {
        lidInput(g, h);
        return;
    }
    switch (w->mode) {
    case CART_STOP:
        offer(g, h);
        break;
    case TRACK_STOP:
        if (h & B)
            setDown(g);
        else if ((h & Y) && (p->pets & WALKIES))
            turnPage(g, DOG_STOP);
        else if (h & A)
            setDown(g);
        break;
    case DOG_STOP:
        if (h & B)
            setDown(g);
        else if ((h & A) && (p->pets & WALKIES))
            found(g, DOG_RIM);
        break;
    case MILL_STOP:
        if (h & B)
            setDown(g);
        else if (h & A) {
            int gap = w->age % 144;
            if (gap < 22 || gap > 122 || w->score >= 2)
                found(g, LIFT_RIM);
            else {
                w->score++;
                g->sound = FOOT;
            }
        }
        break;
    case SAW_RIM:
    case DRAW_ORDER:
        rack(g, h, w->mode == DRAW_ORDER);
        break;
    case BUY_RIM:
        if (h & B)
            turnPage(g, CART_STOP);
        else if (h & A) {
            if (p->gold >= RIM_PRICE && !rimFrom(p->wheel)) {
                p->gold -= RIM_PRICE;
                found(g, SPARE_RIM);
            } else {
                w->score = 1;
                g->sound = FOOT;
            }
        }
        break;
    case FOUND_RIM:
        if ((h & X) && !(h & B)) {
            trackQuest(g, Q_WHEEL);
            g->save = 1;
            setDown(g);
        } else if (h & (A | B))
            setDown(g);
        break;
    case CART_PAY:
        if (h & (A | B))
            setDown(g);
        break;
    case SEND_CART:
        if (h & B)
            setDown(g);
        else if (h & (A | X)) {
            if ((h & X) && rimFrom(p->wheel) && !(p->wheel & ON_AXLE))
                trackQuest(g, Q_WHEEL);
            sendCart(g);
        }
        break;
    case RACK_OFFER:
        if (h & B)
            setDown(g);
        else if (h & Y)
            turnPage(g, YARD_STOP);
        else if (h & X) {
            turnPage(g, RACK_BRACE);
            g->haul.row = 1;
        } else if (h & A)
            rollHoop(g, true);
        break;
    case RACK_BRACE:
        if (h & B)
            turnPage(g, RACK_OFFER);
        else if (h & (LEFT | RIGHT)) {
            if ((h & LEFT) && w->row > 0)
                --w->row;
            else if ((h & RIGHT) && w->row < 2)
                ++w->row;
            w->turn[0] = 0;
            g->sound = UI;
        } else if (h & A) {
            if (w->row != rackGap(w->score)) {
                w->turn[0] = 1;
                g->sound = RUSTLE;
            } else if (++w->score == 3) {
                turnPage(g, RACK_TRADE);
                g->sound = TRUE_NOTE;
            } else
                g->sound = TONGS;
        }
        break;
    case RACK_TRADE:
        if (h & B)
            setDown(g);
        else if ((h & A) && tradeAtRack(p)) {
            g->save = 1;
            turnPage(g, RACK_RECEIPT);
            g->sound = CHIME;
        }
        break;
    case RACK_RECEIPT:
        if (h & (A | B))
            setDown(g);
        break;
    case YARD_STOP:
        if (h & B)
            setDown(g);
        else if (h & A)
            rollHoop(g, false);
        break;
    case HURTLING:
        if (h & START)
            w->mode = YARD_REST;
        else if (hoopStep(g, c)) {
            if (w->iron.pins == 0) {
                if (w->iron.rack) {
                    turnPage(g, RACK_TRADE);
                    g->sound = TRUE_NOTE;
                    break;
                }
                mark(g, HOOP_QUIET);
                w->score = takeWheel(g, YARD_RIM);
                g->sound = TRUE_NOTE;
            }
            w->mode = HOOP_RESULT;
        }
        break;
    case YARD_REST:
        if (h & B)
            setDown(g);
        else if (h & (START | A))
            w->mode = HURTLING;
        break;
    case HOOP_RESULT:
        if (h & B)
            setDown(g);
        else if (h & A) {
            if (w->iron.hearts == 0)
                rollHoop(g, w->iron.rack);
            else
                setDown(g);
        }
        break;
    case ON_WAY:
        if (h & B)
            setDown(g);
        else if (h & A)
            meet(g);
        break;
    case AFTER_HAUL:
        if (h & B)
            setDown(g);
        else if ((h & Y) && !(p->lid & EXTRA_LID))
            liftLid(g);
        else if (h & A) {
            if (p->wheel & TALLA_ORDER)
                turnPage(g, p->wheel & WATER_MUSIC ? RING_PAILS : DRAW_ORDER);
            else
                setDown(g);
        }
        break;
    case THREE_CUPS:
        if (h & B)
            setDown(g);
        else if (h & A) {
            mark(g, RAIN_EAR);
            turnPage(g, RING_PAILS);
        }
        break;
    case RING_PAILS:
        if (h & (A | B))
            setDown(g);
        else
            playRain(g);
        break;
    }
}
