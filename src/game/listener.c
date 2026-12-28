#include "game.h"
#include "conversations.h"
#include "hoofbeat.h"

// These are permanent waypoints among Blackroot's old trunks. New path
// detail can refine the walk between them without changing a saved stop.
const Point whiteTrail[LAST_STOP + 1] = {
    {-24, 29},        {-21, 32},         {-17, 35}, {-13, 38}, {-12, 43},
    {-10, 48},        {-13, 51},         {-18, 50}, {-23, 49}, {-28.1f, 51.9f},
    {-31.73f, 54.4f}, {-32.46f, 58.25f}, {-29, 64}, {-23, 68}, {-19, 68}};

bool validListener(const Save *p) {
    unsigned bits = p->listener;
    int n = stagBend(p);
    if ((bits & ~LISTENER_BITS) || n > LAST_STOP ||
        (p->tracked == Q_LISTENER && !listenerKnown(p) && !hasLead(p, Q_LISTENER)))
        return false;
    if ((bits & CALL_PREFIX) && !(bits & DRUM_TAPPED))
        return false;
    if ((bits & WHITE_SKETCH) && !stagCalled(p))
        return false;
    if ((n && !(bits & WHITE_SKETCH)) || (n > BAND_STOP && !(bits & BAND_READ)))
        return false;
    if ((bits & WINTER_WORD) && (n != LAST_STOP || !(bits & ROOT_FOUND)))
        return false;
    return !(bits & MOSS_GIFT) || (bits & WINTER_WORD);
}
const Chapter *listenerChapter(const Save *p) {
    static const Chapter chapters[] = {
        {1,
         {0, BASS_ROOT, "Find the singing roots"},
         "Deep, split tracks go past two smooth roots north of the lamplighter in Blackroot.",
         "Go east across Bellwater, then north from Wick. The moths by the blue ferns tap out a "
         "tune. Try A at the broad root."},
        {1,
         {0, TREBLE_ROOT, "Answer the low note"},
         "The heavy root gave a low note. Another, smaller root lies just east of it.",
         "Use A on the smaller root twice. There's no hurry. The wood remembers each tap."},
        {1,
         {0, TREBLE_ROOT, "Finish the moth song"},
         "Low, high. Something in the trees moved.",
         "Tap the high root once more. If you started over, try low, high, high."},
        {1,
         {0, STAG_TARGET, "L1   Draw the white stag"},
         "A stag with leaves in his antlers answered the moth song. He's watching me.",
         "Stand back a few steps on foot. Keep the stag in view and hold L1 without moving. If he "
         "lifts his ears, wait."},
        {1,
         {0, STAG_TARGET, "Follow the white stag"},
         "When I put my pencil away he turned and looked back. He keeps waiting for me.",
         "Move within eight steps and let go of L1. He'll lead the way. Look for the split "
         "tracks."},
        {1,
         {0, COPPER_BAND, "Read the copper band"},
         "He's rubbing his antlers on an old pipe. There's writing under the moss.",
         "Walk to the copper band southwest of the stag and press A. You can read it again."},
        {1,
         {0, BREAD_ROOT, "Listen at the hollow"},
         "The band says to take the reply back with the question. He's laid his antlers against "
         "the wood.",
         "At the hollow beside his antlers press A. You can listen again whenever you like."},
        {1,
         {0, HEALER, "Tell Ivi what you heard"},
         "A voice inside a root lent the light of one house for one winter. Did anyone come back "
         "in spring?",
         "Take the road back through Bellwater. Look for Ivi in Brindlewick. Talk with A."},
        {0,
         {0, -1, "A spring to remember"},
         "Ivi took my story to the children. In return I got a cloak stitched with soft leaves.",
         "Wear the Mosscloak to quiet your footsteps and see animal tracks. The stag stays by the "
         "hollow. You can still hear the voice."}};
    unsigned bits = p->listener;
    if (!stagCalled(p))
        return chapters + (bits & CALL_PREFIX);
    int n = stagBend(p);
    return chapters + (bits & MOSS_GIFT                        ? 8
                       : bits & WINTER_WORD                    ? 7
                       : n == LAST_STOP                        ? 6
                       : n == BAND_STOP && !(bits & BAND_READ) ? 5
                       : bits & WHITE_SKETCH                   ? 4
                                                               : 3);
}
static float toward(Point from, Point to) {
    return atan2f(to.x - from.x, to.z - from.z);
}
void placeListener(Game *g) {
    const Save *p = &g->p;
    g->stag = (Listener){0};
    if (p->area != BLACKROOT || !stagCalled(p))
        return;
    int n = stagBend(p);
    Point at = whiteTrail[n];
    Point eye = n == LAST_STOP   ? (Point){-20, 70}
                : n == BAND_STOP ? (Point){-15, 41}
                                 : whiteTrail[n + 1];
    g->stag = (Listener){.at = at, .yaw = n ? toward(at, eye) : PI - .36f, .active = true};
}
static void drum(Game *g, bool low) {
    Save *p = &g->p;
    int beat = p->listener & CALL_PREFIX;
    if (beat < 3) {
        beat = low ? 1 : beat ? beat + 1 : 0;
        p->listener = (p->listener & ~CALL_PREFIX) | DRUM_TAPPED | beat;
        if (beat == 3)
            placeListener(g);
    }
    g->stag.knock = low ? -33 : 33;
    g->sound = low ? WOOD_LOW : WOOD_HIGH;
    note(g, beat == 0                    ? "High...    Try the broad root first"
            : beat == 1                  ? "Low    /    The little root answers"
            : beat == 2                  ? "Low   high   /   One more high"
            : p->listener & WHITE_SKETCH ? "The wood sings back"
                                         : "Low   high   high!   Look north   /   L1");
}
// Listening is repeatable. Reading a clue before its introduction does
// not require reading it a second time, or meeting Ivi first.
const char *listenRoot(Game *g, int i) {
    Save *p = &g->p;
    unsigned before = p->listener;
    const char *reply = NULL;
    if (i == BASS_ROOT || i == TREBLE_ROOT)
        drum(g, i == BASS_ROOT);
    else if (i == COPPER_BAND) {
        p->listener |= BAND_READ;
        g->sound = WOOD_HIGH;
        reply = "A copper pipe is nearly lost inside the root. Someone punched letters in the "
                "band. 'When you ask for light, carry the reply back too.'";
    } else {
        p->listener |= ROOT_FOUND;
        if (stagBend(p) == LAST_STOP) {
            p->listener |= WINTER_WORD;
            g->sound = OVEN_DOOR;
            g->stag.echo = 152;
            reply = "An oven door squeaks twice. 'Yes, you can have our light. One winter. Come "
                    "back and ask in spring. Oh, love, the bread!' A child laughs.";
        } else {
            g->sound = RUSTLE;
            reply = "Two grooves in the wood, as if something rested its antlers here. Split "
                    "hoofprints go south to the singing roots near Wick.";
        }
    }
    if (before != p->listener) {
        leadQuest(g, Q_LISTENER);
        g->save = 1;
    }
    return reply;
}
const char *tellIvi(Game *g) {
    g->p.listener |= MOSS_GIFT;
    g->wild.ivi = IVI_CLOAK;
    gainExperience(&g->p, 38);
    earnedOutfit(g, MOSSCLOAK);
    g->save = 1;
    return "One winter. I'll tell the children the whole thing, burnt bread and all. Here. A cloak "
           "of soft leaves. See if you can sneak up on spring.";
}

static void forwardStep(Game *g, float d) {
    Save *p = &g->p;
    Listener *a = &g->stag;
    int n = stagBend(p);
    bool here = n == BAND_STOP && !(p->listener & BAND_READ);
    bool waiting = here || n == LAST_STOP || !(p->listener & WHITE_SKETCH);
    // Lift the rack clear of the ferrules before turning to climb.
    if (!waiting && a->bow > 0) {
        a->bow = fmaxf(0, a->bow - .033f);
        return;
    }
    bool walk = !waiting && d < 10 && !a->alert && !a->glass && !g->fight.conflict;
    bool touching = (here || n == LAST_STOP) && !a->alert && d < 18;
    Point to = here ? (Point){-15, 41} : n == LAST_STOP ? (Point){-20, 70} : whiteTrail[n + 1];
    float face = toward(a->at, to);
    if (n == 0 && !walk && a->speed < .01f)
        face = PI - .36f;
    float turn = remainderf(face - a->yaw, 2 * PI);
    a->yaw += clamp(turn, -.065f, .065f);
    float left = dist(to.x - a->at.x, to.z - a->at.z);
    float speed = walk && fabsf(turn) < .65f ? clamp((10 - d) * .95f, .6f, 3.25f) : 0;
    a->speed += clamp(speed - a->speed, -.16f, .12f);
    a->look += clamp((!walk && !touching ? 1.f : 0.f) - a->look, -.05f, .05f);
    float prev = a->bow;
    a->bow += clamp((touching && fabsf(turn) < .45f ? 1.f : 0.f) - a->bow, -.022f, .022f);
    if (prev < 1 && a->bow >= 1 && !g->sound)
        g->sound = WOOD_LOW;
    if (waiting || !a->speed)
        return;
    float step = fminf(left, a->speed * DT);
    a->phase = nextStride(a->phase, step, WHITE_SCALE, a->speed / (GALLOP_SPEED * WHITE_SCALE));
    if (step < left) {
        a->at.x += step * sinf(face);
        a->at.z += step * cosf(face);
        return;
    }
    a->at = to;
    ++n;
    p->listener += 1 << WALK_SHIFT;
    if (n == LAST_STOP || (n == BAND_STOP && !(p->listener & BAND_READ))) {
        a->speed = 0;
        note(g, n == LAST_STOP ? "Two grooves in the hollow" : "A branch bound with copper");
        g->save = 1;
    }
}
void listenForStag(Game *g, Cmd c) {
    Listener *a = &g->stag;
    Save *p = &g->p;
    if (a->knock)
        a->knock += a->knock < 0 ? 1 : -1;
    if (!a->active)
        return;
    if (a->echo) {
        if (a->echo == 145 && !g->sound)
            g->sound = OVEN_DOOR;
        if ((a->echo == 122 || a->echo == 90) && !g->sound)
            g->sound = WOOD_HIGH;
        a->echo--;
    }
    float x = a->at.x - p->x, z = a->at.z - p->z;
    float d = dist(x, z);
    if (d < 11 && (g->attack || g->dodge || (d < 2.45f && !(p->listener & WHITE_SKETCH))))
        a->alert = 50;
    else if (a->alert)
        a->alert--;
    bool close = d < 12 && d >= 2.45f;
    a->glass = close && !p->riding && !g->moving && !g->y && !g->fight.conflict && !drawing(g) &&
               !a->alert && !g->wild.progress && !g->attack && !g->dodge && (c.held & L) &&
               !(c.hit & A) && x * sinf(p->yaw) + z * cosf(p->yaw) > .817f * d &&
               clear(BLACKROOT, p->x, p->z, a->at.x, a->at.z);
    if (!a->glass)
        a->still = 0;
    else if (!(p->listener & WHITE_SKETCH) && ++a->still == STAG_WATCH) {
        p->listener |= WHITE_SKETCH;
        g->save = 1;
        g->sound = CHIME;
        note(g, "White stag!  Release L1 and follow");
    }
    forwardStep(g, d);
}
