#include "palace_work.h"

// Each crew can move its entire part round the drum. The pressure
// arriving on a beat is the sum of the voices on that beat. Changes
// and trials are free. A failed turn keeps the arrangement on both
// sides of a save and the red rail never requires one particular score.
static unsigned placeValue(bool upper, int crew) {
    unsigned n = upper ? 5 : 4;
    return crew == 0 ? 1 : crew == 1 ? n : n * n;
}

int gearShift(unsigned k, bool upper, int crew) {
    unsigned score = (k & SCORE_STATE) / SCORE_STEP;
    return score / placeValue(upper, crew) % (upper ? 5 : 4);
}

int gearVoices(unsigned k, bool upper, int beat) {
    static const int masks[2][3] = {{1, 3, 5}, {3, 7, 5}};
    int n = upper ? 5 : 4;
    int voices = 0;
    for (int i = 0; i < 3; i++) {
        int at = (beat + n - gearShift(k, upper, i)) % n;
        if ((masks[upper][i] >> at) & 1)
            voices |= 1 << i;
    }
    return voices;
}

int gearBeat(unsigned k, bool upper, int beat) {
    int v = gearVoices(k, upper, beat);
    return (v & 1) + ((v >> 1) & 1) + ((v >> 2) & 1);
}

int gearNeed(bool upper, int beat) {
    return 1 + (beat >= 3 && beat < (upper ? 5 : 4));
}

static int missed(unsigned k, bool upper) {
    int n = upper ? 5 : 4;
    for (int i = 0; i < n; i++)
        if (gearBeat(k, upper, i) != gearNeed(upper, i))
            return i;
    return n;
}

void turnGear(Game *g, int method) {
    bool high = g->p.area == UPPER_GEAR;
    unsigned step = high ? HIGH_STEP : LOW_STEP;
    if ((!high && g->p.area != LOWER_GEAR) || palaceMethod(g->p.palace, high))
        return;
    markPalace(g, SCORE_STATE, method * step, 0);
    palaceShow(g, g->palace.site, GEAR_TURNS);
    g->sound = TRUE_NOTE;
}

void workTheLine(Game *g, unsigned h) {
    Palace *w = &g->palace;
    bool high = g->p.area == UPPER_GEAR;
    int n = high ? 5 : 4;
    if (h & B) {
        palaceLeave(g);
        return;
    }
    if (w->mode == CREW_RESULT) {
        // Sweep the actual combination, sounding each successful beat.
        // A can finish the sweep, never accept an incorrect arrangement.
        int last = (w->result + 1) * BEAT_TIME;
        if (w->age < last && (h & A)) {
            w->age = last;
            h = 0;
        }
        if (w->age < last) {
            if (w->age % BEAT_TIME == 0)
                g->sound = w->age / BEAT_TIME == w->result ? WOOD_LOW : WOOD_HIGH;
        } else if (w->result == n)
            turnGear(g, BY_CREWS);
        else if (h & (A | X)) {
            w->mode = CREW_TABLE;
            w->age = 0;
            g->sound = UI;
        }
        return;
    }
    if (h & Y) {
        w->advice = (w->advice + 1) % 3;
        g->sound = UI;
        return;
    }
    if (h & (UP | DOWN)) {
        w->row = (w->row + 3 + !!(h & DOWN) - !!(h & UP)) % 3;
        g->sound = UI;
        return;
    }
    unsigned k = g->p.palace;
    if (h & X) {
        w->mode = CREW_RESULT;
        w->result = missed(k, high);
        w->age = 0;
        g->sound = w->result ? WOOD_HIGH : WOOD_LOW;
    } else if (h & L) {
        markPalace(g, SCORE_STATE, 0, 0);
        g->sound = WOOD_LOW;
    } else if (h & (LEFT | RIGHT | A)) {
        int shift = gearShift(k, high, w->row);
        int next = (shift + n + ((h & LEFT) ? -1 : 1)) % n;
        int score = (k & SCORE_STATE) / SCORE_STEP;
        score += (int)placeValue(high, w->row) * (next - shift);
        markPalace(g, SCORE_STATE, (unsigned)score * SCORE_STEP, 0);
        g->sound = WOOD_HIGH;
    }
}
