#pragma once
#include "render.h"
#include "visibility.h"
#if defined(__APPLE__)
#include "glapple.h"
#else
#include <SDL.h>
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#include <SDL_opengles2.h>
#endif
#include <stddef.h>
#include <stdlib.h>
#if defined(__APPLE__)
#define GL_SHADER_API(F)
#else
#define GL_SHADER_API(F)                                                                                     \
    F(ColorMask)                                                                                   \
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
    F(Uniform1i)                                                                                   \
    F(GetShaderPrecisionFormat)                                                                    \
    F(BlendFuncSeparate)
#endif
#define API(F) \
    GL_SHADER_API(F) \
    F(UseProgram)                                                                                  \
    F(GetUniformLocation)                                                                          \
    F(Uniform1f)                                                                                   \
    F(Uniform4f)                                                                                   \
    F(GetString)                                                                                   \
    F(GetIntegerv)                                                                                 \
    F(GetError)                                                                                    \
    F(GenBuffers)                                                                                  \
    F(BindBuffer)                                                                                  \
    F(BufferSubData)                                                                               \
    F(BufferData)                                                                                  \
    F(ActiveTexture)                                                                               \
    F(PixelStorei)                                                                                 \
    F(GenTextures)                                                                                 \
    F(BindTexture)                                                                                 \
    F(TexSubImage2D)                                                                               \
    F(TexImage2D)                                                                                  \
    F(TexParameteri)                                                                               \
    F(GenFramebuffers)                                                                             \
    F(BindFramebuffer)                                                                             \
    F(FramebufferTexture2D)                                                                        \
    F(GenRenderbuffers)                                                                            \
    F(BindRenderbuffer)                                                                            \
    F(RenderbufferStorage)                                                                         \
    F(FramebufferRenderbuffer)                                                                     \
    F(CheckFramebufferStatus)                                                                      \
    F(DepthFunc)                                                                                   \
    F(DepthMask)                                                                                   \
    F(Viewport)                                                                                    \
    F(ClearColor)                                                                                  \
    F(Clear)                                                                                       \
    F(Enable)                                                                                      \
    F(Disable)                                                                                     \
    F(EnableVertexAttribArray)                                                                     \
    F(DisableVertexAttribArray)                                                                    \
    F(VertexAttribPointer)                                                                         \
    F(DrawArrays)                                                                                  \
    F(DrawElements)                                                                                \
    F(ReadPixels)                                                                                  \
    F(DeleteProgram)                                                                               \
    F(DeleteBuffers)                                                                               \
    F(DeleteTextures)                                                                              \
    F(DeleteFramebuffers)                                                                          \
    F(DeleteRenderbuffers)

#define DECLARE_GL(name) extern __typeof__(&gl##name) name;
API(DECLARE_GL)
#undef DECLARE_GL

// All graphics calls belong to the SDL thread.
void cameraUniforms(GLuint id, int area);
#if !defined(__APPLE__)
void throughHaze(bool haze);
bool beforeHaze(const Bounds *b);
#endif
void batch(int start, int count);
// As batch, for a range of the bound landscape. The village shares corners.
void landBatch(GLuint buffer, int start, int count);
void drawStills(const Frustum *f); // Every one of them without a lens
bool firstScenery(const Game *start);
bool firstRooms(int landscapes);
bool prepareRoom(int area);
void submitRoom(GLuint world, int area, const Frustum *f);
void freeRooms(void);
bool prepareScenery(const Game *g);
bool warmDoors(const Game *g);
bool warmDestination(const Game *g);
bool primeSurfaces(GLuint soil);
void beginCutaway(const Game *g);
bool trimTree(GLuint buffer, int start, int end, Tree tree, float depth, float side);
void finishCutaway(GLuint leaves, GLuint world, int area);
void staticGeometry(const Game *g, int area, GLuint soil, GLuint world, const Frustum *f);
// The one house in the village that changes.
bool cottageGeometry(const Save *p, GLuint world, const Frustum *f);
void freeScenery(void);
int groundTexture(GLuint tex, const unsigned char *data, int width, bool grey);
// Replace whole rows of an existing RGB565 chain. The caller owns readiness.
int paintRows(GLuint tex, const unsigned char *data, int width, int offset, int budget);
bool initCountry(void);
bool prepareCountry(const Game *g);
void resetCountryDistance(void);
void selectCountryPages(const Frustum *f);
void drawCountry(GLuint meadow, GLuint world, const Frustum *f);
void freeCountry(void);
bool nearVillage(int i, int j);
static inline double elapsedMs(Uint64 start) {
    return 1000.0 * (SDL_GetPerformanceCounter() - start) / SDL_GetPerformanceFrequency();
}
#if defined(__APPLE__)
// Apple builds bind these through ios/Rendering/DFMetalGL.mm at renderer().
#endif
