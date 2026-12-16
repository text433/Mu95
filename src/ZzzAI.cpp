// ZzzAI.cpp - movement and path of the characters. Module around 0x0043D060-0x0043ED80 of the
// 0.97d binary (starts right after CWsctlc, 0x0043D057: in 5.2 ZzzAI.cpp opens with
// CreateAngle, here CreateAngleEx 0x0043D060 in the 97d table, and has SetAction before InitPath). Why ZzzAI: in 5.2 InitPath (the same body: path->SetMapDimensions(256, 256,
// TerrainWall)) is in ZzzAI.cpp, and 5.2's OpenFont calls it at the same point (first line).
// Only the module NAME comes from 5.2. CalcFPS (0x0043ED80) is also from this module: 5.2 declares it in
// ZzzOpenglUtil.h, but DEFINES it in ZzzAI.cpp, together with DeltaT, FPS and WorldTime, right after the
// path functions; and in the binary its statics (0x05D9B454-0x05D9B478) are glued to
// path (0x05D9B458), FPS (0x05D9B45C) and WorldTime (0x05D9B46C) - the same .bss block.
//
// Ported in this file:
//   0x0043D060  CreateAngle             (5.2 name; CreateAngleEx in the 97d table; FUN_ in Ghidra)
//   0x0043D130  TurnAngle               (5.2 name; renamed in Ghidra) - 360 = 0x168; bug of the
//               initial step = iTheta preserved
//   0x0043D1C0  TurnAngle2              (5.2 name; FUN_ in Ghidra)
//   0x0043D380  FarAngle                (5.2 and 0.97k name; renamed in Ghidra)
//   0x0043D440  CalcAngle               (5.2 name; renamed in Ghidra) - 0.f (0x0054D580),
//               57.2957763671875f (0x0054D59C), 180 / 360; FPATAN, __ftol
//   0x0043D4B0  MoveHumming             (5.2 and 0.97k name; renamed in Ghidra)
//   0x0043D580  MovePosition            (5.2 and 0.97k name; FUN_ in Ghidra)
//   0x0043D5D0  Alpha                  (5.2 name, same point as MoveObject; FUN_ in Ghidra)
//   0x0043D690  MoveBoid                (5.2 name; renamed in Ghidra) - sizeof(OBJECT) 0x1BC,
//               400.f (0x0054D838) / 80.f (0x0054D860) = flock radius / separation radius, 0.f
//               (0x0054D580); calls CalcAngle 0x0043D440 and TurnAngle 0x0043D130 (this file), __ftol
//   0x0043D830  SetAction               (SetActionEx in the 97d table)
//   0x0043D8A0  LookAtTarget            (5.2 name; renamed in Ghidra)
//   0x0043D950  MoveHead                (5.2 and 0.97k name; renamed in Ghidra)
//   0x0043DA30  MovePath                (5.2 name; FUN_ in Ghidra)
//   0x0043E2E0  InitPath
//   0x0043E3F0  PathFinding2            (5.2 name; FUN_ in Ghidra)
//   0x0043E510  PATH::FindPath          (PATH_FindPath in Ghidra; 5.2 name)
//   0x0043ED40  PATH::AddClearPos       (PATH_AddClearPos in Ghidra; 5.2 name)
//   0x0043ED80  CalcFPS
//
// Globals: path 0x05D9B458 (PATH*), TerrainWall 0x0888AF90 (only the address in InitPath; the
// PathFinding2 reads bits 0x01 = safe zone and 0x02 of the tile, TW_SAFEZONE / TW_CHARACTER in 5.2).
// PathFinding2: calls PATH::FindPath 0x0043E510 (thiscall, 7 arguments; this file) and
// TERRAIN_INDEX_REPEAT 0x004F2050 (ZzzLodTerrain); PATH m_iNumPath +0x10, m_xPath +0x14, m_yPath
// +0x208 (500 bytes each); 15 = MAX_PATH_FIND of 5.2 (PathNum limit); Wall 2 / 4.
//
// FindPath / AddClearPos: PATH layout in structs.h; CBTree<int, int> (BaseCls.h: Add 0x0043EEB0,
// RemoveNode 0x004227B0, RemoveAll 0x0043EF70, GetCount 0x004222A0 via vtable 0x0054D824);
// g_ErrorReport 0x055C4C48 (Write 0x004053E0, CP949 format 0x005547E4); s_iDir 0x0055C4F8 (8
// pairs of int); 0.f (0x0054D580) in the zero-distance test. Constants: 0x743AA380 =
// MAX_INT_FORPATH; bits 1 / 2 / 4 of m_pbyClosed = INTESTLIST / TESTED / END; 0x20 = TW_ACTION;
// cost 5 straight / 7 diagonal; 500 / 50 = nodes tested with / without bErrorCheck; 500 = MAX_COUNT_PATH.
//
// CalcFPS: WorldTime
// 0x05D9B46C, DeltaT 0x005547E0, FPS 0x05D9B45C and the statics timeinit 0x05D9B470, frame
// 0x05D9B474, frame2 0x05D9B478, start 0x05D9B468, start2 0x05D9B464, current 0x05D9B454, last
// 0x05D9B460 (5.2 names).
//
// InitPath constants: 256 x 256 = the terrain size (m_iSize 0x10000); 1950000000
// (0x743AA380) = MAX_INT_FORPATH of 5.2, the "none closed" of m_iMinClosed; -1 in m_iMaxClosed.
// CalcFPS: 0.001 double (0x0054D890) and 0.001f float (0x0054D878, 0x3A83126F) = ms -> s; 2.0
// (0x0054D880) = FPS measurement window; 10 = minimum frames to restart the window;
// 0x38D1B718 = minimum DeltaT (0.1f / CLOCKS_PER_SEC of 5.2, one ULP above 0.0001f).
//
// CreateAngle / TurnAngle2: floats from .rdata 0.f (0x0054D580), 0.0001f (0x0054D850, the "almost zero"
// of absf), 90.f (0x0054D830), 180.f (0x0054D4EC), 270.f (0x0054D84C), 360.f (0x0054D854) and
// 57.2957763671875f (0x0054D848, radians -> degrees: 180 / pi with pi as a float, one ulp below the
// float closest to 180/pi, 57.29578018f - the binary's value stays). CreateAngle calls absf
// (0x0050D900, ZzzOpenglUtil). Both return the result in ST0 without rounding: double return.
//
// Alpha: OBJECT AlphaEnable (+0x161), AlphaTarget (+0x164), Alpha (+0x168), BlendMeshLight (+0x68);
// 0.05f (0x0054D85C) = fade step, 0.1f (0x0054D4F4) = smooth approach factor, 1.f / 0.f
// (0x0054D56C / 0x0054D580) = the limits.
//
// FarAngle: 0.f (0x0054D580), 180.f (0x0054D4EC), 360.f (0x0054D854). MoveHumming: 360.f
// (0x0054D854); calls CreateAngle, TurnAngle2 and VectorLength 0x004F51D0 (ZzzMathLib).
//
// MovePosition: calls AngleMatrix 0x004F5340 and VectorRotate 0x004F5640 (ZzzMathLib); no globals.
//
// MoveHead: OBJECT CurrentAction (+0x105), HeadTargetAngle (+0x34); CHARACTER +0x310 (TargetCharacter,
// TargetCharacter in 5.2); CharactersClient 0x08033C38 (pointer; stride 0x394); 0.f / 360.f in the
// normalization. Draws: rand() % 32 == 0 (1 in 32), % 128 - 64, % 48 - 16 (signed remainders).
// Calls LookAtTarget (0x0043D8A0, this file).
//
// LookAtTarget: OBJECT Position (+0x10), Angle[2] (+0x24), HeadTargetAngle (+0x34); 90.f (0x0054D830)
// = target behind, 50.f (0x0054D598) = head height added to the object's Z, 0.2f (0x0054D6DC) = vertical
// factor, 0.f / 360.f (0x0054D580 / 0x0054D854) in the normalization. Calls CreateAngle and FarAngle.
//
// SetAction: Models 0x05D9D3BC (pointer; BMD of 0xBC bytes, `Type * 47 * 4` at 0x0043D838).
// Actions 80 / 81 (0x50 / 0x51) go through even beyond NumActions; no name checked in 0.97d (5.2
// has, commented out at the same point, the PLAYER_FLY_RIDE / PLAYER_FLY_RIDE_WEAPON test).
//
// MovePath: CHARACTER CurrentPath (+0x354), Unknown355 (+0x355, CurrentPathFloat of 5.2), PathNum
// (+0x356), PathX / PathY (+0x357 / +0x366), PositionX / PositionY (+0x388 / +0x38C); OBJECT
// Position (+0x10), Angle[2] (+0x24). Spline weights 0.2265625f / 0.0234375f / 0.8671875f /
// 0.0703125f (0x0054D874 / 0x0054D870 / 0x0054D86C / 0x0054D868), 0.5625f (0x0054D864), 0.0625f
// (0x0054D6D4); 0.5f (0x0054D504) and 100.f (0x0054D4F0) = tile center in world units; 20.f
// (0x0054D4FC) = arrival distance for the sub-step; 45.f (0x0054D82C) = smooth turn limit. Calls
// CreateAngle, FarAngle and TurnAngle2 (this file).
//
// Names: ZzzAI.cpp / ZzzPath.h of 5.2 and Ghidra. Body: 0.97d binary.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Utilities/Log/ErrorReport.h"

// PATH::FindPath (names from ZzzPath.h of 5.2): bits of m_pbyClosed, step costs and the size of the
// path arrays.
#define PATH_INTESTLIST         0x01
#define PATH_TESTED             0x02
#define PATH_END                0x04
#define FACTOR_PATH_DIST        5       // straight step
#define FACTOR_PATH_DIST_DIAG   7       // diagonal step
#define MAX_COUNT_PATH          500     // m_xPath / m_yPath
#define TW_ACTION               0x20    // TerrainWall bit discounted in the new node test

// 0x005547E4 - format of the out-of-map index warning (CP949, "invalid position index";
// translation not checked), written byte by byte.
#define PATH_ERROR_INDEX        "\xC0\xDF\xB8\xF8\xB5\xC8 \xC0\xA7\xC4\xA1\xC0\xCE\xB5\xA6\xBD\xBA : %d \r\n"

// @ 0x0055C4F8 - the 8 directions (x, y) of 5.2, read from the .data of main.exe.
int PATH::s_iDir[8][2] =
{
    { -1, -1 }, { 0, -1 }, { 1, -1 },
    { -1,  0 },            { 1,  0 },
    { -1,  1 }, { 0,  1 }, { 1,  1 },
};

// @ 0x0043D060 - angle (degrees) from (x1, y1) to (x2, y2): 0 / 180 / 270 / 90 when one of the sides
// is almost zero, otherwise the converted arctangent, plus 180 with negative nx2.
//
// nx2 and ny2 go to float (FSTP in the argument slots, 0x0043D068 / 0x0043D079). From there
// on everything stays on the x87 stack until RET: the return is double.
//
// Comparisons (FCOMP + TEST AH,0x01, JZ = ordered ">="): all fire the "less" branch also
// with NaN - written as `x < k || x != x`. absf NaN enters the first special case.
//
// The arctangent is the FPATAN instruction (FLD1 / FPATAN on ny2/nx2, 0x0043D0F2); the port uses the CRT
// double atan, as ZzzMathLib does with FSIN / FCOS. The possible difference is 1 ulp of the
// double, before the caller's rounding to float.
//
// At 0x0043D10C-0x0043D112 the original also compares ny2 with 0.f, but the jump uses the status of nx2
// and the one of ny2 is never read (leftover from 5.2, which tests nx2 and ny2 in the four quadrants with the same
// result). The comparison with no effect is not written.
double CreateAngle(float x1, float y1, float x2, float y2)
{
    float nx2 = x2 - x1;
    float ny2 = y2 - y1;

    double Abs = absf(nx2);
    if (Abs < 0.0001f || Abs != Abs)
    {
        if (ny2 < 0.f || ny2 != ny2)
        {
            return 0.f;
        }
        return 180.f;
    }

    Abs = absf(ny2);
    if (Abs < 0.0001f || Abs != Abs)
    {
        if (nx2 < 0.f || nx2 != nx2)
        {
            return 270.f;
        }
        return 90.f;
    }

    double angle = atan((double)ny2 / nx2) * 57.2957763671875f + 90.f;
    if (nx2 < 0.f || nx2 != nx2)
    {
        angle += 180.f;
    }
    return angle;
}

// @ 0x0043D130 - turns the integer angle iTheta toward iHeading, at most maxTURN degrees, by the
// shorter side; returns the new angle in 0..359 (signed remainder, IDIV).
//
// ORIGINAL BUG preserved: with iTheta <= iHeading the step starts with the value of iTheta (VC6 put
// the uninitialized local in the slot of the first argument: MOV EAX,[ESP+0x14] at 0x0043D17B, with
// iTheta living in EBP), not with 0 as in 5.2. With iTheta < iHeading the second if overwrites;
// with iTheta == iHeading the function returns (2 * iTheta + 360) % 360, not iTheta.
int TurnAngle(int iTheta, int iHeading, int maxTURN)
{
    int iChange;
    int Diff  = iTheta - iHeading;
    int Delta = abs(Diff);

    if (iTheta > iHeading)
    {
        if (Delta < abs(iHeading - iTheta + 360))
        {
            iChange = -min(maxTURN, Delta);
        }
        else
        {
            iChange = min(maxTURN, Delta);
        }
    }
    else
    {
        iChange = iTheta;
    }

    if (iTheta < iHeading)
    {
        if (Delta < abs(Diff + 360))
        {
            iChange = min(maxTURN, Delta);
        }
        else
        {
            iChange = -min(maxTURN, Delta);
        }
    }

    return (iChange + iTheta + 360) % 360;
}

// @ 0x0043D1C0 - turns angle toward a, at most d degrees, by the shorter side; when it gets
// close it returns a. Both negative angles get 360 added only once (no loop nor modulo).
//
// Goes to float (FSTP): the 360 adjustments of angle and a (in the argument slots) and the candidate
// of each branch (angle - d below, 0x0043D21E; angle + d above, 0x0043D2CF). Stay on the x87 stack:
// the other step (angle + d below, angle - d above - returned like that, without rounding), angle
// +- 180, candidate +- 360 (recomputed at the return). Double return.
//
// Comparisons: TEST AH,0x01 with JZ = ordered ">=" (the "less" fires with NaN, written
// `x < k || x != x` or `!(x >= k)`); TEST AH,0x41 with JZ = ordered ">" (NaN never fires the ">").
// The two fallback tests of each branch (candidate with 0 / 360, and angle +- 180 with a) are done
// before the decision, with no effect besides the FPU exception flags.
double TurnAngle2(float angle, float a, float d)
{
    if (angle < 0.f || angle != angle)
    {
        angle += 360.f;
    }
    if (a < 0.f || a != a)
    {
        a += 360.f;
    }

    if (angle < 180.f || angle != angle)
    {
        float Candidate = angle - d;
        double Forward = (double)angle + d;
        if (!((double)a < Forward || a != a || Forward != Forward) && (double)angle + 180.f > a)
        {
            return Forward;
        }

        if (Candidate < 0.f || Candidate != Candidate)
        {
            if ((double)angle + 180.f > a)
            {
                return a;
            }
            if (!((double)Candidate + 360.f > a))
            {
                return a;
            }
            return (double)Candidate + 360.f;
        }
        if (!((double)angle + 180.f > a))
        {
            return Candidate;
        }
        if (!(a < Candidate || a != a || Candidate != Candidate))
        {
            return a;
        }
        return Candidate;
    }
    else
    {
        float Candidate = angle + d;
        double Backward = (double)angle - d;
        if (((double)a < Backward || a != a || Backward != Backward) && !((double)angle - 180.f > a))
        {
            return Backward;
        }

        if (Candidate < 360.f || Candidate != Candidate)
        {
            if ((double)angle - 180.f > a)
            {
                return Candidate;
            }
            if (a < Candidate || a != a || Candidate != Candidate)
            {
                return a;
            }
            return Candidate;
        }
        if (!((double)angle - 180.f > a))
        {
            return a;
        }
        if ((double)Candidate - 360.f > a)
        {
            return a;
        }
        return (double)Candidate - 360.f;
    }
}

// @ 0x0043D380 - how much is missing from angle1 to angle2, by the shorter side; with abs, the modulus. Both
// negative angles get 360 added only once, as in TurnAngle2.
//
// Go to float (FSTP in the argument slots): only the 360 adjustments. The difference, the thresholds
// angle1 +- 180 and the alternative sums stay on the x87 stack until RET: double return (the caller
// 0x00451C95 multiplies ST0 directly).
//
// Comparisons: TEST AH,0x01 with JZ (0x0043D38C, 0x0043D3AB, 0x0043D3D6, 0x0043D42E) = ordered ">=",
// the "less" fires also with NaN; TEST AH,0x41 (0x0043D3E7 with JZ, 0x0043D40A with JNZ) = ordered ">"
// which NaN never fires.
//
// The original compares the abs byte with 1 (`CMP byte ptr [ESP+0xC],0x1`), not with zero; with the port's
// bool (0 or 1) it comes to the same.
double FarAngle(float angle1, float angle2, bool abs)
{
    if (angle1 < 0.f || angle1 != angle1)
    {
        angle1 += 360.f;
    }
    if (angle2 < 0.f || angle2 != angle2)
    {
        angle2 += 360.f;
    }

    double Delta = (double)angle2 - angle1;
    if (angle1 < 180.f || angle1 != angle1)
    {
        if (!((double)angle1 + 180.f > angle2))
        {
            Delta = ((double)360.f - angle2) + angle1;
        }
    }
    else
    {
        if ((double)angle1 - 180.f > angle2)
        {
            Delta = ((double)360.f - angle1) + angle2;
        }
    }

    if (abs == true)
    {
        // FCOM 0.f + TEST AH,0x01 / JZ (0x0043D42E): NaN also flips the sign (FCHS).
        if (Delta < 0.f || Delta != Delta)
        {
            Delta = -Delta;
        }
    }
    return Delta;
}

// @ 0x0043D440 - integer angle (degrees, 0..359) from (PositionX, PositionY) to (TargetX, TargetY).
//
// Everything stays on the x87 stack until __ftol: dx and Grad are double. FLD1 + FPATAN = atan(Grad / 1.0) is an
// instruction, not CRT: double atan. The product by 57.2957763671875f (0x0054D59C, 180 / pi as float)
// goes straight to __ftol (truncates), without passing through float.
//
// Comparisons: FCOM 0.0f + TEST AH,0x40 fires with dx == 0 AND with NaN (C3 lights up on unordered);
// FCOMP + TEST AH,0x01 adds 180 with TargetX < PositionX AND with NaN. The VS2022 `<` / `==` gives false
// with NaN, hence the `x != x`. Remainders with IDIV (signed).
int CalcAngle(float PositionX, float PositionY, float TargetX, float TargetY)
{
    double dx = (double)TargetX - PositionX;
    double Grad;

    if (dx == 0.0 || dx != dx)
    {
        Grad = 0.0;
    }
    else
    {
        Grad = ((double)PositionY - TargetY) / dx;
    }

    int Angle = (int)(atan(Grad) * 57.2957763671875f);

    if (TargetX < PositionX || TargetX != TargetX || PositionX != PositionX)
    {
        Angle += 180;
    }

    if (Angle < 0)
    {
        Angle += 360;
    }

    return (360 - Angle) % 360;
}

// @ 0x0043D4B0 - turns Angle[2] (in the plane) and Angle[0] (in height) of Position toward
// TargetPosition, at most Turn degrees each, and returns the distance between the two points.
//
// Go to float (FSTP): the first target angle (in the TargetPosition slot), each component of
// Range, the horizontal distance (directly in the CreateAngle argument), 360 - CreateAngle and the two
// TurnAngle2. Stay on the x87 stack: the squares and the sum before FSQRT (0x0043D537; Range[1]
// squared first), and the VectorLength, returned in ST0 until RET: double return.
//
// Position[2] and TargetPosition[2] are copied (MOV, the float bits) after Range[0] and before
// Range[1] (0x0043D4F4-0x0043D4FE); the port copies at the same point. Angle[1] is not touched.
double MoveHumming(vec3_t Position, vec3_t Angle, vec3_t TargetPosition, float Turn)
{
    float TargetAngle = (float)CreateAngle(Position[0], Position[1], TargetPosition[0], TargetPosition[1]);
    Angle[2] = (float)TurnAngle2(Angle[2], TargetAngle, Turn);

    vec3_t Range;
    Range[0] = Position[0] - TargetPosition[0];
    float PositionZ = Position[2];
    float TargetZ = TargetPosition[2];
    Range[1] = Position[1] - TargetPosition[1];
    Range[2] = PositionZ - TargetZ;

    float Distance = (float)sqrt((double)Range[1] * Range[1] + (double)Range[0] * Range[0]);
    TargetAngle = (float)(360.f - CreateAngle(PositionZ, Distance, TargetZ, 0.f));
    Angle[0] = (float)TurnAngle2(Angle[0], TargetAngle, Turn);

    return VectorLength(Range);
}

// @ 0x0043D580 - adds to Position the Speed vector rotated by the Angle angles.
//
// Each component is FLD Velocity[i] + FADD Position[i] + FSTP float into Position[i] (0x0043D5AA-
// 0x0043D5C3), in the order X, Y, Z: one sum per component, rounded to 32 bits when stored.
void MovePosition(vec3_t Position, vec3_t Angle, vec3_t Speed)
{
    float Matrix[3][4];
    AngleMatrix(Angle, Matrix);
    vec3_t Velocity;
    VectorRotate(Speed, Matrix, Velocity);
    VectorAdd(Velocity, Position, Position);
}

// @ 0x0043D5D0 - takes the object's Alpha toward AlphaTarget: with AlphaEnable in steps of
// 0.05f (limited to 0..1), without it 10% of the difference per call. BlendMeshLight is never above
// Alpha.
//
// Comparisons (FCOMP + TEST AH): the first (0x0043D5EC, 0x41) sends NaN to the descent
// branch; the descent test (0x0043D62A, 0x01) and the limit at 0 (0x0043D649, 0x01) fire with
// NaN; the limit at 1 (0x0043D60B, 0x41) and the BlendMeshLight one (0x0043D67D, 0x41) do not.
void Alpha(OBJECT* o)
{
    if (o->AlphaEnable)
    {
        if (o->AlphaTarget > o->Alpha)
        {
            // FST (0x0043D5FD) stores the float, but the FCOMP with 1.f compares the sum still on the x87
            // stack, without rounding - hence double.
            double NewAlpha = (double)o->Alpha + 0.05f;
            o->Alpha = (float)NewAlpha;
            if (NewAlpha > 1.f)
            {
                o->Alpha = 1.f;
            }
        }
        else if (o->AlphaTarget < o->Alpha || o->AlphaTarget != o->AlphaTarget || o->Alpha != o->Alpha)
        {
            // Same (FST at 0x0043D63B, FCOMP with 0.f on the x87 stack).
            double NewAlpha = (double)o->Alpha - 0.05f;
            o->Alpha = (float)NewAlpha;
            if (NewAlpha < 0.f || NewAlpha != NewAlpha)
            {
                o->Alpha = 0.f;
            }
        }
    }
    else
    {
        // (AlphaTarget - Alpha) * 0.1f + Alpha, all on the x87 stack until the FSTP (0x0043D5DA-0x0043D66C).
        o->Alpha = (float)(((double)o->AlphaTarget - o->Alpha) * 0.1f + o->Alpha);
    }

    if (o->BlendMeshLight > o->Alpha)
    {
        o->BlendMeshLight = o->Alpha;
    }
}

// @ 0x0043D690 - turns object o (index i in Boids) according to the flock: adds up, for each living neighbor
// closer than 400, its direction (moving away when closer than 80) and turns Angle[2] toward the average, at
// most Gravity degrees (the Gravity of 5.2).
//
// x87: TargetX / TargetY stay on the stack the whole loop (double); TargetY only becomes float after the
// loop (0x0043D790), TargetX never. Distance is stored as float (0x0043D6F8), but the test with 400
// uses the register value and the one with 80 re-reads the float. ydist and pdist go through memory as float;
// dx, dy and xdist do not. Both tests (TEST AH,0x1 + JZ) also fire with NaN.
void MoveBoid(OBJECT* o, int i, OBJECT* Boids, int MAX)
{
    int    NumBirds = 0;
    double TargetX = 0.f;
    double TargetY = 0.f;

    for (int j = 0; j < MAX; j++)
    {
        OBJECT* t = &Boids[j];
        if (!t->Live)
        {
            continue;
        }
        if (j == i)
        {
            continue;
        }

        double dx = (double)o->Position[0] - t->Position[0];
        double dy = (double)o->Position[1] - t->Position[1];
        double DistanceX87 = sqrt(dy * dy + dx * dx);
        float  Distance = (float)DistanceX87;

        // 0x0043D6FC: FCOMP with the value still on the stack; NaN enters too.
        if (!(DistanceX87 < 400.f || DistanceX87 != DistanceX87))
        {
            continue;
        }

        double xdist = (double)t->Direction[0] - t->Position[0];
        float  ydist = t->Direction[1] - t->Position[1];

        // 0x0043D722: compares the stored float; NaN falls into the move-away branch.
        if (Distance < 80.f || Distance != Distance)
        {
            xdist = xdist - ((double)t->Direction[0] - o->Position[0]);
            ydist = (float)(ydist - ((double)t->Direction[1] - o->Position[1]));
        }
        else
        {
            xdist = xdist + ((double)t->Direction[0] - o->Position[0]);
            ydist = (float)(((double)t->Direction[1] - o->Position[1]) + ydist);
        }

        NumBirds++;
        float pdist = (float)sqrt((double)ydist * ydist + xdist * xdist);
        TargetX = TargetX + xdist / pdist;
        TargetY = TargetY + (double)ydist / pdist;
    }

    float TargetYf = (float)TargetY;
    if (NumBirds <= 0)
    {
        return;
    }

    float Num = (float)NumBirds;
    float tx = (float)(TargetX / Num + o->Position[0]);
    float ty = (float)((double)TargetYf / Num + o->Position[1]);

    // Binary order: ftol(Gravity), CalcAngle, ftol(Angle[2]), TurnAngle.
    int Gravity = (int)o->Gravity;
    int Angle = CalcAngle(o->Position[0], o->Position[1], tx, ty);
    int Theta = (int)o->Angle[2];
    o->Angle[2] = (float)TurnAngle(Theta, Angle, Gravity);
}

// @ 0x0043D830 - switches the object's animation: saves the current action and frame as previous and
// restarts from frame 0. Action outside the model (>= NumActions, signed) is ignored, except 80 and 81.
//
// Differs from 5.2: without the third parameter (bBlending); 2 arguments. The comparison with the current
// action is with the BYTE zero-extended (`AND ESI, 0xFF`); the stored action is the low byte.
void SetAction(OBJECT* o, int Action)
{
    BMD* b = &Models[o->Type];
    if (Action >= b->NumActions && Action != 81 && Action != 80)
    {
        return;
    }

    if (o->CurrentAction != Action)
    {
        o->PriorAction = o->CurrentAction;
        o->PriorAnimationFrame = o->AnimationFrame;
        o->CurrentAction = (BYTE)Action;
        o->AnimationFrame = 0.f;
    }
}

// @ 0x0043D8A0 - turns the head of o toward target tc: horizontally the difference between Angle[2] and the
// angle to tc, vertically the relative height (* 0.2f); both normalized once to 0..360.
// Target 90 degrees or more from the front zeroes the head; without a target (NULL), nothing changes.
//
// CreateAngle goes to float (FSTP in the tc argument slot, 0x0043D8C7); FarAngle stays on the x87
// stack until the FCOMP. The two comparisons (FCOMP + TEST AH,0x01 / JZ, 0x0043D8E6 / 0x0043D91B) fire
// the "less" also with NaN - written `x < k || x != x`. Each field goes to float at the FSTP; the sum of
// 50, the subtraction (tc.Z - (o.Z + 50), FSUBR) and the * 0.2f stay in x87 until stored.
void LookAtTarget(OBJECT* o, CHARACTER* tc)
{
    if (tc == NULL)
    {
        return;
    }

    float Angle = (float)CreateAngle(o->Position[0], o->Position[1], tc->Object.Position[0], tc->Object.Position[1]);
    double Far = FarAngle(o->Angle[2], Angle, true);
    if (Far < 90.f || Far != Far)
    {
        o->HeadTargetAngle[0] = o->Angle[2] - Angle;
        o->HeadTargetAngle[1] = (tc->Object.Position[2] - (o->Position[2] + 50.f)) * 0.2f;
        for (int i = 0; i < 2; i++)
        {
            if (o->HeadTargetAngle[i] < 0.f || o->HeadTargetAngle[i] != o->HeadTargetAngle[i])
            {
                o->HeadTargetAngle[i] += 360.f;
            }
        }
        return;
    }

    o->HeadTargetAngle[0] = 0.f;
    o->HeadTargetAngle[1] = 0.f;
}

// @ 0x0043D950 - chooses where the monster looks: standing still, once in a while (1 in 32) a random
// angle; walking with a target, LookAtTarget turns it toward the target; otherwise,
// forward. Dying (action 6), nothing changes.
//
// Raw actions: 0 = MONSTER01_STOP1; 2 and 6 = MONSTER01_WALK / MONSTER01_DIE in 5.2 (no name checked
// in 0.97d). The draws go to float by FILD (converted integer), the normalization by FSTP float.
//
// The target index (+0x310, TargetCharacter in 5.2) is compared only with -1 (word 0xFFFF) and sign-extended
// (MOVSX): another negative or one above the table is not barred - as in the original.
void MoveHead(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    if (o->CurrentAction == 6)
    {
        return;
    }

    if (o->CurrentAction == MONSTER01_STOP1)
    {
        if (rand() % 32 == 0)
        {
            o->HeadTargetAngle[0] = (float)(rand() % 128 - 64);
            o->HeadTargetAngle[1] = (float)(rand() % 48 - 16);
            for (int i = 0; i < 2; i++)
            {
                // FCOMP 0.f + TEST AH,0x01 / JZ (0x0043D9CF): NaN also gets the 360.
                if (o->HeadTargetAngle[i] < 0.f || o->HeadTargetAngle[i] != o->HeadTargetAngle[i])
                {
                    o->HeadTargetAngle[i] += 360.f;
                }
            }
        }
        return;
    }

    if (o->CurrentAction == 2 && c->TargetCharacter != -1)
    {
        LookAtTarget(o, &CharactersClient[c->TargetCharacter]);
        return;
    }

    o->HeadTargetAngle[0] = 0.f;
    o->HeadTargetAngle[1] = 0.f;
}

// @ 0x0043DA30 - walks one sub-step along the path: 4-point spline around the current node, 4
// sub-steps per node (Unknown355, the CurrentPathFloat of 5.2: 0..3). Returns true only when it reaches
// the last node IN THIS call; false if it was already at the end and in any other case.
//
// DELIBERATE DEVIATION (memory protection): the two stores of PositionX / PositionY (+0x388 /
// +0x38C), in the initial block (0x0043DA78-0x0043DD00) and in the end-of-path one (0x0043DF57-0x0043E1D3),
// go in the original through the g_ProtHash protection 0x055C4C20 (virtual Hash at +0x0C, probing with
// REPE CMPSB, "Hash table full!!! - GetIndex" in CErrorReport, 5-byte operator new,
// ProtHash584_Insert / _Find / _FindIndex 0x00403F70 / 0x004040D0 / 0x00404030, ProtHash4_Decrypt /
// _Encrypt 0x00409CF0 / 0x00422D70). The port stores directly. ProtHash4_Encrypt calls rand() 4 times
// (0x00422DC0): the original consumes 8 rand() per block, which the port does not consume - the port's
// rand() sequence advances less (same caveat as SetPlayerStop).
//
// Comparisons as in the binary: CurrentPath < PathNum as unsigned BYTE (JNC); the Path limits in
// signed int; Step > 3 on the already incremented and stored BYTE. CurrentPath and Step are read once
// (BL / CL) and reused.
//
// x87: x[] / y[] stored as float (FSTP); each cx / cy stays on the stack until the FSTP float, in the order
// of the instructions ((p2*k2 - p3*k3) + p1*k1) - p0*k0 (5.2 writes another order); the distance (dy^2
// first, FSQRT) does not go through memory: double. FarAngle stays in ST0 (compared without storing).
bool MovePath(CHARACTER* c, bool Turn)
{
    if (c->CurrentPath >= c->PathNum)
    {
        return false;
    }

    if (c->Unknown355 == 0)
    {
        int Path = c->CurrentPath + 1;
        if (Path > c->PathNum - 1)
        {
            Path = c->PathNum - 1;
        }

        // DELIBERATE DEVIATION (see the header): stored directly, without the protection.
        c->PositionX = c->PathX[Path];
        c->PositionY = c->PathY[Path];
    }

    BYTE CurrentPath = c->CurrentPath;

    float x[4];
    float y[4];
    int Path = CurrentPath - 1;
    for (int i = 0; i < 4; i++, Path++)
    {
        // Only the lower limit or only the upper one: Path itself is never clamped.
        int Index;
        if (Path < 0)
        {
            Index = 0;
        }
        else if (Path > c->PathNum - 1)
        {
            Index = c->PathNum - 1;
        }
        else
        {
            Index = Path;
        }
        // FILD of the zero-extended byte, FADD 0.5f, FMUL 100.f, FSTP float.
        x[i] = ((float)c->PathX[Index] + 0.5f) * 100.f;
        y[i] = ((float)c->PathY[Index] + 0.5f) * 100.f;
    }

    // Table 0x0043E270. No default (JA 0x0043DEDB with Step > 3): cx / cy would come out with the garbage of the
    // slots - latent bug of the original, unreachable as long as only this function stores Unknown355 (0..3).
    BYTE Step = c->Unknown355;
    float cx;
    float cy;
    switch (Step)
    {
    case 0:
        cx = (float)((((double)x[2] * 0.2265625f - (double)x[3] * 0.0234375f) + (double)x[1] * 0.8671875f) - (double)x[0] * 0.0703125f);
        cy = (float)((((double)y[2] * 0.2265625f - (double)y[3] * 0.0234375f) + (double)y[1] * 0.8671875f) - (double)y[0] * 0.0703125f);
        break;
    case 1:
        cx = (float)((((double)x[2] * 0.5625f - (double)x[3] * 0.0625f) + (double)x[1] * 0.5625f) - (double)x[0] * 0.0625f);
        cy = (float)((((double)y[2] * 0.5625f - (double)y[3] * 0.0625f) + (double)y[1] * 0.5625f) - (double)y[0] * 0.0625f);
        break;
    case 2:
        cx = (float)((((double)x[2] * 0.8671875f - (double)x[3] * 0.0703125f) + (double)x[1] * 0.2265625f) - (double)x[0] * 0.0234375f);
        cy = (float)((((double)y[2] * 0.8671875f - (double)y[3] * 0.0703125f) + (double)y[1] * 0.2265625f) - (double)y[0] * 0.0234375f);
        break;
    case 3:
        cx = x[2];
        cy = y[2];
        break;
    }

    double dx = (double)c->Object.Position[0] - cx;
    double dy = (double)c->Object.Position[1] - cy;
    double Distance = sqrt(dy * dy + dx * dx);

    // FCOMP 20.f + TEST AH,0x41 / JZ (0x0043DF04): only jumps with ordered Distance > 20; NaN advances.
    if (!(Distance > 20.0))
    {
        Step++;
        c->Unknown355 = Step;
        if (Step > 3)
        {
            c->CurrentPath = CurrentPath + 1;
            c->Unknown355 = 0;
            if ((int)c->CurrentPath >= c->PathNum - 1)
            {
                c->CurrentPath = c->PathNum - 1;

                // DELIBERATE DEVIATION (see the header): stored directly, without the protection.
                c->PositionX = c->PathX[c->CurrentPath];
                c->PositionY = c->PathY[c->CurrentPath];

                c->Object.Position[0] = cx;
                c->Object.Position[1] = cy;
                return true;
            }
        }
    }

    if (Turn)
    {
        float Angle = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1], cx, cy);
        double TargetAngle = FarAngle(c->Object.Angle[2], Angle, true);

        // FCOM 45.f + TEST AH,0x01 / JNZ (0x0043E22D): turns with < 45 and also with NaN.
        if (TargetAngle < 45.0 || TargetAngle != TargetAngle)
        {
            c->Object.Angle[2] = (float)TurnAngle2(c->Object.Angle[2], Angle, (float)(TargetAngle * 0.5f));
        }
        else
        {
            c->Object.Angle[2] = Angle;
        }
    }
    return false;
}

// @ 0x0043E2E0 - prepares the pathfinding for the 256x256 terrain: frees the buffers of a previous
// load, allocates the new ones and zeroes the closed ones.
//
// In 5.2 the body is path->SetMapDimensions(256, 256, TerrainWall), with Clear() inside; VC6
// embedded both, and the port writes them here, in instruction order. The first new uses the
// immediate 0x10000; the other three re-read m_iSize (`MOV EAX,[ESI+8]` / `SHL EAX,2`), and the ZeroMemory
// too. The pointers returned by new are not checked.
void InitPath(void)
{
    if (path->m_pbyClosed)
    {
        delete [] path->m_pbyClosed;
        path->m_pbyClosed = NULL;
    }
    if (path->m_piCostToStart)
    {
        delete [] path->m_piCostToStart;
        path->m_piCostToStart = NULL;
    }
    if (path->m_pxPrev)
    {
        delete [] path->m_pxPrev;
        path->m_pxPrev = NULL;
    }
    if (path->m_pyPrev)
    {
        delete [] path->m_pyPrev;
        path->m_pyPrev = NULL;
    }
    path->m_iMinClosed = MAX_INT_FORPATH;
    path->m_iMaxClosed = -1;

    path->m_iWidth = 256;
    path->m_iHeight = 256;
    path->m_pbyMap = TerrainWall;
    path->m_iSize = 256 * 256;

    path->m_pbyClosed = new BYTE[256 * 256];
    path->m_piCostToStart = new int[path->m_iSize];
    path->m_pxPrev = new int[path->m_iSize];
    path->m_pyPrev = new int[path->m_iSize];
    ZeroMemory(path->m_pbyClosed, path->m_iSize * sizeof(BYTE));
}

// @ 0x0043E3F0 - finds the path from (sx, sy) to (tx, ty) and copies it to Path (the character's path
// block, +0x354: +0 CurrentPath, +1 CurrentPathFloat in 5.2, +2 PathNum, +3 PathX[15],
// +0x12 PathY[15]). First with Wall 2 (TW_CHARACTER in 5.2) and bErrorCheck on; if it fails and the
// start or the target is in the safe zone (bit 0x01 of TerrainWall) and the target does not have bit 0x02,
// again with Wall 4 (TW_NOMOVE in 5.2) - otherwise again with 2 - and bErrorCheck off.
//
// ORIGINAL BEHAVIOR, preserved: PathNum = min(m_iNumPath, 15), but the copy starts at
// m_xPath / m_yPath + 500 - m_iNumPath, with m_iNumPath WITHOUT the limit (the GetPathX() of 5.2): with
// more than 15 steps it copies the FIRST 15 of the path. The loop re-reads Path[2] on each turn.
//
// Differs from 5.2: no iDefaultWall (Wall starts at 2) and no CryWolf test (the FindPath
// here has 7 arguments).
bool PathFinding2(int sx, int sy, int tx, int ty, BYTE* Path, float fDistance)
{
    int Wall = 2;

    bool Success = path->FindPath(sx, sy, tx, ty, true, Wall, fDistance);
    if (!Success)
    {
        // The 4 only goes through the register (EAX, 0x0043E46D); the local Wall stays 2. A single CALL
        // (0x0043E48A) for both cases; path re-read before it.
        int RetryWall = Wall;
        if ((TerrainWall[TERRAIN_INDEX_REPEAT(sx, sy)] & 0x01) == 0x01 ||
            (TerrainWall[TERRAIN_INDEX_REPEAT(tx, ty)] & 0x01) == 0x01)
        {
            if ((TerrainWall[TERRAIN_INDEX_REPEAT(tx, ty)] & 0x02) != 0x02)
                RetryWall = 4;
        }
        Success = path->FindPath(sx, sy, tx, ty, false, RetryWall, fDistance);
        if (!Success)
            return false;
    }

    int PathNum = path->m_iNumPath;
    if (PathNum >= 15)
        PathNum = 15;
    else if (PathNum <= 1)
        return false;

    Path[2] = (BYTE)PathNum;
    BYTE* x = path->m_xPath + 500 - path->m_iNumPath;
    BYTE* y = path->m_yPath + 500 - path->m_iNumPath;
    if ((BYTE)PathNum != 0)     // JBE: never 0 here
    {
        for (int i = 0; i < Path[2]; i++)
        {
            Path[3 + i] = x[i];
            Path[0x12 + i] = y[i];
        }
    }
    Path[0] = 0;
    Path[1] = 0;
    return true;
}

// @ 0x0043E510 - A* on the m_iWidth x m_iHeight grid from (xStart, yStart) to (xEnd, yEnd); the path
// ends up in m_xPath / m_yPath, back to front, with m_iNumPath steps. With bErrorCheck: up to 500
// nodes and only the target will do; without: up to 50 nodes and, if it does not arrive, the path goes to the node nearest the target.
//
// The binary embeds the 5.2 methods (Init, SetEndNodes, GetNewNodeToTest,
// CalculateCostToStartAddition, EstimateCostToGoal, GeneratePath, AddClearPos at four points
// and RemoveAll at two); the port writes them in the body, where the binary has them. Really called:
// AddClearPos (only in SetEndNodes), CBTree Add / RemoveNode / GetCount (virtual) and RemoveAll (only at the
// end with bErrorCheck); in the other two RemoveAll the port calls the method (same effect).
//
// Differs from 5.2: no Value argument (nor the m_pbyMap[iEndIndex] = 0); BYTE map; in the test of the
// new node only TW_ACTION (0x20) is discounted (no TW_HEIGHT / TW_CAMERA_UP); the root of SetEndNodes
// is not rounded to float (FSQRT compared directly with the float).
//
// ORIGINAL BEHAVIOR, preserved:
// - zero distance: reads m_pbyMap[iEndIndex] (with bErrorCheck) and stores m_pbyClosed[iEndIndex] = END
//   BEFORE the index range test;
// - initial node and new nodes: Add and `|= INTESTLIST` BEFORE the range test, and the `return false` of the
//   range exits WITHOUT emptying m_btOpenNodes (the nodes stay until a later RemoveAll);
// - GeneratePath with 500 steps without reaching the start: false with m_iNumPath = 500.
//
// x87: (1) `FLD 0.f / FCOMP fDistance / TEST AH,0x40`: the zero distance branch fires with
// equality AND with NaN. (2) `FILD / FSQRT / FCOMP float / TEST AH,0x01`: the root stays in the register
// (double here: the FPU runs at 53 bits on both sides) and enters with "less" or unordered. (3)
// iDistance = (int)fDistance via _ftol (truncates).
bool PATH::FindPath(int xStart, int yStart, int xEnd, int yEnd, bool bErrorCheck, int iWall, float fDistance)
{
    // embedded Init()
    if (m_iMinClosed != MAX_INT_FORPATH)
    {
        ZeroMemory(&(m_pbyClosed[m_iMinClosed]), (m_iMaxClosed - m_iMinClosed + 1) * sizeof(BYTE));
        m_iMinClosed = MAX_INT_FORPATH;
        m_iMaxClosed = -1;
    }

    if (xStart == 0 || yStart == 0)
    {
        return false;
    }

    if (0.0f == fDistance || fDistance != fDistance)    // TEST AH,0x40: NaN also falls here
    {
        int iEndIndex = m_iWidth * yEnd + xEnd;
        if (bErrorCheck && iWall <= m_pbyMap[iEndIndex] && (m_pbyMap[iEndIndex] & TW_ACTION) != TW_ACTION)
        {
            return false;
        }

        m_pbyClosed[iEndIndex] = PATH_END;      // before the range test (original)
        if (iEndIndex < 0 || iEndIndex >= m_iSize)
        {
            return false;
        }
        m_iMinClosed = min(iEndIndex, m_iMinClosed);    // embedded AddClearPos
        m_iMaxClosed = max(iEndIndex, m_iMaxClosed);
    }
    else
    {
        // embedded SetEndNodes(bErrorCheck, iWall, xEnd, yEnd, fDistance)
        int iDistance = (int)fDistance;
        for (int j = -iDistance; j <= iDistance; j++)
        {
            int xRange = iDistance - abs(j);
            for (int i = -xRange; i <= 0; i++)
            {
                int iEndIndex = (yEnd + j) * m_iWidth + i + xEnd;
                if (iEndIndex >= 0 && iEndIndex < m_iSize)
                {
                    if (!(bErrorCheck && iWall <= m_pbyMap[iEndIndex]))
                    {
                        m_pbyClosed[iEndIndex] = PATH_END;
                        AddClearPos(iEndIndex);
                    }
                }
                else
                {
                    g_ErrorReport.Write(PATH_ERROR_INDEX, iEndIndex);
                }

                iEndIndex = (yEnd + j) * m_iWidth - i + xEnd;
                if (iEndIndex >= 0 && iEndIndex < m_iSize)
                {
                    if (!(bErrorCheck && iWall <= m_pbyMap[iEndIndex]))
                    {
                        m_pbyClosed[iEndIndex] = PATH_END;
                        AddClearPos(iEndIndex);
                    }
                }
                else
                {
                    g_ErrorReport.Write(PATH_ERROR_INDEX, iEndIndex);
                }
            }

            for (int i = -iDistance; i < -xRange; i++)
            {
                // The root stays in the register (FSQRT): double, without the (float) of 5.2. The `!(>=)`
                // also enters with unordered (TEST AH,0x01 / JZ).
                double Distance = sqrt((double)(i * i + j * j));
                if (!(Distance >= fDistance))
                {
                    int iEndIndex = (yEnd + j) * m_iWidth + i + xEnd;
                    if (iEndIndex >= 0 && iEndIndex < m_iSize)
                    {
                        if (!(bErrorCheck && iWall <= m_pbyMap[iEndIndex]))
                        {
                            m_pbyClosed[iEndIndex] = PATH_END;
                            AddClearPos(iEndIndex);
                        }
                    }
                    else
                    {
                        g_ErrorReport.Write(PATH_ERROR_INDEX, iEndIndex);
                    }

                    iEndIndex = (yEnd + j) * m_iWidth - i + xEnd;
                    if (iEndIndex >= 0 && iEndIndex < m_iSize)
                    {
                        if (!(bErrorCheck && iWall <= m_pbyMap[iEndIndex]))
                        {
                            m_pbyClosed[iEndIndex] = PATH_END;
                            AddClearPos(iEndIndex);
                        }
                    }
                    else
                    {
                        g_ErrorReport.Write(PATH_ERROR_INDEX, iEndIndex);
                    }
                }
            }
        }
    }

    int iCostToGoalOfNearest = MAX_INT_FORPATH;
    int xNearest = xStart;
    int yNearest = yStart;

    int iStartIndex = m_iWidth * yStart + xStart;
    m_btOpenNodes.Add(iStartIndex, 0);
    m_pbyClosed[iStartIndex] |= PATH_INTESTLIST;    // before the range test (original)
    if (iStartIndex < 0 || iStartIndex >= m_iSize)
    {
        return false;                               // without emptying m_btOpenNodes (original)
    }
    m_iMinClosed = min(iStartIndex, m_iMinClosed);  // embedded AddClearPos
    m_iMaxClosed = max(iStartIndex, m_iMaxClosed);

    int iMaxCount = bErrorCheck ? 500 : 50;
    for (int iCheckCount = iMaxCount; 0 < m_btOpenNodes.GetCount() && iCheckCount > 0; --iCheckCount)
    {
        // embedded GetNewNodeToTest(): the leftmost node (lowest cost)
        CBNode<int, int>* pResult = NULL;
        CBNode<int, int>* pNode = m_btOpenNodes.FindHead();
        while (pNode)
        {
            pResult = pNode;
            pNode = m_btOpenNodes.GetLeft(pNode);
        }
        int iIndex = m_btOpenNodes.RemoveNode(pResult);

        int xTest = iIndex % m_iWidth;              // signed IDIV
        int yTest = iIndex / m_iWidth;

        m_piCostToStart[iIndex] = (iCheckCount == iMaxCount) ? 0 : MAX_INT_FORPATH;
        for (int i = 0; i < 8; i++)
        {
            int xNear = s_iDir[i][0] + xTest;
            int yNear = s_iDir[i][1] + yTest;
            if (!(xNear >= 0 && yNear >= 0 && xNear < m_iWidth && yNear < m_iHeight))
            {
                continue;
            }
            int iNearIndex = m_iWidth * yNear + xNear;
            if (PATH_TESTED & m_pbyClosed[iNearIndex])
            {
                // embedded CalculateCostToStartAddition
                int iNewCost = m_piCostToStart[iNearIndex] + ((s_iDir[i][0] == 0 || s_iDir[i][1] == 0) ? FACTOR_PATH_DIST : FACTOR_PATH_DIST_DIAG);
                if (iNewCost < m_piCostToStart[iIndex])
                {
                    m_piCostToStart[iIndex] = iNewCost;
                    m_pxPrev[iIndex] = xNear;
                    m_pyPrev[iIndex] = yNear;
                }
            }
        }
        m_pbyClosed[iIndex] |= PATH_TESTED;

        if (PATH_END & m_pbyClosed[iIndex])
        {
            m_btOpenNodes.RemoveAll();      // embedded in the binary

            // embedded GeneratePath(xStart, yStart, xTest, yTest)
            int xCurrent = xTest;
            int yCurrent = yTest;
            for (m_iNumPath = 0; m_iNumPath < MAX_COUNT_PATH; m_iNumPath++)
            {
                m_xPath[(MAX_COUNT_PATH - 1) - m_iNumPath] = (BYTE)xCurrent;
                m_yPath[(MAX_COUNT_PATH - 1) - m_iNumPath] = (BYTE)yCurrent;

                if (xCurrent == xStart && yCurrent == yStart)
                {
                    m_iNumPath++;
                    return true;
                }

                int iCurrentIndex = yCurrent * m_iWidth + xCurrent;
                xCurrent = m_pxPrev[iCurrentIndex];
                yCurrent = m_pyPrev[iCurrentIndex];
            }
            return false;
        }

        for (int i = 0; i < 8; i++)
        {
            int xNew = s_iDir[i][0] + xTest;
            int yNew = s_iDir[i][1] + yTest;
            if (!(xNew >= 0 && yNew >= 0 && xNew < m_iWidth && yNew < m_iHeight))
            {
                continue;
            }
            int iNewIndex = m_iWidth * yNew + xNew;
            int byMapAttribute = m_pbyMap[iNewIndex];

            if ((byMapAttribute & TW_ACTION) == TW_ACTION)
                byMapAttribute -= TW_ACTION;

            if (!(PATH_INTESTLIST & m_pbyClosed[iNewIndex]) && iWall > byMapAttribute)
            {
                // embedded EstimateCostToGoal(xEnd, yEnd, xNew, yNew). VC6 computes
                // (15 * |dx - dy| + 21 * min + 3) / 4 (signed division) - the same value.
                int xDist = abs(xNew - xEnd);
                int yDist = abs(yNew - yEnd);
                if (xDist == 1 && yDist == 1)
                {
                    yDist = 0;
                }
                int iNewCost = m_piCostToStart[iIndex] + (abs(xDist - yDist) * FACTOR_PATH_DIST + min(xDist, yDist) * FACTOR_PATH_DIST_DIAG + 1) * 3 / 4;

                m_btOpenNodes.Add(iNewIndex, iNewCost);
                m_pbyClosed[iNewIndex] |= PATH_INTESTLIST;  // before the range test (original)
                if (iNewIndex < 0 || iNewIndex >= m_iSize)
                {
                    return false;                           // without emptying m_btOpenNodes (original)
                }
                m_iMinClosed = min(iNewIndex, m_iMinClosed);    // embedded AddClearPos
                m_iMaxClosed = max(iNewIndex, m_iMaxClosed);
                m_pxPrev[iNewIndex] = xTest;
                m_pyPrev[iNewIndex] = yTest;
            }
        }

        if (!bErrorCheck)
        {
            // embedded EstimateCostToGoal(xEnd, yEnd, xTest, yTest)
            int xDist = abs(xTest - xEnd);
            int yDist = abs(yTest - yEnd);
            if (xDist == 1 && yDist == 1)
            {
                yDist = 0;
            }
            int iCostToGoal = (abs(xDist - yDist) * FACTOR_PATH_DIST + min(xDist, yDist) * FACTOR_PATH_DIST_DIAG + 1) * 3 / 4;
            if (iCostToGoal < iCostToGoalOfNearest)
            {
                iCostToGoalOfNearest = iCostToGoal;
                xNearest = xTest;
                yNearest = yTest;
            }
        }
    }

    if (!bErrorCheck)
    {
        m_btOpenNodes.RemoveAll();          // embedded in the binary

        // embedded GeneratePath(xStart, yStart, xNearest, yNearest)
        int xCurrent = xNearest;
        int yCurrent = yNearest;
        for (m_iNumPath = 0; m_iNumPath < MAX_COUNT_PATH; m_iNumPath++)
        {
            m_xPath[(MAX_COUNT_PATH - 1) - m_iNumPath] = (BYTE)xCurrent;
            m_yPath[(MAX_COUNT_PATH - 1) - m_iNumPath] = (BYTE)yCurrent;

            if (xCurrent == xStart && yCurrent == yStart)
            {
                m_iNumPath++;
                return true;
            }

            int iCurrentIndex = yCurrent * m_iWidth + xCurrent;
            xCurrent = m_pxPrev[iCurrentIndex];
            yCurrent = m_pyPrev[iCurrentIndex];
        }
        return false;
    }

    m_btOpenNodes.RemoveAll();              // CALL 0x0043EF70

    return false;
}

// @ 0x0043ED40 - stores iIndex in the range [m_iMinClosed, m_iMaxClosed] that Init clears; false outside
// [0, m_iSize). Both stores always happen.
bool PATH::AddClearPos(int iIndex)
{
    if (iIndex < 0 || iIndex >= m_iSize)
    {
        return false;
    }

    m_iMinClosed = min(iIndex, m_iMinClosed);
    m_iMaxClosed = max(iIndex, m_iMaxClosed);

    return true;
}

// @ 0x0043ED80 - frame clock: WorldTime in ms, DeltaT in seconds since the previous frame and
// FPS measured in a window that restarts every 2 s (with more than 10 frames).
//
// Differs from 5.2: no difTime nor the CalcSkillDelay at the end. The computations in seconds are
// MULTIPLICATION by 0.001 (double in dif, float in DeltaT), not division by CLOCKS_PER_SEC: the
// roundings are different, so the port writes the product. dif and rv stay on the x87 stack
// (rv is only stored as double in the frame): double. The time difference goes to the FPU with FILD
// dword - integer, without rounding to float before the product (with the zeroed last of the first
// turn it exceeds 2^24 ms).
void CalcFPS(void)
{
    static int timeinit = 0;        // 0x05D9B470
    static int start;               // 0x05D9B468
    static int start2;              // 0x05D9B464
    static int current;             // 0x05D9B454
    static int last;                // 0x05D9B460
    static int frame = 0;           // 0x05D9B474
    static int frame2 = 0;          // 0x05D9B478

    if (!timeinit)
    {
        frame = 0;
        start = timeGetTime();
        timeinit = 1;
    }
    frame++;
    frame2++;

    // timeGetTime is a DWORD: FILD qword with the high part zeroed (unsigned).
    WorldTime = (float)timeGetTime();
    current = timeGetTime();

    double dif = (double)(current - start) * 0.001;
    double rv = (dif) ? (double)frame / dif : -1.0;
    if (dif > 2.0 && frame > 10)
    {
        start = start2;
        frame = frame2;
        start2 = timeGetTime();
        frame2 = 0;
    }

    DeltaT = (float)((double)(current - last) * 0.001f);
    if (current == last)
    {
        DeltaT = 1.00000005e-4f;    // 0x38D1B718 (0.1f / CLOCKS_PER_SEC in 5.2)
    }

    last = current;
    FPS = (float)rv;
}
