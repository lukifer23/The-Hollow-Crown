#include "game.h"

// One round of the road lamps with Dot, after dark. She walks a little ahead,
// waits for anyone who stops to look at something, and nothing can hurt either
// of them. Only the finished round is remembered.
static const Point rounds[ROUND_STOPS] = {
    {45.3f, 14.1f}, {39.2f, 14.5f}, {33.4f, 16.4f}, {46, 16.6f}};
enum { STOP_TICKS = 210 };

bool patrolNight(const Save *p) {
    return wardenNight(p);
}
bool startRound(Game *g) {
    if (!patrolNight(&g->p) || g->nightWalk.active)
        return false;
    g->nightWalk = (NightWalk){.active = true, .at = {46.4f, 14.3f}};
    return true;
}
void endRound(Game *g) {
    g->nightWalk = (NightWalk){0};
}
bool roundDone(const Game *g) {
    return g->nightWalk.active && g->nightWalk.leg == ROUND_STOPS;
}
const char *askOnRound(Game *g) {
    Save *p = &g->p;
    // She stays to say goodnight. The round closes when somebody walks away.
    if (g->nightWalk.leg > ROUND_STOPS)
        return "Goodnight! Mind the step. I'm going to count the owls once more and then it's cocoa.";
    if (!roundDone(g))
        return g->nightWalk.leg == 0 ? "I check, you hold the dark back. That's a joke. You don't have "
                                  "to hold anything. Come on!"
               : g->nightWalk.leg == ROUND_STOPS - 1
                   ? "All three! Now we go home the slow way, so the owls can count us."
                   : "Shh. If you stand very still you can hear Dumpling snoring.";
    bool first = !(p->march & WALKED_ROUND);
    p->march |= WALKED_ROUND;
    if (first) {
        gainExperience(p, 24);
        g->save = 1;
        g->sound = TRUE_NOTE;
    }
    g->nightWalk.leg = ROUND_STOPS + 1;
    return first ? "That's your first round! Nobody lost, nobody trodden on. I'll write it in the "
                   "log. 'All lamps lit. All wolves asleep. Saw a very good moth.'"
                 : "Another round done. The log says we've never lost a lamp. I wrote that bit. "
                   "It's true, though.";
}
void roundTick(Game *g) {
    static const char *const seen[ROUND_STOPS - 1] = {
        "Lamp one. Warm as toast", "Lamp two. The den is quiet", "Lamp three. That's all of them"};
    NightWalk *w = &g->nightWalk;
    Neighbor *n = g->folk + actorIndex(DOT);
    if (!w->active)
        return;
    if (g->p.area != BELLBOUGH) {
        // Going back indoors ends the round. The start is waiting any other night.
        if (g->p.area != OWLHOLD || w->leg) {
            endRound(g);
            n->moving = false;
        }
        return;
    }
    float px = g->p.x - w->at.x, pz = g->p.z - w->at.z, gap = dist(px, pz), pace = 0;
    float heading = atan2f(px, pz);
    if (w->leg > ROUND_STOPS && gap > 9) {
        endRound(g);
        n->moving = false;
        return;
    }
    if (w->wait)
        --w->wait;
    else if (w->leg < ROUND_STOPS && gap < 8 && g->page == PLAY) {
        Point to = rounds[w->leg];
        float x = to.x - w->at.x, z = to.z - w->at.z, left = dist(x, z);
        if (left < .2f) {
            if (w->leg < ROUND_STOPS - 1) {
                note(g, seen[w->leg]);
                g->sound = CHIME;
                w->wait = STOP_TICKS;
            }
            ++w->leg;
        } else {
            heading = atan2f(x, z);
            pace = 1.75f * clamp(left + .3f, .3f, 1);
            // Somebody in the way? She goes round them, on whichever side is clear.
            if (gap < 1.15f && px * x + pz * z > 0) {
                float turn = px * z - pz * x > 0 ? -1.45f : 1.45f;
                for (int i = 0; i < 2; i++, turn = -turn) {
                    float a = heading + turn, u = w->at.x + .5f * sinf(a), v = w->at.z + .5f * cosf(a);
                    if (!solid(BELLBOUGH, u, v, .3f)) {
                        heading = a;
                        pace = 1.1f;
                        break;
                    }
                    if (i)
                        pace = 0;
                }
            }
        }
    }
    w->speed += clamp(pace - w->speed, -.08f, .08f);
    if (w->speed > .01f && pace) {
        w->at.x += w->speed * DT * sinf(heading);
        w->at.z += w->speed * DT * cosf(heading);
    }
    float side = dist(g->p.x - w->at.x, g->p.z - w->at.z);
    n->at = w->at;
    n->moving = pace > 0;
    n->heading = heading;
    n->facing += clamp(remainderf(heading - n->facing, 2 * PI), -.09f, .09f);
    // Her own legs, which are short. See walkResident
    n->speed = pace ? w->speed / actorHeight(DOT) : 0;
    n->stride += clamp(strolling(n->speed) - n->stride, -.076f, .081f);
    if (n->moving)
        n->walk = fmodf(n->walk + n->speed * DT * 2 * PI / fmaxf(.04f, walkCycle(n->speed, n->stride, 0, 1).distance), 2 * PI);
    n->attention += clamp((pace > 0 ? 0 : clamp(4 - side, 0, 1)) - n->attention, -.03f, .03f);
}
