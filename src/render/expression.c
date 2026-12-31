#include "expression.h"
#if defined(__APPLE__)
#include "art.h"
#endif
#include "dungeon.h"
#include "humanoid.h"
#include "furnace.h"
#include "memories.h"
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
    static const float jaw[] = {-.09f, .142f, -.027f, .184f, -.13f, .055f, .066f, -.114f};
    static const float cheek[] = {1.02f, .938f, 1.09f, .993f, .986f, 1.048f, .97f, .947f};
    if (r > 0 && r < 4)
        p.x *= 1 + jaw[style] * (r == 3 ? .277f : 1.f);
    if (r == 3 || r == 4)
        p.x *= cheek[style];
    // Hollow between the brow and cheekbone. Keep the lids turned
    // slightly forward, and catch a narrow strip of light near the temple.
    if (r == 4 && (k == 1 || k == 2))
        p.z -= style >= 6 ? .015f : .008f;
    if (r == 3 && k > 0 && k < 3)
        p.z += .006f;
    float drop = 0;
    // Pull the jaw down as a wide vowel opens. No seam at the chin.
    if (mouth == 3 || mouth == 4 || mouth == 5) {
        float weight = mouth == 5 ? 1 : mouth == 3 ? .77f : .54f;
        if (r == 1 || r == 2) {
            p.z -= weight * (r == 1 ? .006f : .003f);
            drop = weight * (r == 1 ? .007f : .009f) * (1 - k / 6.f);
        }
    }
    // Stay away from adjacent atlas frames, even with mediump UV interpolation.
    float u, v;
    if (bottom) {
        u = 128 * (mouth % 4) + 64 + side * uu[k] * 62;
        v = 420 + 30 * (mouth / 4) + 1 + 28 * clamp((1.55f - b->y) / .113f, 0, 1);
    } else {
        u = style * 64 + 1 + 62 * uu[k];
        v = mood * 52 + 1 + 50 * clamp((1.761f - b->y) / .211f, 0, 1);
    }
#if defined(__APPLE__)
    // The iOS sheet keeps the original mouths at y=420 and adds the
    // six intermediate lid positions beneath them. UVs are normalized
    // in the packed vertex format, with 128 units per original texel.
    if (!bottom && mood >= 8)
        v += 512 - 8 * 52;
    v *= DF_PORTRAIT_WIDTH / (float)DF_PORTRAIT_HEIGHT;
#endif
    float sun = 1 - .093f * side * p.x / .219f;
    // Shadows cast by the hairline, warm reflected light on the cheeks.
    float light = r == 6 ? .81f : r == 7 ? .736f : r == 4 && k == 0 ? 1.06f : 1;
    float warm = r == 3 && k > 0 && k < 4 ? .899f : r == 2 && k > 1 ? .93f : 1;
    return (PrintVertex){transform(head, (V){p.x * side, b->y - drop, p.z}),
                         skin >> 16,
                         (uint8_t)(((skin >> 8) & 255) * warm),
                         (uint8_t)((skin & 255) * warm),
                         (uint8_t)(204 * foil[k] * b->light * sun * light),
                         (uint16_t)(u * 128),
                         (uint16_t)(v * 128)};
}

// Match short vowel poses to the line on screen, then settle into a listening pose.
// This is an animation timer only. It never advances dialogue for the player.
static int syllable(const Game *g, int fallback, bool grave) {
    if (g->speaking < 7)
        return fallback;
    size_t i = (size_t)(g->speaking - 7) / 3;
    if (i >= voiceLength(g))
        return fallback;
    unsigned char c = (unsigned char)g->msg[i];
    if (c >= 'A' && c <= 'Z')
        c += 'a' - 'A';
    switch (c) {
    case ' ':
    case ',':
    case '.':
    case '!':
    case '?':
        return fallback;
    case 'm':
    case 'p':
    case 'b':
        return 8;
    case 's':
    case 'z':
    case 't':
    case 'f':
    case 'v':
        return grave ? 8 : 10;
    case 'a':
    case 'e':
        return grave ? 4 : 5;
    case 'w':
    case 'u':
        return 9;
    case 'o':
        return 3;
    default:
        return 4;
    }
}
void expression(const Game *g, const Joint *head, Color skin, int who, int style) {
    bool player = who < 0;
    bool talking = !player && ((g->page == TALK && g->dialog == who) || guestTalking);
    int clock = g->poseTime + ((who + 1) * 53);
    int mood = 0, mouth = 0, glance = 0;
    if (player && guestTalking) {
        // The stamp is no comfort while Quill reads the returned letters.
        bool grave = quillTroubled(g) || g->roomVoice;
        mouth = syllable(g, grave ? 1 : 11, grave);
        if (grave)
            mood = g->roomVoice == 1 ? 0 : 1;
        else if (g->speaking % 236 > 30 && g->speaking % 236 < 92)
            mood = 7;
    } else if (player) {
        if (g->attack || g->shield || g->dodge) {
            mood = 2;
            mouth = 1;
        } else if (g->p.hp < 28 && g->page == PLAY) {
            mood = 1;
            mouth = 6;
        } else if (g->page == CREATE || g->page == DRESSING) {
            static const int smile[FEATURES] = {0, 11, 2, 7, 0, 11};
            mouth = smile[style];
            if (clock % 353 > 262 && clock % 353 < 290)
                glance = 1;
        } else if (g->page == PLAY && fabsf(g->gait.turn) > .35f)
            glance = g->gait.turn > 0 ? 1 : -1;
    } else {
        if (who == VESKA) {
            mood = 2;
            mouth = 8;
        } else if (who == MALKA) {
            mood = (g->audience.mode == KEY_OFFER || g->audience.mode == KEY_CONFIRM) ? 1 : 0;
            mouth = 1;
        } else if (who == STRANGER) {
            mood = 2;
            mouth = 8;
        } else if (who == BESS) {
            // The lights on the salt steps are a relief to the lamp maker.
            bool home = g->p.lamps == LAMPS_KEPT;
            mood = home ? 7 : 0;
            mouth = home ? 11 : 0;
        } else if (who == KIT) {
            mood = g->p.teaSet ? 7 : 0;
            mouth = g->p.lamps == LAMPS_KEPT ? 2 : 0;
        } else if (who == GUARD) {
            mood = g->p.badges == GRADUATED ? 0 : 2;
            mouth = g->p.badges == GRADUATED ? 11 : 7;
        } else if (who == SMITH || who == ORLA || who == TRADER) {
            mouth = 11;
        } else if (who == KEEPER) {
            mood = g->p.flags & PAID ? 7 : 1;
            mouth = g->p.flags & PAID ? 0 : 8;
        } else if ((who == SHEPHERD && !(g->p.flags & WOOD)) ||
                   (who == YARA && g->p.area == sites[YARA].area && !(g->p.snow & WOKE_RIME))) {
            mood = 1;
            mouth = 1;
        } else if (who == PIP || who == INNKEEPER || who == AMA) {
            mouth = 2;
        } else if (who == HEALER || who == SHEPHERD || who == YARA)
            mood = 7;
        if (g->page == TALK && g->stories.mode == AT_TABLE && !g->p.breakfast) {
            if (g->stories.course < 2 && (who == PIP || who == INNKEEPER)) {
                mood = 1;
                mouth = who == PIP ? 1 : 8;
            } else if (g->stories.course >= 3) {
                mood = 7;
                mouth = 11;
            }
        }
        if (talking) {
            int t = g->speaking;
            int aside = glanceAt(g, who);
            bool dawn = g->stories.mode == QUOTE && g->stories.question;
            if (dawn && who != STRANGER) {
                mood = (t > aside + 18 && t < aside + 101) ? 7 : 0;
                mouth = (who == GUARD || who == SHEPHERD || who == AMA) ? 2 : 11;
            } else if (g->stories.mode == QUOTE && (who == SAGE || who == KEEPER || who == NIM))
                mood = t < 48 ? 1 : 0;
            // A quick sideways glance towards the place in the story.
            // Let each speaker finish with their own listening face.
            if (t >= aside && t < aside + 18 && mood != 2)
                glance = (who == SHEPHERD || who == PIP || who == HEALER) ? -1 : 1;
            if ((who == PIP || who == INNKEEPER || who == TRADER) && t >= 86 && t < 157)
                mood = 7;
            // Malka has a named face even when she borrows a visitor's body.
            // The little jaw finally gives her something to smile at.
            bool grave = who == MALKA && chosenRepair(&g->p) != NEW_JAWS;
            if (grave)
                mood = 1;
            mouth = syllable(g, mouth, grave);
        } else if (actorIndex(who) >= 0 && g->stories.mode != AT_TABLE) {
            const Neighbor *folk = &g->folk[actorIndex(who)];
            if (fabsf(folk->glance) > .17f && mood == 0)
                glance = folk->glance > 0 ? 1 : -1;
        }
    }
    // A short blink at unequal intervals. Never blink on entering a greeting.
    int beat = clock % 463;
#if defined(__APPLE__)
    // Four ticks to close, one resting shut, five to open. Sample at
    // presentation time so a faster display can see the full stroke.
    float age = beat - (beat < 300 ? 126 : 370) - appleDisplay.poseBack;
    int lid = 0;
    if ((!talking || g->speaking > 35) && age > 0 && age < 10) {
        float t = fminf(1, fminf(age * .25f, (10 - age) * .2f));
        lid = (int)floorf(.5f + 8 * (t + .56f * t * (1 - t) * (2 * t - 1)));
    }
    if (lid) {
        static const int eyes[] = {0, 8, 9, 10, 3, 11, 12, 13, 4};
        mood = eyes[lid];
        glance = 0;
    }
#ifdef DF_REPLAY_AUDIT
    if (player || talking)
        appleDisplay.eyelid = lid;
#endif
#else
    if ((!talking || g->speaking > 35) &&
        ((beat >= 126 && beat <= 135) || (beat >= 370 && beat <= 379)))
        mood = (beat >= 128 && beat <= 133) || (beat >= 372 && beat <= 377) ? 4 : 3;
    if (mood == 3 || mood == 4)
        glance = 0;
#endif
    _Static_assert(FEATURES == 6, "face sheet layout");
    assert(style >= 0 && style < FEATURES);
    if (who == KEEPER || who == JORY)
        style = 6;
    if (who == SAGE || who == EDA)
        style = 7;
    assert(printCount + PORTRAIT_POINTS <= COUNT(prints));
    // Leave the outer eye and the cheek break in place. These
    // samples match the roadFace caps in the mesh generator.
    static const int field[] = {0, 1, 3, 4, 6};
    bool fine = player ? fittingRoom(g) : talking;
#if defined(__APPLE__)
    fine = fine || applePortraitMesh(head);
#endif
    int columns = fine ? 7 : COUNT(field);
    for (int side = -1; side <= 1; side += 2) {
        int eye = glance ? (side == glance ? 6 : 5) : mood;
        PrintVertex line[2][7];
        for (int j = 0; j < COUNT(bands); ++j) {
            PrintVertex *row = line[j % 2], *prev = line[1 - j % 2];
            for (int i = 0; i < columns; i++)
                row[i] =
                    vertex(head, skin, side, j, fine ? i : field[i], style, eye, mouth, j <= 3);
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
                        vertex(head, skin, side, j, fine ? i : field[i], style, eye, mouth, false);
        }
    }
}
