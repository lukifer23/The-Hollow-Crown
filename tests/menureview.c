// Optional host check for overlapping labels during recorded menu use.
// Run the actual input handlers and HUD, skipping GL work and world drawing.
// Glyph advances approximate ink. Compare flagged frames at 640 by 480.
#include "interface.h"
#include "dungeon.h"
#include "platform.h"
#include "roadbook.h"
#include "longnames.h"
#include <assert.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

#ifdef NDEBUG
#error The menu review needs assertions
#endif

// Match the renderer's prototypes at compile time, even for the no-op art.
#define WRAP(fn) extern __typeof__(fn) __wrap_##fn
WRAP(inkFace);
WRAP(cordStrip);
WRAP(logo);
WRAP(atlasWindow);
WRAP(fieldPlate);
WRAP(drawChapter);
WRAP(drawChapterAt);
WRAP(jigsawSheet);
WRAP(rect);
WRAP(icon);
WRAP(label);
WRAP(paragraph);
#undef WRAP

void __wrap_inkFace(Point a, Point b, Point c, Color ink, int alpha) {
    (void)a, (void)b, (void)c, (void)ink, (void)alpha;
}
void __wrap_cordStrip(int x, int y, int w, int rise, int h, Color c) {
    (void)x, (void)y, (void)w, (void)rise, (void)h, (void)c;
}
void __wrap_logo(void) {}
void __wrap_atlasWindow(int u, int v, int pixels, float x, float y, float size) {
    (void)u, (void)v, (void)pixels, (void)x, (void)y, (void)size;
}
void __wrap_fieldPlate(int id, int x, int y, int stage) {
    (void)id, (void)x, (void)y, (void)stage;
}
void __wrap_drawChapter(int x, int y, int i) {
    (void)x, (void)y, (void)i;
}
void __wrap_drawChapterAt(int x, int y, int w, int h, int i) {
    (void)x, (void)y, (void)w, (void)h, (void)i;
}
void __wrap_jigsawSheet(int x, int y, int w, int h, int p, int side, const signed char *order, int gap) {
    (void)x, (void)y, (void)w, (void)h, (void)p, (void)side, (void)order, (void)gap;
}
void __wrap_rect(int x, int y, int w, int h, Color c, int a) {
    (void)x, (void)y, (void)w, (void)h, (void)c, (void)a;
}
void __wrap_icon(int x, int y, int size, int id, Color c) {
    (void)x, (void)y, (void)size, (void)id, (void)c;
}

typedef struct {
    int x, y, right, end;
    char text[256];
} Box;
static Box boxes[384];
static int count, tick, page, menuRow, errors;
static const char *journey;
static bool readingNames;
static void problem(const char *kind, const Box *a, const Box *b) {
    if (++errors > 20 || !journey)
        return;
    if (readingNames)
        fputs("Wide names / ", stderr);
    fprintf(stderr, "%s frame %d, tick %d, page %d row %d, %s at %d,%d..%d  %s", journey,
            (tick - 1) / 2, tick, page, menuRow, kind, a->x, a->y, a->right, a->text);
    if (b)
        fprintf(stderr, " / %d,%d..%d  %s", b->x, b->y, b->right, b->text);
    fputc('\n', stderr);
}

void __wrap_label(int x, int y, int size, Color c, const char *fmt, ...) {
    (void)c;
    char line[sizeof boxes[0].text];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    assert(n >= 0 && (size == 0 || size == 1) && (size_t)n < sizeof line);
    if (x < 0)
        x = -x - lineWidth(line, size) / 2;
    // Keep padding for centering, then exclude it from collisions.
    char *s = line;
    while (*s == ' ') {
        ++s;
        x += advance(' ', size);
    }
    if (!*s)
        return;
    int len = (int)strlen(s);
    while (s[len - 1] == ' ')
        s[--len] = 0;
    assert(count < COUNT(boxes));
    Box *a = boxes + count;
    *a = (Box){.x = x, .y = y, .right = x + lineWidth(s, size), .end = y + (size ? 25 : 18)};
    memcpy(a->text, s, len + 1);
    if (x < 0 || a->right > 640 || y < -1 || a->end > 480)
        problem("edge", a, NULL);
    // A single shared column or two rows of leading are not a collision.
    for (int i = 0; i < count; ++i) {
        const Box *b = boxes + i;
        if (a->x + 1 < b->right && b->x + 1 < a->right && a->y + 2 < b->end && b->y + 2 < a->end)
            problem("overlap", a, b);
    }
    ++count;
}

int __wrap_paragraph(const char *s, int x, int y, int width, Color c) {
    while (*s) {
        int n = lineSpan(s, width);
        __wrap_label(x, y, 0, c, "%.*s", n, s);
        s = nextLine(s, n);
        y += 25;
    }
    return y;
}

static void calibration(void) {
    // Call the production symbols so a missing linker redirect fails here.
    label(-320, 25, 0, CREAM, "One");
    assert(count == 1 && !errors && boxes[0].x < 320 && boxes[0].right > 320);
    label(320, 25, 0, GOLD, "Two");
    assert(errors == 1);
    label(632, 75, 0, CREAM, "Lost");
    assert(errors == 2);
    paragraph("Upper\nLower", 44, 124, 280, GOLD);
    assert(count == 5 && errors == 2 && boxes[4].y == 149);
    label(44, 148, 0, CREAM, "Next row");
    assert(errors == 3);
    count = errors = 0;
}

// A traveler can read ahead. Check the lessons that are one button
// away with the very same gear, rank and magic at this stop. Count only
// actual controller ticks below.
static void neighboringLessons(const Game *g) {
    Game look = *g;
    for (int pageNo = 0; pageNo < 2 * SKILL_COUNT; ++pageNo) {
        look.markGrowth = pageNo >= SKILL_COUNT;
        look.markLesson = !look.markGrowth;
        look.row = menuRow = pageNo % SKILL_COUNT;
        count = 0;
        marksPanel(&look);
        assert(count);
        for (int i = 0; i < count; ++i) {
            Box *b = boxes + i;
            if (b->x < 40 || b->right > 600 || b->y < 28 || b->end > 450)
                problem("outside lesson", b, NULL);
        }
    }
}

static void waitingCoins(const Game *g) {
    Game look = *g;
    look.p.gold = MAX_COINS;
    for (int set = 1; set < 8; ++set) {
        look.p.fishPay = set & 1 ? 104 : 0;
        look.p.clubPay = set & 2 ? 65 : 0;
        look.p.huntPay = set & 4 ? 360 : 0;
        count = 0;
        moneyPanel(&look);
        int found = 0;
        for (int i = 0; i < count; ++i) {
            Box *b = boxes + i;
            if (b->y != 411)
                continue;
            if (b->x < 40 || b->right > 600)
                problem("outside accounts", b, NULL);
            if (strstr(b->text, "L1 Fathom 104"))
                found |= 1;
            if (strstr(b->text, "R1 Burdock 65"))
                found |= 2;
            if (strstr(b->text, "R2 Brock 360"))
                found |= 4;
        }
        assert(found == set);
    }
}

// Exercise the real layout with the widest legal spelling in the atlas.
// These are extra views on a copy. Keep the traveler's actual name, input,
// displayed ticks and audio record separate.
static void plentyOfRoom(const Game *g) {
    switch (g->page) {
    case TITLE:
    case CREATE:
    case DRESSING:
    case PAUSE:
    case TRAVELS:
    case PORTRAIT_PAGE:
    case FINALE:
    case RECAP:
    case BOOK:
    case INN_BOOK:
    case MONEY:
        break;
    default:
        return;
    }
    static int names[2][2], pet[2], sign[2];
    static bool ready;
    if (!ready) {
        for (int size = 0; size <= 1; ++size)
            wideNames(size, names[size], &pet[size], &sign[size]);
        ready = true;
    }
    readingNames = true;
    for (int i = 0; i <= 1; ++i) {
        if (i && !memcmp(names[0], names[1], sizeof names[0]) && pet[0] == pet[1] && sign[0] == sign[1])
            break;
        Game look = *g;
        Save *p = &look.p;
        memcpy(p->name, names[i], sizeof p->name);
        assert(validName(p));
        if (adopted(p, HARE))
            p->rabbitName = pet[i];
        if (adopted(p, BELLWING))
            p->drakeName = pet[i];
        if (p->inn & OWN_INN)
            p->inn = (p->inn & ~((SIGNBOARDS - 1) * INN_NAME)) | sign[i] * INN_NAME;
        for (int slot = 0; slot < TRAVELERS; ++slot)
            if (look.slotState[slot] > 0 || look.shelf.lost[slot])
                memcpy(look.shelf.traveler[slot].name, names[i], sizeof p->name);
        count = 0;
        hud(&look);
    }
    readingNames = false;
}

int main(int argc, char **argv) {
    assert(argc == 4 || (argc == 5 && !strcmp(argv[4], "--pcm")));
    bool record = argc == 5;
    FILE *fp = fopen(argv[1], "r");
    assert(fp && !chdir(argv[2]) && storage("."));
    calibration();
    journey = argv[3];
    world();
    Game g;
    init(&g);
    // Use the ordinary PCM writer and order of operations. No display,
    // device callback or wall clock is involved in this recording.
    if (record)
        assert(audioInit("journey.pcm"));
    unsigned visits[BUTTON_PAGE + 1] = {0}, withInk[BUTTON_PAGE + 1] = {0};
    Cmd c;
    while (readCommand(fp, &c)) {
        int from = g.page, coins = g.p.gold;
        step(&g, c);
        if (record)
            sound(&g);
        hearAndCount(&g, tick + 1, from, coins);
        if (g.save)
            finishSave(&g);
        ++tick;
        page = g.page;
        assert(page >= 0 && page <= BUTTON_PAGE);
        if (page == PLAY)
            continue;
        if (page == SUNMARKS && !g.markLesson)
            neighboringLessons(&g);
        menuRow = g.row;
        if (page == MONEY && !g.money.details)
            waitingCoins(&g);
        count = 0;
        if (page == LOCK_PILOT)
            pilotView();
        hud(&g);
        visits[page]++;
        withInk[page] += count > 0;
        plentyOfRoom(&g);
    }
    assert(feof(fp) && !ferror(fp) && !fclose(fp) && tick > 0 && tick % 2 == 0);
    if (record)
        assert(audioClose());
    if (!verifyRun(&g, journey)) {
        fprintf(stderr, "Incomplete journey %s\n", journey);
        return 2;
    }
    for (int i = 0; i <= BUTTON_PAGE; ++i)
        if (visits[i])
            printf("PAGE %d %u %u\n", i, visits[i], withInk[i]);
    closeRoadbook();
    printf("END %d %d %d\n", tick, PLAY, BUTTON_PAGE);
    if (errors)
        fprintf(stderr, "%d label issues in %s\n", errors, journey);
    return errors != 0;
}
