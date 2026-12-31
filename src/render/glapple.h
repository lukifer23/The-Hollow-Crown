#pragma once
// Apple render header: no SDL and no OpenGL ES framework. The engine's fixed
// GLES2 subset is implemented by ios/Rendering/DFMetalGL.m on Metal. Types and
// constants keep the same numeric values as GLES2 so saved/render code does
// not need a different vocabulary.
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#ifndef CROWN_UINT64_DEFINED
#define CROWN_UINT64_DEFINED
typedef uint64_t Uint64;
#endif
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLuint;
typedef unsigned char GLubyte;
typedef char GLchar;
typedef float GLfloat;
typedef unsigned short GLushort;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0
#define GL_TRIANGLES 0x0004
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_STENCIL_BUFFER_BIT 0x0400
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_ONE 1
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_FRONT 0x0404
#define GL_BACK 0x0405
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_MAX_TEXTURE_SIZE 0x0D33
#define GL_ALPHA_BITS 0x0D55
#define GL_TEXTURE_2D 0x0DE1
#define GL_FLOAT 0x1406
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_SHORT 0x1403
#define GL_ALPHA 0x1906
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_LUMINANCE 0x1909
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_LINEAR 0x2601
#define GL_NEAREST 0x2600
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_LESS 0x0201
#define GL_LEQUAL 0x0203
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_REPEAT 0x2901
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_UNSIGNED_SHORT_5_6_5 0x8363
#define GL_DEPTH_COMPONENT16 0x81A5
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_FRAMEBUFFER 0x8D40
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_MEDIUM_FLOAT 0x8DF1
#define GL_LOW_FLOAT 0x8DF0
#define GL_HIGH_FLOAT 0x8DF2

// The names match the engine's existing API() list (without the gl prefix);
// gpu.c binds pointer variables to these functions at renderer start.
#ifdef __cplusplus
extern "C" {
#endif
GLuint glCreateShader(GLenum kind);
void glShaderSource(GLuint shader, GLsizei count, const GLchar *const *src, const GLint *len);
void glCompileShader(GLuint shader);
void glGetShaderiv(GLuint shader, GLenum pname, GLint *out);
void glGetShaderInfoLog(GLuint shader, GLsizei size, GLsizei *written, GLchar *out);
GLuint glCreateProgram(void);
void glAttachShader(GLuint program, GLuint shader);
void glBindAttribLocation(GLuint program, GLuint index, const GLchar *name);
void glLinkProgram(GLuint program);
void glGetProgramiv(GLuint program, GLenum pname, GLint *out);
void glDeleteShader(GLuint shader);
void glUseProgram(GLuint program);
GLint glGetUniformLocation(GLuint program, const GLchar *name);
void glUniform1f(GLint loc, GLfloat v);
void glUniform4f(GLint loc, GLfloat a, GLfloat b, GLfloat c, GLfloat d);
const GLubyte *glGetString(GLenum name);
void glGetIntegerv(GLenum name, GLint *out);
void glGetShaderPrecisionFormat(GLenum kind, GLenum precision, GLint *range, GLint *bits);
GLenum glGetError(void);
void glGenBuffers(GLsizei n, GLuint *ids);
void glBindBuffer(GLenum target, GLuint id);
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void *data);
void glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
void glUniform1i(GLint loc, GLint v);
void glActiveTexture(GLenum texture);
void glPixelStorei(GLenum pname, GLint value);
void glGenTextures(GLsizei n, GLuint *ids);
void glBindTexture(GLenum target, GLuint id);
void glTexSubImage2D(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h,
                     GLenum format, GLenum type, const void *data);
void glTexImage2D(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                  GLint border, GLenum format, GLenum type, const void *data);
void glTexParameteri(GLenum target, GLenum pname, GLint value);
void glGenFramebuffers(GLsizei n, GLuint *ids);
void glBindFramebuffer(GLenum target, GLuint id);
void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
void glGenRenderbuffers(GLsizei n, GLuint *ids);
void glBindRenderbuffer(GLenum target, GLuint id);
void glRenderbufferStorage(GLenum target, GLenum fmt, GLsizei w, GLsizei h);
void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum rbTarget, GLuint rb);
GLenum glCheckFramebufferStatus(GLenum target);
void glDepthFunc(GLenum fn);
void glDepthMask(GLboolean write);
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glClear(GLbitfield bits);
void glEnable(GLenum cap);
void glDisable(GLenum cap);
void glEnableVertexAttribArray(GLuint index);
void glDisableVertexAttribArray(GLuint index);
void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized,
                           GLsizei stride, const void *pointer);
void glDrawArrays(GLenum mode, GLint first, GLsizei count);
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices);
void glBlendFuncSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcA, GLenum dstA);
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *data);
void glDeleteProgram(GLuint id);
void glDeleteBuffers(GLsizei n, const GLuint *ids);
void glDeleteTextures(GLsizei n, const GLuint *ids);
void glDeleteFramebuffers(GLsizei n, const GLuint *ids);
void glDeleteRenderbuffers(GLsizei n, const GLuint *ids);
void glDiscardFramebufferEXT(GLenum target, GLsizei n, const GLenum *attachments);
void glFinish(void);
void glFlush(void);
#ifdef __cplusplus
}
#endif

static inline double dfMonotonicSeconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
static inline uint64_t dfMonotonicTicks(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}
#ifndef SDL_GetPerformanceCounter
#define SDL_GetPerformanceCounter() dfMonotonicTicks()
#endif
#ifndef SDL_GetPerformanceFrequency
#define SDL_GetPerformanceFrequency() 1000000000ull
#endif
#ifndef SDL_Log
#define SDL_Log(...) fprintf(stderr, __VA_ARGS__)
#endif
