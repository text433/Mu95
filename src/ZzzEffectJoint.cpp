// ZzzEffectJoint.cpp - trails (Joints). Module of the 0.97d binary around CreateJoint 0x0046BEC0,
// DeleteJoint 0x0046DED0 and SearchJoint 0x0046DF10 - in 5.2 the three are in ZzzEffectJoint.cpp, hence
// the name. Comes after ZzzEffectBlurSpark (CreateFire 0x0046AE70, CheckSkull 0x0046B080) and before
// ZzzEffectParticle (CreateParticle 0x004731A0).
//
// Ported in this file:
//   0x0046BEC0  CreateJoint (Ghidra and 5.2 name)
//   0x0046DED0  DeleteJoint (Ghidra and 5.2 name)
//   0x0046DF10  SearchJoint (5.2 name; renamed in Ghidra)
//   0x0046DF60  CreateTail (Ghidra name; CreateTailAxis in 5.2) - NumTails +0x50, MaxTails +0x54,
//               Tails +0x58 (stride 0x30), Scale +0x0C; -0.5 / 0.5 (0x0054DA04 / 0x0054D504)
//   0x0046E100  MoveJoint (Ghidra and 5.2 name; see the function comment)
//   0x004716E0  MoveJoints (Ghidra and 5.2 name)
//   0x00471710  RenderJoints (Ghidra and 5.2 name)
//
// Globals: Joints 0x0809B7B8 (JOINT[500], stride 0x618). Both loops walk with the pointer on the field
// Target (0x0809B7F8 = Joints + 0x40) up to 0x08159ED8 (Joints + 500 * 0x618 + 0x40, signed: JL) and
// read Live / Type / SubType at -0x40 / -0x3C / -0x38.
//
// Constants: SubType -1 = any.
//
// CreateJoint: Joints 0x0809B7B8 (search loop up to 0x08159E98, Leaves, signed), Models 0x05D9D3BC
// (Models[0x186] = MODEL_PLAYER, BMD::TransformPosition 0x0043F9B0), CharacterMachine 0x081F1364
// (PacketSerial +0x580). Calls AngleMatrix 0x004F5340, VectorRotate 0x004F5640, CreateTail
// 0x0046DF60 (here), MoveHumming 0x0043D4B0, CreateSprite 0x00477370 (sprite 0x4CF),
// PlayBuffer 0x00404A60 (sounds 42 / 73), rand 0x0053D633. Switch tables (data after the RET):
// 0x0046DDC8 (Type 0x10A, 5), 0x0046DDDC (0x4E2, 5), 0x0046DDF0 (0x4E6, 15), 0x0046DE2C (0x4E5, 5),
// 0x0046DE40 / 0x0046DE60 (Type - 0x4E9, indices 0..20), 0x0046DE78 / 0x0046DEA0 (0x4EA, 10 and 9).
// Floats: -0.5 / 0.5 (0x0054DA04 / 0x0054D504, the corners), 0.1 (0x0054D9F0, the step), 1.5
// (0x0054D8DC), 130.0 (0x0054D974), 0.01 (0x0054D594), 10.0 (0x0054D488), 0.3 (0x0054D8A0), 4.0 / 8.0
// (0x0054D6B0 / 0x0054D6C0, the tremor), 0.06666667 / 0.1 (0x0054DA38 / 0x0054D4F4), -0.017453292
// (0x0054DA34, degrees -> radians with the sign flipped), -4.0 / -2.0 (0x0054DA24 / 0x0054D9A0). Raw
// Types (0x10A, 0x48E, 0x498, 0x4E1..0x4EE, 0x4FD; 5.2 names not checked).
//
// MoveJoints: MoveJoint 0x0046E100 (here). Walks with the pointer at the base of Joints up to
// 0x08159E98 (Leaves), stride 0x618.
//
// RenderJoints: EnableAlphaBlendMinus 0x0050C690, EnableAlphaBlend 0x0050C610, BindTexture 0x0050C380,
// CreateSprite 0x00477370, crt_ftol 0x0053D6A8 (the (int) cast); OpenGL through the IAT: glColor3f 0x0054D334,
// glColor3fv 0x0054D318, glBegin 0x0054D324, glEnd 0x0054D328, glTexCoord2f 0x0054D31C, glVertex3fv
// 0x0054D300 (the last two read once, in EBP / EBX). Globals: Joints (the loop walks at +0x5F8,
// LifeTime, 0x0809BDB0, up to 0x0815A490), WorldTime 0x05D9B46C. Constants (.rdata): 0.05f
// (0x0054D85C), 0.0625f (0x0054D6D4, tile step), 0.001f (0x0054D500), 50.f (0x0054D598),
// 0.01f (0x0054D4F8), 0.f (0x0054D580), 0.25f (0x0054D8C8); immediates 1.0f and 0.7f (0x3F333333).
// Trails by Type (textures = the Type itself, 0x4E7 uses 0x4E6): 0x10A color by SubType and sprite
// 0x4FD in the middle; 0x4E5 / 0x4E2 SubType 4 with Minus blend; 0x4EC / 0x4ED / 0x4E6 SubType 7 or 10 as
// tile; 0x4E6 / 0x4E7 with scrolling by WorldTime; 0x4EE only the 0-1 quad, color by the tail.

#include "stdafx.h"
#include "ZzzBMD.h"             // Models / BMD::TransformPosition (CreateJoint, Type 0x4E6 SubType 2)
#include "Sound/DSPlaySound.h"  // PlayBuffer (CreateJoint, Type 0x4E5)


// @ 0x0046BEC0 - creates a trail: takes the first free joint (no free slot, nothing), stores Type, SubType,
// Position, Angle, Target / TargetPosition and the first tail (Tails[0], the 4 corners of Scale rotated
// by Angle) and, by Type / SubType, the color, the life, the number of tails, the scale, the speed and the
// direction. Some types already draw the whole trail here (CreateTail loop up to the target). At the end,
// MaxTails is limited to 30. Ghidra and 5.2 name; body from the 0.97d binary (six slices in the
// CreateJoint dossier, stitched by the L_ labels - the addresses of the shared blocks).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the corners of Tails[0] use the joint's OLD Scale (the one of this call is only stored later, in each
//     case) - same as 5.2;
//   - Type 0x10A reads o->Target->Position without testing Target (with NULL Target it reads address 0x10); the
//     SubType 3 tests Target only afterwards. SubTypes 0 / 4 / 10 of 0x4E1, SubType 2 of 0x4E6
//     (BoneTransform) and those of 0x4EA (EyeLeft / EyeRight) also read Target without a test;
//   - Type 0x4E7: LifeTime = 20 comes from ECX (the divisor) left over from the IDIV of rand() % 20, and Light[2]
//     receives (float)MaxTails = 30;
//   - Type 0x4E2 with Skill >= 2: neither Scale nor Light in the first block (Scale stays the old one);
//   - Direction is not zeroed in the prologue (only the cases that store it);
//   - the tail loops re-read MaxTails on each turn; those of Type 0x4E5 / 0x4E6 walk MaxTails - 1
//     times and only undo the step of Position[0..1] ([2] advances);
//   - the cap at the end (MaxTails > 30 -> 30) is signed; MaxTails 200 / 50 become 30.
//
// x87: (TargetPosition - Position) * 0.1f, (Position - step) + StartPosition, the angle in radians
// (Angle[2] * -0.017453292f) and the sin / cos * k products stay on the FPU stack until the FSTP - here
// double. The Scale > 10 test (FCOMP + TEST AH,0x41) does NOT run the body with NaN. The switch(SubType) are
// unsigned (CMP / JA): negative SubType goes to default.
void CreateJoint(int Type, vec3_t Position, vec3_t TargetPosition, vec3_t Angle, int SubType, OBJECT* Target, float Scale, short PKKey, WORD SkillIndex)
{
    JOINT* o;
    float Matrix[3][4];
    float Matrix2[3][4];        // [ESP+0x78]: only SubType 3 of Type 0x4E1 / 0x4FD
    vec3_t p;
    vec3_t Out;
    vec3_t Delta;               // step of the tail loop (copy of StartPosition, with the tremor)
    int Rand;                   // FILD bridge
    int Count;
    int i;
    double fVelocity;           // ST0 that reaches the FSTP of 0x0046D594
    double fAngle;
    double fLight;
    double fTargetZ;
    float Rotation;
    float SpriteScale;
    float TargetX;
    float TargetY;
    float Angle2;

    o = &Joints[0];
    while (o->Live)
    {
        o++;
        if (o >= &Joints[MAX_JOINTS])
        {
            return;
        }
    }

    o->Live = true;
    o->Type = Type;
    o->SubType = SubType;
    o->Collision = false;
    o->PKKey = PKKey;
    o->Skill = (BYTE)SkillIndex;
    o->Velocity = 0.f;
    o->Target = NULL;
    o->Position[0] = Position[0];
    o->Position[1] = Position[1];
    o->Position[2] = Position[2];
    o->Angle[0] = Angle[0];
    o->Angle[1] = Angle[1];
    o->Angle[2] = Angle[2];
    o->Light[0] = 1.f;
    o->Light[1] = 1.f;
    o->Light[2] = 1.f;

    if (Target == NULL)
    {
        o->TargetPosition[0] = TargetPosition[0];
        o->TargetPosition[1] = TargetPosition[1];
        o->TargetPosition[2] = TargetPosition[2];
    }
    else
    {
        if (Type == 0x10A && o->SubType == 2)
        {
            o->TargetPosition[0] = TargetPosition[0];
            o->TargetPosition[1] = TargetPosition[1];
            o->TargetPosition[2] = TargetPosition[2];
        }
        o->Target = Target;
    }

    o->NumTails = 0;
    AngleMatrix(o->Angle, Matrix);

    p[0] = o->Scale * -0.5f;
    p[1] = 0.f;
    p[2] = 0.f;
    VectorRotate(p, Matrix, Out);
    o->Tails[0][0][0] = Out[0] + o->Position[0];
    p[1] = 0.f;
    p[2] = 0.f;
    o->Tails[0][0][1] = Out[1] + o->Position[1];
    o->Tails[0][0][2] = Out[2] + o->Position[2];
    p[0] = o->Scale * 0.5f;
    VectorRotate(p, Matrix, Out);
    o->Tails[0][1][0] = Out[0] + o->Position[0];
    p[0] = 0.f;
    p[1] = 0.f;
    o->Tails[0][1][1] = Out[1] + o->Position[1];
    o->Tails[0][1][2] = Out[2] + o->Position[2];
    p[2] = o->Scale * -0.5f;
    VectorRotate(p, Matrix, Out);
    o->Tails[0][2][0] = Out[0] + o->Position[0];
    p[0] = 0.f;
    p[1] = 0.f;
    o->Tails[0][2][1] = Out[1] + o->Position[1];
    o->Tails[0][2][2] = Out[2] + o->Position[2];
    p[2] = o->Scale * 0.5f;
    VectorRotate(p, Matrix, Out);
    o->Tails[0][3][0] = Out[0] + o->Position[0];
    o->Tails[0][3][1] = Out[1] + o->Position[1];
    o->Tails[0][3][2] = Out[2] + o->Position[2];

    // Dispatch by Type (signed).
    if (Type > 0x4E8)
        goto L_0046D245;
    if (Type == 0x4E8)
        goto L_0046D206;
    if (Type > 0x4E2)
        goto L_0046C4E8;
    if (Type == 0x4E2)
        goto L_0046C36A;
    if (Type > 0x498)
    {
        if (Type == 0x4E1)
            goto L_0046D628;
        goto L_0046DDAC;
    }
    if (Type == 0x498)
        goto L_0046C2D2;
    if (Type == 0x10A)
        goto L_0046C165;
    if (Type == 0x48E)
        goto L_0046D5C0;
    goto L_0046DDAC;

L_0046C165:                                             // Type 0x10A
    o->TargetPosition[0] = o->Target->Position[0];
    o->TargetPosition[1] = o->Target->Position[1];
    o->TargetPosition[2] = o->Target->Position[2];
    switch (o->SubType)
    {
    case 0:
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
        goto L_0046C2B2;
    case 1:
        o->Light[0] = 0.2f;
        o->Light[1] = 0.2f;
        o->Light[2] = 0.2f;
        goto L_0046C2B2;
    case 2:
        o->TargetPosition[0] = TargetPosition[0];
        o->TargetPosition[1] = TargetPosition[1];
        o->TargetPosition[2] = TargetPosition[2];
        o->Light[0] = 1.f;
        o->Light[1] = 0.3f;
        o->Light[2] = 0.3f;
        o->LifeTime = 20;
        o->MaxTails = 5;
        o->Scale = Scale;
        goto L_0046DDAC;
    case 3:
        if (o->Target != NULL)
        {
            o->Light[0] = o->Target->Light[0];
            o->Light[1] = o->Target->Light[1];
            o->Light[2] = o->Target->Light[2];
        }
        else
        {
            o->Light[0] = 0.5f;
            o->Light[1] = 0.f;
            o->Light[2] = 0.f;
        }
        o->Angle[0] = -90.f;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Direction[0] = 0.f;
        Rand = rand() % 500;
        o->Direction[2] = 0.f;
        o->Direction[1] = (float)Rand;
        Rand = rand() % 5;
        o->Velocity = (float)Rand + 5.f;
        goto L_0046C2B2;
    case 4:
        o->Light[0] = 0.4f;
        o->Light[1] = 0.8f;
        o->Light[2] = 0.2f;
        o->LifeTime = 10000;
        o->MaxTails = 30;
        o->Scale = Scale;
        goto L_0046DDAC;
    default:
        goto L_0046C2C3;
    }
L_0046C2B2:
    o->LifeTime = 999999;
    o->MaxTails = 30;
L_0046C2C3:
    o->Scale = Scale;
    goto L_0046DDAC;

L_0046C2D2:                                             // Type 0x498 (the Scale argument is not used)
    o->LifeTime = 100;
    o->MaxTails = 20;
    o->Scale = 10.f;
    if (o->SubType == 0)
    {
        Rand = rand() % 20 + 35;
        o->Direction[2] = (float)Rand;
        Rand = rand() % 20;
        o->LifeTime = 25;
        o->Scale = (float)Rand + 20.f;
    }
    o->TargetPosition[0] = o->Position[0];
    o->Light[0] = 1.f;
    o->Light[1] = 1.f;
    o->Light[2] = 1.f;
    o->TargetPosition[1] = o->Position[1];
    o->TargetPosition[2] = o->Position[2];
    goto L_0046DDAC;

L_0046C36A:                                             // Type 0x4E2
    o->PKKey = 0;
    o->LifeTime = (int)PKKey;
    o->MaxTails = 30;
    switch (o->Skill)
    {
    case 0:
        o->Scale = 20.f;
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.5f;
        break;
    case 1:
        o->Scale = 40.f;
        o->Light[0] = 1.f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.f;
        break;
    }
    switch (o->SubType)
    {
    case 0:
        o->Velocity = 0.f;
        goto L_0046C401;
    case 1:
        o->Velocity = 90.f;
        goto L_0046C401;
    case 2:
        o->Velocity = 180.f;
        goto L_0046C401;
    case 3:
        o->Velocity = 240.f;
    L_0046C401:
        o->Direction[1] = 0.f;
        o->Direction[2] = 0.f;
        o->Direction[0] = Scale * 1.5f;
        break;
    case 4:
        o->Angle[0] = 0.f;
        o->LifeTime = 0;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Scale = Scale;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
        o->MaxTails = 10;
        o->StartPosition[0] = (float)(((double)TargetPosition[0] - o->Position[0]) * 0.1f);
        o->StartPosition[1] = (float)(((double)TargetPosition[1] - o->Position[1]) * 0.1f);
        o->StartPosition[2] = (float)(((double)TargetPosition[2] - o->Position[2]) * 0.1f);
        AngleMatrix(o->Angle, Matrix);
        for (i = 0; i < o->MaxTails; i++)
        {
            o->Position[0] = o->Position[0] + o->StartPosition[0];
            o->Position[1] = o->Position[1] + o->StartPosition[1];
            o->Position[2] = o->StartPosition[2] + o->Position[2];
            CreateTail(o, Matrix);
        }
        break;
    }
    o->TargetPosition[0] = TargetPosition[0];
    o->TargetPosition[1] = TargetPosition[1];
    o->TargetPosition[2] = TargetPosition[2];
    goto L_0046DDAC;

L_0046C4E8:                                             // 0x4E2 < Type < 0x4E8
    if (Type == 0x4E5)
        goto L_0046CB1C;
    if (Type == 0x4E6)
        goto L_0046C540;
    if (Type != 0x4E7)
        goto L_0046DDAC;

    // Type 0x4E7
    o->MaxTails = 30;
    o->Scale = Scale;
    Rand = rand() % 20;
    o->LifeTime = 20;           // MOV [EBP+0x5F8],ECX: the leftover IDIV divisor, not the remainder
    o->Velocity = (float)Rand + 80.f;
    o->Light[2] = (float)o->MaxTails;
    goto L_0046C6C3;

L_0046C540:                                             // Type 0x4E6
    o->Velocity = 50.f;
    o->Scale = Scale;
    o->MaxTails = 30;
    switch (o->SubType)
    {
    case 12:
        o->Light[0] = 1.f;
        o->Light[1] = 0.1f;
        o->Light[2] = 0.1f;
        o->LifeTime = 10;
        goto L_0046DDAC;
    case 13:
        o->Light[0] = 1.f;
        o->Light[1] = 0.1f;
        o->Light[2] = 0.1f;
        o->LifeTime = 2;
        o->SubType = 11;
        goto L_0046DDAC;
    case 11:
        o->Light[0] = 1.f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.1f;
        // falls into case 0
    case 0:
        o->LifeTime = 2;
        goto L_0046DDAC;
    case 1:
        Rand = rand() % 10;
        o->Velocity = (float)Rand + 20.f;
        o->LifeTime = rand() % 8 + 8;
        goto L_0046DDAC;
    case 2:
        o->LifeTime = 2;
        o->Light[0] = 1.f;
        o->Light[1] = 0.1f;
        o->Light[2] = 0.f;
        p[0] = 0.f;
        p[1] = -150.f;
        p[2] = 0.f;
        Models[MODEL_PLAYER].TransformPosition(o->Target->BoneTransform[33], p, o->TargetPosition, true);
        goto L_0046DDAC;
    case 3:
        Count = SkillIndex & 0xFF;
        o->Light[2] = 1.f;
        o->LifeTime = (int)PKKey;
        o->MaxTails = Count;
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->Velocity = (float)Count;
        o->PKKey = -1;
        goto L_0046C6C3;
    case 4:
    case 5:
        o->Velocity = 60.f;
        o->Direction[0] = 0.f;
        o->Direction[1] = 0.f;
        o->Direction[2] = 0.f;
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->LifeTime = 50;
        o->MaxTails = 10;
        o->Light[2] = 1.f;
        VectorCopy(TargetPosition, o->TargetPosition);
        VectorCopy(o->Position, o->StartPosition);
        goto L_0046DDAC;
    case 6:
        o->LifeTime = rand() % 20 + 6;
        Rand = rand() % 10;
        o->Velocity = (float)Rand + 15.f;
        Rand = rand() % 10;
        // A single value on the FPU stack, stored three times (FST, FST, FSTP).
        fLight = (double)Rand * 0.06666667f + 0.1f;
        o->Light[0] = (float)fLight;
        o->Light[1] = (float)fLight;
        o->Light[2] = (float)fLight;
        goto L_0046C6C3;
    case 7:
        o->Velocity = 5.f;
        o->StartPosition[0] = o->Position[0];
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->MaxTails = 3;
        o->LifeTime = 1;
        o->Light[2] = 1.f;
        o->StartPosition[1] = o->Position[1];
        o->StartPosition[2] = o->Position[2];
        MoveHumming(o->Position, o->Angle, o->TargetPosition, 360.f);
        goto L_0046DDAC;
    case 8:
        o->Scale = 5.f;
        Rand = rand() % 10 + 6;
        fVelocity = (double)Rand;   // FILD and direct JMP to the FSTP of Type 0x4E9 / SubType 0
        goto L_0046D594;
    case 9:
        o->LifeTime = 30;
        Rand = rand() % 20;
        o->Velocity = (float)Rand + 80.f;
        Rand = rand() % 10;
        fLight = (double)Rand * 0.06666667f + 0.1f;
        o->Light[0] = (float)fLight;
        o->Light[1] = (float)fLight;
        o->Light[2] = (float)fLight;
        goto L_0046C6C3;
    case 10:
        o->Scale = Scale;
        o->Angle[0] = 0.f;
        o->LifeTime = 0;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Light[0] = 0.3f;
        o->Light[1] = 0.3f;
        o->MaxTails = 10;
        o->Light[2] = 1.f;
        o->StartPosition[0] = (float)(((double)TargetPosition[0] - o->Position[0]) * 0.1f);
        o->StartPosition[1] = (float)(((double)TargetPosition[1] - o->Position[1]) * 0.1f);
        Delta[0] = o->StartPosition[0];
        Delta[1] = o->StartPosition[1];
        o->StartPosition[2] = (float)(((double)TargetPosition[2] - o->Position[2]) * 0.1f);
        Delta[2] = o->StartPosition[2];
        AngleMatrix(o->Angle, Matrix);
        for (i = 0; i < o->MaxTails - 1; i++)
        {
            // Tremor only in x / y (Delta[2] is never rewritten), undone after CreateTail.
            if (o->Target == NULL)
            {
                Rand = rand() % 8;
                Delta[0] = (float)((double)Rand + o->StartPosition[0] - 4.f);
                Rand = rand() % 8;
                Delta[1] = (float)((double)Rand + o->StartPosition[1] - 4.f);
            }
            else
            {
                Rand = rand() % 16;
                Delta[0] = (float)((double)Rand + o->StartPosition[0] - 8.f);
                Rand = rand() % 16;
                Delta[1] = (float)((double)Rand + o->StartPosition[1] - 8.f);
            }
            o->Position[0] = Delta[0] + o->Position[0];
            o->Position[1] = Delta[1] + o->Position[1];
            o->Position[2] = Delta[2] + o->Position[2];
            CreateTail(o, Matrix);
            o->Position[0] = (float)(((double)o->Position[0] - Delta[0]) + o->StartPosition[0]);
            o->Position[1] = (float)(((double)o->Position[1] - Delta[1]) + o->StartPosition[1]);
        }
        goto L_0046C9FE;
    case 14:
        o->Scale = Scale;
        o->Angle[0] = 0.f;
        o->LifeTime = 0;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Light[0] = 0.3f;
        o->Light[1] = 0.3f;
        o->MaxTails = 10;
        o->Light[2] = 1.f;
        o->StartPosition[0] = (float)(((double)TargetPosition[0] - o->Position[0]) * 0.1f);
        Delta[0] = o->StartPosition[0];
        o->StartPosition[1] = (float)(((double)TargetPosition[1] - o->Position[1]) * 0.1f);
        Delta[1] = o->StartPosition[1];
        o->StartPosition[2] = (float)(((double)TargetPosition[2] - o->Position[2]) * 0.1f);
        Delta[2] = o->StartPosition[2];
        AngleMatrix(o->Angle, Matrix);
        for (i = 0; i < o->MaxTails - 1; i++)
        {
            // Both branches make the same copy (0x0046CAAE / 0x0046CABE): no tremor.
            if (o->Target == NULL)
            {
                Delta[0] = o->StartPosition[0];
                Delta[1] = o->StartPosition[1];
            }
            else
            {
                Delta[0] = o->StartPosition[0];
                Delta[1] = o->StartPosition[1];
            }
            o->Position[0] = Delta[0] + o->Position[0];
            o->Position[1] = Delta[1] + o->Position[1];
            o->Position[2] = Delta[2] + o->Position[2];
            CreateTail(o, Matrix);
            o->Position[0] = (float)(((double)o->Position[0] - Delta[0]) + o->StartPosition[0]);
            o->Position[1] = (float)(((double)o->Position[1] - Delta[1]) + o->StartPosition[1]);
        }
        goto L_0046C9FE;
    default:
        goto L_0046DDAC;
    }

L_0046C9FE:                                             // end of the tail loops: Position = target
    VectorCopy(o->TargetPosition, o->Position);
    goto L_0046DDAC;

L_0046C6C3:
    o->StartPosition[0] = o->Position[0];
    o->StartPosition[1] = o->Position[1];
    o->StartPosition[2] = o->Position[2];
    goto L_0046DDAC;

L_0046CB1C:                                             // Type 0x4E5
    switch (o->SubType)
    {
    case 0:
        // DELIBERATE DEVIATION (memory protection): 0x0046CB2F-0x0046CDE9 opens the CharacterMachine
        // (ProtHash584 FindIndex / Insert / Decrypt embedded, g_ProtHash table 0x055C4C20) and
        // 0x0046CDF1-0x0046CFEF (+ 0x0046D01C-0x0046D02E) closes it (FindIndex / Encrypt embedded). Here
        // the read is direct. rand() not consumed: 0x584 (1412) in the normal unlock (0x0046CFB8).
        o->Unknown613 = CharacterMachine->PacketSerial;
        o->Velocity = 70.f;
        o->LifeTime = 49;
        o->Scale = Scale;
        o->MaxTails = 6;
        goto L_0046DDAC;
    case 1:
        o->Velocity = 70.f;
        o->LifeTime = 49;
        o->Scale = Scale;
        o->MaxTails = 6;
        PlayBuffer(SOUND_BRANDISH_SWORD03, NULL, 0);
        goto L_0046DDAC;
    case 2:
        o->Velocity = 50.f;
        o->Scale = Scale;
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.5f;
        o->LifeTime = 20;
        o->MaxTails = 3;
        o->StartPosition[0] = o->Position[0];
        o->StartPosition[1] = o->Position[1];
        o->StartPosition[2] = o->Position[2];
        goto L_0046DDAC;
    case 3:
        o->Velocity = 140.f;
        o->LifeTime = 49;
        o->Scale = Scale;
        o->MaxTails = 10;
        o->Light[0] = 1.f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.1f;
        PlayBuffer(SOUND_PHOENIXEXP, NULL, 0);
        goto L_0046DDAC;
    case 4:
        o->Angle[0] = 0.f;
        o->LifeTime = 0;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Scale = Scale;
        o->Light[0] = 0.3f;
        o->Light[1] = 0.3f;
        o->MaxTails = 10;
        o->Light[2] = 1.f;
        o->StartPosition[0] = (float)(((double)TargetPosition[0] - o->Position[0]) * 0.1f);
        Delta[0] = o->StartPosition[0];
        o->StartPosition[1] = (float)(((double)TargetPosition[1] - o->Position[1]) * 0.1f);
        Delta[1] = o->StartPosition[1];
        o->StartPosition[2] = (float)(((double)TargetPosition[2] - o->Position[2]) * 0.1f);
        Delta[2] = o->StartPosition[2];
        AngleMatrix(o->Angle, Matrix);
        for (i = 0; i < o->MaxTails - 1; i++)
        {
            // Both branches make the same copy (0x0046D194).
            if (o->Target == NULL)
            {
                Delta[0] = o->StartPosition[0];
                Delta[1] = o->StartPosition[1];
            }
            else
            {
                Delta[0] = o->StartPosition[0];
                Delta[1] = o->StartPosition[1];
            }
            o->Position[0] = Delta[0] + o->Position[0];
            o->Position[1] = Delta[1] + o->Position[1];
            o->Position[2] = Delta[2] + o->Position[2];
            CreateTail(o, Matrix);
            o->Position[0] = (float)(((double)o->Position[0] - Delta[0]) + o->StartPosition[0]);
            o->Position[1] = (float)(((double)o->Position[1] - Delta[1]) + o->StartPosition[1]);
        }
        goto L_0046C9FE;
    default:
        goto L_0046DDAC;
    }

L_0046D206:                                             // Type 0x4E8
    // TargetPosition[0..1] read before and rewritten equal after the FSTP of [2].
    fTargetZ = (double)o->TargetPosition[2] + 130.f;
    TargetX = o->TargetPosition[0];
    TargetY = o->TargetPosition[1];
    o->Scale = 70.f;
    o->Velocity = 50.f;
    o->MaxTails = 8;
    o->LifeTime = 20;
    o->TargetPosition[2] = (float)fTargetZ;
    o->TargetPosition[0] = TargetX;
    o->TargetPosition[1] = TargetY;
    goto L_0046DDAC;

L_0046D245:                                             // Type > 0x4E8: switch (Type - 0x4E9), 0..20
    switch (Type)
    {
    case 0x4E9:
        goto L_0046D4CC;
    case 0x4EA:
        goto L_0046D26A;
    case 0x4EB:
        goto L_0046D38A;
    case 0x4EC:
        goto L_0046D4A2;
    case 0x4ED:
        goto L_0046D5C0;
    case 0x4EE:
        goto L_0046DCE9;
    case 0x4FD:
        goto L_0046D628;
    default:
        goto L_0046DDAC;
    }

L_0046D26A:                                             // Type 0x4EA
    o->Scale = Scale;
    switch (o->SubType)
    {
    case 9:
        o->Light[0] = 0.2f;
        o->Light[1] = 0.2f;
        o->Light[2] = 0.2f;
        // falls into the next block
    case 0:
    case 1:
    case 6:
    case 7:
        o->LifeTime = 120;
        o->MaxTails = 8;
        o->Velocity = 3.f;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
        o->LifeTime = 999999999;
        if (o->SubType == 5)
        {
            o->MaxTails = 10;
        }
        else
        {
            o->MaxTails = 20;
        }
        if (o->SubType == 3)
        {
            o->Position[0] = o->Target->EyeRight[0];
            o->Position[1] = o->Target->EyeRight[1];
            o->Position[2] = o->Target->EyeRight[2];
        }
        else
        {
            o->Position[0] = o->Target->EyeLeft[0];
            o->Position[1] = o->Target->EyeLeft[1];
            o->Position[2] = o->Target->EyeLeft[2];
        }
        break;
    }
    switch (o->SubType)
    {
    case 0:
    case 6:
        o->Light[0] = 0.4f;
        o->Light[1] = 0.3f;
        o->Light[2] = 0.2f;
        break;
    case 1:
        o->Light[2] = 0.5f;
        o->Light[0] = 0.1f;
        o->Light[1] = 0.1f;
        break;
    case 2:
    case 3:
    case 5:
        o->Light[0] = 0.5f;
        o->Light[1] = 0.1f;
        o->Light[2] = 1.f;
        break;
    case 4:
        o->Light[0] = 0.3f;
        o->Light[1] = 0.15f;
        o->Light[2] = 0.1f;
        break;
    case 8:
        o->Light[0] = 1.f;
        o->Light[1] = 0.f;
        o->Light[2] = 0.5f;
        break;
    }
    goto L_0046DDAC;

L_0046D38A:                                             // Type 0x4EB
    o->LifeTime = 12;
    o->Scale = Scale;
    o->Velocity = 0.f;
    o->MaxTails = 2;
    if (o->SubType == 6)
    {
        o->MaxTails = 4;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 0.5f;
        goto L_0046DDAC;
    }
    if (o->SubType == 7)
    {
        o->MaxTails = 4;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 0.f;
        goto L_0046DDAC;
    }
    if (o->SubType == 4)
    {
        o->LifeTime = 30;
        Rand = rand() % 64 - 32;
        o->TargetPosition[1] = -10.f;
        o->TargetPosition[2] = 0.f;
        o->TargetPosition[0] = (float)Rand;
        goto L_0046DDAC;
    }
    if (o->SubType != 5)
        goto L_0046DDAC;
    Rand = rand() % 10 - 5;
    o->Scale = (float)Rand + o->Scale;
    Rand = rand() % 20 + 6;
    o->Velocity = (float)Rand;
    Count = rand() % 8;
    o->MaxTails = 8;
    o->LifeTime = Count + 8;
    goto L_0046DD9F;

L_0046D4A2:                                             // Type 0x4EC
    o->Velocity = 70.f;
    o->LifeTime = 49;
    o->Scale = Scale;
    o->MaxTails = 6;
    goto L_0046DDAC;

L_0046D4CC:                                             // Type 0x4E9
    if (o->SubType == 0)
        goto L_0046D575;
    if (o->SubType == 1)
        goto L_0046D52A;
    if (o->SubType != 2)
        goto L_0046DDAC;
    o->Scale = 4.f;
    o->Velocity = 30.f;
    Count = rand() % 4;
    o->MaxTails = 2;
    o->LifeTime = Count + 4;
    o->Light[0] = 0.3f;
    o->Light[1] = 0.3f;
    o->Light[2] = 1.f;
    goto L_0046DDAC;

L_0046D52A:                                             // Type 0x4E9, SubType 1
    o->Scale = 2.f;
    Rand = rand() % 20 + 16;
    o->Velocity = (float)Rand;
    Count = rand() % 4;
    o->MaxTails = 2;
    o->LifeTime = Count + 4;
    goto L_0046DD9F;

L_0046D575:                                             // Type 0x4E9, SubType 0
    o->Scale = 2.f;
    Rand = rand() % 20 + 6;
    fVelocity = (double)Rand;
L_0046D594:                                             // also of Type 0x4E6 / SubType 8
    o->Velocity = (float)fVelocity;
    Count = rand() % 8;
    o->MaxTails = 2;
    o->LifeTime = Count + 8;
    goto L_0046DD9F;

L_0046D5C0:                                             // Type 0x4ED and Type 0x48E
    o->Velocity = 40.f;
    o->Scale = 60.f;
    o->MaxTails = 30;
    o->LifeTime = 2;
    if (o->SubType == 0)
        goto L_0046DD9F;
    if (o->Type != 0x4ED)
        goto L_0046D60F;
    o->Light[0] = 0.35f;
    o->Light[1] = 0.1f;
    o->Light[2] = 1.f;
    goto L_0046DDAC;

L_0046D60F:                                             // Type 0x48E, SubType != 0
    o->Light[0] = 0.f;
    o->Light[1] = 0.3f;
    o->Light[2] = 1.f;
    goto L_0046DDAC;

L_0046D628:                                             // Type 0x4E1 and Type 0x4FD
    o->LifeTime = 100;
    o->MaxTails = 20;
    o->Scale = 10.f;
    if (o->SubType != 0)
        goto L_0046D6FB;
    o->Scale = Scale;
    Rand = rand() % 150;
    o->Direction[2] = (float)Rand * 0.01f;
    Rand = rand() % 500 - 250;
    o->Direction[1] = (float)Rand;
    // FCOMP 10.0 + TEST AH,0x41: jumps with Scale <= 10 and with NaN.
    if (o->Scale <= 10.f || o->Scale != o->Scale)
        goto L_0046D6D9;
    o->LifeTime = 50;
    Rand = rand() % 250 + 200;
L_0046D6CD:                                             // also of SubType 10 (0x0046DB13)
    o->Direction[2] = (float)Rand * 0.01f;
L_0046D6D9:                                             // also of SubType 10 (0x0046DAE8)
    o->Light[0] = o->Target->Light[0];
    o->Light[1] = o->Target->Light[1];
    o->Light[2] = o->Target->Light[2];
    goto L_0046DCCC;

L_0046D6FB:
    if (o->SubType == 2)
    {
        Rand = rand() % 20 + 35;
        o->Scale = Scale;
        o->Direction[2] = (float)Rand;
        Count = rand() % 50;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
        o->LifeTime = Count + 25;
        goto L_0046DCCC;
    }
    if (o->SubType == 3)
    {
        o->Velocity = 50.f;
        o->Angle[0] = 0.f;
        o->Scale = Scale;
        o->LifeTime = 5;
        o->MaxTails = 10;
        o->Angle[1] = 45.f;
        o->Angle[2] = -90.f;
        AngleMatrix(o->Angle, Matrix2);
        p[0] = 0.f;
        p[1] = 100.f;
        p[2] = 0.f;
        VectorRotate(p, Matrix2, Out);
        o->Position[0] = Out[0] + o->Position[0];
        o->Position[1] = Out[1] + o->Position[1];
        o->Position[2] = Out[2] + o->Position[2];
        // CreateSprite arguments: rand() % 360 (Rotation) before rand() % 8 (Scale). The light
        // passed is still the one from the prologue; the (1, 1, 1) of this branch comes after the CALL.
        Rand = rand() % 360;
        Rotation = (float)Rand;
        Rand = rand() % 8 + 8;
        SpriteScale = (float)Rand * 0.3f;
        CreateSprite(BITMAP_SHINY + 1, o->Position, SpriteScale, o->Light, NULL, Rotation, 0);
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
        o->Angle[0] = o->Angle[0] * -1.f;
        o->Angle[1] = o->Angle[1] * -1.f;
        o->Angle[2] = o->Angle[2] * -1.f;
        goto L_0046DCCC;
    }
    if (o->SubType == 4 || o->SubType == 6 || o->SubType == 12)
        goto L_0046DBC9;
    if (o->SubType == 5)
    {
        o->LifeTime = 2;
        o->MaxTails = 3;
        Rand = rand() % 3;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
        Rand += 40;
        o->Direction[2] = -(float)Rand;
        goto L_0046DCCC;
    }
    if (o->SubType == 7)
    {
        o->Light[2] = 1.f;
        o->Light[0] = 0.2f;
        o->Light[1] = 0.2f;
        Count = rand();
        o->MaxTails = 15;
        Count %= 10;
        o->Unknown614 = Count;
        o->LifeTime = Count + 30;
        Rand = rand();
        o->Scale = 30.f;
        Rand %= 3000;
        o->Direction[0] = (float)Rand;
        goto L_0046DCCC;
    }
    if (o->SubType == 8)
    {
        p[0] = 0.f;
        o->Angle[0] = 0.f;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Direction[0] = 0.f;
        o->Direction[1] = 0.f;
        o->Direction[2] = 0.f;
        o->StartPosition[0] = o->Position[0];
        o->StartPosition[1] = o->Position[1];
        o->StartPosition[2] = o->Position[2];
        p[1] = -50.f;
        p[2] = 0.f;
        AngleMatrix(o->TargetPosition, Matrix);         // the angles are the TargetPosition (+0x44)
        VectorRotate(p, Matrix, Out);
        o->Position[0] = Out[0] + o->StartPosition[0];
        o->Position[1] = Out[1] + o->StartPosition[1];
        o->Position[2] = Out[2] + o->StartPosition[2];
        goto L_0046DCCC;
    }
    if (o->SubType == 9)
    {
        o->Angle[0] = 0.f;
        o->LifeTime = 0;
        o->Angle[1] = 0.f;
        o->Angle[2] = 0.f;
        o->Scale = Scale;
        o->Light[0] = 0.3f;
        o->Light[1] = 0.3f;
        o->MaxTails = 10;
        o->Light[2] = 1.f;
        o->StartPosition[0] = (float)(((double)TargetPosition[0] - o->Position[0]) * 0.1f);
        o->StartPosition[1] = (float)(((double)TargetPosition[1] - o->Position[1]) * 0.1f);
        o->StartPosition[2] = (float)(((double)TargetPosition[2] - o->Position[2]) * 0.1f);
        AngleMatrix(o->Angle, Matrix);
        for (i = 0; i < o->MaxTails; i++)
        {
            o->Position[0] = o->Position[0] + o->StartPosition[0];
            o->Position[1] = o->Position[1] + o->StartPosition[1];
            o->Position[2] = o->StartPosition[2] + o->Position[2];
            CreateTail(o, Matrix);
        }
        goto L_0046DCCC;
    }
    if (o->SubType == 10)
    {
        o->Scale = Scale;
        Rand = rand() % 150;
        o->Direction[2] = (float)Rand * 0.01f;
        Rand = rand() % 500 - 250;
        o->Direction[1] = (float)Rand;
        if (o->Scale <= 10.f || o->Scale != o->Scale)
            goto L_0046D6D9;
        o->LifeTime = 50;
        Rand = rand() % 250 + 200;
        goto L_0046D6CD;
    }
    if (o->SubType == 11)
    {
        o->Light[2] = 1.f;
        o->Light[0] = 0.2f;
        o->Light[1] = 0.2f;
        o->Unknown614 = 0;
        o->LifeTime = 30;
        o->MaxTails = 15;
        Rand = rand();
        o->Scale = 30.f;
        Rand %= 3000;
        o->Direction[0] = (float)Rand;
        goto L_0046DCCC;
    }
    if (o->SubType == 13)
    {
        Rand = rand() % 20 + 35;
        o->Scale = Scale;
        o->Direction[2] = (float)Rand;
        Count = rand() % 50;
        o->Light[0] = 0.5f;
        o->Light[1] = 0.5f;
        o->Light[2] = 0.5f;
        o->LifeTime = Count + 25;
        goto L_0046DCCC;
    }
    goto L_0046DCCC;

L_0046DBC9:                                             // Type 0x4E1 / 0x4FD, SubType 4, 6 and 12
    o->Scale = Scale;
    if (o->SubType == 12)
    {
        o->LifeTime = 70;
        o->MaxTails = 50;
        o->Light[0] = 0.1f;
        o->Light[1] = 0.1f;
        o->Light[2] = 1.f;
        Rand = rand() % 360;
        o->Direction[0] = (float)Rand;
        fAngle = (double)o->Angle[2] * -0.017453292f;
        o->Direction[1] = (float)(sin(fAngle) * -4.f);
        o->Direction[2] = (float)(cos(fAngle) * -4.f);
        goto L_0046DCCC;
    }
    if (o->SubType == 6)
    {
        o->LifeTime = 20;       // ECX = 0x14 stored at 0x0046D62B, intact up to here
        o->MaxTails = 30;
        o->Light[0] = 1.f;
        o->Light[1] = 1.f;
        o->Light[2] = 1.f;
    }
    else
    {
        o->LifeTime = 110;
        o->MaxTails = 200;
        o->Light[0] = o->Target->Light[0];
        o->Light[1] = o->Target->Light[1];
        o->Light[2] = o->Target->Light[2];
    }
    Rand = rand() % 360;
    o->Direction[0] = (float)Rand;
    fAngle = (double)o->Angle[2] * -0.017453292f;
    o->Direction[1] = (float)(sin(fAngle) * -2.f);
    o->Direction[2] = (float)(cos(fAngle) * -2.f);

L_0046DCCC:
    o->TargetPosition[0] = TargetPosition[0];
    o->TargetPosition[1] = TargetPosition[1];
    o->TargetPosition[2] = TargetPosition[2];
    goto L_0046DDAC;

L_0046DCE9:                                             // Type 0x4EE
    // FLD Angle[2] / FADD 30 / FST Angle[2] / FSTP Direction[2]: the same value in both.
    o->Velocity = 0.f;
    Angle2 = o->Angle[2] + 30.f;
    o->Scale = Scale;
    o->TargetPosition[2] = o->Position[2];
    o->Angle[2] = Angle2;
    o->Direction[2] = Angle2;
    o->TargetPosition[0] = o->Position[0];
    o->TargetPosition[1] = o->Position[1];
    o->MaxTails = 18;
    o->NumTails = -1;
    o->LifeTime = 20;
    p[0] = 0.f;
    p[1] = -180.f;
    p[2] = 0.f;
    o->Direction[0] = o->Angle[0];
    o->Direction[1] = o->Angle[1];
    AngleMatrix(o->Angle, Matrix);
    VectorRotate(p, Matrix, Out);
    o->Position[0] = Out[0] + o->Position[0];
    o->Position[1] = Out[1] + o->Position[1];
    o->Position[2] = Out[2] + o->Position[2];

L_0046DD9F:
    o->Light[0] = 1.f;
    o->Light[1] = 1.f;
    o->Light[2] = 1.f;

L_0046DDAC:
    if (o->MaxTails > 30)
    {
        o->MaxTails = 30;
    }
}

// @ 0x0046DED0 - kills (Live = 0) every live joint with this Type and this Target, and with this SubType
// (or any, with -1). Only the Live byte is stored; it does not stop at the first one.
//
// Differs from 5.2: without the branch that, with NULL Target, erases every joint of the Type - here NULL has to be
// equal to the joint's Target.
void DeleteJoint(int Type, OBJECT* Target, int SubType)
{
    for (int i = 0; i < MAX_JOINTS; i++)
    {
        JOINT* o = &Joints[i];
        if (o->Live && o->Type == Type && o->Target == Target && (SubType == -1 || o->SubType == SubType))
        {
            o->Live = false;
        }
    }
}

// @ 0x0046DF10 - is there a live joint with this Type, this Target and this SubType (or any, with -1)?
// Returns on the first. Only AL is the result (the caller does AND EAX,0xFF, 0x0044F44E).
bool SearchJoint(int Type, OBJECT* Target, int SubType)
{
    for (int i = 0; i < MAX_JOINTS; i++)
    {
        JOINT* o = &Joints[i];
        if (o->Live && o->Type == Type && o->Target == Target && (SubType == -1 || o->SubType == SubType))
        {
            return true;
        }
    }
    return false;
}

// @ 0x0046DF60 - pushes the tails one position (Tails[j] -> Tails[j + 1], up to MaxTails - 1) and stores the
// new Tails[0]: the four corners (-0.5 / +0.5 of Scale in X, then in Z) rotated by the Matrix and
// added to Position. The CreateTailAxis(o, Matrix, 0) of 5.2, without the axis parameter.
//
// x87: each Scale * k goes to memory as float (p); each corner is Position[i] + o->Position[i] with
// a single rounding, at the FSTP of the field.
void CreateTail(JOINT* o, float Matrix[3][4])
{
    vec3_t p;
    vec3_t Position;

    o->NumTails++;
    if (o->NumTails > o->MaxTails - 1)
    {
        o->NumTails = o->MaxTails - 1;
    }

    for (int j = o->NumTails - 1; j >= 0; j--)
    {
        for (int k = 0; k < 4; k++)
        {
            VectorCopy(o->Tails[j][k], o->Tails[j + 1][k]);
        }
    }

    p[0] = o->Scale * -0.5f;
    p[1] = 0.f;
    p[2] = 0.f;
    VectorRotate(p, Matrix, Position);
    o->Tails[0][0][0] = Position[0] + o->Position[0];
    o->Tails[0][0][1] = Position[1] + o->Position[1];
    o->Tails[0][0][2] = Position[2] + o->Position[2];

    p[1] = 0.f;
    p[2] = 0.f;
    p[0] = o->Scale * 0.5f;
    VectorRotate(p, Matrix, Position);
    o->Tails[0][1][0] = Position[0] + o->Position[0];
    o->Tails[0][1][1] = Position[1] + o->Position[1];
    o->Tails[0][1][2] = Position[2] + o->Position[2];

    p[0] = 0.f;
    p[1] = 0.f;
    p[2] = o->Scale * -0.5f;
    VectorRotate(p, Matrix, Position);
    o->Tails[0][2][0] = Position[0] + o->Position[0];
    o->Tails[0][2][1] = Position[1] + o->Position[1];
    o->Tails[0][2][2] = Position[2] + o->Position[2];

    p[0] = 0.f;
    p[1] = 0.f;
    p[2] = o->Scale * 0.5f;
    VectorRotate(p, Matrix, Position);
    o->Tails[0][3][0] = Position[0] + o->Position[0];
    o->Tails[0][3][1] = Position[1] + o->Position[1];
    o->Tails[0][3][2] = Position[2] + o->Position[2];
}

// @ 0x0046E100 - moves a trail: rotates Position by -Velocity (except Type 0x4EE) and, by Type /
// SubType, follows the Target, rotates the Angle, lights the ground, drops sprites / particles and creates
// effects; at the end (0x0047157B) stores Light[2], creates the tail, spends the life and, with the life over,
// kills the joint. Ghidra and 5.2 name; body from the 0.97d binary (eleven slices in the MoveJoint dossier,
// stitched by the L_ labels - the addresses of the shared blocks).
//
// DELIBERATE DEVIATION (memory protection): at each read of MoveSceneFrame the original goes through the
// g_ProtHash table (0x055C4C20: Hash / ProtHash584_FindIndex / _Insert / ProtHash4_Decrypt and the
// inline ProtHash4_Encrypt, which at the end rewrites the 4 bytes of MoveSceneFrame with 4 rand() - garbage, which
// the protection undoes on the next read). The port reads MoveSceneFrame directly and does NOT spend those rand().
// The only game effect in blocks 0x0046E51C-0x0046E797 and 0x0047076F-0x00470C04 is k / Frame =
// MoveSceneFrame. The game rand() calls (including the three discarded at 0x0047052C / 31 / 36) stay.
//
// x87: what the original leaves on the stack between two computations is double here (commented where it happens).
// The ST0 that crosses the slices up to L_0047157B (FSTP Light[2]) goes in the variable Light2 (double) and the
// goto L_0047157B. Comparisons with NaN: the original's test fires with NaN, the written
// condition too. No local is initialized at the declaration (the gotos cross declarations).
void MoveJoint(JOINT* o, int iIndex)
{
    float  Matrix[3][4];        // ESP0+0xC8: AngleMatrix of the prologue; goes to the CreateTail at the end
    float  M98[3][4];           // ESP0+0x98
    float  M68[3][4];           // ESP0+0x68
    vec3_t p;                   // ESP0+0x44
    vec3_t Position;            // ESP0+0x38 (output of the prologue's VectorRotate; it is not o->Position)
    vec3_t out;
    vec3_t ang;
    vec3_t ang50;
    vec3_t d;
    vec3_t lt;
    vec3_t vec;
    vec3_t tp;
    vec3_t Sword;
    float  dx, dy;
    float  Distance, speed, fRot, fScale, Dist14, Dir18, oldAngle2, Tmp18f, Tmp14f, a0, l, tp1, S18, R14, Vz50, Tmp54, Vy60, Vx5c;
    float  angA;
    vec3_t q, ang2, ang3, p2, v, pos44, pos2c, light50;
    float* target;
    float* pLight;
    double Dist, dir2, m, w2, H, u, mm, T, base, val, V1, V2, tp0, kc;
    int    Frame, Seed, s5, r3, r4, r5, r6, Life, Life14, Tmp14, Tmp18, act;
    float  Luminosity, Inverse;
    float  a1, v1, v2, w, s, C, C60, C64;
    double A, B, X, sinX, cosX, Y, cosY, v0, v0s, f, z, dz, Light2;
    int    Type, k, t, t2, t3, i, n, c, iV, iLifeTime, iLifeTimeMinus10, r, r1, r2;

    dx = o->Position[0] - o->TargetPosition[0];
    dy = o->Position[1] - o->TargetPosition[1];

    if (o->Type != 0x4EE)
    {
        AngleMatrix(o->Angle, Matrix);
        p[1] = -o->Velocity;
        p[0] = 0;
        p[2] = 0;
        VectorRotate(p, Matrix, Position);
        o->Position[0] = Position[0] + o->Position[0];
        o->Position[1] = Position[1] + o->Position[1];
        o->Position[2] = Position[2] + o->Position[2];
    }

    Type = o->Type;
    if (Type > 0x4E8) goto L_0046fc6c;
    if (Type == 0x4E8) goto L_0046fb61;
    if (Type > 0x4E2) goto L_0046eb2e;
    if (Type == 0x4E2) goto L_0046e97f;
    if (Type > 0x498) goto L_0046e96f;
    if (Type == 0x498) goto L_0046e913;
    if (Type == 0x10A) goto L_0046e1e4;
    if (Type == 0x48E) goto L_004702fb;
    goto L_0047157e;

L_0046e1e4:                                             // Type 0x10A
    if (o->SubType == 2)
    {
        if (o->Target == NULL || !o->Target->Live)
        {
            o->Target = NULL;
            goto L_0047157e;
        }
        iLifeTime = o->LifeTime;
        iLifeTimeMinus10 = o->LifeTime - 10;
        o->Scale = (float)iLifeTime * 3.0f;
        f = (double)(float)iLifeTimeMinus10 * 0.1f;     // stays on the x87 stack until the clamp
        if (f < 0.0)
            Luminosity = 0.0f;
        else if (f < 1.0 || f != f)                     // NaN passes intact (FCOM + TEST AH,1)
            Luminosity = (float)f;
        else
            Luminosity = 1.0f;
        Inverse = 1.0f - Luminosity;
        GetMagicScrew(iIndex * 17721, vec, 1.4f);
        v0 = (double)vec[0] * 300.0f;                   // vec[0] stays on the x87 stack until TargetPosition[0] is added
        vec[1] = vec[1] * 300.0f;
        vec[2] = vec[2] * 300.0f;
        vec[0] = (float)(v0 + o->TargetPosition[0]);
        vec[1] = vec[1] + o->TargetPosition[1];
        vec[2] = vec[2] + o->TargetPosition[2];
        Sword[0] = o->Target->m_vPosSword[0];            // raw copy (MOV dword)
        Sword[1] = o->Target->m_vPosSword[1];
        Sword[2] = o->Target->m_vPosSword[2];
        for (k = 0; k < 3; k++)
            o->Position[k] = (float)((double)Inverse * Sword[k] + (double)Luminosity * vec[k]);
        goto L_0047157e;
    }

    if (o->SubType == 3)
    {
        if (!o->Target->Live)                           // no NULL test (0x0046E350)
        {
            o->LifeTime = 0;
            o->Live = false;
            goto L_0047157e;
        }
        if (rand() % 5 == 0)
            o->LifeTime = o->LifeTime - 5;
        else if (rand() % 2 == 0)
            o->LifeTime = o->LifeTime + 1;
        f = sin(((double)o->LifeTime - o->Direction[1]) * 0.05f) * 3.0f;
        o->Direction[0] = (float)f;                     // FST float: ST0 stays extended
        o->Position[0] = (float)(f + o->Position[0]);
        if (o->Target == NULL) goto L_0047157e;         // dead code in practice (the test at 0x0046E3CD)
        iV = o->Target->LifeTime;
        if (iV > 0x32)
        {
            iV = 0x64 - iV;
            f = (double)(float)iV * 0.025f;
        }
        else
            f = (double)(float)iV * 0.1f;
        if (f > 1.0)
            f = 1.0;
        o->Light[0] = (float)(f * o->Target->Light[0]);
        o->Light[1] = (float)(f * o->Target->Light[1]);
        Light2 = f * o->Target->Light[2];
        goto L_0047157b;
    }

    // SubType != 2 and != 3: no NULL test on Target
    if (!o->Target->Live)
    {
    L_0046e43e:
        o->LifeTime = 0;
        o->Live = false;
        goto L_0047157e;
    }
    if (o->SubType == 4)
    {
        if ((o->Target->ViewSkillState & 8) != 8)
            goto L_0046e43e;
        o->LifeTime = 100;
    }
    if (o->SubType == 0 || o->SubType == 4)
    {
        for (i = o->NumTails - 1; i >= 0; i--)
            for (c = 0; c < 4; c++)
            {
                o->Tails[i][c][0] = o->Tails[i][c][0] - o->TargetPosition[0];
                o->Tails[i][c][1] = o->Tails[i][c][1] - o->TargetPosition[1];
                o->Tails[i][c][2] = o->Tails[i][c][2] - o->TargetPosition[2];
            }
    }
    o->TargetPosition[0] = o->Target->Position[0];
    o->TargetPosition[1] = o->Target->Position[1];
    o->TargetPosition[2] = o->Target->Position[2] + 10.0f;
    if (o->SubType == 0 || o->SubType == 4)
    {
        for (i = o->NumTails - 1; i >= 0; i--)
            for (c = 0; c < 4; c++)
            {
                o->Tails[i][c][0] = o->Tails[i][c][0] + o->TargetPosition[0];
                o->Tails[i][c][1] = o->Tails[i][c][1] + o->TargetPosition[1];
                o->Tails[i][c][2] = o->Tails[i][c][2] + o->TargetPosition[2];
            }
    }

    // 0x0046E51C-0x0046E797: memory protection (DELIBERATE DEVIATION, see the header); k = MoveSceneFrame.
    k = MoveSceneFrame;
    if (iIndex % 2 == 0)
        k = -k;
    t = k + iIndex * 53731;
    A = 0.0613f;
    B = 0.048f;
    C = 0.1113f;
    if (o->SubType == 1)
    {
        A = 0.03065f;
        B = 0.024f;
        C = 0.05565f;
    }
    t2 = t + 0xD903;
    t3 = t + 0x2B67;
    a1 = (float)((double)t * A);
    X = B * (double)t2;
    sinX = sin(X);
    v2 = (float)(cos((double)a1) * sinX);
    w = (float)(sin((double)a1) * sinX);
    cosX = cos(X);
    Y = (double)t3 * C;
    s = (float)sin(Y);
    cosY = cos(Y);
    v1 = (float)(cosY * cosX + (double)s * w);
    v0 = cosY * w - (double)s * cosX;
    if (o->SubType == 0 || o->SubType == 4)
    {
        o->Position[0] = (float)(v0 * 80.0f + o->TargetPosition[0]);
        o->Position[1] = (float)((double)v1 * 80.0f + o->TargetPosition[1]);
        o->Position[2] = (float)(((double)v2 * 120.0f + o->TargetPosition[2]) + 110.0f);
        goto L_0047157e;
    }
    if (o->SubType == 1)
    {
        v0s = v0 * 70.0f;
        o->Light[0] = 0.2f;
        o->Light[1] = 0.2f;
        o->Position[0] = (float)(v0s + o->TargetPosition[0]);
        o->Position[1] = (float)((double)v1 * 70.0f + o->TargetPosition[1]);
        o->Position[2] = (float)((double)v2 * 140.0f + o->TargetPosition[2]);
        Light2 = s * 0.2f + 0.4f;                       // FLD float s; FMUL 0.2f; FADD 0.4f
        goto L_0047157b;
    }
    goto L_0047157e;

L_0046e913:                                             // Type 0x498
    if (o->SubType == 0)
    {
        f = o->Direction[2] + 5.0f;
        o->Position[0] = o->TargetPosition[0];
        o->Position[1] = o->TargetPosition[1];
        o->Direction[2] = (float)f;
        o->Position[2] = (float)(f + o->Position[2]);
    }
    if (o->LifeTime >= 5) goto L_0047157e;
    o->Light[0] = o->Light[0] * 0.7692308f;
    o->Light[1] = o->Light[1] * 0.7692308f;
    Light2 = o->Light[2] * 0.7692308f;
    goto L_0047157b;

L_0046e96f:                                             // 0x498 < Type < 0x4E2
    if (Type == 0x4E1) goto L_0047055c;
    goto L_0047157e;

L_0046e97f:                                             // Type 0x4E2
    if (!o->Target->Live) goto L_0046eb09;              // no NULL test
    d[0] = o->Target->Position[0] - o->Target->StartPosition[0];
    d[1] = o->Target->Position[1] - o->Target->StartPosition[1];
    d[2] = o->Target->Position[2] - o->Target->StartPosition[2];
    o->TargetPosition[0] = o->Target->StartPosition[0];
    o->TargetPosition[1] = o->Target->StartPosition[1];
    o->TargetPosition[2] = o->Target->StartPosition[2];
    ang[0] = o->Target->HeadAngle[0];
    ang[1] = o->Target->HeadAngle[1];
    ang[2] = o->Target->HeadAngle[2];
    AngleMatrix(o->Angle, M98);
    d[0] = d[0] * 0.33333334f;
    d[1] = d[1] * 0.33333334f;
    d[2] = d[2] * 0.33333334f;
    ang[1] = (o->Velocity - 90.0f) + ang[1];
    for (n = 3; n != 0; n--)
    {
        ang[1] = ang[1] + 30.0f;
        o->TargetPosition[0] = d[0] + o->TargetPosition[0];
        o->TargetPosition[1] = d[1] + o->TargetPosition[1];
        o->TargetPosition[2] = d[2] + o->TargetPosition[2];
        AngleMatrix(ang, M68);
        VectorRotate(o->Direction, M68, out);
        o->Position[0] = out[0] + o->TargetPosition[0];
        o->Position[1] = out[1] + o->TargetPosition[1];
        o->Position[2] = out[2] + o->TargetPosition[2];
        if (o->NumTails < o->MaxTails - 1 || o->Skill != 0)
            CreateTail(o, M98);
    }
    if (o->LifeTime >= 0xF) goto L_0047157e;
    o->Light[0] = o->Light[0] * 0.6666667f;
    o->Light[1] = o->Light[1] * 0.6666667f;
    Light2 = o->Light[2] * 0.6666667f;
    goto L_0047157b;

L_0046eb09:                                             // Type 0x4E2, dead Target
    z = o->TargetPosition[2] + 50.0f;
    o->Position[0] = o->TargetPosition[0];
    o->LifeTime = -1;
    o->Position[1] = o->TargetPosition[1];
    o->Position[2] = (float)z;
    goto L_0047157e;

L_0046eb2e:                                             // 0x4E2 < Type < 0x4E8
    if (Type == 0x4E5) goto L_0046f681;
    if (Type == 0x4E6) goto L_0046ece5;
    if (Type != 0x4E7) goto L_0047157e;

    // ---- Type 0x4E7
    if (o->LifeTime <= 0xF) goto L_0046ecd7;
    r1 = rand() % 200;
    tp[0] = (float)((double)r1 + o->TargetPosition[0] - 100.0f);
    r2 = rand() % 100;
    o->Position[0] = o->StartPosition[0];
    o->Position[1] = o->StartPosition[1];
    tp[2] = o->TargetPosition[2];
    o->Position[2] = o->StartPosition[2];
    tp[1] = (float)((double)r2 + o->TargetPosition[1] - 50.0f);
    if (o->MaxTails <= 0) goto L_0047157e;
    i = 0;
    do
    {
        r = rand() % 80;
        MoveHumming(o->Position, o->Angle, tp, (float)((double)r + 60.0f));
        o->Direction[0] = (float)((double)(rand() % 1400 - 700) / o->Scale);
        dz = (double)(rand() % 1400 - 700) / o->Scale;
        o->Direction[2] = (float)dz;
        ang50[0] = o->Angle[0] + o->Direction[0];
        ang50[1] = o->Direction[1] + o->Angle[1];
        ang50[2] = (float)(dz + o->Angle[2]);
        AngleMatrix(ang50, M98);
        CreateTail(o, M98);
        p[1] = -o->Velocity;
        p[0] = 0;
        p[2] = 0;
        VectorRotate(p, M98, p);
        o->Position[0] = p[0] + o->Position[0];
        o->Position[1] = p[1] + o->Position[1];
        o->Position[2] = p[2] + o->Position[2];
        i++;
    } while (i < o->MaxTails);
    goto L_0047157e;

L_0046ecd7:                                             // Type 0x4E7, LifeTime <= 0xF
    Light2 = o->Light[2] - 10.12f;
    goto L_0047157b;

L_0046ece5:                                             // Type 0x4E6
    Distance = dy;                                      // [ESP0+0x14]: the dy slot is the Distance one (SubType 12 does not store it)
    if (o->SubType == 6 && o->LifeTime > 4) goto L_0047157e;
    if (o->SubType == 8) goto L_0047157e;
    // 0x0046ED09 JA: unsigned; SubType < 4 becomes large and exits through default. Table 0x00471618, only 0..5.
    switch ((unsigned int)(o->SubType - 4))
    {
    case 0:
    case 1:                                             // SubType 4, 5
        o->Position[0] = o->TargetPosition[0];
        o->Position[1] = o->TargetPosition[1];
        o->Position[2] = o->TargetPosition[2];
        q[0] = o->TargetPosition[0];
        q[1] = o->TargetPosition[1];
        q[2] = o->TargetPosition[2] + 30.0f;
        r1 = rand() % 360;
        r2 = rand() % 8 + 8;
        // FILD / FMUL 0.2f / FSTP (0x0046ED79): the product only rounds when it becomes an argument.
        CreateSprite(BITMAP_SHINY + 1, q, (float)((double)r2 * (double)0.2f), o->Light, NULL, (float)r1, 0);
        if (o->LifeTime <= 10) goto L_0046ef99;
        {
            // Light2 (vec3 {0.5, 0.5, 0.5} in the frame): dead computation in the original - no caller
            // reads it -, kept like the binary.
            float Light2Dead[3];
            Light2Dead[0] = 0.5f;
            Light2Dead[1] = 0.5f;
            Light2Dead[2] = 0.5f;
            (void)Light2Dead;
        }
        if (o->LifeTime % 2 == 0)
        {
            ang2[1] = 0;
            a0 = (float)(rand() % 60 - 30);
            r3 = rand() % 30 + 90;
            ang2[0] = a0 + o->Angle[0];
            ang2[1] = ang2[1] + o->Angle[1];
            ang2[2] = (float)((double)r3 + o->Angle[2]);
            CreateJoint(BITMAP_JOINT_THUNDER, q, q, o->Angle, 3, NULL, 10.0f, 10, 10);
            CreateJoint(BITMAP_JOINT_THUNDER, q, q, ang2, 8, NULL, 10.0f, -1, 0);
        }
        p2[0] = 0.0f;
        p2[1] = 120.0f;
        p2[2] = 0.0f;
        ang3[1] = 0;
        ang3[0] = (float)(rand() % 360);
        ang3[2] = (float)(rand() % 360);
        AngleMatrix(ang3, M68);
        VectorRotate(p2, M68, q);
        q[0] = q[0] + o->Position[0];
        q[1] = q[1] + o->Position[1];
        q[2] = q[2] + o->Position[2];
        CreateJoint(BITMAP_JOINT_THUNDER, q, o->Position, ang3, 7, NULL, 10.0f, 10, 0);
        goto L_0046ef99;
    case 2:
    case 3:                                             // SubType 6, 7
        goto L_0046ef88;
    case 4:                                             // SubType 8 (unreachable: exits at 0x0046ECFD)
        goto L_0046ef99;
    case 5:                                             // SubType 9
        q[0] = (float)(rand() % 200 + o->TargetPosition[0] - 100.0f);
        r = rand() % 200;
        q[2] = o->TargetPosition[2];
        q[1] = (float)(r + o->TargetPosition[1] - 100.0f);
    L_0046ef88:
        o->Position[0] = o->StartPosition[0];
        o->Position[1] = o->StartPosition[1];
        o->Position[2] = o->StartPosition[2];
        break;
    default:
        break;
    }
L_0046ef99:
    i = 0;                                              // [ESP0+0x18]
    if (o->MaxTails <= 0) goto L_0046f661;

L_0046efaf:                                             // loop head
    switch ((unsigned int)o->SubType)                   // 0x0046EFB5 JA 0x0046EFDD; table 0x00471630, 0..12
    {
    case 0:
    case 1:
    case 2:
        if (o->Target != NULL)
        {
            o->TargetPosition[0] = o->Target->Position[0];
            o->TargetPosition[1] = o->Target->Position[1];
            o->TargetPosition[2] = o->Target->Position[2] + 80.0f;
        }
        speed = 25.0f;
        target = o->TargetPosition;
        break;
    case 3:
        speed = 50.0f;
        target = o->TargetPosition;
        break;
    case 4:
    case 5:
        q[0] = o->TargetPosition[0];
        q[1] = o->TargetPosition[1];
        q[2] = o->TargetPosition[2] - 300.0f;
        speed = -10.0f;
        target = q;
        break;
    case 6:
        o->TargetPosition[0] = o->Target->Position[0];
        o->TargetPosition[1] = o->Target->Position[1];
        o->TargetPosition[2] = o->Target->Position[2];
        o->TargetPosition[0] = (float)(rand() % 200 + 2050.0f + o->TargetPosition[0]);
        o->TargetPosition[1] = (float)(rand() % 200 + 2050.0f + o->TargetPosition[1]);
        o->TargetPosition[2] = o->TargetPosition[2] - 10000.0f;
        speed = (float)(rand() % 100 + 50);
        target = o->TargetPosition;
        break;
    case 7:
        speed = (float)(rand() % 100 + 50);
        target = o->TargetPosition;
        break;
    case 9:
        speed = (float)(rand() % 80 + 60.0f);
        target = q;
        break;
    case 12:
        p[0] = 0.0f;
        p[1] = -100.0f;
        p[2] = 0.0f;
        Models[o->Target->Type].TransformPosition(g_fBoneSave[3], p, o->Position, true);
        goto L_0046eff4;
    default:                                            // 8, 10, 11 and > 12
        speed = 25.0f;
        target = o->TargetPosition;
        break;
    }
    Distance = (float)MoveHumming(o->Position, o->Angle, target, speed);

L_0046eff4:
    if (o->SubType == 1)
    {
        o->Direction[0] = (float)(rand() % 256 - 128);
        o->Direction[2] = (float)(rand() % 256 - 128);
        goto L_0046f2ec;
    }
    if (o->SubType == 4)
    {
        o->Direction[0] = (float)(rand() % 64 - 32);
        goto L_0046f2ec;
    }

    // ---- 0x0046F1BE: loop continuation
    if (o->SubType == 6 || o->SubType == 7)
    {
        o->Direction[0] = (float)(rand() % 100 + 20);
        o->Direction[2] = (float)(rand() % 100 + 20);
        goto L_0046f2ec;
    }
    if (o->SubType == 11)
    {
        o->Direction[0] = (float)((double)(rand() % 1024 - 512) * 0.7f / o->Scale);
        o->Direction[2] = (float)((double)(rand() % 1024 - 512) * 0.7f / o->Scale);
        goto L_0046f2ec;
    }
    o->Direction[0] = (float)((double)(rand() % 1024 - 512) / o->Scale);
    o->Direction[2] = (float)((double)(rand() % 1024 - 512) / o->Scale);

L_0046f2ec:
    ang[0] = o->Angle[0] + o->Direction[0];
    ang[1] = o->Direction[1] + o->Angle[1];
    ang[2] = o->Direction[2] + o->Angle[2];
    AngleMatrix(ang, M98);
    CreateTail(o, M98);
    if (o->SubType == 3)
    {
        if (Distance > 150.0f)
            o->LifeTime = 0;
        goto L_0046f384;
    }
    if (!((double)o->Velocity * 1.5f > (double)Distance)) goto L_0046f384;
    if (o->SubType == 6) goto L_0046f384;
    if (o->SubType == 9) goto L_0046f384;
    if (o->SubType != 7) goto L_0046f49e;

L_0046f384:
    if (o->Scale >= 50.0f
        && o->SubType != 4 && o->SubType != 7
        && (o->SubType == 0 || o->SubType == 11 || o->SubType == 2))
    {
        r = rand() % 4 + 4;
        f = (double)r * 0.08f;
        if (o->SubType == 0 || o->SubType == 11)
        {
            lt[0] = (float)(f * 0.1f);
            lt[1] = (float)(f * 0.1f);
            lt[2] = (float)(f * 0.5f);
        }
        else
        {
            lt[0] = (float)(f * 0.4f);
            lt[1] = (float)(f * 0.1f);
            lt[2] = (float)(f * 0.1f);
        }
        AddTerrainLight(o->Position[0], o->Position[1], lt, 2, PrimaryTerrainLight);
    }
    p[0] = 0;
    p[1] = -o->Velocity;
    p[2] = 0;
    VectorRotate(p, M98, out);
    o->Position[0] = out[0] + o->Position[0];
    i = i + 1;
    o->Position[1] = out[1] + o->Position[1];
    o->Position[2] = out[2] + o->Position[2];
    if (i < o->MaxTails) goto L_0046efaf;
    goto L_0046f661;

L_0046f49e:                                             // got close (Velocity * 1.5 > Distance), SubType != 3, 6, 7, 9
    if (*(DWORD*)&o->Scale != 0x42480000) goto L_0046f661;     // Scale == 50.0f compared as DWORD
    CreateParticle(BITMAP_ENERGY, o->Position, o->Angle, o->Light, 0, 1.0f, NULL);
    if (rand() % 8 == 0)
    {
        v[0] = (float)(rand() % 64 - 32);
        v[1] = (float)(rand() % 64 - 32);
        r3 = rand() % 64 - 32;
        v[0] = v[0] + o->TargetPosition[0];
        v[1] = v[1] + o->TargetPosition[1];
        v[2] = (float)((double)r3 + o->TargetPosition[2]);       // v: dead computation (CreateParticle uses Position)
        CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 0, 1.0f, NULL);
    }
    if (o->SubType != 0) goto L_0046f661;
    if ((int)WorldTime % 1000 >= 500) goto L_0046f661;
    if (rand() % 16 != 0) goto L_0046f661;
    v[0] = (float)(rand() % 100 - 50);
    v[1] = (float)(rand() % 100 - 50);
    r4 = rand() % 120 - 60;
    v[0] = v[0] + o->TargetPosition[0];
    v[1] = v[1] + o->TargetPosition[1];
    v[2] = (float)((double)r4 + o->TargetPosition[2]);
    r5 = rand() % 8;
    CreateJoint(BITMAP_JOINT_THUNDER, v, o->TargetPosition, o->Angle, 1, o->Target, (float)((double)r5 + 6.0f), -1, 0);

L_0046f661:
    if (o->SubType != 7) goto L_0047157e;
    o->Position[0] = o->TargetPosition[0];
    o->Position[1] = o->TargetPosition[1];
    o->Position[2] = o->TargetPosition[2];
    goto L_0047157e;

L_0046f681:                                             // Type 0x4E5 (dx / dy of the prologue still intact)
    if (o->SubType == 0)
    {
        if (*(DWORD*)&o->Scale == 0x42A00000)           // Scale == 80.0f, compared as DWORD
        {
            CreateEffect(MODEL_LASER, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            if (o->LifeTime % 15 == 0)
                if ((CHARACTER*)o->Target == Hero)
                    AttackCharacterRange(o->Skill, o->Position, 150.0f, o->Unknown613, o->PKKey);
        }
        o->TargetPosition[0] = o->Target->Position[0];
        o->TargetPosition[1] = o->Target->Position[1];
        o->TargetPosition[2] = o->Target->Position[2] + 80.0f;
        MoveHumming(o->Position, o->Angle, o->TargetPosition, 10.0f);
        if (!o->Collision)
        {
            f = sqrt((double)dy * dy + (double)dx * dx);    // sum without rounding (x87)
            if (!(2.0 * o->Velocity < f))                   // jumps with 2V < dist and with NaN
                o->Collision = true;
        }
        o->Direction[0] = (float)((double)(rand() % 32 - 16) * 0.2f + o->Direction[0]);
        r2 = rand() % 32 - 16;
        w2 = (double)r2 * 0.8f + o->Direction[2];
        o->Angle[0] = o->Angle[0] + o->Direction[0];
        o->Angle[2] = (float)(w2 + o->Angle[2]);
        o->Direction[0] = o->Direction[0] * 0.6f;
        o->Direction[2] = (float)(w2 * 0.8f);
        H = RequestTerrainHeight(o->Position[0], o->Position[1]);
        if (H + 100.0f > o->Position[2])                // ordered: NaN does not enter
        {
            o->Direction[0] = 0;
            o->Angle[0] = -5.0f;
        }
        if (H + 400.0f < o->Position[2] || (H + 400.0f) != (H + 400.0f))   // runs with < and with NaN
        {
            o->Direction[0] = 0;
            o->Angle[0] = 5.0f;
        }
        l = (float)((double)o->LifeTime * 0.1f);
        o->Light[0] = l;
        o->Light[1] = l;
        o->Light[2] = l;
        r3 = rand() % 4 + 4;
        lt[0] = lt[1] = lt[2] = (float)((double)r3 * -0.01f);
        AddTerrainLight(o->Position[0], o->Position[1], lt, 4, PrimaryTerrainLight);
        goto L_0047157e;
    }
    if (o->SubType == 1)
    {
        lt[0] = 0.8f;
        lt[1] = 0.4f;
        lt[2] = 1.0f;
        CreateSprite(BITMAP_LIGHT, o->Position, 4.0f, lt, o->Target, (float)(rand() % 360), 0);
        goto L_0047157e;
    }
    if (o->SubType == 3)
    {
        GetMagicScrew(iIndex, v, 1.0f);
        lt[0] = 1.0f;
        lt[1] = 0.5f;
        lt[2] = 0.1f;
        v[0] = v[0] * 50.0f;
        v[1] = v[1] * 50.0f;
        v[2] = v[2] * 50.0f;
        o->Position[0] = v[0] + o->Position[0];
        o->Position[1] = v[1] + o->Position[1];
        o->Position[2] = v[2] + o->Position[2];
        CreateSprite(BITMAP_LIGHT, o->Position, 3.0f, lt, o->Target, (float)(rand() % 360), 0);
        CreateSprite(BITMAP_SHINY + 1, o->Position, 1.5f, lt, o->Target, (float)(rand() % 360), 0);
        goto L_0047157e;
    }
    if (o->SubType != 2) goto L_0047157e;

    // ---- SubType 2
    lt[0] = 1.0f;
    lt[1] = 0.5f;
    lt[2] = 0.1f;
    if (o->LifeTime < 10)
    {
        f = o->Light[0] * 0.8333333f;
        o->Light[0] = (float)f;
        o->Light[1] = (float)f;
        o->Light[2] = (float)f;
        lt[0] = (float)f;
        lt[1] = (float)f;
        lt[2] = (float)f;
    }
    else if (o->LifeTime > 18 && o->LifeTime < 20)      // LifeTime == 19
    {
        ang[0] = 0;
        ang[1] = 0;
        ang[2] = (float)(rand() % 360);
        q[0] = (float)((double)(rand() % 200) + o->StartPosition[0] - 100.0f);
        r5 = rand() % 200;
        q[1] = (float)((double)r5 + o->StartPosition[1] - 100.0f);
        q[2] = o->StartPosition[2] - 200.0f;
        CreateJoint(BITMAP_FLARE, q, q, ang, 2, NULL, 40.0f, -1, 0);
    }
    r6 = rand() % 360;
    s5 = (20 - o->LifeTime) / 5;
    CreateSprite(BITMAP_LIGHT, o->Position, (float)((double)s5 + 4.0f), lt, o->Target, (float)r6, 0);
    o->Velocity = o->Velocity + 5.0f;
    goto L_0047157e;

L_0046fb61:                                             // Type 0x4E8
    Distance = (float)MoveHumming(o->Position, o->Angle, o->TargetPosition, 0.0f);
    AngleMatrix(o->Angle, M68);
    CreateTail(o, M68);
    if (Distance > o->Velocity) goto L_0046fbc4;
    o->Live = false;
    CreateParticle(BITMAP_EXPLOTION, o->Position, o->Angle, o->Light, 0, 1.0f, NULL);
    goto L_0047157e;

L_0046fbc4:                                             // Type 0x4E8, still alive
    r = rand() % 4 + 4;
    f = (double)r * 0.1f;
    lt[0] = (float)f;
    lt[1] = (float)(f * 0.6f);
    lt[2] = (float)(f * 0.2f);
    AddTerrainLight(o->Position[0], o->Position[1], lt, 4, PrimaryTerrainLight);
    p[0] = 0;
    p[1] = -o->Velocity;
    p[2] = 0;
    VectorRotate(p, M68, out);
    o->Position[0] = out[0] + o->Position[0];
    o->Position[1] = out[1] + o->Position[1];
    o->Position[2] = out[2] + o->Position[2];
    goto L_0047157e;

L_0046fc6c:                                             // Type > 0x4E8: byte table 0x00471684 / jump table 0x00471664
    switch (o->Type)
    {
    case 0x4E9:
        goto L_004702d1;
    case 0x4EA:
        goto L_0046fd6a;
    case 0x4EB:
        goto L_0047004b;
    case 0x4EC:
        goto L_0046fc89;
    case 0x4ED:
        goto L_004702fb;
    case 0x4EE:
        goto L_0047139d;
    case 0x4FD:
        goto L_0047055c;
    default:                                            // 0x4EF..0x4FC and the rest
        goto L_0047157e;
    }

L_0046fc89:                                             // Type 0x4EC
    o->TargetPosition[0] = o->Target->Position[0];
    o->TargetPosition[1] = o->Target->Position[1];
    o->TargetPosition[2] = o->Target->Position[2] + 130.0f;
    Distance = (float)sqrt((double)dy * dy + (double)dx * dx);
    MoveHumming(o->Position, o->Angle, o->TargetPosition, (float)(3000.0f / (double)Distance));
    if (!o->Collision)
        if (2.0 * o->Velocity >= (double)Distance)      // jumps with 2V < Distance and with NaN
        {
            o->Collision = true;
            o->LifeTime = 5;
        }
    l = (float)((double)o->LifeTime * 0.1f);
    o->Light[0] = l;
    o->Light[1] = l;
    o->Light[2] = l;
    r = rand() % 4 + 4;
    lt[0] = lt[1] = lt[2] = (float)((double)r * -0.01f);
    AddTerrainLight(o->Position[0], o->Position[1], lt, 4, PrimaryTerrainLight);
    goto L_0047157e;

L_0046fd6a:                                             // Type 0x4EA; table 0x0047169C, only SubType 0..9
    if ((unsigned int)o->SubType > 9) goto L_0047157e;
    if (o->SubType == 7) goto L_0047157e;
    if (o->SubType == 2 || o->SubType == 3 || o->SubType == 4 || o->SubType == 5 || o->SubType == 8)
    {
        if (!o->Target->Live)                           // no NULL test
        {
            o->Live = false;
            return;                                     // direct RET at 0x0046FD93: neither LifeTime-- nor CreateTail
        }
        if (o->SubType == 2 || o->SubType == 4 || o->SubType == 5 || o->SubType == 8)
        {
            o->Position[0] = o->Target->EyeLeft[0];
            o->Position[1] = o->Target->EyeLeft[1];
            o->Position[2] = o->Target->EyeLeft[2];
            if (o->SubType == 8)
                o->Scale = o->Scale + 10.1f;
        }
        else if (o->SubType == 3)
        {
            o->Position[0] = o->Target->EyeRight[0];
            o->Position[1] = o->Target->EyeRight[1];
            o->Position[2] = o->Target->EyeRight[2];
        }
        if (o->SubType < 2 || o->SubType > 3) goto L_0047157e;
        m = sin((double)WorldTime * 0.002f) * 0.3f + 0.8f;
        lt[0] = (float)(m * 0.5f);
        lt[1] = (float)(m * 0.1f);
        lt[2] = (float)m;
        pLight = lt;
        goto L_0047000f;
    }
    // SubType 0, 1, 6, 9
    if (o->LifeTime >= 100)
    {
        if (o->SubType == 0)
        {
            o->Angle[2] = o->Angle[2] + 10.0f;
            o->Position[2] = o->Position[2] + 6.0f;
        }
        else
        {
            o->Angle[2] = o->Angle[2] - 10.0f;
            o->Position[2] = o->Position[2] + 5.0f;
        }
        goto L_0046ff9f;
    }
    o->Velocity = o->Velocity + 5.0f;
    if (!(o->Velocity < 30.0f)) o->Velocity = 30.0f;
    oldAngle2 = o->Angle[2];
    if (o->SubType == 6 || o->SubType == 9)
    {
        q[0] = o->TargetPosition[0];
        q[1] = o->TargetPosition[1];
        q[2] = o->TargetPosition[2];
        target = q;
        speed = o->Velocity;
    }
    else if (o->SubType == 7)                           // unreachable (the table sends 7 to the end)
    {
        o->Position[2] = o->Position[2] + o->Velocity;
        Dist = dy;
        goto L_0046ff18;
    }
    else                                                // SubType 0, 1
    {
        o->TargetPosition[0] = o->Target->Position[0];
        o->TargetPosition[1] = o->Target->Position[1];
        o->TargetPosition[2] = o->Target->Position[2] + 120.0f;
        target = o->TargetPosition;
        speed = o->Velocity;
    }
    Dist = MoveHumming(o->Position, o->Angle, target, speed);
L_0046ff18:
    if (!(Dist > 35.0f))                                // goes ahead only if Dist > 35 ordered
    {
        o->Live = false;
        CreateParticle(BITMAP_LIGHTNING + 1, o->Position, o->Angle, o->Light, 1, 1.0f, NULL);
        PlayBuffer(SOUND_GET_ENERGY, 0, 0);
        goto L_0046ff9f;
    }
    if (!(Dist > 70.0f))
        if (fabs((double)oldAngle2 - o->Angle[2]) > 20.0)   // jumps with <= and with NaN
            if (o->Velocity >= 20.0f)                       // jumps with < and with NaN
                o->Velocity = o->Velocity - 10.0f;
L_0046ff9f:
    r = rand() % 4 + 8;
    f = (double)r * 0.03f;
    lt[0] = (float)(f * 0.4f);
    lt[1] = (float)f;
    lt[2] = (float)(f * 0.8f);
    AddTerrainLight(o->Position[0], o->Position[1], lt, 2, PrimaryTerrainLight);
    if (o->SubType == 6 || o->SubType == 9)
    {
        CreateParticle(BITMAP_LIGHTNING + 1, o->Position, o->Angle, o->Light, 3, 0.05f, NULL);
        goto L_0047157e;
    }
    pLight = o->Light;
L_0047000f:
    CreateParticle(BITMAP_LIGHTNING + 1, o->Position, o->Angle, pLight, 0, 1.0f, NULL);
    goto L_0047157e;

L_0047004b:                                             // Type 0x4EB
    if (o->SubType != 4) goto L_004700ae;
    o->Position[0] = o->Target->Position[0];            // no NULL test
    o->Position[1] = o->Target->Position[1];
    o->Position[2] = o->Target->Position[2];
    o->Position[0] = (float)(o->TargetPosition[0] + o->Position[0]);    // adds the NEW Position[0]
    t = 12 - o->LifeTime;
    o->Position[1] = o->Position[1] + o->TargetPosition[1];
    o->Position[2] = (float)((o->TargetPosition[2] + o->Velocity) + o->Position[2]);
    o->Velocity = o->Velocity + 10.0f;
    goto L_004700c8;

L_004700ae:
    if (o->SubType == 5)
    {
        t = 12 - o->LifeTime;
    L_004700c8:
        f = (double)t * 0.1f;
        o->Light[0] = (float)(f * 0.4f);
        o->Light[1] = (float)(f * 0.6f);
        Light2 = f;
        goto L_0047157b;
    }
    if (o->SubType == 6 || o->SubType == 7)
        o->Velocity = (float)(2.0f + o->Velocity);
    else
        o->Velocity = (float)(4.0f + o->Velocity);
    if (o->SubType != 6 && o->SubType != 7)
    {
        pos44[0] = o->Target->Position[0];
        pos44[1] = o->Target->Position[1];
        pos44[2] = (float)(o->Target->Position[2] + 120.0f);
        MoveHumming(o->Position, o->Angle, pos44, 10.0f);
    }
    else
    {
        pos44[0] = o->TargetPosition[0];
        pos44[1] = o->TargetPosition[1];
        pos44[2] = o->TargetPosition[2];
    }
    t = 12 - o->LifeTime;
    f = (double)t * 0.1f;
    if (o->SubType == 3)
    {
        o->Light[0] = (float)f;
        o->Light[1] = (float)(f * 0.6f);
        o->Light[2] = (float)(f * 0.4f);
    }
    else if (o->SubType == 2)
    {
        o->Light[0] = (float)(f * 0.4f);
        o->Light[1] = (float)f;
        o->Light[2] = (float)(f * 0.6f);
    }
    else if (o->SubType == 1)
    {
        o->Light[0] = (float)(f * 0.4f);
        o->Light[1] = (float)(f * 0.6f);
        o->Light[2] = (float)f;
    }
    if (o->SubType == 6)
    {
        if (o->LifeTime > 10) goto L_0047157e;
        t = 6 - abs(o->LifeTime - 6);
        ang50[0] = ang50[1] = ang50[2] = (float)((double)t * 0.15f);
        fRot = (float)(rand() % 360);
        fScale = (float)((double)(rand() % 8 + 8) * 0.05f);
        pLight = ang50;
        goto L_0047025d;
    }
    if (o->SubType == 7) goto L_0047157e;
    if (o->LifeTime != 1) goto L_0047157e;
    fRot = (float)(rand() % 360);
    fScale = (float)((double)(rand() % 8 + 8) * 0.2f);
    pLight = o->Light;
L_0047025d:
    CreateSprite(BITMAP_SHINY + 1, pos44, fScale, pLight, o->Target, fRot, 0);
    goto L_0047157e;

L_004702d1:                                             // Type 0x4E9
    if (o->SubType != 1) goto L_0047157e;
    o->Velocity = (float)(o->Velocity + 0.3f);
    Light2 = (double)o->Light[0] * 0.71428573f;         // 0x00471575: FST Light[0]; FST Light[1]; FSTP Light[2]
    goto L_00471575;

L_004702fb:                                             // Type 0x4ED e 0x48E
    if (o->MaxTails <= 0) goto L_0047157e;
    i = 0;
L_0047030b:
    if (o->SubType != 2)
    {
        o->TargetPosition[0] = o->Target->Position[0];
        o->TargetPosition[1] = o->Target->Position[1];
        o->TargetPosition[2] = (float)(o->Target->Position[2] + 80.0f);
    }
    Dist14 = (float)MoveHumming(o->Position, o->Angle, o->TargetPosition, 25.0f);
    o->Direction[0] = (float)((double)(rand() % 256 - 128) / o->Scale + o->Direction[0]);
    o->Direction[0] = (float)(o->Direction[0] * 0.8f);
    Dir18 = (float)(o->Direction[1] * 0.8f);
    o->Direction[1] = Dir18;
    dir2 = ((double)(rand() % 256 - 128) / o->Scale + o->Direction[2]) * 0.8f;
    o->Direction[2] = (float)dir2;
    ang50[0] = (float)(o->Angle[0] + o->Direction[0]);
    ang50[1] = (float)(Dir18 + o->Angle[1]);
    ang50[2] = (float)(dir2 + o->Angle[2]);
    AngleMatrix(ang50, M98);
    CreateTail(o, M98);
    if (!(2.0 * o->Velocity >= (double)Dist14))         // < or NaN (the JZ at 0x0046FCF1 only goes with ordered >=)
    {
        f = (double)(rand() % 4 + 4) * 0.05f;
        if (o->Type == 0x4ED)
        {
            lt[0] = (float)f;
            if (o->SubType == 1)
            {
                lt[1] = lt[2] = (float)(f * 0.1f);
            }
            else
            {
                lt[1] = (float)(f * 0.6f);
                lt[2] = (float)(f * 0.3f);
            }
        }
        else
        {
            lt[0] = 0.0f;
            lt[1] = (float)(f * 0.1f);
            lt[2] = (float)(f * 0.2f);
        }
        AddTerrainLight(o->Position[0], o->Position[1], lt, 2, PrimaryTerrainLight);
        p[0] = 0.0f;
        p[1] = -o->Velocity;
        p[2] = 0.0f;
        VectorRotate(p, M98, pos44);
        o->Position[0] = (float)(pos44[0] + o->Position[0]);
        o->Position[1] = (float)(pos44[1] + o->Position[1]);
        o->Position[2] = (float)(pos44[2] + o->Position[2]);
        i++;
        if (i < o->MaxTails) goto L_0047030b;
        goto L_0047157e;
    }
    if ((rand() % 2) != 0) goto L_0047157e;
    rand();                                             // 0x0047052C / 31 / 36: discarded (only the sign of the remainder was handled)
    rand();
    rand();
    CreateParticle(BITMAP_FIRE, o->Position, o->Angle, o->Light, 0, 1.0f, NULL);
    goto L_0047157e;

L_0047055c:                                             // Type 0x4E1 e 0x4FD
    if (o->SubType == 0) goto L_00471292;
    if (o->SubType == 10) goto L_00471292;
    if (o->SubType != 2) goto L_004705b1;
    if (o->LifeTime > 25) goto L_004712fa;
    f = (double)o->Direction[2] + 5.0f;
    o->Position[0] = o->TargetPosition[0];
    o->Position[1] = o->TargetPosition[1];
    o->Direction[2] = (float)f;
    o->Position[2] = (float)(f + o->Position[2]);
    goto L_004712fa;

L_004705b1:
    if (o->SubType == 3) goto L_004712fa;
    if (o->SubType == 4) goto L_00471151;
    if (o->SubType == 6) goto L_00471156;
    if (o->SubType == 12) goto L_00471151;
    if (o->SubType == 5)
    {
        f = (double)o->Direction[2] - 60.0f;
        o->Position[0] = o->TargetPosition[0];
        o->Position[1] = o->TargetPosition[1];
        o->Direction[2] = (float)f;
        o->Position[2] = (float)(f + o->Position[2]);
        r = rand() % 4;
        o->Scale = (float)((double)r + 6.0f);
        goto L_004712fa;
    }
    if (o->SubType == 7) goto L_0047074f;
    if (o->SubType == 11) goto L_00470754;
    if (o->SubType == 8)
    {
        p[0] = 0.0f;
        p[1] = -50.0f;
        p[2] = 0.0f;
        AngleMatrix(o->TargetPosition, M68);
        VectorRotate(p, M68, out);
        o->Position[0] = (float)(out[0] + o->StartPosition[0]);
        o->Position[1] = (float)(out[1] + o->StartPosition[1]);
        o->Position[2] = (float)(out[2] + o->StartPosition[2]);
        AngleMatrix(o->Angle, M68);
        o->TargetPosition[2] = (float)(o->TargetPosition[2] + 10.0f);
        goto L_004712fa;
    }
    if (o->SubType == 9)
    {
        AngleMatrix(o->Angle, M68);
        iIndex = 0;                                     // the iIndex slot becomes the loop counter (0x004706CD / 0x00470709)
        if (o->MaxTails <= 0) goto L_004712fa;
        do
        {
            o->Position[0] = (float)(o->StartPosition[0] + o->Position[0]);
            o->Position[1] = (float)(o->Position[1] + o->StartPosition[1]);
            o->Position[2] = (float)(o->Position[2] + o->StartPosition[2]);
            CreateTail(o, M68);
            iIndex++;
        } while (iIndex < o->MaxTails);
        goto L_004712fa;
    }
    if (o->SubType != 13) goto L_004712fa;
    if (o->LifeTime > 25) goto L_004712fa;
    f = (double)o->Direction[2] + 1.0f;
    o->Position[0] = o->TargetPosition[0];
    o->Position[1] = o->TargetPosition[1];
    o->Direction[2] = (float)f;
    o->Position[2] = (float)(f + o->Position[2]);
    goto L_004712fa;

L_0047074f:
    if (o->SubType != 11) goto L_0047076f;
L_00470754:
    if (!o->Target->Live)
    {
        o->Live = false;
        o->LifeTime = -1;
        goto L_0047157e;
    }
L_0047076f:                                             // SubType 7 and 11 (live target): reads MoveSceneFrame under the protection
    // DELIBERATE DEVIATION: 0x0047076F-0x00470C04 is the memory protection (see the header); only Frame matters.
    Frame = MoveSceneFrame;

    // 0x00470AC7-0x00470C04: protection release (DELIBERATE DEVIATION, see the header; the 4 rand() of Encrypt are not spent).
    Seed = Frame;
    if ((iIndex % 2) == 0)
        Seed = -Seed;
    Seed = Seed + iIndex + iIndex * 53730;
    C60 = 0.0613f;
    C64 = 0.1113f;
    kc = 0.048f;
    Frame = Seed;
    if (o->SubType == 11)
    {
        kc = 0.072f;
        C60 = 0.09195f;
        C64 = 0.16695f;
    }
    t = Seed + 0xD903;
    X = kc * (double)t;
    t = Seed + 0x2B67;
    Life14 = o->LifeTime;
    Y = (double)Seed * C60;
    Vz50 = (float)(cos(Y) * sin(X));
    Tmp54 = (float)(sin(Y) * sin(X));
    cosY = (double)t * C64;
    S18 = (float)sin(cosY);
    Vy60 = (float)(cos(cosY) * cos(X) + (double)S18 * Tmp54);
    Vx5c = (float)(cos(cosY) * (double)Tmp54 - (double)S18 * cos(X));
    R14 = (float)((double)o->LifeTime * 1.3333334f);
    if (o->SubType == 11)
        f = (R14 < 20.0f || R14 != R14) ? (double)R14 * 4.0f : (double)R14 + 60.0f;     // NaN falls into the "<"
    else
        f = (R14 < 10.0f || R14 != R14) ? (double)R14 * 7.0f : (double)R14 + 60.0f;
    S18 = (float)(f / (double)(o->Unknown614 + 30) * 30.0f);
    if (o->LifeTime == 30)
        PlayBuffer(SOUND_METEORITE01, 0, 0);
    if (o->SubType == 11)
    {
        u = (double)R14 - 10.0f;
        mm = (0.0 > u) ? 0.0 : u;
        T = (mm * 5.0f < 150.0f || (mm * 5.0f) != (mm * 5.0f)) ? mm * 5.0f : 150.0f;
    }
    else
    {
        u = 40.0f - (double)R14;
        mm = (0.0 > u) ? 0.0 : u;
        T = (mm * 15.0f < 150.0f || (mm * 15.0f) != (mm * 15.0f)) ? mm * 15.0f : 150.0f;
    }
    o->Position[0] = (float)(T * Vx5c + o->TargetPosition[0]);
    o->Position[1] = (float)(T * Vy60 + o->TargetPosition[1]);
    o->Position[2] = (float)(T * Vz50 + o->TargetPosition[2]);
    for (k = 0; k < 3; k++)
    {
        t = 51231 * iIndex + 3711 * k + Seed / 10;
        if (o->SubType == 11)
            base = o->Target->StartPosition[k];
        else
            base = o->Target->Position[k];
        val = (double)base + 25.0f * cos((double)t * 0.01f);
        o->Position[k] = (float)((val * (100.0f - (double)S18) + (double)S18 * o->Position[k]) * 0.01f);
    }
    if (o->SubType != 11)
        o->Position[2] = (float)(o->Position[2] + 100.0f);

    // L_00470F6E: SubType 7 and 11
    lt[0] = 0.5f;
    lt[1] = 0.5f;
    lt[2] = 1.0f;
    if (o->SubType == 11)
    {
        lt[0] = 0.3f;
        lt[1] = 0.3f;
        lt[2] = 0.5f;
        if (o->Skill == 1)
        {
            o->Target->Position[0] = o->Position[0];
            o->Target->Position[1] = o->Position[1];
            o->Target->Position[2] = o->Position[2];
            CheckClientArrow(o->Target);
        }
    }
    fRot = (float)(rand() % 360);
    fScale = (float)((double)(rand() % 2 + 8) * 0.1f);
    CreateSprite(BITMAP_SHINY + 1, o->Position, fScale, lt, o->Target, fRot, 0);
    fRot = (float)(rand() % 360);
    fScale = (float)((double)(rand() % 2 + 8) * 0.18f);
    CreateSprite(BITMAP_LIGHT, o->Position, fScale, lt, o->Target, fRot, 0);
    fRot = (float)(rand() % 360);
    fScale = (float)((double)(rand() % 2 + 8) * 0.18f);
    CreateSprite(BITMAP_LIGHT, o->Position, fScale, lt, o->Target, fRot, 0);
    if (o->SubType == 11) goto L_004712fa;
    if (o->LifeTime != 1) goto L_004712fa;
    ang[0] = ang[1] = ang[2] = 0.0f;
    light50[0] = light50[1] = light50[2] = 1.0f;
    CreateParticle(BITMAP_EXPLOTION, o->Position, ang, light50, 1, 0.6f, NULL);
    goto L_004712fa;

L_00471151:                                             // SubType 4 and 12
    if (o->SubType != 6) goto L_004711ad;
L_00471156:                                             // SubType 6
    Life = o->LifeTime;
    angA = (float)((double)Life * 0.5f + o->Direction[0]);
    Tmp18 = Life;
    if (!(Life > 1)) Tmp18 = 1;
    V1 = -(cos((double)angA) * (2.0 * (double)Tmp18));
    Tmp18 = Life;
    if (!(Life > 1)) Tmp18 = 1;
    V2 = sin((double)angA) * (2.0 * (double)Tmp18);
    goto L_00471242;
L_004711ad:
    Life = o->LifeTime;
    A = ((double)Life + o->Direction[0]) * 0.1f;
    if (o->SubType == 12)
    {
        Tmp14f = (float)A;                              // FST without P: cos uses A without rounding, sin uses the float
        t = 90 - Life;
        V1 = cos(A) * -26.0f;
        V2 = sin((double)Tmp14f) * 26.0f - (double)t * 0.3f;
    }
    else
    {
        Tmp14f = (float)A;
        Tmp18 = Life + 40;
        if (!(Life + 40 > 10)) Tmp18 = 10;
        V1 = -(cos((double)Tmp14f) * ((double)Tmp18 * 0.65f));
        Tmp18 = Life + 40;
        if (!(Life + 40 > 10)) Tmp18 = 10;
        V2 = sin((double)Tmp14f) * ((double)Tmp18 * 0.65f);
    }
L_00471242:                                             // ST0 = V2, ST1 = V1 (double)
    tp0 = (double)o->Direction[1] + o->TargetPosition[0];
    o->TargetPosition[0] = (float)tp0;
    tp1 = (float)((double)o->Direction[2] + o->TargetPosition[1]);
    o->TargetPosition[1] = tp1;
    Y = (90.0f - (double)o->Angle[2]) * 0.017453292f;   // FST without P (0x0047126B): sin uses Y without rounding
    Tmp18f = (float)Y;
    o->Position[0] = (float)(sin(Y) * V1 + tp0);
    o->Position[1] = (float)(cos((double)Tmp18f) * V1 + (double)tp1);
    o->Position[2] = (float)(V2 + o->TargetPosition[2]);
    goto L_004712fa;

L_00471292:                                             // SubType 0 and 10
    f = (double)o->LifeTime + o->Direction[1];
    if (o->PKKey != -1)
        f = f / (double)(int)o->PKKey;                  // PKKey 0: infinite (preserved)
    else
        f = f * 0.1f;
    o->Position[0] = (float)(cos(f) * 40.0f + o->TargetPosition[0]);
    o->Position[1] = (float)(o->TargetPosition[1] - sin(f) * 40.0f);
    if (o->SubType == 0)
        o->Position[2] = (float)(o->Direction[2] + o->Position[2]);
    else if (o->SubType == 10)
        o->Position[2] = (float)(o->Position[2] - o->Direction[2]);

L_004712fa:                                             // common tail of Types 0x4E1 / 0x4FD
    if (o->SubType != 5 && o->SubType != 7 && o->SubType != 11 && o->LifeTime < 10)
    {
        o->Light[0] = (float)(o->Light[0] * 0.7692308f);
        o->Light[1] = (float)(o->Light[1] * 0.7692308f);
        o->Light[2] = (float)(o->Light[2] * 0.7692308f);
    }
    if (o->SubType != 0 && o->SubType != 10) goto L_0047157e;
    if (!(o->Scale < 40.0f || o->Scale != o->Scale)) goto L_0047157e;   // NaN fires the "<"
    act = o->Target->CurrentAction;
    if (!((act >= 0x0D && act <= 0x21) || (act >= 0x38 && act <= 0x3C))) goto L_0047157e;   // unsigned (BYTE)
    t = o->LifeTime;
    o->SubType = 1;
    if (t > 10) t = 10;
    o->LifeTime = t;
    goto L_0047157e;

L_0047139d:                                             // Type 0x4EE
    p[0] = 0.0f;
    p[1] = -180.0f;
    p[2] = 0.0f;
    i = 0;
L_004713b7:
    if (!(o->NumTails < o->MaxTails - 1)) goto L_004714fa;
    pos2c[0] = o->Position[0];
    pos2c[1] = o->Position[1];
    pos2c[2] = o->Position[2];
    AngleMatrix(o->Direction, M68);
    VectorRotate(p, M68, out);
    o->Position[0] = (float)(out[0] + o->TargetPosition[0]);
    o->Position[1] = (float)(out[1] + o->TargetPosition[1]);
    o->Position[2] = (float)(out[2] + o->TargetPosition[2]);
    AngleMatrix(o->Angle, M68);
    CreateTail(o, M68);
    o->Direction[2] = (float)(o->Direction[2] - 11.0f);
    if ((rand() % 2) == 0)
        CreateParticle(BITMAP_FIRE, o->Position, o->Angle, o->Light, 0, 1.0f, NULL);
    fScale = (float)((double)(rand() % 10) + 5.0f);
    CreateJoint(BITMAP_JOINT_THUNDER, pos2c, o->Position, o->Angle, 3, NULL, fScale, 5, 10);
    fScale = (float)((double)(rand() % 8) + 4.0f);
    CreateJoint(BITMAP_JOINT_THUNDER, pos2c, o->Position, o->Angle, 3, NULL, fScale, 5, 10);
L_004714fa:
    if ((CHARACTER*)o->Target == Hero && o->LifeTime > 18 && ((i + 1) % 6) == 0)
        AttackCharacterRange(o->Skill, o->Position, 150.0f, o->Unknown613, o->PKKey);
    i++;
    if (i < 8) goto L_004713b7;
    Tmp14 = o->LifeTime;
    if (Tmp14 >= 10) goto L_0047156b;
    Light2 = o->Light[0] * 0.6666667f;
    goto L_00471575;

L_0047156b:
    Light2 = (double)Tmp14 * 0.033333335f;
L_00471575:
    o->Light[0] = (float)Light2;
    o->Light[1] = (float)Light2;
L_0047157b:
    o->Light[2] = (float)Light2;

L_0047157e:
    Type = o->Type;
    if (!((Type == 0x4E6 && o->SubType == 6) ||
          Type == 0x4EE ||
          (Type == 0x4E7 && o->LifeTime <= 10)))
        CreateTail(o, Matrix);
    o->LifeTime = o->LifeTime - 1;
    if (o->LifeTime < 0)
    {
        o->Live = false;
        return;
    }
    if ((o->LifeTime % 12) == 0)
        return;
    if (o->Type == 0x4E1 || o->Type == 0x4FD)
    {
        if (o->SubType == 4 || o->SubType == 12)
            MoveJoint(o, iIndex);
    }
}

// @ 0x004716E0 - moves each live trail. The index advances on every turn, live or not.
void MoveJoints(void)
{
    for (int i = 0; i < MAX_JOINTS; i++)
    {
        JOINT* o = &Joints[i];
        if (o->Live)
        {
            MoveJoint(o, i);
        }
    }
}

// @ 0x00471710 - draws the live trails: blend and texture (with the color) per joint, and for each tail
// j < NumTails up to three quads between Tails[j] and Tails[j + 1].
//
// Differs from 5.2: without the NumTails > 0 test before the blend and the texture, without bRenderOneMore, and the
// texture is the Type itself. With Type 0x10A and SubType > 4 there is no BindTexture nor color (the previous
// GL state stays).
//
// Original bug, preserved: Light (the one of the middle sprite of 0x10A) has function scope and, with
// NULL Target, is not stored - CreateSprite uses the one from the previous tail / joint (stack garbage the
// first time, frame [ESP+0x28..0x30]).
//
// Light1 / Light2 / Scroll are stored as float at each step (FSTP float); the rest lives on the x87
// stack (double).
void RenderJoints(void)
{
    // DELIBERATE DEVIATION: zeroed. The original starts with stack garbage (see above); VS2022 in Debug
    // would flag (/RTCu) the read of an uninitialized local.
    vec3_t Light = { 0.f, 0.f, 0.f };

    for (int i = 0; i < MAX_JOINTS; i++)
    {
        JOINT* o = &Joints[i];
        if (!o->Live)
        {
            continue;
        }

        if ((o->Type == 0x4E5 && o->SubType != 2 && o->SubType != 3 && o->SubType != 4) || (o->Type == 0x4E2 && o->SubType == 4))
        {
            EnableAlphaBlendMinus();
        }
        else
        {
            EnableAlphaBlend();
        }

        if (o->Type == 0x10A)
        {
            // Table 0x00471D78; SubType > 4 (unsigned JA) does nothing.
            switch (o->SubType)
            {
            case 0:
            case 4:
            {
                BindTexture(BITMAP_FLARE_BLUE);
                int Life = o->LifeTime;
                if (Life >= 20)
                {
                    Life = 20;
                }
                // FILD / FMUL 0.05f stays in ST0; each component FLD ST0 / FMUL Light[k] / FSTP into the
                // argument.
                double Alpha = (double)Life * 0.05f;
                glColor3f((float)(Alpha * o->Light[0]), (float)(Alpha * o->Light[1]), (float)(Alpha * o->Light[2]));
                break;
            }
            case 1:
            {
                BindTexture(BITMAP_JOINT_SPIRIT);
                int Life = o->LifeTime;
                if (Life >= 20)
                {
                    Life = 20;
                }
                double Alpha = (double)Life * 0.05f;
                glColor3f((float)(Alpha * o->Light[0]), (float)(Alpha * o->Light[1]), (float)(Alpha * o->Light[2]));
                break;
            }
            case 2:
            {
                BindTexture(BITMAP_FLARE_FORCE);
                int Life = o->LifeTime;
                if (Life >= 20)
                {
                    Life = 20;
                }
                double Alpha = (double)Life * 0.05f;
                glColor3f((float)(Alpha * o->Light[0]), (float)(Alpha * o->Light[1]), (float)(Alpha * o->Light[2]));
                break;
            }
            case 3:
                BindTexture(BITMAP_JOINT_SPIRIT);
                glColor3f(o->Light[0], o->Light[1], o->Light[2]);
                break;
            }
        }
        else
        {
            // A single CALL (0x004718D8), with PUSH 0x4E6 or PUSH Type.
            BindTexture(o->Type == 0x4E7 ? 0x4E6 : o->Type);
            glColor3fv(o->Light);
        }

        // NumTails re-read on each turn.
        for (int j = 0; j < o->NumTails; j++)
        {
            bool  bTile = false;
            float Light1, Light2;

            if (o->Type == 0x4EC || o->Type == 0x4ED || (o->Type == 0x4E6 && (o->SubType == 7 || o->SubType == 10)))
            {
                bTile = true;
                // FILD / FMUL 0.0625f / FSTP float.
                Light1 = (float)((double)(o->NumTails - j) * 0.0625f);
                Light2 = (float)((double)(o->NumTails - j - 1) * 0.0625f);
            }
            else
            {
                // FILD (MaxTails - 1) stays in ST1; FILD numerator / FDIV ST0,ST1 / FSTP float.
                double Div = (double)(o->MaxTails - 1);
                Light1 = (float)((double)(o->NumTails - j) / Div);
                Light2 = (float)((double)(o->NumTails - j - 1) / Div);
            }

            // __ftol / CDQ / IDIV 1000 (signed remainder) / FILD / FMUL 0.001f / FSTP float.
            float Scroll = (float)((double)((int)WorldTime % 1000) * 0.001f);

            if (o->Type == 0x4E6 || o->Type == 0x4E7)
            {
                // FLD / FADD ST0,ST0 / FSUB Scroll / FSTP float.
                Light1 = (float)((double)Light1 + Light1 - Scroll);
                Light2 = (float)((double)Light2 + Light2 - Scroll);
            }
            if (bTile)
            {
                // The doubled Scroll is stored: it also holds for the 0x4E6 / 0x4E7 adjustment further down.
                Scroll = (float)((double)Scroll + Scroll);
                Light1 = (float)((double)Light1 + Light1 - Scroll);
                Light2 = (float)((double)Light2 + Light2 - Scroll);
            }

            if (o->Type == 0x4EE)
            {
                // FILD (MaxTails - j) / FIDIV MaxTails / FADD ST0,ST0 / FMUL Light[0] / FSTP float.
                double Ratio = (double)(o->MaxTails - j) / (double)o->MaxTails;
                float  Luminosity = (float)((Ratio + Ratio) * o->Light[0]);
                glColor3f(Luminosity, Luminosity, Luminosity);
                glBegin(GL_QUADS);
                glTexCoord2f(Light1, 0.f);
                glVertex3fv(o->Tails[j][0]);
                glTexCoord2f(Light1, 1.f);
                glVertex3fv(o->Tails[j][1]);
                glTexCoord2f(Light2, 1.f);
                glVertex3fv(o->Tails[j + 1][1]);
                glTexCoord2f(Light2, 0.f);
                // 0x00471AB2: jumps to the last glVertex3fv / glEnd of the common 0-1 quad.
                goto LastVertex;
            }

            if (o->Type == 0x10A && (o->SubType == 0 || o->SubType == 4))
            {
                if (o->Target != NULL)
                {
                    // FLD Position[2] / FADD 50.f / FSUBR Tails[j][0][2] / FMUL 0.01f: in x87.
                    double Height = ((double)o->Tails[j][0][2] - ((double)o->Target->Position[2] + 50.f)) * 0.01f;
                    // FCOM 0.f + TEST AH,0x41 / JNZ: less, equal or NaN go to the copy - the C `>`
                    // also gives false with NaN.
                    if (Height > 0.f)
                    {
                        Light[0] = (float)((double)o->Light[0] - Height);
                        Light[1] = (float)((double)o->Light[1] - Height);
                        Light[2] = (float)((double)o->Light[2] - Height);
                        glColor3fv(Light);
                    }
                    else
                    {
                        Light[0] = o->Light[0];
                        Light[1] = o->Light[1];
                        Light[2] = o->Light[2];
                        glColor3fv(o->Light);
                    }
                }
                else
                {
                    // Light is NOT stored (bug, see above).
                    glColor3f(1.f, 1.f, 1.f);
                }

                // CDQ / SUB / SAR 1: signed division.
                if (j == o->NumTails / 2)
                {
                    // [ESP+0x34..0x3C]. Three FLD 0.f and the sums in x87; Z and Y are stored BEFORE the
                    // scaling, X only after the FMUL.
                    vec3_t Position;
                    double SumX = 0.f;
                    double SumY = 0.f;
                    double SumZ = 0.f;
                    for (int k = 0; k < 4; k++)
                    {
                        SumX += o->Tails[j][k][0];
                        SumY += o->Tails[j][k][1];
                        SumZ += o->Tails[j][k][2];
                    }
                    Position[2] = (float)SumZ;
                    Position[1] = (float)SumY;
                    Position[0] = (float)(SumX * 0.25f);
                    Position[1] = Position[1] * 0.25f;
                    Position[2] = Position[2] * 0.25f;
                    CreateSprite(BITMAP_FLARE_BLUE, Position, 0.7f, Light, NULL, 0, 0);
                }
            }
            else if (o->Type == 0x4E7)
            {
                int   Tail = (int)o->Light[2];
                float Gray;
                if (Tail == j)
                {
                    // FILD j / FSUBR Light[2] / FSTP float.
                    Gray = (float)((double)o->Light[2] - (double)j);
                }
                else if (Tail < j)
                {
                    Gray = 0.f;
                }
                else
                {
                    Gray = 0.7f;
                }
                glColor3f(Gray, Gray, Gray);
            }

            if (!(o->Type == 0x4E5 && o->SubType == 2))
            {
                glBegin(GL_QUADS);
                glTexCoord2f(Light1, 1.f);
                glVertex3fv(o->Tails[j][2]);
                glTexCoord2f(Light1, 0.f);
                glVertex3fv(o->Tails[j][3]);
                glTexCoord2f(Light2, 0.f);
                glVertex3fv(o->Tails[j + 1][3]);
                glTexCoord2f(Light2, 1.f);
                glVertex3fv(o->Tails[j + 1][2]);
                glEnd();
            }

            if (o->Type == 0x4E6 || o->Type == 0x4E7)
            {
                // FLD Scroll / FADD ST0,ST0 (not stored) / FLD ST0 / FADD Light1 / FSTP ... - 2S + L.
                double Scroll2 = (double)Scroll + Scroll;
                Light1 = (float)(Scroll2 + Light1);
                Light2 = (float)(Scroll2 + Light2);
            }

            glBegin(GL_QUADS);
            glTexCoord2f(Light1, 0.f);
            glVertex3fv(o->Tails[j][0]);
            glTexCoord2f(Light1, 1.f);
            glVertex3fv(o->Tails[j][1]);
            glTexCoord2f(Light2, 1.f);
            glVertex3fv(o->Tails[j + 1][1]);
            glTexCoord2f(Light2, 0.f);
LastVertex:
            glVertex3fv(o->Tails[j + 1][0]);
            glEnd();
        }
    }
}
