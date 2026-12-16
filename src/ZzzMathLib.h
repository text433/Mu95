// ZzzMathLib.h - vector types and macros. Module around 0x004F5340 of the 0.97d binary.
// The functions from 0x004F51D0 to 0x004F5A60 are in ZzzMathLib.cpp.
//
// The macros do not exist as a function in the binary: they appear inlined (e.g. 0x00404B70).
// Names: ZzzMathLib.h from 5.2.
#pragma once

typedef float vec_t;
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];        // 0x10-byte quaternion (0x0040BE20)

// FLOAT, not double: FixupSMD (0x0040B528) multiplies by 0x42652EE0, which is 180.f / Q_PI
// rounded to float; with a double Q_PI the constant would be 0x42652EE1.
#define Q_PI    3.14159265358979323846f

#define DotProduct(x,y) ((x)[0]*(y)[0]+(x)[1]*(y)[1]+(x)[2]*(y)[2])
#define VectorAdd(a,b,c) {(c)[0]=(a)[0]+(b)[0];(c)[1]=(a)[1]+(b)[1];(c)[2]=(a)[2]+(b)[2];}
#define VectorSubtract(a,b,c) {(c)[0]=(a)[0]-(b)[0];(c)[1]=(a)[1]-(b)[1];(c)[2]=(a)[2]-(b)[2];}
#define VectorCopy(a,b) {(b)[0]=(a)[0];(b)[1]=(a)[1];(b)[2]=(a)[2];}
#define VectorScale(a,b,c) {(c)[0]=(b)*(a)[0];(c)[1]=(b)*(a)[1];(c)[2]=(b)*(a)[2];}
#define Vector(a,b,c,d) {(d)[0]=a;(d)[1]=b;(d)[2]=c;}

// @ 0x004F51D0 - vector length (root of the sum of squares).
// double, and not the float of 5.2: the original returns the FSQRT in ST0 without rounding (ZzzMathLib.cpp).
double VectorLength(const vec3_t v);

// @ 0x004F5340 - 3x4 rotation matrix from angles in degrees.
void AngleMatrix(const vec3_t angles, float matrix[3][4]);

// @ 0x004F5640 - applies the 3x3 part of the matrix to the vector.
void VectorRotate(const vec3_t in1, const float in2[3][4], vec3_t out);

// @ 0x004F52F0 - divides the vector by its length and returns the length (0 and the vector untouched if
// the length is 0). double for the same reason as VectorLength.
double VectorNormalize(vec3_t v);

// @ 0x004F5270 - vc = va + scale * vb.
void VectorMA(vec3_t va, float scale, vec3_t vb, vec3_t vc);

// @ 0x004F52B0 - cross product v1 x v2.
void CrossProduct(vec3_t v1, vec3_t v2, vec3_t cross);

// @ 0x004F5A60 - unit normal of the triangle. If the area is 0, does NOT write to Normal.
void FaceNormalize(vec3_t v1, vec3_t v2, vec3_t v3, vec3_t Normal);

// @ 0x004F5420 - the inverse (transpose) of the AngleMatrix matrix.
void AngleIMatrix(const vec3_t angles, float matrix[3][4]);

// @ 0x004F5500 - out = in1 * in2 (3x4 matrices).
void R_ConcatTransforms(const float in1[3][4], const float in2[3][4], float out[3][4]);

// @ 0x004F5700 - applies the 3x4 matrix to the point (rotation + translation).
void VectorTransform(const vec3_t in1, const float in2[3][4], vec3_t out);

// @ 0x004F5760 - quaternion from angles in radians.
void AngleQuaternion(const vec3_t angles, vec4_t quaternion);

// @ 0x004F56A0 - applies the transpose of the 3x3 part of the matrix to the vector (inverse rotation).
void VectorIRotate(const vec3_t in1, const float in2[3][4], vec3_t out);

// @ 0x004F5800 - 3x3 part of the quaternion's rotation matrix (column 3 is not touched).
void QuaternionMatrix(const vec4_t quaternion, float (*matrix)[4]);

// @ 0x004F58E0 - spherical interpolation from p to q at t. May negate q in place.
void QuaternionSlerp(const vec4_t p, vec4_t q, float t, vec4_t qt);
