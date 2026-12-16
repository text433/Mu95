#pragma once
#include <GL/gl.h>
// Game viewports are in the game resolution: scaled to the real surface (platform/src/glu_compat.cpp).
#ifdef __cplusplus
extern "C" void MuGlViewport(GLint x, GLint y, GLsizei w, GLsizei h);
#else
void MuGlViewport(GLint x, GLint y, GLsizei w, GLsizei h);
#endif
#define glViewport MuGlViewport
#ifdef __EMSCRIPTEN__
// WebGL: internalformat must equal format, and there is no GL_CLAMP (platform/src/glu_compat.cpp).
#ifdef __cplusplus
extern "C" {
#endif
void MuGlTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* pixels);
void MuGlTexParameteri(GLenum target, GLenum pname, GLint param);
#ifdef __cplusplus
}
#endif
#define glTexImage2D MuGlTexImage2D
#define glTexParameteri MuGlTexParameteri
#endif
