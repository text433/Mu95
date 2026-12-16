#pragma once
#include <GL/gl.h>
#ifdef __cplusplus
extern "C" {
#endif
void gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar);
void gluOrtho2D(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top);
#ifdef __cplusplus
}
#endif
