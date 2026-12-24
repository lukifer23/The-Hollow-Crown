#include "conversations.h"

// Brass needs a human voice at the low bell. Only the completed duet is
// persistent. The current flight and a call in progress can be repeated.
bool validTern(const Save *p) {
    if ((unsigned)p->teaSet > CUP_STARS ||
        (p->teaSet && !(metBefore(p, BESS) && metBefore(p, KIT))))
        return false;
    if ((unsigned)p->lamps > LAMPS_KEPT)
        return false;
    if (!p->lamps && p->tracked == Q_TERN && !hasLead(p, Q_TERN))
        return false;
    return p->lamps != LAMPS_KEPT || metBefore(p, BESS);
}

const Chapter *lampChapter(const Save *p) {
    static const Chapter legs[] = {
        {1,
         {0, SALT_ROOST, "Find the fire-tern"},
         "On the salt steps a bird keeps watch by a cold lamp. Someone has carved a warning. 'In "
         "fog, send a walker with the light.'",
         "Take the steps around the salt gate south of Bellcut. Across from the toll bowl, press A "
         "by the bird's nest."},
        {2,
         {0, REED_BEACON, "Walk with Brass"},
         "A fire-tern carries a spark in his bill. He can light the high part of a lamp if I ring "
         "the low bell. The first one stands by the reeds.",
         "Follow the bird south along the road. Press A at the brass post and stay near for his "
         "answer. If you get ahead, ringing calls him."},
        {3,
         {0, KITE_BEACON, "Light the kite lamp"},
         "One light behind us. Brass turns to see if I'm still there. On the side of the glass "
         "someone has drawn a fish with a long string for a tail.",
         "Follow the bend east to the kite road. Ring the next lamp with A and listen for Brass. A "
         "shortcut works too."},
        {4,
         {0, LOFT_BEACON, "Bring the light to port"},
         "Two lamps burn over the road. On the last hill before Saltwake the fire-tern opens his "
         "wings and sails down toward the loft.",
         "Take the lane south past the tide court. Ring the third lamp near the bridge. Stay for "
         "the high note."},
        {5,
         {0, BESS, "Find the lamp maker"},
         "From the toll to the harbor there's a way home even in fog. Brass keeps pecking at a "
         "little door in the lamp. Somebody's left me a note.",
         "Bess makes the lamps. Look by the loft in Saltwake, at the tide court or down by the "
         "Stitch. The needle follows her."},
        {0,
         {0, -1, "The salt road shines"},
         "Brass and I lit the road for the salt runners. Bess made me a small lamp of my own. A "
         "fire-tern is keeping the big one warm.",
         "Visit the salt steps after dark to see the lights. The little lamp fits in the "
         "Brindlewick cottage when it's yours."}};
    _Static_assert(COUNT(legs) == LAMPS_KEPT, "One stage per lamp");
    return &legs[p->lamps ? p->lamps - 1 : 0];
}
void askForLight(Game *g) {
    if (!g->p.lamps) {
        g->p.lamps = LAMP_RUMOR;
        leadQuest(g, Q_TERN);
        g->save = 1;
    }
}

const char *coastWelcome(Game *g, int id) {
    Save *p = &g->p;
    bool bess = id == BESS;
    if (bess && p->lamps == LOFT_LIT) {
        p->lamps = LAMPS_KEPT;
        gainExperience(p, 25);
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "See that gold on the steps? Even Kit can find the way now. This one's for your own "
               "window. Tilt it and you'll see a tiny bird inside.";
    }
    if (bess && (p->line & WIRE_LETTER) && !metWriter(p))
        return "Your envelope's got a raindrop, a star and a roof. I haven't seen that address in "
               "years. May I have a look?";
    if (coastalTea(g))
        return bess ? "Kit's trying to get the knot out of the tea bag. I haven't the heart to say "
                      "it's meant to be there."
                    : "She puts half a spoon of salt in her tea. The woman who taught me never to "
                      "spill a grain.";
    if (!bess && p->lamps >= LOFT_LIT && !metBefore(p, id))
        return "See how the pools of light meet? I could carry two sacks up there tonight. I "
               "could. I'm going to carry one.";
    if (!metBefore(p, id))
        return sites[id].line;
    int now = localMinute(p);
    if (p->teaSet && !bess)
        return p->teaSet == CUP_SUN ? "Bess liked that sun on your cups. Half the plates on our "
                                      "shelf have rays on them now."
                                    : "You know how you can tell the stars on your cups are mine? "
                                      "The third one has six points. I lost count.";
    if (p->lamps >= TERN_SENT && p->lamps < LOFT_LIT)
        return bess ? "When you get to a lamp, ring the low bell. Wait for Brass. He won't drop a "
                      "spark in the dark unless he hears a friend."
                    : "Brass still out on the road? If you can't see him, try the next bell. He'll "
                      "hear it.";
    if (weatherAt(p).rain > .25f)
        return bess ? "Wet hands, dry wick. Twist it in the hem of your coat. That's why mine's "
                      "all soot."
                    : "I can get home in the rain. Can't say the same for a sack of salt.";
    if (bess && rescuedBirds(p))
        return "There are two tiny holes in this old sleeve, one for each chick. I've had better "
               "coats since. This is the one I keep.";
    if (now >= 1140 || now < 360)
        return bess ? "If you look down into the water you'll see another Saltwake. I used to "
                      "wonder if anyone lit their lamps."
                    : "I like to walk the tide court at night. You can hear the fish turning in "
                      "their sleep.";
    if (bess && p->lamps == LAMPS_KEPT)
        return "The little lamp will do fine in a cottage. I cut a tiny bird in the glass. Look "
               "closely at the wings. There's a nick where Brass bit me.";
    return bess ? "When you can't see your hand in front of you, a bell is worth ten lamps. I make "
                  "both. Saves an argument."
                : "One sack of salt down, one load of apples up. When the cart's empty I bring "
                  "home the sound of the wheels.";
}

// Three stretches of the lamp steps. Nests are exact endpoints. The two
// bends on each leg prevent the bird cutting over the roof of the court.
static const Point turns[3][2] = {
    {{-12, -507}, {-9, -516}}, {{8, -538}, {22, -542}}, {{49, -562}, {53, -579}}};
static Point perch(int i) {
    const Site *s = &sites[SALT_ROOST + i];
    return (Point){s->x, s->z};
}
static float range(Point a, Point b) {
    return dist(a.x - b.x, a.z - b.z);
}
static float fromPlayer(const Game *g, Point a) {
    return dist(a.x - g->p.x, a.z - g->p.z);
}
static int activeLeg(const Save *p) {
    return p->lamps < TERN_SENT ? -1 : p->lamps >= LOFT_LIT ? 3 : p->lamps - TERN_SENT;
}
static void settle(FlightPath *f, int leg) {
    *f = (FlightPath){.leg = leg,
                      .at = perch(leg < 0 ? 0 : leg),
                      .height = TERN_REST,
                      .yaw = leg < 0 ? 0 : .73f,
                      .waiting = leg < 0 || leg == 3};
}

static void answer(Game *g) {
    FlightPath *f = &g->tern;
    if (!f->call)
        return;
    if (fromPlayer(g, perch(f->leg + 1)) > TALK_RANGE + .6f || g->y > .75f) {
        f->call = 0;
        note(g, "Come closer to ring the bell");
        return;
    }
    if (!f->waiting)
        return;
    if (++f->call == 19)
        g->sound = BIRD;
    if (f->call == 38)
        g->sound = TONE_MIDDLE + f->leg;
    if (f->call < 91)
        return;
    g->p.lamps++;
    g->save = 1;
    g->sound = TRUE_NOTE;
    static const char *const lit[] = {"First lamp   /   Follow Brass",
                                      "Two lamps   /   On to Saltwake",
                                      "All three lit!   A note from Bess"};
    note(g, lit[f->leg]);
    float yaw = f->yaw;
    settle(f, f->leg + 1);
    f->yaw = yaw; // Still looking wherever he was looking
}
void tendTern(Game *g, bool reset) {
    FlightPath *f = &g->tern;
    int leg = activeLeg(&g->p);
    if (reset || leg != f->leg)
        settle(f, leg);
    if (g->p.area != FIELD || g->p.z > -425 || g->p.z < -665 || fabsf(g->p.x) > 120) {
        f->call = 0;
        return;
    }
    Point to = {g->p.x, g->p.z};
    if (leg >= 0 && leg < 3 && !f->waiting) {
        Point route[] = {perch(leg), turns[leg][0], turns[leg][1], perch(leg + 1)};
        float total = 0;
        for (int i = 0; i < 3; i++)
            total += range(route[i], route[i + 1]);
        // Walkers see a guide, riders see a bird catching up. It won't
        // abandon a walker if they turn aside to read a waymark.
        float ahead = fromPlayer(g, f->at), remaining = total - f->distance;
        bool behind = f->call || fromPlayer(g, route[3]) + .6f < range(f->at, route[3]);
        float speed = behind ? 11.5f : 7.7f * clamp((8.3f - ahead) * .43f, 0, 1);
        f->distance = fminf(total, f->distance + speed * DT);
        f->waiting = f->distance >= total;
        float d = f->distance;
        for (int i = 0; i < 3; i++) {
            Point a = route[i], b = route[i + 1];
            float len = range(a, b);
            if (d > len && i != 2) {
                d -= len;
                continue;
            }
            float u = clamp(d / len, 0, 1);
            f->at = (Point){a.x + (b.x - a.x) * u, a.z + (b.z - a.z) * u};
            if (speed > .1f)
                to = b;
            break;
        }
        float arc = sinf(PI * f->distance / total);
        f->height = TERN_REST + arc * (.96f + .13f * sinf(g->tick * .064f));
        f->spread = fminf(clamp((remaining - .08f) * .67f, 0, 1), clamp(f->distance * 2, 0, 1));
        if (f->waiting) {
            f->at = route[3];
            f->height = TERN_REST;
        }
    } else {
        f->spread = fmaxf(0, f->spread - .083f);
    }
    f->beat = fmodf(f->beat + DT * (f->call ? 27 : 18), 2 * PI);
    float turn = remainderf(atan2f(to.x - f->at.x, to.z - f->at.z) - f->yaw, 2 * PI);
    f->yaw = remainderf(f->yaw + clamp(turn, -.082f, .082f), 2 * PI);
    f->bank += (clamp(turn, -.55f, .55f) * f->spread - f->bank) * .092f;
    if (leg >= 0 && leg < 3)
        answer(g);
}

const char *raiseLamp(Game *g, int site) {
    Save *p = &g->p;
    int lamp = site - SALT_ROOST;
    askForLight(g);
    if (site == SALT_ROOST && p->lamps == LAMP_RUMOR) {
        p->lamps = TERN_SENT;
        g->save = 1;
        g->sound = BIRD;
        return "The bird taps a low bell. His tag reads 'Brass'. Walk with him to the next post. "
               "Ring its low bell with A. Stay for his answer.";
    }
    int next = activeLeg(p) + 1;
    if (lamp == next) {
        if (!g->tern.call) {
            g->tern.call = 1;
            g->sound = TONE_LOW;
            g->notice = 0;
        }
        return NULL;
    }
    if (lamp > next)
        return next ? "No answer. The wick has to take its light from the last lamp up the road. "
                      "Look north along the steps."
                    : "Three cold lamps. A feather points north. 'Ring the bird out at the toll. "
                      "Walk him home by the lamp steps.'";
    if (site == LOFT_BEACON)
        return p->lamps == LOFT_LIT ? "A folded note from the brass door. 'Come and see me. I've "
                                      "got something for you. Bess, lantern loft.'"
                                    : "The fire-tern tucks his head beneath one wing. Around the "
                                      "rim of his nest someone has stitched a row of tiny fish.";
    if (site == SALT_ROOST)
        return "A feather in a basket of old fishing line. From the harbor a little line of bells "
               "runs all the way to this nest.";
    return lamp == 1
               ? "The warm glass smells of cut reeds. A hand the size of yours has left a print on "
                 "each side."
               : "Two fish are etched into the glass. They seem to swim in the light of the flame.";
}
