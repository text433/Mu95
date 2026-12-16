// gluPerspective / gluOrtho2D (no GLU on Android) and the glViewport scaling of the game image.
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <SDL.h>
#include "mu_platform.h"

extern "C" void gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar)
{
    GLdouble ymax = zNear * tan(fovy * M_PI / 360.0);
    GLdouble xmax = ymax * aspect;
    glFrustum(-xmax, xmax, -ymax, ymax, zNear, zFar);
}

extern "C" void gluOrtho2D(GLdouble left, GLdouble right, GLdouble bottom, GLdouble top)
{
    glOrtho(left, right, bottom, top, -1.0, 1.0);
}

// The game passes viewports in its own resolution (e.g. 0,0,800,600). They are mapped onto the part
// of the real surface where the game image is shown (scaled, centered).
extern "C" void MuGlViewport(GLint x, GLint y, GLsizei w, GLsizei h)
{
    int vx, vy, vw, vh, lw, lh;
    MuPlatformGetViewportRect(&vx, &vy, &vw, &vh);
    MuPlatformGetLogicalSize(&lw, &lh);
    double sx = (double)vw / lw, sy = (double)vh / lh;
    glViewport((GLint)(vx + x * sx), (GLint)(vy + y * sy), (GLsizei)(w * sx + 0.5), (GLsizei)(h * sy + 0.5));
}

#ifdef __EMSCRIPTEN__
#undef glVertex3f
#undef glVertex3fv
#undef glVertex2f
static GLfloat g_lastVertex[3];
static inline bool Finite3(GLfloat x, GLfloat y, GLfloat z)
{
    return isfinite(x) && isfinite(y) && isfinite(z) && fabsf(x) < 1e7f && fabsf(y) < 1e7f && fabsf(z) < 1e7f;
}
extern "C" void MuGlVertex3f(GLfloat x, GLfloat y, GLfloat z)
{
    if (!Finite3(x, y, z)) {
        static int logged = 0;
        if (logged < 3) { logged++; SDL_Log("MU web: bad vertex (%g, %g, %g) replaced", x, y, z); }
        x = g_lastVertex[0]; y = g_lastVertex[1]; z = g_lastVertex[2]; }
    else { g_lastVertex[0] = x; g_lastVertex[1] = y; g_lastVertex[2] = z; }
    glVertex3f(x, y, z);
}
extern "C" void MuGlVertex3fv(const GLfloat* v) { MuGlVertex3f(v[0], v[1], v[2]); }
extern "C" void MuGlVertex2f(GLfloat x, GLfloat y) { MuGlVertex3f(x, y, 0.0f); }
#undef glTexImage2D
#undef glTexParameteri
extern "C" void MuGlTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* pixels)
{
    (void)internalformat;
    glTexImage2D(target, level, (GLint)format, width, height, border, format, type, pixels);
}
extern "C" void MuGlTexParameteri(GLenum target, GLenum pname, GLint param)
{
    if ((pname == GL_TEXTURE_WRAP_S || pname == GL_TEXTURE_WRAP_T) && (param == 0x2900 /*GL_CLAMP*/ || param == 0x812D /*CLAMP_TO_BORDER*/))
        param = 0x812F; // GL_CLAMP_TO_EDGE
    glTexParameteri(target, pname, param);
}
#endif
