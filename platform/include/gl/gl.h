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
// Phone GPUs draw a vertex that is NaN/Inf as a stripe across the screen (desktop GPUs drop it):
// such a vertex is replaced by the last good one (platform/src/glu_compat.cpp).
#ifdef __cplusplus
extern "C" {
#endif
void MuGlVertex3f(GLfloat x, GLfloat y, GLfloat z);
void MuGlVertex3fv(const GLfloat* v);
void MuGlVertex2f(GLfloat x, GLfloat y);
#ifdef __cplusplus
}
#endif
#define glVertex3f MuGlVertex3f
#define glVertex3fv MuGlVertex3fv
#define glVertex2f MuGlVertex2f
#define glTexParameteri MuGlTexParameteri
#endif
