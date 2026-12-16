// ZzzMathLib.cpp - vectors, matrices, rotations and quaternions (the Half-Life SDK mathlib). Module
// from 0x004F51D0 to 0x004F5A60 of the 0.97d binary.
//
// Ported in this file:
//   0x004F51D0  VectorLength
//   0x004F5200  QuaternionCompare (FUN_ in Ghidra before the Pend3 batch)
//   0x004F5240  VectorMul (FUN_ in Ghidra before the Corpo1 batch)
//   0x004F5270  VectorMA
//   0x004F52B0  CrossProduct
//   0x004F52F0  VectorNormalize
//   0x004F5340  AngleMatrix
//   0x004F5420  AngleIMatrix
//   0x004F5500  R_ConcatTransforms
//   0x004F5640  VectorRotate
//   0x004F56A0  VectorIRotate
//   0x004F5700  VectorTransform
//   0x004F5760  AngleQuaternion
//   0x004F5800  QuaternionMatrix
//   0x004F58E0  QuaternionSlerp
//   0x004F5A60  FaceNormalize
//
// Another unit (ZzzObject) starts at 0x004F5B30 (ClearActionObject).
//
// Names: ZzzMathLib.cpp of 5.2. Body: 0.97d binary.
//
// .rdata constants: 0x0054DCE0 = float 0.017453292 (Q_PI*2/360, degrees -> radians);
// 0x0054DCD8 = double 0.5; 0x0054DCE8 = double 1.0; 0x0054DCF8 = double 1e-8;
// 0x0054DCF0 = double 1.5707963705062866 (0.5 * Q_PI, with Q_PI as float); 0x0054D888 = double 0.0;
// 0x0054D580 = float 0.0; 0x0054D890 = double 0.001 (tolerance of QuaternionCompare). Sine and cosine are the FSIN/FCOS instructions; the arc-cosine is the CRT's _CIacos
// (0x0053EDE0).
//
// PRECISION (CLAUDE.md, "behavior wins"): VC6 left several intermediates on the x87 stack,
// without rounding to float, even between source lines (the cosines, the accumulators, nz and
// dot); VS2022 in Debug stores every variable in memory. Where the original does NOT round, the port
// uses double (with the FPU at 53 bits, as in the original, double holds the same value as the register)
// and calls double sin/cos/acos/sqrt, which do not round the argument to float like sinf/cosf.
// Where the original stores float on the stack, the port uses float. The order of the sums is the binary's: VC6
// reassociated several of them, and each deviation from the source order is commented.

#include "stdafx.h"

// The math mixes double and float as in 5.2; each implicit double -> float conversion is the
// original's FSTP float. C4244 says nothing here.
#pragma warning(disable: 4244)

// @ 0x004F51D0 - length of the vector (root of the sum of squares).
//
// The accumulator (FLD 0.0f) and the root (FSQRT) stay on the x87 stack and the result comes out in ST0 without
// rounding to float: hence double in the accumulator and in the return (with float, VS2022
// would round the return; the original's callers use the 80-bit value - 0x00407AB0 passes it
// on, 0x00407E80 compares with it).

double VectorLength(const vec3_t v)
{
    int     i;
    double  length;

    length = 0;
    for (i = 0; i < 3; i++)
    {
        length += v[i]*v[i];
    }
    return sqrt(length);
}

// @ 0x004F5200 - 1 if the quaternions are equal component by component, within 0.001.
//
// The difference and the FABS stay on the x87 stack (double) and go straight to the FCOMP with the double 0.001
// (0x0054D890). TEST AH,0x41 only jumps to "different" when neither C0 nor C3 lights up, that is,
// when |d| > 0.001 ordered: with NaN (C0 and C3 lit) the component passes as equal. The `>` of
// VS2022 gives false with NaN, the same result.
int QuaternionCompare(const vec4_t q1, const vec4_t q2)
{
    for (int i = 0; i < 4; i++)
    {
        double Diff = (double)q1[i] - q2[i];
        if (fabs(Diff) > 0.001)
        {
            return 0;
        }
    }
    return 1;
}

// @ 0x004F5240 - vc = va * vb, component by component. Each product goes to float at the FSTP
// (0x004F5250 / 0x004F5258 / 0x004F5261), in the read-multiply-write order of each component: with overlapping
// pointers, the write of one component is seen by the read of the next.
void VectorMul(vec3_t va, vec3_t vb, vec3_t vc)
{
    vc[0] = va[0]*vb[0];
    vc[1] = va[1]*vb[1];
    vc[2] = va[2]*vb[2];
}

// @ 0x004F5270 - vc = va + scale * vb. Each component goes to float at the FSTP.
void VectorMA(vec3_t va, float scale, vec3_t vb, vec3_t vc)
{
    vc[0] = va[0] + scale*vb[0];
    vc[1] = va[1] + scale*vb[1];
    vc[2] = va[2] + scale*vb[2];
}

// @ 0x004F52B0 - cross product v1 x v2. The two products of each component stay on the x87
// stack until the FSUBP; only the difference goes to float.
void CrossProduct(vec3_t v1, vec3_t v2, vec3_t cross)
{
    cross[0] = v1[1]*v2[2] - v1[2]*v2[1];
    cross[1] = v1[2]*v2[0] - v1[0]*v2[2];
    cross[2] = v1[0]*v2[1] - v1[1]*v2[0];
}

// @ 0x004F52F0 - divides the vector by its length and returns the length. Length 0 returns
// 0 and leaves the vector intact.
//
// As in VectorLength, length never goes through memory (stays in ST1 during the divisions and comes out
// in ST0): double. The zero test is FCOM + TEST AH,0x40 (only the C3 bit), which also lights up with
// NaN: NaN returns 0 without touching the vector. The "length != length" reproduces this in VS2022.
double VectorNormalize(vec3_t v)
{
    int     i;
    double  length;

    length = 0;
    for (i = 0; i < 3; i++)
    {
        length += v[i]*v[i];
    }
    length = sqrt(length);
    if (length == 0 || length != length)
    {
        return 0;
    }

    for (i = 0; i < 3; i++)
    {
        v[i] /= length;
    }
    return length;
}

// @ 0x004F5340 - 3x4 rotation matrix (Z * Y * X) from angles in degrees; zeroes the
// translation.
void AngleMatrix(const vec3_t angles, float matrix[3][4])
{
    double      angle;              // stays in ST0 in the original: FSIN and FCOS of the same value
    float       sr, sp, sy, cr, cp; // stored as float on the stack
    double      cy;                 // stays at the bottom of the x87 stack until the end of the function

    angle = angles[2] * (Q_PI*2 / 360);
    sy = sin(angle);
    cy = cos(angle);
    angle = angles[1] * (Q_PI*2 / 360);
    sp = sin(angle);
    cp = cos(angle);
    angle = angles[0] * (Q_PI*2 / 360);
    sr = sin(angle);

    // The original zeroes the translation column before writing the rotation (5.2, at the end).
    matrix[0][3] = 0.0f;
    matrix[1][3] = 0.0f;
    matrix[2][3] = 0.0f;
    cr = cos(angle);

    // matrix = (Z * Y) * X
    matrix[0][0] = cp*cy;
    matrix[1][0] = cp*sy;
    matrix[2][0] = -sp;
    matrix[0][1] = sr*sp*cy+cr*-sy;
    matrix[1][1] = sr*sp*sy+cr*cy;
    matrix[2][1] = sr*cp;
    matrix[0][2] = (cr*sp*cy+-sr*-sy);
    matrix[1][2] = (cr*sp*sy+-sr*cy);
    matrix[2][2] = cr*cp;
}

// @ 0x004F5420 - the inverse (transpose) of the AngleMatrix matrix; zeroes the translation.
void AngleIMatrix(const vec3_t angles, float matrix[3][4])
{
    double      angle;              // stays in ST0 in the original
    float       sr, sp, sy, cr, cp; // stored as float on the stack
    double      cy;                 // stays at the bottom of the x87 stack until the end of the function

    angle = angles[2] * (Q_PI*2 / 360);
    sy = sin(angle);
    cy = cos(angle);
    angle = angles[1] * (Q_PI*2 / 360);
    sp = sin(angle);
    cp = cos(angle);
    angle = angles[0] * (Q_PI*2 / 360);
    sr = sin(angle);

    // The original zeroes the translation column before writing the rotation (5.2, at the end).
    matrix[0][3] = 0.0f;
    matrix[1][3] = 0.0f;
    matrix[2][3] = 0.0f;
    cr = cos(angle);

    // matrix = (Z * Y) * X
    matrix[0][0] = cp*cy;
    matrix[0][1] = cp*sy;
    matrix[0][2] = -sp;
    matrix[1][0] = sr*sp*cy+cr*-sy;
    matrix[1][1] = sr*sp*sy+cr*cy;
    matrix[1][2] = sr*cp;
    matrix[2][0] = (cr*sp*cy+-sr*-sy);
    matrix[2][1] = (cr*sp*sy+-sr*cy);
    matrix[2][2] = cr*cp;
}

// @ 0x004F5500 - out = in1 * in2 (3x4 matrices, the implicit row 0 0 0 1).
//
// The order of the sums is the binary's, not 5.2's (VC6 reassociated rows 0..2 in
// different ways); the factors of each product may swap places without changing the result.
void R_ConcatTransforms(const float in1[3][4], const float in2[3][4], float out[3][4])
{
    out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] +
                in1[0][2] * in2[2][0];
    out[0][1] = in1[0][1] * in2[1][1] + in1[0][0] * in2[0][1] +
                in1[0][2] * in2[2][1];
    out[0][2] = in1[0][1] * in2[1][2] + in1[0][0] * in2[0][2] +
                in1[0][2] * in2[2][2];
    out[0][3] = in1[0][1] * in2[1][3] + in1[0][0] * in2[0][3] +
                in1[0][2] * in2[2][3] + in1[0][3];
    out[1][0] = in1[1][2] * in2[2][0] + in1[1][1] * in2[1][0] +
                in1[1][0] * in2[0][0];
    out[1][1] = in1[1][2] * in2[2][1] + in1[1][1] * in2[1][1] +
                in1[1][0] * in2[0][1];
    out[1][2] = in1[1][2] * in2[2][2] + in1[1][1] * in2[1][2] +
                in1[1][0] * in2[0][2];
    out[1][3] = in1[1][2] * in2[2][3] + in1[1][1] * in2[1][3] +
                in1[1][0] * in2[0][3] + in1[1][3];
    out[2][0] = in1[2][2] * in2[2][0] + in1[2][1] * in2[1][0] +
                in1[2][0] * in2[0][0];
    out[2][1] = in1[2][2] * in2[2][1] + in1[2][1] * in2[1][1] +
                in1[2][0] * in2[0][1];
    out[2][2] = in1[2][2] * in2[2][2] + in1[2][1] * in2[1][2] +
                in1[2][0] * in2[0][2];
    out[2][3] = in1[2][2] * in2[2][3] + in1[2][1] * in2[1][3] +
                in1[2][0] * in2[0][3] + in1[2][3];
}

// @ 0x004F5640 - applies the 3x3 part of the matrix to the vector (without the assert of 5.2).
//
// out[0] sums in the order (1 + 2) + 0, like the binary; out[1] and out[2] in the DotProduct order.
void VectorRotate(const vec3_t in1, const float in2[3][4], vec3_t out)
{
    out[0] = in1[1]*in2[0][1] + in1[2]*in2[0][2] + in1[0]*in2[0][0];
    out[1] = DotProduct(in1, in2[1]);
    out[2] = DotProduct(in1, in2[2]);
}

// @ 0x004F56A0 - rotates by the inverse of the matrix (the transpose of the 3x3 part).
//
// The order of the sums is the binary's: out[0] (2 + 1) + 0, out[1] and out[2] (0 + 2) + 1.
void VectorIRotate(const vec3_t in1, const float in2[3][4], vec3_t out)
{
    out[0] = in1[2]*in2[2][0] + in1[1]*in2[1][0] + in1[0]*in2[0][0];
    out[1] = in1[0]*in2[0][1] + in1[2]*in2[2][1] + in1[1]*in2[1][1];
    out[2] = in1[0]*in2[0][2] + in1[2]*in2[2][2] + in1[1]*in2[1][2];
}

// @ 0x004F5700 - applies the 3x4 matrix to the point (rotation + translation).
//
// As in VectorRotate, out[0] sums in the order (1 + 2) + 0 before the translation.
void VectorTransform(const vec3_t in1, const float in2[3][4], vec3_t out)
{
    out[0] = in1[1]*in2[0][1] + in1[2]*in2[0][2] + in1[0]*in2[0][0] + in2[0][3];
    out[1] = DotProduct(in1, in2[1]) + in2[1][3];
    out[2] = DotProduct(in1, in2[2]) + in2[2][3];
}

// @ 0x004F5760 - quaternion from angles in radians.
void AngleQuaternion(const vec3_t angles, vec4_t quaternion)
{
    double      angle;          // stays in ST0 in the original
    float       sr, sp, sy;     // stored as float on the stack
    double      cr, cp, cy;     // the cosines stay on the x87 stack

    angle = angles[2] * 0.5;
    sy = sin(angle);
    cy = cos(angle);
    angle = angles[1] * 0.5;
    sp = sin(angle);
    cp = cos(angle);
    angle = angles[0] * 0.5;
    sr = sin(angle);
    cr = cos(angle);

    quaternion[0] = sr*cp*cy-cr*sp*sy; // X
    quaternion[1] = cr*sp*cy+sr*cp*sy; // Y
    quaternion[2] = cr*cp*sy-sr*sp*cy; // Z
    quaternion[3] = sr*sp*sy+cr*cp*cy; // W - the binary sums in this order (5.2: cr*cp*cy first)
}

// @ 0x004F5800 - 3x3 part of the quaternion rotation matrix; column 3 is not touched.
void QuaternionMatrix(const vec4_t quaternion, float (*matrix)[4])
{
    matrix[0][0] = 1.0 - 2.0 * quaternion[1] * quaternion[1] - 2.0 * quaternion[2] * quaternion[2];
    matrix[1][0] = 2.0 * quaternion[0] * quaternion[1] + 2.0 * quaternion[3] * quaternion[2];
    matrix[2][0] = 2.0 * quaternion[0] * quaternion[2] - 2.0 * quaternion[3] * quaternion[1];

    matrix[0][1] = 2.0 * quaternion[0] * quaternion[1] - 2.0 * quaternion[3] * quaternion[2];
    matrix[1][1] = 1.0 - 2.0 * quaternion[0] * quaternion[0] - 2.0 * quaternion[2] * quaternion[2];
    matrix[2][1] = 2.0 * quaternion[1] * quaternion[2] + 2.0 * quaternion[3] * quaternion[0];

    matrix[0][2] = 2.0 * quaternion[0] * quaternion[2] + 2.0 * quaternion[3] * quaternion[1];
    matrix[1][2] = 2.0 * quaternion[1] * quaternion[2] - 2.0 * quaternion[3] * quaternion[0];
    matrix[2][2] = 1.0 - 2.0 * quaternion[0] * quaternion[0] - 2.0 * quaternion[1] * quaternion[1];
}

// @ 0x004F58E0 - spherical interpolation between quaternions p and q at t.
//
// ORIGINAL BEHAVIOR, preserved: if q is "backwards" (a > b), q is negated in place,
// and the opposite-quaternion branch only interpolates 3 of the 4 components of qt.
void QuaternionSlerp(const vec4_t p, vec4_t q, float t, vec4_t qt)
{
    int i;
    float omega, cosom, sinom;      // stored as float (in the slots of parameters p and q)
    double sclp, sclq;              // stay on the x87 stack
    double cosomX87, omegaX87;      // the 80-bit value the original uses before rounding

    // decides if one of the quaternions is backwards
    double a = 0;                   // the two accumulators stay on the x87 stack
    double b = 0;
    for (i = 0; i < 4; i++)
    {
        a += (p[i]-q[i])*(p[i]-q[i]);
        b += (p[i]+q[i])*(p[i]+q[i]);
    }
    if (a > b)
    {
        for (i = 0; i < 4; i++)
        {
            q[i] = -q[i];
        }
    }

    // Order of the sums of the binary (5.2: p[0]*q[0] first). The original stores cosom as float
    // (FST) but tests 1.0 + cosom with the value left in ST0; the next test and the acos
    // re-read the float.
    cosomX87 = q[2]*p[2] + q[1]*p[1] + q[3]*p[3] + p[0]*q[0];
    cosom = cosomX87;

    if ((1.0 + cosomX87) > 0.00000001)
    {
        if ((1.0 - cosom) > 0.00000001)
        {
            // Same thing with omega: stores the float, but the FSIN of sinom uses the value in ST0.
            omegaX87 = acos(cosom);
            omega = omegaX87;
            sinom = sin(omegaX87);
            sclp = sin((1.0 - t)*omega) / sinom;
            sclq = sin(t*omega) / sinom;
        }
        else
        {
            sclp = 1.0 - t;
            sclq = t;
        }
        for (i = 0; i < 4; i++)
        {
            qt[i] = sclp * p[i] + sclq * q[i];
        }
    }
    else
    {
        qt[0] = -p[1];
        qt[1] = p[0];
        qt[2] = -p[3];
        qt[3] = p[2];
        sclp = sin((1.0 - t) * 0.5 * Q_PI);
        sclq = sin(t * 0.5 * Q_PI);
        for (i = 0; i < 3; i++)
        {
            qt[i] = sclp * p[i] + sclq * qt[i];
        }
    }
}

// @ 0x004F5A60 - unit normal of the triangle. If the length is 0, it does NOT write to Normal.
//
// The coordinate differences are computed once: three the original stores as float on the stack
// (v3-v1 in y and x, v2-v1 in x) and three stay on the x87 stack; nx and ny go to float, nz and dot stay
// on the x87 stack. The sum of squares is in the binary's order (nz first).
void FaceNormalize(vec3_t v1, vec3_t v2, vec3_t v3, vec3_t Normal)
{
    float  y31, x31, x21;           // v3-v1 in y and x, v2-v1 in x: stored as float
    double y21, z31, z21;           // v2-v1 in y, v3-v1 in z, v2-v1 in z: stay on the x87 stack
    float  nx, ny;
    double nz;

    y21 = v2[1]-v1[1];
    z31 = v3[2]-v1[2];
    z21 = v2[2]-v1[2];
    y31 = v3[1]-v1[1];
    nx = y21 * z31 - y31 * z21;
    x31 = v3[0]-v1[0];
    x21 = v2[0]-v1[0];
    ny = z21 * x31 - z31 * x21;
    nz = x21 * y31 - x31 * y21;

    double dot = sqrt(nz*nz+ny*ny+nx*nx);

    // VC6 tests only the C3 bit (FCOM + TEST AH,0x40), which also lights up when dot is NaN: NaN
    // exits without writing, like zero. The "dot != dot" reproduces this in VS2022, which handles NaN correctly.
    if (dot == 0 || dot != dot) return;

    Normal[0] = (nx/dot);
    Normal[1] = (ny/dot);
    Normal[2] = (nz/dot);
}
