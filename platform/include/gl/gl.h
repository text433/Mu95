#pragma once
#include <GL/gl.h>
// Game viewports are in the game resolution: scaled to the real surface (platform/src/glu_compat.cpp).
#ifdef __cplusplus
extern "C" void MuGlViewport(GLint x, GLint y, GLsizei w, GLsizei h);
#else
void MuGlViewport(GLint x, GLint y, GLsizei w, GLsizei h);
#endif
#define glViewport MuGlViewport
