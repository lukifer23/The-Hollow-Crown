#include "expression.h"
#include <assert.h>

PrintVertex prints[(RESIDENTS + 1) * PORTRAIT_POINTS];
int printCount;

// Cross sections from the middle of the face over the cheek to the nape.
// Map only the front of the face. The other vertices sample bare skin.
typedef struct {
    float y, light;
    Point rim[7];
} Band;
// clang-format off
static const Band bands[] = {
    {1.397,.77,{{0,.163},{.036,.156},{.059,.133},{.077,.112},{.091,.032},{.053,-.048},{0,-.069}}},
    {1.437,.92,{{0,.201},{.061,.194},{.098,.176},{.138,.129},{.136,.041},{.091,-.09},{0,-.126}}},
    {1.485,.99,{{0,.218},{.073,.21},{.127,.18},{.161,.144},{.182,.029},{.128,-.114},{0,-.141}}},
    {1.55,1.04,{{0,.226},{.086,.219},{.14,.201},{.189,.153},{.212,.017},{.163,-.132},{0,-.177}}},
    {1.636,1.02,{{0,.228},{.086,.219},{.14,.199},{.19,.155},{.218,.014},{.166,-.147},{0,-.186}}},
    {1.701,1.07,{{0,.235},{.086,.228},{.14,.205},{.19,.159},{.219,.017},{.174,-.149},{0,-.189}}},
    {1.761,.99,{{0,.219},{.086,.212},{.14,.19},{.19,.145},{.217,.013},{.178,-.146},{0,-.181}}},
    {1.824,.94,{{0,.177},{.073,.168},{.115,.143},{.151,.118},{.18,.022},{.143,-.111},{0,-.144}}},
    {1.885,.87,{{0,.092},{.04,.087},{.068,.076},{.094,.054},{.11,.019},{.073,-.069},{0,-.078}}},
};
// clang-format on
_Static_assert(COUNT(bands) == 9, "face budget");
static const float foil[7] = {1, .994f, .963f, .91f, .797f, .77f, .74f};
static const float uu[7] = {0, .45f, .737f, 1, 1, 1, 1};

static PrintVertex vertex(const Joint *head, Color skin, int side, int r, int k, int style,
                          int mood, int mouth, bool bottom) {
    const Band *b = bands + r;
    Point p = b->rim[k];
    static const float jaw[FEATURES] = {-.049f, .093f, .053f, .072f, -.07f, .021f};
    if (r > 0 && r < 4)
        p.x *= 1 + jaw[style] * (r == 3 ? .416f : 1.f);
    // Stay away from adjacent atlas frames, even with mediump UV interpolation.
    float u, v;
    if (bottom) {
        u = 128 * (mouth % 4) + 64 + side * uu[k] * 62;
        v = 430 + 40 * (mouth / 4) + 2 + 36 * clamp((1.55f - b->y) / .113f, 0, 1);
    } else {
        u = style * 84 + 1 + 82 * uu[k];
        v = mood * 86 + 1 + 84 * clamp((1.761f - b->y) / .211f, 0, 1);
    }
    float sun = 1 - .064f * side * p.x / .219f;
    return (PrintVertex){
        transform(head, (V){p.x * side, b->y, p.z}), skin >> 16,          skin >> 8,          skin,
        (uint8_t)(204 * foil[k] * b->light * sun),   (uint16_t)(u * 128), (uint16_t)(v * 128)};
}

// Match short vowel poses to the line on screen, then settle into a listening pose.
// This is an animation timer only. It never advances dialogue for the player.
static int syllable(const Game *g, int fallback) {
    size_t i = (size_t)g->speaking / 3;
    if (i >= strlen(g->msg))
        return fallback;
    switch (g->msg[i]) {
    case ' ':
    case ',':
    case '.':
    case '!':
    case '?':
    case 'm':
    case 'p':
    case 'b':
        return 0;
    case 'a':
    case 'A':
    case 'e':
    case 'E':
        return 5;
    case 'u':
    case 'o':
    case 'O':
        return 3;
    default:
        return 4;
    }
}
void expression(const Game *g, const Joint *head, Color skin, int who, int style) {
    bool player = who < 0;
    bool talking = !player && g->page == TALK && g->dialog == who;
    int clock = g->poseTime + ((who + 1) * 53);
    int mood = 0, mouth = 0;
    if (player) {
        if (g->attack || g->shield || g->dodge) {
            mood = 2;
            mouth = 1;
        } else if (g->p.hp < 28 && g->page == PLAY) {
            mood = 1;
            mouth = 6;
        } else if (g->page == CREATE || g->page == DRESSING)
            mouth = style == 1 || style == 3 ? 7 : style == 4 ? 0 : 2;
    } else {
        if (who == GUARD || who == STRANGER) {
            mood = 2;
            mouth = 7;
        } else if ((who == SHEPHERD && !(g->p.flags & WOOD)) ||
                   (who == YARA && !(g->p.snow & WOKE_RIME))) {
            mood = 1;
            mouth = 1;
        } else if (who == PIP || who == INNKEEPER || who == TRADER) {
            mouth = 2;
        }
        if (talking)
            mouth = syllable(g, mouth);
    }
    // A short blink at unequal intervals. Never blink on entering a greeting.
    int beat = clock % 463;
    if ((!talking || g->speaking > 35) &&
        ((beat >= 126 && beat <= 135) || (beat >= 370 && beat <= 379)))
        mood = (beat >= 128 && beat <= 133) || (beat >= 372 && beat <= 377) ? 4 : 3;
    assert(style >= 0 && style < 6);
    assert(printCount + PORTRAIT_POINTS <= COUNT(prints));
    // Leave the outer eye and the cheek break in place. These
    // samples match the roadFace caps in the mesh generator.
    static const int field[] = {0, 1, 3, 4, 6};
    bool fine = player ? fittingRoom(g) : talking;
    int columns = fine ? 7 : COUNT(field);
    for (int side = -1; side <= 1; side += 2) {
        PrintVertex line[2][7];
        for (int j = 0; j < COUNT(bands); ++j) {
            PrintVertex *row = line[j % 2], *prev = line[1 - j % 2];
            for (int i = 0; i < columns; i++)
                row[i] =
                    vertex(head, skin, side, j, fine ? i : field[i], style, mood, mouth, j <= 3);
            if (!j)
                continue;
            for (int i = 0; i + 1 < columns; i++) {
                prints[printCount++] = prev[i];
                prints[printCount++] = row[i];
                prints[printCount++] = row[i + 1];
                prints[printCount++] = prev[i];
                prints[printCount++] = row[i + 1];
                prints[printCount++] = prev[i + 1];
            }
            if (j == 3)
                for (int i = 0; i < columns; i++)
                    row[i] =
                        vertex(head, skin, side, j, fine ? i : field[i], style, mood, mouth, false);
        }
    }
}
