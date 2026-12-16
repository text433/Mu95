// ZzzEffectParticle.cpp - particles (Particles). Module of the 0.97d binary with CreateParticle
// 0x004731A0, MoveParticles 0x00474EA0 and RenderParticles 0x004769A0 - the same sequence as
// 5.2's ZzzEffectParticle.cpp, hence the name. Then comes ZzzEffectPoint (RenderPoints 0x004770D0)
// and ZzzEffectSprite (0x00477370).
//
// Ported in this file:
//   0x004730F0  HandPosition (5.2 name; FUN_ in Ghidra and in port 0.97k)
//   0x004731A0  CreateParticle (Ghidra and 5.2 name) - returns the entry index (int)
//   0x00474EA0  MoveParticles (Ghidra and 5.2 name)
//   0x004769A0  RenderParticles (Ghidra and 5.2 name)
//
// CreateParticle - calls: rand 0x0053D633 (CRT), __ftol 0x0053D6A8 (CRT), AngleMatrix 0x004F5340,
// VectorRotate 0x004F5640, MovePosition 0x0043D580 (ZzzAI), PlayBuffer
// 0x00404A60 (sound 44), HandPosition 0x004730F0 (this file). Globals: Particles 0x08033C58 (the loop goes up to
// 0x08085CD8 with JL = MAX_PARTICLES 3000, the same as RenderParticles), WorldTime 0x05D9B46C.
// Floats from .rdata: 10.f (0x0054D488), 50.f (0x0054D598), 0.01f (0x0054D594 / 0x0054D4F8), 0.1f
// (0x0054D4F4 / 0x0054D9F0), -0.1f (0x0054D9BC), 0.001f (0x0054D878), 135.f (0x0054D92C), 3.f
// (0x0054D540), 260.f (0x0054DAB0), 0.5f (0x0054D504), 0.008f (0x0054DAAC), 1.5f (0x0054D8DC),
// 190.f (0x0054D968), -0.3f (0x0054D9B4), 0.15f (0x0054D924), 1/15 (0x0054DA38), 0.002f
// (0x0054D8CC), 0.3f (0x0054D8A0), 0.7f (0x0054D918), 0.05f (0x0054D85C), 0.005f (0x0054DAA8),
// 0.8f (0x0054D530), 0.03f (0x0054D900), 1.f (0x0054D56C), 5.f (0x0054D6C8), 4.f (0x0054D6B0),
// 0.4f (0x0054D89C), 0.2f (0x0054D6DC), 0.02f (0x0054D904). Float immediates stored directly:
// 2.f, 1.f, 0.1f, 1.8f, 30.f, 0.15f, 0.8f, 10.f, 45.f, 4.f, 315.f, 1.2f, 0.25f, 0.2f, 0.5f, -50.f,
// 3.f, 15.f.
//
// Calls of MoveParticles: MovePosition 0x0043D580 (ZzzAI), BMD::TransformPosition
// 0x0043F9B0, RequestTerrainHeight 0x004F2A90 and AddTerrainLight 0x004F2C50 (ZzzLodTerrain),
// AngleMatrix 0x004F5340 / VectorRotate 0x004F5640 (ZzzMathLib), HandPosition 0x004730F0 (this
// file: reads the Target, puts the owner's Position in the model's BodyOrigin and calls TransformPosition
// on the particle's Position), rand 0x0053D633, _ftol 0x0053D6A8 (the `(int)` of floats).
//
// Globals of MoveParticles: g_vParticleWind 0x0817F460 and g_vParticleWindVelo 0x0817F46C (vec3_t, only
// [0] and [1] move; the wind's [2] is read in type 0x47E); Particles 0x08033C58 (the loop walks the
// index up to 0xBB8 = MAX_PARTICLES, the same limit as RenderParticles); Models 0x05D9D3BC;
// PrimaryTerrainLight 0x086CA928; WorldTime 0x05D9B46C; Bitmaps[].Height 0x088A6FE4.
//
// Constants of MoveParticles: the switch is on Type, the texture, as in RenderParticles. Binary
// dispatch: tree comparisons up to 0x4C4; 0x498..0x4A5 by SUB/DEC; 0x4A7..0x4C0 by the index table
// 0x004767E8 / jumps 0x004767C8; 0x4C5..0x598 by the index table 0x004768B8 / jumps
// 0x00476870. SubType by table: 0x498 (0x004767B8, 0..3), 0x4AB/0x4AD (0x00476804, 0..10), 0x4B0
// (0x00476830, SubType - 1 = 0..4), 0x4C4 (0x00476844, 0..10), 0x4F4 (0x0047698C, SubType - 1 =
// 0..4). The odd floats of .rdata go with 9 digits (enough to give the same float):
// 0.740740716f (0x0054DB28, the 1 / 1.35f), 0.0111111114f (0x0054DB18), 0.0416666679f (0x0054DAE8),
// 0.00174532924f (0x0054DAF8, pi / 1800), 0.313725501f / 0.394901961f / 0.470588237f (0x0054DB00 /
// 04 / 08), 0.980392158f / 0.614509821f (0x0054DAE0 / DC), 0.909090877f (0x0054DAD8, the 1 / 1.1f),
// 0.174532920f (0x0054DAD0, pi / 18), 0.0872664601f (0x0054DAC8, pi / 36), 0.222222224f (0x0054DAC4),
// 0.87266463f (0x0054DAC0, pi / 3.6), 0.166666672f (0x0054DA20), 0.000400000019f (0x0054DB24, the
// 0.001f * 0.4f of 5.2 - one ulp above 0.0004f). Light of 0x4C4 SubType 6 stored by
// bits: 0x3EB851EC (0.36f), 0x3E99999A (0.3f), 0x3E75C290 (0.240000010f - one ulp ABOVE 0.24f).
//
// RenderParticles - calls: EnableAlphaBlend 0x0050C610, EnableAlphaTest 0x0050C580, EnableAlphaBlendMinus
// 0x0050C690; RenderSprite(Texture, ...) 0x0050CC10 (ZzzOpenglUtil, not yet ported).
//
// Globals: Particles 0x08033C58 (PARTICLE[3000], stride 0x70; the loop walks with the pointer on Frame,
// +0x44, from 0x08033C9C to 0x08085D1C); Bitmaps 0x088A6FC0 (stride 0x38: Width 0x088A6FE0, Height
// 0x088A6FE4, Components 0x088A6FE8, read as byte); WorldTime 0x05D9B46C.
//
// Constants: the switch is on Type (the texture), 0x4A6..0x597 (1190..1431; index table at
// 0x00476F68, jumps at 0x00476F30). The BITMAP_* names of 5.2 were not checked against the
// 0.97d numbering: the types stay raw. Components == 3 (no alpha) -> EnableAlphaBlend.
// 0.25f (0x0054D8C8) / 0.5f (0x0054D504): step of the 4 x 1, 4 x 4 and 2 x 2 atlases; 0.005f (0x0054D930)
// and 0.24f (0x3E75C28F): margin and cell size of the 4 x 4 / 3 x 3 atlases; 0.3f (0x0054D8A0),
// 0.11f / 0.99f (0x3DE147AE / 0x3F7D70A4) of type 0x597; 0.1f (0x0054D4F4) and 0.001f (0x0054D500)
// of the trail of type 0x4DF; +-0.02f (0x0054D904 / 0x0054DABC) of the spin of type 0x4F4.
//
// SpdMu97x graft points (rendergate, interp): CreateParticle prologue 0x004731A0 and MainScene.

#include "stdafx.h"
#include "Sound/DSPlaySound.h"
#include "ZzzBMD.h"

// @ 0x004730F0 - puts the particle on the Hero's hand bone, over the owner's model: the owner's Position
// becomes the model's BodyOrigin and TransformPosition stores the point in o->Position.
//
// The bone comes from the Hero (Weapon[SubType % 2].LinkBone, 0x00473174), the owner's matrix (o->Target) -
// as in 5.2. SubType % 2 is the SIGNED remainder (AND 0x80000001 / JNS / DEC / OR / INC): negative odd
// SubType gives -1 and reads Weapon[-1]. No null pointer test nor bounds. The owner's Position goes to
// BodyOrigin by MOV dword (float bits, no x87). Type 0x4D0: Y of the offset
// at -120 (0xC2F00000); 5.2 has more cases here, 0.97d only this one.
void HandPosition(PARTICLE* o)
{
    OBJECT* Owner = o->Target;
    vec3_t p;
    p[0] = 0.f;
    p[1] = 0.f;
    BMD* b = &Models[Owner->Type];
    if (o->Type == 0x4D0)
    {
        p[1] = -120.f;
    }
    p[2] = 0.f;

    VectorCopy(Owner->Position, b->BodyOrigin);
    b->TransformPosition(Owner->BoneTransform[Hero->Weapon[o->SubType % 2].LinkBone], p, o->Position, true);
}

// @ 0x004731A0 - puts the particle in the first free entry of Particles, with the initial state the
// type asks for, and returns its index (0 with the table full - the same value as index 0, like
// CreateSprite). Every RET carries the index in EAX (MOV EAX,[ESP+..] before each one); the exit via the
// full table does XOR EAX,EAX (0x004731C7).
//
// The rand() calls are in the order of the binary's calls (each one changes the result of the following). The
// signed remainders (`AND 0x8000000N / JNS / DEC / OR / INC` and CDQ / IDIV) are C's `%`.
// Where the math has more than one operation with no FSTP in the middle, the intermediate stays on the x87 stack and the
// port writes it in double (a single rounding, at the store). Product of a small integer by a
// constant (FILD / FMUL / FSTP) is a single operation: stays in float.
//
// The Type switch is the binary's: tree of comparisons (0x4C4, 0x4A6, 0x497, 0x47F, 0x67..0x68,
// 0x47E, 0x490 and the chain 0x498 / 0x499 / 0x49C), index table 0x00474D08 + jumps 0x00474CE8
// for 0x4A7..0x4C0, index table 0x00474DC0 + jumps 0x00474D78 for 0x4C5..0x598. The
// cases are in the order of the body addresses. The types are raw texture indices (Bitmaps): the
// BITMAP_* names of 5.2 were not checked against the 0.97d numbering.
//
// Several cases read the ARGUMENTS Angle / Light / Scale / SubType (and not the fields copied to the
// particle); the points are marked. The cases that VC6 merged into the tail (0x4B0 SubType 2 / 3 /
// 4) are written out in full in each one.
int CreateParticle(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, float Scale, OBJECT* Owner)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        PARTICLE* o = &Particles[i];
        if (o->Live)
        {
            continue;
        }

        o->SubType = SubType;
        o->Live = true;
        o->Type = Type;
        VectorCopy(Position, o->Position);
        VectorCopy(Position, o->StartPosition);
        VectorCopy(Light, o->Light);
        o->Scale = Scale;
        o->Target = Owner;
        o->Unknown48 = 0.f;
        o->LifeTime = 2;
        o->Frame = 0;
        o->Rotation = 0.f;
        VectorCopy(Angle, o->Angle);
        o->Velocity[1] = 0.f;
        o->Velocity[2] = 0.f;
        o->Velocity[0] = 0.f;

        switch (Type)
        {
        case 0x47E:
            // 0x004732CD. Compares the SubType argument in a chain (0..5); any other value does nothing.
            if (SubType == 0)
            {
                o->LifeTime = rand() % 10 + 10;
                o->Unknown48 = (float)(rand() % 10) + 10.f;
                // FILD / FADD 50 / FMUL Scale / FMUL 0.01f / FSTP: all on the x87 stack.
                o->Scale = (float)(((double)(rand() % 50) + 50.f) * Scale * 0.01f);
            }
            else if (SubType == 1)
            {
                o->LifeTime = 50;
            }
            else if (SubType == 2)
            {
                // Same as SubType 0 (VC6 merges the scale math at 0x0047337E).
                o->LifeTime = rand() % 10 + 10;
                o->Unknown48 = (float)(rand() % 10) + 10.f;
                o->Scale = (float)(((double)(rand() % 50) + 50.f) * Scale * 0.01f);
            }
            else if (SubType == 3)
            {
                o->LifeTime = 10;
            }
            else if (SubType == 4)
            {
                // The Scale argument becomes the Rotation and the scale stays 2.
                o->LifeTime = 10;
                o->Unknown48 = 0.f;
                o->Rotation = Scale;
                o->Scale = 2.f;
            }
            else if (SubType == 5)
            {
                o->LifeTime = 25;
            }
            break;
        case 0x67:
        case 0x68:
            // 0x004733FA. The random scale is stored before the filter; with SubType 1 it is swapped
            // for the Scale argument.
            o->LifeTime = 20;
            o->Scale = (float)(rand() % 6 + 8) * 0.1f;
            if (o->Type == 0x68 || o->SubType == 1)
            {
                o->Position[0] = (float)(rand() % 10 - 5) + o->Position[0];
                o->Position[1] = (float)(rand() % 10 - 5) + o->Position[1];
                o->Position[2] = (float)(rand() % 10 - 5) + o->Position[2];
                if (o->SubType == 1)
                {
                    o->Scale = Scale;
                    o->Velocity[1] = 1.f;
                    o->Unknown48 = (float)(rand() % 100) * 0.001f;
                }
            }
            break;
        case 0x47F:
            // 0x004734D2.
            o->LifeTime = rand() % 8 + 20;
            break;
        case 0x490:
            // 0x00473501. Angle[2] + 135 stays on the x87 stack until the FSTP into Rotation (one operation).
            o->LifeTime = 10;
            o->Unknown48 = 0.1f;
            o->Rotation = o->Angle[2] + 135.f;
            break;
        case 0x497:
            // 0x00473527.
            o->Scale = (float)(rand() % 4 + 4) * 0.1f;
            if (o->SubType == 0 || o->SubType == 2 || o->SubType == 3)
            {
                float Matrix[3][4];
                vec3_t Direction;

                o->LifeTime = rand() % 16 + 24;
                o->Angle[2] = (float)(rand() % 360);
                AngleMatrix(o->Angle, Matrix);
                Direction[0] = 0.f;
                o->Unknown48 = (float)(rand() % 16 + 6);
                Direction[2] = 0.f;
                Direction[1] = (float)(rand() % 20 + 20) * 0.1f;   // FSTP float (0x00473613)
                if (o->SubType == 2)
                {
                    // FLD / FADD ST0,ST0 / FSTP: the double, exact.
                    o->Scale *= 2.f;
                    Direction[2] = 0.f;    // second store, as in the binary (0x0047361E)
                    Direction[0] *= 3.f;
                    Direction[1] *= 3.f;
                }
                VectorRotate(Direction, Matrix, o->Velocity);
            }
            else
            {
                o->LifeTime = rand() % 8 + 8;
            }
            break;
        case 0x49C:
            // 0x0047367C. FILD / FMUL Scale (the argument) / FMUL 0.1f / FSTP: on the x87 stack.
            o->Scale = (float)((double)(rand() % 8 + 6) * Scale * 0.1f);
            o->Rotation = (float)(rand() % 360);
            break;
        case 0x498:
            // 0x004736C9. Switch of the SubType argument (DEC / JZ): 1, 2 and 3; any other value does nothing.
            switch (SubType)
            {
            case 1:
            {
                // 0x0047374A. LifeTime stays the initial 2.
                float Matrix[3][4];
                vec3_t Direction;

                o->Angle[0] = (float)(rand() % 360);
                o->Angle[1] = (float)(rand() % 360);
                o->Angle[2] = (float)(rand() % 360);
                AngleMatrix(o->Angle, Matrix);
                Vector(0.f, -50.f, 0.f, Direction);
                VectorRotate(Direction, Matrix, o->Velocity);
                break;
            }
            case 2:
                // 0x004736ED. Speed of 10% of the distance to the Owner (the argument, without a null
                // test). Difference and product on the x87 stack (FLD / FSUB / FMUL / FSTP).
                o->Angle[0] = 0.f;
                o->StartPosition[1] = o->Position[1];
                o->LifeTime = 15;
                o->Angle[1] = 0.f;
                o->Angle[2] = 0.f;
                o->StartPosition[0] = o->Position[0];
                o->StartPosition[2] = o->Position[2];
                o->Velocity[0] = (float)(((double)Owner->Position[0] - o->Position[0]) * 0.1f);
                o->Velocity[1] = (float)(((double)Owner->Position[1] - o->Position[1]) * 0.1f);
                o->Velocity[2] = (float)(((double)Owner->Position[2] - o->Position[2]) * 0.1f);
                break;
            case 3:
                // 0x004736DA.
                o->LifeTime = 5;
                break;
            }
            break;
        case 0x4A6:
            // 0x004737D7.
            o->LifeTime = 10;
            o->Scale = 1.8f;               // 0x3FE66666
            o->Angle[0] = 30.f;
            o->Light[0] = (float)(rand() % 4 + 6) * 0.1f;
            o->Light[1] = (float)(rand() % 4 + 6) * 0.1f;
            o->Light[2] = (float)(rand() % 4 + 6) * 0.1f;
            o->Position[2] = o->Position[2] + 260.f;
            break;
        case 0x4A7:
            // 0x00473894. Table 0x00474D24 of the SubType argument (0..3); outside that only the light.
            switch (SubType)
            {
            case 0:
                o->Scale = 0.15f;          // 0x3E19999A
                break;
            case 1:
                o->LifeTime = 10;
                o->Scale = 0.f;
                break;
            case 2:
                o->LifeTime = 20;
                o->Scale = 1.f;
                break;
            case 3:
                o->LifeTime = 1;
                o->Scale = Scale;
                break;
            }
            // 0x004738D7: reads the Light argument, not o->Light.
            o->Light[0] = Light[0] + 0.5f;
            o->Light[1] = Light[1] + 0.5f;
            o->Light[2] = Light[2] + 0.5f;
            break;
        case 0x4AB:
        case 0x4AD:
            // 0x0047390A. Chain of o->SubType: 0 / 5, 10 (nothing), 7, 9.
            o->LifeTime = 24;
            o->Velocity[0] = 0.f;
            o->Velocity[2] = 0.f;
            o->Velocity[1] = (float)(rand() % 16 + 32) * -0.1f;
            if (o->SubType == 0 || o->SubType == 5)
            {
                o->Scale = (float)(rand() % 64 + 128) * 0.01f;
            }
            else if (o->SubType == 10)
            {
                // The binary compares and jumps straight to the SubType 1 test (0x0047394F).
            }
            else if (o->SubType == 7)
            {
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = (float)(rand() % 32 - 16) * -0.1f;
                o->Scale = (float)(rand() % 64 + 128) * 0.008f;
            }
            else if (o->SubType == 9)
            {
                // The same value in StartPosition[0] and [1] (FST / FSTP, 0x004739CD). abs by
                // CDQ / XOR / SUB; 190 - abs * 1.5 with FSUBR, on the x87 stack.
                int Offset = rand() % 60 - 30;
                o->StartPosition[0] = (float)Offset;
                o->StartPosition[1] = (float)Offset;
                o->StartPosition[2] = (float)(190.f - (double)abs(Offset) * 1.5f);
            }
            if (o->SubType == 1)
            {
                o->Scale = (float)(rand() % 4 + 10) * 0.01f;
            }
            o->Rotation = (float)(rand() % 360);
            break;
        case 0x4AC:
            // 0x00473A66.
            o->LifeTime = 12;
            o->Velocity[0] = 0.f;
            o->Velocity[2] = 0.f;
            o->Scale = 0.8f;               // 0x3F4CCCCD
            o->Velocity[1] = (float)(rand() % 8 + 32) * -0.3f;
            o->Rotation = (float)(rand() % 360);
            break;
        case 0x4B0:
            // 0x00473AC2. Table 0x00474D34 of the SubType argument (0..5); any other value does nothing.
            switch (SubType)
            {
            case 0:
                // 0x00473AD6.
                o->LifeTime = 20;
                o->Velocity[0] = 0.f;
                o->Velocity[1] = 0.f;
                o->Velocity[2] = (float)(rand() % 128 + 128) * 0.15f;
                o->Scale = (float)(rand() % 64 + 64) * 0.01f;
                break;
            case 1:
                // 0x00473B3A. Product and sum on the x87 stack (FMUL / FADD Scale / FSTP).
                o->LifeTime = 15;
                o->Velocity[0] = 0.f;
                o->Scale = (float)((double)(rand() % 32 + 32) * 0.01f + o->Scale);
                o->Velocity[2] = 0.f;
                o->Velocity[1] = (float)(rand() % 4 + 4) * 0.15f;
                break;
            case 2:
            {
                // 0x00473BDC. Speed = draw * Light[0] (the argument) * 0.01f, stored as float
                // (FST float in the slot of the Scale argument, 0x00473C38) and re-read later by FSUB.
                o->LifeTime = 10;
                o->Scale = (float)((double)(rand() % 32 + 32) * 0.01f + o->Scale);
                int Random = rand() % 80;
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                float Speed = (float)((double)Random * Light[0] * 0.01f);
                o->Velocity[1] = Speed;
                MovePosition(o->Position, o->Angle, o->Velocity);
                o->Velocity[0] = 0.f;
                // 1 / 15 (0.06666667f, 0x0054DA38). Difference and product on the x87 stack.
                o->Velocity[1] = (float)(((double)Light[0] - Speed) * 0.06666667f);
                o->Velocity[2] = 0.f;
                // Pulses with WorldTime: FSIN on the register value; the result stays on the x87 stack
                // and is stored in Light[0] and, times 0.5, in Light[1] and Light[2] (FST / FST / FSTP).
                double Luminosity = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;
                o->Light[0] = (float)Luminosity;
                o->Light[1] = (float)(Luminosity * 0.5f);
                o->Light[2] = (float)(Luminosity * 0.5f);
                break;
            }
            case 3:
            {
                // 0x00473C94 (tail at 0x00473C5C).
                o->LifeTime = 10;
                int Random = rand() % 32 + 32;
                o->Velocity[0] = 0.f;
                o->Velocity[1] = 0.f;
                o->Scale = (float)((double)Random * 0.01f + o->Scale);
                o->Velocity[2] = 0.f;
                double Luminosity = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;
                o->Light[0] = (float)Luminosity;
                o->Light[1] = (float)(Luminosity * 0.5f);
                o->Light[2] = (float)(Luminosity * 0.5f);
                break;
            }
            case 4:
            {
                // 0x00473CCA (tail at 0x00473C5F). Reads o->Target (the Owner stored at the start), without
                // null test.
                o->LifeTime = 5;
                int Random = rand() % 32 + 32;
                o->Unknown48 = 10.f;
                o->Scale = (float)((double)Random * 0.01f + o->Scale);
                VectorCopy(o->Target->Position, o->StartPosition);
                double Luminosity = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;
                o->Light[0] = (float)Luminosity;
                o->Light[1] = (float)(Luminosity * 0.5f);
                o->Light[2] = (float)(Luminosity * 0.5f);
                break;
            }
            case 5:
                // 0x00473B9F.
                o->LifeTime = 4;
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = (float)(rand() % 4 + 4) * 0.15f;
                break;
            }
            break;
        case 0x4BF:
            // 0x00473D1A. Sound 44 (0x2C; name not confirmed).
            o->LifeTime = 20;
            o->Scale = Scale;
            PlayBuffer(SOUND_EXPLOTION01, NULL, FALSE);
            break;
        case 0x4C0:
            // 0x00473D40. Sound 44 (0x2C; name not confirmed).
            o->LifeTime = 12;
            o->Scale = Scale;
            PlayBuffer(SOUND_EXPLOTION01, NULL, FALSE);
            break;
        case 0x499:
        case 0x4B5:
        case 0x4B6:
        {
            // 0x00473D66 (0x499 arrives through the DEC at 0x0047366C; the others through the table 0x00474D08).
            float Matrix[3][4];
            vec3_t Direction;

            o->LifeTime = 12;
            o->Scale = (float)(rand() % 4 + 8) * 0.05f;
            o->Angle[0] = (float)(rand() % 360);
            // The matrix comes from the Angle argument (MOV ECX,[ESP+0x5C], 0x00473D9F), not from the
            // freshly drawn o->Angle - as in the binary.
            AngleMatrix(Angle, Matrix);
            Direction[0] = 0.f;
            Direction[1] = -(float)(rand() % 16 + 8);
            Direction[2] = (float)(rand() % 6 - 3);
            VectorRotate(Direction, Matrix, o->Velocity);
            break;
        }
        case 0x4C4:
            // 0x00473E21. Table 0x00474D4C of the SubType argument (0..10); any other value does nothing.
            switch (SubType)
            {
            case 0:
            case 4:
            case 9:
                // 0x00473E35. Rotation = (int)WorldTime % 360 (__ftol 0x0053D6A8).
                o->LifeTime = 16;
                o->Scale = (float)(rand() % 32 + 48) * 0.01f;
                o->Angle[0] = (float)(rand() % 360);
                o->Rotation = (float)((int)WorldTime % 360);
                break;
            case 1:
                // 0x00473F4D.
                o->LifeTime = 50;
                o->Scale = (float)(rand() % 32 + 80) * 0.01f;
                o->Position[0] = (float)(rand() % 64 - 32) + o->Position[0];
                o->Position[1] = (float)(rand() % 64 - 32) + o->Position[1];
                o->Position[2] = (float)(rand() % 64 + 32) + o->Position[2];
                o->Angle[0] = (float)(rand() % 90 - 45);
                o->Angle[2] = (float)(rand() % 360);
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = -(float)(rand() % 8 + 40);
                break;
            case 2:
                // 0x00474047.
                o->LifeTime = 50;
                o->Scale = (float)(rand() % 64 + 64) * 0.01f;
                o->Rotation = (float)(rand() % 360);
                o->Unknown48 = (float)(rand() % 32 + 60) * 0.1f;
                break;
            case 3:
                // 0x00473EB9.
                o->LifeTime = 10;
                o->Scale = (float)(rand() % 32 + 80) * 0.01f;
                o->Angle[0] = (float)(rand() % 90 - 45);
                o->Angle[2] = (float)(rand() % 360);
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = -(float)(rand() % 8 + 40);
                break;
            case 5:
                // 0x004740BC.
                o->LifeTime = 20;
                o->Scale = (float)(rand() % 64 + 98) * 0.01f;
                o->Rotation = (float)(rand() % 360);
                o->Unknown48 = (float)(rand() % 32 + 60) * 0.1f;
                break;
            case 6:
                // 0x00474131. Deviation times the Scale argument, plus the position: on the x87 stack.
                o->LifeTime = 30;
                o->Unknown48 = (float)(rand() % 1000);
                o->Scale = (float)(rand() % 20 + 180) * 0.01f;
                o->Position[0] = (float)((double)(rand() % 200 - 100) * Scale + o->Position[0]);
                o->Position[1] = (float)((double)(rand() % 200 - 100) * Scale + o->Position[1]);
                o->Velocity[0] = 0.f;
                o->Velocity[1] = 0.f;
                o->Velocity[2] = 0.f;
                // FST Position[2] / FSTP Rotation: the same rounded value in both.
                o->Position[2] = (float)(rand() % 20 + 20) + o->Position[2];
                o->Rotation = o->Position[2];
                break;
            case 7:
                // 0x004741EC. O->Scale here is still the Scale argument copied at the start.
                o->LifeTime = 30;
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = (float)(rand() % 4 + 6) * o->Scale;
                o->Unknown48 = (float)(rand() % 200) * 0.005f;
                o->Scale = (float)((double)(rand() % 20 + 120) * o->Scale * 0.01f);
                o->Rotation = (float)(rand() % 360);
                break;
            case 8:
                // 0x00474280.
                o->LifeTime = 24;
                o->Velocity[0] = 0.f;
                o->Velocity[2] = 0.f;
                o->Velocity[1] = (float)(rand() % 8 + 32) * -0.3f;
                o->Scale = o->Scale * 0.8f;
                o->Rotation = (float)(rand() % 360);
                break;
            case 10:
                // 0x00473EA6.
                o->LifeTime = 16;
                break;
            }
            break;
        case 0x4DA:
        case 0x4DB:
        case 0x4DC:
        {
            // 0x00474301.
            o->LifeTime = rand() % 10 + 15;
            int Random = rand() % 8 + 4;
            Vector(1.f, 1.f, 1.f, o->Light);
            o->Scale = (float)Random * 0.03f;
            o->Velocity[0] = (float)(rand() % 32 - 16) * 0.1f;
            o->Velocity[1] = (float)(rand() % 32 - 16) * 0.1f;
            o->Velocity[2] = (float)(rand() % 32 - 32) * 0.1f;
            break;
        }
        case 0x4D9:
        {
            // 0x004743C1.
            o->LifeTime = rand() % 10 + 30;
            int Random = rand() % 6;
            Vector(1.f, 1.f, 1.f, o->Light);
            o->Scale = (float)(Random + 4) * 0.03f;
            break;
        }
        case 0x4E1:
        {
            // 0x0047440F. Chain of the SubType argument: 0 / 3, 2, 4; any other value does not touch
            // Unknown48. The math stays on the x87 stack until the FSTP (0x004744A7).
            o->LifeTime = 60;
            if (SubType == 0 || SubType == 3)
            {
                o->Unknown48 = (float)((double)(rand() % 100) * 0.01f * 4.f + 1.f);
            }
            else if (SubType == 2)
            {
                o->Unknown48 = (float)(((double)(rand() % 100) * 0.01f + 1.f) * 5.f);
            }
            else if (SubType == 4)
            {
                o->LifeTime = 40;
                o->Unknown48 = (float)((double)(rand() % 100) * 0.01f * 5.f + 1.f);
            }
            o->Velocity[0] = (float)(rand() % 300 - 150);
            // Plus the Scale argument (FADD [ESP+0x68], 0x004744E2).
            o->Scale = (float)((double)(rand() % 6) * 0.01f + Scale);
            int Rotation = rand() % 360;
            Vector(0.f, 0.f, 0.f, o->Angle);
            VectorCopy(o->Position, o->StartPosition);
            o->Rotation = (float)Rotation;
            break;
        }
        case 0x4C5:
        {
            // 0x0047452B.
            float Matrix[3][4];
            vec3_t Direction;

            o->LifeTime = 32;
            o->Scale = (float)(rand() % 32 + 32) * 0.01f;
            o->Position[0] = (float)(rand() % 16 - 8) + o->Position[0];
            o->Position[1] = (float)(rand() % 16 - 8) + o->Position[1];
            if (SubType == 0)
            {
                // The matrix comes from the Angle argument (MOV ECX,[ESP+0x5C], 0x004745A3).
                AngleMatrix(Angle, Matrix);
                Direction[0] = 0.f;
                Direction[1] = 3.f;
            }
            else
            {
                o->Angle[2] = (float)(rand() % 360);
                AngleMatrix(o->Angle, Matrix);
                Direction[0] = 0.f;
                Direction[1] = 15.f;
            }
            Direction[2] = 0.f;
            VectorRotate(Direction, Matrix, o->Velocity);
            o->Angle[0] = (float)(rand() % 360);
            break;
        }
        case 0x4C6:
        {
            // 0x00474643. The rotated vector goes to StartPosition; Angle goes back to zero at the end.
            float Matrix[3][4];
            vec3_t Direction;

            o->LifeTime = 50;
            int Random = rand() % 32 + 64;
            o->Angle[1] = 0.f;
            o->Angle[0] = 0.f;
            o->Scale = (float)Random * 0.01f;
            o->Angle[2] = (float)(rand() % 360);
            AngleMatrix(o->Angle, Matrix);
            Direction[0] = 0.f;
            Direction[1] = (float)(rand() % 64);
            Direction[2] = (float)(rand() % 16 + 16);
            VectorRotate(Direction, Matrix, o->StartPosition);
            o->Angle[0] = 0.f;
            o->Angle[1] = 0.f;
            o->Angle[2] = 0.f;
            break;
        }
        case 0x4CE:
            // 0x0047470A.
            o->LifeTime = 18;
            o->Angle[0] = 45.f;
            break;
        case 0x4CF:
            // 0x00474723. SubType argument 99 does not call HandPosition.
            o->LifeTime = 36;
            o->Angle[0] = 45.f;
            if (SubType != 99)
            {
                HandPosition(o);
            }
            break;
        case 0x4D0:
            // 0x00474752.
            o->LifeTime = 18;
            HandPosition(o);
            break;
        case 0x4D2:
            // 0x0047476E.
            o->LifeTime = 20;
            break;
        case 0x597:
            // 0x00474781. SubType argument (SUB / DEC / JZ): 0, 1, 2; any other value does not rotate.
            o->LifeTime = 5;
            o->Unknown48 = 0.f;
            o->Scale = 4.f;
            switch (SubType)
            {
            case 0:
                o->Rotation = 0.f;
                break;
            case 1:
                o->Rotation = 45.f;
                break;
            case 2:
                o->Rotation = 315.f;       // 0x439D8000
                break;
            }
            break;
        case 0x598:
            // 0x004747D9.
            o->LifeTime = 7;
            o->Scale = 1.2f;               // 0x3F99999A
            o->Unknown48 = (float)(rand() % 50 + 150) * 0.01f;
            o->Rotation = (float)(rand() % 360);
            break;
        case 0x4DF:
            // 0x0047482F. SubType argument -1: only shrinks. Other: spreads over a range of
            // SubType + 15 (with SubType == -15 the IDIV divides by zero - preserved).
            o->Angle[2] = 0.f;
            o->Angle[1] = 0.f;
            o->Angle[0] = 0.f;
            o->Rotation = (float)(rand() % 360);
            if (SubType == -1)
            {
                o->LifeTime = 2;
                o->Scale = 0.25f;
            }
            else
            {
                int Range = SubType + 15;
                int Half = Range / 2;      // CDQ / SUB / SAR: signed division
                o->Velocity[0] = (float)(rand() % Range - Half) * 0.15f;
                o->Velocity[1] = (float)(rand() % Range - Half) * 0.15f;
                int Random = rand() % Range;
                o->LifeTime = 50;
                o->Scale = 0.1f;           // 0x3DCCCCCD
                // FMUL 0.15f / FADD 10 on the x87 stack.
                o->Velocity[2] = (float)((double)(Random - Half) * 0.15f + 10.f);
            }
            break;
        case 0x595:
            // 0x004748F2.
            o->LifeTime = 1;
            o->Scale = 1.f;
            break;
        case 0x4F4:
            // 0x0047490C. SubType argument 6 or the rest.
            if (SubType == 6)
            {
                o->LifeTime = rand() % 5 + 25;
                o->Scale = 0.2f;           // 0x3E4CCCCD
                o->Rotation = (float)(rand() % 360);
                o->Velocity[1] = 0.f;
                o->Velocity[0] = (float)(rand() % 10 + 5) * 0.4f;
                o->Velocity[2] = (float)(rand() % 10 + 5) * 0.2f;
            }
            else
            {
                // 0x00474999. TurningForce[0] and StartPosition[1] feed the spin of case 0x4F4
                // of RenderParticles.
                o->LifeTime = 30;
                o->Unknown48 = (float)(rand() % 1000);
                o->Position[0] = (float)(rand() % 500 - 250) + o->Position[0];
                o->Position[1] = (float)(rand() % 500 - 250) + o->Position[1];
                o->Position[2] = (float)(rand() % 20 + 20) + o->Position[2];
                int Random = rand() % 100;
                o->StartPosition[2] = o->Position[2];
                o->StartPosition[1] = (float)Random * 0.01f;
                o->Scale = (float)(rand() % 20 + 180) * 0.01f;
                Random = rand() % 30;
                o->Velocity[0] = 0.f;
                o->Velocity[1] = 0.f;
                o->Velocity[2] = 0.f;
                // Plus the Scale argument (FADD [ESP+0x60], 0x00474A88), on the x87 stack.
                o->TurningForce[0] = (float)((double)Random * 0.01f + Scale);
            }
            break;
        case 0x567:
        {
            // 0x00474A95.
            o->LifeTime = 24;
            o->Velocity[0] = 0.f;
            o->Velocity[2] = 0.f;
            o->Velocity[1] = (float)(rand() % 16 + 32) * -0.1f;
            o->Scale = (float)(rand() % 128 + 128) * 0.01f;
            int Rotation = rand() % 360;
            Vector(0.5f, 0.5f, 0.5f, o->Light);
            o->Rotation = (float)Rotation;
            break;
        }
        case 0x565:
            // 0x00474B1F. Here the test is on o->SubType.
            o->Rotation = 0.f;
            o->LifeTime = rand() % 5 + 20;
            if (o->SubType == 0)
            {
                o->Scale = (float)((double)(rand() % 10) * 0.02f + 0.5f);
                o->Velocity[0] = (float)(rand() % 10 + 5) * 0.4f;
                o->Velocity[1] = (float)(rand() % 10 - 5) * 0.4f;
                o->Velocity[2] = (float)(rand() % 10 + 5) * 0.2f;
            }
            else
            {
                o->Scale = (float)((double)(rand() % 10) * 0.1f + 1.f);
                o->Velocity[0] = (float)(rand() % 10 + 5) * 0.2f;
                o->Velocity[1] = (float)(rand() % 10 - 5) * 0.2f;
                o->Velocity[2] = (float)(rand() % 10 + 5) * 0.1f;
            }
            break;
        case 0x566:
            // 0x00474C64.
            o->LifeTime = rand() % 5 + 25;
            o->Scale = 0.5f;
            o->Rotation = (float)(rand() % 360);
            o->Velocity[1] = 0.f;
            o->Velocity[0] = (float)(rand() % 10 + 5) * 0.4f;
            o->Velocity[2] = (float)(rand() % 10 + 5) * 0.2f;
            break;
        }
        return i;
    }
    return 0;
}

// @ 0x00474EA0 - moves the particle wind and moves each live particle: takes one from the life (zeroed,
// Live = false), applies MovePosition and the type's own movement.
//
// Like 5.2, the particle that just died (LifeTime <= 0) still goes through the type's movement
// in that tick. The x87 math: the value the original stores with FST and keeps using on the stack (without
// reloading the float) goes in a double variable; what it stores with FSTP and re-reads is float. Each
// `(float)(...)` is an FSTP; the sums in the order of the instructions.
//
// Float comparisons with NaN (FCOMP + TEST AH): the wind limits (0x00474EE4 / 0x00474EF7 /
// 0x00474F12 and the same ones at 0x00474F58..0x00474F86) treat NaN as "less" in the upper test, and the
// clamp of 5.2's max(-x, min(v, x)) lets NaN through (the port writes `!(v >= x)`); the deaths of
// 0x47E (0x00475346 / 0x0047535F) and 0x498 (0x004754E2 / 0x00475507) fire with NaN; the ground
// collision (0x00475459 / 0x00475F80) does not.
void MoveParticles(void)
{
    for (int i = 0; i < 2; i++)
    {
        // rand() % 2001 - 1000 (IDIV, signed) * 0.0006f + v on the x87 stack; FST to the local and FSTP to the
        // global, the same float.
        float Velo = (float)((double)(rand() % 2001 - 1000) * 0.0006f + g_vParticleWindVelo[i]);
        g_vParticleWindVelo[i] = Velo;

        // 5.2's max(-.6f, min(Velo, .6f)): the "less than" of the min also fires with NaN (TEST AH,0x01
        // / JZ at 0x00474EE7 and 0x00474F15), the "greater" of the max does not (TEST AH,0x41 / JNZ, 0x00474EFC).
        if (!(Velo >= 0.6f) && -0.6f > Velo)
        {
            g_vParticleWindVelo[i] = -0.6f;
        }
        else if (!(Velo >= 0.6f))
        {
            g_vParticleWindVelo[i] = Velo;
        }
        else
        {
            g_vParticleWindVelo[i] = 0.6f;
        }
    }

    for (int i = 0; i < 2; i++)
    {
        float Wind = g_vParticleWind[i] + g_vParticleWindVelo[i];    // FST local / FSTP global
        g_vParticleWind[i] = Wind;

        // max(-1.7f, min(Wind, 1.7f)), the same comparisons (0x00474F5B / 0x00474F70 / 0x00474F89).
        if (!(Wind >= 1.7f) && -1.7f > Wind)
        {
            g_vParticleWind[i] = -1.7f;
        }
        else if (!(Wind >= 1.7f))
        {
            g_vParticleWind[i] = Wind;
        }
        else
        {
            g_vParticleWind[i] = 1.7f;
        }
    }

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        PARTICLE* o = &Particles[i];
        if (!o->Live)
        {
            continue;
        }

        o->LifeTime--;
        if (o->LifeTime <= 0)
        {
            o->Live = false;
        }

        MovePosition(o->Position, o->Angle, o->Velocity);

        switch (o->Type)
        {
        case 0x47E:
            if (o->SubType == 0 || o->SubType == 2)
            {
                // 0x00475212: the binary tests SubType 0 again (the source's `? :`).
                float Speed = (o->SubType == 0) ? 0.5f : 4.f;     // [ESP + 0x14], float

                // Velocity at [ESP + 0x30..0x38]. [1] is never stored: Y stays on the x87 stack from the
                // product of the draw until the sum with Position[1] (0x0047526D-0x004752B8).
                // 0.000400000019f (0x0054DB24, 0x39D1B718): 5.2's `0.001f * 0.4f` folded to
                // float - one ulp above 0.0004f.
                vec3_t Velocity;
                Velocity[0] = (float)((double)(rand() % 2001 - 1000) * 0.000400000019f);
                int Random = rand() % 2001 - 1000;
                Velocity[2] = g_vParticleWind[2];                   // MOV dword, no math
                double VelocityY = (double)Random * 0.000400000019f;
                Velocity[0] = g_vParticleWind[0] + Velocity[0];
                VelocityY = VelocityY + g_vParticleWind[1];
                Velocity[0] = Velocity[0] * Speed;
                VelocityY = VelocityY * Speed;
                Velocity[2] = Velocity[2] * Speed;
                o->Position[0] = Velocity[0] + o->Position[0];
                o->Position[1] = (float)(VelocityY + o->Position[1]);
                o->Position[2] = (float)((double)Speed * 5.f + Velocity[2] + o->Position[2]);

                if (o->SubType == 0)
                {
                    o->Scale -= 0.05f;
                }
                else if (o->SubType == 1)
                {
                    o->Scale *= 0.98f;
                }
                else
                {
                    o->Scale *= 0.95f;
                }
                Vector(o->Scale, o->Scale, o->Scale, o->Light);

                // SubType 1 and 5 do not get here (only 0 and 2 enter the block); the tests are in the
                // binary (0x004752FE / 0x00475320) and stay.
                if (o->SubType == 1)
                {
                    float Luminosity = o->Scale * 0.3f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                if (o->SubType == 5)
                {
                    float Luminosity = o->Scale * 0.3f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }

                // source's `Scale <= 0.1f` / `<= 0.3f`: TEST AH,0x41 (0x00475346 with JNZ, 0x0047535F
                // with JZ) - NaN kills too.
                if ((o->SubType == 0 && !(o->Scale > 0.1f)) || (o->SubType == 2 && !(o->Scale > 0.3f)))
                {
                    o->LifeTime = -1;
                    o->Live = false;
                }
            }
            else if (o->SubType == 1 || o->SubType == 5)
            {
                o->Light[0] *= 0.9f;
                o->Light[1] *= 0.9f;
                o->Light[2] *= 0.9f;
                o->Scale *= 0.95f;
            }
            else if (o->SubType == 3)
            {
                OBJECT* Owner = o->Target;     // without null test (0x004750B5)
                o->Light[0] *= 0.9f;
                o->Light[1] *= 0.9f;
                o->Light[2] *= 0.9f;
                o->Scale *= 0.85f;

                // FST (0x004750E8): Position[2] adds the math still on the x87 stack.
                double Gravity = (double)o->Unknown48 + 5.f;
                o->Unknown48 = (float)Gravity;
                VectorCopy(Owner->Position, o->Position);
                o->Position[0] += 2.f;
                o->Position[1] -= 2.f;
                o->Position[2] = (float)(Gravity + o->Position[2]);
            }
            else if (o->SubType == 4)
            {
                OBJECT* Owner = o->Target;
                if (Owner != NULL)
                {
                    vec3_t p;
                    Vector(0.f, 0.f, 0.f, p);
                    BMD* b = &Models[Owner->Type];
                    // The bone is the truncated Rotation (FLD float + _ftol, 0x00475131 / 0x00475165).
                    b->TransformPosition(Owner->BoneTransform[(int)o->Rotation], p, o->Position, false);
                    o->Position[0] = Owner->Position[0] + o->Position[0];
                    o->Position[1] = Owner->Position[1] + o->Position[1];
                    o->Position[2] = Owner->Position[2] + o->Position[2];
                }

                // Both draws also run without an owner.
                o->Unknown48 = (float)((double)(rand() % 40 + 60) * 0.095f + o->Unknown48);
                o->Scale = (float)(o->Scale - (double)(rand() % 400 + 400) * 0.0001f);   // FSUBR
                o->Position[2] = o->Unknown48 + o->Position[2];
                o->Light[0] *= 0.740740716f;
                o->Light[1] *= 0.740740716f;
                o->Light[2] *= 0.740740716f;
            }
            break;
        case 0x67:
        case 0x68:
        {
            if (o->LifeTime <= 0)
            {
                o->Live = false;
            }
            if (o->SubType == 1)
            {
                o->Scale = o->Unknown48 + o->Scale;
            }
            else
            {
                o->Scale += 0.03f;
            }

            // The binary stores the local vector (0x0047539B-0x004753AB) and jumps to the end of case 0x4B0
            // (0x004759AE), which subtracts the constant 0.05f: the VectorSubtract with the propagated vector.
            vec3_t Light;
            Vector(0.05f, 0.05f, 0.05f, Light);
            VectorSubtract(o->Light, Light, o->Light);
            break;
        }
        case 0x47F:
            o->Position[2] -= o->Unknown48;
            o->Position[1] -= 1.f;
            o->Unknown48 += 1.f;
            o->Scale *= 0.95f;
            break;
        case 0x490:
        {
            // FST (0x004753FE): Scale adds the math still on the x87 stack.
            double Gravity = (double)o->Unknown48 + 0.01f;
            o->Unknown48 = (float)Gravity;
            o->Scale = (float)(Gravity + o->Scale);
            float Luminosity = o->LifeTime * 0.1f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            break;
        }
        case 0x497:
        {
            float Luminosity = o->LifeTime * 0.0625f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            o->Position[2] = o->Unknown48 + o->Position[2];
            o->Unknown48 -= 2.f;

            // The height stays on the x87 stack; only the ordered "greater" hits the ground (TEST AH,0x41 / JNZ,
            // 0x0047545C).
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            if (Height > o->Position[2])
            {
                o->Position[2] = (float)Height;
                o->Unknown48 *= -0.6f;
                o->LifeTime -= 4;
            }
            o->Position[0] = o->Position[0] + o->Velocity[0];
            o->Position[1] = o->Velocity[1] + o->Position[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            break;
        }
        case 0x49C:
            o->Rotation += 20.f;
            break;
        case 0x498:
            switch (o->SubType)
            {
            case 0:
            {
                // FST + FCOMP (0x004754D7): compares the difference still on the x87 stack, not the stored
                // float. `< 0.2f` by TEST AH,0x01 / JZ: NaN kills too.
                double Scale = (double)o->Scale - 0.5f;
                o->Scale = (float)Scale;
                if (!(Scale >= 0.2f))
                {
                    o->Live = false;
                }
                break;
            }
            case 1:
            {
                double Scale = (double)o->Scale - 2.f;     // same (0x004754FC)
                o->Scale = (float)Scale;
                if (!(Scale >= 0.2f))
                {
                    o->Live = false;
                }
                break;
            }
            case 2:
            {
                int LifeTime = o->LifeTime;
                if (LifeTime <= 0)
                {
                    o->Live = false;
                }
                if (LifeTime > 5 && !o->Target->Live)  // without null test (0x00475527)
                {
                    o->LifeTime = 5;
                }

                float Luminosity = o->LifeTime * 0.2f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                o->Scale += 0.05f;
                o->Position[0] = o->StartPosition[0] + o->Velocity[0];
                o->Position[1] = o->Velocity[1] + o->StartPosition[1];
                o->StartPosition[1] = o->Position[1];
                o->Position[2] = o->Velocity[2] + o->StartPosition[2];
                o->StartPosition[0] = o->Position[0];
                o->StartPosition[2] = o->Position[2];
                break;
            }
            case 3:
                o->Scale *= 0.8f;
                break;
            }
            break;
        case 0x4A6:
        {
            o->Frame = rand() % 4;

            // Luminosity is FSTP in the frame ([ESP + 0x10]) and reloaded in the math.
            float Luminosity = o->LifeTime * 0.2f;
            vec3_t Light;
            float Dark = Luminosity * -0.6f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            Vector(Dark, Dark, Dark, Light);
            AddTerrainLight(o->Position[0], o->Position[1], Light, 6, PrimaryTerrainLight);
            Light[0] = Luminosity * 0.2f;
            Light[2] = Luminosity;
            Light[1] = Luminosity * 0.4f;
            AddTerrainLight(o->Position[0], o->Position[1], Light, 4, PrimaryTerrainLight);
            break;
        }
        case 0x4BF:
        {
            int LifeTime = o->LifeTime;
            o->Frame = (20 - LifeTime) / 2;
            if (o->SubType != 1)
            {
                // The factor stays on the x87 stack (FLD ST0 for each component, 0x0047569D-0x004756BB).
                double Luminosity = (double)LifeTime * 0.05f;
                vec3_t Light;
                Light[0] = (float)(Luminosity * 0.5f);
                Light[1] = (float)(Luminosity * 0.3f);
                Light[2] = (float)(Luminosity * 0.1f);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 4, PrimaryTerrainLight);
            }
            break;
        }
        case 0x4C0:
            o->Frame = (12 - o->LifeTime) / 3;
            break;
        case 0x4A7:
        {
            o->Rotation = (int)WorldTime % 1000 * 0.001f;

            // The product stays on the x87 stack (FST [ESP + 0x10] at 0x00475729): the * 0.5f uses the wide
            // value, the * 0.8f reloads the float.
            double Luminosity = (double)o->LifeTime * 0.1f;
            float LuminosityFloat = (float)Luminosity;
            vec3_t Light;
            Light[1] = LuminosityFloat;
            Light[0] = (float)(Luminosity * 0.5f);
            Light[2] = LuminosityFloat * 0.8f;
            AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);

            if (o->SubType == 2)
            {
                // The three components come from the copies in the frame ([ESP + 0x1C] / 0x10 / 0x20), the
                // same floats as Light.
                o->Scale += 0.1f;
                VectorCopy(Light, o->Light);
                o->Position[0] = o->Target->Position[0];    // without null test (0x00475784)
                o->Position[1] = o->Target->Position[1];
                o->Position[2] = o->Target->Position[2] + 80.f;
            }
            break;
        }
        case 0x4AB:
        case 0x4AD:
            // FSTP in the frame and copy (0x004757B5): the default adds the same float.
            o->Unknown48 += 0.004f;
            switch (o->SubType)
            {
            case 10:
                o->Scale *= 0.95f;
                break;
            case 5:
            case 6:
                o->Scale -= 0.04f;
                o->Rotation += 5.f;
                break;
            case 8:
                o->Scale *= 0.95f;
                o->Rotation += 5.f;
                break;
            case 7:
                o->Frame = (15 - o->LifeTime) / 6;
                // continues in case 0 (0x00475839)
            case 0:
                o->Scale -= 0.04f;
                break;
            case 9:
            {
                o->Position[0] = o->Target->Position[0] + o->StartPosition[0];    // without null test
                o->Position[1] = o->Target->Position[1] + o->StartPosition[1];
                o->Position[2] = o->Target->Position[2] + o->StartPosition[2];

                // INTEGER division by 100 (0x00475874-0x00475885): gives 0 or 1. Original bug
                // preserved (the math asks for a float).
                int Random = (rand() % 60 + 60) / 100;

                // FST (0x00475892): Scale uses the sum still on the x87 stack.
                double Gravity = (double)Random + o->Unknown48;
                o->Unknown48 = (float)Gravity;
                o->Scale = (float)(o->Scale - Gravity * 0.0111111114f);    // FSUBR
                break;
            }
            default:    // 1..4 and what exceeds 10 (unsigned JA)
                o->Scale = o->Unknown48 + o->Scale;
                o->Velocity[0] *= 0.98f;
                o->Velocity[1] *= 0.98f;
                o->Velocity[2] *= 0.98f;
                break;
            }

            // 0x004758D1, common to all SubTypes.
            o->Position[2] = (float)((double)o->Unknown48 * 10.f + o->Position[2]);
            o->Frame = (23 - o->LifeTime) / 6;
            break;
        case 0x4AC:
        {
            // FST (0x00475909): Scale and Position[2] use the sum still on the x87 stack.
            double Gravity = (double)o->Unknown48 + 0.02f;
            o->Unknown48 = (float)Gravity;
            o->Scale = (float)(Gravity + o->Scale);
            o->Velocity[0] *= 1.05f;
            o->Velocity[1] *= 1.05f;
            o->Velocity[2] *= 1.05f;
            o->Position[2] = (float)(Gravity * 20.f + o->Position[2]);
            float Luminosity = o->LifeTime * 0.2f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            break;
        }
        case 0x4B0:
        {
            int LifeTime = o->LifeTime;
            if (LifeTime <= 0)
            {
                o->Live = false;
            }

            vec3_t Light;
            switch (o->SubType)
            {
            case 1:
                if (LifeTime == 10)
                {
                    o->Velocity[1] += 6.4f;
                    o->Scale -= 0.15f;
                }
                o->Rotation = (float)(rand() % 360);
                Vector(0.05f, 0.05f, 0.05f, Light);
                VectorSubtract(o->Light, Light, o->Light);
                break;
            case 5:
                if (LifeTime == 10)
                {
                    o->Velocity[1] += 6.4f;
                    o->Scale *= 0.8f;
                }
                o->Rotation = (float)(rand() % 360);
                Vector(0.05f, 0.05f, 0.05f, Light);
                VectorSubtract(o->Light, Light, o->Light);
                break;
            case 2:
                o->Rotation = (float)(rand() % 360);
                Vector(0.05f, 0.05f, 0.05f, Light);
                VectorSubtract(o->Light, Light, o->Light);
                break;
            case 3:
                o->Rotation = (float)(rand() % 360);
                break;
            case 4:
            {
                OBJECT* Owner = o->Target;     // without null test (0x00475A3F)
                o->Position[0] = (float)((double)Owner->Position[0] - o->StartPosition[0] + o->Position[0]);
                o->Position[1] = (float)((double)Owner->Position[1] - o->StartPosition[1] + o->Position[1]);
                o->Position[2] = (float)((double)Owner->Position[2] - o->StartPosition[2] + o->Unknown48 + o->Position[2]);
                VectorCopy(Owner->Position, o->StartPosition);
                o->Unknown48 += 0.1f;
                o->Rotation = (float)(rand() % 360);
                Vector(0.05f, 0.05f, 0.05f, Light);
                VectorSubtract(o->Light, Light, o->Light);
                break;
            }
            }
            break;
        }
        case 0x499:
        case 0x4B5:
        case 0x4B6:
        {
            // FST (0x00475AB9): X adds the product still on the x87 stack; Y and Z reload the float from the
            // copies in the frame ([ESP + 0x20] / [ESP + 0x1C]).
            double VelocityX = (double)o->Velocity[0] * 0.95f;
            o->Velocity[0] = (float)VelocityX;
            o->Velocity[1] *= 0.95f;
            o->Velocity[2] *= 0.95f;
            o->Frame = (12 - o->LifeTime) / 3;
            o->Position[0] = (float)(VelocityX + o->Position[0]);
            o->Position[1] = o->Velocity[1] + o->Position[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            break;
        }
        case 0x4C4:
            switch (o->SubType)
            {
            case 0:
            {
                float Luminosity = o->LifeTime * 0.125f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);

                // 0x00475B28, common to SubType 4 (which jumps to the FSTP of Light[2]).
                double Gravity = (double)o->Unknown48 + 0.2f;     // FST: Z adds the wide value
                o->Unknown48 = (float)Gravity;
                o->Position[2] = (float)(Gravity + o->Position[2]);
                o->Scale += 0.05f;
                break;
            }
            case 3:
            {
                // The factor stays on the x87 stack (FLD ST0).
                double Luminosity = (double)o->LifeTime * 0.125f;
                float Luminosity2 = (float)(Luminosity * 0.8f);
                Vector(Luminosity2, Luminosity2, (float)Luminosity, o->Light);
                o->Velocity[0] *= 0.4f;
                o->Velocity[1] *= 0.4f;
                o->Velocity[2] *= 0.4f;
                o->Scale += 0.1f;
                break;
            }
            case 1:
            {
                // FST in Light[1] (0x00475BAE): the * 0.8f uses the wide factor.
                double Luminosity = (double)o->LifeTime * 0.02f;
                o->Light[0] = (float)(Luminosity * 0.5f);
                o->Light[1] = (float)Luminosity;
                o->Light[2] = (float)(Luminosity * 0.8f);
                o->Velocity[0] *= 0.4f;
                o->Velocity[1] *= 0.4f;
                o->Velocity[2] *= 0.4f;
                o->Scale += 0.05f;
                break;
            }
            case 2:
            {
                float Luminosity = o->LifeTime * 0.02f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);

                // FST (0x00475C0A): X and Z use the difference still on the x87 stack; X = X - G * 0.2f
                // (FSUBR).
                double Gravity = (double)o->Unknown48 - 0.1f;
                o->Unknown48 = (float)Gravity;
                o->Position[0] = (float)(o->Position[0] - Gravity * 0.2f);
                o->Position[2] = (float)(Gravity + o->Position[2]);
                o->Scale -= 0.01f;
                break;
            }
            case 4:
            {
                double Luminosity = (double)o->LifeTime * 0.125f;
                o->Light[0] = (float)(Luminosity * 0.470588237f);
                o->Light[1] = (float)(Luminosity * 0.394901961f);
                o->Light[2] = (float)(Luminosity * 0.313725501f);

                // The binary jumps to the common block of SubType 0 (0x00475B25).
                double Gravity = (double)o->Unknown48 + 0.2f;
                o->Unknown48 = (float)Gravity;
                o->Position[2] = (float)(Gravity + o->Position[2]);
                o->Scale += 0.05f;
                break;
            }
            case 5:
            {
                float Luminosity = o->LifeTime * 0.1f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                o->Unknown48 -= 0.1f;     // FSTP: the rest reloads the float

                // signed rand() % 2 (AND 0x80000001 + correction), plus 1; X = X - r * 0.2f * G.
                int Random = rand() % 2 + 1;
                o->Position[0] = (float)(o->Position[0] - (double)Random * 0.2f * o->Unknown48);
                o->Position[2] = o->Unknown48 + o->Position[2];
                o->Scale -= 0.01f;
                break;
            }
            case 6:
            {
                // WorldTime + Unknown48 stays on the sine's x87 stack until the _ftol (0x00475CB9-0x00475CDF).
                // Sine: FSIN instruction.
                double Time = (double)WorldTime + o->Unknown48;
                o->LifeTime = 10;
                o->Position[2] = (float)(sin(Time * 0.0002f) * 20.f + o->Rotation);
                int Angle = (int)Time % 1800;
                o->Light[0] = 0.36f;            // 0x3EB851EC
                o->Light[1] = 0.3f;             // 0x3E99999A
                o->Light[2] = 0.240000010f;     // 0x3E75C290 (one ulp above 0.24f)
                o->Scale = (float)(sin((double)Angle * 0.00174532924f) * 0.5f + 1.8f);
                break;
            }
            case 7:
            {
                // The 1.f stays at the bottom of the x87 stack (0x00475D25) and is the light factor with LifeTime >= 5.
                double Luminosity = 1.f;
                int LifeTime = o->LifeTime;
                float Scale = o->Scale + 0.03f;   // FST [ESP + 0x20] / FSTP Scale, the same float
                o->Scale = Scale;

                // FST (0x00475D4E): Z subtracts the sum still on the x87 stack.
                double Gravity = (double)o->Unknown48 + 1.f;
                o->Unknown48 = (float)Gravity;
                o->Velocity[1] -= 0.1f;
                o->Position[2] = (float)(o->Position[2] - Gravity);
                if (LifeTime < 5)
                {
                    Luminosity = (double)LifeTime * 0.125f;
                    o->Scale = Scale - 0.1f;
                }
                o->Light[0] = (float)(Luminosity * 0.725f);
                o->Light[1] = (float)(Luminosity * 0.572f);
                o->Light[2] = (float)(Luminosity * 0.333f);
                break;
            }
            case 8:
            {
                // FST (0x00475DB9): Scale and Z use the sum still on the x87 stack.
                double Gravity = (double)o->Unknown48 + 0.02f;
                int LifeTime = o->LifeTime;
                o->Unknown48 = (float)Gravity;
                if (LifeTime > 5)
                {
                    o->Scale = (float)(Gravity + o->Scale);
                    o->Position[2] = (float)(Gravity * 20.f + o->Position[2]);
                    float Luminosity = LifeTime * 0.0416666679f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Velocity[0] *= 0.42f;
                    o->Velocity[1] *= 0.42f;
                    o->Velocity[2] *= 0.42f;
                }
                else
                {
                    // 0x00475E0E: discards the sum (FSTP ST0).
                    o->Light[0] *= 0.5f;
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Light[1] *= 0.5f;
                    o->Light[2] *= 0.5f;
                }
                break;
            }
            case 9:
            {
                o->Light[2] = 0.f;
                double Luminosity = (double)o->LifeTime * 0.1f;   // FLD ST0 for the two components
                o->Light[0] = (float)(Luminosity * 0.980392158f);
                o->Light[1] = (float)(Luminosity * 0.614509821f);

                double Gravity = (double)o->Unknown48 + 0.5f;    // FST (0x00475E71)
                o->Unknown48 = (float)Gravity;
                o->Position[2] = (float)(Gravity + o->Position[2]);
                o->Scale += 0.1f;
                break;
            }
            case 10:
            {
                // FST in Light[0] (0x00475E94): the * 0.1f uses the wide value.
                double Luminosity = (double)o->LifeTime * 0.0625f;
                o->Light[0] = (float)Luminosity;
                Luminosity = Luminosity * 0.1f;
                o->Light[1] = (float)Luminosity;
                o->Light[2] = (float)Luminosity;
                o->Scale += 0.05f;
                break;
            }
            }
            break;
        case 0x4DA:
        case 0x4DB:
        case 0x4DC:
        {
            if (o->Frame == 0)
            {
                // signed rand() % 32 (AND 0x8000001F + correction), minus 16.
                o->Velocity[0] = (float)((double)(rand() % 32 - 16) * 0.1f + o->Velocity[0]);
                o->Velocity[1] = (float)((double)(rand() % 32 - 16) * 0.1f + o->Velocity[1]);
                // FST (0x00475F53): Z adds the velocity still on the x87 stack.
                double VelocityZ = (double)(rand() % 32 - 16) * 0.1f + o->Velocity[2];
                o->Velocity[2] = (float)VelocityZ;
                o->Position[0] = o->Position[0] + o->Velocity[0];
                o->Position[1] = o->Position[1] + o->Velocity[1];
                o->Position[2] = (float)(VelocityZ + o->Position[2]);
            }

            // Only the ordered "greater" hits the ground (TEST AH,0x41 / JNZ, 0x00475F83).
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            if (Height > o->Position[2])
            {
                o->Position[2] = (float)Height;
                o->Frame = 1;
                Vector(0.f, 0.f, 0.f, o->Velocity);
            }
            o->Rotation = (float)((double)(rand() % 16) + o->Rotation);    // signed % 16
            break;
        }
        case 0x4D9:
            o->Frame++;
            o->Position[0] = (float)((double)(rand() % 20 - 10) * o->Scale * 2.5f + o->Position[0]);
            o->Position[1] = (float)((double)(rand() % 20 - 10) * o->Scale * 2.5f + o->Position[1]);
            o->Position[2] = (float)((double)(rand() % 20 + 10) * o->Scale * 2.5f + o->Position[2]);
            break;
        case 0x4E1:
        {
            int SubType = o->SubType;   // EBX: read once (SubType only changes at the end)
            if (SubType == 0 || SubType == 3)
            {
                // Angle, sine and cosine on the x87 stack (FSIN / FCOS) until the FSTPs; Y = Start - cos * 40
                // (FSUBR).
                double Angle = ((double)o->LifeTime + o->Velocity[0]) * 0.1f;
                o->Position[0] = (float)(sin(Angle) * 40.f + o->StartPosition[0]);
                o->Position[1] = (float)(o->StartPosition[1] - cos(Angle) * 40.f);
                o->Position[2] = o->Unknown48 + o->Position[2];
                o->Scale -= 0.002f;
            }
            else if (SubType == 2)
            {
                o->Position[0] = o->StartPosition[0];
                o->Position[1] = o->StartPosition[1];
                o->Position[2] = (float)((double)((60 - o->LifeTime) / 10) * o->Unknown48 + o->Position[2]);
                o->Scale -= 0.002f;
            }

            int LifeTime = o->LifeTime;
            if (SubType == 4)
            {
                double Angle = ((double)LifeTime + o->Velocity[0]) * 0.1f;
                o->Position[0] = (float)(sin(Angle) * 40.f + o->StartPosition[0]);
                o->Position[1] = (float)(o->StartPosition[1] - cos(Angle) * 40.f);
                o->Position[2] = o->Unknown48 + o->Position[2];
                o->Scale -= 0.004f;
                if (LifeTime <= 30)
                {
                    o->Light[0] *= 0.909090877f;
                    o->Light[1] *= 0.909090877f;
                    o->Light[2] *= 0.909090877f;
                }
            }
            else if (LifeTime <= 20)
            {
                o->Light[0] *= 0.909090877f;
                o->Light[1] *= 0.909090877f;
                o->Light[2] *= 0.909090877f;
            }

            if (SubType == 0)
            {
                // Owner's action in 13..33 or 56..60 (unsigned bytes); without null test (0x00476144).
                BYTE Action = o->Target->CurrentAction;
                if ((Action >= 0x0D && Action <= 0x21) || (Action >= 0x38 && Action <= 0x3C))
                {
                    o->SubType = 1;
                    if (LifeTime > 20)
                    {
                        LifeTime = 20;
                    }
                    o->LifeTime = LifeTime;
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    VectorCopy(o->Position, o->StartPosition);
                }
            }
            break;
        }
        case 0x4C6:
        {
            double Luminosity = 1.f;
            if (o->LifeTime < 10)
            {
                Luminosity = 1.f - (double)(10 - o->LifeTime) * 0.1f;    // FSUBR
            }
            Vector((float)Luminosity, (float)Luminosity, (float)Luminosity, o->Light);

            float Matrix[3][4];
            vec3_t Position;
            AngleMatrix(o->Angle, Matrix);
            VectorRotate(o->StartPosition, Matrix, Position);
            OBJECT* Owner = o->Target;     // without null test (0x004761EE)
            o->Position[0] = Position[0] + Owner->Position[0];
            o->Position[1] = Position[1] + Owner->Position[1];
            o->Position[2] = Position[2] + Owner->Position[2];
            o->Angle[1] += 5.f;
            o->Scale -= 0.01f;
            break;
        }
        case 0x4C5:
        {
            float Luminosity = o->LifeTime * 0.03125f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            o->Scale += 0.08f;
            VectorAdd(o->Position, o->Velocity, o->Position);
            o->Velocity[0] *= 0.9f;
            o->Velocity[1] *= 0.9f;
            o->Velocity[2] *= 0.9f;

            // The ground height stays on the x87 stack until the sum with half the texture height (FADDP).
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            o->Position[2] = (float)(Height + (double)Bitmaps[o->Type].Height * o->Scale * 0.5f);
            break;
        }
        case 0x4CE:
        {
            // FST (0x004762E1): the * 0.75f uses the wide sine.
            double Scale = sin((double)o->LifeTime * 0.174532920f);
            o->Scale = (float)Scale;
            if (o->SubType == 1)
            {
                o->Scale = (float)(Scale * 0.75f);
                o->Rotation -= 12.f;
            }
            break;
        }
        case 0x4CF:
            if (o->SubType == 99)
            {
                o->Position[0] = o->Target->Position[0];    // without null test (0x0047630C)
                o->Position[1] = o->Target->Position[1];
                o->Position[2] = o->Target->Position[2] + 50.f;
                o->Rotation -= 1.f;
            }
            else
            {
                // FST (0x0047634B): the * 0.75f uses the wide value.
                double Scale = sin((double)o->LifeTime * 0.0872664601f) * 5.f;
                o->Scale = (float)Scale;
                if (o->SubType >= 2)
                {
                    o->Scale = (float)(Scale * 0.75f);
                    o->Rotation -= 12.f;
                }
                // The binary has a CALL in each branch (0x00476366 / 0x00476376), the same argument.
                HandPosition(o);
            }
            break;
        case 0x4D0:
            o->Scale = (float)(sin((double)o->LifeTime * 0.174532920f) * 3.f);
            HandPosition(o);
            break;
        case 0x4D2:
        {
            if (o->SubType == 0)
            {
                o->Scale = (float)(sin((double)o->LifeTime * 0.174532920f) * 3.f + 2.f);
            }
            float Luminosity = o->LifeTime * 0.2f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            break;
        }
        case 0x597:
        {
            o->Unknown48 = (5 - o->LifeTime) * 0.222222224f;
            float Luminosity = o->LifeTime * 0.25f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            break;
        }
        case 0x598:
        {
            // FST (0x0047641D): Scale adds the difference still on the x87 stack. Life goes as float
            // to the frame ([ESP + 0x10]) and the light reloads it.
            double Gravity = (double)o->Unknown48 - 0.2f;
            o->Unknown48 = (float)Gravity;
            float LifeTime = (float)o->LifeTime;
            o->Scale = (float)(sin((double)o->LifeTime * 0.87266463f) + Gravity + 1.f);
            float Luminosity = LifeTime * 0.166666672f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            break;
        }
        case 0x4DF:
            o->Velocity[2] -= 0.5f;
            break;
        case 0x595:
            o->Frame = o->SubType;
            break;
        case 0x4F4:
            if (o->SubType == 6)
            {
                o->Position[0] = o->Position[0] + o->Velocity[0];
                o->Position[1] = o->Position[1] + o->Velocity[1];
                o->Position[2] = o->Velocity[2] + o->Position[2];
                o->Velocity[0] *= 0.95f;
                o->Velocity[1] *= 0.95f;
                o->Velocity[2] += 0.6f;

                // signed rand() % 4 and % 2 (AND 0x80000003 / 0x80000001 + correction).
                o->Position[0] = (float)((double)(rand() % 4 - 2) + o->Position[0]);
                o->Position[1] = (float)((double)(rand() % 4 - 2) + o->Position[1]);
                o->Position[2] = (float)((double)(rand() % 4 - 2) * 0.8f + o->Position[2]);
                o->Scale += 0.05f;
                float Luminosity = o->LifeTime * 0.02f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                o->Rotation = (float)((double)(rand() % 2) + o->Rotation + 1.f);
            }
            else
            {
                // The Visible byte compared with 1 (CMP byte, 0x00476569). No null test.
                OBJECT* Owner = o->Target;
                if (Owner->Visible == 1)
                {
                    o->LifeTime = 50;
                }
                if (o->LifeTime <= 0)
                {
                    Owner->HiddenMesh = 0;   // dword
                    o->Live = false;
                }

                // All on the x87 stack (FSIN) until the FSTP; also runs with the particle dead.
                o->Position[2] = (float)(sin(((double)WorldTime + o->Unknown48) * 0.0002f) * 20.f + o->StartPosition[2]);
            }

            // 0x004765A7, common (SubType 6 falls here and finds no case).
            switch (o->SubType)
            {
            case 1:
            case 4:
                o->Rotation = (float)((double)WorldTime * o->TurningForce[0] * 0.02f + o->StartPosition[1]);
                break;
            case 2:
            case 5:
                o->Rotation = (float)((double)WorldTime * o->TurningForce[0] * -0.02f + o->StartPosition[1]);
                break;
            }
            break;
        case 0x567:
        {
            // FST (0x00476609): Z uses the sum still on the x87 stack; Frame is stored before Z.
            double Gravity = (double)o->Unknown48 + 0.004f;
            o->Unknown48 = (float)Gravity;
            o->Scale -= 0.02f;
            o->Frame = (23 - o->LifeTime) / 6;
            o->Position[2] = (float)(Gravity * 10.f + o->Position[2]);
            break;
        }
        case 0x565:
        {
            int SubType = o->SubType;   // read before the movement (0x00476638)
            o->Position[0] = o->Position[0] + o->Velocity[0];
            o->Position[1] = o->Position[1] + o->Velocity[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            o->Velocity[0] *= 0.95f;
            o->Velocity[1] *= 0.95f;
            float Luminosity = o->LifeTime * 0.1f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            o->Velocity[2] += 0.3f;
            if (SubType == 0)
            {
                o->Scale += 0.07f;
            }
            else
            {
                o->Scale += 0.09f;
            }
            break;
        }
        case 0x566:
        {
            // The same body as 0x4F4 SubType 6, with the light * 0.04f and without the spin switch.
            o->Position[0] = o->Position[0] + o->Velocity[0];
            o->Position[1] = o->Position[1] + o->Velocity[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            o->Velocity[0] *= 0.95f;
            o->Velocity[1] *= 0.95f;
            o->Velocity[2] += 0.6f;
            o->Position[0] = (float)((double)(rand() % 4 - 2) + o->Position[0]);
            o->Position[1] = (float)((double)(rand() % 4 - 2) + o->Position[1]);
            o->Position[2] = (float)((double)(rand() % 4 - 2) * 0.8f + o->Position[2]);
            o->Scale += 0.05f;
            float Luminosity = o->LifeTime * 0.04f;
            Vector(Luminosity, Luminosity, Luminosity, o->Light);
            o->Rotation = (float)((double)(rand() % 2) + o->Rotation + 1.f);
            break;
        }
        }
    }
}

// @ 0x004769A0 - draws each live particle as a sprite of its texture, with the blend by the
// texture's Components and the atlas crop the type asks for.
//
// Different from 5.2: without byRenderOneMore, without TexType (Type is the texture) and only the cases below.
// Each computed argument (u, v, width, height) goes from the x87 stack straight to the argument's float
// (FSTP float ptr [ESP]); the products of an integer by 0.25f / 0.5f are exact.
void RenderParticles(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        PARTICLE* o = &Particles[i];
        if (!o->Live)
        {
            continue;
        }

        // FSTP float ptr in both (0x004769DC / 0x004769E9).
        float Width = Bitmaps[o->Type].Width * o->Scale;
        float Height = Bitmaps[o->Type].Height * o->Scale;
        if (Bitmaps[o->Type].Components == 3)
        {
            EnableAlphaBlend();
        }
        else
        {
            EnableAlphaTest(false);
        }

        switch (o->Type)
        {
        case 0x4A6:
        case 0x4C0:
            // Atlas 4 x 1: frame Frame % 4 (signed remainder), rotation by Angle[0].
            RenderSprite(o->Type, o->Position, Width * 0.25f, Height, o->Light, o->Angle[0], (float)(o->Frame % 4) * 0.25f, 0.f, 0.25f, 1.f);
            break;
        case 0x4AB:
        case 0x4AD:
            if (o->SubType == 5 || o->SubType == 7 || o->SubType == 8)
            {
                RenderSprite(o->Type, o->Position, Width * 0.25f, Height, o->Light, o->Rotation, (float)(o->Frame % 4) * 0.25f, 0.f, 0.25f, 1.f);
            }
            else
            {
                RenderSprite(o->Type, o->Position, Width * 0.25f, Height, o->Light, o->Angle[0], (float)(o->Frame % 4) * 0.25f, 0.f, 0.25f, 1.f);
            }
            break;
        case 0x4B6:
            // Atlas 2 x 2 (Frame / 2 and signed Frame % 2).
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, 0.f, (float)(o->Frame % 2) * 0.5f, (float)(o->Frame / 2) * 0.5f, 0.5f, 0.5f);
            break;
        case 0x4BF:
        case 0x595:
            // Atlas 4 x 4 with margin: the product and the sum stay on the x87 stack and round once,
            // at the argument (the product is exact).
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, 0.f, (float)(o->Frame % 4) * 0.25f + 0.005f, (float)(o->Frame / 4) * 0.25f + 0.005f, 0.24f, 0.24f);
            break;
        case 0x4C4:
            if (o->SubType == 2 || o->SubType == 5)
            {
                EnableAlphaBlendMinus();
            }
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, o->SubType == 6 ? 0.f : o->Rotation, 0.f, 0.f, 1.f, 1.f);
            break;
        case 0x4D9:
        {
            // Atlas 3 x 3 with the 0.25f step of the 4 x 4 (as in the binary: the cell does not cover the
            // whole texture).
            int Frame = o->Frame % 9;
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, 0.f, (float)(Frame % 3) * 0.25f + 0.005f, (float)(Frame / 3) * 0.25f + 0.005f, 0.24f, 0.24f);
            break;
        }
        case 0x4DF:
        {
            // Trail: i % 8 + 22 sprites backwards along Velocity, with the color blended between two
            // Light channels. The Light indices have no floor: with negative LifeTime the remainder comes out
            // negative and the original reads before the vector - preserved. The first sprite (Number 0) comes out
            // with light 0.
            int Count = i % 8 + 22;
            int Color = o->LifeTime / 4 + o->SubType;
            int ColorIndex = Color / 10;
            int ColorFraction = Color % 10;
            if (Count < 0)
            {
                break;
            }

            float Weight1 = (float)(10 - ColorFraction);  // FSTP float ptr [ESP + 0x30]
            float Weight2 = (float)ColorFraction;         // FSTP float ptr [ESP + 0x34]
            int Number = 0;
            do
            {
                vec3_t Light;
                vec3_t Position;
                for (int k = 0; k < 3; k++)
                {
                    // Count (FILD) stays on the x87 stack for the whole iteration; product and difference without
                    // going through float (FMUL, FMUL, FSUBR, FSTP) - hence double.
                    Position[k] = (float)(o->Position[k] - (double)Count * o->Velocity[k] * 0.1f);

                    int Fade = Number;
                    if (Fade >= 10)
                    {
                        Fade = 10;
                    }
                    int Life = o->LifeTime;
                    if (Life >= 10)
                    {
                        Life = 10;
                    }

                    // Products, sum and the two factors on the x87 stack until the FSTP (0x00476DCA).
                    Light[k] = (float)(((double)Weight1 * o->Light[(ColorIndex + k) % 3] + (double)Weight2 * o->Light[(ColorIndex + k + 1) % 3]) * ((double)Life * 0.001f) * Fade);
                }

                RenderSprite(0x4DF, Position, Width, Height, Light, o->Rotation, 0.f, 0.f, 1.f, 1.f);
                Count--;
                Number++;
            } while (Count >= 0);
            break;
        }
        case 0x4E1:
            if (o->SubType == 4)
            {
                RenderSprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation, 0.f, 0.f, 1.f, 1.f);
            }
            else if (o->LifeTime != 60)
            {
                RenderSprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation, 0.f, 0.f, 1.f, 1.f);
            }
            break;
        case 0x4F4:
            if (o->SubType == 0 || o->SubType == 3)
            {
                // Stores the Rotation in the drawing. WorldTime * TurningForce[0] * +-0.02f + StartPosition[1]
                // on the x87 stack, one rounding (FSTP float ptr [ESI - 4]) - hence double.
                if (i % 2 == 0)
                {
                    o->Rotation = (float)((double)WorldTime * o->TurningForce[0] * 0.02f + o->StartPosition[1]);
                }
                else
                {
                    o->Rotation = (float)((double)WorldTime * o->TurningForce[0] * -0.02f + o->StartPosition[1]);
                }
            }
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation, 0.f, 0.f, 1.f, 1.f);
            break;
        case 0x597:
            RenderSprite(o->Type, o->Position, Width * o->Unknown48, Height * 0.3f, o->Light, o->Rotation, 0.11f, 0.11f, 0.99f, 0.99f);
            break;
        default:
            RenderSprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation, 0.f, 0.f, 1.f, 1.f);
            break;
        }
    }
}
