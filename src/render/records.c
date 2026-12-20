#include "dungeon.h"

// The brass ruler and the log share a sign. This is the rising phrase a
// bellwing sings, seen long before anyone needs to play the pipes.
typedef struct {
    V o;
    bool book;
} Surface;

static V ink(Surface page, float x, float y, float depth) {
    V v = page.o;
    v.x += x;
    v.y += page.book ? depth : y;
    v.z += page.book ? y : -depth;
    return v;
}

static void stripe(Surface p, float x, float y, float w, float h, Color color) {
    quad(ink(p, x, y, 0), ink(p, x + w, y, 0), ink(p, x + w, y + h, 0), ink(p, x, y + h, 0), color);
}

// Chiseled capitals on a three by five grid. Join consecutive bits so the
// six names do not cost one quad per pixel in the finished room.
static void mark(Surface p, float x, float y, float unit, const char *text, Color c) {
    const char letters[] = "CINDERAY1";
    const unsigned char rows[][5] = {{7, 4, 4, 4, 7}, {7, 2, 2, 2, 7}, {5, 5, 5, 5, 5},
                                     {6, 5, 5, 5, 6}, {7, 4, 7, 4, 7}, {6, 5, 6, 5, 5},
                                     {2, 5, 7, 5, 5}, {5, 5, 2, 2, 2}, {2, 6, 2, 2, 7}};
    for (; *text; ++text, x += unit * 4) {
        int n = 0;
        while (letters[n] && letters[n] != *text)
            ++n;
        if (!letters[n])
            continue;
        if (*text == 'N') {
            quad(ink(p, x, y + 5 * unit, 0), ink(p, x + unit, y + 5 * unit, 0),
                 ink(p, x + 3 * unit, y, 0), ink(p, x + 2 * unit, y, 0), c);
        }
        for (int k = 0; k < 5; k++) {
            unsigned mask = rows[n][k];
            for (int i = 0; i < 3;) {
                if (!(mask & (4u >> i))) {
                    ++i;
                    continue;
                }
                int j = i;
                while (i < 3 && (mask & (4u >> i)))
                    i++;
                stripe(p, x + unit * j, y + unit * (4 - k), unit * (i - j), unit, c);
            }
        }
    }
}

static void song(Surface p, float x, float y, float scale, Color dark, Color bright) {
    for (int i = 0; i < 3; i++) {
        float a = x + scale * 2.8f * i, b = y + scale * i;
        V n = ink(p, a, b + 1.36f * scale, .002f), s = ink(p, a, b - 1.36f * scale, .002f);
        tri(ink(p, a - 1.13f * scale, b, .002f), n, s, dark);
        tri(ink(p, a + 1.13f * scale, b, .002f), s, n, bright);
    }
}

void growthChart(void) {
    const Site *s = sites + TALLY;
    box3(s->x, .01f, s->z, .747f, 4.69f, .361f, BASALT);
    Surface plaque = {{s->x, 0, s->z - .377f}, false};
    stripe(plaque, -.741f, .033f, .055f, 4.624f, COPPER);
    stripe(plaque, .686f, .033f, .055f, 4.624f, COPPER);
    stripe(plaque, -.678f, 4.573f, 1.355f, .065f, BRONZE);
    for (int i = 0; i < 6; i++) {
        float h = .282f + .762f * i;
        stripe(plaque, -.632f, h, 1.256f, .037f, 0x6ddadd);
        mark(plaque, -.584f, h + .091f, .051f, "CINDER", PEARL);
        if (i == 0)
            song(plaque, -.271f, h + .504f, .085f, 0xffaf42, 0xffed97);
        else
            for (int j = 0; j < 2; j++)
                stripe(plaque, -.676f, h - .124f * j - .092f, .116f, .038f, COPPER);
    }
}

// The last day entry survives as a date, a dark ridge and a bee drawn
// between the lines. The dialogue supplies the transcription.
void keepersLog(void) {
    const Site *s = sites + MEMORY;
    box3(s->x, 0, s->z, .715f, 1.067f, .49f, BRONZE);
    box3(s->x, 1.05f, s->z, .596f, .039f, .421f, 0x822e33);
    for (int j = -1; j <= 1; j += 2)
        box3(s->x + j * .291f, 1.083f, s->z, .263f, .071f, .391f, 0xffdda6);
    Surface page = {{s->x, 1.163f, s->z}, true};
    const Color tea = 0x804438, purple = 0x412445, amber = 0xbd5128;
    for (int i = -1; i <= 1; i += 2) {
        stripe(page, i * .502f - .014f, -.36f, .013f, .72f, amber);
        stripe(page, i * .277f - .215f, .345f, .423f, .011f, amber);
    }
    mark(page, .078f, .189f, .0212f, "DAY 1", purple);
    for (int i = 0; i < 6; i++) {
        float y = .127f - i * .051f;
        stripe(page, .079f, y, i == 5 ? .113f : (i == 3 ? .26f : .365f), .013f, tea);
    }
    song(page, .137f, -.259f, .044f, purple, amber);
    // A copper halo behind the mountains.
    V last = ink(page, -.273f, .278f, .002f);
    for (int i = 1; i <= 12; i++) {
        float a = i * PI / 6;
        V next = ink(page, -.273f + .122f * sinf(a), .156f + .122f * cosf(a), .002f);
        tri(last, next, ink(page, -.273f, .156f, .002f), amber);
        last = next;
    }
    for (int i = 0; i < 3; i++) {
        float x = -.437f + i * .127f, h = i == 1 ? .225f : .136f;
        tri(ink(page, x - .056f, -.034f, .006f), ink(page, x + .034f, h, .006f),
            ink(page, x + .13f, -.034f, .006f), purple);
        tri(ink(page, x + .012f, h * .7f, .009f), ink(page, x + .034f, h, .009f),
            ink(page, x + .061f, h * .7f, .009f), 0xffecae);
    }
    for (int j = 0; j < 2; j++)
        stripe(page, -.458f, -.085f - j * .041f, .37f - j * .107f, .012f, tea);
    // A striped body, wings and a trail leading into the fold.
    for (int j = 0; j < 5; j++)
        stripe(page, -.266f + j * .022f, -.292f + (j == 0 ? .014f : 0), .022f,
               j == 0 ? .045f : .07f, j % 2 ? amber : purple);
    for (int j = -1; j <= 1; j += 2)
        quad(ink(page, -.211f, -.23f, .005f), ink(page, -.21f + j * .057f, -.172f, .005f),
             ink(page, -.213f + j * .086f, -.201f, .005f),
             ink(page, -.215f + j * .037f, -.24f, .005f), tea);
    for (int j = 0; j < 4; j++)
        stripe(page, -.447f + .049f * j, -.264f + .042f * sinf(j * 1.42f), .022f, .014f, purple);
}

void recordCamera(int site) {
    const Site *s = sites + site;
    bool book = site == MEMORY;
    eye = (V){s->x, book ? 2.578f : .615f, s->z - (book ? 1.124f : 8.52f)};
    yaw = 0;
    pitch = book ? 1.123f : -.006f;
}
