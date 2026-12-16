// ZzzOpenglUtil.cpp - OpenGL state cache and 2D drawing. Module around 0x0050C040-
// 0x0050D4B0 of the 0.97d binary (OpenTextData, 0x0050BEE0, is still ZzzOpenData's: the boundary between
// the two lies between 0x0050BF5E and 0x0050C040; SaveScreen, 0x0050C040, is ZzzOpenglUtil's in 5.2,
// with GrabFirst/GrabFileName/GrabScreen, right before GetOpenGLMatrix).
//
// Ported in this file:
//   0x0050C040  SaveScreen
//   0x0050C0D0  GetOpenGLMatrix
//   0x0050C120  gluPerspective2
//   0x0050C1F0  CreateScreenVector      (5.2; CreateScreenVectorEx in the 97d table)
//   0x0050C2F0  ProjectWorldToScreen    (Ghidra and OFFSETS-MAIN; Projection in 5.2)
//   0x0050C380  BindTexture
//   0x0050C3D0  EnableDepthTest
//   0x0050C3F0  DisableDepthTest
//   0x0050C410  EnableDepthMask
//   0x0050C430  DisableDepthMask
//   0x0050C450  EnableCullFace
//   0x0050C470  DisableCullFace
//   0x0050C490  DisableTexture
//   0x0050C500  DisableAlphaBlend
//   0x0050C580  EnableAlphaTest
//   0x0050C610  EnableAlphaBlend
//   0x0050C690  EnableAlphaBlendMinus
//   0x0050C710  EnableAlphaBlend2       (5.2 name; FUN_ in Ghidra until the UIp1 batch)
//   0x0050C790  EnableLightMap (EnableLightMapEx in the 97d table)
//   0x0050C810  SetViewport (glViewport2 in 5.2)
//   0x0050C850  ConvertX
//   0x0050C880  ConvertY
//   0x0050C8B0  SetCameraViewMatrix (BeginOpengl in 5.2)
//   0x0050CAC0  EndOpengl
//   0x0050CAF0  TEXCOORD                (inline in 5.2; own function in the binary)
//   0x0050CB10  RenderPlane3D           (5.2 name; renamed in Ghidra) - GL_QUADS, glTexCoord2f
//               0x0054D31C / glVertex3fv 0x0054D300 / glBegin 0x0054D324 / glEnd 0x0054D328,
//               VectorTransform 0x004F5700; stride 0xC = sizeof(vec3_t)
//   0x0050CBF0  BeginSprite            (CheckSprites in the 97d table)
//   0x0050CC00  EndSprite (also BMD::EndRender: bodies merged by the linker)
//   0x0050CC10  RenderSprite(int Texture, ...) - 0.5f (0x0054D504), 0.f (0x0054D580), GL_QUADS
//   0x0050CEC0  RenderSpriteUV          (5.2 name; renamed in Ghidra) - GL_QUADS, glColor4f 0x0054D2FC,
//               glTexCoord2f, glVertex3fv, VectorTransform 0x004F5700, 0.5f (0x0054D504)
//   0x0050CFD0  RenderNumber            (Ghidra and 5.2) - texture 1 (RenderSpriteUV 0x0050CEC0),
//               45 x 20 / UV 1.0, 0.125, 0.53125 (the "miss" sprite, Num == -1), 5.0 (0x0054D6C8),
//               0.125 (0x0054DB0C), 0.5 (0x0054D504), 0.0625 (0x0054D6D4); _itoa base 10
//   0x0050D200  RenderNumber2D          (Ghidra and 5.2) - texture 1 (digits, 16 per row: uWidth
//               0.0625, vHeight 0.5), 0.5f (0x0054D504), 0.7f (0x0054D918, step between digits),
//               0.0625f (0x0054D6D4); _itoa base 10 (crt_itoa 0x0054835E, toolchain CRT)
//   0x0050D2D0  ResetViewportAndProjection (BeginBitmap in 5.2)
//   0x0050D3C0  EndBitmap
//   0x0050D3D0  RenderBar (RenderColor in 5.2)
//   0x0050D4B0  RenderBitmap
//   0x0050D5F0  RenderBitmapRotate (FUN_ in Ghidra; PrintAnimatedImage in the 97d table) - ConvertX / ConvertY,
//               BindTexture, WindowHeight 0x0055C4F0, -0.5f (0x0054DA04) / 0.5f (0x0054D504),
//               AngleMatrix 0x004F5340, VectorRotate 0x004F5640, GL_TRIANGLE_FAN
//   0x0050D7D0  RenderBitmapUV (Ghidra name) - texture with u / v, like RenderBitmap but with the v of the
//               left / right vertices shifted by vHeight * 0.25f (0x0054D8C8); ConvertX /
//               ConvertY, BindTexture, WindowHeight 0x0055C4F0, GL_TRIANGLE_FAN
//   0x0050D900  absf (5.2 and port 0.97k name; FUN_ in Ghidra before the Abs1 batch)
//   0x0050D920  minf                    (function in 5.2; the binary calls it out of line)
//   0x0050D940  maxf
//   0x0050D960  InsideTest (5.2 name; renamed in Ghidra)
//   0x0050DC40  InitCollisionDetectLineToFace (5.2 name; renamed in Ghidra) - DAT_088A3440
//               (Distance in 5.2, name not confirmed) = 9999999.0f (0x4B18967F)
//   0x0050DC50  CollisionDetectLineToFace (5.2 name) - reads / writes DAT_088A3440, writes
//               DAT_088A3450 (CollisionPosition in 5.2); 0.0f (0x0054D580), -0.5f (0x0054DA04), 0.5f
//               (0x0054D504) = normal limits to choose the InsideTest plane (flag 1/2/4)
//
// InsideTest: switch jump table at 0x0050DC00 / indices at 0x0050DC1C (flag - 1, up to 0x1F);
// flag 1/2/4 = planes YZ/ZX/XY, << 3 (8/16/32) with type > 0 (opposite direction); 0.0f (0x0054D580).
//   0x0050E000  ProjectLineBox          (Obb2 batch; FUN_ in Ghidra before)
//   0x0050E170  CollisionDetectLineToOBB
//
// Globals (state cache): CachTexture 0x0055C4F4, AlphaBlendType 0x088A344C, CullFaceEnable
// 0x088A343C, AlphaTestEnable 0x088A343D, DepthTestEnable 0x088A343E, TextureEnable 0x088A3445,
// DepthMaskEnable 0x088A3608, FogEnable 0x088A360A (read only). All in .bss (start at 0). Also reads: Bitmaps
// 0x088A6FC0 (TextureNumber at +0x2C), WindowWidth/WindowHeight 0x0055C4EC/F0, CameraViewNear/
// CameraViewFar/CameraFOV 0x0055C4CC/D0/D4. SetCameraViewMatrix: CameraAngle 0x088A35D8,
// CameraPosition 0x088A35F4, CameraTopViewEnable 0x088A3609, FogDensity 0x0055C4D8, FogColor
// 0x0055C4DC, CameraMatrix 0x088A3460. SetViewport writes and gluPerspective2 reads: OpenglWindowX/Y
// 0x088A35E8/EC, OpenglWindowWidth/Height 0x088A35A0/0x088A35D0. gluPerspective2 writes:
// ScreenCenterX/Y 0x088A35BC/C0, ScreenCenterYFlip 0x088A35B4, PerspectiveX/Y 0x088A35C4/C8.
//
// CreateScreenVector: MousePosition 0x088A35A4 (writes), CameraMatrix, ScreenCenterX/Y,
// PerspectiveX/Y, CameraViewFar, WindowWidth/Height. Divisions by 640 and 480 UNSIGNED (MUL by the
// magic numbers 0xCCCCCCCD / 0x88888889 + SHR 9 / 8). ProjectWorldToScreen: the same, with SIGNED IDIV.
//
// Constants: AlphaBlendType 1/2/3/4 = the four blend functions (see globals.h); negated index in
// BindTexture = raw OpenGL name (without going through Bitmaps). WindowWidth/WindowHeight are
// converted UNSIGNED (FILD qword with the high part zeroed): unsigned in the original source.
// ConvertX/ConvertY: 1/640 = 0x3ACCCCCD (0x0054D820) and 1/480 = 0x3B088889 (0x0054D81C), float.
// SetCameraViewMatrix: 1.4f = 0x3FB33333 (0x0054DD2C, far plane); 0.25f = 0x3E800000 (glAlphaFunc
// reference, immediate). gluPerspective2: 0x3C0EFA33 (0x0054DCB8) = 0.5f * 3.141592f / 180.f,
// the half aperture in radians per degree (VC6 merged the three constants of 5.2 into a single FMUL).
//
// ProjectLineBox/CollisionDetectLineToOBB: arguments only (OBB_t by value, 0x30 bytes), no
// global; 0.0f from 0x0054D580. TEST AH,0x41 = C0|C3 (less, equal or NaN) in minf/maxf/ProjectLineBox.
//
// Names: 5.2's ZzzOpenglUtil.cpp and Ghidra. Body: 0.97d binary.

#include "stdafx.h"


// @ 0x0050C040 - saves the whole screen (RGB, WindowWidth x WindowHeight) to GrabFileName as a JPEG
// of quality 100 and advances GrabScreen (0..9999).
//
// The return of new is not checked, and the buffer is released with delete without the
// SAFE_DELETE_ARRAY test of 5.2. glReadPixels fills the whole buffer: nothing depends on the heap.
// GrabScreen: (GrabScreen + 1) % 10000 signed (CDQ / IDIV); the quotient stays in EAX at the RET, but
// the function is void and MainScene does not read it.
void SaveScreen(void)
{
    GrabFirst = true;

#ifdef CUSTOM_FIX_SETTINGS_RANGE
    // CUSTOM (CUSTOM_FIX_SETTINGS_RANGE): the size WindowWidth * WindowHeight * 3 is only computed for a sane
    // resolution (it overflows int with huge values and new allocates less than glReadPixels writes). Audit C14.
    // SECURITY FIX (2026-12-03).
    if (WindowWidth <= 0 || WindowHeight <= 0 || WindowWidth > 7680 || WindowHeight > 4320)
    {
        return;
    }
#endif
    unsigned char* Buffer = new unsigned char[WindowWidth * WindowHeight * 3];
    glReadPixels(0, 0, WindowWidth, WindowHeight, GL_RGB, GL_UNSIGNED_BYTE, Buffer);
    WriteJpeg(GrabFileName, WindowWidth, WindowHeight, Buffer, 100);

    delete [] Buffer;

    GrabScreen++;
    GrabScreen %= 10000;
}

// @ 0x0050C0D0 - reads the current modelview and stores it transposed in Matrix: 3 rows of 4 (the fourth
// row of the OpenGL matrix, 3/7/11/15, is left out). The original copies dword by dword (MOV), without
// going through the FPU.
void GetOpenGLMatrix(float Matrix[3][4])
{
    float OpenGLMatrix[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, OpenGLMatrix);

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            Matrix[i][j] = OpenGLMatrix[j * 4 + i];
        }
    }
}

// @ 0x0050C120 - perspective projection and, for whoever projects from screen to world and back, the
// viewport center and the PerspectiveX/Y scales.
//
// x87: the tangent (FPTAN over Fov * 0x3C0EFA33, with extended Fov) is never stored - it stays on the
// FPU stack until the end and serves both scales; double holds the register (and it is tan of double,
// not tanf, as CLAUDE.md dictates). Fov * k is exact in double (product of two floats). The two
// quotients, AspectY and the products also stay on the FPU; only PerspectiveX/Y are stored as
// float. AspectY: WindowHeight UNSIGNED (FILD qword with the high part zeroed) / OpenglWindowHeight
// signed (FIDIV dword). The halves are signed integer division (CDQ / SUB / SAR 1).
//
// ORIGINAL BEHAVIOR, preserved: ScreenCenterYFlip = WindowWidth - ScreenCenterY (WIDTH,
// `MOV ECX,[0x0055C4EC]` at 0x0050C19B), not the height. The 5.2 source has the same error.
void gluPerspective2(float Fov, float Aspect, float ZNear, float ZFar)
{
    gluPerspective(Fov, Aspect, ZNear, ZFar);

    double Tan = tan((double)Fov * (double)(0.5f * 3.141592f / 180.f));

    ScreenCenterX = OpenglWindowX + OpenglWindowWidth / 2;
    ScreenCenterY = OpenglWindowY + OpenglWindowHeight / 2;
    ScreenCenterYFlip = WindowWidth - ScreenCenterY;

    PerspectiveX = (float)(Tan / (double)(OpenglWindowWidth / 2) * (double)Aspect);

    double AspectY = (double)(unsigned int)WindowHeight / (double)OpenglWindowHeight;
    PerspectiveY = (float)(AspectY * (Tan / (double)(OpenglWindowHeight / 2)));
}

// @ 0x0050C1F0 - the point (sx, sy) of the 640x480 virtual screen becomes a point in the world, the camera's
// CameraViewFar, in Target; as a bonus it stores the camera's world position in MousePosition.
//
// The division by 640 / 480 is UNSIGNED: the product is IMUL (low 32 bits), but the quotient comes from MUL
// by the magic number + SHR (0x0050C203 / 0x0050C238). With negative sx / sy it differs from signed division.
// Only then is the center subtracted, as int (SUB EDX,EAX). The original stores both adjustments in the slot
// of the sx argument (no effect outside: argument by value); here they stay in sx itself.
//
// x87: (FILD sx) * PerspectiveX * CameraViewFar stays on the stack until the FSTP float of p1[0] - double,
// rounded once at the store. p1[1] likewise, with FCHS before the FSTP.
void CreateScreenVector(int sx, int sy, vec3_t Target)
{
    vec3_t p1;
    vec3_t p2;

    sx = (int)((unsigned int)(WindowWidth * sx) / 640) - ScreenCenterX;
    p1[0] = (float)((double)sx * PerspectiveX * CameraViewFar);
    sx = (int)((unsigned int)(WindowHeight * sy) / 480) - ScreenCenterY;
    p1[1] = (float)-((double)sx * PerspectiveY * CameraViewFar);
    p1[2] = -CameraViewFar;
    p2[0] = -CameraMatrix[0][3];
    p2[1] = -CameraMatrix[1][3];
    p2[2] = -CameraMatrix[2][3];
    VectorIRotate(p2, CameraMatrix, MousePosition);
    VectorIRotate(p1, CameraMatrix, p2);
    Target[0] = MousePosition[0] + p2[0];
    Target[1] = MousePosition[1] + p2[1];
    Target[2] = MousePosition[2] + p2[2];
}

// @ 0x0050C2F0 - projects the world position onto the 640x480 virtual screen (*x, *y). A point behind the
// camera is not checked, and Out[2] == 0 goes to __ftol as inf / NaN (0x80000000): as in the original.
//
// x87: Out[0] / PerspectiveX / Out[2] - the two divisions in order, straight to __ftol without going through
// float: double. *x is stored before the second __ftol, and the rescales (SIGNED IDIV) reread *x and
// *y through the pointers: with x == y the result is the original's.
void ProjectWorldToScreen(vec3_t Position, int* x, int* y)
{
    vec3_t Out;

    VectorTransform(Position, CameraMatrix, Out);
    *x = ScreenCenterX - (int)((double)Out[0] / PerspectiveX / Out[2]);
    *y = (int)((double)Out[1] / PerspectiveY / Out[2]) + ScreenCenterY;
    *x = (*x * 640) / WindowWidth;
    *y = (*y * 480) / WindowHeight;
}

// @ 0x0050C380 - binds the texture of the index. Negative index = OpenGL name directly (-tex).
void BindTexture(int tex)
{
    if (CachTexture != tex)
    {
        CachTexture = tex;
        if (tex >= 0)
        {
            glBindTexture(GL_TEXTURE_2D, Bitmaps[tex].TextureNumber);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, (GLuint)-tex);
        }
    }
}

// @ 0x0050C3D0 - enables the depth test (only if the cache says it is off).
void EnableDepthTest(void)
{
    if (!DepthTestEnable)
    {
        DepthTestEnable = true;
        glEnable(GL_DEPTH_TEST);
    }
}

// @ 0x0050C3F0 - disables the depth test (only if the cache says it is on).
void DisableDepthTest(void)
{
    if (DepthTestEnable)
    {
        DepthTestEnable = false;
        glDisable(GL_DEPTH_TEST);
    }
}

// @ 0x0050C410 - enables writing to the depth buffer.
void EnableDepthMask(void)
{
    if (!DepthMaskEnable)
    {
        DepthMaskEnable = true;
        glDepthMask(GL_TRUE);
    }
}

// @ 0x0050C430 - disables writing to the depth buffer.
void DisableDepthMask(void)
{
    if (DepthMaskEnable)
    {
        DepthMaskEnable = false;
        glDepthMask(GL_FALSE);
    }
}

// @ 0x0050C450 - enables back-face culling.
void EnableCullFace(void)
{
    if (!CullFaceEnable)
    {
        CullFaceEnable = true;
        glEnable(GL_CULL_FACE);
    }
}

// @ 0x0050C470 - disables back-face culling.
void DisableCullFace(void)
{
    if (CullFaceEnable)
    {
        CullFaceEnable = false;
        glDisable(GL_CULL_FACE);
    }
}

// @ 0x0050C490 - untextured drawing: enables the depth mask, sets the alpha test as requested and disables
// GL_TEXTURE_2D. Does not touch blending or fog.
void DisableTexture(bool AlphaTest)
{
    EnableDepthMask();

    // CMP CL,1 (0x0050C4A2): only the value 1 counts as true.
    if (AlphaTest == true)
    {
        if (!AlphaTestEnable)
        {
            AlphaTestEnable = true;
            glEnable(GL_ALPHA_TEST);
        }
    }
    else
    {
        if (AlphaTestEnable)
        {
            AlphaTestEnable = false;
            glDisable(GL_ALPHA_TEST);
        }
    }

    if (TextureEnable)
    {
        TextureEnable = false;
        glDisable(GL_TEXTURE_2D);
    }
}

// @ 0x0050C500 - back to the opaque state: no blending and no alpha test, with cull face, depth
// mask and texture.
void DisableAlphaBlend(void)
{
    if (AlphaBlendType != 0)
    {
        AlphaBlendType = 0;
        glDisable(GL_BLEND);
    }
    EnableCullFace();
    EnableDepthMask();
    if (AlphaTestEnable)
    {
        AlphaTestEnable = false;
        glDisable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glEnable(GL_FOG);
    }
}

// @ 0x0050C580 - common transparency (SRC_ALPHA, ONE_MINUS_SRC_ALPHA) with alpha test, no cull
// face. A false DepthMask leaves the depth mask as it was (does not disable it).
void EnableAlphaTest(bool DepthMask)
{
    if (AlphaBlendType != 2)
    {
        AlphaBlendType = 2;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    DisableCullFace();
    if (DepthMask)
    {
        EnableDepthMask();
    }
    if (!AlphaTestEnable)
    {
        AlphaTestEnable = true;
        glEnable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glEnable(GL_FOG);
    }
}

// @ 0x0050C610 - additive blending (ONE, ONE), no cull face, no depth mask and no alpha test.
// The only one of the four that DISABLES fog (glDisable(GL_FOG) with FogEnable on, 0x0050C689).
void EnableAlphaBlend(void)
{
    if (AlphaBlendType != 3)
    {
        AlphaBlendType = 3;
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
    }
    DisableCullFace();
    DisableDepthMask();
    if (AlphaTestEnable)
    {
        AlphaTestEnable = false;
        glDisable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glDisable(GL_FOG);
    }
}

// @ 0x0050C690 - subtractive blending (ZERO, ONE_MINUS_SRC_COLOR), no cull face, no depth mask
// and no alpha test. Fog is re-enabled (glEnable), unlike EnableAlphaBlend.
void EnableAlphaBlendMinus(void)
{
    if (AlphaBlendType != 4)
    {
        AlphaBlendType = 4;
        glEnable(GL_BLEND);
        glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
    }
    DisableCullFace();
    DisableDepthMask();
    if (AlphaTestEnable)
    {
        AlphaTestEnable = false;
        glDisable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glEnable(GL_FOG);
    }
}

// @ 0x0050C710 - type 5 blending: glBlendFunc(GL_ONE_MINUS_SRC_COLOR, GL_ONE) (PUSH 1 / PUSH 0x301:
// the last pushed is the first argument, so sfactor = 0x301 and dfactor = 1), no cull face,
// no depth mask and no alpha test. Fog is re-enabled (glEnable), as in EnableAlphaBlendMinus.
void EnableAlphaBlend2(void)
{
    if (AlphaBlendType != 5)
    {
        AlphaBlendType = 5;
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE_MINUS_SRC_COLOR, GL_ONE);
    }
    DisableCullFace();
    DisableDepthMask();
    if (AlphaTestEnable)
    {
        AlphaTestEnable = false;
        glDisable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glEnable(GL_FOG);
    }
}

// @ 0x0050C790 - multiplicative light map blending (ZERO, SRC_COLOR): destination x source color.
// Unlike the other Enable* functions, it TURNS ON cull face and depth mask; turns off alpha test, turns on
// the texture and re-enables fog if FogEnable (without touching the cache).
void EnableLightMap(void)
{
    if (AlphaBlendType != 1)
    {
        AlphaBlendType = 1;
        glEnable(GL_BLEND);
        glBlendFunc(GL_ZERO, GL_SRC_COLOR);
    }
    EnableCullFace();
    EnableDepthMask();
    if (AlphaTestEnable)
    {
        AlphaTestEnable = false;
        glDisable(GL_ALPHA_TEST);
    }
    if (!TextureEnable)
    {
        TextureEnable = true;
        glEnable(GL_TEXTURE_2D);
    }
    if (FogEnable)
    {
        glEnable(GL_FOG);
    }
}

// @ 0x0050C810 - viewport in window pixels, with y from top to bottom (OpenGL's is bottom to
// top: WindowHeight - y - Height). Stores the area in OpenglWindowX/Y/Width/Height.
void SetViewport(int x, int y, int Width, int Height)
{
    OpenglWindowWidth = Width;
    OpenglWindowX = x;
    OpenglWindowY = y;
    OpenglWindowHeight = Height;

    glViewport(x, WindowHeight - y - Height, Width, Height);
}

// @ 0x0050C850 - x from the 640 virtual screen to window pixels.
//
// Returns double: the original leaves the product in ST0 (FILD, FMUL, FMUL, RET), with no FSTP float
// rounding it. With a float return VS2022 would round inside the function. The ported callers
// (RenderBar, RenderBitmap) store the result with FSTP float ptr right after the CALL, which
// assignment to a float reproduces. Original order: (WindowWidth * x) * (1/640).
double ConvertX(float x)
{
    return (double)(unsigned int)WindowWidth * x * (1.f / 640.f);
}

// @ 0x0050C880 - y from the 480 virtual screen to window pixels. Same criterion as ConvertX.
double ConvertY(float y)
{
    return (double)(unsigned int)WindowHeight * y * (1.f / 480.f);
}

// @ 0x0050C8B0 - opens 3D drawing in the area (x, y, Width, Height) of the 640x480 virtual screen:
// pushes projection and modelview, sets the camera (rotations and position), the opaque state with depth, the
// fog and stores the camera matrix (BeginOpengl in 5.2; Ghidra name).
//
// The four scales use WindowWidth/WindowHeight UNSIGNED (IMUL + MUL 0xCCCCCCCD / SHR 9 =
// unsigned division by 640; MUL 0x88888889 / SHR 8 = by 480). The aspect comes from the already
// scaled values, SIGNED (FILD dword + FIDIV dword), and is stored as float for the call; the far
// plane is CameraViewFar * 1.4f (0x3FB33333, 0x0054DD2C), also stored as float. The state
// cache is written after the OpenGL calls, without going through Enable* / Disable*.
void SetCameraViewMatrix(int x, int y, int Width, int Height)
{
    x = (unsigned int)WindowWidth * x / 640;
    y = (unsigned int)WindowHeight * y / 480;
    Width = (unsigned int)WindowWidth * Width / 640;
    Height = (unsigned int)WindowHeight * Height / 480;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    SetViewport(x, y, Width, Height);
    gluPerspective2(CameraFOV, (float)Width / (float)Height, CameraViewNear, CameraViewFar * 1.4f);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatef(CameraAngle[1], 0.f, 1.f, 0.f);
    if (CameraTopViewEnable == false)
    {
        glRotatef(CameraAngle[0], 1.f, 0.f, 0.f);
    }
    glRotatef(CameraAngle[2], 0.f, 0.f, 1.f);
    glTranslatef(-CameraPosition[0], -CameraPosition[1], -CameraPosition[2]);

    glDisable(GL_ALPHA_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    AlphaTestEnable = false;
    TextureEnable = true;
    DepthTestEnable = true;
    CullFaceEnable = true;
    DepthMaskEnable = true;
    glDepthFunc(GL_LEQUAL);
    glAlphaFunc(GL_GREATER, 0.25f);

    if (FogEnable)
    {
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogf(GL_FOG_DENSITY, FogDensity);
        glFogfv(GL_FOG_COLOR, FogColor);
    }
    else
    {
        glDisable(GL_FOG);
    }

    GetOpenGLMatrix(CameraMatrix);
}

// @ 0x0050CAC0 - closes the 3D drawing opened by SetCameraViewMatrix: pops the modelview and the
// projection and returns to modelview mode (EndOpengl in 5.2).
void EndOpengl(void)
{
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// @ 0x0050CAF0 - stores the texture coordinate c = (u, v). In 5.2 it is inline (ZzzOpenglUtil.h); in the
// 0.97d binary VC6 left it out of line, with a call (CALL) at each use: here it is also
// out of line. u goes through FLD/FSTP float and v through a dword MOV: identical copy to float.
void TEXCOORD(float* c, float u, float v)
{
    c[0] = u;
    c[1] = v;
}

// @ 0x0050CB10 - a Width x Height square in Matrix space, with the whole texture.
// The vertices are the binary's (0x0050CB1F-0x0050CB63): x and y always equal (-W or W) and z = -H or H;
// bit copies (MOV) or FCHS + FST, all exact.
void RenderPlane3D(float Width, float Height, float Matrix[3][4])
{
    vec3_t BoundingVertices[4];
    vec3_t TransformVertices[4];

    BoundingVertices[3][0] = -Width;
    BoundingVertices[3][1] = -Width;
    BoundingVertices[3][2] = Height;
    BoundingVertices[2][0] = Width;
    BoundingVertices[2][1] = Width;
    BoundingVertices[2][2] = Height;
    BoundingVertices[1][0] = Width;
    BoundingVertices[1][1] = Width;
    BoundingVertices[1][2] = -Height;
    BoundingVertices[0][0] = -Width;
    BoundingVertices[0][1] = -Width;
    BoundingVertices[0][2] = -Height;

    for (int j = 0; j < 4; j++)
    {
        VectorTransform(BoundingVertices[j], Matrix, TransformVertices[j]);
    }

    glBegin(GL_QUADS);
    glTexCoord2f(0.f, 1.f);
    glVertex3fv(TransformVertices[0]);
    glTexCoord2f(1.f, 1.f);
    glVertex3fv(TransformVertices[1]);
    glTexCoord2f(1.f, 0.f);
    glVertex3fv(TransformVertices[2]);
    glTexCoord2f(0.f, 0.f);
    glVertex3fv(TransformVertices[3]);
    glEnd();
}

// @ 0x0050CBF0 - opens sprite drawing: pushes the modelview and zeroes it. glLoadIdentity goes out
// as a final jump (JMP through the IAT).
void BeginSprite(void)
{
    glPushMatrix();
    glLoadIdentity();
}

// @ 0x0050CC00 - closes sprite drawing (just the JMP to glPopMatrix in the IAT).
void EndSprite(void)
{
    glPopMatrix();
}

// @ 0x0050CC10 - draws the texture square Texture, Width x Height, facing the camera at
// Position, rotated by Rotation degrees and with texture coordinates (u, v)-(u + uWidth, v +
// vHeight). RGB texture (Components 3): glColor3fv(Light); otherwise glColor4f with alpha Light[0]
// (1.0f for BITMAP_FONT_HIT, 1206, 5.2 name not checked in 0.97d).
//
// ORIGINAL BEHAVIOR, preserved: in the rotated branch, the z of the corners is the z of the already
// transformed point, rotated along with it (5.2 does the same).
void RenderSprite(int Texture, vec3_t Position, float Width, float Height, vec3_t Light, float Rotation, float u, float v, float uWidth, float vHeight)
{
    BindTexture(Texture);

    vec3_t p2;
    VectorTransform(Position, CameraMatrix, p2);
    Width *= 0.5f;
    Height *= 0.5f;

    vec3_t p[4];
    // FCOMP + TEST AH,0x40 (0x0050CC88): NaN also goes to the non-rotated branch.
    if (Rotation == 0.f || Rotation != Rotation)
    {
        Vector(p2[0] - Width, p2[1] - Height, p2[2], p[0]);
        Vector(p2[0] + Width, p2[1] - Height, p2[2], p[1]);
        Vector(p2[0] + Width, p2[1] + Height, p2[2], p[2]);
        Vector(p2[0] - Width, p2[1] + Height, p2[2], p[3]);
    }
    else
    {
        vec3_t p3[4];
        Vector(-Width, -Height, p2[2], p3[0]);
        Vector(Width, -Height, p2[2], p3[1]);
        Vector(Width, Height, p2[2], p3[2]);
        Vector(-Width, Height, p2[2], p3[3]);
        vec3_t Angle;
        Vector(0.f, 0.f, Rotation, Angle);
        float Matrix[3][4];
        AngleMatrix(Angle, Matrix);
        for (int i = 0; i < 4; i++)
        {
            VectorRotate(p3[i], Matrix, p[i]);
            p[i][0] += p2[0];
            p[i][1] += p2[1];
        }
    }

    float c[4][2];
    c[0][0] = u;
    c[0][1] = v + vHeight;
    c[1][0] = u + uWidth;
    c[1][1] = v + vHeight;
    c[2][0] = u + uWidth;
    c[2][1] = v;
    c[3][0] = u;
    c[3][1] = v;

    glBegin(GL_QUADS);
    if (Bitmaps[Texture].Components == 3)
    {
        glColor3fv(Light);
    }
    else if (Texture == 1206)
    {
        glColor4f(Light[0], Light[1], Light[2], 1.f);
    }
    else
    {
        glColor4f(Light[0], Light[1], Light[2], Light[0]);
    }
    for (int i = 0; i < 4; i++)
    {
        glTexCoord2f(c[i][0], c[i][1]);
        glVertex3fv(p[i]);
    }
    glEnd();
}

// @ 0x0050CEC0 - draws the texture square Type, Width x Height, facing the camera at
// Position (RenderSpriteUV in 5.2), with UV (4 pairs), Color (4 consecutive RGB triples: the vec3_t
// of the prototype decays to float*, accessed as Color[3 * i + k]) and the same Alpha on all four
// vertices. Corners in the order (-, -), (+, -), (+, +), (-, +); z is that of the transformed point.
//
// x87: the half-dimensions (* 0.5f, 0x0054D504) are stored as float before the corners; each corner
// is a single computation (float -/+ float) stored as float. glColor4f IAT slot 0x0054D2FC (the DLL does not
// patch this one: only glColor3f).
void RenderSpriteUV(int Type, vec3_t Position, float Width, float Height, float UV[4][2], vec3_t Color, float Alpha)
{
    vec3_t centro;
    float  vertices[4][3];

    BindTexture(Type);
    VectorTransform(Position, CameraMatrix, centro);

    Width = Width * 0.5f;
    vertices[0][2] = centro[2];
    vertices[1][2] = centro[2];
    Height = Height * 0.5f;
    vertices[2][2] = centro[2];

    vertices[0][0] = centro[0] - Width;
    vertices[0][1] = centro[1] - Height;
    vertices[1][0] = centro[0] + Width;
    vertices[1][1] = centro[1] - Height;
    vertices[2][0] = centro[0] + Width;
    vertices[3][2] = centro[2];
    vertices[2][1] = centro[1] + Height;
    vertices[3][0] = centro[0] - Width;
    vertices[3][1] = centro[1] + Height;

    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++)
    {
        glColor4f(Color[3 * i + 0], Color[3 * i + 1], Color[3 * i + 2], Alpha);
        glTexCoord2f(UV[i][0], UV[i][1]);
        glVertex3fv(vertices[i]);
    }
    glEnd();
}


// @ 0x0050CFD0 - writes the number Num (the damage) at Position, in sprites of texture 1: each digit a
// Scale x Scale square (RenderSpriteUV 0x0050CEC0), with color Color and Alpha. Num == -1 draws the
// "miss" sprite (45 x 20, the bottom strip of the texture) and ends. Before the digits it moves the position back:
// x -= strlen * 5.0 + strlen * Scale * 0.125 and y -= strlen * Scale * 0.125; between one digit and the next
// it advances Scale * 0.5 on both axes.
//
// Color is copied four times into the frame (Light[4]) and only the first copy is used.
//
// x87: strlen * Scale * 0.125 stays on the stack and enters both subtractions without rounding (double); the
// FILD is 64-bit (unsigned strlen); x is rounded only at the end of the computation (p0 - strlen * 5.0 - that
// value). The step (Scale * 0.5) goes through memory (float). In the loop, digit * 0.0625 stays on the stack: the
// UV[0] rounds it (FST) and the value carries on; UV[2] / UV[4] come from (u + 0.0625) and UV[6] from u without
// rounding. The advance sum is step + p (binary order). Digit = signed char - '0'.
void RenderNumber(vec3_t Position, int Num, vec3_t Color, float Alpha, float Scale)
{
    vec3_t       p;
    vec3_t       Light[4];
    float        UV[8];
    char         Text[32];
    unsigned int len;
    unsigned int i;
    float        step;

    p[0] = Position[0];
    p[1] = Position[1];
    p[2] = Position[2];
    for (int k = 0; k < 4; k++)
    {
        Light[k][0] = Color[0];
        Light[k][1] = Color[1];
        Light[k][2] = Color[2];
    }

    if (Num == -1)
    {
        UV[0] = 0.f;
        UV[1] = 1.f;
        UV[2] = 0.125f;
        UV[3] = 1.f;
        UV[4] = 0.125f;
        UV[5] = 0.53125f;
        UV[6] = 0.f;
        UV[7] = 0.53125f;
        RenderSpriteUV(1, p, 45.f, 20.f, (float(*)[2])UV, Light[0], Alpha);
        return;
    }

    _itoa(Num, Text, 10);
    len = strlen(Text);

    double fVar2 = (double)len * Scale * 0.125f;
    double t     = (double)strlen(Text) * 5.f;
    p[0] = (float)(((double)p[0] - t) - fVar2);
    p[1] = (float)((double)p[1] - fVar2);

    if (len == 0)
        return;

    step = Scale * 0.5f;
    for (i = 0; i < len; i++)
    {
        int    digit = Text[i] - 0x30;
        double u0    = (double)digit * 0.0625f;
        UV[0] = (float)u0;
        UV[1] = 0.5f;
        UV[2] = (float)(u0 + 0.0625f);
        UV[3] = 0.5f;
        UV[4] = (float)(u0 + 0.0625f);
        UV[5] = 0.f;
        UV[6] = (float)u0;
        UV[7] = 0.f;
        RenderSpriteUV(1, p, Scale, Scale, (float(*)[2])UV, Light[0], Alpha);
        p[0] = step + p[0];
        p[1] = step + p[1];
    }
}

// @ 0x0050D200 - writes Num as texture digits centered on x (each digit Width x Height, step
// Width * 0.7) and returns the x after the last digit (the known callers discard it).
//
// x87: Length * Width * 0.5 stays on the stack and FSUBR does x - product; only the result is stored
// (float). The step is stored as float; x = step + x (binary order), float at each digit. u =
// digit * 0.0625, rounded in the argument. With negative Num, _itoa puts '-' and the "digit" becomes
// '-' - '0' = -3 (MOVSX, signed char): u = -0.1875, a wrong piece of the texture - from the original.
float RenderNumber2D(float x, float y, int Num, float Width, float Height)
{
    char Text[32];
    _itoa(Num, Text, 10);
    int Length = strlen(Text);

    x = (float)((double)x - (double)Length * Width * 0.5f);
    if (Length > 0)
    {
        float Step = Width * 0.7f;
        for (int i = 0; i < Length; i++)
        {
            int Digit = Text[i] - '0';
            RenderBitmap(BITMAP_FONT + 1, x, y, Width, Height, (float)((double)Digit * 0.0625f), 0.f, 0.0625f, 0.5f, true, true);
            x = Step + x;
        }
    }
    return x;
}

// @ 0x0050D2D0 - opens 2D drawing: viewport of the whole window and orthographic projection in
// pixels, without depth test (BeginBitmap in 5.2).
//
// Differs from 5.2 in order: here each glPushMatrix comes BEFORE glMatrixMode, so the first
// pushes the matrix of the mode that was current and the second pushes the PROJECTION (already orthographic),
// not the modelview. gluPerspective is computed and discarded by the following glLoadIdentity, as
// in 5.2. The aspect is divided in double (FILD + FDIVP + FSTP double), not in float as in 5.2.
void ResetViewportAndProjection(void)
{
    glPushMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    glViewport(0, 0, WindowWidth, WindowHeight);
    gluPerspective(CameraFOV, (double)(unsigned int)WindowWidth / (double)(unsigned int)WindowHeight, CameraViewNear, CameraViewFar);

    glLoadIdentity();
    gluOrtho2D(0, (double)(unsigned int)WindowWidth, 0, (double)(unsigned int)WindowHeight);

    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    DisableDepthTest();
}

// @ 0x0050D3C0 - closes 2D drawing (EndBitmap in 5.2): two glPopMatrix in a row, without
// glMatrixMode in between or after.
//
// Both pop the stack of the current mode - the modelview, which ResetViewportAndProjection leaves
// active -, even though that one pushed once on the previous mode's stack and once on the projection's.
// Original behavior, preserved (see the Abertura batch report / DESCOBERTAS.md).
void EndBitmap(void)
{
    glPopMatrix();
    glPopMatrix();
}

// @ 0x0050D3D0 - solid rectangle in the current color, in 640x480 virtual screen coordinates.
// Turns off the texture (DisableTexture(false)) and does not turn it back on.
void RenderBar(float x, float y, float Width, float Height)
{
    DisableTexture(false);

    x = (float)ConvertX(x);
    y = (float)ConvertY(y);
    Width = (float)ConvertX(Width);
    Height = (float)ConvertY(Height);

    // The inverted y is not stored: it stays in ST0 (FST to the vertices, FLD ST0 for y - Height),
    // and y - Height comes from it without rounding to float. double holds the register.
    double yInv = (double)(unsigned int)WindowHeight - y;

    float p[4][2];
    p[0][0] = x;
    p[0][1] = (float)yInv;
    p[1][0] = x;
    p[1][1] = (float)(yInv - Height);
    p[2][0] = x + Width;
    p[2][1] = (float)(yInv - Height);
    p[3][0] = x + Width;
    p[3][1] = (float)yInv;

    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++)
    {
        glVertex2f(p[i][0], p[i][1]);
    }
    glEnd();
}

// @ 0x0050D4B0 - draws the piece (u, v, uWidth, vHeight) of the texture on a rectangle. StartScale
// converts the position from virtual screen to pixels; Scale converts the size.
void RenderBitmap(int Texture, float x, float y, float Width, float Height, float u, float v, float uWidth, float vHeight, bool Scale, bool StartScale)
{
    if (StartScale)
    {
        x = (float)ConvertX(x);
        y = (float)ConvertY(y);
    }
    if (Scale)
    {
        Width = (float)ConvertX(Width);
        Height = (float)ConvertY(Height);
    }

    BindTexture(Texture);

    // As in RenderBar: the inverted y stays in ST0 and y - Height comes from it without rounding.
    double yInv = (double)(unsigned int)WindowHeight - y;

    float p[4][2];
    p[0][0] = x;
    p[0][1] = (float)yInv;
    p[1][0] = x;
    p[1][1] = (float)(yInv - Height);
    p[2][0] = x + Width;
    p[2][1] = (float)(yInv - Height);
    p[3][0] = x + Width;
    p[3][1] = (float)yInv;

    float c[4][2];
    c[0][0] = u;
    c[0][1] = v;
    c[1][0] = u;
    c[1][1] = v + vHeight;
    c[2][0] = u + uWidth;
    c[2][1] = v + vHeight;
    c[3][0] = u + uWidth;
    c[3][1] = v;

    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++)
    {
        glTexCoord2f(c[i][0], c[i][1]);
        glVertex2f(p[i][0], p[i][1]);
    }
    glEnd();
}

// @ 0x0050D5F0 - draws the texture Texture as a Width x Height rectangle centered at (x, y), rotated
// by Rotate degrees around the Z axis (AngleMatrix + VectorRotate of the 4 corners). Without the 5.2 u / v / uWidth /
// vHeight: the whole texture (0,0)-(1,1). Always converts x / y / Width / Height through the virtual screen.
//
// x87: the four ConvertX / ConvertY go out through FSTP float (they round); the inverted y (FILD qword of
// WindowHeight, zero-extended, minus y) is also stored as float; the products by -0.5f / 0.5f
// go to memory (float vertices). The sums x + t[0] / y + t[1] stay in x87 until the arguments of
// glVertex2f (FSTP float): float + float is rounded once, same as the C float sum.
void RenderBitmapRotate(int Texture, float x, float y, float Width, float Height, float Rotate)
{
    x = (float)ConvertX(x);
    y = (float)ConvertY(y);
    Width = (float)ConvertX(Width);
    Height = (float)ConvertY(Height);

    BindTexture(Texture);

    // FILD qword: WindowHeight enters zero-extended (high half 0), as in RenderBitmap.
    y = (float)((double)(unsigned int)WindowHeight - y);

    vec3_t Angle;
    Angle[0] = 0.f;
    Angle[1] = 0.f;
    Angle[2] = Rotate;

    vec3_t Vertices[4];
    Vertices[0][0] = Width * -0.5f;
    Vertices[0][1] = Height * 0.5f;
    Vertices[0][2] = 0.f;
    Vertices[1][0] = Vertices[0][0];
    Vertices[1][1] = Height * -0.5f;
    Vertices[1][2] = 0.f;
    Vertices[2][0] = Width * 0.5f;
    Vertices[2][1] = Vertices[1][1];
    Vertices[2][2] = 0.f;
    Vertices[3][0] = Vertices[2][0];
    Vertices[3][1] = Vertices[0][1];
    Vertices[3][2] = 0.f;

    float Matrix[3][4];
    AngleMatrix(Angle, Matrix);

    float c[4][2];
    c[0][0] = 0.f;
    c[0][1] = 0.f;
    c[1][0] = 0.f;
    c[1][1] = 1.f;
    c[2][0] = 1.f;
    c[2][1] = 1.f;
    c[3][0] = 1.f;
    c[3][1] = 0.f;

    vec3_t Transformed[4];

    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++)
    {
        glTexCoord2f(c[i][0], c[i][1]);
        VectorRotate(Vertices[i], Matrix, Transformed[i]);
        glVertex2f(x + Transformed[i][0], y + Transformed[i][1]);
    }
    glEnd();
}

// @ 0x0050D7D0 - texture with u / v (no proven name; 9 arguments, all converted through the virtual screen
// in x / y / Width / Height). Like RenderBitmap with Scale and StartScale on, but the two
// left vertices (0 and 1) take the texture coordinates u / v shifted by vHeight * 0.25f:
// tex[0] = (u, v + q), tex[1] = (u, v + vHeight - q), tex[2] = (u + uWidth, v + vHeight),
// tex[3] = (u + uWidth, v) (left 0 and 1; right 2 and 3: the vertices are x/top, x/bottom,
// right/bottom, right/top).
//
// x87: the four ConvertX / ConvertY go out through FSTP float (0x0050D7E4 / F2 / 800 / 80E). The top
// (FILD qword WindowHeight, zero-extended, minus y: 0x0050D828 / 839) stays on the stack: FST float at
// 0x0050D853 and the FSUB of Height (0x0050D859) uses the unrounded value; the same goes for x + Width
// (0x0050D861-869), for q = vHeight * 0.25f (0x0050D883-887: never stored as float, used at
// 0x0050D893 and 0x0050D8B7) and for v + vHeight (FST at 0x0050D8B3, and the FSUB of q uses the unrounded
// value). Hence double in these intermediates.
void RenderBitmapUV(int Texture, float x, float y, float Width, float Height, float u, float v, float uWidth, float vHeight)
{
    x = (float)ConvertX(x);
    y = (float)ConvertY(y);
    Width = (float)ConvertX(Width);
    Height = (float)ConvertY(Height);

    BindTexture(Texture);

    // x87: values that stay on the stack between one store and another (see above).
    double top = (double)(unsigned int)WindowHeight - y;
    double bottom = top - Height;
    double right = (double)x + Width;
    double quarter = (double)vHeight * 0.25f;
    double vEnd = (double)v + vHeight;

    float vertex[4][2];
    vertex[0][0] = x;
    vertex[0][1] = (float)top;
    vertex[1][0] = x;
    vertex[1][1] = (float)bottom;
    vertex[2][0] = (float)right;
    vertex[2][1] = (float)bottom;
    vertex[3][0] = (float)right;
    vertex[3][1] = (float)top;

    float tex[4][2];
    tex[0][0] = u;
    tex[0][1] = (float)(quarter + v);
    tex[1][0] = u;
    tex[1][1] = (float)(vEnd - quarter);
    tex[2][0] = (float)((double)u + uWidth);
    tex[2][1] = (float)vEnd;
    tex[3][0] = tex[2][0];
    tex[3][1] = v;

    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++)
    {
        glTexCoord2f(tex[i][0], tex[i][1]);
        glVertex2f(vertex[i][0], vertex[i][1]);
    }
    glEnd();
}

// @ 0x0050D900 - absolute value. The argument is reloaded and returned in ST0 (FCHS when less
// than 0.f, 0x0054D580): the value is exact in float, float return. FCOMP + TEST AH,0x01: NaN
// also falls into the FCHS branch.
float absf(float a)
{
    if (a < 0.f || a != a)
    {
        return -a;
    }
    return a;
}

// @ 0x0050D920 - the smaller of two floats. In 5.2 it is a function of ZzzOpenglUtil itself; the binary
// calls it out of line (CALL in ProjectLineBox). FCOMP + TEST AH,0x41: with a <= b or NaN it returns a;
// the C `>` is false with NaN, the same result.
float minf(float a, float b)
{
    if (a > b)
    {
        return b;
    }
    return a;
}

// @ 0x0050D940 - the larger of two floats. Out of line, like minf. With a <= b or NaN it returns b
// (TEST AH,0x41; the C `>` reproduces it).
float maxf(float a, float b)
{
    if (a > b)
    {
        return a;
    }
    return b;
}

// @ 0x0050D960 - is the point (x, y, z) inside the polygon v1..vn projected on the plane of flag (1/2/4
// = YZ/ZX/XY; with type > 0 it becomes 8/16/32, the opposite direction)? Returns 1 / 0.
//
// type NaN does not shift (TEST AH,0x41 / JNZ). flag outside {1, 2, 4, 8, 16, 32} or n <= 0: returns 1.
// vtx[] is written in the order v1, v3, v4, v2. The previous vertex (j) starts at n - 1: with n > 4 the
// original would read beyond vtx[] on the stack - the known callers pass 3.
//
// x87: the differences, the two products and the subtraction stay on the stack (double); d is never stored.
// NaN: in cases 1/2/4 (TEST AH,0x41 / JNZ) d NaN returns 0; in 8/16/32 (TEST AH,0x1 / JZ) d NaN
// continues the loop - the C `>=` gives the same.
int InsideTest(float x, float y, float z, int n, float* v1, float* v2, float* v3, float* v4, int flag, float type)
{
    if (type > 0.f)
    {
        flag <<= 3;
    }

    float* vtx[4];
    vtx[0] = v1;
    vtx[2] = v3;
    vtx[3] = v4;
    vtx[1] = v2;

    int i;
    int j = n - 1;
    double d;
    switch (flag)
    {
    case 1:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[j][2] - z) * ((double)vtx[i][1] - y) - ((double)vtx[j][1] - y) * ((double)vtx[i][2] - z);
            if (d <= 0.0 || d != d)
            {
                return 0;
            }
        }
        break;
    case 2:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[i][2] - z) * ((double)vtx[j][0] - x) - ((double)vtx[j][2] - z) * ((double)vtx[i][0] - x);
            if (d <= 0.0 || d != d)
            {
                return 0;
            }
        }
        break;
    case 4:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[j][1] - y) * ((double)vtx[i][0] - x) - ((double)vtx[i][1] - y) * ((double)vtx[j][0] - x);
            if (d <= 0.0 || d != d)
            {
                return 0;
            }
        }
        break;
    case 8:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[j][2] - z) * ((double)vtx[i][1] - y) - ((double)vtx[j][1] - y) * ((double)vtx[i][2] - z);
            if (d >= 0.0)
            {
                return 0;
            }
        }
        break;
    case 16:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[i][2] - z) * ((double)vtx[j][0] - x) - ((double)vtx[j][2] - z) * ((double)vtx[i][0] - x);
            if (d >= 0.0)
            {
                return 0;
            }
        }
        break;
    case 32:
        for (i = 0; i < n; j = i, i++)
        {
            d = ((double)vtx[j][1] - y) * ((double)vtx[i][0] - x) - ((double)vtx[i][1] - y) * ((double)vtx[j][0] - x);
            if (d >= 0.0)
            {
                return 0;
            }
        }
        break;
    }
    return 1;
}

// @ 0x0050DC40 - resets the shortest collision distance of the mouse ray (CollisionDetectLineToFace,
// 0x0050DC50, reads and writes it).
void InitCollisionDetectLineToFace(void)
{
    DAT_088A3440 = 9999999.f;
}

// @ 0x0050DC50 - does the segment Position -> Target cross the face v1..v4 (normal FaceNormal) closer than
// DAT_088A3440? With Collision, stores the distance (DAT_088A3440) and the point (DAT_088A3450).
//
// The 5.2 Count became direct returns (same effect).
//
// x87: Direction stored as float. a = (D2*N2 + D1*N1) + D0*N0, pn = (N1*P1 + N0*P0) + N2*P2 and vn =
// (v1z*Nz + v1y*Ny) + v1x*Nx on the stack (double); t = -((pn - vn) / a) stored as float. X / Y / Z = t * D
// + P stored as float. The absf calls are made on D2, D1, D0 and stored as float; MIN = minf(minf(|D0|,
// |D1|), |D2|) stored as float.
//
// Comparisons (FCOM / FCOMP + TEST AH):
//   - a with 0: TEST 0x1 / JNZ continues with a < 0 or NaN (the C `a >= 0` is false with NaN: continues);
//   - t with 0: TEST 0x1 / JNZ exits with t < 0 or NaN; t with DAT_088A3440: TEST 0x41 / JZ exits only with
//     t > distance ordered;
//   - |D| == MIN: TEST 0x40 / JZ - equal or NaN enters the branch;
//   - minf(...) with the point: TEST 0x41 / JZ exits only with min > value ordered; maxf(...): TEST 0x1 /
//     JNZ exits with max < value or NaN;
//   - N with -0.5: TEST 0x41 / JNZ picks the plane with <= -0.5 or NaN; with 0.5: TEST 0x1 / JZ picks
//     with >= 0.5.
bool CollisionDetectLineToFace(vec3_t Position, vec3_t Target, int Polygon, float* v1, float* v2, float* v3, float* v4, vec3_t FaceNormal, bool Collision)
{
    vec3_t Direction;
    Direction[0] = Target[0] - Position[0];
    Direction[1] = Target[1] - Position[1];
    Direction[2] = Target[2] - Position[2];

    double a = ((double)Direction[2] * FaceNormal[2] + (double)Direction[1] * FaceNormal[1]) + (double)Direction[0] * FaceNormal[0];
    if (a >= 0.0)
    {
        return false;
    }

    double pn = ((double)FaceNormal[1] * Position[1] + (double)FaceNormal[0] * Position[0]) + (double)FaceNormal[2] * Position[2];
    double vn = ((double)v1[2] * FaceNormal[2] + (double)v1[1] * FaceNormal[1]) + (double)v1[0] * FaceNormal[0];
    float t = (float)-((pn - vn) / a);
    if (t < 0.f || t != t)
    {
        return false;
    }
    if (t > DAT_088A3440)
    {
        return false;
    }

    float X = (float)((double)t * Direction[0] + Position[0]);
    float Y = (float)((double)t * Direction[1] + Position[1]);
    float Z = (float)((double)t * Direction[2] + Position[2]);

    float AbsZ = absf(Direction[2]);
    float AbsY = absf(Direction[1]);
    float AbsX = absf(Direction[0]);
    float MIN = minf(minf(AbsX, AbsY), AbsZ);

    float Abs = absf(Direction[0]);
    if (Abs == MIN || Abs != Abs || MIN != MIN)
    {
        if (minf(Position[1], Target[1]) > Y)
        {
            return false;
        }
        float Max = maxf(Position[1], Target[1]);
        if (Max < Y || Max != Max || Y != Y)
        {
            return false;
        }
        if (minf(Position[2], Target[2]) > Z)
        {
            return false;
        }
        Max = maxf(Position[2], Target[2]);
        if (Max < Z || Max != Max || Z != Z)
        {
            return false;
        }
    }
    else if ((Abs = absf(Direction[1])) == MIN || Abs != Abs || MIN != MIN)
    {
        if (minf(Position[2], Target[2]) > Z)
        {
            return false;
        }
        float Max = maxf(Position[2], Target[2]);
        if (Max < Z || Max != Max || Z != Z)
        {
            return false;
        }
        if (minf(Position[0], Target[0]) > X)
        {
            return false;
        }
        Max = maxf(Position[0], Target[0]);
        if (Max < X || Max != Max || X != X)
        {
            return false;
        }
    }
    else
    {
        if (minf(Position[0], Target[0]) > X)
        {
            return false;
        }
        float Max = maxf(Position[0], Target[0]);
        if (Max < X || Max != Max || X != X)
        {
            return false;
        }
        if (minf(Position[1], Target[1]) > Y)
        {
            return false;
        }
        Max = maxf(Position[1], Target[1]);
        if (Max < Y || Max != Max || Y != Y)
        {
            return false;
        }
    }

    int Flag;
    float Type;
    if (FaceNormal[0] <= -0.5f || FaceNormal[0] != FaceNormal[0] || FaceNormal[0] >= 0.5f)
    {
        Flag = 1;
        Type = FaceNormal[0];
    }
    else if (FaceNormal[1] <= -0.5f || FaceNormal[1] != FaceNormal[1] || FaceNormal[1] >= 0.5f)
    {
        Flag = 2;
        Type = FaceNormal[1];
    }
    else
    {
        Flag = 4;
        Type = FaceNormal[2];
    }
    if (!InsideTest(X, Y, Z, Polygon, v1, v2, v3, v4, Flag, Type))
    {
        return false;
    }

    if (Collision)
    {
        DAT_088A3440 = t;
        DAT_088A3450[0] = X;
        DAT_088A3450[1] = Y;
        DAT_088A3450[2] = Z;
    }
    return true;
}

// @ 0x0050E000 - projects the segment p1-p2 and the box obb on axis ax; false if the projections do not
// overlap (a separating axis of the CollisionDetectLineToOBB test).
//
// The dot products are inlined (no CALL to DotProduct) and sum in TWO orders:
// P1/P2 in (y + z) + x; the origin's (ST) and the axes' (Q1..Q3) in (y + x) + z.
// P1, P2, Q1, Q2, Q3 and the maxf/minf returns are stored as float (FSTP). The origin's projection
// is not: it stays on the x87 stack (FST without P at 0x0050E07B and 0x0050E0D3), stored twice as
// float -> double here, with the two float copies. mx2/mn2 never leave the x87 stack -> double.
// All comparisons are FCOMP + TEST AH,0x41 + JNZ: only the ordered `>` takes the branch; NaN falls into the
// other, the same as the C `>`. With NaN in the projections the function returns true.
// 0.0f = 0x0054D580.
bool ProjectLineBox(vec3_t ax, vec3_t p1, vec3_t p2, OBB_t obb)
{
    float P1 = p1[1]*ax[1] + p1[2]*ax[2] + ax[0]*p1[0];
    float P2 = p2[1]*ax[1] + p2[2]*ax[2] + ax[0]*p2[0];

    float mx1 = maxf(P1, P2);
    float mn1 = minf(P1, P2);

    // The origin's projection stays in ST0 until the first test (double); the two float copies are the
    // FSTs at 0x0050E07B (Origin1) and 0x0050E0D3 (Origin2) - the same value, stored at
    // different points of the frame.
    double ST = (double)obb.StartPos[1]*ax[1] + (double)obb.StartPos[0]*ax[0] + (double)obb.StartPos[2]*ax[2];
    float Origin1 = (float)ST;
    float Q1 = obb.XAxis[1]*ax[1] + obb.XAxis[0]*ax[0] + obb.XAxis[2]*ax[2];
    float Q2 = obb.YAxis[1]*ax[1] + obb.YAxis[0]*ax[0] + obb.YAxis[2]*ax[2];
    float Q3 = obb.ZAxis[1]*ax[1] + obb.ZAxis[0]*ax[0] + obb.ZAxis[2]*ax[2];
    float Origin2 = (float)ST;

    double mx2;     // x87 stack until the end
    double mn2;     // x87 stack until the end

    // Original asymmetry, preserved: with Q1 > 0 the minimum is the EXTENDED ST that stayed on the stack;
    // otherwise the extended ST is discarded (FSTP ST0 at 0x0050E0F5) and the maximum is the float copy.
    if (Q1 > 0.0f)
    {
        mx2 = (double)Q1 + Origin1;
        mn2 = ST;
    }
    else
    {
        mn2 = (double)Q1 + Origin1;
        mx2 = Origin2;
    }

    if (Q2 > 0.0f)
    {
        mx2 += Q2;
    }
    else
    {
        mn2 += Q2;
    }

    if (Q3 > 0.0f)
    {
        mx2 += Q3;
    }
    else
    {
        mn2 += Q3;
    }

    if (mn1 > mx2)
    {
        return false;
    }
    if (mn2 > mx1)
    {
        return false;
    }
    return true;
}

// @ 0x0050E170 - does the segment p1 -> p2 cross the oriented box obb? Separating axis theorem on six
// axes: the three cross products of the segment direction with the box axes and the axes themselves.
// Each ProjectLineBox receives a copy of obb (REP MOVSD of 12 dwords); exits at the first false.
bool CollisionDetectLineToOBB(vec3_t p1, vec3_t p2, OBB_t obb)
{
    // Contiguous block in the frame: e1 +0x00, eq11 +0x0C, eq12 +0x18, eq13 +0x24.
    vec3_t e1, eq11, eq12, eq13;

    // VectorSubtract inlined: each component goes to memory as float (FSTP).
    e1[0] = p2[0] - p1[0];
    e1[1] = p2[1] - p1[1];
    e1[2] = p2[2] - p1[2];

    CrossProduct(e1, obb.XAxis, eq11);
    CrossProduct(e1, obb.YAxis, eq12);
    CrossProduct(e1, obb.ZAxis, eq13);

    if (!ProjectLineBox(eq11, p1, p2, obb))
    {
        return false;
    }
    if (!ProjectLineBox(eq12, p1, p2, obb))
    {
        return false;
    }
    if (!ProjectLineBox(eq13, p1, p2, obb))
    {
        return false;
    }
    if (!ProjectLineBox(obb.XAxis, p1, p2, obb))
    {
        return false;
    }
    if (!ProjectLineBox(obb.YAxis, p1, p2, obb))
    {
        return false;
    }
    return ProjectLineBox(obb.ZAxis, p1, p2, obb);
}
