// Timing is deliberate here. This is a reproducible comparison of
// choices under imperfect information, not a model of human players.
#include "beats.h"

void nextOpponent(Practice *p, bool opening) {
    for (int i = 0; i < COUNT(p->seen); ++i)
        p->seen[i] = (Cue){.bar = -1};
    p->since = p->lead = p->swing = 0;
    p->raised = p->tried = p->prepared = false;
    p->opening = opening;
    p->last = 0;
    p->stand = false;
    p->display = (Cue){.bar = -1};
}

// Use the highlighted strip, the wisp warning and the action labels. Keep
// the same reaction delay throughout a bout. No knowledge of the time
// left, of an unframed attacker, or of the actual moment of contact.
unsigned buttons(Practice *p, Cue cue, bool captain) {
    int policy = p->policy;
    int delay = (policy == LATE ? 19 : 9) + p->seed * 4;
    Cue c = p->seen[p->since % delay];
    p->seen[p->since++ % delay] = cue;
    bool roots = p->kit == GREENWRIGHT || (p->kit == TWO_STYLES && captain);
    bool brace = p->kit == HEARTH_GUARD || (p->kit == TWO_STYLES && !captain);
    bool frost = p->kit == GLASS_WALKER;
    bool light = p->kit == LANTERN_KEEPER;
    bool learned = policy == LEARNED || policy == FIXED;
    // Cast on approach in the first six comparisons. On a practiced
    // visit settle in front of a swing first. Plant roots only there.
    bool prepare = learned && (roots || light) ? c.bar >= 0 && !c.spark : cue.caller;
    p->stand = learned && ((roots && c.sheltered) || (light && c.mirror));
    if (p->stand)
        ++p->holds;
    if (!p->prepared && prepare && policy != RUSH && (p->renew || p->since <= (learned ? 180 : 28))) {
        p->prepared = true;
        int spell = frost ? A : light ? Y : roots ? WONDER : 0;
        if (spell && policy == WRONG)
            spell = frost ? Y : A;
        if (spell) {
            ++p->casts;
            p->stand = learned && (light || roots);
            return L | spell;
        }
    }
    if (c.counter || c.glide) {
        p->opening = false;
        if (!(p->last & X))
            ++p->follow;
        return X;
    }
    if (c.bar >= 0) {
        if (!p->raised) {
            ++p->warnings;
            p->raised = true;
            p->tried = false;
        }
        ++p->exposures;
        p->swing = c.spark ? 15 : 0;
        if (policy == RUSH)
            return X;
        if (roots && policy != WRONG && (!learned || c.sheltered))
            return 0;
        if (learned && c.ice == WAIT_FOR_ICE)
            return 0;
        int at = policy == EARLY || brace || light ? 0 : 136;
        if (c.bar < at && !(learned && c.ice == ROLL_ON_ICE))
            return 0;
        if ((frost && (!learned || c.ice == ROLL_ON_ICE)) || policy == ROLL) {
            if (!p->tried) {
                ++p->rolls;
                p->tried = true;
                return B;
            }
            return 0;
        }
        if (!(p->last & L))
            ++p->guards;
        return L;
    }
    if (p->raised) {
        p->raised = p->opening = false;
        // Guard or move a little longer for a traveling spark.
        p->lead = p->swing;
    }
    if (p->lead) {
        --p->lead;
        return p->last & L;
    }
    if (p->opening && p->since < 220) {
        ++p->waited;
        return 0;
    }
    if (policy == ROLL && p->since % 45 == 0) {
        ++p->rolls;
        return B;
    }
    if (!(p->last & X))
        ++p->attempts;
    return X;
}
