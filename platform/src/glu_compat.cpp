// gluPerspective / gluOrtho2D (no GLU on Android) and the glViewport scaling of the game image.
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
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
