#include "humanoid.h"
#include "memories.h"

// The hand, the eyes and the speaker's weight shift answer the same
// cue. Read time remains the player's choice, including during a gesture.
typedef struct {
    int cue, hand, start;
    float tilt;
} Manner;
static const Manner lines[] = {
    [KEEPER] = {FINGER_POINT, 1, 64, -.087f},   [SMITH] = {PALM_UP, 0, 38, .047f},
    [INNKEEPER] = {OPEN_HAND, 1, 18, -.062f},   [TRADER] = {PALM_UP, 1, 48, .088f},
    [SHEPHERD] = {FINGER_POINT, 0, 56, -.127f}, [PIP] = {OPEN_HAND, 0, 15, .162f},
    [SAGE] = {SPECTACLES, 1, 65, .052f},        [GUARD] = {SALUTE, 1, 32, .012f},
    [HEALER] = {PROMISE, 0, 48, -.081f},        [STRANGER] = {FINGER_POINT, 1, 81, .057f},
    [AMA] = {OPEN_HAND, 1, 13, -.117f},         [ORLA] = {SPECTACLES, 1, 34, .109f},
    [NIM] = {PROMISE, 1, 49, -.058f},           [YARA] = {FINGER_POINT, 1, 44, -.117f},
    [EDA] = {OPEN_HAND, 0, 45, .08f},           [JORY] = {FINGER_POINT, 1, 55, -.15f},
    [BESS] = {PALM_UP, 0, 61, .107f},           [KIT] = {OPEN_HAND, 1, 19, -.17f},
    [HOBB] = {PALM_UP, 1, 36, .135f},           [IRIS_WAIN] = {FINGER_POINT, 0, 21, -.114f},
    [TANSY] = {PALM_UP, 1, 19, .08f},           [JOSS] = {OPEN_HAND, 0, 49, -.095f},
    [BROCK] = {PROMISE, 1, 41, -.076f},         [DOT] = {FINGER_POINT, 0, 12, .148f},
    [SEDGE] = {OPEN_HAND, 1, 27, -.1f},          [POLLARD] = {PALM_UP, 0, 36, .09f}};

// A second delivery for the sunrise. Fen finally drops the salute,
// Pip offers a hand to the cat and Yara waves through the ice.
static Manner delivery(const Game *g, int role) {
    static const Manner dawn[] = {
        [KEEPER] = {PROMISE, 0, 63, .047f},      [SMITH] = {FINGER_POINT, 1, 71, -.092f},
        [INNKEEPER] = {PALM_UP, 0, 28, .095f},   [TRADER] = {FINGER_POINT, 0, 45, -.086f},
        [SHEPHERD] = {OPEN_HAND, 1, 50, .115f},  [PIP] = {PALM_UP, 0, 23, -.154f},
        [SAGE] = {OPEN_HAND, 0, 75, .078f},      [GUARD] = {PALM_UP, 0, 57, -.127f},
        [HEALER] = {PALM_UP, 1, 41, .095f},      [STRANGER] = {PROMISE, 1, 83, .086f},
        [AMA] = {FINGER_POINT, 1, 43, .109f},    [ORLA] = {OPEN_HAND, 0, 55, -.122f},
        [NIM] = {FINGER_POINT, 1, 62, .083f},    [YARA] = {OPEN_HAND, 0, 94, -.08f},
        [EDA] = {PALM_UP, 1, 56, -.12f},         [JORY] = {PROMISE, 0, 69, .09f},
        [BESS] = {PROMISE, 1, 29, -.068f},       [KIT] = {FINGER_POINT, 0, 17, -.136f},
        [HOBB] = {OPEN_HAND, 0, 48, -.095f},     [IRIS_WAIN] = {PROMISE, 1, 32, .13f},
        [TANSY] = {FINGER_POINT, 0, 30, -.104f}, [JOSS] = {PROMISE, 0, 53, .112f},
        [BROCK] = {OPEN_HAND, 0, 58, .098f},     [DOT] = {PALM_UP, 1, 16, -.139f},
        [SEDGE] = {FINGER_POINT, 0, 33, .12f},   [POLLARD] = {OPEN_HAND, 1, 44, -.11f}};
    if (g->stories.mode == AT_TABLE) {
        if (role == PIP && !g->p.breakfast && g->stories.course == 1)
            return (Manner){PROMISE, 1, 12, -.066f};
        return dawn[role];
    }
    if (g->stories.mode == FINISHED_QUILT)
        return (Manner){PROMISE, 1, 21, .091f};
    if (g->stories.mode == QUOTE && g->stories.question)
        return dawn[role];
    return lines[role];
}
int glanceAt(const Game *g, int role) {
    // A visiting engineer has her own hands and face. Only the
    // original cast has entries in the resident delivery tables.
    if ((unsigned)role >= COUNT(lines))
        return 60;
    return delivery(g, role).start + 16;
}
static float rise(float t) {
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}
void storytelling(const Game *g, Pose *p) {
    Manner m = delivery(g, p->role);
    if (p->role == SHEPHERD)
        m.hand = 0; // Keep the crook in the other hand.
    float t = g->speaking - m.start;
    float turn = rise((t + 4) / 18) * rise((49 - t) / 24);
    float emphasis = rise(t / 24) * rise((76 - t) / 26);
    float side = m.hand ? 1 : -1;
    float alive = sinf(.041f * g->poseTime + p->role);
    p->talking = true;
    p->hand = m.hand;
    p->cue = m.cue;
    p->gesture = emphasis;
    p->swing = sinf(t * .201f) * emphasis;
    p->turn = .076f + .029f * alive - .114f * side * emphasis;
    p->lean = -.019f + .024f * alive + .084f * turn;
    p->look = -.181f + .038f * alive + (m.cue == FINGER_POINT ? .323f : .08f) * side * turn;
    p->tilt = m.tilt * (.27f + .73f * turn) + .047f * alive;
    float intonation = clamp((3 * voiceLength(g) + 8.f - g->speaking) * .045f, 0, 1);
    p->nod = (.056f * sinf(.099f * g->speaking) + .032f * sinf(.17f * g->speaking)) * intonation;
    if (m.cue == PROMISE || m.cue == SALUTE)
        p->nod += .151f * turn;
}

// Everybody who came to the valley later. They change what they're doing with
// their hands every couple of seconds, and stop when they've finished talking.
void guestTalk(const Game *g, Pose *p, int seed) {
    static const uint8_t cues[] = {OPEN_HAND, PALM_UP, FINGER_POINT, OPEN_HAND, PROMISE, PALM_UP, FINGER_POINT};
    if (g->roomVoice == 1 && (g->p.table & ALL_ANSWERED) == ALL_ANSWERED)
        return; // The traveler is looking at the raised hands.
    int beat = g->speaking / 118, t = g->speaking % 118 - 14, pick = seed * 3 + beat;
    float left = clamp((3 * voiceLength(g) + 8.f - g->speaking) * .045f, 0, 1);
    float emphasis = rise(t / 24.f) * rise((86 - t) / 26.f) * left;
    float alive = sinf(.041f * g->poseTime + seed), turn = rise((t + 4) / 18.f) * rise((62 - t) / 24.f) * left;
    p->talking = true;
    p->hand = (seed + beat) & 1;
    p->cue = cues[pick % COUNT(cues)];
    if (g->roomVoice == 1) {
        // A silent direction. No second point when the page is left open.
        p->hand = 0;
        p->cue = FINGER_POINT;
        emphasis = beat ? 0 : rise(t / 24.f) * rise((96 - t) / 24.f);
        turn = emphasis;
    } else if (g->dialog == MALKA) {
        // Two measured beats. Bring her hand in on the names, then
        // show the little stove with her palm. The oath has its own cue.
        p->hand = beat ? 0 : 1;
        p->cue = beat ? PALM_UP : PROMISE;
        emphasis *= beat ? .65f : .82f;
        turn *= .58f;
    } else if (quillTroubled(g)) {
        p->cue = OPEN_HAND;
        emphasis *= .32f;
    }
    float side = p->hand ? 1 : -1;
    p->gesture = emphasis;
    p->swing = sinf(t * .201f) * emphasis;
    p->turn = .029f * alive - .1f * side * emphasis;
    p->lean = -.01f + .024f * alive + .07f * turn;
    p->look = .038f * alive + (p->cue == FINGER_POINT ? .3f : .07f) * side * turn;
    p->tilt = .05f * alive + .07f * side * turn;
    p->nod = (.056f * sinf(.099f * g->speaking) + .032f * sinf(.17f * g->speaking)) * left + (p->cue == PROMISE ? .12f * turn : 0);
}

bool speakingHand(Joint *j, const Pose *p, int k) {
    if (k != p->hand)
        return false;
    float s = k ? 1 : -1, w = p->gesture;
    float lean = .021f * p->swing;
    float tilt = 0, yaw = 0, roll = 0;
    V high;
    switch (p->cue) {
    case FINGER_POINT:
        high = (V){s * .602f, 1.317f + lean, .322f};
        roll = -s * .921f;
        tilt = .096f;
        yaw = .23f * s;
        break;
    case SPECTACLES:
        high = (V){0};
        tilt = -.281f;
        roll = s * .109f;
        yaw = .59f * s;
        break;
    case SALUTE:
        high = (V){0};
        roll = s * .949f;
        tilt = -.141f;
        yaw = .682f * s;
        break;
    case PROMISE:
        high = (V){s * .109f, 1.169f + lean * .5f, .296f};
        roll = -1.106f * s;
        tilt = .233f;
        yaw = 2.914f * s;
        break;
    case PALM_UP:
        high = (V){s * .467f, 1.235f + lean * 1.8f, .369f};
        roll = .38f * s;
        yaw = 2.92f * s;
        tilt = -1.003f;
        break;
    default:
        high = (V){s * (.439f + .031f * p->swing), 1.417f + lean, .294f};
        roll = s * (.116f + .381f * p->swing);
        tilt = .093f;
        yaw = .081f * s;
    }
    Joint *open = j + SIGNING;
    rotateJoint(open, j + RIBS, (V){0}, .42f * (1 - w) + w * tilt, -.45f * s * (1 - w) + yaw * w,
                ((p->cue == FINGER_POINT || p->cue == PROMISE ? -1 : 1) * s * 1.91f) * (1 - w) +
                    roll * w);
    open->x = scaleV(open->x, s);
    if (p->cue == SPECTACLES || p->cue == SALUTE) {
        // Touch the lower rim or the gold band with the index finger.
        // Solve from the head each tick, including through a nod.
        V target =
            p->cue == SPECTACLES ? (V){s * .132f, 1.554f, .273f} : (V){s * .183f, 1.746f, .271f};
        V tip = vector(open, (V){-.066f, .139f, .013f});
        V world = transform(j + NECK, target);
        high = localVector(j + RIBS, addV(world, scaleV(addV(tip, j[RIBS].pos), -1)));
        high.z += .157f * (1 - w);
    }
    V rest = {s * .344f, .829f, .29f};
    V aim = addV(scaleV(rest, 1 - w), scaleV(high, w));
    reachHand(j, k, aim, (V){s * .65f, -1, -.439f}, 0);
    V grip = transform(j + PALM_L + k, (V){s * .285f, .677f, .094f});
    open->pos = addV(grip, scaleV(open->y, -.051f));
    return true;
}
