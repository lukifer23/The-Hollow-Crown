// iOS render passes, surface sizing, camera and Metal submission.
#include "interface.h"
#include "expression.h"
#include "gl.h"
#include "DFMetalGL.h"
#include "DFMeadow.h"
#include "DFTracks.h"
#include "DFCloth.h"
#include "DFGroom.h"
#include "DFFigures.h"
#include "DFSight.h"
#include "DFWorldTap.h"
#include "DFPanels.h"
#include "DFInput.h"
#include "DFCharts.h"
#include "roster.h"
#include "manners.h"
static AppleProjection framing = {1,0,0};
#include "art.h"
#include "sceneclock.h"
#include "horizon.h"
#include <stdlib.h>
#include "textflow.h"
#define DECL(n) __typeof__(&gl##n) n;
API(DECL)
int resolution[] = {320, 400, 480, 640};
Stats stats;
V eye;
float yaw, pitch, day, lensScale = 1;
Vertex verts[90000];
int nv;
static float lensShift;
static Weather weather;
static int season; // Whichever quarter of the wheel is at the top
static bool nearLight;
static GLuint chartTextures[DF_CHARTS], worldTexture, nightTexture;
static GLuint cloudTex, letterTex, wallTex, windowTex, facesP, facesTex, worldP,
    soilP, meadowP, soilSnowP, meadowSnowP, worldSnowP, leavesP, quadP, atlas, view, skytex, woodtex, depth, fbo;
static int width, height;
AppleDisplay appleDisplay = {.wide = 1, .qualityCap = 3};
static void hudViewport(void) {
    if (appleDisplay.width) {
        int side = (int)roundf((touchWidth()-640)*appleDisplay.hudWidth/1280.f);
        Viewport(appleDisplay.x-side, appleDisplay.y, appleDisplay.hudWidth+side*2, appleDisplay.hudHeight);
        return;
    }
    Viewport(0, 0, 640, 480);
}
void batch(int start, int count) {
    if (count <= 0)
        return;
    DrawArrays(GL_TRIANGLES, start, count);
    stats.calls++;
    stats.tris += count / 3;
}

static void texture(GLuint *id, int w, int h, int fmt, const void *data) {
    if (!*id)
        GenTextures(1, id);
    BindTexture(GL_TEXTURE_2D, *id);
    TexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, fmt == GL_RGB ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
enum { DEPTH24 = 0x81A6 };
static int depthBits;
// This GPU works in small tiles. Unless it's told otherwise, it writes every
// tile's depth out to memory at the end, and reads the old screen back in at
// the start. Nobody looks at either.
static void (*forget)(GLenum target, GLsizei count, const GLenum *what);
// An offscreen NVIDIA replay has no flip to wait for. The driver retains
// submission records for explicit flushes and depth discards even after
// glFinish. Use the replay's existing 30-frame fences for both instead.
static bool deferred;
bool groupOffscreenFrames(void) {
    const char *vendor = (const char *)GetString(GL_VENDOR);
    deferred = vendor && strstr(vendor, "NVIDIA");
    if (deferred)
        forget = NULL;
    return deferred;
}
static void forgetDepth(void) {
    dfMetalFinishWorld();
    if (forget)
        forget(GL_FRAMEBUFFER, 1, (GLenum[]){GL_DEPTH_ATTACHMENT});
}
void dfDiscardTargets(void) {
    dfMetalTrim(view,depth);
    width=height=0;
}
static void resize(int w, int h) {
    height = h;
    texture(&view, w, h, GL_RGBA, NULL);
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, view, 0);
    BindRenderbuffer(GL_RENDERBUFFER, depth);
    // Sixteen bits can't tell a door from its frame 25 m away, and the two
    // flicker as you walk. Take 24 wherever the driver offers them.
    const char *offers = (const char *)GetString(GL_EXTENSIONS);
    static bool coarse;
    bool fine = !coarse && offers && strstr(offers, "GL_OES_depth24");
    for (;; fine = false) {
        RenderbufferStorage(GL_RENDERBUFFER, fine ? DEPTH24 : GL_DEPTH_COMPONENT16, w, h);
        FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        if (CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE && !GetError())
            break;
        if (!fine) {
            // A failed allocation can be retried with a smaller surface.
            width=height=0;
            return;
        }
        coarse = true;
    }
    (void)offers;
    forget = NULL; // The Metal backend does not retain attachment contents.
    if (deferred) // including a change of resolution
        forget = NULL;
    if (!depthBits) fprintf(stderr, "Depth %d bits (float)\n", depthBits = 32);
    width = w;
}
void startLap(const char *what) {
    static Uint64 last;
    static char laps[400];
    const size_t n = strlen(laps);
    if (what)
        snprintf(laps + n, sizeof laps - n, "%s%s %.0f", n ? ", " : "", what, elapsedMs(last));
    else if (n) {
        fprintf(stderr, "Start-up: %s ms\n", laps);
        *laps = 0;
    }
    last = SDL_GetPerformanceCounter();
}
// Size both warmup attachments to the survey viewport. The first visible
// scene sizes its own targets after we know the actual drawable and profile.
enum { PrimeWidth = 32, PrimeHeight = 24 };
// Exercise every terrain material against the real depth attachment while
// loading. No swap, simulation, near-page requests or user data changes.
static bool primeField(const Game *start) {
    Stats before = stats;
    stats.surveyMask = 0;
    eye = (V){0, 2, -27};
    yaw = 0;
    pitch = .16f;
    day = 1;
    Frustum f = landscapeLens(yaw, pitch, lensScale, eye);
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    Viewport(0, 0, PrimeWidth, PrimeHeight);
    Enable(GL_DEPTH_TEST);
    Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Uint64 mark = SDL_GetPerformanceCounter();
    drawCountry(meadowP, worldP, &f);
    double country = elapsedMs(mark);
    mark = SDL_GetPerformanceCounter();
    staticGeometry(start, FIELD, soilP, worldP, &f);
    cottageGeometry(&start->p, worldP, &f);
    double village = elapsedMs(mark);
    mark = SDL_GetPerformanceCounter();
    // Submit each outstanding survey using its real indexed ground, from
    // just inside its south edge. No gameplay pages enter the cache.
    int lane = 0;
    for (int n = 0; n < SHEETS; n++) {
        if (stats.surveyMask & (1 << n))
            continue;
        const Sheet *map = landscape + n;
        float x = (map->left + map->side * .5f) * (float)FIELD_CELL;
        float z = map->bottom * FIELD_CELL + HEART_Z + 8;
        eye = (V){x, ground(x, z) + 18, z};
        f = landscapeLens(yaw, pitch, lensScale, eye);
        // Disjoint viewports share one clear. Each survey gets fresh
        // depth without storing and reloading a hidden render target.
        ++lane;
        Viewport(0, PrimeHeight * lane, PrimeWidth, PrimeHeight);
        drawCountry(meadowP, worldP, &f);
    }
    double surveys = elapsedMs(mark);
    eye = (V){0, 2, -27};
    mark = SDL_GetPerformanceCounter();
    if (!primeSurfaces(soilP))
        return false;
    resetCountryDistance();
    double district = elapsedMs(mark);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    Disable(GL_DEPTH_TEST);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    fprintf(stderr, "Field warmup: horizon %.2f village %.2f surveys %.2f ms mask %x\n",
            country, village, surveys, stats.surveyMask);
    fprintf(stderr, "Arch materials %.2f ms\n", district);
    bool ready = stats.surveyMask == (1 << SHEETS) - 1;
    stats = before;
    return ready;
}

bool renderer(const Game *start) {
#define LINK(n) n = &gl##n;
    API(LINK)
    worldP = dfMetalProgram(K_WORLD);
    worldSnowP = dfMetalProgram(K_WORLD_SNOW);
    leavesP = dfMetalProgram(K_LEAVES);
    soilP = dfMetalProgram(K_SOIL);
    meadowP = dfMetalProgram(K_MEADOW);
    soilSnowP = dfMetalProgram(K_SOIL_SNOW);
    meadowSnowP = dfMetalProgram(K_MEADOW_SNOW);
    facesP = dfMetalProgram(K_FACES);
    quadP = dfMetalProgram(K_QUAD);
    if (!worldP || !worldSnowP || !leavesP || !soilP || !meadowP || !soilSnowP || !meadowSnowP ||
        !facesP || !quadP) return false;
    startLap("shaders");
    texture(&atlas, DF_TYPE_EDGE, DF_TYPE_EDGE, GL_ALPHA, sheet);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    facesTex = dfMetalPortraitSheet();
    if (!facesTex) return false;
    windowTex = dfMetalStudioSheet();
    if (!windowTex) return false;
    worldTexture = dfMetalWorldSheet();
    if (!worldTexture) return false;
    nightTexture=dfMetalNightSheet();
    if (!nightTexture) return false;
    for (int i=0; i<DF_CHARTS; ++i) {
        chartTextures[i] = dfMetalChartSheet(i);
        if (!chartTextures[i]) return false;
    }
    dfMetalSubmitPaint();
    texture(&letterTex, 512, 184, GL_RGB, cards);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    texture(&skytex, 1024, 256, GL_RGB, sky);
    texture(&cloudTex, 512, 64, GL_ALPHA, cloudCover);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    texture(&woodtex, 1024, 256, GL_RGB, gloam);
    GenFramebuffers(1, &fbo);
    GenRenderbuffers(1, &depth);
    resize(PrimeWidth, PrimeHeight * (1 + SHEETS));
    if (!width) return false;
    startLap("paint");
    if (!firstScenery(start))
        return false;
    startLap("scenery");
    EnableVertexAttribArray(0);
    EnableVertexAttribArray(1);
    // UI, weather and contact overlays must preserve the opaque surface below.
    if (!primeField(start))
        return false;
    startLap("warm-up");
    return GetError() == GL_NO_ERROR;
}
typedef struct {
    float x, y, u, v;
    unsigned char r, g, b, a;
} Sprite;
static Sprite ui[12000];
static PrintVertex woodcuts[6 * JIGSAWS];
static int woodcutCount;
// The journal turns one page at a time. Copy only its columns out of the
// printed sheet, using the field guide's scratch space between uploads.
enum { CARD_SLOTS = 4, WALL_COLS = 4, WALL_ROWS = (JIGSAWS + WALL_COLS - 1) / WALL_COLS };
static unsigned char printInk[LEAF_HEIGHT * LEAF_WIDTH * 3];
static GLuint storyTex[CARD_SLOTS];
static int imageId[CARD_SLOTS], nextPrintSlot, framed[JIGSAWS];
static void copyPrint(int id) {
    _Static_assert(sizeof printInk >= 3 * PRINT_W * PRINT_H, "room for an illustration");
    _Static_assert((PRINT_W * 3) % 4 == 0, "RGB rows must be word aligned");
    const int stride = 3 * PRINT_W * PRINT_COLS;
    const unsigned char *p = chapters + id / PRINT_COLS * PRINT_H * stride + id % PRINT_COLS * 3 * PRINT_W;
    for (int y = 0; y < PRINT_H; y++)
        memcpy(printInk + y * PRINT_W * 3, p + y * stride, PRINT_W * 3);
    stats.chapterBytes += 3 * PRINT_W * PRINT_H;
}
static GLuint storyPrint(int id) {
    for (int i = 0; i < CARD_SLOTS; i++)
        if (storyTex[i] && imageId[i] == id)
            return storyTex[i];
    Uint64 start = SDL_GetPerformanceCounter();
    int slot = nextPrintSlot;
    nextPrintSlot = (nextPrintSlot + 1) % CARD_SLOTS;
    copyPrint(id);
    if (!storyTex[slot]) {
        texture(&storyTex[slot], PRINT_W, PRINT_H, GL_RGB, printInk);
        TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    } else {
        BindTexture(GL_TEXTURE_2D, storyTex[slot]);
        TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, PRINT_W, PRINT_H, GL_RGB, GL_UNSIGNED_BYTE, printInk);
    }
    imageId[slot] = id;
    stats.chapterMs += elapsedMs(start);
    return storyTex[slot];
}
// The two walls have fixed frames. Give each its own square on one texture,
// independent of which pictures were finished first or which slot is active.
void hangWoodcut(V a, V b, V c, V d, int frame, int plate) {
    if ((unsigned)frame >= JIGSAWS || (unsigned)plate >= PRINT_COUNT || woodcutCount + 6 > COUNT(woodcuts))
        return;
    const V at[] = {a, b, c, d};
    int left = frame % WALL_COLS, top = frame / WALL_COLS;
    if (GenTextures && framed[frame] != plate + 1) {
        Uint64 start = SDL_GetPerformanceCounter();
        if (!wallTex) {
            texture(&wallTex, WALL_COLS * PRINT_W, WALL_ROWS * PRINT_H, GL_RGB, NULL);
            TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        }
        copyPrint(plate);
        BindTexture(GL_TEXTURE_2D, wallTex);
        TexSubImage2D(GL_TEXTURE_2D, 0, left * PRINT_W, top * PRINT_H, PRINT_W, PRINT_H, GL_RGB, GL_UNSIGNED_BYTE, printInk);
        framed[frame] = plate + 1;
        stats.chapterMs += elapsedMs(start);
    }
    for (int j = 0; j < 6; j++) {
        int i = j < 3 ? j : j == 3 ? 0 : j - 2;
        float u = (left + (i == 1 || i == 2 ? .985f : .015f)) / (float)WALL_COLS;
        float v = (top + (i > 1 ? .015f : .985f)) / (float)WALL_ROWS;
        woodcuts[woodcutCount++] = (PrintVertex){at[i], 255, 255, 255, 226, (uint16_t)(u * 65535), (uint16_t)(v * 65535)};
    }
}
static int count;
static bool behind;
static bool hasSpace(int amount) {
    if (count + amount <= COUNT(ui))
        return true;
    SDL_Log("Interface needs %d vertices, limit %d", count + amount, (int)COUNT(ui));
    abort();
    return false;
}
static void sprite(float x, float y, float w, float h, float u, float v, float du, float dv,
                   Color c, int a) {
    if (!hasSpace(6))
        return;
    for (int j = 0; j < 6; j++) {
        int i = (j == 3 ? 0 : j == 4 ? 2 : j == 5 ? 3 : j), r = i == 1 || i == 2, b = i >= 2;
        ui[count++] = (Sprite){x + r * w, y + b * h, u + r * du, v + b * dv, c >> 16, c >> 8, c, a};
    }
}
#ifdef DF_REPLAY_AUDIT
static bool skipHudInk;
#endif
static void flush(GLuint tex, int font) {
#ifdef DF_REPLAY_AUDIT
    if (skipHudInk) {
        count=0;
        return;
    }
#endif
    UseProgram(quadP);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    BindTexture(GL_TEXTURE_2D, tex);
    // The opaque scene uses zero vertex alpha as the emissive material flag.
    // Never pass that private channel on to a compositing display plane.
    Uniform4f(GetUniformLocation(quadP, "mode"), font, tex == view, touchWidth()*.5f, tex == windowTex);
    Uniform1f(GetUniformLocation(quadP, "back"), behind);
    VertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(Sprite), ui);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Sprite), &ui[0].r);
    DrawArrays(GL_TRIANGLES, 0, count);
    count = 0;
    stats.calls++;
}
// Immutable ink is linked into the executable. Keep one decoded native
// leaf. Two alternating GLES2 textures let the previous turn finish on
// the GPU and make flipping straight back to a page a cache hit.
static GLuint leafTex[2];
static int leafKey[2] = {-1, -1}, leafSlot;


static uint32_t leafOffset(int i) {
    const unsigned char *b = fieldInk + 4 * i;
    return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24;
}

static bool unpackLeaf(int i, int stage) {
    size_t size = (uintptr_t)fieldInkEnd - (uintptr_t)fieldInk;
    if ((unsigned)i >= PLATE_COUNT || size < 4 * (PLATE_COUNT + 1))
        return false;
    uint32_t first = leafOffset(i), last = leafOffset(i + 1);
    if (first > last || last > size || last - first < 384)
        return false;
    const unsigned char *ink = fieldInk + first, *src = ink + 384, *end = fieldInk + last;
    unsigned char pigment[128][3];
    for (int p = 0; p < 128; p++) {
        int light = (2 * ink[p * 3] + 3 * ink[p * 3 + 1] + ink[p * 3 + 2]) / 6;
        for (int k = 0; k < 3; k++) {
            int paper = (int[]){246, 228, 189}[k];
            int shadow = (int[]){93, 76, 72}[k];
            int mix = light < 171 ? shadow : paper;
            if (stage == GLIMPSE)
                mix = light >= 227 ? paper : paper - (227 - light) * 3 / 5;
            if (i >= LEAF_FOLK) // Only a shadow, with where they live behind it. See tools/faces.py
                mix = p < FOLK_SCENE ? ink[p * 3 + k] : shadow;
            pigment[p][k] = stage >= PICTURE ? ink[p * 3 + k] : mix;
        }
    }
    int n = 0;
    while (src < end) {
        unsigned v = *src++;
        int run = 1;
        if (v >= 128) {
            run = (int)v - 127;
            if (src == end || *src >= 128)
                return false;
            v = *src++;
        }
        if (n + run * 3 > (int)sizeof printInk)
            return false;
        for (int k = 0; k < run; k++, n += 3)
            memcpy(printInk + n, pigment[v], 3);
    }
    return n == (int)sizeof printInk;
}

void fieldPlate(int id, int x, int y, int stage) {
    int tone = stage < PICTURE ? stage : PICTURE;
    int key = 3 * id + tone;
    int slot = key == leafKey[leafSlot] ? leafSlot : 1 - leafSlot;
    if (key != leafKey[slot]) {
        Uint64 start = SDL_GetPerformanceCounter();
        if (!unpackLeaf(id, tone)) {
            fprintf(stderr, "Invalid field guide plate %d\n", id);
            return;
        }
        if (!leafTex[slot]) {
            texture(&leafTex[slot], LEAF_WIDTH, LEAF_HEIGHT, GL_RGB, printInk);
            TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        } else {
            BindTexture(GL_TEXTURE_2D, leafTex[slot]);
            TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LEAF_WIDTH, LEAF_HEIGHT, GL_RGB, GL_UNSIGNED_BYTE,
                          printInk);
        }
        leafKey[slot] = key;
        stats.plateBytes = sizeof printInk;
        stats.plateMs = elapsedMs(start);
    }
    leafSlot = slot;
    flush(atlas, 1);
    sprite(x, y, LEAF_WIDTH, LEAF_HEIGHT, 0, 0, 1, 1, 0xffffff, 255);
    flush(leafTex[slot], 0);
}

void drawChapterAt(int x, int y, int w, int h, int i) {
    flush(atlas, 1);
    if ((unsigned)i >= PRINT_COUNT)
        return;
    sprite(x, y, w, h, 0, 0, 1, 1, 0xffffff, 255);
    flush(storyPrint(i), 0);
}
void drawChapter(int x, int y, int i) {
    drawChapterAt(x, y, PRINT_W, PRINT_H, i);
}
// Some of a woodcut, in squares: which one goes in each place, left to right.
void jigsawSheet(int x, int y, int w, int h, int plate, int side, const signed char *order, int gap) {
    flush(atlas, 1);
    if ((unsigned)plate >= PRINT_COUNT || side < 1)
        return;
    float step = 1.f / side;
    for (int i = 0; i < side * side; i++) {
        int from = order[i], edge = from == i ? 0 : gap;
        sprite(x + i % side * w + edge, y + i / side * h + edge, w - 2 * edge, h - 2 * edge, from % side * step, from / side * step, step, step, 0xffffff, 255);
    }
    flush(storyPrint(plate), 0);
}
enum { LETTER_W = 256, LETTER_H = 184 };
static void showLetters(void) {
    for (int i = 0; i < 2; i++)
        sprite(47 + i * 290, 128, LETTER_W, LETTER_H, .5f * i, 0, .5f, 1, 0xffffff, 255);
    flush(letterTex, 0);
}
void dfRoadPicture(int x,int y,int w,int h) {
    flush(atlas,1);
    float aspect=(float)w*(float)DF_NIGHT_HEIGHT/(h*DF_NIGHT_WIDTH);
    float u=fminf(1,aspect),v=fminf(1,1/aspect);
    sprite(x,y,w,h,(1-u)*.5f,(1-v)*.5f,u,v,0xffffff,255);
    flush(nightTexture,0);
}
void dfWorldPicture(int x,int y,int w,int h) {
    flush(atlas,1);
    sprite(x,y,w,h,0,0,1,1,0xffffff,255);
    flush(worldTexture,0);
}

// Clip the map, never the cursor. At either end of a long journey
// permit a little room beyond the paper so the crosshair remains exact.
void atlasWindow(int u, int v, int pixels, float left, float top, float size) {
    float scale = pixels / size;
    int across = pixels + appleDisplay.atlas.right-380;
    float span = across==pixels ? size : across/scale;
    rect(u, v, across, pixels, 0x223d47, 255);
    flush(atlas, 1);
    // Each crop stores only its own sheet. Round the screen edges, not
    // widths, to make the joins identical on both sides of every zoom.
    for (int i = 0; i < DF_CHARTS; ++i) {
        DFChartTile tile = dfChartTiles[i];
        float west = tile.west, north = tile.north, width = tile.width, height = tile.height;
        float gutter = DF_CHART_MARGIN;
        float x = fmaxf(left, west), z = fminf(top, north);
        float east = fminf(west + width, left + span), south = fmaxf(north - height, top - size);
        if (east <= x || south >= z)
            continue;
        int a = roundf((x - left) * scale), b = roundf((top - z) * scale);
        int c = roundf((east - left) * scale), d = roundf((top - south) * scale);
        if (a == c || b == d)
            continue;
        west -= gutter;
        north += gutter;
        width += 2*gutter;
        height += 2*gutter;
        sprite(u + a, v + b, c - a, d - b, (x - west) / width, (north - z) / height,
               (east - x) / width, (z - south) / height, 0xffffff, 255);
        flush(chartTextures[i], 0);
    }
}
void inkFace(Point a, Point b, Point c, Color ink, int alpha) {
    if (!hasSpace(3))
        return;
    Point corners[3] = {a, b, c};
    for (int i = 0; i < 3; i++)
        ui[count++] =
            (Sprite){corners[i].x, corners[i].z, .003f, .996f, ink >> 16, ink >> 8, ink, alpha};
}
// A sloping strip of solid ink, at the same atlas texel as rect.
// Each crossing stays in the ordinary HUD batch at any screen width.
void cordStrip(int x, int y, int w, int rise, int h, Color c) {
    if (!hasSpace(6))
        return;
    static const int across[] = {0, 1, 1, 0, 1, 0}, low[] = {0, 0, 1, 0, 1, 1};
    for (int i = 0; i < 6; i++)
        ui[count++] = (Sprite){x + across[i] * w, y + across[i] * rise + low[i] * h,
                               .003f, .996f, c >> 16, c >> 8, c, 255};
}
void rect(int x, int y, int w, int h, Color c, int a) {
    sprite(x, y, w, h, .003, .996, 0, 0, c, a);
}
// Keep smooth native corners in the existing six-vertex ink batch.
// The shape stores signed half-extents in place of a texture rectangle.
void touchBox(int x, int y, int w, int h, int radius, Color c, int alpha) {
    if (w <= 0 || h <= 0) return;
    if (!TOUCH_UI || radius <= 0) {
        rect(x,y,w,h,c,alpha);
        return;
    }
    float rx = w*.5f, ry = h*.5f + radius*DFShapeUnit;
    sprite(x,y,w,h,-rx,-ry,2*rx,2*ry,c,alpha);
}
void icon(int x, int y, int size, int id, Color tint) {
    sprite(x, y, size, size, (id % 16) * 32 / 512.f, (412 + (id / 16) * 32) / 512.f, 32 / 512.f,
           32 / 512.f, tint, 255);
}

int textWidth(const char *s, int size) {
    return lineWidth(s, size);
}
int paragraph(const char *s, int x, int y, int width, Color c) {
    char touchText[1024];
    if (TOUCH_UI) {
        touchWording(s, touchText, sizeof touchText);
        s = touchText;
    }
    while (*s) {
        int n = lineSpan(s, width);
        label(x, y, 0, c, "%.*s", n, s);
        s = nextLine(s, n);
        y += 25;
    }
    return y;
}
// Each sample in the fit checks belongs to a different page. Draw its
// actual text with the ordinary vertex budget, then finish that batch.
// Even the longest question does not share a screen with all the others.
int proofParagraph(const char *s, int x, int y, int width, Color c) {
    int end = paragraph(s, x, y, width, c);
    flush(atlas, 1);
    return end;
}
void label(int x, int y, int size, Color c, const char *fmt, ...) {
    char s[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(s, sizeof s, fmt, args);
    va_end(args);
    if (TOUCH_UI && touchLabel(x, y, size, c, s)) return;
    drawText(x, y, size, c, s, 0);
}

void drawText(int x, int y, int size, Color c, const char *s, int maxWidth) {
    int n = size ? 16 : 21, k = size ? 32 : 24;
    int width = maxWidth > 0 ? textWidth(s, size) : 0;
    float scale = width > maxWidth ? (float)maxWidth / width : 1;
    if (x < 0)
        x = -x - (TOUCH_UI && scale < 1 ? maxWidth : textWidth(s,size)) / 2;
#ifdef DF_REPLAY_AUDIT
    if (appleDisplay.trace)
        fprintf(appleDisplay.trace,"T\t%d\t%d\t%d\t%d\t%s\n",
                x,y,(int)ceilf(scale*textWidth(s,size)),k,s);
#endif
    float pos = x;
    for (const char *t = s; *t; t++) {
        int i = *t - 32;
        if ((unsigned)i >= 96)
            continue;
        sprite((int)(pos + .5f), y, k * scale, k, (i % n * k) / 512.f, (i / n * k + 120 * size) / 512.f, k / 512.f,
               k / 512.f, c, 255);
        pos += widths[96 * size + i] * scale;
    }
}
void logo(void) {
    for (int i = 1; i >= 0; i--)
        sprite(64 + i * 2, 39 - dfShelfLift() + i * 3, 512, 100, 0, 312 / 512.f, 1, 100 / 512.f,
               i ? 0x142337 : 0xffe9af, 255);
}
// Test a sphere against both lateral pairs of planes in aim(). The
// shaded silhouette outside this volume can use the ordinary mesh,
// while the sun still gets a caster. Include the full reach of a pose.
static bool outsidePlane(float x,float z,float focal,float side,float r) {
    float margin=x*focal-z*side;
    return margin>0 && margin*margin>r*r*(focal*focal+side*side);
}
float dfFigureAtRange(V center,float meters) {
    float x=center.x-eye.x, y=center.y-eye.y, z=center.z-eye.z;
    float distance=sqrtf(x*x+y*y+z*z);
    return .5f*height*meters*1.8133f*lensScale*framing.scale/fmaxf(distance,.15f);
}
float dfFigurePixels(V center,float radius,float meters) {
    V d={center.x-eye.x,center.y-eye.y,center.z-eye.z};
    float c=cosf(yaw),s=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
    float run=s*d.x+c*d.z;
    float x=c*d.x-s*d.z, y=sp*run+cp*d.y, z=cp*run-sp*d.y;
    float scale=lensScale*framing.scale, shift=lensShift*framing.scale+framing.x;
    if (z < -radius ||
        outsidePlane(x,z,1.36f*scale,WORLD_WIDE-shift,radius) ||
        outsidePlane(-x,z,1.36f*scale,WORLD_WIDE+shift,radius) ||
        outsidePlane(y,z,1.8133f*scale,1-framing.y,radius) ||
        outsidePlane(-y,z,1.8133f*scale,1+framing.y,radius)) return 0;
    return .5f*height*meters*1.8133f*scale/fmaxf(z,.15f);
}

// The whole camera in four columns: turn, tilt, lens and near plane.
static void aim(GLuint id, V from, float s, float c, float sp, float cp, float shift, float scale, float far, float near, DFWorldLens *lens) {
    // Each row says how much of x, y and z goes into one clip coordinate.
    const float depth[3] = {s * cp, -sp, c * cp}, side[3] = {c, 0, -s}, up[3] = {s * sp, cp, c * sp};
    static const char *const names[] = {"mx", "my", "mz"};
    float shiftX = 0, shiftY = 0, shiftW = 0;
    const float at[3] = {from.x, from.y, from.z};
    scale *= framing.scale;
    shift = shift * framing.scale + framing.x;
    if (lens) *lens=(DFWorldLens){.eye=from,.focal=1.8133f*scale,.near=near/(1+far)};
    for (int k = 0; k < 3; k++) {
        float x = (1.36f * scale * side[k] + shift * depth[k]) / WORLD_WIDE, y = 1.8133f * scale * up[k];
        y += framing.y * depth[k];
        if (lens) {
            lens->x[k]=x;
            lens->y[k]=y;
            lens->w[k]=depth[k];
        }
        Uniform4f(GetUniformLocation(id, names[k]), x, y, depth[k] * far, depth[k]);
        shiftX -= x * at[k];
        shiftY -= y * at[k];
        shiftW -= depth[k] * at[k];
    }
    Uniform4f(GetUniformLocation(id, "mt"), shiftX, shiftY, shiftW * far - near, shiftW);
    Uniform4f(GetUniformLocation(id, "cam"), from.x, from.y, from.z, day);
    Uniform4f(GetUniformLocation(id, "rot"), s, c, sp, cp);
}
// Haze begins a quarter of the way to where it's solid.
static float murk; // How much closer the weather brings it
static Color hazed;  // And its colour, for the sky behind
static void hazeOver(GLuint id, float r, float g, float b, float solid) {
    solid *= 1 - murk;
    hazed = (Color)(clamp(r, 0, 1) * 255) << 16 | (Color)(clamp(g, 0, 1) * 255) << 8 | (Color)(clamp(b, 0, 1) * 255);
    Uniform4f(GetUniformLocation(id, "fog"), r, g, b, 1.f / (.75f * solid));
}
static Color grumbling; // The air round the Grumbling Peak, when that's where you are
static float remembered; // How much of Um has got its color back, this frame
void cameraUniforms(GLuint id, int a) {
    UseProgram(id);

    float s = sinf(yaw), c = cosf(yaw);
    // The chase camera stays well clear of the saddle in flight. Move
    // the near plane from 28 cm to 1.4 m for the 207 m view on D16.
    bool skyView = a == KITE_SEA && lensShift == 0;
    bool valley = a == FIELD && lensShift == 0;
    aim(id, eye, s, c, sinf(pitch), cosf(pitch), lensShift, lensScale,
        skyView  ? 1.0135f
        : valley ? 1.0018f
                 : 1.007f,
        skyView  ? 2.8f
        : valley ? .5605f
                 : .56f, id==worldP ? dfWorldCamera() : NULL);
    float f = .32f + .68f * day;
    bool room = !outside(a) && !openAir(a);
    float amber = valley ? 4 * day * (1 - day) * (1 - weather.cloud) : 0;
    float storm = (room || lensShift != 0) ? 0 : weather.cloud;
    float cool = 1 - day;
    float r = 1 - (valley ? .665f : .58f) * cool + .154f * amber - .271f * storm;
    float g = 1 - (valley ? .581f : .48f) * cool - .084f * amber - .204f * storm;
    float b = 1 - (valley ? .314f : .22f) * cool - .238f * amber - .106f * storm;
    if (a == WARM_ROCK) { // It comes up out of the ground, so it doesn't go down with the sun
        r += .4f * cool;
        g += .25f * cool;
        b += .02f * cool;
    }
    if (nearLight && valley) {
        r += .218f * cool;
        g += .177f * cool;
        b += .08f * cool;
    }
    Uniform4f(GetUniformLocation(id, "lightScale"), r, g, b, 1);
    Uniform4f(GetUniformLocation(id, "gain"), r - 1, g - 1, b - 1, 0);
    murk = room || valley || lensShift != 0 ? 0 : fmaxf(.6f * weather.fog, .28f * weather.rain);
    if (id == soilSnowP || id == meadowSnowP || id == worldSnowP || id == leavesP) {
        // What the year does to leaves, early and late, and to the grass
        static const float turns[SEASONS][3][4] = {
            [SUMMER] = {{1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 1}},
            [AUTUMN] = {{1.62f, 1.02f, .3f, 14}, {1.55f, .62f, .3f, 5}, {1.2f, .97f, .76f, 1}},
            [WINTER] = {{1.02f, 1.06f, 1.12f, 12}, {.86f, .96f, 1, 4}, {1.1f, 1.02f, 1.2f, 1}},
            [SPRING] = {{1.42f, 1.04f, 1.2f, 14}, {.92f, 1.2f, .62f, 5}, {1.03f, 1.1f, .92f, 1}},
        };
        const float(*w)[4] = turns[blooming(a) ? season : SUMMER];
        Uniform4f(GetUniformLocation(id, "early"), w[0][0], w[0][1], w[0][2], w[0][3]);
        Uniform4f(GetUniformLocation(id, "late"), w[1][0], w[1][1], w[1][2], w[1][3]);
        Uniform4f(GetUniformLocation(id, "sward"), w[2][0], w[2][1], w[2][2], w[2][3]);
        Uniform4f(GetUniformLocation(id, "frost"), fminf(1, .98f * r), fminf(1, g), fminf(1, 1.05f * b), blooming(a) ? .84f * weather.lying : 0);
    }
    if (a == KITE_SEA) {
        hazeOver(id, .745f * f, .863f * f, .941f * f, 178);
        return;
    }
    if (valley) {
        float veil = clamp(weather.mist + .93f * weather.rain + .6f * weather.snow, 0, 1);
        hazeOver(id,
                  .133f + .509f * day + .184f * amber + .077f * veil - .112f * storm,
                  .194f + .58f * day - .134f * amber - .113f * storm,
                  .337f + .466f * day - .196f * amber - .048f * storm,
                  288 - 166 * veil - 68 * cool - 72 * weather.fog);
        return;
    }
    if (a == BELLBOUGH) {
        hazeOver(id, .208f * f, .385f * f, .494f * f, 73);
        return;
    }
    if (a == MARCH) {
        hazeOver(id, .561f * f, .737f * f, .757f * f, 74);
        return;
    }
    if (a == BLACKROOT) {
        hazeOver(id, .242f * f, .476f * f, .584f * f, 79);
        return;
    }
    if (a == SPINE) {
        hazeOver(id, .706f * f, .827f * f, .973f * f, 89);
        return;
    }
    if (a == UNDERFAIR) {
        hazeOver(id, .108f, .234f, .308f, 59);
        return;
    }
    if (a == OWLHOLD) {
        hazeOver(id, .216f, .149f, .2f, 58);
        return;
    }
    if (a == THORNWILD) {
        hazeOver(id, .21f * f, .24f * f, .36f * f, 58);
        return;
    }
    if (a == STARLESS || a == HALFWAY || a == DARK_BIT) {
        hazeOver(id, .2f, .17f, .37f, 96);
        return;
    }
    if (hollowOf(a) >= 0) {
        static const float air[HOLLOWS][3] = {{.76f, .7f, .55f}, {.45f, .62f, .62f}, {.6f, .69f, .84f}, {.22f, .27f, .38f}};
        const float *c = air[hollowOf(a)];
        hazeOver(id, c[0] * f, c[1] * f, c[2] * f, 58);
        return;
    }
    if (a == DRIP_END) {
        hazeOver(id, .5f, .74f, .8f, 74);
        return;
    }
    if (a == DAWDLE) {
        hazeOver(id, .8f, .87f, .95f, 88);
        return;
    }
    if (a == UM) {
        const float c = remembered;
        hazeOver(id, .86f - .1f * c, .86f - .02f * c, .87f + .07f * c, 64);
        return;
    }
    if (a == BACK_CUPBOARD) {
        hazeOver(id, .16f, .11f, .13f, 54);
        return;
    }
    if (a == TOPSY || a == TOPSIDE) {
        hazeOver(id, .43f, .3f, .5f, a == TOPSY ? 74 : 66);
        return;
    }
    if (a == LONG_HALLWAY) {
        hazeOver(id, .72f, .74f, .66f, 74);
        return;
    }
    if (a == HIGH_TIDE) {
        hazeOver(id, .27f, .62f, .74f, 58);
        return;
    }
    if (a == TEAPOT_ROOM) {
        hazeOver(id, .17f, .2f, .34f, 70);
        return;
    }
    if (a == SHED_ROOM) {
        hazeOver(id, .3f, .22f, .2f, 70);
        return;
    }
    if (a == OLD_ROAD) { // Evening, and it has been for a while
        hazeOver(id, .34f * f, .32f * f, .55f * f, 84);
        return;
    }
    if (a == WARM_ROCK) { // Sunset, as near as you can tell
        hazeOver(id, .93f * f, .66f * f, .58f * f, 100);
        return;
    }
    if (a == AIRING) {
        hazeOver(id, .86f, .91f, .98f, 90);
        return;
    }
    if (grumbling) {
        hazeOver(id, (grumbling >> 16) / 255.f, (grumbling >> 8 & 255) / 255.f, (grumbling & 255) / 255.f, 230);
        return;
    }
    if (a == HOP_HILL && eye.y > 50) { // And from on top of the cloud, further than that
        hazeOver(id, .66f * f, .84f * f, .98f * f, 260);
        return;
    }
    if (a == HOP_HILL) { // You can see for miles
        hazeOver(id, .72f * f, .85f * f, .93f * f, 150);
        return;
    }
    if (a == SNOW_FAIR) {
        hazeOver(id, .55f * f, .62f * f, .82f * f, 58);
        return;
    }
    if (a == NURSERY) {
        hazeOver(id, .76f, .89f, .82f, 57);
        return;
    }
    if (a == DROWNED_STAGE) {
        hazeOver(id, .075f, .228f, .266f, 33);
        return;
    }
    if (a == OSIER_TOWN && eye.y < -16) {
        hazeOver(id, .061f, .327f, .334f, 22);
        return;
    }
    if (a == OSIER_TOWN) {
        hazeOver(id, .62f * f, .78f * f, .84f * f, 66);
        return;
    }
    if (a == HARES_TURN) {
        hazeOver(id, .71f * f, .72f * f, .79f * f, 74);
        return;
    }
    if (a == TOLL_CUT) {
        hazeOver(id, .29f, .35f, .51f, 56);
        return;
    }
    if (a == TOOTH_GAP) {
        hazeOver(id, .89f, .67f, .45f, 57);
        return;
    }
    if (a == GULLY) {
        hazeOver(id, .6f * f, .69f * f, .82f * f, 62);
        return;
    }
    if (a == THORN_COURT) {
        hazeOver(id, .27f, .17f, .27f, 62);
        return;
    }
    if (a == BRIAR) {
        hazeOver(id, .19f * f, .27f * f, .33f * f, 52);
        return;
    }
    if (a == ROADHOUSE) {
        hazeOver(id, .24f, .16f, .15f, 58);
        return;
    }
    if (a == EMBERFALL) {
        hazeOver(id, .29f, .18f, .19f, 66);
        return;
    }
    if (a == LISTENING_MINE) {
        hazeOver(id, .15f, .13f, .22f, 58);
        return;
    }
    if (a == UNDERDEEP) {
        hazeOver(id, .13f, .16f, .3f, 62);
        return;
    }
    if (a == PILLOW) {
        hazeOver(id, .2f, .15f, .27f, 58);
        return;
    }
    if (a == UNLIT_ROOMS) {
        hazeOver(id, .07f, .06f, .14f, 44);
        return;
    }
    if (a == GLASS_COAST) {
        hazeOver(id, .72f * f, .87f * f, .92f * f, 118);
        return;
    }
    if (a == KINGS_REST) {
        if (day > .5f) // The lid is off
            hazeOver(id, .78f * f, .8f * f, .92f * f, 120);
        else
            hazeOver(id, .3f, .27f, .43f, 92);
        return;
    }
    if (a == LONG_HALL) {
        hazeOver(id, .17f, .15f, .27f, 56);
        return;
    }
    if (a == SUN_LOFT) {
        hazeOver(id, .22f, .18f, .3f, 60);
        return;
    }
    if (a == ROUND_ROOM) {
        hazeOver(id, .24f, .19f, .27f, 60);
        return;
    }
    if (a == SUN_STORE) {
        hazeOver(id, .3f, .22f, .22f, 60);
        return;
    }
    if (a == TREASURE_HALL) {
        hazeOver(id, .27f, .17f, .26f, 74);
        return;
    }
    if (houseOf(a) >= 0 || callOf(a) >= 0 || (ownRoom(a) && a != BACK_YARD)) {
        hazeOver(id, .3f, .22f, .2f, 70);
        return;
    }
    if (a == BAD_WINTER) {
        hazeOver(id, .46f, .56f, .72f, 46);
        return;
    }
    if (a == ARMORY) {
        hazeOver(id, .16f, .15f, .25f, 52);
        return;
    }
    if (a == TIDE_CAVES) {
        hazeOver(id, .16f, .29f, .35f, 58);
        return;
    }
    if (a == OBSERVATORY) {
        hazeOver(id, .2f, .19f, .31f, 60);
        return;
    }
    if (a == LOOKING_ROOMS) {
        hazeOver(id, .13f, .17f, .25f, 50);
        return;
    }
    if (a == OLD_WORKINGS) {
        hazeOver(id, .2f, .12f, .16f, 56);
        return;
    }
    if (a == INN_CELLAR) {
        hazeOver(id, .13f, .09f, .13f, 52);
        return;
    }
    if (a == CRYPT) {
        hazeOver(id, .05f, .09f, .14f, 38);
        return;
    }
    if (a == CHOIR) {
        hazeOver(id, .11f, .2f, .27f, 62);
        return;
    }
    if (inSkyworks(a) || a == NIGHT_ROOM) {
        if (a == MERIDIAN)
            hazeOver(id, .167f, .142f, .327f, 59);
        else if (a == HOURWELL)
            hazeOver(id, .09f, .307f, .328f, 49);
        else if (a == EMBER_RISE)
            hazeOver(id, .371f, .163f, .183f, 49);
        else if (a == TIDE_GLASS)
            hazeOver(id, .085f, .287f, .366f, 44);
        else
            hazeOver(id, .144f, .149f, .334f, 50);
        return;
    }
    if (inCitadel(a)) {
        if (a == GREAT_HALL)
            hazeOver(id, .187f, .188f, .289f, 54);
        else if (a == SCRIPTORIUM)
            hazeOver(id, .115f, .246f, .28f, 40);
        else
            hazeOver(id, .29f, .146f, .168f, 40);
        return;
    }
    if (inWorks(a)) {
        hazeOver(id, .073f, .168f, .243f, a==PAPER_LOCK ? 62 : 41);
        return;
    }
    if (a == LEDGER) {
        hazeOver(id, .155f, .108f, .273f, 46);
        return;
    }
    if (room) {
        hazeOver(id, .12f, .11f, .2f, dfHallHorizon(a));
        return;
    }
    hazeOver(id, room ? .12f : .73f * f, room ? .11f : .82f * f,
              room ? .2f : .85f * f, room ? 32 : 76);
}
// Four of them, close together, where there didn't use to be any. And then the one that was a sheep.
static void fourStars(const Game *g, float u, float v, float scale) {
    static const signed char at[9][2] = {{0, 0}, {-34, 15}, {29, 22}, {5, -27}, {-26, -38}, {36, -31}, {-4, 43}, {-47, -8}, {0, 58}};
    int up = g->p.teapot & FIFTH_UP && !g->teapot.rising ? 5 : 4;
    up += g->p.wave & SIXTH_UP && !g->sea.rising;
    up += g->p.playtime & SEVENTH_UP && !g->play.rising;
    up += g->p.topsy & EIGHTH_UP && !g->topsy.rising;
    up += g->p.um & NINTH_UP && !g->um.rising;
    float t = renderPose(g) * DT;
    if (g->p.skyful & DREW_US) { // Wherever you put them
        usInTheSky(&g->p, u, v, scale, t);
        return;
    }
    for (int i = 0; i < up; i++) {
        int x = 320 + u + at[i][0] * scale, y = v + at[i][1] * scale;
        float glint = .75f + .25f * sinf(t * (1.6f + .3f * i) + i * 2);
        int r = (int)((i ? 5 : 7) * scale * glint) + 1;
        for (int k = 0; k < 3; k++) { // Long and thin, then short and fat
            int arm = r * (3 - k) / 3 + 1, w = k + 1;
            rect(x - arm, y - w / 2, 2 * arm + 1, w, 0xfff0b4, 110 + 60 * k);
            rect(x - w / 2, y - arm, w, 2 * arm + 1, 0xfff0b4, 110 + 60 * k);
        }
        rect(x - 1, y - 1, 3, 3, 0xffffff, 255);
    }
}
// Nothing at all, going a long way up, with a bit of purple round the edges.
static void starlessSky(const Game *g) {
    float level = 240 - 500 * lensScale * tanf(pitch);
    if (!dfMetalPaintSky(DFStarlessSky,level,1))
    {
        for (int k = 0; k < 60; k++) {
            float u = clamp((level + 40 - 8 * k) / 420, 0, 1); // How far above the edge of things
            int r = 24 + 54 * (1 - u) * (1 - u), gr = 19 + 42 * (1 - u) * (1 - u), b = 58 + 72 * (1 - u) * (1 - u);
            rect(0, 8 * k, 640, 8, r << 16 | gr << 8 | b, 255);
        }
        flush(atlas, 1);
    }
    if (g->p.skyful & COUNTED_TEN) { // Everybody
        const float out = 1 - g->skyful.rising / (float)RISING_TICKS;
        Enable(GL_BLEND);
        for (int j = 0; j < 2600; j++) {
            if (out < 1 && (j * 37 % 100) * .01f > out * 1.4f - .3f)
                continue;
            float u = remainderf(j * 2.39996f - yaw, 2 * PI);
            if (fabsf(u) > .95f)
                continue;
            float v = (j * 53 % 1511) / 1511.f * 1.15f - .04f;
            if (j % 3 == 0) // A lot of them wanted to be in the same bit
                v = .34f + .16f * sinf(j * 2.39996f * 2) + .11f * ((j * 71 % 101) / 50.f - 1);
            int x = 320 - 485 * lensScale * tanf(u), y = level - 560 * lensScale * v;
            if (y < -8 || y > 480)
                continue;
            Color c = j % 5 == 0 ? 0xffeeb8 : j % 7 == 0 ? 0xffd0dc : 0xdce8ff;
            if (j % 29 == 0) { // Some of them are showing off
                int r = 3 + (int)(2 * sinf(renderPose(g) * DT * 2 + j));
                rect(x - r, y, 2 * r + 1, 1, c, 200), rect(x, y - r, 1, 2 * r + 1, c, 200), rect(x - 1, y - 1, 3, 3, c, 255);
            } else
                rect(x, y, 1 + j % 2, 1 + j % 2, c, 130 + 60 * (j % 3));
        }
        flush(atlas, 1);
        Disable(GL_BLEND);
    }
    if (g->p.isles & STARS_UP && !g->isle.rising) {
        Enable(GL_BLEND);
        float u = remainderf(yaw, 2 * PI);
        if (fabsf(u) < 1)
            fourStars(g, -485 * lensScale * tanf(u), level - 205 * lensScale, 1.5f);
        flush(atlas, 1);
        Disable(GL_BLEND);
    }
}
// The light off the bottom of a sea, or the light in the middle of one
static void wetSky(int a) {
    float level = 240 - 500 * lensScale * tanf(pitch);
    bool under = a == HIGH_TIDE;
    if (dfMetalPaintSky(under?DFUndersea:DFSeaCeiling,level,1)) return;
    for (int k = 0; k < 60; k++) {
        float u = clamp((level + 60 - 8 * k) / 440, 0, 1);
        int r = under ? 74 - 52 * u : 168 - 104 * u, gr = under ? 172 - 84 * u : 206 - 82 * u, b = under ? 194 - 62 * u : 214 - 54 * u;
        rect(0, 8 * k, 640, 8, r << 16 | gr << 8 | b, 255);
    }
    flush(atlas, 1);
}
// Mid-morning, and it's been mid-morning for a very long time.
static void playSky(void) {
    float level = 240 - 500 * lensScale * tanf(pitch);
    if (dfMetalPaintSky(DFPlaytimeSky,level,1)) return;
    for (int k = 0; k < 60; k++) {
        float u = clamp((level + 60 - 8 * k) / 440, 0, 1);
        int r = 232 - 118 * u, gr = 238 - 54 * u, b = 246 - 6 * u;
        rect(0, 8 * k, 640, 8, r << 16 | gr << 8 | b, 255);
    }
    flush(atlas, 1);
}
// A clean sheet of paper. The blue comes back with everything else
static void umSky(float c) {
    float level = 240 - 500 * lensScale * tanf(pitch);
    if (dfMetalPaintSky(DFPaperSky,level,c)) return;
    for (int k = 0; k < 60; k++) {
        float u = clamp((level + 50 - 8 * k) / 430, 0, 1), was = 224 - 26 * u;
        int r = was + c * (252 - 124 * u - was), gr = was + c * (226 - 30 * u - was), b = was + 3 + c * (222 + 26 * u - was - 3);
        rect(0, 8 * k, 640, 8, r << 16 | gr << 8 | b, 255);
    }
    flush(atlas, 1);
}
static void cupboardDark(void) {
    if (dfMetalPaintSky(DFCupboardSky,0,1)) return;
    for (int k = 0; k < 60; k++) {
        float u = k / 59.f;
        rect(0, 8 * k, 640, 8, (int)(26 + 22 * u) << 16 | (int)(18 + 15 * u) << 8 | (int)(24 + 14 * u), 255);
    }
    flush(atlas, 1);
}
// The end of the day. From Topsy's side the bright bit's at the top, and the stars are underneath.
static void topsySky(bool over) {
    static const unsigned char tone[4][3] = {{255, 186, 122}, {226, 116, 122}, {110, 77, 128}, {44, 37, 82}};
    float level = 240 - 500 * lensScale * tanf(pitch);
    if (!dfMetalPaintSky(over?DFInvertedDusk:DFDuskSky,level,1))
    {
        for (int k = 0; k < 60; k++) {
            float u = clamp((over ? 8 * k - level + 210 : level + 40 - 8 * k) / 420, 0, 1) * 3;
            int i = u < 1 ? 0 : u < 2 ? 1 : 2;
            const unsigned char *lo = tone[i], *hi = tone[i + 1];
            u -= i;
            rect(0, 8 * k, 640, 8, (int)(lo[0] + (hi[0] - lo[0]) * u) << 16 | (int)(lo[1] + (hi[1] - lo[1]) * u) << 8 | (int)(lo[2] + (hi[2] - lo[2]) * u), 255);
        }
    }
    for (int i = 0; i < 46; i++) { // They don't move much. They're a long way down
        float a = remainderf(i * 2.39996f - yaw, 2 * PI), high = .16f + .62f * fmodf(i * .618f, 1);
        if (fabsf(a) > .8f)
            continue;
        float y = 240 - 500 * lensScale * tanf(clamp((over ? -high : high) + pitch, -1.3f, 1.3f));
        rect((int)(320 + 500 * lensScale * tanf(a)), (int)y, i % 5 ? 2 : 3, i % 5 ? 2 : 3, 0xfff3d0, i % 3 ? 150 : 230);
    }
    flush(atlas, 1);
}
// The far plane goes in last. Whatever already stands in front of it costs
// nothing here, and most views of a valley have very little sky in them.
static void backdrop(const Game *g, int a, bool fitting, bool valley) {
    behind = true;
    DepthFunc(GL_LEQUAL);
    if (fitting) {
        // The eye and the arch share the safe-area transformation. Paint
        // the remaining brocade all the way out to the drawable edges.
        const AppleDisplay *a = &appleDisplay;
        float sx = 640.f / (a->hudWidth ? a->hudWidth : 640);
        float sy = 480.f / (a->hudHeight ? a->hudHeight : 480);
        const float studioWidth = DF_STUDIO_WIDTH, studioHeight = DF_STUDIO_HEIGHT;
        sprite(0,0,640,480,((float)DF_STUDIO_LEFT-a->x*sx)/studioWidth,-a->y*sy/studioHeight,
               (a->width ? a->width : 640)*sx/studioWidth,
               (a->height ? a->height : 480)*sy/studioHeight,0xffffff,255);
        flush(windowTex, 0);
    } else if (a == KITE_SEA && g->page != MOVES) {
        dfMetalPaintSky(DFKiteSky, day, 1);
    } else if ((a == DRIP_END || a == HIGH_TIDE) && g->page != MOVES) {
        wetSky(a);
    } else if (a == DAWDLE && g->page != MOVES) {
        playSky();
    } else if (a == UM && g->page != MOVES) {
        umSky(remembered);
    } else if (a == BACK_CUPBOARD && g->page != MOVES) {
        cupboardDark();
    } else if ((a == TOPSY || a == TOPSIDE) && g->page != MOVES) {
        topsySky(a == TOPSIDE);
    } else if ((a == STARLESS || a == HALFWAY || a == DARK_BIT) && g->page != MOVES) {
        starlessSky(g);
    } else if (outside(a) || openAir(a) || g->page == MOVES) {
        float halfSky = .105f * WORLD_WIDE / lensScale, top = .666f - .403f / lensScale + pitch * .60f;
        bool layeredSky = false;
        // The authored skies, optical puzzles, rising stars and their
        // journey-specific overlays keep their own presentation.
        if (g->page==MOVES || (!lensShift && (a == FIELD || a == WINDMERE || a == BELLWATER ||
            a == SPINE || a == MARCH || a == GULLY || hollowOf(a)>=0) &&
            g->page != KEEPSAKES && g->page != ROUND_PAGE))
            layeredSky = dfMetalDrawSky(valley ? hazed : 0);
        if (!layeredSky) {
            sprite(0, 0, 640, 480, .5f - halfSky + yaw / (2 * PI), top, 2 * halfSky, .806f / lensScale,
                   a == FIELD ? skyColour(weather) : shade(0xffffff, .35f + day * .65f), 255);
            flush((a == BLACKROOT || a == BELLBOUGH || a == BRIAR || a == THORNWILD) ? woodtex : skytex, 0);
        }
        if (!layeredSky && a != BLACKROOT && a != BELLBOUGH && a != BRIAR && a != THORNWILD && top < .625f) {
            float px = 480 * lensScale / .806f;
            float drift = g->p.clock / (float)DAY_TICKS;
            Color tint = a == FIELD ? skyColour(weather) : shade(0xfff7df, .25f + .75f * day);
            int opacity = (int)((.37f + .52f * day + .11f * weather.cloud) * 225);
            Enable(GL_BLEND);
            sprite(0, px * (.125f - top), 640, px * .5f, .5f - halfSky + yaw / (2 * PI) + drift, 0,
                   2 * halfSky, 1, tint, opacity);
            flush(cloudTex, 1);
            Disable(GL_BLEND);
        }
        if (weather.fog > .01f) { // Fog doesn't stop at the hills. Thickest low down.
            Enable(GL_BLEND);
            int band = (int)clamp(48 - 48 * lensScale * sinf(pitch), 24, 80);
            // Interpolate down to the horizon instead of drawing
            // six visible bands. The floor of the haze stays constant.
            int begin = count;
            rect(0, 0, 640, band * 5, hazed, weather.fog * 92);
            for (int j = begin; j < count; j++)
                if (ui[j].y > 0)
                    ui[j].a = weather.fog * 227;
            rect(0, 5 * band, 640, 480 - 5 * band, hazed, weather.fog * 227);
            flush(atlas, 1);
            Disable(GL_BLEND);
        }
        if (g->page == ROUND_PAGE && g->winds.night.stage) {
            Enable(GL_BLEND);
            nightSky(g);
            flush(atlas, 1);
            Disable(GL_BLEND);
        } else if (roundUp(g) && g->winds.peak.here) {
            Enable(GL_BLEND);
            peakSky(g);
            flush(atlas, 1);
            Disable(GL_BLEND);
        } else if (day < .6f) {
            Enable(GL_BLEND);
            const bool out = g->p.skyful & COUNTED_TEN; // There used to be a gap
            for (int j = 0; j < (out ? 1100 : 430); j++) {
                float u = fmodf(j * .61803399f + .5f - yaw / (2 * PI) + 1, 1) - .5f;
                float v = (j * 53 % 137) * .003f - top;
                bool gap = !out && fabsf(fmodf(j * .61803399f, 1) - .5f) < .021f && fabsf((j * 53 % 137) * .003f - .235f) < .075f; // It has always been there
                if (fabsf(u) < halfSky && v > 0 && !gap)
                    rect(320 + 3047 * u * lensScale, 595 * v * lensScale, j % 2 + 1 + (j > 430 && j % 13 == 0), j % 2 + 1 + (j > 430 && j % 13 == 0),
                         j % 11 == 3 ? 0xffdeaf : j % 7 == 0 ? 0xf4f3ff : 0xc6eafc, (.6f - day) * 370);
            }
            if (a == FIELD && g->p.isles & LOOKED_UP && weather.fog < .4f && weather.cloud < .8f) {
                float u = fmodf(1.5f - yaw / (2 * PI) + 1, 1) - .5f, v = .235f - top;
                if (fabsf(u) < halfSky + .02f && v > -.05f)
                    fourStars(g, 3047 * u * lensScale, 595 * v * lensScale, 1.15f);
            }
            flush(atlas, 1);
            Disable(GL_BLEND);
        }
    }
    DepthFunc(GL_LESS);
    behind = false;
}

// Match aim() on displays with an asymmetric safe area and when the
// camera leaves headroom above a battle. In clip space a shift adds
// depth to one side plane and subtracts it from the opposite plane.
// Keep the padding in openLens and the world-space occluders intact.
static Frustum framedLens(bool landscape) {
    float scale=lensScale*framing.scale;
    Frustum f=landscape ? landscapeLens(yaw,pitch,scale,eye) : openLens(yaw,pitch,scale,eye);
    float dx=(lensShift*framing.scale+framing.x)/WORLD_WIDE;
    float dy=framing.y;
    if (!dx && !dy) return f;
    V depth=f.side[0].normal;
    float origin=depth.x*eye.x+depth.y*eye.y+depth.z*eye.z;
    const float shifts[]={dx,-dx,dy,-dy};
    for (int i=0;i<4;++i) {
        Halfspace *p=f.side+i+2;
        p->normal.x+=shifts[i]*depth.x;
        p->normal.y+=shifts[i]*depth.y;
        p->normal.z+=shifts[i]*depth.z;
        p->offset-=shifts[i]*origin;
    }
    return f;
}

Frustum dfOpenLens(void) {
    return framedLens(false);
}

// The side of the camera that a boot is on can change while a villager
// waves or the player turns. Use bounds of the actual posed triangles,
// preserving their order and leaving the transparent pass intact. Adjacent
// visible blocks are still one draw. Use the open lens, with no assumptions
// about houses, terrain or whether the rows have finished loading.
static void crowd(int opaque) {
    enum { BLOCK = 64 * 3 };
    Frustum lens = dfOpenLens();
    int start = 0;
    for (int i = 0; i < opaque; i += BLOCK) {
        int n = opaque - i < BLOCK ? opaque - i : BLOCK;
        Bounds b = measure(verts + i, n);
        if (!inFrustum(&lens, &b)) {
            batch(start, i - start);
            start = i + n;
        }
    }
    batch(start, opaque - start);
}

static Frustum fieldLens(void) {
    Frustum f = framedLens(true);
    // A cold Continue can still be missing a building's row. Never
    // cull behind a wall before its silhouette is ready.
    if (stats.waitingRows)
        f.walls = 0;
    frameRidges(&f);
    return f;
}
Frustum townLens(void) {
    return lensShift ? dfOpenLens() : fieldLens();
}
static void finishTouches(void) {
    touchFinishActions();
    if (TOUCH_UI && appleDisplay.page!=PLAY && appleDisplay.minTap>60) dfPanelPadding();
}

static void drawHud(Game *g, Game *player) {
    // Every visiting portrait borrows HOME for the set only. A treat,
    // a waiting friend and a shepherd on the move all need the real area.
    hud(visiting(player) || onCover(player) ? player : g);
    finishTouches();
}
// Leave space for raised weapons and horns above the combatants. Take
// the tallest nearby threat in front, so tapping to switch foes never
// snaps the framing. Manual pitch, yaw and the boom stay untouched.
static float battleRoom(const Game *g) {
    if (!TOUCH_UI || g->page!=PLAY || g->opt.steady || g->opt.firstPerson ||
        g->cart.active || g->line.active || g->wild.progress || g->p.riding ||
        g->p.area==KITE_SEA || g->view.aim>=1) return 0;
    float a=g->p.yaw-.936f*g->view.orbit, x=sinf(a),z=cosf(a), amount=0;
    for (FoeList list=foesIn(g->p.area);list.at!=list.end;++list.at) {
        int id=*list.at;
        const Encounter *def=encounters+id;
        const Enemy *e=g->enemy+id;
        if (def->area!=g->p.area || e->under || (e->hp<=0 && !e->fading)) continue;
        float height=targetHeight(def->kind);
        if (height<=1.48f) continue;
        float dx=e->x-g->p.x,dz=e->z-g->p.z,d=dist(dx,dz);
        if (d>=11) continue;
        float front=(x*dx+z*dz)/fmaxf(.38f,d);
        float near=1-easy(3.f,11.f,d);
        float life=e->fading ? easy(0,STILL_TICKS,e->fading) : 1;
        float size=easy(1.48f,1.89f,height);
        amount=fmaxf(amount,size*near*easy(-.42f,.74f,front)*life);
    }
    return amount*(1-easy(0,1,g->view.aim));
}
bool timeScenes;
SceneCosts costs;
bool frame(Game *g) {
#if defined(DF_MEASURE_JOURNEY)
    stats.visorTris=0;
#endif
    touchReset();
    dfWorldBegin(g);
    if (g->page!=BAND_PAGE) appleDisplay.tuneAt=appleDisplay.studying=0;
    appleDisplay.page = g->page;
    if (timeScenes)
        costs = (SceneCosts){0};
    if (stats.census)
        stats.district = (DistrictWork){.district = -1, .evicted = -1, .cancelled = -1};
    stats.coverDraws = stats.coverTris = stats.coverFallback = 0;
    stats.gateCells = stats.gatePending = stats.gateMiss = stats.gateCancelled = 0;
    stats.streamMs = stats.prepareMs = stats.uploadMs = 0;
    stats.streamKiB = stats.cacheHits = stats.prepared = stats.evicted = stats.uploadBytes = 0;
    stats.nearCells = stats.farCells = stats.cellLoads = stats.cellDrops = 0;
    stats.waitingCells = stats.cellBytes = stats.surveyMask = 0;
    stats.rowLoads = stats.rowDrops = stats.waitingRows = stats.rowBytes = 0;
    stats.rowCpuMs = stats.rowUploadMs = 0;
    stats.inkSheet = -1;
    stats.inkBytes = stats.inkPending = 0;
    stats.inkMs = 0;
    stats.cellCpuMs = stats.cellUploadMs = 0;
    stats.tris = stats.calls = stats.cells = stats.actors = 0;
    stats.plateMs = stats.plateBytes = 0;
    stats.chapterMs = stats.chapterBytes = 0;
    stats.wildDrawn = stats.wildFramed = stats.wildTris = 0;
    stats.insects = stats.wingsInFrame = stats.nectarTris = stats.stillBytes = 0;
    stats.horizonBytes = stats.ridgeCuts = stats.wallCuts = stats.middleCells = stats.closeTris = stats.horizonTris = stats.townTris = stats.movingTris = 0;
    bool fitting = fittingRoom(g) || g->page == PLAYBILL;
    bool stage = g->page == BUTTON_PAGE || g->page == MOVES || g->page == THURSDAY || atHelm(g) || amongBells(g);
    lensShift = fitting ? -188.f / 320 : 0;
    remembered = umColor(g);
    grumbling = roundUp(g) && g->winds.peak.here ? peakAir(g) : 0;
    if (g->page == ROUND_PAGE && g->winds.night.stage)
        grumbling = nightAir(g);
    lensScale = g->opt.firstPerson && !g->cart.active && !g->line.active && g->page == PLAY &&
                        !g->wild.progress && g->p.area != KITE_SEA
                    ? .792f
                    : 1;
    if (g->page == LOCK_PILOT || g->page == ROSE_WINDOW)
        lensShift = (PILOT_MID - 320) / 320.f;
    if (g->page == SURVEY_GLASS)
        lensScale = 1.54f;
    if (g->page == WAYSIDE && g->inspected == FAR_LENS)
        lensScale = 2.26f;
    if (g->page == ROOT_RUN)
        lensScale = g->leaf.state == MAP_OF_MARCH ? .986f : .825f;
    if (g->page == PLAY && !g->opt.steady)
        lensScale += g->view.aim * (g->opt.firstPerson ? .218f : .143f);
    if (g->page == PLAY && !g->opt.firstPerson && !g->opt.steady)
        lensScale -= .32f * g->view.widen;
    float headroom=battleRoom(g);
    appleDisplay.battleShift=-.158f*headroom;
    lensScale*=1-.121f*headroom;
    // A portrait can borrow the cottage set. Its actions still depend on the real location.
    Game *player=g;
    Game preview;
    if (g->page == SKATING) {
        preview = *g;
        skatePoseAt(&preview, renderTravel(g->skater.timer));
        g = &preview;
    } else if (g->page == FERRY) {
        preview = *g;
        aboardAt(&preview, renderTravel(g->crossing));
        g = &preview;
    } else if (roundUp(g) && (g->p.area == DRAGON_HOUSE || g->winds.night.stage)) {
        // The bell, the round map and the old log open onto the sky
        // over Hop Hill. Keep the saved position at the point of entry.
        preview = *g;
        preview.p.area = HOP_HILL;
        g = &preview;
    } else if (visiting(g)) {
        preview = *g;
        preview.p.area = HOME;
        g = &preview;
    } else if (g->page <= CREATE || onCover(g)) {
        preview = *g;
        if (onCover(g)) {
            preview.page = TITLE;
            coverScene(&preview);
        } else
            preview.face = 0;
        preview.walk = preview.stride = 0;
        preview.moving = 0;
        preview.shield = 0;
        preview.fight = (Fight){.focus = -1};
        preview.attack = 0;
        preview.y = 0;
        preview.dodge = 0;
        preview.enemy[0].hp = 0;
        g = &preview;
    }
    int a = g->p.area, w = resolution[g->opt.res], h = w * 3 / 4;
    int qualityIndex = g->opt.res < appleDisplay.qualityCap ? g->opt.res : appleDisplay.qualityCap;
    appleDisplay.quality = qualityIndex;
    if (!dfMetalPrepareSky(qualityIndex, a==KITE_SEA && g->page!=MOVES)) return false;
    if (appleDisplay.width) {
        // Keep the original settings indices for portable saves.
        static const float quality[] = {.60f, .80f, 1.f, 1.125f};
        static const float budgets[] = {1600000, 2800000, 4200000, 6250000};
        float pixels = (float)appleDisplay.width * appleDisplay.height;
        float scale = fminf(quality[qualityIndex], sqrtf(budgets[qualityIndex]/pixels));
        w = (int)roundf(appleDisplay.width * scale);
        h = (int)roundf(appleDisplay.height * scale);
        appleDisplay.sceneWidth = w;
        appleDisplay.sceneHeight = h;
        appleDisplay.wide = appleDisplay.width * .75f / appleDisplay.height;
        bool nursery = g->page==CLASS_PAGE || g->page==NEST_PAGE ||
                       g->page==WING_PAGE || g->page==LABEL_PAGE;
        bool drill=g->page==WORKSHOP && g->p.area==DRILL_YARD && g->bench.mode>=FLOOR_FIGHT;
        framing = touchProjection(fitting || dfFriendPage(g) || g->page==KEEPSAKES || (TOUCH_UI && drill) ||
                                  (g->page==POTTERY && g->clay.mode==SHARE_POTS) || g->page == LOCK_PILOT ||
                                  g->page == ROSE_WINDOW || g->page == SURVEY_GLASS ||
                                  (TOUCH_UI && (nursery || (g->page==CABLE && !g->line.active) || g->page==SKATING || g->page==MOVES || g->page==ROUND_PAGE || g->page==YARD_PAGE ||
                                                (a==KITE_SEA && (g->page==PLAY || g->page==AIRMAIL)))));
        framing.y+=appleDisplay.battleShift;
        if (TOUCH_UI && g->page==KEEPSAKES) {
            // Carry the pedestal with its inset tray. Leave the instructions
            // below the base and keep the tallest hanging pieces clear.
            framing.y+=.051f*framing.scale;
        }
        if (dfFriendPage(g)) {
            // The left pane is in HUD coordinates. Include a real margin
            // for flapping wings and leave room for the bookmarks above.
            framing.x+=(144.f-320)/320*framing.scale;
            framing.y+=(240.f-271)/240*framing.scale;
            framing.scale*=dfFriendZoom(g);
        }
        if (TOUCH_UI && nursery) {
            // Leave the tag's complete fall and the hatchlings' wing tips
            // in the space between the title and the finger controls.
            float rise=g->page==NEST_PAGE ? -.035f : g->page==LABEL_PAGE ? .282f :
                       g->page==CLASS_PAGE ? .201f : .235f;
            framing.y+=rise*framing.scale;
            framing.scale*=g->page==NEST_PAGE ? .864f : g->page==LABEL_PAGE ? .74f : .791f;
        }
        // Keep the south edge of the lake and the skating marker above
        // the controls even when the cover's camera inset moves the HUD.
        // Give the seven pipe mouths a full finger width, keeping the
        // same optical center as their HUD targets even with uneven insets.
        if (TOUCH_UI && g->page==CABLE && g->inspected==HUSH_CAVE && !g->line.active)
            framing.scale*=1.24f*touchPipePitch()/64.f;
        if (TOUCH_UI && g->page==SKATING) framing.y+=.018f*framing.scale;
        if (TOUCH_UI && g->page==MOVES) {
            // Center the platform between the header and the playback strip.
            framing.y += framing.scale*.166f;
            framing.scale *= .942f;
        }
    }
    stats.renderArea = a;
    stats.roomHit = stats.roomDrop = stats.roomBuilt = stats.roomBytes = 0;
    stats.roomCpuMs = stats.roomUploadMs = 0;
#ifdef PICTURE_REVIEW
    // Keep every stream request, room change, upload and book preview.
    extern bool intermediate;
    if (g->page == FIELD_GUIDE)
        intermediate = false;
#endif
    // A two-page spread covers the full display. Keep the current room
    // resident instead of preparing and drawing a hidden cottage set.
    if (g->page == FIELD_GUIDE && !g->wild.binding && g->folioView != LEAF_MODEL) {
        stats.renderArea = player->p.area;
        BindFramebuffer(GL_FRAMEBUFFER, 0);
        hudViewport();
        Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Disable(GL_DEPTH_TEST);
        Enable(GL_BLEND);
        hud(player);
        finishTouches();
        flush(atlas, 1);
        return true;
    }
    if (!fitting && !stage && g->page != KEEPSAKES && !prepareRoom(a))
        return false;
    if (outside(a) && !fitting && !stage && !prepareScenery(g))
        return false;
    if (!warmDestination(player))
        return false;
    if (a == OWLHOLD && !fitting && !warmDoors(g))
        return false;
    if (a == FIELD && !fitting && !stage && !prepareCountry(g))
        return false;
    if ((a==WINDMERE || a==BELLWATER) && !fitting && !stage && !dfApproachCountry(g))
        return false;
    if (w != width || h != height)
        resize(w, h);
    if (!width) return false;
    nv = printCount = woodcutCount = 0;
    clearStills();
    dfFXClear();
    dfClothClear();
    dfGroomClear();
    dfFigureClear(qualityIndex);
    appleMannersSample(g);
    Uint64 start = SDL_GetPerformanceCounter();
#if defined(DF_REPLAY_AUDIT)
    appleDisplay.actorOwner=g;
#endif
    scene(g);
#if defined(DF_REPLAY_AUDIT)
    appleDisplay.actorOwner=NULL;
#endif
    season = g->page > CREATE && !fitting && !stage ? seasonOf(&g->p) : SUMMER;
    weather = ((outside(a) || (openAir(a) && a != TRAINING)) && g->page > CREATE && !fitting && !stage)
                  ? weatherAt(&g->p)
                  : (Weather){.sun = day};
    if (g->page == ROUND_PAGE && g->winds.night.stage)
        weather = (Weather){.sun = day};
    int opaque = finishContacts();
#ifdef PICTURE_REVIEW
    // Scene assembly advances the actors' pose history even if nobody
    // needs these pixels. Only omit submission after recording the pose.
    if (intermediate) {
        // Terrain detail depends on earlier views of each patch.
        if (a == FIELD && !fitting && !stage && g->page != KEEPSAKES) {
            Frustum f = fieldLens();
            selectCountryPages(&f);
        }
        // HUD guidance advances the turn and remaining distance.
        // Discard its sprite list after it has visited the same path.
        drawHud(g, player);
        count = 0;
        return true;
    }
#endif
    weatherEffects(g, weather);
    dfTracksDraw(g);
    Uint64 built = SDL_GetPerformanceCounter();
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    Viewport(0, 0, w, h);
    Disable(GL_BLEND);
    Disable(GL_DEPTH_TEST);
    ClearColor(.09, .085, .16, 1);
    Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Enable(GL_DEPTH_TEST);
    // Use the same lens parameters for projection and depth reconstruction.
    bool skyLens = a == KITE_SEA && lensShift == 0 && !stage;
    bool valleyLens = a == FIELD && lensShift == 0 && !stage;
    bool shelterLight = (a==HOME || a==INN) && !stage && !fitting && g->page>CREATE && g->page!=KEEPSAKES;
    bool cabinet=g->page==KEEPSAKES;
    Weather beyond = cabinet ? (Weather){.sun=1} : weather;
    if (shelterLight) {
        const int door = a==HOME ? COTTAGE : DOOR;
        Save street = g->p;
        street.area = FIELD;
        street.x = sites[door].x;
        street.z = sites[door].z;
        beyond = weatherAt(&street);
    }
    DFEnvironment environment = {
        eye.x, eye.y, eye.z, yaw, pitch, lensScale * framing.scale,
        lensShift * framing.scale + framing.x, WORLD_WIDE, framing.y,
        skyLens ? 1.0135f : valleyLens ? 1.0018f : 1.007f,
        skyLens ? 2.8f : valleyLens ? .5605f : .56f,
        renderPose(g) * DT, shelterLight ? beyond.sun : day,
        g->page == TITLE ? 395.f : g->page == MOVES ? 915.f : localMinute(&g->p) + (g->p.clock % MINUTE_TICKS) / (float)MINUTE_TICKS,
        beyond.cloud, beyond.rain, weather.wind, qualityIndex,
        g->page==MOVES || (!fitting && !stage && (outside(a) || openAir(a)) && g->page!=KEEPSAKES),
        beyond.mist, beyond.fog, beyond.snow, beyond.lying,
        cabinet ? DFKeepsakeStudio : fittingRoom(g) ? DFPortraitStudio : 0,
        shelterLight ? (dfFriendPage(g) ? 2 : 1) : 0,
        skyLens && !fitting && !cabinet && g->page!=MOVES,
        valleyLens && !fitting && !cabinet && g->page!=MOVES && g->page!=ROUND_PAGE,
        (!stage && !fitting && g->page>CREATE && g->page!=KEEPSAKES && g->page!=MOVES) ?
            dfInteriorInfo(a) : NULL,
        (!stage && !fitting && g->page>CREATE && g->page!=KEEPSAKES && g->page!=MOVES) ?
            dfActiveRoomShade(a) : (DFRoomShade){0}
    };
    dfMetalBeginWorld(&environment);
    // Nearest first. The traveler and the people around them hide walls, walls
    // hide woods, and all of them hide the painted ground, which is the
    // dearest surface to fill.
    nearLight = a == FIELD && day < 1;
    int before = stats.tris;
    BindBuffer(GL_ARRAY_BUFFER, 0);
    if (printCount) {
        cameraUniforms(facesP, a);
        BindTexture(GL_TEXTURE_2D, facesTex);
        EnableVertexAttribArray(2);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(PrintVertex), prints);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PrintVertex), &prints[0].r);
        VertexAttribPointer(2, 2, GL_UNSIGNED_SHORT, 1, sizeof(PrintVertex), &prints[0].u);
        dfSightPrints();
        DisableVertexAttribArray(2);
    }
    if (woodcutCount) {
        cameraUniforms(facesP, a);
        EnableVertexAttribArray(2);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(PrintVertex), woodcuts);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PrintVertex), &woodcuts[0].r);
        VertexAttribPointer(2, 2, GL_UNSIGNED_SHORT, 1, sizeof(PrintVertex), &woodcuts[0].u);
        BindTexture(GL_TEXTURE_2D, wallTex);
        batch(0, woodcutCount);
        DisableVertexAttribArray(2);
    }
    cameraUniforms(worldP, stage ? TRAINING : a);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), verts);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), &verts[0].r);
    if (a == FIELD && !lensShift && !stage && opaque >= 6000 * 3)
        crowd(opaque);
    else
        batch(0, opaque);
    int figures = dfFigureSubmit();
    if (figures) {
        stats.tris += figures;
        ++stats.calls;
    }
    int crossing = dfSightSubmit();
    if (crossing) {
        stats.tris += crossing;
        ++stats.calls;
    }
    int fur=dfGroomSubmit();
    if (fur) {
        stats.tris+=fur;
        ++stats.calls;
    }
    int fabric = dfClothSubmit();
    if (fabric) {
        stats.tris += fabric;
        ++stats.calls;
    }
    stats.movingTris = stats.tris - before;
    // Both the stationary actors and the scenery see the same camera.
    // Shifted views keep the full list, including their off-centre edge.
    const bool scenery = !fitting && !stage && g->page != KEEPSAKES;
    Frustum frustum;
    if (scenery) beginCutaway(g);
    if (a == FIELD && scenery) frustum = townLens();
    else frustum = dfOpenLens();
    drawStills(scenery && !lensShift ? &frustum : NULL);
    nearLight = false;
    Uint64 skyDone = SDL_GetPerformanceCounter();
    if (scenery) {
        bool cull = a == FIELD || a == BELLBOUGH || a == MARCH || !lensShift;
        bool white = ((a == FIELD && weather.lying > 0) || (season && blooming(a))) && lensShift == 0;
        GLuint settledP = white ? worldSnowP : worldP;
        if (a==FIELD) dfCanopyBegin(&frustum,lensShift ? 0 : qualityIndex);
        staticGeometry(g, a, white ? soilSnowP : soilP, settledP, cull ? &frustum : NULL);
        if (a == FIELD) {
            cottageGeometry(&g->p, settledP, &frustum);
            drawCountry(white ? meadowSnowP : meadowP, settledP, &frustum);
        }
        if (qualityIndex >= 2 && !lensShift && outside(a) && a != MARCH) {
            cameraUniforms(worldSnowP,a);
            if (a==FIELD) dfCanopyFinish();
            dfMeadow(g,a,&frustum,qualityIndex,weather.lying);
        }
        finishCutaway(leavesP, white ? worldSnowP : worldP, a);
    }
    stats.townTris =
        stats.tris - before - stats.movingTris - stats.closeTris - stats.horizonTris;
    if (g->page != THURSDAY) // The toy theatre fills the frame.
        backdrop(g, a, fitting, environment.valley);
    Uint64 hillsDone = SDL_GetPerformanceCounter();
    before = stats.tris;
    nearLight = a == FIELD && day < 1;
    cameraUniforms(worldP, stage ? TRAINING : a);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), verts);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), &verts[0].r);
    if (nv > opaque) {
        // Light falls on light. If these hid one another, two lamps over the
        // same boards would flash wherever their pools meet.
        Enable(GL_BLEND);
        DepthMask(0);
        batch(opaque, nv - opaque);
        DepthMask(1);
        Disable(GL_BLEND);
    }
    int firstPersonVertices = 0;
    if (g->opt.firstPerson && !g->cart.active && !g->line.active && g->page == PLAY &&
        a != KITE_SEA) {
        // One camera-local submission. The world color is retained even
        // when a wall is closer to the eye than the tip of a sword.
        nv = 0;
        firstArms(g);
        firstPersonVertices = nv;
    }
    stats.movingTris += stats.tris - before;
    Uint64 actorsDone = SDL_GetPerformanceCounter();
    forgetDepth();
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    Viewport(0, 0, appleDisplay.width ?: 640, appleDisplay.height ?: 480);
    Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    Disable(GL_DEPTH_TEST);
    sprite(0, 0, 640, 480, 0, 1, 1, -1, 0xffffff, 255);
    flush(view, 0);
    dfMetalDrawEffects();
    // The final target has a fresh depth plane. Keep the hands in front
    // of close walls without erasing the depth used for world lighting.
    if (firstPersonVertices) {
        Enable(GL_DEPTH_TEST);
        UseProgram(worldP);
        BindBuffer(GL_ARRAY_BUFFER, 0);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), verts);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), &verts[0].r);
        aim(worldP, (V){0}, 0, 1, 0, 1, 0, 1, 1.007f, .56f, NULL);
        batch(0, firstPersonVertices);
        stats.movingTris += firstPersonVertices / 3;
#if defined(DF_MEASURE_JOURNEY)
        stats.visorTris=firstPersonVertices/3;
#endif
        Disable(GL_DEPTH_TEST);
    }
    bool waypoint = g->page==MAP && g->p.area==FIELD && !g->far.look &&
                    g->desk.mode>=MOVE_CURSOR && g->desk.mode<=JOURNEY_MAP;
    bool directory = g->page==MAP && g->p.area==FIELD && !g->far.look &&
                     (g->peopleChart || g->desk.mode==PLACE_LIST);
    bool theatre=g->page==GREEN_PAGE && (g->green.mode==STAGE_RULES || g->green.mode==STAGE_PIPES ||
                    g->green.mode==STAGE_CHAIR || g->green.mode==STAGE_WIN ||
                    g->green.mode==STAGE_BOW || g->green.mode==STAGE_BILL);
    if (TOUCH_UI && (g->page==PAN_STACK || g->page==LAKE_LIGHTS))
        appleDisplay.panelWidth=appleDisplay.panelLimit<800 ? appleDisplay.panelLimit:800;
    if (TOUCH_UI && g->page==TABLE_GAMES && g->table.at==TABLE_APPLES && appleDisplay.minTap>60)
        appleDisplay.panelWidth=appleDisplay.panelLimit<760 ? appleDisplay.panelLimit:760;
    if (TOUCH_UI && !g->pen.open && (g->page==PAUSE || g->page==OPTIONS || g->page==CONTENTS ||
                                    g->page==SUPPLIES || g->page==SHOP || g->page==MOVES ||
                                    g->page==MONEY || g->page==PANTRY || g->page==TALK || g->page==FAR_MAP ||
                                    (g->page==CASE_PAGE && (g->file.mode==FILE_PAIR ||
                                                          g->file.mode==FILE_NOTES)) ||
                                    (g->page==INN_BOOK && !g->lodge.review) ||
                                    (g->page==WAYBILL && !g->deskBook.review) ||
                                    g->page==ALBUM || g->page==TRICKS_PAGE || g->page==LAMP_TABLE ||
                                    g->page==WATER_LIGHT || g->page==BAND_PAGE || g->page==SWATCHES ||
                                    waypoint || directory || theatre || dfWingMode(g))) {
        appleDisplay.panelWidth = appleDisplay.panelLimit;
        if (waypoint) appleDisplay.atlas.right += (touchWidth()-640)*3/5;
    }
#ifdef DF_REPLAY_AUDIT
    if (appleDisplay.trace && touchWidth()>640)
        fprintf(appleDisplay.trace,"W\t%d\n",touchWidth());
#endif
    hudViewport();
    Enable(GL_BLEND);
#ifdef DF_REPLAY_AUDIT
    // Keep the HUD's navigation and touch queries identical to a
    // regular replay. Only its final sprite batches are optional.
    skipHudInk=appleDisplay.sceneOnly && (g->page==PLAY || dfWingMode(g) || theatre ||
                                          (g->page==AIRMAIL && g->p.area==KITE_SEA));
#endif
    drawHud(g, player);
    flush(atlas, 1);
#ifdef DF_REPLAY_AUDIT
    skipHudInk=false;
#endif
    if (g->page == FOX_REPLY)
        showLetters();
    if (timeScenes) {
        costs.assembly = built - start;
        costs.sky = skyDone - built;
        costs.terrain = hillsDone - skyDone;
        costs.moving = actorsDone - hillsDone;
        costs.ui = SDL_GetPerformanceCounter() - actorsDone;
    }
    if (elapsedMs(start) > 45) {
        double unit = 1000. / SDL_GetPerformanceFrequency();
        fprintf(stderr,
                "Slow draw %d page %d, build %.2f sky %.2f static %.2f dynamic %.2f interface %.2f "
                "ms\n",
                a, g->page, (built - start) * unit, (skyDone - built) * unit,
                (hillsDone - skyDone) * unit, (actorsDone - hillsDone) * unit,
                elapsedMs(actorsDone));
    }
    return true;
}
// Optional on-console verification. Read the window back before swapping.
// Compare against RGB source ink, allowing for a 5:6:5 presentation surface.
// Only this diagnostic touches the readback buffer.
static unsigned char pageInk[4 * LEAF_WIDTH * LEAF_HEIGHT];
_Static_assert(LEAF_WIDTH *LEAF_HEIGHT >= LETTER_W * LETTER_H, "fit the Fox pictures");
_Static_assert(LETTER_W *LETTER_H >= PRINT_W * PRINT_H, "allocate a full proof sheet");
static bool checkPage(int id, int side, int x, int y) {
    bool letter = id == PRINT_COUNT;
    int w = letter ? LETTER_W : PRINT_W, h = letter ? LETTER_H : PRINT_H;
    int stride = letter ? 2 * LETTER_W : PRINT_W * PRINT_COLS;
    ReadPixels(x, 480 - y - h, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pageInk);
    const unsigned char *base =
        letter
            ? cards + 3 * side * LETTER_W
            : chapters + 3 * ((id % PRINT_COLS) * PRINT_W + (id / PRINT_COLS) * PRINT_H * stride);
    unsigned diff = 0, lit = 0, holes = 0;
    for (int row = 0; row < h; ++row)
        for (int col = 0; col < w; ++col) {
            const unsigned char *actual = pageInk + 4 * ((h - row - 1) * w + col);
            const unsigned char *expected = base + 3 * (row * stride + col);
            for (int k = 0; k < 3; ++k)
                diff += abs(actual[k] - expected[k]);
            holes += actual[3] != 255;
            lit += actual[0] + actual[1] + actual[2] > 310;
        }
    double mean = diff / (3. * w * h);
    if (GetError() != GL_NO_ERROR || mean > 5.0 || lit < 300 || holes) {
        fprintf(stderr, "Picture %d side %d: error %.2f, lit %u, alpha holes %u\n", id, side, mean,
                lit, holes);
        return false;
    }
    return true;
}

// Verify the decode, the upload and the actual final surface independently
// of the player. Exercise both the first allocation and every subimage.
static bool proofLeaves(const Game *g) {
    for (int k = 0; k < PLATE_COUNT; k++) {
        for (int stage = k < KINDS || k >= LEAF_FOLK ? NO_SIGN : PICTURE; stage <= PICTURE; stage++) {
            rect(0, 0, 640, 480, INK, 255);
            fieldPlate(k, 31, 91, stage);
            if (leafKey[leafSlot] != 3 * k + stage)
                return false;
            ReadPixels(31, 480 - 91 - LEAF_HEIGHT, LEAF_WIDTH, LEAF_HEIGHT, GL_RGBA,
                       GL_UNSIGNED_BYTE, pageInk);
            int difference = 0, outline = 0;
            for (int j = 0; j < LEAF_HEIGHT; j++)
                for (int i = 0; i < LEAF_WIDTH; i++) {
                    const unsigned char *expected = printInk + 3 * (j * LEAF_WIDTH + i);
                    const unsigned char *pixel =
                        pageInk + 4 * ((LEAF_HEIGHT - 1 - j) * LEAF_WIDTH + i);
                    if (pixel[3] != 255)
                        return false;
                    for (int n = 0; n < 3; n++)
                        difference += abs(pixel[n] - expected[n]);
                    outline += pixel[0] + pixel[1] + pixel[2] < 520;
                }
            if (GetError() != GL_NO_ERROR || outline < 650 ||
                difference > 5 * 3 * LEAF_WIDTH * LEAF_HEIGHT) {
                fprintf(stderr, "Field plate %d stage %d, %d dark pixels, RGB error %d\n", k, stage,
                        outline, difference);
                return false;
            }
        }
    }
    // Revisit both of the last two drawings. Neither should trigger
    // a decode or upload, even if both pages turn in the same frame.
    fieldPlate(PLATE_COUNT - 2, 31, 91, PICTURE);
    fieldPlate(PLATE_COUNT - 1, 31, 91, PICTURE);
    stats.plateBytes = 0;
    for (int k = PLATE_COUNT - 2; k < PLATE_COUNT; k++) {
        fieldPlate(k, 31, 91, PICTURE);
        if (leafKey[leafSlot] != 3 * k + PICTURE || stats.plateBytes || GetError() != GL_NO_ERROR)
            return false;
    }
    for (int k = LEAF_FOLK; k < PLATE_COUNT; k++)
        if (!folkFits(k))
            return false;
    for (int k = 0; k < OUTINGS; k++)
        if (!spyFits(k)) {
            fprintf(stderr, "Too long for the page: %s\n", spied[k].name);
            return false;
        }
    // Each idea fits its card, for every story and everybody.
    for (int kind = IDEA_CHAPTER; kind <= IDEA_PERSON; kind++) {
        static const int most[] = {[IDEA_CHAPTER] = QUEST_COUNT, [IDEA_HELLO] = FOLK_PAGES, [IDEA_SIDE] = SIDE_NOTICES, [IDEA_PLACE] = FAR_STOPS, [IDEA_ERRAND] = ERRANDS, [IDEA_PERSON] = FOLK_PAGES};
        for (int id = 0; id < most[kind]; id++)
            if ((kind != IDEA_ERRAND || errandSite(g, id) >= 0) && !ideaFits(g, (Idea){kind, id})) {
                fprintf(stderr, "Too long for the card: %s\n", ideaTitle(g, (Idea){kind, id}));
                return false;
            }
    }
    rect(0, 0, 640, 480, INK, 255);
    flush(atlas, 1);
    fprintf(stderr, "PASS %d people fit on their pages\n", FOLK_PAGES);
    fprintf(stderr, "PASS %d field plates, %d silhouettes and %d pencil studies\n", PLATE_COUNT,
            KINDS + FOLK_PAGES, KINDS);
    return true;
}

// Both walls full, first in reverse order, then redrawn and finally replaced.
// Use every slot and read the actual ink from the display after the upload.
static bool proofFrames(void) {
    bool ok = true;
    V zero = {0};
    for (int pass = 0; pass < 3; pass++) {
        woodcutCount = stats.chapterBytes = 0;
        for (int i = JIGSAWS; i-- > 0;) {
            int id = pass < 2 ? i : PRINT_COUNT - 1 - i;
            hangWoodcut(zero, zero, zero, zero, i, id);
        }
        ok &= woodcutCount == 6 * JIGSAWS;
        ok &= stats.chapterBytes == (pass == 1 ? 0 : JIGSAWS * 3 * PRINT_W * PRINT_H);
        for (int i = 0; i < JIGSAWS; i++) {
            int id = pass < 2 ? i : PRINT_COUNT - 1 - i;
            sprite(47, 95, PRINT_W, PRINT_H, (i % WALL_COLS) / (float)WALL_COLS,
                   (i / WALL_COLS) / (float)WALL_ROWS, 1.f / (float)WALL_COLS, 1.f / (float)WALL_ROWS, 0xffffff, 255);
            flush(wallTex, 0);
            ok &= checkPage(id, 0, 47, 95);
        }
    }
    woodcutCount = 0;
    if (ok)
        fprintf(stderr, "PASS %d wall prints, reuse and replacement\n", JIGSAWS);
    return ok;
}

bool proofBook(Game *g) {
    bool ok = true;
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    Viewport(0, 0, 640, 480);
    Disable(GL_DEPTH_TEST);
    Enable(GL_BLEND);
    // Text first. Every print below starts from a cleared page.
    ok &= proofWork() && proofMap();
    ok &= proofTracks();
    ok &= proofNotices(&g->p);
    ok &= proofArmory();
    ok &= proofSeeds();
    for (int i = 0; i < PRINT_COUNT; i++) {
        rect(0, 0, 640, 480, INK, 255);
        stats.chapterBytes = 0;
        drawChapter(47, 95, i);
        ok &= stats.chapterBytes <= 3 * PRINT_W * PRINT_H;
        ok &= checkPage(i, 0, 47, 95);
        stats.chapterBytes = 0;
        drawChapter(47, 95, i);
        ok &= stats.chapterBytes == 0;
    }
    ok &= proofFrames();
    ok &= proofLeaves(g);
    showLetters();
    ok &= checkPage(PRINT_COUNT, 0, 47, 128);
    ok &= checkPage(PRINT_COUNT, 1, 337, 128);
    // Test the reverse switch and the smaller in-world frame as well.
    panel(432, 41, 185, 208);
    drawChapter(440, 49, SLEEPING_MAIL);
    ok &= checkPage(SLEEPING_MAIL, 0, 440, 49);
    if (ok)
        fprintf(stderr, "PASS %d native prints, both Fox pictures and key after page swap\n",
                PRINT_COUNT);

    GLint nAlpha = 0;
    GetIntegerv(GL_ALPHA_BITS, &nAlpha);
    fprintf(stderr, "Output surface alpha %d bits\n", nAlpha);
    g->p.area = FIELD;
    g->page = FIELD_GUIDE;
    g->wild.binding = true;
    for (int k = IVI_PAGES; k < KINDS; ++k) {
        g->row = k;
        if (!frame(g))
            return false;
        ReadPixels(59, 480 - 305, 160, 160, GL_RGBA, GL_UNSIGNED_BYTE, pageInk);
        int light = 0, cut = 0, transparent = 0;
        for (int n = 0; n < 160 * 160; ++n) {
            const unsigned char *v = pageInk + 4 * n;
            transparent += v[3] < 250;
            light += v[0] > 205 && v[1] > 190 && v[2] > 100;
            cut += v[0] > 32 && v[0] < 119 && v[2] > 40 && v[0] * 10 > v[1] * 13;
        }
        fprintf(stderr, "Lamp %d: lit %d, cut paper %d, low alpha %d\n", k, light, cut,
                transparent);
        if (GetError() != GL_NO_ERROR || light < 3800 || cut < 1600 || transparent) {
            ok = false;
        }
    }
    if (ok)
        fprintf(stderr, "PASS all four lamps on the output surface\n");
    return ok;
}

void capture(const char *name) {
    // Same top-down BMP the desktop build writes, without SDL.
    unsigned char *p = malloc(640 * 480 * 4), tmp[2560];
    if (!p)
        return;
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, p);
    for (int i = 0; i < 240; i++) {
        unsigned char *a = p + i * 2560, *b = p + (479 - i) * 2560;
        memcpy(tmp, a, 2560);
        memcpy(a, b, 2560);
        memcpy(b, tmp, 2560);
    }
    FILE *out = fopen(name, "wb");
    if (out) {
        unsigned char h[54] = {'B', 'M'};
        unsigned size = 54 + 640 * 480 * 3;
        memcpy(h + 2, &size, 4);
        unsigned off = 54, dib = 40;
        memcpy(h + 10, &off, 4);
        memcpy(h + 14, &dib, 4);
        int w = 640, ht = 480;
        memcpy(h + 18, &w, 4);
        memcpy(h + 22, &ht, 4);
        unsigned short planes = 1, bpp = 24;
        memcpy(h + 26, &planes, 2);
        memcpy(h + 28, &bpp, 2);
        fwrite(h, 1, 54, out);
        unsigned char row[640 * 3];
        // BMP rows are stored bottom-up. p is top-down after the flip above.
        for (int y = 479; y >= 0; y--) {
            const unsigned char *src = p + y * 2560;
            for (int x = 0; x < 640; x++) {
                row[x * 3] = src[x * 4 + 2];
                row[x * 3 + 1] = src[x * 4 + 1];
                row[x * 3 + 2] = src[x * 4];
            }
            fwrite(row, 1, sizeof row, out);
        }
        fclose(out);
    }
    free(p);
}
void shutdownGL(void) {
    DeleteProgram(leavesP);
    DeleteProgram(worldP);
    DeleteProgram(facesP);
    DeleteTextures(1, &facesTex);
    DeleteTextures(1, &windowTex);
    DeleteProgram(soilP);
    DeleteProgram(meadowP);
    DeleteProgram(soilSnowP);
    DeleteProgram(meadowSnowP);
    DeleteProgram(worldSnowP);
    DeleteProgram(quadP);
    freeScenery();
    DeleteTextures(1, &woodtex);
    DeleteTextures(1, &atlas);
    DeleteTextures(1, &view);
    DeleteTextures(1, &worldTexture);
    worldTexture = 0;
    DeleteTextures(1,&nightTexture);
    nightTexture=0;
    DeleteTextures(DF_CHARTS,chartTextures);
    memset(chartTextures,0,sizeof chartTextures);
    DeleteTextures(1, &letterTex);
    DeleteTextures(CARD_SLOTS, storyTex);
    DeleteTextures(1, &wallTex);
    memset(storyTex, 0, sizeof storyTex);
    memset(framed, 0, sizeof framed);
    wallTex = 0;
    DeleteTextures(2, leafTex);
    leafTex[0] = leafTex[1] = 0;
    leafKey[0] = leafKey[1] = -1;
    leafSlot = 0;
    DeleteTextures(1, &cloudTex);
    DeleteTextures(1, &skytex);
    DeleteFramebuffers(1, &fbo);
    DeleteRenderbuffers(1, &depth);
    // texture() creates a fresh resource only for an empty name.
    cloudTex = letterTex = windowTex = facesTex = 0;
    atlas = view = skytex = woodtex = depth = fbo = 0;
    width = height = depthBits = nextPrintSlot = 0;
    worldP = worldSnowP = soilP = meadowP = facesP = leavesP = quadP = 0;
    soilSnowP = meadowSnowP = 0;
    memset(&stats,0,sizeof stats);
}

void recordFrame(void) {
    static unsigned char pixels[640 * 480 * 4];
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (fwrite(pixels, 1, sizeof pixels, stdout) != sizeof pixels)
        exit(3);
}
