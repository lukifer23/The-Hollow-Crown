#include "interface.h"
#include "expression.h"
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#include <SDL_opengles2.h>
#include <stddef.h>
#include <stdlib.h>
#include "width.h"
#define API(F)                                                                                     \
    F(CreateShader)                                                                                \
    F(ShaderSource)                                                                                \
    F(CompileShader)                                                                               \
    F(GetShaderiv)                                                                                 \
    F(GetShaderInfoLog)                                                                            \
    F(CreateProgram)                                                                               \
    F(AttachShader)                                                                                \
    F(BindAttribLocation)                                                                          \
    F(LinkProgram)                                                                                 \
    F(GetProgramiv)                                                                                \
    F(DeleteShader)                                                                                \
    F(UseProgram)                                                                                  \
    F(GetUniformLocation)                                                                          \
    F(Uniform4f)                                                                                   \
    F(GetString)                                                                                   \
    F(GetIntegerv)                                                                                 \
    F(GetShaderPrecisionFormat)                                                                    \
    F(GetError)                                                                                    \
    F(GenBuffers)                                                                                  \
    F(BindBuffer)                                                                                  \
    F(BufferData)                                                                                  \
    F(GenerateMipmap) F(GenTextures) F(BindTexture) F(TexImage2D) F(TexParameteri)                 \
        F(GenFramebuffers) F(BindFramebuffer) F(FramebufferTexture2D) F(GenRenderbuffers)          \
            F(BindRenderbuffer) F(RenderbufferStorage) F(FramebufferRenderbuffer)                  \
                F(CheckFramebufferStatus) F(Viewport) F(ClearColor) F(Clear) F(Enable) F(Disable)  \
                    F(EnableVertexAttribArray) F(DisableVertexAttribArray) F(VertexAttribPointer)  \
                        F(DrawArrays) F(BlendFunc) F(ReadPixels) F(DeleteProgram) F(DeleteBuffers) \
                            F(DeleteTextures) F(DeleteFramebuffers) F(DeleteRenderbuffers)
#define DECL(n) static __typeof__(&gl##n) n;
API(DECL)
extern unsigned char sky[], cirrus[], gloam[], cards[], sheet[], pigments[], windowView[];
#define TILE_DECL(area, image, width, flags) extern const unsigned char tile_##image[];
LANDSCAPES(TILE_DECL)
#undef TILE_DECL
static const struct {
    const unsigned char *data;
    int width;
} maps[OUTDOORS] = {
#define TILE_DEF(area, image, width, flags) [INDEX_##area] = {tile_##image, width},
    LANDSCAPES(TILE_DEF)
#undef TILE_DEF
};
int resolution[] = {320, 400, 480, 640};
Stats stats;
V eye;
float yaw, pitch, day, lensScale = 1;
Vertex verts[90000];
int nv;
static float lensShift;
static GLuint letterTex, windowTex, facesP, facesTex, worldP, soilP, groundtex, quadP, atlas, view, skytex, airtex,
    depth, fbo, land, inside;
static int loaded = -1;
static int width;
typedef struct {
    int start, count;
    float x, z;
} Cell;
enum { CHUNKS = 64, INDOORS = CHUNKS, MONUMENTS = INDOORS + AREAS - 1, GROUND = MONUMENTS + 1 };
static Cell cells[GROUND + CHUNKS];
// Preserve tree spans inside a cell so foliage between camera and player
// can be omitted without resubmitting a buffer or cutting a hole in terrain.
typedef struct {
    int id, start, end;
} Span;
static Span spans[CANOPY];
static int offset, spanCount;
void treerange(int i, int start) {
    spans[spanCount++] = (Span){i, offset + start, offset + nv};
}
static void batch(int start, int count) {
    if (count <= 0)
        return;
    DrawArrays(GL_TRIANGLES, start, count);
    stats.calls++;
    stats.tris += count / 3;
}

static GLuint shader(GLenum kind, const char *src) {
    GLuint s = CreateShader(kind);
    ShaderSource(s, 1, &src, NULL);
    CompileShader(s);
    int ok;
    GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        GetShaderInfoLog(s, sizeof buf, NULL, buf);
        fprintf(stderr, "%s\n", buf);
        exit(2);
    }
    return s;
}
static GLuint program(const char *vs, const char *fs) {
    GLuint a = shader(GL_VERTEX_SHADER, vs), b = shader(GL_FRAGMENT_SHADER, fs),
           p = CreateProgram();
    AttachShader(p, a);
    AttachShader(p, b);
    BindAttribLocation(p, 0, "pos");
    BindAttribLocation(p, 1, "color");
    BindAttribLocation(p, 2, "pattern");
    LinkProgram(p);
    int ok;
    GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "Shader link failed\n");
        exit(2);
    }
    DeleteShader(a);
    DeleteShader(b);
    return p;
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
static void resize(int w) {
    int h = w * 3 / 4;
    texture(&view, w, h, GL_RGBA, NULL);
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, view, 0);
    BindRenderbuffer(GL_RENDERBUFFER, depth);
    RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, w, h);
    FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    if (CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE || GetError()) {
        fprintf(stderr, "Unsupported RGBA + depth16 at %d\n", w);
        exit(2);
    }
    width = w;
}
// Cell ranges describe one outdoor landscape and a separate indoor buffer.
// The CPU staging array lives only for this transfer, never on steady frames.
static bool makeScenery(int area) {
    BindBuffer(GL_ARRAY_BUFFER, area < 0 ? inside : land);
    int total = 0;
    Vertex *all = malloc(600000 * sizeof(Vertex));
    if (!all)
        return false;
    for (int i = 0; i < COUNT(cells); i++) {
        if ((i >= INDOORS && i < MONUMENTS) != (area < 0))
            continue;
        if (area < 0 && outside(i - INDOORS + 1))
            continue;
        int row = i < GROUND ? i : i - GROUND;
        int x = row % 8 * 16 - 64, z = row / 8 * 16 - 40;
        nv = 0;
        offset = total;
        if (i < CHUNKS)
            terrain(area, x, z);
        else if (i >= GROUND)
            soil(area, x, z);
        else if (i == MONUMENTS)
            buildLandmarks(area);
        else
            room(i - INDOORS + 1);
        if (nv + total > 600000) {
            fprintf(stderr, "Static budget exceeded\n");
            free(all);
            return false;
        }
        cells[i] = (Cell){total, nv, x + 8, z + 8};
        memcpy(all + total, verts, nv * sizeof(Vertex));
        total += nv;
    }
    BufferData(GL_ARRAY_BUFFER, total * sizeof(Vertex), all, GL_STATIC_DRAW);
    free(all);
    if (area >= 0) {
        stats.streamKiB += total * sizeof(Vertex) / 1024;
        stats.geometryKiB = total * sizeof(Vertex) / 1024;
    }
    fprintf(stderr, "landscape %d, %d triangles, %d KiB\n", area, total / 3, total / 64);
    return GetError() == GL_NO_ERROR;
}

static bool changeLandscape(int area) {
    Uint64 begin = SDL_GetPerformanceCounter();
    int i = surveyIndex(area);
    if (i < 0)
        return false;
    int size = maps[i].width;
    const unsigned char *tile = maps[i].data;
    BindTexture(GL_TEXTURE_2D, groundtex);
    TexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, tile);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    GenerateMipmap(GL_TEXTURE_2D);
    if (GetError() != GL_NO_ERROR) {
        fprintf(stderr, "Landscape texture failed\n");
        return false;
    }
    spanCount = 0;
    stats.streamKiB = size * size * 2 / 1024;
    if ((area == BLACKROOT) != (loaded == BLACKROOT)) {
        texture(&skytex, 1024, 256, GL_RGB, area == BLACKROOT ? gloam : sky);
        stats.streamKiB += 768;
    }
    if (!makeScenery(area))
        return false;
    loaded = area;
    stats.streamMs = 1000.0 * (SDL_GetPerformanceCounter() - begin) / SDL_GetPerformanceFrequency();
    stats.lastStreamMs = stats.streamMs;
    return true;
}

bool renderer(void) {
#define LINK(n)                                                                                    \
    if (!(n = (__typeof__(n))SDL_GL_GetProcAddress("gl" #n))) {                                    \
        fprintf(stderr, "Missing gl%s\n", #n);                                                     \
        return false;                                                                              \
    }
    API(LINK)
    int max, range[2], prec;
    GetIntegerv(GL_MAX_TEXTURE_SIZE, &max);
    GetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_MEDIUM_FLOAT, range, &prec);
    fprintf(stderr, "%s | %s | texture %d mediump %d\n", GetString(GL_RENDERER),
            GetString(GL_VERSION), max, prec);
    if (max < 1024) {
        fprintf(stderr, "The landscape needs 1024-pixel textures.\n");
        return false;
    }
    const char *vs =
        "attribute vec3 pos;attribute vec4 color;uniform vec4 cam,rot,fog,lens;varying lowp vec4 "
        "tint;"
        "attribute vec2 pattern;varying mediump vec2 printed;varying lowp vec3 light,skin;"
        "varying mediump vec2 uv;varying lowp vec4 haze;"
        "void main(){vec3 p=pos-cam.xyz;float d=dot(p.xz,rot.xy);float z=d*rot.w-p.y*rot.z;"
        "gl_Position=vec4(dot(p.xz,vec2(rot.y,-rot.x))*1.36,(p.y*rot.w+d*rot.z)*1.8133,z*lens.z-lens.w,z);"
        "gl_Position.xy*=lens.y;gl_Position.x+=lens.x*z;uv=(pos.xz+vec2(64.,40.))/128.;"
        "printed=pattern;skin=color.rgb;"
        "light=mix(vec3(.42,.52,.78),vec3(1.),cam.w)*color.a*1.25;"
        "haze=vec4(fog.rgb,smoothstep(fog.w*.25,fog.w,z));"
        "tint=vec4(mix(color.rgb*vec3(.42,.52,.78),color.rgb,cam.w),color.a);}";
    worldP = program(vs, "precision mediump float;varying lowp vec4 tint,haze;void main(){"
                         "gl_FragColor=vec4(mix(tint.rgb,haze.rgb,haze.a),tint.a);}");
    soilP =
        program(vs, "precision mediump float;varying lowp vec4 tint,haze;varying mediump vec2 uv;"
                    "uniform sampler2D tex;void main(){lowp vec3 c=texture2D(tex,uv).rgb*tint.rgb;"
                    "gl_FragColor=vec4(mix(c,haze.rgb,haze.a),1.);}");
    // Ink alpha describes how much pigment covers the base skin colour.
    // Surface patches share the regular depth test and write opaque pixels.
    facesP = program(vs, "precision mediump float;varying lowp vec3 light,skin;"
                         "varying lowp vec4 haze;varying mediump vec2 printed;"
                         "uniform sampler2D tex;void main(){lowp vec4 t=texture2D(tex,printed);"
                         "lowp vec3 c=mix(skin,t.rgb,t.a)*light;"
                         "gl_FragColor=vec4(mix(c,haze.rgb,haze.a),1.);}");
    quadP =
        program("attribute vec4 pos;attribute vec4 color;varying mediump vec2 uv;varying lowp vec4 "
                "tint;void "
                "main(){gl_Position=vec4(pos.x/320.-1.,1.-pos.y/240.,0.,1.);uv=pos.zw;tint=color;}",
                "precision mediump float;varying mediump vec2 uv;varying lowp vec4 tint;uniform "
                "sampler2D tex;uniform vec4 mode;"
                "void main(){vec4 "
                "t=texture2D(tex,uv);gl_FragColor=tint*vec4(mix(t.rgb,vec3(1.),mode.x),t.a);}");
    texture(&atlas, 512, 512, GL_ALPHA, sheet);
    texture(&facesTex, 512, 512, GL_RGBA, pigments);
    texture(&windowTex, 640, 480, GL_RGB, windowView);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    texture(&letterTex, 512, 184, GL_RGB, cards);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    texture(&skytex, 1024, 256, GL_RGB, sky);
    texture(&airtex, 1024, 256, GL_RGB, cirrus);
    GenTextures(1, &groundtex);
    GenFramebuffers(1, &fbo);
    GenRenderbuffers(1, &depth);
    resize(320);
    GenBuffers(1, &land);
    GenBuffers(1, &inside);
    if (!makeScenery(-1) || !changeLandscape(FIELD))
        return false;
    EnableVertexAttribArray(0);
    EnableVertexAttribArray(1);
    BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return GetError() == GL_NO_ERROR;
}
typedef struct {
    float x, y, u, v;
    unsigned char r, g, b, a;
} Sprite;
static Sprite ui[12000];
static int count;
static void sprite(float x, float y, float w, float h, float u, float v, float du, float dv,
                   Color c, int a) {
    if (count + 6 > COUNT(ui))
        return;
    for (int j = 0; j < 6; j++) {
        int i = (j == 3 ? 0 : j == 4 ? 2 : j == 5 ? 3 : j), r = i == 1 || i == 2, b = i >= 2;
        ui[count++] = (Sprite){x + r * w, y + b * h, u + r * du, v + b * dv, c >> 16, c >> 8, c, a};
    }
}
static void flush(GLuint tex, int font) {
    UseProgram(quadP);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    BindTexture(GL_TEXTURE_2D, tex);
    Uniform4f(GetUniformLocation(quadP, "mode"), font, 0, 0, 0);
    VertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(Sprite), ui);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Sprite), &ui[0].r);
    DrawArrays(GL_TRIANGLES, 0, count);
    count = 0;
    stats.calls++;
}
void rect(int x, int y, int w, int h, Color c, int a) {
    sprite(x, y, w, h, .003, .996, 0, 0, c, a);
}
void icon(int x, int y, int size, int id, Color tint) {
    sprite(x, y, size, size, (id % 16) * 32 / 512.f, (412 + (id / 16) * 32) / 512.f, 32 / 512.f,
           32 / 512.f, tint, 255);
}

static int advance(unsigned char ch, int size) {
    return ch >= 32 && ch < 128 ? widths[96 * size + ch - 32] : 0;
}
int textWidth(const char *s, int size) {
    int w = 0;
    while (*s)
        w += advance(*s++, size);
    return w;
}
int paragraph(const char *s, int x, int y, int width, Color c) {
    while (*s) {
        int n = 0, w = 0, space = 0;
        while (s[n] && s[n] != '\n' && n < 240) {
            w += advance(s[n], 0);
            if (w > width && n)
                break;
            if (s[n] == ' ')
                space = n;
            n++;
        }
        if (s[n] && s[n] != '\n' && space)
            n = space;
        label(x, y, 0, c, "%.*s", n, s);
        s += n;
        while (*s == ' ')
            s++;
        if (*s == '\n')
            s++;
        y += 25;
    }
    return y;
}
void label(int x, int y, int size, Color c, const char *fmt, ...) {
    char s[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(s, sizeof s, fmt, args);
    va_end(args);
    int n = size ? 16 : 21, k = size ? 32 : 24;
    if (x < 0)
        x = -x - textWidth(s, size) / 2;
    for (char *t = s; *t; t++) {
        int i = *t - 32;
        if ((unsigned)i >= 96)
            continue;
        sprite(x, y, k, k, (i % n * k) / 512.f, (i / n * k + 120 * size) / 512.f, k / 512.f,
               k / 512.f, c, 255);
        x += widths[96 * size + i];
    }
}
void logo(void) {
    for (int i = 1; i >= 0; i--)
        sprite(64 + i * 2, 39 + i * 3, 512, 100, 0, 312 / 512.f, 1, 100 / 512.f,
               i ? 0x142337 : 0xffe9af, 255);
}
static void cameraUniforms(GLuint id, int a) {
    UseProgram(id);

    float s = sinf(yaw), c = cosf(yaw);
    // The chase camera stays well clear of the saddle in flight. Move
    // the near plane from 28 cm to 1.4 m for the 207 m view on D16.
    bool skyView = a == KITE_SEA && lensShift == 0;
    Uniform4f(GetUniformLocation(id, "lens"), lensShift, lensScale, skyView ? 1.0135f : 1.007f, skyView ? 2.8f : .56f);
    Uniform4f(GetUniformLocation(id, "cam"), eye.x, eye.y, eye.z, day);
    Uniform4f(GetUniformLocation(id, "rot"), s, c, sinf(pitch), cosf(pitch));
    float f = .32f + .68f * day;
    bool room = !outside(a) && a != TRAINING;
    if (a == KITE_SEA) {
        Uniform4f(GetUniformLocation(id,"fog"),.745f*f,.863f*f,.941f*f,178);
        return;
    }
    if (a == BLACKROOT) {
        Uniform4f(GetUniformLocation(id, "fog"),.242f*f, .476f*f, .584f*f, 79);
        return;
    }
    if (a == SPINE) {
        Uniform4f(GetUniformLocation(id, "fog"), .706f * f, .827f * f, .973f * f, 89);
        return;
    }
    if (a == LEDGER) {
        Uniform4f(GetUniformLocation(id, "fog"), .155f, .108f, .273f, 46);
        return;
    }
    Uniform4f(GetUniformLocation(id, "fog"), room ? .12f : .73f * f, room ? .11f : .82f * f,
              room ? .2f : .85f * f, room ? 32 : 76);
}
// Join adjacent visible ranges and split only at a skipped tree. The
// ground and the scenery have identical chunk order but different shaders.
static void submitCells(int base, const bool *visible, const Span *skip, int skips) {
    int i = 0, j = 0;
    while (i < CHUNKS) {
        if (!visible[i]) {
            i++;
            continue;
        }
        int start = cells[base + i].start;
        int end = start;
        do {
            end += cells[base + i].count;
            i++;
        } while (i < CHUNKS && visible[i]);
        while (j < skips && skip[j].start < end) {
            if (skip[j].start >= start) {
                batch(start, skip[j].start - start);
                start = skip[j].end;
            }
            j++;
        }
        batch(start, end - start);
    }
}

bool frame(Game *g) {
    stats.streamMs = 0;
    stats.streamKiB = 0;
    stats.tris = stats.calls = stats.cells = stats.actors = 0;
    bool fitting = fittingRoom(g) || g->page == PLAYBILL;
    lensShift = fitting ? -188.f / 320 : 0;
    lensScale = g->opt.firstPerson && g->page == PLAY && !g->wild.progress && g->p.area != KITE_SEA ? .792f : 1;
    if (g->page == ROOT_RUN)
        lensScale = g->leaf.state == MAP_OF_MARCH ? .986f : .825f;
    if (g->page==PLAY && !g->opt.steady)
        lensScale += g->view.aim*(g->opt.firstPerson ? .218f : .143f);
    Game preview;
    if (g->page == SKATING) {
        preview = *g;
        skatePose(&preview);
        g = &preview;
    } else if (g->page == FERRY) {
        preview = *g;
        aboard(&preview);
        g = &preview;
    } else if (visiting(g)) {
        preview = *g;
        preview.p.area = HOME;
        g = &preview;
    } else if (g->page <= CREATE) {
        preview = *g;
        if (g->page == TITLE)
            preview.p = (Save){.z = -27, .hp = 100};
        preview.walk = preview.stride = 0;
        preview.moving = 0;
        preview.shield = 0;
        preview.fight = (Fight){.focus = -1};
        preview.attack = 0;
        preview.face = 0;
        preview.y = 0;
        preview.dodge = 0;
        preview.enemy[0].hp = 0;
        g = &preview;
    }
    int a = g->p.area, w = resolution[g->opt.res];
    if (outside(a) && loaded != a && !changeLandscape(a))
        return false;
    if (w != width)
        resize(w);
    nv = printCount = 0;
    scene(g);
    int opaque = finishContacts();
    BindFramebuffer(GL_FRAMEBUFFER, fbo);
    Viewport(0, 0, w, w * 3 / 4);
    Disable(GL_BLEND);
    Disable(GL_DEPTH_TEST);
    ClearColor(.09, .085, .16, 1);
    Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (fitting) {
        sprite(0, 0, 640, 480, 0, 0, 1, 1, 0xffffff, 255);
        flush(windowTex, 0);
    } else if (a == KITE_SEA && g->page != MOVES) {
        sprite(0,0,640,480,.395f+yaw/(2*PI),.206f+pitch*.706f,.21f,.806f,
               shade(0xffffff,.32f+day*.68f),255);
        flush(airtex,0);
    } else if (outside(a) || a == TRAINING || g->page == MOVES) {
        float halfSky = .105f / lensScale, top=.666f-.403f/lensScale + pitch*.60f;
        sprite(0, 0, 640, 480, .5f - halfSky + yaw / (2 * PI), top, 2*halfSky, .806f/lensScale,
               shade(0xffffff, .35f + day * .65f), 255);
        flush(skytex, 0);
        if (day < .6f) {
            Enable(GL_BLEND);
            for (int j = 0; j < 430; j++) {
                float u = fmodf(j * .61803399f + .5f - yaw / (2 * PI) + 1, 1) - .5f;
                float v = (j * 53 % 137) * .003f - top;
                if (fabsf(u) < halfSky && v > 0)
                    rect(320 + 3047 * u * lensScale, 595 * v * lensScale, j % 2 + 1, j % 2 + 1, 0xc6eafc,
                         (.6f - day) * 370);
            }
            flush(atlas, 1);
            Disable(GL_BLEND);
        }
    }
    float s = sinf(yaw), c = cosf(yaw);
    Enable(GL_DEPTH_TEST);
    if (!fitting && g->page != MOVES) {
        BindBuffer(GL_ARRAY_BUFFER, outside(a) ? land : inside);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
        bool visible[CHUNKS];
        if (outside(a)) {
            for (int i = 0; i < CHUNKS; i++) {
                Cell b = cells[i];
                float x = b.x - eye.x, z = b.z - eye.z, d = x * s + z * c;
                visible[i] = d >= -14 && d <= 88 && fabsf(x * c - z * s) <= d * .82f / lensScale + 22;
                stats.cells += visible[i];
            }
            cameraUniforms(soilP, a);
            BindTexture(GL_TEXTURE_2D, groundtex);
            submitCells(GROUND, visible, NULL, 0);
        }
        cameraUniforms(worldP, a);
        Span skip[16];
        int skips = 0;
        if (outside(a) && g->page > CREATE)
            for (int i = 0; i < spanCount && skips < COUNT(skip); i++) {
                Tree t = grove(a)->trees[spans[i].id];
                float x = t.x - eye.x, z = t.z - eye.z, d = x * s + z * c;
                if ((g->page == ROOT_RUN || (g->p.secondFire && g->y > .36f && !g->p.riding)) &&
                    d > -3 && d < 14 && eye.y - 5 < countryGround(a,t.x,t.z)+9*t.size &&
                    fabsf(x*c-z*s) < 3+2.5f*t.size)
                    skip[skips++] = spans[i];
                else if (t.kind != 4 && d > -2.6f && d < 4.6f + 1.86f * t.size &&
                    fabsf(x * c - z * s) < .42f + 2.28f * t.size)
                    skip[skips++] = spans[i];
            }
        if (outside(a)) {
            batch(cells[MONUMENTS].start, cells[MONUMENTS].count);
            submitCells(0, visible, skip, skips);
        } else {
            Cell b = cells[INDOORS + a - 1];
            batch(b.start, b.count);
            stats.cells++;
        }
    } else
        cameraUniforms(worldP, g->page == MOVES ? TRAINING : a);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    if (printCount) {
        cameraUniforms(facesP, a);
        BindTexture(GL_TEXTURE_2D, facesTex);
        EnableVertexAttribArray(2);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(PrintVertex), prints);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PrintVertex), &prints[0].r);
        VertexAttribPointer(2, 2, GL_UNSIGNED_SHORT, 1, sizeof(PrintVertex), &prints[0].u);
        batch(0, printCount);
        DisableVertexAttribArray(2);
        cameraUniforms(worldP, a);
    }
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), verts);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), &verts[0].r);
    batch(0, opaque);
    if (nv > opaque) {
        Enable(GL_BLEND);
        batch(opaque, nv - opaque);
        Disable(GL_BLEND);
    }
    if (g->opt.firstPerson && g->page == PLAY && a != KITE_SEA) {
        // One camera-local submission. The world color is retained even
        // when a wall is closer to the eye than the tip of a sword.
        nv = 0;
        firstArms(g);
        if (nv) {
            Clear(GL_DEPTH_BUFFER_BIT);
            Uniform4f(GetUniformLocation(worldP, "lens"), 0, 1, 1.007f, .56f);
            Uniform4f(GetUniformLocation(worldP, "cam"), 0, 0, 0, day);
            Uniform4f(GetUniformLocation(worldP, "rot"), 0, 1, 0, 1);
            batch(0, nv);
        }
    }
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    Viewport(0, 0, 640, 480);
    Disable(GL_DEPTH_TEST);
    sprite(0, 0, 640, 480, 0, 1, 1, -1, 0xffffff, 255);
    flush(view, 0);
    Enable(GL_BLEND);
    hud(g);
    flush(atlas, 1);
    if(g->page==FOX_REPLY){
        sprite(47,128,256,184,0,0,.5f,1,0xffffff,255);
        sprite(337,128,256,184,.5f,0,.5f,1,0xffffff,255);
        flush(letterTex,0);
    }
    return true;
}
void capture(const char *name) {
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s)
        return;
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
    unsigned char tmp[2560], *p = s->pixels;
    for (int i = 0; i < 240; i++) {
        unsigned char *a = p + i * 2560, *b = p + (479 - i) * 2560;
        memcpy(tmp, a, 2560);
        memcpy(a, b, 2560);
        memcpy(b, tmp, 2560);
    }
    if (SDL_SaveBMP(s, name))
        fprintf(stderr, "%s\n", SDL_GetError());
    SDL_FreeSurface(s);
}
void shutdownGL(void) {
    DeleteProgram(worldP);
    DeleteProgram(facesP);
    DeleteTextures(1, &facesTex);
    DeleteTextures(1, &windowTex);
    DeleteProgram(soilP);
    DeleteTextures(1, &groundtex);
    DeleteProgram(quadP);
    DeleteBuffers(1, &land);
    DeleteBuffers(1, &inside);
    loaded = -1;
    DeleteTextures(1, &atlas);
    DeleteTextures(1, &view);
    DeleteTextures(1, &letterTex);
    DeleteTextures(1, &skytex);
    DeleteTextures(1, &airtex);
    DeleteFramebuffers(1, &fbo);
    DeleteRenderbuffers(1, &depth);
}

void recordFrame(void) {
#ifndef TEKKO
    static unsigned char pixels[640 * 480 * 4];
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (fwrite(pixels, 1, sizeof pixels, stdout) != sizeof pixels)
        exit(3);
#else
    fprintf(stderr, "Record on desktop only.\n");
    exit(2);
#endif
}
