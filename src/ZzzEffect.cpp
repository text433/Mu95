// ZzzEffect.cpp - effects (Effects). Module of the 0.97d binary from AddRangeAttack 0x0045E7B0 and
// DeleteEffect 0x0045F720 (and
// CreateEffect 0x0045F7C0 right after) up to RenderEffectShadows
// 0x0046A4C0, before ZzzEffectBlurSpark (CreateBlur 0x0046A9A0). In 5.2 DeleteEffect,
// CreateEffect, CreateBomb and CreateInferno are in ZzzEffect.cpp, hence the name.
//
// Ported in this file:
//   0x0045E6E0  CheckCharacterRange (5.2 name; dead code) - CharactersClient 0x08033C38, Hero 0x08033C40
//   0x0045E780  FindSameKey (5.2 name; dead code)
//   0x0045E7B0  AddRangeAttack (Ghidra and 5.2 name)
//   0x0045E8C0  AttackCharacterRange (5.2 name; FUN_0045E8C0 in Ghidra) - sends the C1 1D
//   0x0045F720  DeleteEffect (Ghidra and 5.2 name)
//   0x0045F630  EmitBuffSparkJointsPerTick (0.97k port name, 2026-11-23)
//   0x0045F770  SearchEffect (5.2 name; dead code) - Effects 0x08085CD8 (200, stride 0x1BC)
//   0x0045F7C0  CreateEffect (Ghidra and 5.2 name)
//   0x00464860  CheckTargetRange (97d table name)
//   0x004649E0  MoveParticle (5.2 name; renamed in Ghidra)
//   0x00464A80  MoveJump (5.2 name; dead code) - RequestTerrainHeight 0x004F2A90; 1.0f 0x0054D56C,
//               0.4f 0x0054D89C, -0.4f 0x0054D984
//   0x00464AF0  CreateBomb (Ghidra and 5.2 name)
//   0x00464BF0  CreateBomb2 (5.2 name, 2026-11-23)
//   0x00464D00  CreateInferno (Ghidra and 5.2 name)
//   0x00464E40  CheckClientArrow (5.2 name; FUN_00464E40 in Ghidra)
//   0x004654D0  MoveEffect (Ghidra and 5.2 name) - the 18 KB Type switch
//   0x00469E20  MoveEffects (Ghidra and 5.2 name)
//   0x00469E50  RenderWheelWeapon (Ghidra name)
//   0x0046A010  RenderFuryStrike (Ghidra and 5.2 name)
//   0x0046A180  RenderSkillSpear (5.2 name; dead code) - Models 0x05D9D3BC (model 0x10A), BoneTransform
//               0x06EE5100, 0.05f 0x0054D85C
//   0x0046A220  RenderEffects (Ghidra and 5.2 name)
//   0x0046A4C0  RenderEffectShadows (Ghidra and 5.2 name)
//
// AttackCharacterRange / CheckClientArrow: CharactersClient 0x08033C38, Hero 0x08033C40,
// CharacterAttribute 0x081F135C (Skill +0x57); g_byPacketSerialSend 0x05D9B35B and SocketClient
// 0x055C51F0 via the SendRequestMagicAttack macro; 0.01f = 0x0054D594, 100.0f = 0x0054D4F0.
//
// AddRangeAttack: CharactersClient 0x08033C38 (pointer; stride 0x394, 400 = MAX_CHARACTERS_CLIENT) and Hero
// 0x08033C40 (re-read each iteration); Object.Live +0x00, Position +0x10 / +0x14, Kind +0x84 (2 and 1),
// Visible +0x160, Key +0x1DC (short), +0x2FD (Dead, byte). No stored x87 besides dx / dy (float).
//
// CreateBomb: CreateParticle 0x004731A0; rand 0x0053D633 (CRT). 80.f (0x0054D860) =
// height above p; immediates 1.0f (0x3F800000, light and scale) and 0.7f (0x3F333333, the light of 0x4BF).
// Particles 0x497 and 0x4BF with no name checked in 0.97d (they stay raw).
//
// CreateInferno: AngleMatrix 0x004F5340 / VectorRotate 0x004F5640 (ZzzMathLib); CreateBomb
// 0x00464AF0 and CreateEffect 0x0045F7C0; rand 0x0053D633 (CRT). 45.f
// (0x0054D82C) = angle step; immediates 1.0f (0x3F800000, the light) and -220.0f (0xC35C0000, the
// radius). Effect 0xC5 + rand() % 2 = MODEL_STONE1 + 0 / 1 in 5.2 (not checked against the 0.97d
// numbering: it stays raw).
//
// DeleteEffect: Effects 0x08085CD8 (OBJECT[200], stride 0x1BC; the loop walks &Effects[i].SubType,
// 0x08085CDC, up to 0x0809B7BC); Live +0x00, Type +0x02 (short, MOVSX), SubType +0x04, Owner +0xFC.
// SubType -1 = any.
//
// MoveEffects: MoveEffect 0x004654D0. Globals: Effects 0x08085CD8 (OBJECT[200], stride
// 0x1BC; the loop stops at 0x0809B7B8, the start of Joints).
//
// MoveParticle: AngleMatrix 0x004F5340 / VectorRotate 0x004F5640 (ZzzMathLib). No constants.
//
// RenderWheelWeapon / RenderFuryStrike: ItemObjectAttribute 0x004FE180, RequestTerrainLight 0x004F2EF0,
// BMD::Animation 0x0043F070, RenderPartObject 0x005009E0, crt_ftol 0x0053D6A8 (the (int) cast); Models
// 0x05D9D3BC, Hero 0x08033C40, BoneTransform 0x06EE5100. 0x190 = base of the weapon models (owner's Weapon
// + 0x190). 30.0f (0x0054D834), 100.0f (0x0054D4F0), 5.0f (0x0054D6C8), 90.0f (0x42B40000).
//
// RenderEffects: TestFrustrum 0x004F4B20; BMD::Animation 0x0043F070, RenderPartObject 0x005009E0, CreateSprite 0x00477370,
// AddTerrainLight 0x004F2C50, RenderObjectModel 0x004F75C0. Globals: Effects (the loop walks +0x28,
// 0x08085D00, up to 0x0809B7E0), Models 0x05D9D3BC (pointer), BoneTransform 0x06EE5100,
// PrimaryTerrainLight 0x086CA928. Constants: 400.f = frustum Range; 0.1f (0x0054D4F4), 0.05f
// (0x0054D85C). Effects 0xB6 / 0xB9 / 0x104..0x107 / 0x10C / 0x238 and the range 0xBE..0x10C drawn
// by RenderObjectModel; 0xEE / 0xF3 nothing; 0x103 only with LifeTime (int) < 10; 0x10A own model
// with light LifeTime * Light * 0.05; 0x4BA..0x4BC thirty sprites 0x498 along the Direction.
//
// RenderEffectShadows: crt_rand 0x0053D633 (rand), EnableAlphaBlend 0x0050C610, crt_ftol 0x0053D6A8
// (the (int) cast), RenderCircle 0x00471EA0, RenderTerrainAlphaBitmap 0x004F4140. Globals: Effects (the
// loop walks +0x60, 0x08085D38, up to 0x0809B818), WorldTime 0x05D9B46C. Constants (.rdata): 1.0f
// (0x0054D56C), 0.2f (0x0054D6DC), 0.05f (0x0054D85C), 0.5f (0x0054D504), 0.15f (0x0054D924), 0.4f
// (0x0054D89C), 0.6f (0x0054D534), 0.1f (0x0054D4F4 and 0x0054D9F0), 0.55f (0x0054DA14); immediates
// 90 / 130 / 200 (RenderCircle) and 2.0f (the 0x4B0 decal). Effects with decal: 0x4F0 and 0x4F1
// (both with texture 0x4F0), 0x4B0, 0x4A7.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Sound/DSPlaySound.h"
#include "Net/wsclientinline.h" // CStreamPacketEngine (the C1 1D of AttackCharacterRange)
#include <math.h>
#include <stdlib.h>

// @ 0x0045E6E0 - dead code (no caller). Is there any character (CharactersClient) that is neither the owner
// of the effect nor the hero, alive, visible and without byte +0x2FD, within Range (2D) of so->Position? No PKKey,
// Kind nor the `c != Hero || Kind == KIND_MONSTER` of 5.2. Order of the filters: Owner, Live, Visible, Hero,
// +0x2FD. dx and dy are stored floats (FSTP float); the sum dy*dy + dx*dx, the FSQRT and the FCOMP against Range
// stay on the x87 stack (double). NaN: the original's TEST AH,0x41 / JNZ FIRES (C0 and C3 set) and returns
// true, so the condition is !(Distance > Range).
bool CheckCharacterRange(OBJECT* so, float Range)
{
    CHARACTER* c = CharactersClient;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++, c++)
    {
        if (so->Owner == (OBJECT*)c)
        {
            continue;
        }
        float dx = so->Position[0] - c->Object.Position[0];
        float dy = so->Position[1] - c->Object.Position[1];

        if (!c->Object.Live)
        {
            continue;
        }
        if (!c->Object.Visible)
        {
            continue;
        }
        if (c == Hero)
        {
            continue;
        }
        if (c->Dead != 0)
        {
            continue;
        }
        double Distance = sqrt((double)dy * (double)dy + (double)dx * (double)dx);
        if (!(Distance > Range))
        {
            return true;
        }
    }
    return false;
}

// @ 0x0045E780 - dead code (no caller). Is Key already in DamageKey[0..iCount-1]? Signed index and count.
bool FindSameKey(int* DamageKey, int iCount, int Key)
{
    for (int i = 0; i < iCount; i++)
    {
        if (DamageKey[i] == Key)
        {
            return true;
        }
    }
    return false;
}

// @ 0x0045E7B0 - collects into DamageKey (up to iMaxKey) the Keys of the living, visible characters (not the hero,
// nor the one with +0x2FD set) within Range (2D) of Position: monsters (Kind 2) with no further test and players
// (Kind 1) with Key == PKKey; without repeats. Returns false only when *piCount is already >= iMaxKey on entry;
// true at the end of the loop or when the vector fills. The only caller (UseSkillWarrior) does not read the return.
// dx and dy are stored floats in the original (FSTP float); the rest of the math (dy*dy + dx*dx, FSQRT and
// FCOMP against Range) stays on the x87 stack: double. NaN: the original's TEST AH,0x41 / JZ does NOT jump with
// NaN (C0 and C3 set), so NaN passes as "within range": !(dist > Range).
bool AddRangeAttack(vec3_t Position, float Range, short PKKey, int DamageKey[], int* piCount, int iMaxKey)
{
    if (!(*piCount < iMaxKey))
    {
        return false;
    }

    CHARACTER* c = CharactersClient;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++, c++)
    {
        float dx = Position[0] - c->Object.Position[0];
        float dy = Position[1] - c->Object.Position[1];

        if (!c->Object.Live)
        {
            continue;
        }
        if (!c->Object.Visible)
        {
            continue;
        }
        if (c == Hero)
        {
            continue;
        }
        if (c->Dead != 0)
        {
            continue;
        }
        double Distance = sqrt((double)dy * (double)dy + (double)dx * (double)dx);
        if (Distance > Range)
        {
            continue;
        }

        if (c->Object.Kind == 2 || (c->Object.Kind == 1 && c->Key == PKKey))
        {
            int n = *piCount;
            int j;
            for (j = 0; j < n; j++)
            {
                if (DamageKey[j] == (int)c->Key)
                {
                    break;
                }
            }
            if (j < n)
            {
                continue;
            }
            DamageKey[n] = (int)c->Key;
            n++;
            *piCount = n;
            if (n >= iMaxKey)
            {
                break;
            }
        }
    }
    return true;
}

// @ 0x0045E8C0 - AttackCharacterRange (5.2 name; FUN_0045E8C0 in Ghidra): collects up to 5 Keys of the
// living, visible characters (not the hero, nor the one with +0x2FD set) within Range (2D) of Position -
// monsters (Kind 2) with no further test, players (Kind 1) with Key == PKKey - and sends the C1 1D (area
// magic attack). Returns false only if nobody was collected; true in the other cases, including when the hero's
// ID has "webzen" (sends nothing), the socket is invalid or the send fails.
//
// Differences from AddRangeAttack: does not remove repeats (the keys come in table order, repeats
// included), stops at the fifth target, and the distance is computed BEFORE the Live test (no
// visible effect). dx and dy stay on the x87 stack (double); only the root is stored as float (FSTP at 0x0045E9DE) and
// it is that float that the FCOMP compares with Range. NaN: the original's TEST AH,0x41 / JZ only discards the ordered
// "greater", so NaN passes: !(Distance > Range). Skills 8 and 9 store StormTime = 10 in the
// target (except MonsterIndex 0x4D, 0x4B, 0x49, 0x83..0x86) before collecting the Key.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterAttribute->Skill[SkillIndex] surrounded
// by the ProtHash584_* on CharacterMachine (0x0045E8DB-0x0045E992), and the packet serial by those of
// one byte (g_byPacketSerialSend, 0x0045F32A-0x0045F3EB). Here the access is direct; the packet goes out via the
// SendRequestMagicAttack macro (Init C1 1D, Skill / x / y / Serial / Count / keys, encrypted Send). The
// SkillIndex is used with all 32 bits, with no range test (0x0045E943).
bool AttackCharacterRange(int SkillIndex, float* Position, float Range, BYTE Serial, short PKKey)
{
    int Skill = CharacterAttribute->Skill[SkillIndex];

    CHARACTER* c = CharactersClient;
    int DamageKey[5];
    int Count = 0;
    float Distance = 0.f;

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++, c++)
    {
        // FLD Position / FSUB: deltas on the x87 stack (double), not stored; only the root becomes float.
        double dx = (double)Position[0] - (double)c->Object.Position[0];
        double dy = (double)Position[1] - (double)c->Object.Position[1];
        Distance = (float)sqrt(dy * dy + dx * dx);

        if (!c->Object.Live)
        {
            continue;
        }
        if (!c->Object.Visible)
        {
            continue;
        }
        if (c == Hero)
        {
            continue;
        }
        if (c->Dead)
        {
            continue;
        }
        if (Distance > Range)
        {
            continue;
        }

        if (c->Object.Kind != 2)
        {
            if (c->Object.Kind != 1)
            {
                continue;
            }
            if (c->Key != PKKey)
            {
                continue;
            }
        }

        if (Skill == 8 || Skill == 9)
        {
            if (c->MonsterIndex != 0x4D && c->MonsterIndex != 0x4B && c->MonsterIndex != 0x49
                && c->MonsterIndex != 0x83 && c->MonsterIndex != 0x84 && c->MonsterIndex != 0x85
                && c->MonsterIndex != 0x86)
            {
                c->StormTime = 10;
            }
        }
        DamageKey[Count++] = (int)c->Key;
        if (Count >= 5)
        {
            break;
        }
    }

    if (Count <= 0)
    {
        return false;
    }

    // FLD Position[i] / FMUL 0.01f (0x0054D594) / __ftol: products not stored (double).
    SendRequestMagicAttack(Skill, (int)((double)Position[0] * 0.01f), (int)((double)Position[1] * 0.01f), Serial, Count, DamageKey);
    return true;
}

// @ 0x0045F720 - erases (Live = false) all living effects of this Type and owner; with SubType != -1,
// only those of this SubType. Does not stop at the first. Order of the tests: Live, Type, SubType, Owner.
void DeleteEffect(int Type, OBJECT* Owner, int SubType)
{
    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        OBJECT* o = &Effects[i];
        if (o->Live && o->Type == Type && (SubType == -1 || o->SubType == SubType) && o->Owner == Owner)
        {
            o->Live = false;
        }
    }
}

// @ 0x0045F630 - three 0x4EB trails (SubType and owner of o) that leave a point around Position (no
// name checked; called by MoveEffect, Types 0x4F0 / 0x4F1). 1 argument. No return.
// Each offset is Position - rotation of (0, -200, 0) by (rand % 90, 0, rand % 360); Z adds 120.0f
// (0x0054D8F4) on the x87 stack (FSUB / FADD / a single FSTP, 0x0045F6EB..0x0045F6FD).
void EmitBuffSparkJointsPerTick(OBJECT* o)
{
    vec3_t Direction;
    vec3_t Angle;
    vec3_t Offset;
    float  Matrix[3][4];
    int    Count;

    Direction[0] = 0.0f;                    // 0x0045F63A
    Direction[1] = -200.0f;                 // 0x0045F642 (0xC3480000)
    Direction[2] = 0.0f;                    // 0x0045F64A
    for (Count = 3; Count != 0; Count--)    // 0x0045F655 MOV EBX,3 .. 0x0045F709 / 0x0045F70A
    {
        Angle[1] = 0.0f;                                    // 0x0045F665
        Angle[0] = (float)(rand() % 90);                    // 0x0045F65A..0x0045F677
        Angle[2] = (float)(rand() % 360);                   // 0x0045F67B..0x0045F69A
        AngleMatrix(Angle, Matrix);                         // 0x0045F69E
        VectorRotate(Direction, Matrix, Offset);            // 0x0045F6B2
        Offset[0] = o->Position[0] - Offset[0];             // 0x0045F6B7..0x0045F6D0
        Offset[1] = o->Position[1] - Offset[1];             // 0x0045F6D4..0x0045F6E7
        Offset[2] = (float)(((double)o->Position[2] - Offset[2]) + 120.0f);     // 0x0045F6EB..0x0045F6FD
        CreateJoint(BITMAP_JOINT_HEALING, Offset, o->Position, Angle, o->SubType, o->Owner, 5.0f, -1, 0);  // 0x0045F701
    }
}

// @ 0x0045F770 - dead code (no caller). Is there a living effect of this iType and owner pOwner? No
// iSubType from 5.2. The loop is a do-while: Effects[0] is always examined. Type is short (MOVSX).
bool SearchEffect(int iType, OBJECT* pOwner)
{
    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        OBJECT* o = &Effects[i];
        if (o->Live && (int)(short)o->Type == iType && o->Owner == pOwner)
        {
            return true;
        }
    }
    return false;
}

// @ 0x0045F7C0 - creates an effect (CreateEffect in Ghidra and 5.2): finds the 1st free slot of Effects, stores the
// common fields and dispatches by Type (tables 0x004645F0 / 0x00464648 / 0x004646D4 and the jumps at 0x00463743).
// 9 arguments; Skill and SkillIndex are read only as a byte. Re-entry of case 0x100 by JMP (goto). Real
// recursion (Type 0xFF) in cases 0xF2 and 0xD8..0xE0.
// DELIBERATE DEVIATION: memory protection (inline ProtHash584 blocks: LOCK/UNLOCK of CharacterMachine, hash probes,
// new/delete 0x584/0x585, decrypt, CErrorReport "Hash table full"). Not ported, and the rand() calls it
// spends are NOT reproduced. The only game effect inside the windows stays: Effect+0x88 = PacketSerial
// (and PacketSerial++ in cases 0xEE/0xF4/0xCC/0xC8).
void CreateEffect(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, OBJECT* Target, short PKKey, WORD SkillIndex, WORD Skill)
{
    OBJECT* Effect;                         // EBP
    float* pPosition;                       // ESI (caller's Position; after the re-entry of case 0x100, that of the 1st effect)
    float* pAngle;                          // EBX (same for Angle)
    BYTE dl;                                // DL (Skill, then SkillIndex)
    float vIn[3], vOut[3];                  // frame k=0x10 / 0x1C
    DWORD Temp28, Temp2C, Temp30;           // frame k=0x28..0x30
    float vB[3], vC[3];                     // frame k=0x34 / 0x40
    float Matrix[3][4];                     // frame k=0x4C
    double st0;                             // x87 ST0 pending between blocks
    int n0;
    int E4_Rand;
    int F3_i;
    int D8_Rand;
    int F18_Count;
    float* F18_pAngle;
    float* F18_pLight;
    DWORD F1F_Serial;
    DWORD F1F_Arg4;
    DWORD F1F_Arg5;
    double F19_Acc;
    int D2_IntTmp;
    int Pk_Int;
    DWORD Fd_Eax;
    int F47E_Rand;
    double F47E_Fator;
    double F47E_Cos;
    int F13_TypeOff;
    int F13_Rand;
    int F13_Loop;
    double F13_Z;
    float F566_Angle[3];
    int F566_Count;
    int F566_Rand;
    float F4F7_Tmp;

    dl = (BYTE)Skill;                       // 0x0045F7C0: the 9th argument is read only as a byte
    pPosition = Position;                   // ESI
    pAngle = Angle;                         // EBX
    Temp28 = Temp2C = Temp30 = 0;
    vB[0] = vB[1] = vB[2] = vC[0] = vC[1] = vC[2] = 0;
    st0 = 0;

    // ---- slice 0x0045F7C0 ----
L_0045F7D8:                                 // target of the case 0x100 re-entry (JMP, no CALL)
    Effect = (OBJECT*)&Effects[0];          // 0x0045F7DF
L_0045F7E4:
    // 0x0045F7E4 (JGE, signed): no free slot, exits without creating. The original compares with &Joints
    // (0x0809B7B8), which in the binary is the end of Effects (0x08085CD8 + 200 * 0x1BC). In the port the order of
    // globals in memory is the VS2022 one (Joints comes BEFORE Effects): comparing with &Joints made the
    // loop exit at the first slot and no effect was created. Deviation of the letter in service of fidelity:
    // it compares with the same address the original meant.
    if ((int)Effect >= (int)&Effects[MAX_EFFECTS])
    {
        goto L_004645E8;
    }
    if (Effect->Live != 0)                  // 0x0045F7F0
    {
        Effect = (OBJECT*)((BYTE*)Effect + 0x1BC);  // 0x0045F7F6
        goto L_0045F7E4;
    }

    Effect->Live = 1;                       // 0x0045F805
    Effect->Type = (WORD)Type;              // 0x0045F809
    Effect->SubType = SubType;              // 0x0045F80D
    Effect->LightEnable = 1;                // 0x0045F813
    Effect->HiddenMesh = -1;                // 0x0045F81A
    Effect->BlendMesh = -1;                 // 0x0045F81D
    Effect->BlendMeshLight = 1.0f;          // 0x0045F82B
    Effect->BlendMeshTexCoordU = 0;         // 0x0045F82E
    Effect->BlendMeshTexCoordV = 0;         // 0x0045F831
    Effect->AnimationFrame = 0;             // 0x0045F834
    Effect->AlphaEnable = 0;                // 0x0045F83A
    Effect->Alpha = 1.0f;                   // 0x0045F841
    Effect->PriorAnimationFrame = 0;        // 0x0045F84E
    Effect->Scale = 0.9f;                   // 0x0045F854
    Effect->Owner = Target;                 // 0x0045F85B
    Effect->Velocity = 0.3f;                // 0x0045F869
    Effect->PKKey = PKKey;              // 0x0045F873 (WORD)
    Effect->Kind = dl;                      // 0x0045F881 (the 9th argument, read only as a byte)
    dl = (BYTE)SkillIndex;                  // 0x0045F887
    Effect->Unknown85 = dl;                 // 0x0045F890
    Effect->RenderType = 0;                 // 0x0045F89C
    *(DWORD*)((BYTE*)Effect + 0xF4) = 0;    // 0x0045F8A0
    // 0x0045F8A6: the 9th argument slot now holds &Effect->Light (here Effect->Light is written directly)
    ((DWORD*)Effect->Light)[0] = ((DWORD*)Light)[0];            // 0x0045F8AD (copy through an integer register)
    ((DWORD*)Effect->Light)[1] = ((DWORD*)Light)[1];
    ((DWORD*)Effect->Light)[2] = ((DWORD*)Light)[2];
    ((DWORD*)Effect->Angle)[0] = ((DWORD*)pAngle)[0];           // 0x0045F8C8
    ((DWORD*)Effect->Angle)[1] = ((DWORD*)pAngle)[1];
    ((DWORD*)Effect->Angle)[2] = ((DWORD*)pAngle)[2];
    ((DWORD*)Effect->Position)[0] = ((DWORD*)pPosition)[0];    // 0x0045F8DC
    ((DWORD*)Effect->Position)[1] = ((DWORD*)pPosition)[1];
    ((DWORD*)Effect->Position)[2] = ((DWORD*)pPosition)[2];
    Effect->Direction[0] = 0;               // 0x0045F8EC
    Effect->Direction[1] = 0;               // 0x0045F8F2
    Effect->Direction[2] = 0;               // 0x0045F8F8

    // Dispatch by Type (CMP ECX,0xF6 at 0x0045F825; JLE 0x0045F8FE)
    if (Type > 0xF6)
    {
        if (Type > 0x1F0)                   // 0x0045F904 / JG
        {
            goto L_00463743;
        }
        if (Type == 0x1F0)                  // 0x0045F910
        {
            goto L_004638E2;
        }
        if ((DWORD)(Type - 0xF7) > 0x15)    // 0x0045F91C (JA, unsigned)
        {
            goto L_004645E8;
        }
        switch (Type)                       // 0x0045F925 JMP [ECX*4+0x004645F0]
        {
        case 0xF7: goto L_004632F0;
        case 0xF8: goto L_0046331E;
        case 0xF9: goto L_0046334F;
        case 0xFA: goto L_0046336E;
        case 0xFB: goto L_0046339C;
        case 0xFC: goto L_004633CD;
        case 0xFD: goto L_00463186;
        case 0xFE: goto L_004631B4;
        case 0xFF: goto L_004631FF;
        case 0x100: goto L_0045F92C;
        case 0x103: goto L_00463129;
        case 0x104: goto L_004635B2;
        case 0x105: goto L_004635B2;
        case 0x106: goto L_00463421;
        case 0x107: goto L_00463421;
        case 0x109: goto L_00463412;
        case 0x10A: goto L_00463142;
        case 0x10C: goto L_00463109;
        default: goto L_004645E8;           // 0x101, 0x102, 0x108, 0x10B
        }
    }

    // L_0045F9E4: Type <= 0xF6
    if (Type == 0xF6)
    {
        goto L_004630E7;
    }
    switch (Type)                           // 0x0045F9EA: idx = Type - 0xB6 (<= 0x3F), byte from 0x004646D4, JMP [EDX*4+0x00464648]
    {
    case 0xB6: goto L_0046308F;
    case 0xB9: goto L_004630C7;
    case 0xBE: goto L_0046275A;
    case 0xBF: goto L_00462970;
    case 0xC0: goto L_00463072;
    case 0xC2: goto L_00463021;
    case 0xC4: goto L_00462748;
    case 0xC5:
    case 0xC6:
    case 0xD5:
    case 0xD6: goto L_00462CAA;
    case 0xC7:
    case 0xE7:
    case 0xE8: goto L_00462CEA;
    case 0xC8: goto L_004626A1;
    case 0xC9: goto L_00462724;
    case 0xCA: goto L_00461C3E;
    case 0xCB: goto L_00462606;
    case 0xCC: goto L_0046262E;
    case 0xCD: goto L_00461BD2;
    case 0xD1: goto L_00461B78;
    case 0xD2: goto L_00462C0F;
    case 0xD3: goto L_00462C1B;
    case 0xD4: goto L_004628EB;
    case 0xD7: goto L_00462EF7;
    case 0xD8: case 0xD9: case 0xDA: case 0xDB: case 0xDC: case 0xDD: case 0xDE: case 0xDF: case 0xE0:
        goto L_0046144C;
    case 0xE1: goto L_00460815;
    case 0xE2:
    case 0xE3: goto L_00462C27;
    case 0xE4:
    case 0xE5:
    case 0xE6: goto L_004607B0;
    case 0xE9: goto L_00460765;
    case 0xED: goto L_0046072B;
    case 0xEE: goto L_00461C50;
    case 0xEF: goto L_00462144;
    case 0xF0: goto L_0045FA08;
    case 0xF1: goto L_00460067;
    case 0xF2: goto L_00460831;
    case 0xF3: goto L_00460E13;
    case 0xF4: goto L_00462557;
    case 0xF5: goto L_004625D5;
    default: goto L_004645E8;               // B7, B8, BA..BD, C1, C3, CE..D0, EA..EC and < 0xB6
    }

L_0045F92C:                                 // case Type 0x100: creates TWO effects
    pAngle = Effect->Angle;                 // 0x0045F930 LEA EBX,[EBP+0x1C]
    Effect->Velocity = 1.0f;                // 0x0045F934
    Effect->LifeTime = 30;                 // 0x0045F93F
    AngleMatrix(pAngle, Matrix);            // 0x0045F946
    vIn[0] = -10.0f;                        // 0x0045F95A
    vIn[1] = -60.0f;                        // 0x0045F962
    vIn[2] = 135.0f;                        // 0x0045F96A
    VectorRotate(vIn, Matrix, vOut);        // 0x0045F972
    Effect->Position[0] = vOut[0] + Effect->Position[0];   // 0x0045F977
    dl = 0;                                 // 0x0045F984 XOR DL,DL: the 2nd effect gets Kind = 0 and +0x85 = 0
    SkillIndex = 0;                         // 0x0045F989
    PKKey = -1;                             // 0x0045F990 (only the WORD is read)
    Target = Effect;                        // 0x0045F99B: the 1st effect becomes the owner of the 2nd
    Effect->Position[1] = vOut[1] + Effect->Position[1];   // 0x0045F9A4
    Light = Effect->Light;                  // 0x0045F9AB (the arg9 slot held &Effect->Light)
    pPosition = Effect->Position;           // 0x0045F9B2 MOV ESI,EDI
    Type = 0xFF;                            // 0x0045F9B4
    Effect->Position[2] = vOut[2] + Effect->Position[2];   // 0x0045F9C4
    Effect->Scale = 0.8f;                   // 0x0045F9CE
    Effect->Direction[1] = -70.0f;          // 0x0045F9D5 (0xC28C0000)
    // 0x0045F9DF JMP 0x0045F7D8: re-enters the body (not a CALL). Position and Angle are NOT rewritten
    // in the argument slots: ESI/EBX (pPosition/pAngle) carry those of the 1st effect; Skill (dl) = 0.
    goto L_0045F7D8;

L_0045FA08:                                 // case Type 0xF0
    Effect->LifeTime = 30;                 // 0x0045FA0A
    Effect->BlendMesh = 0;                  // 0x0045FA11
    n0 = rand();                            // 0x0045FA14
    n0 = n0 % 8 + 10;                       // 0x0045FA19 (signed remainder) ; ADD 0xA
    Effect->Scale = (float)((double)n0 * (double)0.1f);     // 0x0045FA32 FILD / FMUL float 0.1f / FSTP: rounds only on the store
    n0 = rand();                            // 0x0045FA42
    n0 = n0 % 100 + 200;
    Effect->Position[0] = (float)n0 + Effect->Position[0];  // 0x0045FA5C
    n0 = rand();                            // 0x0045FA67
    n0 = n0 % 100 - 50;
    Effect->Position[1] = (float)n0 + Effect->Position[1];  // 0x0045FA7E
    n0 = rand();                            // 0x0045FA8B
    n0 = n0 % 500 + 300;
    Effect->Position[2] = (float)n0 + Effect->Position[2];  // 0x0045FAA5
    Effect->Direction[0] = 0;               // 0x0045FAB2
    Effect->Direction[1] = 0;               // 0x0045FAB8
    n0 = rand();                            // 0x0045FABE
    n0 = n0 % 50;                           // 0x0045FAC9 IDIV 0x32
    Effect->Direction[2] = -50.0f - (float)n0;              // 0x0045FAE8 FSUBR float [0x0054D980] = -50.0f
    Effect->Angle[0] = 0;                   // 0x0045FAFB
    Effect->Angle[1] = 20.0f;               // 0x0045FAFD
    Effect->Angle[2] = 0;                   // 0x0045FB04
    Effect->EyeLeft[0] = Effect->Position[0];               // 0x0045FB07 (copy through register)
    Effect->EyeLeft[1] = Effect->Position[1];
    Effect->EyeLeft[2] = Effect->Position[2];
    // 0x0045FB18: the 3rd argument (TargetPosition) receives &Position and the 4th (Angle) receives the Angle pointer
    // (the PUSH order: 0, -1, 100.0f, Effect, 5, &Angle, &Position, &Position, 0x4EA).
    CreateJoint(BITMAP_JOINT_ENERGY, Effect->Position, Effect->Position, Effect->Angle, 5, Effect, 100.0f, -1, 0);
    // DELIBERATE DEVIATION: memory protection 0x0045FB1D-0x0045FDE0 (LOCK of CharacterMachine; not ported)
    goto L_0045FE26;                        // reads the PacketSerial and unlocks (slice 0x0045FDE2)

    // ---- slice 0x0045FDE2 ----
    // ---- 0x0045FDE2..0x0045FE25: end of LOCK#1 (probes #2/#3 and Insert) of case 0xF0 ----
    // DELIBERATE DEVIATION: memory protection 0x0045FDE2-0x0045FE25 (not ported)
L_0045FE26:
    // case 0xF0, end of the window: reads CharacterMachine (0x0045FE26..0x0045FE36)
    Effect->Weapon = CharacterMachine->PacketSerial;   // MOV DL,[EAX+0x580] ; MOV [EBP+0x88],DL
    // ---- UNLOCK#1 0x0045FE3C..0x00460048 (EBP becomes the CharacterMachine) ----
    // DELIBERATE DEVIATION: memory protection 0x0045FE3C-0x00460048 (not ported); includes the rand()
    // of the encryption at 0x00460009 (not reproduced). All paths end in RET/0x004645E8.
    return;                                               // 0x00460048 RET (and exits to 0x004645E8)

    // ---- 0x00460049..0x00460066: remains of UNLOCK#1 (GetIndex found) ----
    // DELIBERATE DEVIATION: memory protection 0x00460049-0x00460066 (not ported)

L_00460067:
    // case Type 0xF1 (241), entry 0x00460067
    Effect->BlendMesh = -2;                               // [EBP+0x64]
    Effect->Scale = 0.9f;                                 // [EBP+0xC] = 0x3F666666
    Effect->Velocity = 0.5f;                              // [EBP+0xCC] = EDX = 0x3F000000
    if ((unsigned int)Effect->SubType > 4)                // CMP ECX,4 ; JA
    {
        goto L_00460176;
    }
    switch (Effect->SubType)                              // JMP [ECX*4+0x00464714]
    {
    case 0:                                               // 0x00460098
        Effect->Light[0] = 0.8f;                          // 0x3F4CCCCD
        Effect->Light[1] = 0.8f;
        Effect->Light[2] = 0.8f;
        Effect->LifeTime = 15;                           // 0x0F (LifeTime)
        goto L_00460176;
    case 1:                                               // 0x004600BB
        Effect->Light[0] = 1.0f;                          // 0x3F800000
        Effect->Light[1] = 0.5f;                          // EDX = 0x3F000000
        Effect->Light[2] = 0.2f;                          // 0x3E4CCCCD
        Effect->LifeTime = 0x23;                         // ESI = 0x23 (LifeTime)
        goto L_00460176;
    case 2:                                               // 0x004600DD
        Effect->Light[0] = 0.8f;
        Effect->Light[1] = 0.8f;
        Effect->Light[2] = 0.8f;
        Effect->LifeTime = 12;                           // 0x0C
        Effect->HiddenMesh = 0;                           // EAX = 0 (prologue zero)
        Effect->Scale = 0.5f;                             // EDX = 0x3F000000
        goto L_00460176;
    case 3:                                               // 0x00460103
        Effect->Light[0] = 0.8f;
        Effect->Light[1] = 0.8f;
        Effect->Light[2] = 0.8f;
        Effect->LifeTime = 4;
        Effect->HiddenMesh = 1;
        Effect->Scale = 0.02f;                            // 0x3CA3D70A
        Effect->Velocity = 1.0f;                          // 0x3F800000
        Effect->Angle[0] = 90.0f;                         // 0x42B40000
        Effect->Angle[1] = 0.0f;                          // EAX = 0
        Effect->Angle[2] = 0.0f;
        goto L_00460176;
    case 4:                                               // 0x00460148
        Effect->Light[0] = 0.8f;
        Effect->Light[1] = 0.8f;
        Effect->Light[2] = 0.8f;
        Effect->LifeTime = 0x23;                         // ESI = 0x23
        Effect->HiddenMesh = 1;
        Effect->Scale = 0.1f;                             // 0x3DCCCCCD
        Effect->Gravity = 0.0f;                         // [EBP+0xD8] = EAX = 0 (dword zero)
        goto L_00460176;
    }
L_00460176:
    if (Effect->Owner != (OBJECT*)Hero)                   // [EBP+0xFC] vs [0x08033C40]
    {
        goto L_004645E8;
    }
    if (Effect->SubType >= 2)                             // CMP [EBP+4],2 ; JGE (signed)
    {
        goto L_004645E8;
    }
    // ---- 0x00460194..0x0046049D: LOCK#2 (CharacterMachine) ----
    // DELIBERATE DEVIATION: memory protection 0x00460194-0x0046049D (not ported). No game effect
    // inside this range (the window opens at 0x0046049E, next slice).
    goto L_0046049E;                                      // 0x004603DE / 0x00460458

    // ---- slice 0x0046045A ----
    // ---- 0x0046045A..0x0046049D: remains of LOCK#2 (memory protection), targets coming from the previous slice ----
    // DELIBERATE DEVIATION: memory protection 0x0046045A-0x0046049B (not ported)
// (L_0046045A)
// (L_00460471)
// (L_0046048C)
L_0046049E:
    // window open (LOCK#2 ready). 0x0046049E..0x004604C2: PacketSerial of CharacterMachine goes to Effect+0x88 (byte)
    Effect->Weapon = CharacterMachine->PacketSerial;
    // DELIBERATE DEVIATION: memory protection 0x004604BC-0x004606E0 (UNLOCK#2, not ported; its rand() are not reproduced)
// (L_004606E3)
    // 0x004606E3..0x00460704: FUN_0045E8C0(Effect->Unknown85, &Effect->Position, 400.0f, Effect->Weapon, Effect->PKKey)
    // cdecl, 5 args, ADD ESP,0x14. The high bits of EDX/EAX in the original are garbage from the protection block;
    // here they go zero-extended. arg3 = 0x43C80000 (400.0f).
    AttackCharacterRange((int)Effect->Unknown85, Effect->Position, 400.0f, (BYTE)Effect->Weapon, (short)(WORD)Effect->PKKey);
    return;                                        // 0x00460713 RET

    // (0x00460714..0x00460726: UNLOCK#2 branch, protection - not ported)

L_0046072B:                                        // case Type 0xED (237)
    Effect->LifeTime = 0x32;                      // LifeTime = 50
    Effect->Scale = 0.8f;                          // 0x3F4CCCCD
    Effect->Velocity = 1.0f;                       // +0xCC
    Effect->Angle[0] = 0;                          // +0x1C = EAX (prologue zero)
    Effect->BlendMesh = 0;                         // +0x64 = EAX
    Effect->Direction[1] = -50.0f;                 // +0xC4 = 0xC2480000
    Effect->Gravity = -10.0f;                    // +0xD8 = 0xC1200000
    return;                                        // 0x00460764 RET

L_00460765:                                        // case Type 0xE9 (233)
    Effect->LifeTime = 30;                        // LifeTime = 30
    Effect->Scale = 0.7f;                          // 0x3F333333
    Effect->BlendMesh = -2;                        // +0x64 = 0xFFFFFFFE
    if (Effect->SubType == 1)                      // 0x0046077A..0x00460780
    {
        Effect->LifeTime = 20;                    // LifeTime = 20
        Effect->Velocity = 0.1f;                   // 0x3DCCCCCD
        Effect->HiddenMesh = 0;                    // +0x58 = EAX
        return;                                    // 0x0046079D RET
    }
    Effect->Velocity = 0.1f;                       // 0x0046079E
    return;                                        // 0x004607AF RET

L_004607B0:                                        // cases Type 0xE4, 0xE5, 0xE6
    Effect->LifeTime = 100;                       // LifeTime = 100
    E4_Rand = rand();                              // 0x004607B7 CALL crt_rand ; CDQ ; IDIV 10 (signed remainder)
    E4_Rand = E4_Rand % 10 + 4;                    // ADD EDX,4
    Effect->Scale = (float)E4_Rand * 0.1f;         // FILD ; FMUL float [0x0054D4F4]=0.1f ; FSTP [+0xC] (1 rounding)
    Effect->Direction[0] = 0;                      // +0xC0 = 0
    Effect->Direction[1] = -15.0f / Effect->Scale; // FLD float [0x0054D97C]=-15.0 ; FDIV [+0xC] ; FSTP [+0xC4]
    Effect->Direction[2] = -30.0f / Effect->Scale; // FLD float [0x0054D978]=-30.0 ; FDIV [+0xC] ; FSTP [+0xC8]
    Effect->SubType = 1;                           // 0x00460808
    return;                                        // 0x00460814 RET

L_00460815:                                        // case Type 0xE1 (225)
    Effect->LifeTime = 0x2710;                    // LifeTime = 10000
    Effect->Velocity = 0.3f;                       // 0x3E99999A
    Effect->BlendMesh = 0;                         // +0x64 = EAX
    return;                                        // 0x00460830 RET

L_00460831:                                        // case Type 0xF2 (242)
    Effect->LifeTime = 30;                        // LifeTime = 30
    Effect->BlendMesh = -2;                        // 0xFFFFFFFE
    Effect->Scale = 1.0f;                          // 0x3F800000
    // 0x00460846 XOR EDI,EDI (EDI = 0 until the end of the case)
    Effect->Position[2] = Effect->Position[2] + 130.0f;   // FLD [+0x18] ; FADD float [0x0054D974] ; FSTP [+0x18] (float)
    pPosition = Effect->Position;                  // 0x00460851 LEA ESI,[EBP+0x10]
    pAngle = Effect->Angle;                        // 0x0046085C LEA EBX,[EBP+0x1C]
    Effect->Direction[0] = 0;                      // +0xC0 = EDI
    Effect->Direction[1] = -80.0f;                 // +0xC4 = 0xC2A00000
    Effect->Direction[2] = 0;                      // +0xC8 = EDI
    // EyeLeft (+0x40..+0x48) = Position, DWORD copy before CreateJoint
    *(DWORD*)&Effect->EyeLeft[0] = *(DWORD*)&Effect->Position[0];
    *(DWORD*)&Effect->EyeLeft[1] = *(DWORD*)&Effect->Position[1];
    *(DWORD*)&Effect->EyeLeft[2] = *(DWORD*)&Effect->Position[2];
    CreateJoint(BITMAP_JOINT_ENERGY, pPosition, pPosition, pAngle, 5, Effect, 100.0f, -1, 0);   // 0x00460894 (ADD ESP,0x24)
    if (Effect->SubType != 0)                      // 0x00460899..0x004608A1 CMP EAX,EDI ; JZ 0x004608CC
    {
        CreateEffect(MODEL_PIERCING, pPosition, pAngle, Effect->Light, 0, Effect, -1, 0, 0);  // 0x004608B7 real RECURSION
        *(DWORD*)((BYTE*)Effect + 0xF4) = 0;       // 0x004608BC
        Effect->Kind = 1;                          // 0x004608C5
    }
// (L_004608CC)
    // 0x004608CC..0x00460A4B (and 0x00460A4C..0x00460BCF, next slice): LOCK#3 (memory protection)
    // DELIBERATE DEVIATION: memory protection 0x004608CC-0x00460A4B (LOCK#3, not ported)
    // All LOCK#3 paths converge at 0x00460BD2 (window: Effect+0x88 = PacketSerial, next slice)
    goto L_00460BD2;

    // ---- slice 0x00460A4C ----
    // ---- 0x00460A4C..0x00460BD1: end of LOCK#3 (CharacterMachine) - targets 0x00460A4C, 0x00460BA5, 0x00460BC0 ----
    // DELIBERATE DEVIATION: memory protection 0x00460A4C-0x00460BD1 (not ported)
// (L_00460A4C)
// (L_00460BA5)
// (L_00460BC0)
L_00460BD2:
    // window open: the only game effect is storing the PacketSerial in Effect+0x88
    // 0x00460BD2 MOV EAX,[0x081F1364] ; 0x00460BDE DL=[EAX+0x580] ; 0x00460BEA [EBP+0x88]=DL
    Effect->Weapon = CharacterMachine->PacketSerial;
    // DELIBERATE DEVIATION: memory protection 0x00460BE9-0x00460DF4 (UNLOCK#3, not ported)
    // The UNLOCK ends in RET (0x00460DF4) or in JNZ/JZ to 0x004645E8; 0x00460C14/0x00460C81 (zero-size
    // table) would go to 0x00463D92 - protection path, unreachable without it.
    goto L_004645E8;

    // ---- case Type 0xF3 (243), entry 0x00460E13 ----
L_00460E13:
    *(DWORD*)((BYTE*)Effect + 0x60) = 30;                  // LifeTime = 30 (field with no member in OBJECT)
    Effect->BlendMesh = -2;                                // 0x00460E1A
    Effect->Scale = 1.0f;                                  // 0x00460E21 (0x3F800000)
    // 0x00460E28 XOR EDI,EDI: EDI = 0 until the end of the case (used in MOV [EBX], [EBX+4] and as the loop counter)
    // 0x00460E2A FLD [EBP+0x18] ; FADD [0x0054D974] (130.0f) ; 0x00460E3C FSTP [EBP+0x18]
    Effect->Position[2] = Effect->Position[2] + 130.0f;
    Effect->Direction[0] = 0;                              // 0x00460E3F  MOV [EBP+0xC0],EDI
    Effect->Direction[1] = -30.0f;                         // 0x00460E45  0xC1F00000
    Effect->Direction[2] = 0;                              // 0x00460E4F  MOV [EBP+0xC8],EDI
    AngleMatrix(Effect->Angle, Matrix);                    // 0x00460E55 CALL 0x004F5340
    vIn[0] = -10.0f;                                       // 0xC1200000
    vIn[1] = -100.0f;                                      // 0xC2C80000
    vIn[2] = 15.0f;                                        // 0x41700000
    VectorRotate(vIn, Matrix, vOut);                       // 0x00460E81 CALL 0x004F5640
    // 0x00460E86..0x00460EA1: copy of Position to +0x170 (DWORD by DWORD)
    *(DWORD*)&Effect->StartPosition[0] = *(DWORD*)&Effect->Position[0];
    *(DWORD*)&Effect->StartPosition[1] = *(DWORD*)&Effect->Position[1];
    *(DWORD*)&Effect->StartPosition[2] = *(DWORD*)&Effect->Position[2];
    // 0x00460EAC / 0x00460EAE: writes to the CALLER's vector (EBX = caller's Angle, arg3)
    *(DWORD*)&pAngle[0] = 0;
    *(DWORD*)&pAngle[1] = 0;
    // 0x00460E8F FLD [vOut[0]] ; FADD [ESI] ; 0x00460EB1 FSTP [ESI]  (and the same for [1] and [2])
    Effect->StartPosition[0] = vOut[0] + Effect->StartPosition[0];
    Effect->StartPosition[1] = vOut[1] + Effect->StartPosition[1];
    Effect->StartPosition[2] = vOut[2] + Effect->StartPosition[2];
    pAngle[2] = Effect->Angle[2];                          // 0x00460ED3 EDX=[EBP+0x24] ; 0x00460ED6 [EBX+8]=EDX
    for (F3_i = 0; F3_i < 4; F3_i++)                       // 0x00460ED9..0x00460F01 (JL, signed)
    {
        // 0x00460EDC: i==1 pushes EDI (=1), otherwise 0. Position and TargetPosition = &Effect->StartPosition;
        // Angle = pAngle (caller's vector, already changed above)
        CreateJoint(BITMAP_FLARE, Effect->StartPosition, Effect->StartPosition, pAngle, 0x0B, Effect, 50.0f, -1,
                    (F3_i == 1) ? 1 : 0);                  // 0x00460EF5 CALL 0x0046BEC0 ; ADD ESP,0x24
    }
    // ---- 0x00460F03..0x00461080: LOCK#4 (CharacterMachine) ----
    // DELIBERATE DEVIATION: memory protection 0x00460F03-0x00461080 (not ported)
    // 0x00461080 JMP 0x004611F9 (Insert-full, protection); the open window of LOCK#4 starts in the
    // next slice (0x0046120x: PacketSerial). continues to L_00461085 (game code of the next slice)

    // ---- slice 0x00461085 ----
    // ---- end of LOCK#4 / UNLOCK#4 (memory protection) 0x00461085-0x0046142D ----
    // Entries coming from the previous slice (LOCK#4): 0x00461085, 0x004611DE, 0x004611F9.
// (L_00461085)
// (L_004611DE)
// (L_004611F9)
    // DELIBERATE DEVIATION: memory protection 0x00461085-0x00461208 (LOCK#4: probe/insertion/decryption of CharacterMachine; not ported)
    goto L_0046120B;

L_0046120B:
    // 0x0046120B..0x0046121B: DL = CharacterMachine->PacketSerial (+0x580); Effect+0x88 = DL (BYTE)
    Effect->Weapon = CharacterMachine->PacketSerial;
    // DELIBERATE DEVIATION: memory protection 0x00461221-0x00461447 (UNLOCK#4: probes, --entry[0x584], encryption + rand, memcpy, delete; not ported)
    // (the rand() of the encryption, 0x004613EE, are not reproduced)
    // protection error exits: 0x00463D92 / 0x004645E8 - not reached here
    return;                                             // 0x0046142D RET

    // ---- cases Type 0xD8..0xE0 (216..224) ----
L_0046144C:
    if (Type == 0xD8)                                   // 0x0046144C
    {
        Effect->BlendMesh = 1;                          // 0x00461454
    }
    else if (Type == 0xDE)                              // 0x0046145D
    {
        Effect->BlendMesh = -2;                         // 0x00461465 (0xFFFFFFFE)
    }
    else if (Type == 0xDA || Type == 0xDB || Type == 0xDC || Type == 0xE0 || Type == 0xDF)   // 0x0046146E..0x00461494
    {
        Effect->BlendMesh = 0;                          // 0x00461496 MOV [EBP+0x64],EAX (EAX = 0 from the prologue)
    }
    // Type 0xD9 and 0xDD do not store BlendMesh (keep the initial -1)

// (L_00461499)
    Effect->Velocity = 1.0f;                            // 0x004614A6 [EBP+0xCC] = EBX (0x3F800000)
    Effect->LifeTime = 30;                             // 0x004614AD LifeTime = 30 (0x1E)
    // ESI = &Effect->Angle (LEA 0x004614A2)
    AngleMatrix(Effect->Angle, Matrix);                 // 0x004614B4
    vIn[0] = -10.0f;                                    // 0x004614C8 (0xC1200000)
    vIn[1] = -60.0f;                                    // 0x004614D0 (0xC2700000)
    vIn[2] = 135.0f;                                    // 0x004614D8 (0x43070000)
    VectorRotate(vIn, Matrix, vOut);                    // 0x004614E0

    Effect->Position[0] = vOut[0] + Effect->Position[0];    // 0x004614E5..0x004614FF (FLD/FADD/FSTP float)
    Effect->Position[1] = vOut[1] + Effect->Position[1];    // 0x00461501..0x00461508
    Effect->Position[2] = vOut[2] + Effect->Position[2];    // 0x0046150B..0x00461512
    // EDI = Type ([ESP+0x94], 0x004614EF); EAX = &Effect->Position (LEA 0x004614EC)

    if (Type == 0xE0)                                   // 0x004614F9 / JNZ 0x00461515
    {
        Effect->Scale = 1.8f;                           // 0x00461517 (0x3FE66666)
        Effect->Direction[1] = -50.0f;                  // 0x0046151E [EBP+0xC4] (0xC2480000)
        *(DWORD*)((BYTE*)Effect + 0xD8) = 0xC1200000;   // 0x00461528 (-10.0f in bits)
    }
    else if (Type == 0xDF)                              // 0x00461534
    {
        Effect->Scale = 1.0f;                           // 0x0046153C (EBX = 0x3F800000)
        Effect->Direction[1] = -30.0f;                  // 0x00461543 (0xC1F00000)
        *(DWORD*)((BYTE*)Effect + 0xD8) = 0xC1200000;   // 0x00461549 (-10.0f in bits)
        Effect->LifeTime = 0x28;                       // 0x00461553 LifeTime = 40
    }
    else
    {
        Effect->Scale = 0.8f;                           // 0x0046155C (0x3F4CCCCD)
        Effect->Direction[1] = -70.0f;                  // 0x00461563 (0xC28C0000)
    }

    if (Effect->SubType == 2)                           // 0x0046156D / JNZ 0x004615AB
    {
        if (Type != 0xDF)                               // 0x00461573 / JZ 0x0046159A
        {
            // recursion: Position = &Effect->Position (EAX), Angle = &Effect->Angle (ESI)
            CreateEffect(MODEL_PIERCING, Effect->Position, Effect->Angle, Effect->Light, 0, Effect, -1, 0, 0);   // 0x00461592
        }
        *(DWORD*)((BYTE*)Effect + 0xF4) = 0;            // 0x0046159A
        Effect->Kind = 1;                               // 0x004615A4
    }
    // continues to L_004615AB

    // ---- slice 0x004615B1 ----
    // 0x004615AB..0x004615B1: Type 0xD8 (JNZ at 0x004615B1)
    // (here EDI = Type, ESI = &Effect->Angle, loaded by the previous D8..E0 block)
    if (Type != 0xD8)
    {
        goto L_0046162E;
    }
// (L_004615B3)
    if (Effect->SubType != 3)
    {
        goto L_0046162E;
    }

    // only Type 0xD8 with SubType 3 (0x004615B9)
    Effect->LifeTime = 0x28;                                                   // LifeTime
    *(DWORD*)((BYTE*)Effect + 0x170) = *(DWORD*)&Hero->Object.Position[0];      // 0x004615C5
    *(DWORD*)((BYTE*)Effect + 0x174) = *(DWORD*)&Hero->Object.Position[1];      // 0x004615CB
    *(DWORD*)((BYTE*)Effect + 0x178) = *(DWORD*)&Hero->Object.Position[2];      // 0x004615D1

    D8_Rand = rand() % 30;                                                      // 0x004615E0
    // FILD of slot k=0x9C, FADD 30.0f (0x0054D834), FCHS, FSTP float
    Effect->Direction[1] = -((float)D8_Rand + 30.0f);                           // 0x00461603 (+0xC4)

    D8_Rand = rand() % 20;                                                      // 0x00461609
    // FADD 45.0f (0x0054D82C), FCHS, FSTP [ESI] with ESI = &Effect->Angle
    Effect->Angle[0] = -((float)D8_Rand + 45.0f);                               // 0x0046162C

L_0046162E:
    // DELIBERATE DEVIATION: memory protection 0x0046162E-0x00461936 (LOCK#5 of CharacterMachine, not ported)
// (L_00461937)
    // window open: the only game effect is the copy of PacketSerial
    Effect->Weapon = CharacterMachine->PacketSerial;                         // 0x00461943/0x0046194F
    // DELIBERATE DEVIATION: memory protection 0x00461955-0x00461B58 (UNLOCK#5, not ported)
    // (external labels L_00461AA3 / L_00461AB5 are part of UNLOCK#5, not ported)
    return;                                                                     // 0x00461B59 RET

    // ---- slice 0x00461B5A ----
// (L_00461B5A)
    // 0x00461B5A..0x00461B73: rest of UNLOCK#5 from the previous slice (memory protection).
    // DELIBERATE DEVIATION: memory protection 0x00461B5A-0x00461B73 (not ported)
    // (the original jumps to L_00461AB5; nothing to do here, no ported path reaches this label)

L_00461B78:
    // case Type 0xD1 (209)
    Effect->LifeTime = 10;                                 // LifeTime = 10
    Effect->Position[2] = Effect->Position[2] + 130.0f;     // FADD float [0x0054D974] = 130.0f
    AngleMatrix(Effect->Angle, Matrix);
    vIn[0] = 0.0f;
    vIn[1] = -60.0f;                                        // 0xC2700000
    vIn[2] = 0.0f;
    VectorRotate(vIn, Matrix, Effect->Direction);           // ADD EBP,0xC0: output = &Effect->Direction
    return;

L_00461BD2:
    // case Type 0xCD (205)
    if (*(int*)((BYTE*)Effect + 0x04) == 0)                 // Effect->SubType == EAX(0)
    {
        Effect->LifeTime = 1;                              // LifeTime = 1
        goto L_00461C1F;
    }
    Effect->LifeTime = 30;                                 // LifeTime = 30
    Effect->Position[2] = Effect->Position[2] + 150.0f;     // FADD float [0x0054D970] = 150.0f
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = -80.0f;                          // 0xC2A00000
    Effect->Direction[2] = 0.0f;
    Effect->Light[0] = 1.0f;                                // 0x3F800000
    Effect->Light[1] = 0.0f;
    Effect->Light[2] = 0.0f;

L_00461C1F:
    Effect->BlendMesh = 0;
    *(DWORD*)&Effect->BlendMeshLight = *(DWORD*)&Effect->Light[0];   // MOV ECX,[EBP+0xE8] ; MOV [EBP+0x68],ECX (bit copy)
    Effect->Scale = 1.3f;                                   // 0x3FA66666
    Effect->RenderType = 0x80;
    return;

L_00461C3E:
    // case Type 0xCA (202)
    Effect->LifeTime = 20;                                 // LifeTime = 20
    Effect->BlendMesh = 0;
    return;

L_00461C50:
    // case Type 0xEE (238)
    Effect->LifeTime = 5;                                  // LifeTime = 5 (0x00461C61, stored inside LOCK#6)
    // DELIBERATE DEVIATION: memory protection 0x00461C50-0x00461F2A (not ported)
    CharacterMachine->PacketSerial = (BYTE)(CharacterMachine->PacketSerial + 1);   // 0x00461F3D..0x00461F4C: INC byte [CM+0x580]
    // DELIBERATE DEVIATION: memory protection 0x00461F52-0x0046212C (not ported)
    return;

    // end of the slice (0x0046212C RET); the next one starts at L_0046212D

    // ---- slice 0x0046212D ----
// ---- 0x0046212D: tail of the inline FindIndex of case 0xEE (memory protection; entry coming from 0x0046204E)
// (label L_0046212D omitted: only the protection block reaches it)
    // DELIBERATE DEVIATION: memory protection 0x0046212D-0x0046213F (not ported)
    // the original: if (EDX == -1) goto L_00462078; EDX = table[EDX]; goto L_0046207A;  (both in the previous slice, protection only)

// ---- 0x00462144: case 0xEF (T2 index 27): LifeTime = 0x19; Weapon = PacketSerial (only reads, does not increment)
L_00462144:
    Effect->LifeTime = 0x19;
    // DELIBERATE DEVIATION: memory protection 0x00462144-0x0046242D (not ported: inline ProtHash584_Decrypt - hash/new 0x584/0x585/"Hash table full")
    Effect->Weapon = CharacterMachine->PacketSerial;                 // 0x0046243C..0x00462448 (BYTE)
    // DELIBERATE DEVIATION: memory protection 0x0046244E-0x0046254F (not ported: inline ProtHash584_Encrypt + FindIndex/Encrypt)
    return;                                                             // 0x0046254F..0x00462556

// ---- 0x00462557: case 0xF4 (T2 index 32)
L_00462557:
    Effect->HeadAngle[0] = Effect->Angle[0];                            // 0x00462557
    Effect->HeadAngle[1] = Effect->Angle[1];                            // 0x0046255D
    Effect->HeadAngle[2] = Effect->Angle[2];                            // 0x00462563
    Effect->StartPosition[0] = Effect->Position[0];                        // 0x00462569
    Effect->StartPosition[1] = Effect->Position[1];                        // 0x00462572
    Effect->StartPosition[2] = Effect->Position[2];                        // 0x0046257B
    Effect->LifeTime = 0x14;                                           // 0x00462584
    Effect->SubType = rand() % 100;                                     // 0x0046258B (IDIV: signed remainder)
    Effect->Angle[2] = Effect->Angle[2] + 330.0f;                       // 0x004625A1 (FSTP float: goes through memory)
    Effect->HeadAngle[0] = Effect->HeadAngle[0] + 80.0f;                // 0x004625AE
    Effect->HeadAngle[2] = Effect->HeadAngle[2] + 180.0f;               // 0x004625BA
    Effect->Gravity = 50.0f;                                          // 0x004625C6 (0x42480000)
    goto L_0046266A;                                                    // 0x004625D0

// ---- 0x004625D5: case 0xF5 (T2 index 33): Scale = PKKey * 0.01f
L_004625D5:
    Effect->LifeTime = 0x23;                                           // 0x004625E4
    // FILD dword (MOVSX of PKKey, word) * float 0.01f (0x0054D594): the product stays in extended precision and rounds only at the FSTP
    Effect->Scale = (float)((double)(int)PKKey * (double)0.01f);        // 0x004625EB..0x004625FA
    Effect->BlendMesh = 0;                                              // 0x004625FD (EAX = 0)
    return;                                                             // 0x00462600..0x00462605

// ---- 0x00462606: case 0xCB (T2 index 13 / T1 entry 34)
L_00462606:
    Effect->BlendMesh = 0;                                              // 0x00462606 (EAX = 0)
    Effect->LifeTime = 0x14;                                           // 0x00462609
    Effect->Direction[0] = 0;                                           // 0x00462610 (zero dword)
    Effect->Direction[1] = -60.0f;                                      // 0x00462616 (0xC2700000)
    Effect->Direction[2] = 0;                                           // 0x00462621
    return;                                                             // 0x00462627..0x0046262D

// ---- 0x0046262E: case 0xCC (T2 index 14 / T1 entry 35)
L_0046262E:
    Effect->LifeTime = 0x3B;                                           // 0x00462630
    Effect->BlendMesh = 0;                                              // 0x00462637
    Effect->Direction[0] = 0;                                           // 0x0046263A
    Effect->Direction[1] = -10.0f;                                      // 0x00462640 (0xC1200000)
    Effect->Direction[2] = 0;                                           // 0x0046264A
    Effect->Position[2] = (float)RequestTerrainHeight(Effect->Position[0], Effect->Position[1]);   // 0x00462650..0x00462666 (return in ST0, FSTP float)
    // continues to L_0046266A (0x0046265D loads CharacterMachine; PUSH = Lock argument, protection)

// ---- 0x0046266A: common end of cases 0xF4 and 0xCC
L_0046266A:
    // DELIBERATE DEVIATION: memory protection 0x0046266A-0x0046266F and 0x00462694 (ProtHash584_Lock / Unlock; not ported)
    Effect->Weapon = CharacterMachine->PacketSerial;                 // 0x00462674..0x00462681 (BYTE)
    CharacterMachine->PacketSerial = CharacterMachine->PacketSerial + 1;   // 0x00462687 INC AL; 0x00462689 (BYTE: wraps at 256)
    return;                                                             // 0x00462699..0x004626A0
    // next slice: L_004626A1

    // ---- slice 0x004626A1 ----
    // ---- L_004626A1: Type 0x1F / 0x12 / 0xA7..0xC8 etc. (dispatch 0x0045F925 and 0x0045FA01) ----
L_004626A1:
    Effect->LifeTime = 0x2D;
    Effect->BlendMesh = 0;                  // EAX = 0
    if (Effect->Owner != (OBJECT*)Hero)
        goto L_004645E8;
    // DELIBERATE DEVIATION: memory protection 0x004626BE-0x004626F3 (not ported); the game effect
    // inside the window is the PacketSerial below.
    Effect->Weapon = CharacterMachine->PacketSerial;
    CharacterMachine->PacketSerial++;
    // 0x004626F3: arguments 4 and 5 carry garbage in the high bits (EDX = Target with DL = serial; ECX = what
    // the protection's Unlock left - MOV ECX,0x055C4C20 at 0x004626E9, and the callee may dirty it -
    // with CX = PKKey). The port passes only the bits that 0x0045E8C0 reads (byte / word).
    F1F_Serial = Effect->Weapon;
    F1F_Arg4 = ((DWORD)Effect->Owner & 0xFFFFFF00) | F1F_Serial;
    F1F_Arg5 = ((DWORD)CharacterMachine & 0xFFFF0000) | (WORD)Effect->PKKey;
    AttackCharacterRange((DWORD)Effect->Unknown85, Effect->Position, 300.0f, (BYTE)F1F_Arg4, (short)F1F_Arg5);
    return;

    // ---- L_00462724: Type 0x20 / 0x13 ----
L_00462724:
    Effect->LifeTime = 0x28;
    Effect->BlendMesh = 0;
    if (SubType != 1)
        goto L_004645E8;
    Effect->RenderType = 0x80;
    return;

    // ---- L_00462748: Type 0x1C / 0x0E / 0xE4 ----
L_00462748:
    Effect->LifeTime = 0xA;
    Effect->BlendMesh = 0;
    return;

    // ---- L_0046275A: Type 0x18 / 0x08 / 0x77 / 0xCA ----
L_0046275A:
    if (Effect->SubType == 0)
        goto L_004628C5;
    if (Effect->SubType <= 0)
        goto L_004645E8;
    if (Effect->SubType > 2)
        goto L_004645E8;
    F18_pAngle = Effect->Angle;             // ESI (overwrites the caller's Position)
    Effect->LifeTime = 0x14;
    Effect->Scale = 0.8f;
    F18_pAngle[0] = -20.0f;                 // Effect->Angle[0]
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 0.5f;
    Effect->Gravity = 5.0f;
    Effect->HeadAngle[0] = 0.0f;            // +0x28
    Effect->HeadAngle[1] = 0.0f;            // +0x2C
    Effect->HeadAngle[2] = (float)(rand() % 360);   // +0x30
    F18_pLight = Effect->Light;             // EBX
    F18_Count = 3;
L_004627D0:
    vB[0] = (float)(rand() % 64 - 0x20) + Effect->Position[0];
    vB[1] = (float)(rand() % 64 - 0x20) + Effect->Position[1];
    vB[2] = (float)(rand() % 128 + 0x20) + Effect->Position[2];
    CreateParticle(BITMAP_SMOKE, vB, F18_pAngle, F18_pLight, 0, 1.0f, NULL);
    F18_Count--;
    if (F18_Count != 0)
        goto L_004627D0;
    // 0x0046286F: the original writes to the CALLER's Light vector (slot arg4 = [ESP+0x8C]).
    Light[0] = 0.4f;
    Light[1] = 0.3f;
    Light[2] = 0.2f;
    AddTerrainLight(Effect->Position[0], Effect->Position[1], Light, 2, PrimaryTerrainLight);
L_004628A2:                                 // 0x004628A2 (also the target of case 0x490)
    Effect->StartPosition[0] = Effect->Position[0];
    Effect->StartPosition[1] = Effect->Position[1];
    Effect->StartPosition[2] = Effect->Position[2];
    return;

    // ---- L_004628C5: SubType 0 of the previous case ----
L_004628C5:
    Effect->LifeTime = 0x32;
    Effect->Scale = 0.8f;
    Effect->Velocity = 1.0f;                // +0xCC
    Effect->Angle[0] = 0.0f;                // EAX = 0
    Effect->BlendMesh = 0;
    return;

    // ---- L_004628EB: Type 0x28 / 0x1E ----
L_004628EB:
    AngleMatrix(Effect->Angle, Matrix);
    vIn[0] = 0.0f;
    vIn[1] = -40.0f;
    vIn[2] = 150.0f;
    VectorRotate(vIn, Matrix, vOut);
    Effect->Position[0] = vOut[0] + Effect->Position[0];
    Effect->Position[1] = vOut[1] + Effect->Position[1];
    Effect->Position[2] = vOut[2] + Effect->Position[2];
    Effect->Direction[1] = -40.0f;          // +0xC4
    Effect->Direction[2] = 10.0f;           // +0xC8
    Effect->LifeTime = 0x14;
    Effect->Scale = 1.2f;
    return;

    // ---- L_00462970: Type 0x19 / 0x09 / 0x4C / 0x78 / 0xDA / 0xDB ----
L_00462970:
    Effect->BlendMesh = 1;
    if (Effect->SubType != 0)
        goto L_00462A18;
    Effect->LifeTime = 0x28;
    Effect->Scale = (float)((double)(rand() % 8 + 10) * (double)0.1f);    // FILD / FMUL / FSTP: rounds only at the FSTP
    // the value stays on the x87 stack between the two FADD: intermediate in double
    F19_Acc = (double)(rand() % 32) + Effect->Position[0];
    Effect->Position[0] = (float)(F19_Acc + 130.0f);
    Effect->Position[2] = Effect->Position[2] + 400.0f;
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = 0.0f;
    Effect->Direction[2] = -50.0f;
    Effect->Angle[0] = 0.0f;
    Effect->Angle[1] = 20.0f;
    Effect->Angle[2] = 0.0f;
    return;

L_00462A18:
    if (Effect->SubType != 2)
        goto L_00462A6F;
    Effect->LifeTime = 0x28;
    Effect->Scale = (float)((double)(rand() % 8 + 10) * (double)0.1f);    // FILD / FMUL / FSTP: rounds only at the FSTP
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = 0.0f;
    Effect->Direction[2] = -50.0f;
    return;

L_00462A6F:
    if (Effect->SubType != 3)
        goto L_00462AA0;
    Effect->LifeTime = 0x50;
    Effect->Scale = 0.3f;
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = -12.0f;
    Effect->Direction[2] = 0.0f;
    return;

L_00462AA0:
    if (Effect->SubType != 4)
        goto L_00462B7D;
    Effect->LifeTime = 0x28;
    Effect->Scale = (float)((double)(rand() % 10 + 15) * (double)0.1f);    // FILD / FMUL / FSTP: rounds only at the FSTP
    F19_Acc = (double)(rand() % 32) + Effect->Position[0];
    Effect->Position[0] = (float)(F19_Acc + 130.0f);
    Effect->Position[2] = Effect->Position[2] + 400.0f;
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = -((float)(rand() % 20) + 10.0f);
    Effect->Direction[2] = -((float)(rand() % 10) + 20.0f);
    Effect->Angle[0] = 0.0f;
    Effect->Angle[1] = 20.0f;
    Effect->Angle[2] = 0.0f;
    return;

L_00462B7D:
    if (Effect->SubType != 5)
        goto L_00462BB1;
    Effect->LifeTime = 0x28;
    Effect->Gravity = 5.0f;
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = -30.0f;
    Effect->Direction[2] = 0.0f;
    return;

L_00462BB1:
    Effect->LifeTime = 0x3C;
    Effect->Scale = (float)((double)(rand() % 4 + 8) * (double)0.1f);    // FILD / FMUL / FSTP: rounds only at the FSTP
    Effect->Position[2] = Effect->Position[2] + 120.0f;
    Effect->Direction[0] = 0.0f;
    Effect->Direction[1] = -50.0f;
    Effect->Direction[2] = 0.0f;
    return;
    // end of the slice: the next one starts at L_00462C0F (reached only by a jump from the dispatch)

    // ---- slice 0x00462C0F ----
L_00462C0F:
    // Type 0xD2 (0x00462C0F): Position[2] += 50.0f; continues to 0xD3 (no RET)
    Effect->Position[2] = Effect->Position[2] + 50.0f;
    // continues to L_00462C1B

L_00462C1B:
    // Type 0xD3 (0x00462C1B): Position[2] += 100.0f; continues to 0x00462C27
    Effect->Position[2] = Effect->Position[2] + 100.0f;
    // continues to L_00462C27

L_00462C27:
    // Type 0xE2/E3 (0x00462C27): only the SubType == 5 branch; otherwise goes to L_00462CEA
    if (Effect->SubType != 5)
    {
        goto L_00462CEA;
    }
    Effect->LifeTime = 0x3C;
    D2_IntTmp = rand() % 4 + 8;
    // FILD * 0.1f: rounds only at the FSTP (53-bit x87)
    Effect->Scale = (float)((double)D2_IntTmp * 0.1f);
    Effect->StartPosition[0] = Effect->Position[0];
    Effect->StartPosition[1] = Effect->Position[1];
    Effect->StartPosition[2] = Effect->Position[2];
    Effect->Position[0] = Effect->Owner->Position[0];
    Effect->Position[1] = Effect->Owner->Position[1];
    Effect->Position[2] = Effect->Owner->Position[2];
    return;

L_00462CAA:
    // Type 0xC5/C6/D5/D6 (0x00462CAA): SubType == 5 branch; otherwise goes to L_00462CEA
    if (Effect->SubType != 5)
    {
        goto L_00462CEA;
    }
    Effect->LifeTime = 0x3C;
    D2_IntTmp = rand() % 4 + 8;
    Effect->Scale = (float)((double)D2_IntTmp * 0.1f);
    return;

L_00462CEA:
    // Type 0xC7/E7/E8 (0x00462CEA); the test is on o->Type (WORD), not on the argument
    if ((WORD)Effect->Type == 0xE2 || (WORD)Effect->Type == 0xE3)
    {
        D2_IntTmp = rand() % 128 - 0x40;
        vIn[0] = (float)D2_IntTmp;
        D2_IntTmp = rand() % 128 - 0x40;
        vIn[1] = (float)D2_IntTmp;
        D2_IntTmp = rand() % 180;
        vIn[2] = (float)D2_IntTmp;
        // the original re-reads the Type from the stack slot (ECX = Type, 0x00462D57)
        Effect->Position[0] = vIn[0] + Effect->Position[0];
        Effect->Position[1] = vIn[1] + Effect->Position[1];
        Effect->Position[2] = vIn[2] + Effect->Position[2];
    }

// (L_00462D8E)
    if (Type != 0xC7)
    {
        goto L_00462DF0;
    }
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 0.3f;
    vIn[0] = 0.0f;
    D2_IntTmp = rand() % 256 + 0x40;
    vIn[2] = 0.0f;
    vIn[1] = (float)((double)D2_IntTmp * 0.1f);
    Effect->Position[2] = Effect->Position[2] + 50.0f;
    goto L_00462E40;

L_00462DF0:
    vIn[0] = 0.0f;
    if (Effect->SubType == 1)
    {
        vIn[1] = 0.0f;
        goto L_00462E38;
    }
    D2_IntTmp = rand() % 256 + 0x40;
    vIn[1] = (float)((double)D2_IntTmp * 0.1f);

L_00462E38:
    vIn[2] = 0.0f;

L_00462E40:
    Effect->LifeTime = rand() % 16 + 0x20;
    D2_IntTmp = rand() % 4 + 8;
    Effect->Scale = (float)((double)D2_IntTmp * 0.1f);
    D2_IntTmp = rand() % 360;
    Effect->Angle[2] = (float)D2_IntTmp;
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, Effect->Direction);
    D2_IntTmp = rand() % 16 + 8;
    Effect->Gravity = (float)D2_IntTmp;      // FSTP [EBP+0xD8] (0x00462EEB)
    return;

L_00462EF7:
    // Type 0xD7 (0x00462EF7)
    Effect->LifeTime = rand() % 16 + 0x18;
    D2_IntTmp = rand() % 8 + 6;
    Effect->Scale = (float)((double)D2_IntTmp * 0.1f);
    D2_IntTmp = rand() % 4;
    Effect->Gravity = -(float)D2_IntTmp;     // FCHS / FSTP [EBP+0xD8] (0x00462F58)
    D2_IntTmp = rand() % 64 - 0x20;
    vIn[0] = (float)D2_IntTmp;
    D2_IntTmp = rand() % 32 + 0x32;
    vIn[1] = -(float)D2_IntTmp;
    D2_IntTmp = rand() % 128 + 0xC8;
    vIn[2] = (float)D2_IntTmp;
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, vOut);
    Effect->Position[0] = vOut[0] + Effect->Position[0];
    Effect->Position[1] = vOut[1] + Effect->Position[1];
    Effect->Position[2] = vOut[2] + Effect->Position[2];
    return;

L_00463021:
    // Type 0xC2 (0x00463021); EAX = 0 on entry (FRAME): SubType == 0
    Effect->LifeTime = 0x32;
    Effect->Scale = 0.7f;
    if (SubType != 0)
    {
        Effect->BlendMesh = -4;
        Effect->Angle[0] = 0.0f;
        Effect->Angle[1] = 0.0f;
        Effect->Angle[2] = 45.0f;
        return;
    }
    Effect->BlendMesh = -3;
    Effect->Angle[0] = 0.0f;
    Effect->Angle[1] = 0.0f;
    Effect->Angle[2] = 45.0f;
    return;

L_00463072:
    // Type 0xC0 (0x00463072)
    Effect->BlendMesh = 1;
    Effect->LifeTime = 0x28;
    Effect->Scale = 1.0f;
    return;

L_0046308F:
    // Type 0xB6 (0x0046308F); EAX = 0
    Effect->LifeTime = 2;
    Effect->BlendMesh = 0;
    Effect->Scale = 10.0f;
    Effect->Position[1] = Effect->Position[1] + 200.0f;
    Effect->Position[2] = Effect->Position[2] - 190.0f;
    Effect->LightEnable = 0;
    return;

L_004630C7:
    // Type 0xB9 (0x004630C7)
    Effect->LifeTime = 1;
    Effect->Alpha = 0.5f;
    Effect->Scale = 1.5f;
    return;

L_004630E7:
    // Type 0xF6 (0x004630E7): PKKey (short, signed) becomes an integer and stays in ST0 (FILD) until L_004633EA
    D2_IntTmp = (int)PKKey;
    Effect->LifeTime = 0x14;
    st0 = (double)D2_IntTmp;
    goto L_004633EA;

L_00463109:
    // Type 0x10C (table T1, 0x00463109); EAX = 0
    Effect->LifeTime = 1;
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 1.0f;
    Effect->Scale = 5.0f;
    return;

    // ---- slice 0x00463129 ----
L_00463129:
    // Type 0x103
    Effect->LifeTime = 0x14;
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 1.0f;
    return;

L_00463142:
    // Type 0x10A. FSIN/FCOS are x87 instructions: the product stays on the stack until the FSTP (no rounding in between).
    Effect->LifeTime = 0x14;
    Effect->Scale = 1.5f;
    Effect->Direction[0] = (float)(sin((double)Effect->Angle[2] * 0.017453292f) * 5.0f);
    Effect->Direction[1] = (float)(cos((double)Effect->Angle[2] * 0.017453292f) * -5.0f);
    return;

L_00463186:
    // Type 0xFD
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 1.5f;
    Effect->Scale = 0.5f;
    Effect->LifeTime = 0xF;
    Effect->Position[2] = Effect->Position[2] - 15.0f;
    Fd_Eax = 0x3F800000;                // EAX = 1.0f (bits) read at L_004642c8 (slice 0x00464211)
    goto L_004642c8;

L_004631B4:
    // Type 0xFE
    Effect->BlendMesh = -2;
    Effect->LifeTime = 6;
    Effect->Scale = 1.0f;
    Effect->Gravity = 80.0f;
    Effect->Light[0] = 0.5f;
    Effect->Light[1] = 0.5f;
    Effect->Light[2] = 0.5f;
    Effect->Angle[0] = 0;
    Effect->Angle[1] = 0;
    Effect->Angle[2] = 45.0f;
    return;

L_004631FF:
    // Type 0xFF (SubType = original argument, slot [ESP+0x90])
    Effect->LifeTime = 0x64;
    Effect->BlendMesh = 0;
    Effect->BlendMeshLight = 1.0f;
    Effect->Gravity = 0;
    if (SubType == 0)
    {
        Effect->Scale = 12.0f;
        Effect->StartPosition[0] = Effect->Owner->Position[0];
        Effect->StartPosition[1] = Effect->Owner->Position[1];
        Effect->StartPosition[2] = Effect->Owner->Position[2];
    }
    else if (SubType == 1)
    {
        Effect->HiddenMesh = 0;
        Effect->Scale = 24.0f;
    }
    // L_00463264: 4 CreateJoint (ESI = &Position, EDI = &Angle); Scale re-read from Effect->Scale on each call
    CreateJoint(BITMAP_FLARE + 1, Effect->Position, Effect->Position, Effect->Angle, 0, Effect, Effect->Scale, 0x1E, SubType);
    CreateJoint(BITMAP_FLARE + 1, Effect->Position, Effect->Position, Effect->Angle, 1, Effect, Effect->Scale, 0x1E, SubType);
    CreateJoint(BITMAP_FLARE + 1, Effect->Position, Effect->Position, Effect->Angle, 2, Effect, Effect->Scale, 0x1E, SubType);
    CreateJoint(BITMAP_FLARE + 1, Effect->Position, Effect->Position, Effect->Angle, 3, Effect, Effect->Scale, 0x1E, SubType);
    PlayBuffer(SOUND_FLASH, 0, 0);
    Effect->Scale = 1.0f;
    return;

L_004632F0:
    // Type 0xF7
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x23;
    Effect->Scale = (float)((double)Pk_Int * 0.01f);
    return;

L_0046331E:
    // Type 0xF8
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x23;
    Effect->Scale = (float)((double)Pk_Int * 0.01f);
    Effect->BlendMesh = 0;
    return;

L_0046334F:
    // Type 0xF9: FILD and jump to the middle of 0xFC with ST0 pending
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x28;
    st0 = (double)Pk_Int;
    goto L_004633EA;

L_0046336E:
    // Type 0xFA
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x23;
    Effect->Scale = (float)((double)Pk_Int * 0.01f);
    return;

L_0046339C:
    // Type 0xFB
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x28;
    Effect->Scale = (float)((double)Pk_Int * 0.01f);
    Effect->BlendMesh = 0;
    return;

L_004633CD:
    // Type 0xFC
    Pk_Int = (int)(short)PKKey;
    Effect->LifeTime = 0x28;
    st0 = (double)Pk_Int;
    // continues to L_004633EA

L_004633EA:
    // target of 0xF9 and of 0xF6 (previous slice): ST0 = pending integer (double)
    Effect->Scale = (float)(st0 * 0.01f);
    Effect->BlendMesh = 0;
    if (SubType != 1)
    {
        goto L_004645E8;
    }
    Effect->RenderType = 0x80;
    return;

L_00463412:
    // Type 0x109
    Effect->LifeTime = 0x3C;
    return;

L_00463421:
    // Types 0x106 and 0x107
    vIn[0] = 0;
    vIn[1] = (float)((double)((rand() % 128) + 0x40) * 0.1f);
    vIn[2] = 0;
    Effect->Position[2] = Effect->Position[2] + 50.0f;
    Effect->LifeTime = (rand() % 16) + 0x20;
    Effect->Scale = (float)((double)((rand() % 4) + 8) * 0.1f);
    Effect->Angle[2] = (float)(rand() % 360);
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, Effect->Direction);
    Effect->Gravity = (float)((rand() % 5) + 2);
    if (Effect->Type == 0x106 && Effect->SubType == 0)
    {
        Effect->SubType = 1;
        Effect->Gravity = (float)((double)(rand() % 5) + (double)Effect->Gravity);   // FADD in ST, rounds at the FSTP
    }
    Effect->Angle[0] = (float)(rand() % 360);
    Effect->Angle[1] = (float)(rand() % 360);
    Effect->Angle[2] = (float)(rand() % 360);
    return;

L_004635B2:
    // Types 0x104 and 0x105 (vIn[1] adds 0x20, unlike 0x106/0x107 which adds 0x40)
    vIn[0] = 0;
    vIn[1] = (float)((double)((rand() % 128) + 0x20) * 0.1f);
    vIn[2] = 0;
    Effect->Position[2] = Effect->Position[2] + 50.0f;
    Effect->LifeTime = (rand() % 16) + 0x20;
    Effect->Scale = (float)((double)((rand() % 4) + 8) * 0.1f);
    Effect->Angle[2] = (float)(rand() % 360);
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, Effect->Direction);
    Effect->Gravity = (float)((rand() % 5) + 2);
    if (Effect->Type == 0x105 && Effect->SubType == 0)
    {
        Effect->SubType = 1;
        Effect->Gravity = (float)((double)(rand() % 5) + (double)Effect->Gravity);
    }
    Effect->Angle[0] = (float)(rand() % 360);
    Effect->Angle[1] = (float)(rand() % 360);
    Effect->Angle[2] = (float)(rand() % 360);
    return;

    // ---- slice 0x00463743 ----
L_00463743:
    // comparison tree over Type (entry: Type > 0x1F0 from the main dispatch)
    if (Type > 0x4B0)
        goto L_00463F39;
    if (Type == 0x4B0)
        goto L_004639D7;
    if (Type > 0x498)
        goto L_004638F1;
    if (Type == 0x498)
        goto L_004638E2;
    if (Type > 0x47E)
        goto L_004638A1;
    if (Type == 0x47E)
        goto L_004637ED;
    if (Type == 0x1F1)
        goto L_004637D5;
    if (Type != 0x238)
        goto L_004645E8;

    // 0x00463786: Type 0x238
    Effect->LifeTime = 0x1E;
    Effect->BlendMesh = -2;
    Effect->Scale = 1.0f;
    Effect->Position[2] = Effect->Position[2] + 280.0f;
    Effect->Angle[0] = Effect->Angle[0] + 20.0f;
    Effect->Direction[0] = 0;
    Effect->Direction[1] = -80.0f;
    Effect->Direction[2] = -10.0f;
    return;

L_004637D5:
    // Type 0x1F1
    Effect->Angle[2] = 0;
    Effect->Angle[1] = 0;
    Effect->Angle[0] = 0;
    Effect->LifeTime = 5;
    return;

L_004637ED:
    // Type 0x47E
    if (Effect->SubType != 0)
        goto L_00463889;
    Effect->Light[0] = 0.3f;
    Effect->Light[1] = 0.3f;
    Effect->Light[2] = 0.3f;
    F47E_Rand = (rand() % 5) + 9;
    // The original leaves (double)F47E_Rand * 0.5f on the x87 stack (FMUL float [0x0054D504]) until the
    // final FSTP ST0: double, each FSTP of Direction rounds only at the end.
    F47E_Fator = (double)F47E_Rand * 0.5f;
    F47E_Cos = cos(1.2217304706573486);     // 0x0054D958
    Effect->Direction[0] = (float)(sin(0.5235987901687622) * F47E_Cos * F47E_Fator);    // 0x0054D950
    Effect->Direction[1] = (float)(cos(0.5235987901687622) * F47E_Cos * F47E_Fator);
    Effect->Direction[2] = (float)(sin(1.2217304706573486) * F47E_Fator);
    Effect->Scale = 3.0f;
    Effect->LifeTime = 0x190;
    return;

L_00463889:
    if (Effect->SubType != 1)
        goto L_004645E8;
L_00463892:
    // Type 0x47E (SubType 1) and Type 0x4AB
    Effect->LifeTime = 0x3E8;
    return;

L_004638A1:
    // Type 0x490 (the only Type in 0x47F..0x498 that passes)
    if (Type != 0x490)
        goto L_004645E8;
    // reads the Angle ARGUMENT (EBX = caller's vector), not the effect's Angle
    Effect->HeadAngle[2] = pAngle[2] + 45.0f;
    Effect->LifeTime = 0x1E;
    Effect->Light[0] = 0.8f;
    Effect->Light[1] = 0.8f;
    Effect->Light[2] = 0.8f;
    Effect->HeadAngle[0] = 0;
    Effect->HeadAngle[1] = 0;
    goto L_004628A2;

L_004638E2:
    // Type 0x498 (and 0x1F0, dispatched here)
    Effect->LifeTime = 0x0A;
    return;

L_004638F1:
    // Type 0x499..0x4AF: switch 0x00463908 (Type - 0x49C, limit 0x10, bytes 0x0046473C,
    // jumps 0x00464728): 0x49C -> 0x0046390F; 0x4A7 -> 0x00463951; 0x4AB -> 0x00463892;
    // 0x4AC -> 0x00463967; others -> 0x004645E8
    switch (Type)
    {
    case 0x49C:
        goto L_0046390F;
    case 0x4A7:
        goto L_00463951;
    case 0x4AB:
        goto L_00463892;
    case 0x4AC:
        goto L_00463967;
    default:
        goto L_004645E8;
    }

L_0046390F:
    // Type 0x49C
    Effect->LifeTime = 0x14;
    Effect->Direction[0] = 0;
    Effect->Direction[1] = -60.0f;
    Effect->Direction[2] = 0;
    Effect->Position[2] = Effect->Position[2] + 100.0f;
    if (Effect->SubType != 1)
        goto L_004645E8;
    Effect->Scale = 1.5f;
    return;

L_00463951:
    // Type 0x4A7
    Effect->LifeTime = 0x0A;
    Effect->Scale = 1.5f;
    return;

L_00463967:
    // Type 0x4AC
    Effect->LifeTime = 0x0A;
    AngleMatrix(Effect->Angle, Matrix);
    vIn[0] = 0;
    vIn[1] = -60.0f;
    vIn[2] = 0;
    VectorRotate(vIn, Matrix, vOut);
    Effect->Position[0] = vOut[0] + Effect->Position[0];
    Effect->Position[1] = vOut[1] + Effect->Position[1];
    // two FADD before the FSTP (0x004639C5, 0x004639C8): intermediate sum in extended precision
    st0 = (double)vOut[2] + Effect->Position[2];
    st0 = st0 + 130.0f;                                         // 0x0054D974
    Effect->Position[2] = (float)st0;
    return;

L_004639D7:
    // Type 0x4B0
    Effect->LifeTime = 0x28;
    // DELIBERATE DEVIATION: memory protection 0x004639D7-0x00463CA1 (not ported):
    // inline ProtHash584_Decrypt(CharacterMachine) (hash, search/insertion, new 0x585/0x584,
    // decrypt). Entries from outside the block (0x00463C13/0x00463C15) and exits
    // (0x00463CA3/0x00463CBA/0x00463CD5) belong only to that block.
    goto L_00463CE7;    // slice 0x00463CA3: Effect+0x88 = CharacterMachine->PacketSerial

    // ---- slice 0x00463CA3 ----
    // ---- 0x00463CA3..0x00463F38: tail of the memory protection (ProtHash584) ----
// (label L_00463CA3 omitted: only the protection block reaches it)
    // DELIBERATE DEVIATION: memory protection 0x00463CA3-0x00463CB5 (not ported).
    // Original: if the index == -1 goes to 0x00463C13, otherwise ESI = hash value; continues to 0x00463C15 (previous slice).
// (L_00463CBA)
    // DELIBERATE DEVIATION: memory protection 0x00463CBA-0x00463CD3 (not ported; writes key/value to the hash table).
    goto L_00463CE7;
// (L_00463CD5)
    // DELIBERATE DEVIATION: memory protection 0x00463CD5-0x00463CE4 (not ported; "Hash table full!!! - Insert").
    // continues to L_00463CE7
L_00463CE7:
    // 0x00463CE7: the only game effect of the protection window. MOV DL,[EAX+0x580]; MOV [EBP+0x88],DL
    Effect->Weapon = CharacterMachine->PacketSerial;
    // DELIBERATE DEVIATION: memory protection 0x00463D05-0x00463F34 (not ported): ProtHash584 (Hash/GetIndex/Encrypt
    // inline, new/delete 0x584, filler rand). All its paths end in the epilogue (0x004645E8 or RET).
    goto L_004645E8;
// (L_00463D92)
    // DELIBERATE DEVIATION: memory protection 0x00463D92 ("Hash table full!!! - GetIndex" via CErrorReport): the
    // original logs and does RET directly (POP/ADD ESP/RET at 0x00463DA4); here only the RET.
    return;
// (L_00463F1B)
    // DELIBERATE DEVIATION: memory protection 0x00463F1B-0x00463F34 (not ported); internal target of 0x00463E2C.
    goto L_004645E8;

    // ---- 0x00463F39: dispatch of Type > 0x4B0 (ECX = Type) ----
L_00463F39:
    F13_TypeOff = Type - 0x4BA;                         // LEA EDI,[ECX-0x4BA]
    if ((unsigned int)F13_TypeOff > 0xDB)               // CMP EDI,0xDB; JA
        goto L_004645E8;
    // MOV DL,[EDI+0x00464778]; JMP [EDX*4+0x00464750] (only the entries up to 0xDB are valid)
    switch (F13_TypeOff)
    {
    case 0x00: case 0x01: case 0x02:                    // Type 0x4BA, 0x4BB, 0x4BC
        goto L_00463F9C;
    case 0x25:                                          // Type 0x4DF
        goto L_00464234;
    case 0x26:                                          // Type 0x4E0
        goto L_00464211;
    case 0x36: case 0x37:                               // Type 0x4F0, 0x4F1
        goto L_00464122;
    case 0x39:                                          // Type 0x4F3
        goto L_0046416A;
    case 0x3D:                                          // Type 0x4F7
        goto L_004642e2;
    case 0x40:                                          // Type 0x4FA
        goto L_00463F5A;
    case 0xAC:                                          // Type 0x566
        goto L_004643b3;
    case 0xDB:                                          // Type 0x595
        goto L_004642b9;
    default:
        goto L_004645E8;
    }

    // ---- 0x00463F5A: Type 0x4FA ----
L_00463F5A:
    Effect->LifeTime = 0x3E8;
    if (Effect->SubType == 1)                           // CMP EAX,1; JNZ 0x00463F78
    {
        Effect->LifeTime = 0x3AC;
        return;
    }
    if (Effect->SubType != 2)                           // CMP EAX,2; JNZ 0x004645E8
        goto L_004645E8;
    Effect->LifeTime = 8;
    Effect->Position[2] = Effect->Position[2] + 150.0f; // FADD [0x0054D970] = 150.0f
    return;

    // ---- 0x00463F9C: Types 0x4BA, 0x4BB, 0x4BC ----
L_00463F9C:
    // FLD float [0x0054D580] (0.0f left in ST0; FST/FSTP store the zeros below)
    F13_Z = 0.0;
    F13_TypeOff = Type - 0x4BA;                         // SUB ECX,0x4BA (ECX = Type)
    Effect->LifeTime = 0x14;
    if (F13_TypeOff == 0)
        goto L_00464012;
    if (F13_TypeOff - 1 == 0)
        goto L_00463FF2;
    if (F13_TypeOff - 2 != 0)
        goto L_00464049;
    // Type 0x4BC (0x00463FBB)
    vIn[0] = 0.0f;                                      // FST [ESP+0x10]
    vIn[2] = 0.0f;                                      // FSTP [ESP+0x18]
    Effect->Light[0] = 1.0f;
    Effect->Light[1] = 0.4f;                            // 0x3ECCCCCD
    Effect->Light[2] = 0.2f;                            // 0x3E4CCCCD
    vIn[1] = -15.0f;                                    // 0xC1700000
    Effect->Scale = 5.0f;
    goto L_0046404B;
L_00463FF2:                                             // Type 0x4BB
    Effect->Light[0] = 1.0f;
    Effect->Light[1] = 0.4f;
    Effect->Light[2] = 0.2f;
    goto L_00464030;
L_00464012:                                             // Type 0x4BA
    Effect->Light[0] = 0.5f;                            // 0x3F000000
    Effect->Light[1] = 0.7f;                            // 0x3F333333
    Effect->Light[2] = 1.0f;                            // 0x3F800000
L_00464030:
    vIn[0] = 0.0f;                                      // FST [ESP+0x10]
    vIn[2] = 0.0f;                                      // FSTP [ESP+0x18]
    vIn[1] = -50.0f;                                    // 0xC2480000
    Effect->Scale = 16.0f;                              // 0x41800000
    goto L_0046404B;
L_00464049:
    // FSTP ST0 (discards the 0.0)
L_0046404B:
    AngleMatrix(Effect->Angle, Matrix);                 // EDI = &Effect->Angle (LEA 0x0046404F)
    VectorRotate(vIn, Matrix, Effect->Direction);
    if (Effect->Owner != (OBJECT*)Hero)                 // MOV ECX,[EBP+0xFC]; CMP ECX,[0x08033C40]; JNZ
        goto L_004645E8;
    // writes to the CALLER's Position vector (ESI)
    pPosition[0] = Effect->Position[0];
    pPosition[1] = Effect->Position[1];
    pPosition[2] = Effect->Position[2];
    vIn[0] = 0.0f;
    vIn[1] = -200.0f;                                   // 0xC3480000
    vIn[2] = 0.0f;
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, vB);
    for (F13_Loop = 3; F13_Loop != 0; F13_Loop--)       // MOV EDI,3 ... DEC EDI; JNZ 0x004640D5
    {
        pPosition[0] = vB[0] + pPosition[0];
        pPosition[1] = vB[1] + pPosition[1];
        pPosition[2] = vB[2] + pPosition[2];
        // 0x0045E8C0 (AttackCharacterRange): cdecl, 5 args
        // (BYTE Unknown85, vec3_t Position(ESI), 200.0f, BYTE Weapon, WORD PKKey)
        AttackCharacterRange(Effect->Unknown85, pPosition, 200.0f, Effect->Weapon, Effect->PKKey);
    }
    return;

    // ---- 0x00464122: Types 0x4F0, 0x4F1 ----
L_00464122:
    Effect->LifeTime = 0x14;
    if (Effect->SubType != 4)
        goto L_004645E8;
    Effect->LifeTime = 0x3C;
    F13_Rand = rand();
    F13_Rand = (F13_Rand % 50) + 50;                    // CDQ; IDIV 0x32; ADD EDX,ECX(=0x32)
    // FILD; FMUL float [0x0054D948] (0.04f) in extended x87; FSTP float
    Effect->Scale = (float)((double)F13_Rand * (double)0.04f);
    return;

    // ---- 0x0046416A: Type 0x4F3 ----
L_0046416A:
    Effect->LifeTime = 0x0A;
    if (Effect->SubType == 0)
        goto L_004641A8;
    if (Effect->SubType != 1)
        goto L_004645E8;
    Effect->StartPosition[0] = pPosition[0];               // ESI = Position ARGUMENT
    Effect->StartPosition[1] = pPosition[1];
    Effect->StartPosition[2] = pPosition[2];
    Effect->LifeTime = 0x14;
    return;
L_004641A8:                                             // SubType 0
    vIn[0] = 0.0f;
    vIn[1] = -100.0f;                                   // 0xC2C80000
    vIn[2] = 0.0f;
    AngleMatrix(Effect->Angle, Matrix);
    VectorRotate(vIn, Matrix, vOut);
    Effect->Position[0] = vOut[0] + Effect->Position[0];
    Effect->Position[1] = vOut[1] + Effect->Position[1];
    // two FADD before the FSTP: extended precision between them
    F13_Z = (double)vOut[2] + (double)Effect->Position[2];
    Effect->Position[2] = (float)(F13_Z + 150.0);       // FADD [0x0054D970] = 150.0f
    return;
    // end of the range; the next slice starts at L_00464211

    // ---- slice 0x00464211 ----
L_00464211: // Type 0x4E0 (0x00464211): zeroes the effect's Angle (EDX = &Effect->Angle)
    Effect->Angle[0] = 0;
    Effect->Angle[1] = 0;
    Effect->Angle[2] = 0;
    Effect->Position[2] = 100.0f;                       // 0x42C80000
    Effect->LifeTime = 0x4B;
    return;

L_00464234: // Type 0x4DF (0x00464234)
    Effect->Light[0] = 1.0f;                            // 0x3F800000
    Effect->Light[1] = 1.0f;
    Effect->Light[2] = 1.0f;
    Effect->Direction[0] = (float)(rand() % 9 - 4);
    Effect->Direction[1] = (float)(rand() % 9 - 4);
    Effect->Direction[2] = 26.0f;                       // 0x41D00000
    Effect->LifeTime = 0xC;
    PlayBuffer(SOUND_FIRECRACKER1, Effect, 0);                        // PUSH 0, EBP, 0x44 (EBP = Effect)
    return;

L_004642b9: // Type 0x595 (0x004642B9)
    Effect->LifeTime = 0x1E;
    Effect->Scale = 1.0f;                               // EAX = 0x3F800000
    // continues to L_004642c8

L_004642c8: // target of the JMP at 0x004631AF (case 0xFD, EAX = 1.0f)
    Effect->Light[0] = 1.0f;
    Effect->Light[1] = 1.0f;
    Effect->Light[2] = 1.0f;
    return;

L_004642e2: // Type 0x4F7 (0x004642E2)
    Effect->LifeTime = rand() % 15 + 15;               // IDIV 0xF; ADD EDX,ECX (ECX = 0xF)
    Effect->Gravity = -20.0f;                         // 0xC1A00000
    Effect->Velocity = (float)(rand() % 360);           // IDIV 0x168
    // FILD; FADD Position; FSUB 100.0 (0x0054D4F0); FSTP: sum in x87, rounds only at the FSTP
    Effect->Position[0] = (float)((double)(rand() % 200) + Effect->Position[0] - 100.0);
    Effect->Position[1] = (float)((double)(rand() % 200) + Effect->Position[1] - 100.0);
    Effect->Position[2] = (float)((double)Effect->Position[2] + 500.0);   // 0x0054D8D4 = 500.0
    F4F7_Tmp = (float)((double)Effect->Position[0] + 100.0);              // FST [+0x10]; FSTP [+0x170]
    Effect->Position[0] = F4F7_Tmp;
    Effect->StartPosition[0] = F4F7_Tmp;
    Effect->StartPosition[1] = Effect->Position[1];
    Effect->StartPosition[2] = Effect->Position[2];
    PlayBuffer(SOUND_METEORITE01, 0, 0);                             // PUSH comes before the stores, CALL after (0x004643A3)
    return;

L_004643b3: // Type 0x566 (0x004643B3)
    Effect->LifeTime = 0xA;
    Effect->Velocity = 1.0f;                            // 0x3F800000
    Effect->Direction[0] = 0;
    Effect->Direction[1] = -30.0f;                      // 0xC1F00000
    Effect->Direction[2] = 0;
    AngleMatrix(Effect->Angle, Matrix);
    vIn[0] = 0;
    vIn[1] = -20.0f;                                    // 0xC1A00000
    vIn[2] = 50.0f;                                     // 0x42480000
    VectorRotate(vIn, Matrix, vOut);
    Effect->Position[0] = (float)((double)vOut[0] + Effect->Position[0]);
    Effect->Position[1] = (float)((double)vOut[1] + Effect->Position[1]);
    Effect->Position[2] = (float)((double)vOut[2] + Effect->Position[2]);
    vIn[0] = -20.0f;
    vIn[1] = -20.0f;
    vIn[2] = 60.0f;                                     // 0x42700000
    VectorRotate(vIn, Matrix, vOut);
    // ESI = CALLER's Position (pPosition); F566_Angle = B+0x28 (bit copy of Angle), vB = B+0x34
    F566_Angle[0] = Effect->Angle[0];
    F566_Angle[1] = Effect->Angle[1];
    F566_Angle[2] = Effect->Angle[2];
    vB[0] = (float)((double)vOut[0] + pPosition[0]);
    vB[1] = (float)((double)vOut[1] + pPosition[1]);
    vB[2] = (float)((double)vOut[2] + pPosition[2]);
    F566_Count = 0;
    do // loop 1: 0x0046449A..0x00464509 (20 iterations, step 0x12; signed comparison)
    {
        F566_Rand = rand() % 20;
        F566_Angle[0] = (float)((double)F566_Rand + Effect->Angle[0] + 5.0);   // 0x0054D6C8 = 5.0
        // B+0x2C accumulates: reads its own previous value
        F566_Angle[1] = (float)((double)F566_Count + F566_Angle[1]);
        CreateJoint(BITMAP_JOINT_SPARK, vB, vB, F566_Angle, 1, 0, 10.0f, -1, 0);
        F566_Count += 0x12;
    }
    while (F566_Count < 0x168);
    vC[0] = 30.0f;                                      // 0x41F00000
    vC[1] = -20.0f;
    vC[2] = 60.0f;
    VectorRotate(vC, Matrix, vOut);
    F566_Angle[0] = Effect->Angle[0];
    F566_Angle[1] = Effect->Angle[1];
    F566_Angle[2] = Effect->Angle[2];
    vB[0] = (float)((double)vOut[0] + pPosition[0]);
    vB[1] = (float)((double)vOut[1] + pPosition[1]);
    vB[2] = (float)((double)vOut[2] + pPosition[2]);
    F566_Count = 0;
    do // loop 2: 0x00464577..0x004645E6, identical to loop 1 (counter in ESI)
    {
        F566_Rand = rand() % 20;
        F566_Angle[0] = (float)((double)F566_Rand + Effect->Angle[0] + 5.0);
        F566_Angle[1] = (float)((double)F566_Count + F566_Angle[1]);
        CreateJoint(BITMAP_JOINT_SPARK, vB, vB, F566_Angle, 1, 0, 10.0f, -1, 0);
        F566_Count += 0x12;
    }
    while (F566_Count < 0x168);
    // continues to L_004645E8

L_004645E8: // common epilogue of the function
    return;

}

// @ 0x00464860 - CheckTargetRange (name from the table; no name confirmed in Ghidra). If the owner is alive and
// visible and the distance (XY plane) from o to the owner is <= 100, sets LifeTime = 1 and releases the effect of the Type:
// 0xBF (SubType 1) two 0xC5 + rand % 2; 0xD4 two 0xD5 + rand % 2 with particle 0x4C4 and sound 0x30;
// 0x49C the particle 0x498. No return value (EAX is not a return value on any path).
// x87 (0x00464890..0x004648AF): the differences, the squares, the sum (dy*dy + dx*dx) and the FSQRT stay on the
// stack, without storing float: double + sqrt. FCOMP 100.0f + TEST AH,0x41 / JZ exits only with distance > 100
// (ordered): less, equal and NaN continue, so the exit is Dist > 100.0f (false with NaN).
void CheckTargetRange(OBJECT* o)
{
    double Dist;
    vec3_t White;
    int    Count;

    if (o->Owner == NULL)                   // 0x0046486A..0x00464873
    {
        return;
    }
    if (o->Owner->Live == 0)                // 0x00464879 / 0x0046487C
    {
        return;
    }
    if (o->Owner->Visible == 0)             // 0x00464882..0x0046488A
    {
        return;
    }
    Dist = sqrt(((double)o->Position[1] - o->Owner->Position[1]) * ((double)o->Position[1] - o->Owner->Position[1])
              + ((double)o->Position[0] - o->Owner->Position[0]) * ((double)o->Position[0] - o->Owner->Position[0]));
    if (Dist > 100.0f)                      // 0x004648AF..0x004648BA
    {
        return;
    }
    o->LifeTime = 1;                       // 0x004648CE
    White[0] = 1.0f;                        // 0x004648D1 / 0x004648D9 / 0x004648E1
    White[1] = 1.0f;
    White[2] = 1.0f;
    if (o->Type == 0xBF)                    // 0x004648C0 MOVSX / 0x004648E9 JZ
    {
        if (o->SubType == 1)                // 0x0046498F
        {
            for (Count = 2; Count != 0; Count--)            // 0x0046499D MOV EDI,2 .. 0x004649CF
            {
                CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);  // 0x004649C6
            }
        }
    }
    else if (o->Type == 0xD4)               // 0x004648EF SUB EAX,0x15 / JZ
    {
        for (Count = 2; Count != 0; Count--)                // 0x0046492F MOV EBP,2 .. 0x00464977
        {
            CreateEffect(MODEL_SNOW1 + 1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);  // 0x00464958
            CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 0, 1.0f, 0);                // 0x0046496E
        }
        PlayBuffer(SOUND_BREAK01, 0, 0);             // 0x0046497F
    }
    else if (o->Type == 0x49C)              // 0x004648F4 SUB EAX,0x3C8
    {
        CreateParticle(BITMAP_SPARK + 1, o->Position, o->Angle, White, 1, 6.0f, 0);    // 0x00464916
    }
}

// @ 0x004649E0 - moves the object by Direction (+0xC0): with Turn, the Direction rotated by Angle
// (AngleMatrix / VectorRotate); without Turn, the raw Direction. Added to Position.
void MoveParticle(OBJECT* o, int Turn)
{
    if (Turn)
    {
        // [ESP+0x04] / [ESP+0x10] / [ESP+0x1C], after the PUSH ESI
        vec3_t Angle, Position;
        float  Matrix[3][4];

        Angle[0] = o->Angle[0];
        Angle[1] = o->Angle[1];
        Angle[2] = o->Angle[2];
        AngleMatrix(Angle, Matrix);
        VectorRotate(o->Direction, Matrix, Position);
        // FLD Position / FADD o->Position / FSTP float, component by component.
        o->Position[0] = Position[0] + o->Position[0];
        o->Position[1] = Position[1] + o->Position[1];
        o->Position[2] = Position[2] + o->Position[2];
    }
    else
    {
        o->Position[0] = o->Direction[0] + o->Position[0];
        o->Position[1] = o->Direction[1] + o->Position[1];
        o->Position[2] = o->Direction[2] + o->Position[2];
    }
}

// @ 0x00464A80 - dead code (no caller). Jump with gravity: Position[2] += Gravity (Gravity from 5.2),
// Gravity -= 1.0f; if the terrain (RequestTerrainHeight) is above Position[2], it lands: Position[2] =
// height, Gravity *= -0.4f and Direction[1] *= 0.4f. void (the original leaves EAX undefined; 5.2 returns bool).
// Height stays in ST0 until the FCOM and is stored directly (FSTP float) in the ground branch. NaN: TEST AH,0x41 / JNZ
// skips (C0 and C3 set), so NaN does not land: Height > Position[2] is the branch condition.
void MoveJump(OBJECT* o)
{
    o->Position[2] = o->Position[2] + o->Gravity;
    o->Gravity = o->Gravity - 1.0f;
    double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
    if (Height > o->Position[2])
    {
        o->Position[2] = (float)Height;
        o->Gravity = o->Gravity * -0.4f;
        o->Direction[1] = o->Direction[1] * 0.4f;
    }
}

// @ 0x00464AF0 - explosion: twenty 0x497 particles (SubType 2) 80 above p, with random angles, and,
// with Exp, one more 0x4BF (SubType 0) with light 0.7.
//
// Different from 5.2: only two arguments (no SubType). The 0x4BF particle reuses the Angle of the
// last loop iteration (there is no new angle) - from the original, preserved. Signed remainders (CDQ / IDIV).
void CreateBomb(vec3_t p, bool Exp)
{
    // [ESP+0x04] / [ESP+0x10] / [ESP+0x1C], after the PUSH ESI
    vec3_t Light, Angle, Position;

    Light[0] = 1.f;
    Light[1] = 1.f;
    Position[0] = p[0];
    Position[1] = p[1];
    Light[2] = 1.f;
    // FLD p[2] / FADD 80.f (0x0054D860) / FSTP float.
    Position[2] = p[2] + 80.f;

    for (int i = 0; i < 20; i++)
    {
        int RandX = rand();
        Angle[1] = 0.f;
        Angle[0] = (float)(RandX % 60 + 150);
        Angle[2] = (float)(rand() % 30);
        CreateParticle(BITMAP_SPARK, Position, Angle, Light, 2, 1.f, NULL);
    }

    // 0x3F333333 = 0.7f
    Light[0] = 0.7f;
    Light[1] = 0.7f;
    Light[2] = 0.7f;
    if (Exp)
    {
        CreateParticle(BITMAP_EXPLOTION, Position, Angle, Light, 0, 1.f, NULL);
    }
}

// @ 0x00464BF0 - twenty 0x497 particles (SubType 2) 30 above Position, with random angles, and, if
// Extra (only the low byte is tested), the 0x4C0 (scale 4.0f) (no name confirmed; called by MoveEffect,
// Type 0x566 with LifeTime == 1). 2 arguments. No return value. Relative of CreateBomb (0x00464AF0).
void CreateBomb2(float* Position, BYTE Extra)
{
    vec3_t Light;
    vec3_t Angle;
    vec3_t Origin;
    int    Count;

    Light[0] = 1.0f;                        // 0x00464BF8 / 0x00464C00 / 0x00464C1E
    Light[1] = 1.0f;
    Light[2] = 1.0f;
    Origin[0] = Position[0];                // 0x00464C0B / 0x00464C16 (DWORDs)
    Origin[1] = Position[1];                // 0x00464C0D / 0x00464C1A
    Origin[2] = Position[2] + 30.0f;        // 0x00464C08 / 0x00464C10 / 0x00464C2B
    for (Count = 20; Count != 0; Count--)   // 0x00464C26 MOV ESI,0x14 .. 0x00464C94 / 0x00464C95
    {
        Angle[1] = 0.0f;                    // 0x00464C3A
        Angle[0] = (float)(rand() % 60 + 150);          // 0x00464C2F..0x00464C52
        Angle[2] = (float)(rand() % 30);                // 0x00464C56..0x00464C88
        CreateParticle(BITMAP_SPARK, Origin, Angle, Light, 2, 1.0f, 0);    // 0x00464C8C
    }
    Light[0] = 1.0f;                        // 0x00464C9B / 0x00464CA5 / 0x00464CAD
    Light[1] = 1.0f;
    Light[2] = 1.0f;
    Angle[0] = 0.0f;                        // 0x00464CB5 / 0x00464CBD / 0x00464CC5
    Angle[1] = 0.0f;
    Angle[2] = 0.0f;
    if (Extra != 0)                         // 0x00464C97 / 0x00464CA3 / 0x00464CCE
    {
        CreateParticle(BITMAP_EXPLOTION + 1, Origin, Angle, Light, 0, 4.0f, 0);    // 0x00464CED
    }
}

// @ 0x00464D00 - eight explosions in a circle (radius 220, every 45 degrees) around Position, each
// with two stones (effect 0xC5 / 0xC6 at random, SubType 1 and 0).
//
// Different from 5.2: no SubType (always its case 0, radius -220), and the two stones have SubType 1
// and 0 (in 5.2, 0 and 0). The signed remainder (AND 0x80000001 / JNS) is the C % 2.
void CreateInferno(vec3_t Position)
{
    // [ESP+0x0C] / [ESP+0x18] / [ESP+0x24] / [ESP+0x30] / [ESP+0x3C]
    vec3_t p2, Angle, Light, p;
    float  Matrix[3][4];

    Vector(1.f, 1.f, 1.f, Light);
    for (int j = 0; j < 8; j++)
    {
        Vector(0.f, -220.f, 0.f, p);
        // FILD j / FMUL 45.f / FSTP float: the product is exact.
        Vector(0.f, 0.f, (float)j * 45.f, Angle);
        AngleMatrix(Angle, Matrix);
        VectorRotate(p, Matrix, p2);
        // FLD p2 / FADD Position / FSTP float, component by component.
        VectorAdd(p2, Position, p2);
        CreateBomb(p2, true);
        CreateEffect(MODEL_STONE1 + rand() % 2, p2, Angle, Light, 1, NULL, -1, 0, 0);
        CreateEffect(MODEL_STONE1 + rand() % 2, p2, Angle, Light, 0, NULL, -1, 0, 0);
    }
}

// @ 0x00464E40 - CheckClientArrow (5.2 name; FUN_00464E40 in Ghidra): does the elf's arrow / ray
// (effect Type 0xDF / 0xF3 and joint 0x4E1) hit anyone? Called by MoveJoint with the Target.
//
// Kind == 0 (another player's effect, with no owner on the server): looks for the first character that is alive,
// visible, and is not the effect's owner, the hero nor the one with +0x2FD set, within 100 of Position; if
// found, the arrow disappears (Live = 0) and explodes. Nothing is sent. Otherwise (Kind != 0, the hero's effect):
// rolls 1 in 2, requires Owner == &Hero->Object and sends the attack through AttackCharacterRange (100.0).
//
// dx and dy are stored as float (FSTP float at 0x00464E82 / 0x00464E8A); the squares, the sum, the
// root (FSQRT) and the FCOMP against 100.0f (0x0054D4F0) stay on the x87 stack (double). NaN passes as
// "within range" (TEST AH,0x41 / JNZ accepts less, equal and NaN): !(distance > 100).
// The UnknownF4 counter (signed dword) is only initialized in the Kind != 0 branch, skill 0x34.
//
// DELIBERATE DEVIATION (memory protection): the reads of CharacterAttribute->Skill[Unknown85] come
// fenced by the ProtHash584_* / virtual Hash over CharacterMachine in the original (0x00464EE0-0x004650E5
// and 0x0046519A-0x0046537B). Here the access is direct.
void CheckClientArrow(OBJECT* o)
{
    if (o->Kind == 0)
    {
        CHARACTER* c = CharactersClient;
        OBJECT* owner = o->Owner;
        CHARACTER* heroAtEntry = Hero;
        int i;
        for (i = 0; i < MAX_CHARACTERS_CLIENT; i++, c++)
        {
            if (&c->Object == owner)
            {
                continue;
            }

            float dx = (float)((double)o->Position[0] - (double)c->Object.Position[0]);
            float dy = (float)((double)o->Position[1] - (double)c->Object.Position[1]);

            if (!c->Object.Live)
            {
                continue;
            }
            if (!c->Object.Visible)
            {
                continue;
            }
            if (c == heroAtEntry)
            {
                continue;
            }
            if (c->Dead)
            {
                continue;
            }

            double distance = sqrt((double)dy * (double)dy + (double)dx * (double)dx);
            if (!(distance > 100.0f))
            {
                break;
            }
        }
        if (i >= MAX_CHARACTERS_CLIENT)
        {
            return;
        }

        int Skill = CharacterAttribute->Skill[o->Unknown85];
        if (Skill != 0x33)
        {
            if (Skill == 0x34)
            {
                if (o->SubType != 2)
                {
                    o->Live = 0;
                    CreateBomb(o->Position, true);
                    return;
                }
                CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 6, o, 30.f, -1, 0);
                return;
            }
        }

        short type = o->Type;
        o->Live = 0;
        if (type != 0xDF && type != 0xF3)
        {
            return;
        }
        CreateBomb(o->Position, true);
        return;
    }

    if (rand() % 2 != 0)
    {
        return;
    }
    if (o->Owner != &Hero->Object)
    {
        return;
    }

    int Skill = CharacterAttribute->Skill[o->Unknown85];

    if (Skill == 0x34)
    {
        // UnknownF4: first dword of the area, signed counter
        int cooldown = *(int*)&o->UnknownF4[0];
        if (cooldown > 0)
        {
            *(int*)&o->UnknownF4[0] = cooldown - 1;
            return;
        }
    }

    short PKKey = o->PKKey;
    BYTE Serial = o->Weapon;
    int SkillIndex = o->Unknown85;
    float* Position = o->Position;
    if (!AttackCharacterRange(SkillIndex, Position, 100.f, Serial, PKKey))
    {
        return;
    }

    if (Skill == 0x33)
    {
        o->Live = 0;
        short type = o->Type;
        if (type != 0xDF && type != 0xF3)
        {
            return;
        }
        CreateBomb(Position, true);
        return;
    }
    if (Skill == 0x34)
    {
        if (o->SubType != 2)
        {
            o->Live = 0;
            CreateBomb(Position, true);
            return;
        }
        short type = o->Type;
        if (type == 0xF3 && o->LifeTime > 14)
        {
            *(int*)&o->UnknownF4[0] = 5;
        }
        else if (type == 0xDF)
        {
            *(int*)&o->UnknownF4[0] = 5;
        }
        else
        {
            *(int*)&o->UnknownF4[0] = 2;
        }
        CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 6, o, 30.f, -1, 0);
        return;
    }

    o->Live = 0;
    int sound = rand() % 7 + 0x32;
    PlayBuffer(sound, o, 0);
    short type = o->Type;
    if (type == 0xDF)
    {
        CreateBomb(Position, true);
        return;
    }
    if (type != 0xF3)
    {
        return;
    }
    CreateBomb(Position, true);
}

// @ 0x004654D0 - moves an effect (MoveEffect in Ghidra and in 5.2). 2 arguments (cdecl, `add esp, 8`).
//
// 18 KB function read in 14 slices (dossies/moveeffect). Frame: SUB ESP,0x360; S = ESP after the 4 PUSHes.
// Luminosity = S+0x14 (float), Light = S+0x18 (vec3_t, initialized to 1,1,1), LifeTime = S+0x28 (copy of the
// o->LifeTime). The Type switch: Type > 0x1F0 -> L_004687D9 (comparison tree + the two tables
// 0x00469D1C / 0x00469D54); 0x1F0 -> L_0046877D; unsigned Type - 0xBE > 0x4B -> L_004698FA; otherwise the byte table
// 0x00469CAC and the jump table 0x00469C08 (41 targets): each target becomes a case, the shared targets
// stay as labels with goto (L_00467E1E / L_00467E29 / L_00466F9F = the common AddTerrainLight; L_0046695B;
// L_0046812A; L_00468715...). L_004698FA is the common end (BMD animation, MoveParticle, LifeTime - 1) and
// the JMP at 0x00469AB4 (Types 0x47E SubType 0 and 0xBF SubType 3 with odd LifeTime) re-executes the body.
//
// There is no ProtHash nor patched IAT slot (glColor / GetTextExtentPointA) in this function.
// x87: what stays on the stack between two destinations became double (LuminosityX87, Height, Light2X87...); the
// FSIN / FCOS / FSQRT are instructions (sin / cos / sqrt of double). FCOM + TEST AH comparisons: where the
// original fires with NaN, the written condition also fires.
//
// Locals read uninitialized in the original, preserved (runtime_checks off): the S+0x2C of
// CreateParticle(0x4C5) of Types 0x104..0x107 (EfPos) and the S+0x58 of CreateParticle(0x47E) of SubType 1
// (EfAng) - stack garbage in the binary. Arguments that the original pushes with garbage in the high bits (CL / DX /
// AL / AX) and that the callee reads only as BYTE / WORD / short: the correct value is passed.
static const BYTE s_ParticleTab[8] = { 25, 26, 27, 20, 34, 35, 36, 0 };    // 0x00554B9C (the eighth byte is read past the end)

#pragma runtime_checks("u", off)
void MoveEffect(OBJECT* o, int Index)
{
    int     Type;
    int     TmpInt;
    int     TmpInt2;
    int     LifeTime;
    int     SubTypeReg;
    int     Count;
    int     Rnd;
    int     Rnd2;
    int     Step;
    int     Loop;
    int     Outer;
    int     Inner;
    int     Parity;
    int     WallX;
    int     WallY;
    int     WallIdx;
    int     TerrainLightRange;
    int     Offset;
    BYTE    Wall;
    float   Luminosity;
    float   TmpX;
    float   TmpY;
    float   HeightF;
    float   DeltaX;
    float   DeltaY;
    float   SpriteRot;
    float   SpriteScale;
    float   Scratch10;
    float   TempoF;
    float   DirTmp1;
    float   DirTmp2;
    float   IdxF;
    float   RadiusF;
    double  LuminosityX87;
    double  Height;
    double  ScaleX87;
    double  SumX87;
    double  Light2X87;
    double  Position2Add;
    double  AngleScale;
    double  AngleX87;
    double  AlphaX87;
    double  AccumX87;
    double  Dist;
    double  DirX87;
    double  D8Mul;
    double  AngleSum;
    vec3_t  Light;
    vec3_t  vPos;
    vec3_t  EfV;
    vec3_t  EfV2;
    vec3_t  EfRot;
    vec3_t  EfPos;
    vec3_t  EfAng;
    vec3_t  Ang4;
    vec3_t  Light4;
    vec3_t  EfBase;
    vec3_t  RotVec;
    vec3_t  RotAng;
    vec3_t  RotPos;
    vec3_t  CcAng;
    vec3_t  CcPos;
    vec3_t  BeV;
    vec3_t  MagicV;
    vec3_t  MagicP;
    vec3_t  MagicA;
    float   EfMatrix[3][4];
    float   RotMat[3][4];
    float   Accum[5];
    float   Points[5][3];
    float   LightPair[2][3];
    float   LightArr[2][3];
    float*  CurAccum;
    float*  CurPoint;
    OBJECT* Owner;
    OBJECT* CharPtr;

    // ---- Prologue: 0x004654D0..0x004654E3 (SUB ESP,0x360; EBP = 0; EBX = 0x186 - registers, no effect here).
L_004654E8:                                 // 0x004654E8: also the target of the JMP at 0x00469AB4 (re-executes the body without the prologue)
    TmpInt = rand() % 4 + 7;                // 0x004654E8..0x004654F9: signed remainder by 4; stored in S+0x24
    LifeTime = o->LifeTime;                // 0x004654FC / 0x0046550A: ECX and S+0x28
    Luminosity = (float)((double)TmpInt * 0.1f);  // 0x00465506..0x00465514: FILD / FMUL / FSTP float (goes through memory)
    if (LifeTime < 5)                       // 0x00465518: signed JGE
    {
        TmpInt = 5 - LifeTime;              // 0x0046551A..0x00465521
        // 0x00465525..0x0046552F: ST0 = Luminosity - (float)(5 - LifeTime) * 0.2f. The FST at 0x00465533 stores
        // rounded and KEEPS ST0 extended for the FCOMP at 0x00465537: hence double.
        LuminosityX87 = (double)Luminosity - (double)TmpInt * 0.2f;
        Luminosity = (float)LuminosityX87;
        // 0x00465537: FCOMP 0.0f + TEST AH,1 / JZ: zeroes when ST0 < 0 OR unordered (NaN).
        if (LuminosityX87 < 0.0 || LuminosityX87 != LuminosityX87)
        {
            Luminosity = 0.0f;              // 0x00465544
        }
    }
    Type = (short)o->Type;                  // 0x0046554C MOV DX,[ESI+2]; MOVSX EAX,DX
    Light[0] = 1.0f;                        // 0x00465550 / 0x00465560 / 0x00465568 (S+0x18 / 0x1C / 0x20)
    Light[1] = 1.0f;
    Light[2] = 1.0f;
    if (Type > 0x1F0)                       // 0x00465570 JG (signed)
    {
        goto L_004687D9;
    }
    if (Type == 0x1F0)                      // 0x00465576 JZ
    {
        goto L_0046877D;
    }
    // 0x0046557C..0x00465593: index = Type - 0xBE (unsigned, > 0x4B goes to the end), byte from the table
    // 0x00469CAC, jump through 0x00469C08. Here the switch is directly on Type: the 76 entries of the byte
    // table and the 41 of the jump table (checked against the bytes of main.exe) become the cases below. Types without
    // action (0xC1, 0xC3, 0xC4, 0xCD..0xD0, 0xEA..0xEC, 0x101, 0x102, 0x108) and those outside 0xBE..0x109
    // go to L_004698FA.
    switch (Type)
    {
    case 0xC2:                              // L_0046559A
    case 0x103:
        o->Position[0] = o->Owner->Position[0];     // 0x0046559A..0x004655AF (DWORD copy)
        o->Position[1] = o->Owner->Position[1];
        o->Position[2] = o->Owner->Position[2];
        goto L_004698FA;                    // 0x004655B2

    case 0xF0:                              // L_004655B7
        // 0x004655C2: RequestTerrainHeight returns the height in ST0 (double here).
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
        // 0x004655C7: FCOM [ESI+0x18] + TEST AH,0x41 / JNZ 0x004656C9 skips with <=, == or NaN; enters only
        // with Height > Position[2] (the `>` is false with NaN, like the JNZ).
        if (Height > o->Position[2])
        {
            o->Position[2] = (float)Height;                 // 0x004655DE FST (extended ST0 follows)
            vPos[2] = (float)(Height + 80.0f);              // 0x004655E1 FADD / 0x004655FD FSTP
            vPos[0] = o->Position[0];                       // 0x004655F3
            vPos[1] = o->Position[1];                       // 0x00465626 (ECX read before the FST)
            o->Direction[0] = 0;                            // 0x00465614 / 0x0046561A / 0x00465620
            o->Direction[1] = 0;
            o->Direction[2] = 0;
            CreateParticle(BITMAP_EXPLOTION, vPos, o->Angle, Light, 0, 1.0f, 0);   // 0x0046562D
            CreateParticle(BITMAP_SHINY + 4, vPos, o->Angle, Light, 0, 1.0f, 0);   // 0x0046564C
            for (Count = 6; Count != 0; Count--)            // 0x00465654 MOV EBX,6 .. 0x0046568C JNZ
            {
                CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);  // 0x00465683
            }
            o->Live = 0;                                    // 0x0046569C (before the JNZ at 0x0046569F)
            if (o->Owner == (OBJECT*)Hero)                  // 0x0046568E..0x0046569F
            {
                // 0x004656A1..0x004656BF: CX / DL / AL are partial writes; the callee reads Serial as
                // BYTE and PKKey as short, so the correct value of each is passed.
                AttackCharacterRange(o->Unknown85, o->Position, 150.0f, o->Weapon, o->PKKey);
            }
        }
        // L_004656CB (join; in the "does not enter" branch 0x004656C9 only pops the height):
        TmpX = o->Position[0];                              // 0x004656CB FLD [EBP]; FST S+0x3C
        o->EyeLeft[0] = o->Position[0];                     // 0x004656D9
        TmpY = o->Position[1];                              // 0x004656E7 FST S+0x38
        o->EyeLeft[2] = o->Position[2];                     // 0x004656DF (raw DWORD; after the store above)
        o->EyeLeft[1] = o->Position[1];                     // 0x004656EB
        Light[2] = Luminosity;                              // 0x00465700 (raw DWORD)
        Light[0] = Luminosity * 0.2f;                       // 0x004656EE..0x0046570B
        Light[1] = Luminosity * 0.4f;                       // 0x0046570F..0x0046571B
        AddTerrainLight(TmpX, TmpY, Light, 2, PrimaryTerrainLight);     // 0x0046571F
        goto L_004698FA;                    // 0x00465727

    case 0xFD:                              // L_0046572C
        // 0x0046572C..0x0046573D: FCOMP 2.0f + TEST AH,0x41 / JNZ goes to the else branch with Scale <= 2.0 or
        // NaN; enters only with Scale > 2.0f.
        if (o->Scale > 2.0f)
        {
            o->Scale = o->Scale + 0.1f;                     // 0x0046573F
            o->Position[0] = o->Position[0] - 1.0f;         // 0x00465748
            o->Position[2] = o->Position[2] - 1.5f;         // 0x00465754 (Position[1] is not touched)
            o->BlendMeshLight = (float)((double)LifeTime * 0.033333335f);   // 0x00465760
        }
        else
        {
            o->Scale = o->Scale + 1.2f;                     // 0x0046576F (does not store BlendMeshLight)
            o->Position[0] = o->Position[0] - 1.2f;         // 0x00465778
            o->Position[2] = o->Position[2] - 1.8f;         // 0x00465784
        }
    L_00465790:                             // also the target of 0x00465874
        // 0x00465790..0x004657A9: ST0 = Luminosity * -0.5f stored three times (FST, FST, FSTP).
        Light[0] = Luminosity * -0.5f;
        Light[1] = Luminosity * -0.5f;
        Light[2] = Luminosity * -0.5f;
        TerrainLightRange = 5;              // 0x0046579F PUSH 5 (and PUSH 0x086CA928 at 0x0046579A)
        goto L_00467E29;                    // 0x004657AD

    case 0xFE:                              // L_004657B2
        o->Position[2] = o->Position[2] - o->Gravity;     // 0x004657B2
        o->Gravity = o->Gravity + 60.0f;                // 0x004657BE
        o->BlendMeshLight = (float)((double)LifeTime * 0.05f);  // 0x004657D0
        goto L_004698FA;                    // 0x004657DD

    case 0xF1:                              // L_004657E2
        SubTypeReg = o->SubType;            // EAX = [ESI+4], used until the end of the case
        if (SubTypeReg == 2)                // 0x004657E8
        {
            o->Scale = o->Scale + 0.04f;    // 0x004657EA
            goto L_0046585E;                // 0x004657F6
        }
        if (SubTypeReg == 3)                // 0x004657F8
        {
            o->Position[1] = o->Owner->Position[1];        // 0x00465803 / 0x00465806
            o->Position[2] = o->Owner->Position[2];        // 0x00465809 / 0x00465812
            o->Position[0] = o->Owner->Owner->Position[0] + 150.0f;     // 0x0046580C / 0x00465815
            goto L_0046585E;                // 0x00465821
        }
        if (SubTypeReg != 4)                // 0x00465823 / 0x00465826
        {
            goto L_00465867;
        }
        // 0x00465828..0x0046585B: the FST of Scale and that of Gravity keep ST0 extended (double).
        ScaleX87 = (double)o->Scale + 0.003f;
        o->Scale = (float)ScaleX87;                         // 0x0046583A
        o->Position[0] = o->Owner->Position[0];             // 0x00465837 / 0x00465843
        o->Position[1] = o->Owner->Position[1];             // 0x00465846 / 0x00465849
        SumX87 = ScaleX87 * 24.0f + o->Gravity;           // 0x0046583D FMUL / 0x0046584C FADD (old Gravity)
        o->Gravity = (float)SumX87;                       // 0x00465852 FST
        o->Position[2] = (float)(SumX87 + o->Owner->Position[2]);   // 0x00465858 / 0x0046585B (extended sum)
    L_0046585E:
        if (SubTypeReg == 4)                // 0x0046585E
        {
            goto L_004698FA;                // 0x00465861
        }
    L_00465867:
        o->BlendMeshLight = (float)((double)LifeTime * 0.05f);  // 0x00465867
        goto L_00465790;                    // 0x00465874

    case 0xE9:                              // L_00465879
        if (o->SubType == 1)                // 0x00465879
        {
            Light[0] = Luminosity;          // 0x00465898 (raw DWORD)
            Light[1] = 0.0f;                // 0x004658A7
            Light[2] = 0.0f;                // 0x004658AF
            o->Scale = o->Scale + 0.01f;    // 0x0046587F / 0x004658A2
            AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);     // 0x004658B7
            o->BlendMeshLight = (float)((double)o->LifeTime * 0.1f);   // 0x004658BC (re-read from o)
            goto L_004698FA;                // 0x004658CB
        }
        o->Scale = o->Scale + 0.01f;        // 0x004658D0
        o->Position[0] = o->Owner->Position[0];             // 0x004658DF / 0x004658EE
        o->Position[1] = o->Owner->Position[1];             // 0x004658E2 / 0x004658F1
        o->Position[2] = o->Owner->Position[2];             // 0x004658EB / 0x004658F4
        o->BlendMeshLight = (float)((double)o->LifeTime * 0.1f);   // 0x004658E8 / 0x004658FD
        goto L_004698FA;                    // 0x00465900

    case 0xE1:                              // L_00465905
        o->BlendMeshLight = 1.3f;           // 0x0046590B (DWORD 0x3FA66666)
        o->Position[0] = o->Owner->Position[0];             // 0x00465915 / 0x00465921
        o->Position[2] = o->Owner->Position[2];             // 0x00465924 / 0x00465927
        o->Angle[2] = o->Angle[2] + 10.0f;                  // 0x00465912 / 0x0046591B / 0x0046592E
        o->Position[1] = o->Owner->Position[1];             // 0x00465918 / 0x00465931
        if (o->Owner->Live != 0)            // 0x0046592A..0x00465934
        {
            if (o->Owner->Visible != 0)     // 0x00465936..0x0046593E
            {
                goto L_004698FA;
            }
        }
        o->Live = 0;                        // 0x00465944
        goto L_004698FA;                    // 0x00465947

    case 0xC0:                              // L_0046594C
        Light[1] = Luminosity;              // 0x00465950 / 0x00465954 (raw DWORD)
        // 0x00465958..0x00465961: the same ST0 (FST + FSTP) in BlendMeshLight and Alpha.
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);
        o->Alpha = (float)((double)LifeTime * 0.1f);
        Light[0] = Luminosity * 0.3f;       // 0x00465967 FLD / FMUL / FSTP S+0x18
        // 0x00465975..0x0046597F: ST0 = Luminosity * 0.6f continues to L_00467E1E (FSTP S+0x20).
        Light2X87 = Luminosity * 0.6f;
        goto L_00467E1E;

    case 0xD1:                              // L_00465984
        o->Angle[2] = o->Angle[2] - 30.0f;  // 0x00465984
        goto L_004698FA;                    // 0x00465990

    case 0xCA:                              // L_00465995
        o->Position[0] = o->Owner->Position[0];             // 0x004659A4 / 0x004659AA
        o->Position[1] = o->Owner->Position[1];             // 0x004659A7 / 0x004659AD
        o->Position[2] = o->Owner->Position[2] + 100.0f;    // 0x0046599B / 0x004659B0
        o->Angle[1] = o->Angle[1] + 20.0f;                  // 0x004659B3 / 0x004659BC
        // falls into L_004659BF
    case 0xC8:                              // L_004659BF (direct entry of the dispatch)
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);   // 0x004659BF
        goto L_004698FA;                    // 0x004659CC

    case 0xEE:                              // L_004659D1
        // 0x004659D1..0x00465A0A: AL / AX / DL are partial writes (high bits = leftover); the
        // CreateEffect reads SkillIndex and Skill as WORD and PKKey as short: passes the correct value.
        CreateEffect(0xEF, o->Position, o->Angle, o->Light, 4 - LifeTime, o->Owner,
                     o->PKKey, (WORD)o->Unknown85, (WORD)o->Kind);
        goto L_004698FA;                    // 0x00465A12

    case 0xEF:                              // L_00465A17
        // 0x00465A17..0x00465A4B: jump table 0x00469CF8 (unsigned SubType - 1 <= 3).
        switch (o->SubType - 1)
        {
        case 0: o->Alpha = 0.6f; break;     // 0x00465A27 (0x3F19999A)
        case 1: o->Alpha = 0.5f; break;     // 0x00465A33
        case 2: o->Alpha = 0.4f; break;     // 0x00465A3F (0x3ECCCCCD)
        case 3: o->Alpha = 0.3f; break;     // 0x00465A4B (0x3E99999A)
        }
        // 0x00465A55: owner's Weapon >= 0x60 and < 0x80 (BYTE, unsigned)
        EfV[0] = 0.0f;                                      // 0x00465A69 / 0x00465A7B
        if (o->Owner->Weapon >= 0x60 && o->Owner->Weapon < 0x80)
        {
            EfV[1] = -180.0f;                               // 0x00465A71 (0xC3340000)
        }
        else
        {
            EfV[1] = -150.0f;                               // 0x00465A83 (0xC3160000)
        }
        EfV[2] = 0.0f;                                      // 0x00465A97
        AngleMatrix(o->Angle, EfMatrix);                    // 0x00465A9F
        VectorRotate(EfV, EfMatrix, EfRot);                 // 0x00465AB6
        o->Position[0] = EfRot[0] + o->Owner->Position[0];  // 0x00465AC4..0x00465AD4
        o->Position[1] = EfRot[1] + o->Owner->Position[1];  // 0x00465AD6..0x00465ADD
        o->Position[2] = EfRot[2] + o->Owner->Position[2];  // 0x00465AE0..0x00465AF5
        o->Angle[2] = o->Angle[2] - 18.0f;                  // 0x00465AF8..0x00465B01
        CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 3, 1.0f, 0);    // 0x00465B04
        // 0x00465B09..0x00465B2C: the same ST0 (Luminosity * 0.3f) in Light[0..2] (FST, FST, FSTP).
        Light[0] = Luminosity * 0.3f;
        Light[1] = Luminosity * 0.3f;
        Light[2] = Luminosity * 0.3f;
        AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);     // 0x00465B32
        Light[0] = 1.0f;                                    // 0x00465B3A / 0x00465B42 / 0x00465B4A
        Light[1] = 1.0f;
        Light[2] = 1.0f;
        for (Count = 0; Count < 4; Count++)                 // 0x00465B52 XOR EBX,EBX .. 0x00465C55 JL
        {
            EfAng[1] = 0.0f;                                // 0x00465B5F
            EfAng[0] = (float)(rand() % 60 - 30);           // 0x00465B54..0x00465B74
            Rnd = rand() % 30 + 90;                         // 0x00465B78..0x00465B96
            EfPos[1] = o->Position[1];                      // 0x00465B8B
            EfPos[2] = o->Position[2];                      // 0x00465B8F
            EfPos[0] = o->Position[0];                      // 0x00465BA7
            EfAng[0] = EfAng[0] + o->Angle[0];              // 0x00465BA0..0x00465BAB
            EfAng[1] = EfAng[1] + o->Angle[1];              // 0x00465BAF..0x00465BB6
            EfAng[2] = (float)((double)Rnd + o->Angle[2]);  // 0x00465B9C FILD (ST0 stays) / 0x00465BBA FADD
            EfPos[0] = (float)((double)(rand() % 20 - 10) + EfPos[0]);  // 0x00465BC1..0x00465BDD
            EfPos[1] = (float)((double)(rand() % 20 - 10) + EfPos[1]);  // 0x00465BE1..0x00465C1E / 0x00465C22
            CreateJoint(BITMAP_JOINT_SPARK, EfPos, EfPos, EfAng, 0, 0, 10.0f, -1, 0);    // 0x00465C22
            if (Count == 0)                                 // 0x00465C2A
            {
                CreateParticle(BITMAP_SPARK, EfPos, EfAng, Light, 0, 1.0f, 0);     // 0x00465C49
            }
        }
        EfPos[0] = o->Position[0];                          // 0x00465C5E / 0x00465C71
        EfPos[1] = o->Position[1];                          // 0x00465C60 / 0x00465C8A
        EfPos[2] = o->Position[2] + 20.0f;                  // 0x00465C5B / 0x00465C67 / 0x00465C80
        Light[0] = 1.0f;                                    // 0x00465C8E
        Light[1] = 0.8f;                                    // 0x00465C96 (0x3F4CCCCD)
        Light[2] = 0.6f;                                    // 0x00465C9E (0x3F19999A)
        CreateSprite(BITMAP_LIGHT, EfPos, 2.0f, Light, o, 0, 0);   // 0x00465CA6
        if (o->SubType != 0)                                // 0x00465CAB..0x00465CB3
        {
            goto L_004698FA;
        }
        if (o->LifeTime % 8 != 0)                          // 0x00465CB9..0x00465CC8 (signed remainder)
        {
            goto L_004698FA;
        }
        if (o->Owner != (OBJECT*)Hero)                      // 0x00465CCE..0x00465CDB
        {
            goto L_004698FA;
        }
        AttackCharacterRange(o->Unknown85, o->Position, 150.0f, o->Weapon, o->PKKey);   // 0x00465CFF
        goto L_004698FA;                                    // 0x00465D07

    case 0xF4:                              // L_00465D0C
        Ang4[0] = 0.0f;                                     // 0x00465D0F..0x00465D1F (S+0x40)
        Ang4[1] = 0.0f;
        Ang4[2] = 0.0f;
        EfV2[0] = 0.0f;                                     // 0x00465D27..0x00465D37 (S+0x70)
        EfV2[1] = 0.0f;
        EfV2[2] = 0.0f;
        if (LifeTime == 3)                                  // 0x00465D0C CMP ECX,3 / 0x00465D3F JNZ
        {
            Light4[0] = 1.0f;                               // 0x00465D57..0x00465D6D (S+0x164)
            Light4[1] = 1.0f;
            Light4[2] = 1.0f;
            Ang4[0] = 0.0f;                                 // 0x00465D78..0x00465D88
            Ang4[1] = 0.0f;
            Ang4[2] = 0.0f;
            EfV2[0] = -25.0f;                               // 0x00465D90 (0xC1C80000)
            EfV2[1] = -80.0f;                               // 0x00465D98 (0xC2A00000)
            EfV2[2] = 0.0f;                                 // 0x00465DA0
            AngleMatrix(o->Owner->Angle, EfMatrix);         // 0x00465DAB
            VectorRotate(EfV2, EfMatrix, EfRot);            // 0x00465DC2
            // 0x00465DC7..0x00465DE6: the FST stores the rounded sum in S+0x38 / S+0x24 (the coordinates
            // of RequestTerrainHeight) and the FSTP the same value in StartPosition.
            o->StartPosition[0] = EfRot[0] + o->Position[0];
            o->StartPosition[1] = EfRot[1] + o->Position[1];
            o->StartPosition[2] = EfRot[2] + o->Position[2];   // 0x00465DF0..0x00465DFD
            // 0x00465E03: RequestTerrainHeight(S+0x38, S+0x24) = the same floats as StartPosition[0] / [1];
            // the result + 25.0f stays in ST0 until the FSTP of StartPosition[2].
            o->StartPosition[2] = (float)(RequestTerrainHeight(o->StartPosition[0], o->StartPosition[1]) + 25.0f);
            CreateParticle(BITMAP_EXPLOTION, o->StartPosition, Ang4, Light4, 0, 0.5f, 0);     // 0x00465E30
            for (Count = 0; Count < 8; Count++)             // 0x00465E38 XOR EDI,EDI .. 0x00465F45 JL
            {
                Ang4[1] = 0.0f;                             // 0x00465E45
                Ang4[0] = (float)(rand() % 60 - 60.0f);     // 0x00465E3A..0x00465E5D (FILD / FSUB 60.0f)
                Rnd = rand() % 30 + 90;                     // 0x00465E61..0x00465E85
                EfPos[1] = o->StartPosition[1];                // 0x00465E6E / 0x00465E7A
                EfPos[2] = o->StartPosition[2];                // 0x00465E74 / 0x00465E7E
                EfPos[0] = o->StartPosition[0];                // 0x00465E89 / 0x00465E97
                Ang4[0] = Ang4[0] + o->Angle[0];            // 0x00465E90..0x00465E9B
                Ang4[1] = Ang4[1] + o->Angle[1];            // 0x00465E9F..0x00465EA6
                Ang4[2] = (float)((double)Rnd + o->Angle[2]);   // 0x00465E8C FILD (ST0 stays) / 0x00465EAA
                EfPos[0] = (float)((double)(rand() % 20 - 10) + EfPos[0]);  // 0x00465EB1..0x00465ED1
                EfPos[1] = (float)((double)(rand() % 20 - 10) + EfPos[1]);  // 0x00465ED1..0x00465F0E
                CreateJoint(BITMAP_JOINT_SPARK, EfPos, EfPos, Ang4, 0, 0, 10.0f, -1, 0);     // 0x00465F12
                if (Count == 0)                             // 0x00465F1A
                {
                    CreateParticle(BITMAP_SPARK, EfPos, Ang4, Light, 0, 1.0f, 0);      // 0x00465F39 (Light = S+0x18)
                }
            }
            // L_00465F5B (the next slice; the last 5 arguments 0, 0, -1, 0, 0 already pushed):
            Ang4[0] = 0.0f;                                 // 0x00465F67..0x00465F77 (S+0x40)
            Ang4[1] = 0.0f;
            Ang4[2] = 0.0f;
            CreateEffect(MODEL_WAVE, o->StartPosition, Ang4, o->Light, 0, 0, -1, 0, 0);      // 0x00465F7F
            o->StartPosition[2] = o->StartPosition[2] - 27.0f;    // 0x00465F84..0x00465FA0
            CreateEffect(MODEL_SKILL_FURY_STRIKE + 3, o->StartPosition, Ang4, o->Light, 0, o, 150, 0, 0);     // 0x00465FAE
            CreateEffect(MODEL_SKILL_FURY_STRIKE + 1, o->StartPosition, Ang4, o->Light, 0, o, 150, 0, 0);     // 0x00465FCE
            CreateEffect(MODEL_SKILL_FURY_STRIKE + 2, o->StartPosition, Ang4, o->Light, 0, o, 150, 0, 0);     // 0x00465FEB
            for (Count = 0; Count < 5; Count++)             // 0x00465FF3 MOV [S+0x28],0 .. 0x0046619A JL
            {
                EfV2[0] = 0.0f;                             // 0x00465FFB
                Rnd = rand() % 150 + 100;                   // 0x00466003..0x0046602F
                EfV2[2] = 0.0f;                             // 0x0046600E
                Ang4[0] = 0.0f;                             // 0x0046601C
                Ang4[1] = 0.0f;                             // 0x00466024
                EfV2[1] = (float)Rnd;                       // 0x0046603A / 0x00466040
                Ang4[2] = (float)((double)Count * 72.0f + o->SubType);  // 0x00466044..0x00466051 (FILD / FMUL / FIADD)
                AngleMatrix(Ang4, EfMatrix);                // 0x00466055
                VectorRotate(EfV2, EfMatrix, EfRot);        // 0x0046606C
                EfRot[0] = EfRot[0] + o->StartPosition[0];     // 0x00466071..0x00466078
                EfRot[1] = EfRot[1] + o->StartPosition[1];     // 0x0046607C..0x00466086
                EfRot[2] = (float)(((double)EfRot[2] + o->StartPosition[2]) + 3.0f);   // 0x0046608A..0x0046609A
                Rnd2 = rand() % 50 + 40;                    // 0x0046609E..0x004660BD (EDI)
                Ang4[0] = 0.0f;                             // 0x004660A9
                Ang4[1] = 0.0f;                             // 0x004660B3
                Rnd = rand() % 30 - 15;                     // 0x004660C0..0x004660D0
                Ang4[2] = (float)((double)Rnd + 45.0f);     // 0x004660D4..0x004660DE
                // 0x004660E2..0x004660EC: the products stay in extended ST0 before crt_ftol (int cast).
                WallX = (int)((double)EfRot[0] * 0.01f);
                WallY = (int)((double)EfRot[1] * 0.01f);
                Wall = TerrainWall[TERRAIN_INDEX(WallX, WallY)];    // 0x0046610A / 0x0046610F
                if ((Wall & 4) != 4 || (Wall & 8) != 8 || (Wall & 0x10) != 0x10)   // 0x00466118..0x00466130
                {
                    EfRot[2] = (float)(RequestTerrainHeight(EfRot[0], EfRot[1]) + 3.0f);    // 0x0046613C..0x00466153
                    CreateEffect(MODEL_SKILL_FURY_STRIKE + 4, EfRot, Ang4, o->Light, 0, o, (short)Rnd2, 0, 0);     // 0x00466163
                    CreateEffect(MODEL_SKILL_FURY_STRIKE + 5, EfRot, Ang4, o->Light, 0, o, (short)Rnd2, 0, 0);     // 0x00466186
                }
            }
            goto L_004698FA;                                // 0x004661A0
        }
        if (LifeTime == 2)                                  // 0x004661A5 CMP ECX,2 / 0x004661A8 JNZ L_00466462
        {
            for (Count = 0; Count < 5; Count++)             // 0x004661B7..0x004661C8 (S+0x1B8, 5 floats)
            {
                Accum[Count] = 0.0f;
            }
            for (Count = 0; Count < 5; Count++)             // 0x004661DA..0x004661FD: DWORDs of StartPosition in S+0x334
            {
                Points[Count][0] = o->StartPosition[0];
                Points[Count][1] = o->StartPosition[1];
                Points[Count][2] = o->StartPosition[2];
            }
            Loop = 0;                                       // 0x00466201 [S+0x28]
            Outer = 0;                                      // 0x00466205 [S+0x38]
            do                                              // L_00466209
            {
                EfV2[0] = 0.0f;                             // 0x00466209
                Rnd = rand() % 15;                          // 0x00466211..0x0046622B
                EfV2[2] = 0.0f;                             // 0x0046621C
                EfV2[1] = (float)((double)Rnd + 85.0f);     // 0x0046622F..0x00466239
                if (Outer >= 3)                             // 0x00466226 CMP / 0x0046623D JL
                {
                    Loop = rand();                          // 0x0046623F
                }
                Inner = 0;                                  // 0x0046624C
                Parity = Loop % 2;                          // 0x00466254..0x00466267 (signed remainder)
                CurAccum = Accum;                           // 0x00466260 EBX
                CurPoint = Points[0];                       // 0x0046626E EDI - 4 = &Points[0][0]
                do                                          // L_00466279
                {
                    if (Parity == 0)                        // 0x00466279..0x00466282
                    {
                        Rnd = rand() % 30 + 50;             // 0x00466284..0x00466294
                    }
                    else
                    {
                        Rnd = -50 - rand() % 30;            // 0x0046629A..0x004662AE
                    }
                    // 0x004662B2..0x004662BC: FILD / FADD [EBX] / FST S+0x10 / FSTP [EBX]: the same extended sum
                    // in both destinations; the angle reads S+0x10 (already rounded).
                    AccumX87 = (double)Rnd + *CurAccum;
                    Scratch10 = (float)AccumX87;
                    *CurAccum = (float)AccumX87;
                    Rnd = (rand() % 10 + 62) * Inner;       // 0x004662BE..0x004662D7
                    Ang4[2] = (float)((double)Rnd + Scratch10);     // 0x004662E2..0x004662EC
                    AngleMatrix(Ang4, EfMatrix);            // 0x004662F0
                    VectorRotate(EfV2, EfMatrix, EfRot);    // 0x00466307
                    CurPoint[0] = EfRot[0] + CurPoint[0];   // 0x0046630C..0x00466316
                    CurPoint[1] = EfRot[1] + CurPoint[1];   // 0x00466319..0x0046631F
                    CurPoint[2] = EfRot[2] + CurPoint[2];   // 0x00466321..0x00466328
                    WallX = (int)((double)CurPoint[0] * 0.01f);     // 0x0046632B..0x00466334
                    WallY = (int)((double)CurPoint[1] * 0.01f);     // 0x00466339..0x00466345
                    Wall = TerrainWall[TERRAIN_INDEX(WallX, WallY)];    // 0x00466350 / 0x00466355
                    if ((Wall & 4) != 4 || (Wall & 8) != 8 || (Wall & 0x10) != 0x10)   // 0x0046635E..0x00466376
                    {
                        CurPoint[2] = (float)(RequestTerrainHeight(CurPoint[0], CurPoint[1]) + 3.0f);   // 0x0046637F..0x00466399
                        Ang4[2] = Ang4[2] + 270.0f;         // 0x0046639C..0x004663B2 (before the CreateEffect)
                        CreateEffect(MODEL_SKILL_FURY_STRIKE + 7, CurPoint, Ang4, o->Light, 0, o, 100, 0, 0);  // 0x004663B6
                        CreateEffect(MODEL_SKILL_FURY_STRIKE + 8, CurPoint, Ang4, o->Light, 0, o, 100, 0, 0);  // 0x004663D3
                    }
                    CurAccum++;                             // 0x004663E3 (EBX restored from S+0x24)
                    Inner++;                                // 0x004663E6
                    CurPoint += 3;                          // 0x004663E7
                } while (Inner < 5);                        // 0x004663EA / 0x004663F5
                Loop++;                                     // 0x004663FB / 0x00466403
                Outer++;                                    // 0x004663FF / 0x00466404
            } while (Outer < 4);                            // 0x00466405 / 0x00466410
            o->LifeTime = 0;                               // 0x00466424
            if (o->Owner == (OBJECT*)Hero)                  // 0x00466416..0x0046642B
            {
                AttackCharacterRange(o->Unknown85, o->StartPosition, 300.0f, o->Weapon, o->PKKey);  // 0x00466455
            }
            goto L_004698FA;                                // 0x0046645D
        }
        // L_00466462: LifeTime is neither 2 nor 3
        TempoF = (float)LifeTime;                           // 0x00466462 FILD / 0x00466469 FSTP S+0x28
        if (LifeTime > 9 && LifeTime < 16)                  // 0x00466466..0x00466474 (signed JLE / JGE)
        {
            TempoF = 12.5f;                                 // 0x00466477 (0x41480000)
            if (LifeTime == 10)                             // 0x0046647F
            {
                o->Gravity = o->Gravity * -1.0f;        // 0x00466481..0x0046648D
            }
        }
        if (LifeTime == 8)                                  // 0x00466493 / 0x00466496
        {
            Ang4[0] = 0.0f;                                 // 0x004664AE..0x004664BE (S+0x40)
            Ang4[1] = 0.0f;
            Ang4[2] = 0.0f;
            EfV2[0] = -25.0f;                               // 0x004664C6 (0xC1C80000)
            EfV2[1] = -40.0f;                               // 0x004664CE (0xC2200000)
            EfV2[2] = 0.0f;                                 // 0x004664D6
            AngleMatrix(o->Owner->Angle, EfMatrix);         // 0x004664E1
            VectorRotate(EfV2, EfMatrix, EfRot);            // 0x004664F8
            EfBase[0] = EfRot[0] + o->Position[0];          // 0x004664FD..0x00466513
            EfBase[1] = EfRot[1] + o->Position[1];          // 0x00466517..0x0046651E
            EfBase[2] = EfRot[2] + o->Position[2];          // 0x00466525..0x0046652C
            for (Step = 0; Step < 200; Step += 50)          // 0x00466507 XOR EDI,EDI .. 0x00466586 / 0x00466590
            {
                EfPos[0] = EfBase[0];                       // 0x00466551
                EfPos[2] = (float)((double)EfBase[2] - Step);       // 0x00466546 FSUBR / 0x0046655A
                EfPos[1] = EfBase[1];                       // 0x00466574
                CreateEffect(MODEL_TAIL, EfPos, Ang4, o->Light, 0, 0, -1, 0, 0);      // 0x0046657B
            }
            EfBase[0] = (float)((double)(rand() % 30 + 20) + EfBase[0]);       // 0x00466592..0x004665AE
            EfBase[2] = (float)((double)(rand() % 500 - 250) + EfBase[2]);     // 0x004665B2..0x004665DA
            for (Step = 0; Step < 120; Step += 30)          // 0x004665C5 XOR EDI,EDI .. 0x00466634 / 0x0046663B
            {
                EfPos[0] = EfBase[0];                       // 0x004665FF
                EfPos[2] = (float)((double)EfBase[2] - Step);       // 0x004665F4 FSUBR / 0x00466608
                EfPos[1] = EfBase[1];                       // 0x00466622
                CreateEffect(MODEL_TAIL, EfPos, Ang4, o->Light, 0, 0, -1, 0, 0);      // 0x00466629
            }
            PlayBuffer(SOUND_HELLFIRE, o, 0);                         // 0x00466642
        }
        // L_0046664A:
        o->Position[0] = o->StartPosition[0];                  // 0x00466665 (raw DWORDs)
        o->Position[1] = o->StartPosition[1];                  // 0x00466668
        o->Position[2] = o->StartPosition[2];                  // 0x0046666B
        o->Angle[0] = o->Angle[0] + 60.0f;                  // 0x0046664A..0x0046666E (FSTP after the MOVs)
        // 0x00466671..0x00466695: FSIN is the instruction; everything on the x87 stack, only the FSTP rounds.
        o->Direction[1] = (float)(sin(((20.0f - (double)TempoF) * 12.0f * 3.141592) * 0.005555555555555556) * 220.0f);
        // 0x0046669B..0x004666D7: FCOMP [0x0054D9C8] = 12.5 (double); the first test (TEST AH,1) sends
        // to the sum with TempoF < 12.5 or NaN, the second (TEST AH,0x41) with > 12.5: only == 12.5 subtracts.
        if (TempoF == 12.5)
        {
            o->Gravity = o->Gravity - 8.0f;             // 0x004666BD..0x004666C3
        }
        else
        {
            o->Gravity = o->Gravity + 8.0f;             // 0x004666CB..0x004666D1
        }
        AngleMatrix(o->HeadAngle, EfMatrix);                // 0x004666E9
        VectorRotate(o->Direction, EfMatrix, EfRot);        // 0x00466702
        o->Position[0] = EfRot[0] + o->StartPosition[0];       // 0x00466707..0x00466714
        o->Position[1] = EfRot[1] + o->StartPosition[1];       // 0x00466717..0x00466721
        // 0x00466724..0x0046673A: the whole sum on the x87 stack, a single FSTP.
        o->Position[2] = (float)((((double)EfRot[2] + o->StartPosition[2]) + o->Gravity) + 200.0f);
        goto L_004698FA;                                    // 0x0046673D

    case 0xF5:                              // L_00466742
        // 0x00466742..0x00466755: (FILD * 0.1f) * 0.33333334f on the stack, a single FSTP.
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f * 0.33333334f);
        if (LifeTime < 10)                  // 0x00466746 / 0x00466758 JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x0046675A..0x00466763
        }
        if (LifeTime <= 15)                 // 0x00466766 / 0x00466769 JLE
        {
            goto L_004698FA;
        }
        if (LifeTime % 3 != 0)              // 0x0046676F..0x0046677B (signed IDIV)
        {
            goto L_004698FA;
        }
        TmpInt = rand() % 8 - 4;            // 0x00466781..0x00466795 (signed remainder by 8)
        EarthQuake = (float)((double)TmpInt * 0.1f);        // 0x00466799..0x004667A3
        goto L_004698FA;                    // 0x004667A9

    case 0xF7:                              // L_004667AE
    case 0xFA:
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f * 0.1f);    // 0x004667AE..0x004667C1
        if (LifeTime < 13)                  // 0x004667B2 / 0x004667C4 JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x004667CA..0x004667D3
        }
        goto L_004698FA;                    // 0x004667D6

    case 0xF6:                              // L_004667DB
        // 0x004667DB..0x004667E9: FCOMP 50.0f + TEST AH,0x41 / JNZ skips with <=, == or NaN.
        if (o->Scale > 50.0f)
        {
            o->LifeTime = 0;               // 0x004667EB
        }
        LifeTime = o->LifeTime;            // 0x004667F2 (EAX and S+0x28)
        if (LifeTime >= 10)                 // 0x004667F5 / 0x004667FC JL
        {
            TmpInt = 20 - LifeTime;         // 0x004667FE..0x00466805
            o->BlendMeshLight = (float)((double)TmpInt * 0.1f);     // 0x00466809..0x00466813
            goto L_0046695B;                // 0x00466816
        }
        if (LifeTime < 5)                   // 0x0046681B / 0x0046681E JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x00466820..0x00466829
        }
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);   // 0x0046682C..0x00466839
        if (LifeTime < 5)                   // 0x0046683C JL
        {
            goto L_0046695B;
        }
        if (rand() % 10 != 0)               // 0x00466842..0x00466851
        {
            goto L_0046695B;
        }
        RotVec[0] = 0.0f;                   // 0x00466857
        RotVec[2] = 0.0f;                   // 0x00466869
        RotAng[0] = 0.0f;                   // 0x00466876
        RotAng[1] = 0.0f;                   // 0x00466881
        RotVec[1] = (float)(rand() % 150);  // 0x0046685E..0x00466894
        RotAng[2] = (float)(rand() % 360);  // 0x0046689B..0x004668C0
        AngleMatrix(RotAng, RotMat);        // 0x004668C7
        VectorRotate(RotVec, RotMat, RotPos);   // 0x004668E4
        RotPos[0] = RotPos[0] + o->Position[0];             // 0x004668E9..0x0046690A
        RotPos[1] = RotPos[1] + o->Position[1];             // 0x00466911..0x00466924
        RotPos[2] = RotPos[2] + o->Position[2];             // 0x0046692B..0x00466935
        CreateEffect(MODEL_STONE1 + rand() % 2, RotPos, o->Angle, o->Light, 0, 0, -1, 0, 0);    // 0x0046693C..0x00466953
    L_0046695B:                             // also the target of 0x00466816, 0x004669D5 and of the JL / JNZ above
        o->BlendMeshTexCoordU = (float)((double)o->LifeTime * -0.01f);    // 0x0046695B..0x00466983
        Light[0] = Luminosity;              // 0x00466967 (S+0x18, raw DWORD of S+0x14)
        Light[1] = 0.0f;                    // 0x0046696B
        Light[2] = 0.0f;                    // 0x00466979
        TerrainLightRange = 1;              // 0x00466981 PUSH 1 (and PUSH 0x086CA928 at 0x00466962)
        goto L_00466F9F;                    // 0x00466986

    case 0xF8:                              // L_0046698B
    case 0xFB:
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f * 0.33333334f);     // 0x0046698B..0x0046699E
        if (LifeTime < 10)                  // 0x0046698F / 0x004669A1 JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x004669A7..0x004669B0
        }
        goto L_004698FA;                    // 0x004669B3

    case 0xF9:                              // L_004669B8
        if (LifeTime >= 30)                 // 0x004669B8 / 0x004669BB JL
        {
            TmpInt = 40 - LifeTime;         // 0x004669BD..0x004669C4
            o->BlendMeshLight = (float)((double)TmpInt * 0.1f);     // 0x004669C8..0x004669D2
            goto L_0046695B;                // 0x004669D5
        }
        if (LifeTime < 15)                  // 0x004669D7 / 0x004669DA JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x004669DC..0x004669E5
        }
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);   // 0x004669E8..0x004669F5
        if (LifeTime < 5)                   // 0x004669EC / 0x004669F8 JL
        {
            goto L_0046695B;
        }
        if (rand() % 15 != 0)               // 0x004669FE..0x00466A0D
        {
            goto L_0046695B;
        }
        RotVec[0] = 0.0f;                   // 0x00466A13
        RotVec[2] = 0.0f;                   // 0x00466A25
        RotAng[0] = 0.0f;                   // 0x00466A32
        RotAng[1] = 0.0f;                   // 0x00466A3D
        RotVec[1] = (float)(rand() % 150);  // 0x00466A1A..0x00466A50
        RotAng[2] = (float)(rand() % 360);  // 0x00466A57..0x00466A7C
        AngleMatrix(RotAng, RotMat);        // 0x00466A83
        VectorRotate(RotVec, RotMat, RotPos);   // 0x00466AA0
        RotPos[0] = RotPos[0] + o->Position[0];             // 0x00466AA5..0x00466AC6
        RotPos[1] = RotPos[1] + o->Position[1];             // 0x00466ACD..0x00466AE0
        RotPos[2] = RotPos[2] + o->Position[2];             // 0x00466AE7..0x00466AF1
        CreateEffect(MODEL_STONE1 + rand() % 2, RotPos, o->Angle, o->Light, 0, 0, -1, 0, 0);    // 0x00466AF8..0x00466953
        goto L_0046695B;

    case 0xFC:                              // L_00466B0D
        if (LifeTime >= 30)                 // 0x00466B0D / 0x00466B10 JL
        {
            TmpInt = 40 - LifeTime;         // 0x00466B12..0x00466B19
            o->BlendMeshLight = (float)((double)TmpInt * 0.1f);     // 0x00466B1D / 0x00466B27 / 0x00466B30
        }
        else
        {
            o->BlendMeshLight = (float)((double)LifeTime * 0.1f);   // 0x00466B23 FILD [S+0x28]
        }
        if (LifeTime < 15)                  // 0x00466B2D / 0x00466B33 JGE
        {
            o->Position[2] = o->Position[2] - 0.5f;         // 0x00466B35..0x00466B3E
        }
        if (LifeTime >= 13)                 // 0x00466B41 / 0x00466B44 JL
        {
            rand();                         // 0x00466B46 (result discarded)
        }
        o->BlendMeshTexCoordU = (float)((double)o->LifeTime * -0.01f);    // 0x00466B4B..0x00466B70
        Light[0] = Luminosity;              // 0x00466B64 (raw DWORD)
        Light[1] = 0.0f;                    // 0x00466B73
        Light[2] = 0.0f;                    // 0x00466B7B
        AddTerrainLight(o->Position[0], o->Position[1], Light, 1, PrimaryTerrainLight);     // 0x00466B83
        goto L_004698FA;                    // 0x00466B8B

    case 0xCB:                              // L_00466B90
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);               // 0x00466BA4 / 0x00466BAA
        o->BlendMeshTexCoordU = (float)((double)LifeTime * -0.2f);          // 0x00466BAD / 0x00466BB3
        for (Count = 4; Count != 0; Count--)    // 0x00466B9D MOV EBP,4 .. 0x00466BD3 JNZ
        {
            CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 3, 1.0f, 0);     // 0x00466BCA
        }
        Light[2] = Luminosity;              // 0x00466BEF (raw DWORD)
        Light[0] = Luminosity * 0.3f;       // 0x00466BD5..0x00466BF5
        Light[1] = Luminosity * 0.6f;       // 0x00466BF9..0x00466C08
        AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);     // 0x00466C0C
        goto L_004698FA;                    // 0x00466C14

    case 0xCC:                              // L_00466C19
        o->BlendMeshLight = (float)((double)LifeTime * 0.1f);               // 0x00466C2F / 0x00466C42
        o->BlendMeshTexCoordU = (float)((double)LifeTime * -0.1f);          // 0x00466C45 / 0x00466C4B
        CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 3, 1.0f, 0);    // 0x00466C4E
        CcAng[0] = 90.0f;                   // 0x00466C59 (0x42B40000)
        CcAng[1] = 0.0f;                    // 0x00466C61
        CcAng[2] = o->Angle[2];             // 0x00466C69 (raw DWORD)
        if (rand() % 2 == 0)                // 0x00466C6D..0x00466C7E
        {
            CcPos[0] = o->Position[0] - 200.0f;             // 0x00466C80..0x00466C99
            CcPos[1] = o->Position[1];                      // 0x00466CB8
            CcPos[2] = o->Position[2] + 700.0f;             // 0x00466C9D..0x00466CB4
            CreateJoint(BITMAP_JOINT_THUNDER, CcPos, o->Position, CcAng, 0, o, 10.0f, -1, 0);      // 0x00466CBC
        }
        if (rand() % 2 == 0)                // 0x00466CC4..0x00466CD5
        {
            CcPos[0] = o->Position[0] + 200.0f;             // 0x00466CD7..0x00466CF0
            CcPos[1] = o->Position[1];                      // 0x00466D0F
            CcPos[2] = o->Position[2] + 700.0f;             // 0x00466CF4..0x00466D0B
            CreateJoint(BITMAP_JOINT_THUNDER, CcPos, o->Position, CcAng, 0, o, 10.0f, -1, 0);      // 0x00466D13
        }
        o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);   // 0x00466D22 / 0x00466D27
        if (rand() % 4 == 0)                // 0x00466D2D..0x00466D3E
        {
            CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 2, 0, -1, 0, 0);   // 0x00466D64
        }
        Light[0] = Luminosity * -0.4f;      // 0x00466D6C..0x00466D87
        Light[1] = Luminosity * -0.3f;      // 0x00466D8B..0x00466D97
        Light[2] = Luminosity * -0.2f;      // 0x00466D9B..0x00466DA5
        AddTerrainLight(o->Position[0], o->Position[1], Light, 5, PrimaryTerrainLight);     // 0x00466DA9
        if (o->LifeTime % 15 != 0)         // 0x00466DAE..0x00466DBC (signed IDIV)
        {
            goto L_004698FA;
        }
        if (o->Owner != (OBJECT*)Hero)      // 0x00466DC4..0x00466DD1
        {
            goto L_004698FA;
        }
        AttackCharacterRange(o->Unknown85, o->Position, 150.0f, o->Weapon, o->PKKey);   // 0x00466DF5
        goto L_004698FA;                    // 0x00466DFD

    case 0xC9:                              // L_00466E02
        if (LifeTime >= 30)                 // 0x00466E02 / 0x00466E05 JL
        {
            TmpInt = 40 - LifeTime;         // 0x00466E07..0x00466E0E
            o->BlendMeshLight = (float)((double)TmpInt * 0.1f);     // 0x00466E12 / 0x00466E1C / 0x00466E22
        }
        else
        {
            o->BlendMeshLight = (float)((double)LifeTime * 0.1f);   // 0x00466E18 FILD [S+0x28]
        }
        o->BlendMeshTexCoordU = (float)((double)LifeTime * -0.01f);         // 0x00466E25..0x00466E2F
        // 0x00466E32..0x00466E3F: after the IDIV by 6 ECX is still 6, and the SUB EDX,ECX
        // subtracts that 6: EarthQuake = (rand() % 6 - 6) * 0.1f, always negative (preserved).
        TmpInt = rand() % 6 - 6;
        EarthQuake = (float)((double)TmpInt * 0.1f);        // 0x00466E45..0x00466E4F
        if (rand() % 4 == 0)                // 0x00466E55..0x00466E66
        {
            RotVec[0] = 0.0f;               // 0x00466E6C
            RotVec[2] = 0.0f;               // 0x00466E82
            RotAng[0] = 0.0f;               // 0x00466E8F
            RotAng[1] = 0.0f;               // 0x00466E9A
            RotVec[1] = (float)(rand() % 300);              // 0x00466E77..0x00466EAD
            RotAng[2] = (float)(rand() % 360);              // 0x00466EB4..0x00466ED9
            AngleMatrix(RotAng, RotMat);    // 0x00466EE0
            VectorRotate(RotVec, RotMat, RotPos);           // 0x00466EFD
            RotPos[0] = RotPos[0] + o->Position[0];         // 0x00466F02..0x00466F23
            RotPos[1] = RotPos[1] + o->Position[1];         // 0x00466F2A..0x00466F3D
            RotPos[2] = RotPos[2] + o->Position[2];         // 0x00466F44..0x00466F4E
            CreateEffect(MODEL_STONE1 + rand() % 2, RotPos, o->Angle, o->Light, 1, 0, -1, 0, 0);    // 0x00466F55..0x00466F6C
        }
        // L_00466F74:
        Light[0] = Luminosity;              // 0x00466F87 (raw DWORD)
        Light[1] = Luminosity * 0.8f;       // 0x00466F74..0x00466F8D
        Light[2] = Luminosity * 0.2f;       // 0x00466F91..0x00466F9B
        TerrainLightRange = 4;              // 0x00466F8B PUSH 4 (and PUSH 0x086CA928 at 0x00466F82)
    L_00466F9F:                             // also the target of 0x00466986
        AddTerrainLight(o->Position[0], o->Position[1], Light, TerrainLightRange, PrimaryTerrainLight);     // 0x00466FAC
        goto L_004698FA;                    // 0x00466FB4

    case 0xC5:                              // L_00466FB9
    case 0xC6:
    case 0xD5:
    case 0xD6:
        if (o->SubType != 5)                // 0x00466FB9 / 0x00466FBD
        {
            goto L_00467004;
        }
        Owner = o->Owner;                   // 0x00466FBF (EAX)
        goto L_00466FDB;                    // 0x00466FC5

    case 0xD2:                              // L_00466FC7
    case 0xD3:
    case 0xE2:
    case 0xE3:
        if (o->SubType != 5)                // 0x00466FC7 / 0x00466FCB
        {
            goto L_00467004;
        }
        Owner = o->Owner;                   // 0x00466FCD (EAX)
        if (Owner->Live == 0)               // 0x00466FD3 / 0x00466FD6
        {
            o->Live = 0;                    // 0x00466FD8
        }
    L_00466FDB:
        o->Position[0] = Owner->Position[0] + o->StartPosition[0];     // 0x00466FDB..0x00466FE4
        o->Position[1] = Owner->Position[1] + o->StartPosition[1];     // 0x00466FE7..0x00466FF0
        o->Position[2] = Owner->Position[2] + o->StartPosition[2];     // 0x00466FF3..0x00466FFC
        goto L_004698FA;                    // 0x00466FFF

    case 0xC7:                              // L_00467004
    case 0xE7:
    case 0xE8:
    case 0xED:
    L_00467004:                             // also the target of 0x00466FBD / 0x00466FCB (SubType != 5)
        SubTypeReg = o->SubType;            // 0x00467004 EAX
        if (SubTypeReg == 0)                // 0x00467007 / 0x00467009
        {
            o->Position[0] = o->Direction[0] + o->Position[0];  // 0x0046700B..0x0046701D
            o->Position[1] = o->Direction[1] + o->Position[1];  // 0x0046701F..0x00467028
            Position2Add = o->Direction[2];                     // 0x0046702B FLD (ST0 continues until 0x0046707A)
        }
        else
        {
            AngleMatrix(o->Angle, EfMatrix);                    // 0x0046703F
            VectorRotate(o->Direction, EfMatrix, EfRot);        // 0x00467058
            o->Position[0] = EfRot[0] + o->Position[0];         // 0x0046705D..0x0046706A
            o->Position[1] = EfRot[1] + o->Position[1];         // 0x0046706C..0x00467073
            Position2Add = EfRot[2];                            // 0x00467076
        }
        o->Position[2] = (float)(Position2Add + o->Position[2]);   // 0x0046707A / 0x00467082 (pending ST0 + sum, a single FSTP)
        o->Direction[0] = o->Direction[0] * 0.9f;               // 0x00467085..0x0046708E (0x3F666666)
        o->Direction[1] = o->Direction[1] * 0.9f;               // 0x00467091..0x0046709D
        o->Direction[2] = o->Direction[2] * 0.9f;               // 0x004670A3..0x004670AF
        o->Position[2] = o->Position[2] + o->Gravity;         // 0x004670B5..0x004670BE
        if (SubTypeReg == 0)                // 0x004670C1 JNZ (flags of the TEST at 0x00467080)
        {
            o->Gravity = o->Gravity - 3.0f;                 // 0x004670C7..0x004670DA
            Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x004670E0
            // 0x004670E5: FCOM Position[2] + TEST AH,0x41 / JNZ skips with <=, == or NaN: `>` is false with NaN.
            if (Height > o->Position[2])
            {
                o->Position[2] = (float)Height;                 // 0x004670F2
                o->LifeTime = o->LifeTime + -4;               // 0x00467101..0x0046710A
                o->Gravity = o->Gravity * -0.5f;            // 0x004670FB / 0x0046710D
                AngleScale = (double)o->Scale * 128.0f;         // 0x00467113 / 0x00467116 (ST0 until the FSUBR)
            }
            else
            {
                AngleScale = (double)o->Scale * 32.0f;          // 0x0046711E..0x00467123 (the FSTP ST0 only pops the height)
            }
            o->Angle[0] = (float)((double)o->Angle[0] - AngleScale);    // 0x0046712C FSUBR [EBP] / 0x00467134
            // 0x00467137 JNZ (SubType != 0) never fires here: SubType == 0.
            if (rand() % 10 != 0)           // 0x0046713D..0x0046714C
            {
                goto L_004698FA;
            }
            if (o->Type == 0xC7 || o->Type == 0xE7 || o->Type == 0xE8)  // 0x00467152..0x00467166 (CMP AX)
            {
                CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 0, 1.0f, 0);     // 0x004671C0
                goto L_004698FA;
            }
            if (o->Type != 0xC5 && o->Type != 0xC6)             // 0x00467168..0x00467172
            {
                goto L_004698FA;
            }
            CreateParticle(BITMAP_FIRE, o->Position, o->Angle, o->Light, rand() % 3 + 1, 1.0f, 0);    // 0x0046719C
            goto L_004698FA;                // 0x004671A4
        }
        if (SubTypeReg != 1)                // 0x004671CD / 0x004671D0
        {
            o->Angle[2] = o->Angle[2] + 20.0f;                  // 0x004671E9..0x004671F2
        }
        o->Gravity = o->Gravity + 0.5f;                     // 0x004671D2..0x004671DE
        goto L_004698FA;

    case 0xD4:                              // L_004671F7
        o->Direction[2] = o->Direction[2] - 2.5f;               // 0x004671F7..0x00467204
        CheckTargetRange(o);                // 0x0046720A (0x00464860; return value not read)
        goto L_004698FA;                    // 0x00467212

    case 0xFF:                              // L_00467217
        if (o->Owner->Live == 0)            // 0x00467217..0x00467220
        {
            o->LifeTime = -1;              // 0x00467222
            goto L_004698FA;
        }
        o->Angle[0] = o->Owner->Angle[0];                       // 0x0046722E..0x00467237 (DWORDs)
        o->Angle[1] = o->Owner->Angle[1];                       // 0x00467239 / 0x0046723C
        o->Angle[2] = o->Owner->Angle[2];                       // 0x0046723F / 0x00467242
        o->HeadAngle[0] = o->Owner->Angle[0];                   // 0x00467245 / 0x00467248
        o->HeadAngle[1] = o->Owner->Angle[1];                   // 0x0046724B / 0x0046724E
        o->HeadAngle[2] = o->Owner->Angle[2];                   // 0x00467251 / 0x00467254
        o->StartPosition[0] = o->Position[0];                      // 0x00467257 / 0x00467259
        o->StartPosition[1] = o->Position[1];                      // 0x0046725F / 0x00467268
        o->StartPosition[2] = o->Position[2];                      // 0x0046726E / 0x00467277
        Position2Add = (double)o->Gravity + 90.0f;            // 0x00467262 / 0x00467271 (stored at 0x0046728B)
        o->Position[0] = o->Owner->Position[0];                 // 0x0046727D / 0x00467280
        o->Position[1] = o->Owner->Position[1];                 // 0x00467282 / 0x00467288
        o->Position[2] = o->Owner->Position[2];                 // 0x00467285 / 0x00467291
        o->Gravity = (float)Position2Add;                     // 0x0046728B
        if (o->SubType == 1)                // 0x00467294..0x0046729A
        {
            Light[0] = 1.0f;                // 0x004672B5 / 0x004672BD / 0x004672C5 (S+0x18..)
            Light[1] = 1.0f;
            Light[2] = 1.0f;
            CreateJoint(BITMAP_JOINT_THUNDER, o->Position, o->Position, o->Angle, 3, 0, 20.0f, 7, 0);  // 0x004672CD
            // 0x004672D5..0x00467322: rand() % 360 comes before rand() % 8 + 8; evaluated in order.
            SpriteRot = (float)(rand() % 360);
            SpriteScale = (float)((double)(rand() % 8 + 8) * 0.2f);
            CreateSprite(BITMAP_SHINY + 1, o->Position, SpriteScale, Light, o, SpriteRot, 0);  // 0x00467322
        }
        o->HeadAngle[1] = o->Gravity;     // 0x0046732A / 0x00467330 (raw DWORD)
        goto L_004698FA;                    // 0x00467333

    case 0x100:                             // L_00467338
        if (rand() % 2 == 0)                // 0x00467338..0x00467349
        {
            CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, Light, 0, 1.0f, 0);    // 0x00467366 (Light = S+0x18)
        }
        CreateParticle(BITMAP_FIRE, o->Position, o->Angle, Light, 5, 1.0f, 0);        // 0x00467389
        CreateParticle(BITMAP_FIRE, o->Position, o->Angle, Light, 5, 1.0f, 0);        // 0x004673A3
        Light[0] = Luminosity * 0.6f;       // 0x004673A8..0x004673C3
        Light[1] = Luminosity * 0.8f;       // 0x004673C7..0x004673D3 (FST)
        Light[2] = Luminosity * 0.8f;       // 0x004673D7 (FSTP)
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x004673DB
        goto L_004698FA;                    // 0x004673E3

    case 0xF2:                              // L_004673E8
        o->EyeLeft[2] = o->Position[2];     // 0x004673F1 / 0x004673F8 (raw DWORD)
        Light[2] = Luminosity;              // 0x00467404 (raw DWORD)
        o->Angle[1] = o->Angle[1] + 30.0f;  // 0x004673E8..0x00467408
        TmpX = o->Position[0];              // 0x00467411 FST S+0x3C
        o->EyeLeft[0] = o->Position[0];     // 0x00467415
        TmpY = o->Position[1];              // 0x0046741F FST S+0x38
        o->EyeLeft[1] = o->Position[1];     // 0x00467423
        Light[0] = Luminosity * 0.2f;       // 0x00467426..0x00467436
        Light[1] = Luminosity * 0.4f;       // 0x0046743A..0x00467444
        AddTerrainLight(TmpX, TmpY, Light, 2, PrimaryTerrainLight);     // 0x00467448
        CheckClientArrow(o);                // 0x0046744E
        goto L_004698FA;                    // 0x00467456

    case 0xF3:                              // L_0046745B
        o->Angle[1] = o->Angle[1] + 30.0f;  // 0x0046745B..0x00467481
        Light[2] = Luminosity;              // 0x00467477 (raw DWORD)
        Light[0] = Luminosity * 0.2f;       // 0x00467484..0x00467493
        Light[1] = Luminosity * 0.4f;       // 0x00467497..0x004674A1
        AddTerrainLight(o->StartPosition[0], o->StartPosition[1], Light, 2, PrimaryTerrainLight);     // 0x004674A5
        if (o->SubType == 0)                // 0x004674AA..0x004674B2
        {
            goto L_004698FA;
        }
        if (o->LifeTime == 13)             // 0x004674B8..0x004674BE
        {
            CreateEffect(MODEL_PIERCING, o->Position, o->Angle, o->Light, 0, o, -1, 0, 0);    // 0x004674DD
            goto L_004698FA;                // 0x004674E5
        }
        if (o->LifeTime != 30)             // 0x004674EA / 0x004674ED
        {
            goto L_004698FA;
        }
        *(int*)&o->UnknownF4[0] = 0;        // 0x004674F3
        o->Kind = 1;                        // 0x004674FD
        goto L_004698FA;                    // 0x00467504

    case 0xD8:                              // L_00467509
        Light[0] = Luminosity * 0.8f;       // 0x00467509..0x00467527
        Light[1] = Luminosity * 0.5f;       // 0x0046752B..0x00467538
        Light[2] = Luminosity * 0.2f;       // 0x0046753C..0x00467546
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x0046754A
        CreateParticle(BITMAP_FIRE, o->Position, o->Angle, Light, 0, 1.0f, 0);    // 0x00467567 (Light already changed)
        CheckClientArrow(o);                // 0x0046756D
        if (o->SubType != 3)                // 0x00467572..0x0046757B
        {
            goto L_004698FA;
        }
        // 0x00467581..0x0046759A: the FST stores Angle[0] and the FCOMP compares the extended sum with 45.0f;
        // JNZ (<=, == or NaN) skips, only > 45 stores 45.0f (0x42340000).
        AngleX87 = (double)o->Angle[0] + 10.0f;
        o->Angle[0] = (float)AngleX87;
        if (AngleX87 > 45.0f)
        {
            o->Angle[0] = 45.0f;
        }
        WallX = (int)((double)o->Position[0] * 0.01f);          // 0x004675A1..0x004675A9
        WallY = (int)((double)o->Position[1] * 0.01f);          // 0x004675AE..0x004675B9
        Wall = TerrainWall[TERRAIN_INDEX(WallX, WallY)];        // 0x004675C0 / 0x004675C5
        if ((Wall & 8) == 8)                // 0x004675CE..0x004675D4
        {
            goto L_004698FA;
        }
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x004675E1
        if (!(Height > o->Position[2]))     // 0x004675E6..0x004675F1: JNZ 0x004698F8 (only pops)
        {
            goto L_004698FA;
        }
        o->Direction[0] = 0;                // 0x004675FD (EBX = 0)
        o->Direction[1] = 0;                // 0x00467603
        o->Direction[2] = 0;                // 0x00467609
        o->Position[2] = (float)(Height + 10.0f);   // 0x004675F7 / 0x0046760F
        goto L_004698FA;                    // 0x00467612

    case 0xD9:                              // L_00467617
    case 0xDA:
    case 0xDB:
    case 0xDC:
    case 0xDD:
    case 0xDE:
    case 0xDF:
    case 0xE0:
        if (Type == 0xDE)                   // 0x00467617 (DX = Type)
        {
            SpriteRot = (float)((double)(int)WorldTime * 0.1f);         // 0x00467622..0x00467647
            CreateSprite(BITMAP_LIGHTNING + 1, o->Position, 0.5f, o->Light, o, SpriteRot, 0);  // 0x00467657
            SpriteRot = (float)((double)(-(int)WorldTime) * 0.1f);      // 0x0046765C..0x0046767D (NEG)
            CreateSprite(BITMAP_LIGHTNING + 1, o->Position, 1.0f, o->Light, o, SpriteRot, 0);  // 0x0046768D
            for (Count = 4; Count != 0; Count--)    // 0x00467695 MOV EBX,4 .. 0x00467743 JNZ
            {
                EfPos[0] = (float)(rand() % 32 - 16);           // 0x0046769A..0x004676B6 (signed remainder by 32)
                EfPos[1] = (float)(rand() % 64 - 32);           // 0x004676BA..0x004676DA
                Rnd = rand() % 32 - 16;                         // 0x004676DA..0x004676EE
                EfPos[0] = EfPos[0] + o->Position[0];           // 0x004676FD..0x00467710
                EfPos[1] = EfPos[1] + o->Position[1];           // 0x00467714..0x0046771B
                EfPos[2] = (float)((double)Rnd + o->Position[2]);   // 0x004676F9 FILD (ST0 stays) / 0x0046771F
                CreateParticle(BITMAP_FLOWER01 + rand() % 3, EfPos, o->Angle, o->Light, 0, 1.0f, 0);  // 0x00467726..0x0046773A
            }
            o->Angle[1] = o->Angle[1] + 30.0f;                  // 0x00467749..0x00467752
            goto L_00467A90;                // 0x00467755
        }
        if (Type == 0xE0)                   // 0x0046775A
        {
            SpriteRot = (float)((double)(int)WorldTime * 0.1f);         // 0x00467765..0x0046778A
            CreateSprite(BITMAP_LIGHTNING + 1, o->Position, 0.5f, o->Light, o, SpriteRot, 0);  // 0x0046779A
            SpriteRot = (float)((double)(-(int)WorldTime) * 0.1f);      // 0x0046779F..0x004677C0 (NEG)
            CreateSprite(BITMAP_LIGHTNING + 1, o->Position, 1.0f, o->Light, o, SpriteRot, 0);  // 0x004677D0
            for (Count = 4; Count != 0; Count--)    // 0x004677DB MOV [S+0x24],4 .. 0x00467882 JNZ
            {
                EfPos[0] = (float)(rand() % 16 - 8);            // 0x004677E3..0x004677FF
                EfPos[1] = (float)(rand() % 16 - 8);            // 0x00467803..0x0046781F
                Rnd = rand() % 16 - 8;                          // 0x00467823..0x00467834
                EfPos[0] = EfPos[0] + o->Position[0];           // 0x00467846..0x0046785B
                EfPos[1] = EfPos[1] + o->Position[1];           // 0x0046785F..0x00467866
                EfPos[2] = (float)((double)Rnd + o->Position[2]);   // 0x00467842 FILD / 0x0046786A
                CreateParticle(BITMAP_BUBBLE, EfPos, o->Angle, o->Light, 1, 1.0f, 0);   // 0x00467871
            }
            CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 0, 1.0f, 0);    // 0x00467899
            goto L_00467A90;                // 0x004678A1
        }
        if (Type != 0xDF)                   // 0x004678A6 / 0x004678AB
        {
            goto L_00467A90;
        }
        Light[0] = 1.0f;                    // 0x004678B7 (S+0x18..0x20)
        Light[1] = 0.6f;                    // 0x004678BF (0x3F19999A)
        Light[2] = 0.4f;                    // 0x004678C7 (0x3ECCCCCD)
        SpriteRot = (float)((double)(int)WorldTime * 0.1f);             // 0x004678B1 / 0x004678D4..0x004678EC
        CreateSprite(BITMAP_LIGHT, o->Position, 1.0f, Light, o, SpriteRot, 0);     // 0x004678FC
        SpriteRot = (float)((double)(-(int)WorldTime) * 0.1f);          // 0x00467901..0x00467926 (NEG)
        CreateSprite(BITMAP_LIGHT, o->Position, 2.0f, Light, o, SpriteRot, 0);     // 0x00467936
        for (Count = 4; Count != 0; Count--)    // 0x00467944 MOV EBP,4 .. 0x004679E2 JNZ
        {
            EfPos[0] = (float)(rand() % 16 - 8);                // 0x00467949..0x00467965
            EfPos[1] = (float)(rand() % 16 - 8);                // 0x00467969..0x00467985
            Rnd = rand() % 16 - 8;                              // 0x00467989..0x0046799A
            EfPos[0] = EfPos[0] + o->Position[0];               // 0x004679AC..0x004679BE
            EfPos[1] = EfPos[1] + o->Position[1];               // 0x004679C2..0x004679CE
            EfPos[2] = (float)((double)Rnd + o->Position[2]);   // 0x004679A8 FILD / 0x004679D2
            CreateParticle(BITMAP_BUBBLE, EfPos, o->Angle, o->Light, 1, 1.0f, 0);   // 0x004679D9
        }
        o->Position[2] = o->Position[2] + o->Gravity;         // 0x004679E8..0x004679F8
        o->Gravity = o->Gravity - 1.0f;                     // 0x004679FB..0x00467A07
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00467A0D
        if (Height > o->Position[2])        // 0x00467A12..0x00467A1D (JNZ skips with <=, == or NaN)
        {
            o->Position[2] = (float)Height;                     // 0x00467A1F
            o->Gravity = o->Gravity * -0.4f;                // 0x00467A22..0x00467A2E
            o->Direction[1] = o->Direction[1] * 0.4f;           // 0x00467A34..0x00467A40
        }
        if (o->LifeTime == 1)              // 0x00467A4A..0x00467A4E
        {
            CreateBomb(o->Position, true);  // 0x00467A53
            if (o->Owner == (OBJECT*)Hero)  // 0x00467A58..0x00467A68
            {
                AttackCharacterRange(o->Unknown85, o->Position, 100.0f, o->Weapon, o->PKKey);   // 0x00467A8 (0x42C80000)
            }
        }
    L_00467A90:                             // target of the three branches above
        Light[0] = Luminosity * 0.6f;       // 0x00467A90..0x00467AAC
        Light[1] = Luminosity * 0.8f;       // 0x00467AB0..0x00467ABC (FST)
        Light[2] = Luminosity * 0.8f;       // 0x00467AC0 (FSTP)
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00467AC4
        CheckClientArrow(o);                // 0x00467ACA
        goto L_004698FA;                    // 0x00467AD2

    case 0xD7:                              // L_00467AD7
        o->Position[2] = o->Position[2] + o->Gravity;         // 0x00467AD7..0x00467AE8
        o->Gravity = o->Gravity - 1.0f;                     // 0x00467AEB..0x00467AF7
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00467AFD
        if (!(Height > o->Position[2]))     // 0x00467B02..0x00467B0D (JNZ 0x004698F8: only pops)
        {
            goto L_004698FA;
        }
        o->Position[2] = (float)Height;                         // 0x00467B13
        o->LifeTime = o->LifeTime + -4;                       // 0x00467B22
        o->Gravity = o->Gravity * -0.4f;                    // 0x00467B16..0x00467B26
        o->Direction[1] = o->Direction[1] - 2.0f;               // 0x00467B2C..0x00467B38
        goto L_004698FA;                    // 0x00467B3E

    case 0xBE:                              // L_00467B43
        SubTypeReg = o->SubType;            // 0x00467B43 EDX
        if (SubTypeReg == 0)                // 0x00467B46 / 0x00467B48
        {
            goto L_00467D03;
        }
        if (SubTypeReg < 0)                 // 0x00467B4E JLE
        {
            goto L_004698FA;
        }
        if (SubTypeReg > 2)                 // 0x00467B54 / 0x00467B57
        {
            goto L_004698FA;
        }
        if (o->Owner == NULL)               // 0x00467B5D..0x00467B65
        {
            goto L_00468F73;
        }
        if (o->Owner->Live != 0 && (o->Owner->ViewSkillState & 0x20) == 0x20)   // 0x00467B6B..0x00467B7D
        {
            // 0x00467B83: CMP word [EAX+2],BX - EBX is 0x186 since the prologue (0x004654E3).
            if (o->Owner->Type == 0x186)
            {
                if ((o->Owner->CurrentAction >= 0x0D && o->Owner->CurrentAction <= 0x21) ||     // 0x00467B8F..0x00467B97
                    (o->Owner->CurrentAction >= 0x50 && o->Owner->CurrentAction <= 0x51))       // 0x00467B99..0x00467BA1
                {
                    o->AnimationFrame = 0;          // 0x00467BA3 / 0x00467BA5
                    o->PriorAnimationFrame = 0;     // 0x00467BAB
                    o->HiddenMesh = -2;             // 0x00467BCF
                }
                else
                {
                    o->HiddenMesh = -1;             // 0x00467BB8
                }
            }
            else if (o->Owner->CurrentAction == 2)      // 0x00467BB3 / 0x00467BB6
            {
                o->PriorAnimationFrame = 0;         // 0x00467BC1 / 0x00467BC3
                o->AnimationFrame = 0;              // 0x00467BC9
                o->HiddenMesh = -2;                 // 0x00467BCF
            }
            else
            {
                o->HiddenMesh = -1;                 // 0x00467BB8
            }
            // L_00467BD6:
            o->Position[0] = o->Owner->Position[0];             // 0x00467BD6 / 0x00467BE5
            // 0x00467BD9: FCOMP 4.0f + TEST AH,1 / JNZ: with AnimationFrame < 4.0 or NaN skips the store.
            o->Position[1] = o->Owner->Position[1];             // 0x00467BE8 / 0x00467BEE
            o->Position[2] = o->Owner->Position[2];             // 0x00467BEB / 0x00467BF1
            if (!(o->AnimationFrame < 4.0f || o->AnimationFrame != o->AnimationFrame))
            {
                o->AnimationFrame = 4.0f;           // 0x00467BFB (0x40800000)
            }
            o->LifeTime = 10;                      // 0x00467C05
        }
        else
        {
            o->Alpha = o->Alpha - 0.05f;            // 0x00467C0E..0x00467C1A
        }
        if (SubTypeReg != 1)                        // 0x00467C20 / 0x00467C23
        {
            goto L_004698FA;
        }
        o->HeadAngle[2] = o->HeadAngle[2] + 20.0f;  // 0x00467C29..0x00467C4E
        BeV[0] = 60.0f;                             // 0x00467C3E (0x42700000, S+0x64)
        BeV[1] = 0.0f;                              // 0x00467C46
        BeV[2] = 0.0f;                              // 0x00467C5D
        // 0x00467C51..0x00467C73: FSIN is the instruction; WorldTime * 0.01f -> sin -> * 20 + 30 on a single stack.
        o->Gravity = (float)(sin((double)WorldTime * 0.01f) * 20.0f + 30.0f);
        AngleMatrix(o->HeadAngle, EfMatrix);        // 0x00467C79
        VectorRotate(BeV, EfMatrix, EfRot);         // 0x00467C90
        EfPos[0] = EfRot[0] + o->Owner->Position[0];            // 0x00467C9D..0x00467CB2
        EfPos[1] = EfRot[1] + o->Owner->Position[1];            // 0x00467CB6..0x00467CBD
        Light[0] = 1.0f;                            // 0x00467CCC
        Light[1] = 1.0f;                            // 0x00467CE2
        Light[2] = 1.0f;                            // 0x00467CEA
        EfPos[2] = (float)(((double)EfRot[2] + o->Owner->Position[2]) + o->Gravity);  // 0x00467CC1..0x00467CF2
        CreateParticle(BITMAP_FIRE + 2, EfPos, o->Angle, Light, 10, 2.0f, 0);     // 0x00467CF6
        goto L_004698FA;                            // 0x00467CFE

    L_00467D03:                             // SubType == 0
        // 0x00467D03..0x00467D14: FCOMP 5.0f + TEST AH,1 / JNZ goes to L_00467DF8 with < 5.0 or NaN.
        if (!(o->AnimationFrame < 5.0f || o->AnimationFrame != o->AnimationFrame))
        {
            o->Velocity = 0;                        // 0x00467D1A
            if (rand() % 2 == 0)                    // 0x00467D24..0x00467D35
            {
                EfPos[0] = (float)((double)(rand() % 64 - 32) + o->Position[0]);   // 0x00467D3B..0x00467D5A
                EfPos[1] = (float)((double)(rand() % 64 - 32) + o->Position[1]);   // 0x00467D61..0x00467D80
                Rnd = rand() % 128 + 32;            // 0x00467D87..0x00467D9D
                EfPos[2] = (float)((double)Rnd + o->Position[2]);   // 0x00467DA6 / 0x00467DB6 / 0x00467DC7
                CreateParticle(BITMAP_SMOKE, EfPos, o->Angle, o->Light, 0, 1.0f, 0);   // 0x00467DCE
            }
            // 0x00467DD6..0x00467DF3: FST stores Alpha and the FCOMP compares the extended value with 0.0f;
            // JZ skips when it is neither less nor NaN.
            AlphaX87 = (double)o->Alpha - 0.05f;
            o->Alpha = (float)AlphaX87;
            if (AlphaX87 < 0.0 || AlphaX87 != AlphaX87)
            {
                o->Live = 0;                        // 0x00467DF5
            }
        }
        // L_00467DF8:
        Light[0] = Luminosity * -0.4f;              // 0x00467DF8..0x00467E02
        Light[1] = Luminosity * -0.3f;              // 0x00467E06..0x00467E10
        Light2X87 = Luminosity * -0.2f;             // 0x00467E14..0x00467E18
    L_00467E1E:                                     // also the target of 0x0046597F
        Light[2] = (float)Light2X87;                // 0x00467E1E FSTP [ESP+0x20]
        TerrainLightRange = 2;                      // 0x00467E27 PUSH 2 (and PUSH 0x086CA928 at 0x00467E22)
    L_00467E29:                                     // also the target of 0x004657AD (Range already pushed)
        AddTerrainLight(o->Position[0], o->Position[1], Light, TerrainLightRange, PrimaryTerrainLight);     // 0x00467E36
        goto L_004698FA;                            // 0x00467E3E

    case 0xBF:                              // L_00467E43
        SubTypeReg = o->SubType;            // 0x00467E43 EAX
        if (SubTypeReg == 0 || SubTypeReg == 2)             // 0x00467E48 / 0x00467E4E -> L_00467FC9
        {
            goto L_00467FC9;
        }
        if (SubTypeReg == 4)                // 0x00467E57 -> L_00467FD2
        {
            goto L_00467FD2;
        }
        if (SubTypeReg != 5)                // 0x00467E60 / 0x00467E63
        {
            goto L_004681C8;
        }
        o->Position[2] = o->Position[2] + o->Gravity;     // 0x00467E69..0x00467E7D
        o->Gravity = o->Gravity - 2.0f;                 // 0x00467E80..0x00467E8C
        HeightF = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00467E92 / FSTP S+0x38
        // 0x00467E9B..0x00467EAA: FCOMP + TEST AH,1 / JZ skips; enters with Position[2] < HeightF or NaN.
        if (o->Position[2] < HeightF || o->Position[2] != o->Position[2] || HeightF != HeightF)
        {
            o->Position[2] = o->Position[2] + 10.0f;        // 0x00467EAC..0x00467EBF
            o->Gravity = 10.0f;                           // 0x00467EB5 (0x41200000)
            o->Direction[1] = o->Direction[1] * 0.5f;       // 0x00467EC2..0x00467ECE
            o->Scale = o->Scale * 1.1f;                     // 0x00467ED4..0x00467EDD (0x3F8CCCCD)
        }
        WallX = (int)((double)o->Position[0] * 0.01f);      // 0x00467EE0..0x00467EE9
        WallY = (int)((double)o->Position[1] * 0.01f);      // 0x00467EEE..0x00467EF9
        WallIdx = TERRAIN_INDEX(WallX, WallY);              // 0x00467F00
        if (o->LifeTime != 1)              // 0x00467F05..0x00467F0E
        {
            Wall = TerrainWall[WallIdx];    // 0x00467F10
            if ((Wall & 8) != 8)            // 0x00467F16..0x00467F1C
            {
                goto L_004681C8;
            }
        }
        // L_00467F22:
        o->Position[2] = HeightF;           // 0x00467F33 (raw DWORD of S+0x38)
        EfPos[0] = o->Position[0];          // 0x00467F5F
        EfPos[1] = o->Position[1];          // 0x00467F78
        EfPos[2] = (float)((double)HeightF + 80.0f);        // 0x00467F29 / 0x00467F2D / 0x00467F47
        o->Direction[0] = 0;                // 0x00467F41
        o->Direction[1] = 0;                // 0x00467F4E
        o->Direction[2] = 0;                // 0x00467F54
        CreateParticle(BITMAP_EXPLOTION, EfPos, o->Angle, Light, 0, 1.0f, 0);      // 0x00467F7F
        for (Count = 6; Count != 0; Count--)    // 0x00467F87 MOV EBX,6 .. 0x00467FBF JNZ
        {
            CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);   // 0x00467FB6
        }
        o->Live = 0;                        // 0x00467FC1
        goto L_004681C8;                    // 0x00467FC4

    L_00467FC9:
        if (SubTypeReg != 4)                // 0x00467FC9 / 0x00467FCC
        {
            goto L_00468109;
        }
    L_00467FD2:
        WallX = (int)((double)o->Position[0] * 0.01f);      // 0x00467FD2..0x00467FDE
        WallY = (int)((double)o->Position[1] * 0.01f);      // 0x00467FE3..0x00467FEE
        Wall = TerrainWall[TERRAIN_INDEX(WallX, WallY)];    // 0x00467FF5 / 0x00467FFA
        if ((Wall & 8) == 8)                // 0x00468003..0x00468009
        {
            // L_004680F0: FCOMP -200.0f + TEST AH,1 / JZ skips; enters with Position[2] < -200.0 or NaN.
            if (o->Position[2] < -200.0f || o->Position[2] != o->Position[2])
            {
                Height = o->Position[2];    // 0x00468104 FLD (ST0 continues to L_0046812A)
                goto L_0046812A;
            }
            goto L_004681C8;
        }
        HeightF = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00468017 / FSTP S+0x3C
        // 0x00468020..0x0046802F: FCOMP + TEST AH,1 / JZ skips the opening; enters with < or NaN.
        if (!(o->Position[2] < HeightF || o->Position[2] != o->Position[2] || HeightF != HeightF))
        {
            goto L_004681C8;
        }
        TmpInt = rand() % 4 - 4;            // 0x00468035..0x00468046
        EarthQuake = (float)((double)TmpInt * 0.1f);        // 0x0046804B..0x00468059
        for (Offset = 0; Offset < 400 * 0x394; Offset += 0x394)     // 0x00468049 XOR EDI,EDI .. 0x004680DE / 0x004680E4
        {
            CharPtr = (OBJECT*)((BYTE*)CharactersClient + Offset);  // 0x0046805F / 0x0046806C (Object at the start of CHARACTER)
            DeltaX = o->Position[0] - CharPtr->Position[0];         // 0x00468065..0x00468071 (FSTP float S+0x38)
            DeltaY = o->Position[1] - CharPtr->Position[1];         // 0x00468075..0x0046807D (FSTP float S+0x24)
            if (CharPtr->Live != 0 && CharPtr->Visible != 0 && CharPtr != (OBJECT*)Hero &&
                *((BYTE*)CharPtr + 0x2FD) == 0)                     // 0x0046807B..0x0046809D
            {
                // 0x0046809F..0x004680BE: FSQRT as an instruction; FCOMP 200.0f + TEST AH,0x41 / JZ skips only
                // with > 200 (ordered): enters with <= 200 or NaN.
                Dist = sqrt((double)DeltaY * DeltaY + (double)DeltaX * DeltaX);
                if (!(Dist > 200.0f))
                {
                    if (CharPtr->Type == 0x186)                     // 0x004680C0 CMP word [ECX+2],BX (EBX = 0x186)
                    {
                        SetAction(CharPtr, 0x82);                   // 0x004680C6 / 0x004680D0
                    }
                    else
                    {
                        SetAction(CharPtr, 5);                      // 0x004680CD / 0x004680D0
                    }
                }
            }
        }
        Height = HeightF;                   // 0x004680EA FLD [S+0x3C] (ST0 continues to L_0046812A)
        goto L_0046812A;                    // 0x004680EE

    L_00468109:
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00468114
        // 0x00468119: FCOM Position[2] + TEST AH,0x41 / JNZ 0x004681C6 skips with <=, == or NaN.
        if (!(Height > o->Position[2]))
        {
            goto L_004681C8;
        }
    L_0046812A:                             // Height = ST0 (double)
        o->Position[2] = (float)Height;     // 0x00468130 FST
        EfPos[0] = o->Position[0];          // 0x0046813B
        EfPos[1] = o->Position[1];          // 0x00468178
        EfPos[2] = (float)(Height + 80.0f); // 0x00468133 / 0x00468152
        o->Direction[0] = 0;                // 0x0046814C
        o->Direction[1] = 0;                // 0x00468159
        o->Direction[2] = 0;                // 0x0046815F
        CreateParticle(BITMAP_EXPLOTION, EfPos, o->Angle, Light, 0, 1.0f, 0);      // 0x0046817F
        for (Count = 6; Count != 0; Count--)    // 0x00468187 MOV EBX,6 .. 0x004681BF JNZ
        {
            CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);   // 0x004681B6
        }
        o->Live = 0;                        // 0x004681C1
    L_004681C8:
        SubTypeReg = o->SubType;            // 0x004681C8
        if (SubTypeReg == 5)                // 0x004681CB / 0x004681CE
        {
            Light[0] = Luminosity;          // 0x004681ED (raw DWORD)
            Light[1] = Luminosity * 0.1f;   // 0x004681D0..0x004681F5
            o->HiddenMesh = 0;              // 0x004681FE
            o->BlendMeshLight = 0;          // 0x00468201
            Light[2] = 0.0f;                // 0x00468204
            AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00468208
            if (rand() % 5 == 0)            // 0x00468210..0x0046821F
            {
                goto L_004698FA;
            }
            CreateParticle(BITMAP_POUNDING_BALL, o->Position, o->Angle, Light, 0, 1.0f, 0);    // 0x0046823B
            goto L_004698FA;                // 0x00468243
        }
        if (SubTypeReg != 3)                // 0x00468248 / 0x0046824B
        {
            if (SubTypeReg == 0)            // 0x004682BA..0x004682BE
            {
                TmpInt = rand() % 4 + 4;    // 0x004682C0..0x004682D1
                o->BlendMeshLight = (float)((double)TmpInt * 0.1f);     // 0x004682D8..0x004682E2
                goto L_00468255;
            }
        }
        o->HiddenMesh = 0;                  // 0x0046824F / 0x00468252
        o->BlendMeshLight = 0;              // 0x00468252
    L_00468255:
        Light[0] = Luminosity;              // 0x00468272 (raw DWORD)
        Light[1] = Luminosity * 0.1f;       // 0x00468255..0x0046827A
        Light[2] = 0.0f;                    // 0x00468281
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00468289
        if (o->SubType != 3)                // 0x0046828E..0x00468297
        {
            CreateParticle(BITMAP_FIRE, o->Position, o->Angle, Light, 5, 1.0f, 0);    // 0x004682B0
            goto L_00468443;                // 0x004682B5
        }
        // L_004682EA: the 1st argument of GetMagicScrew is Index * 5371 (LEA / SHL arithmetic at 0x004682F7..0x0046830F)
        GetMagicScrew(Index * 5371, MagicV, 1.0f);          // 0x00468313
        MagicP[1] = o->Position[1];         // 0x0046832B
        MagicP[2] = o->Position[2];         // 0x00468332
        MagicV[0] = MagicV[0] * 50.0f;      // 0x00468318..0x00468340
        MagicV[1] = MagicV[1] * 50.0f;      // 0x00468347..0x00468371
        MagicA[0] = 0.0f;                   // 0x00468361
        MagicA[1] = 0.0f;                   // 0x00468369
        MagicA[2] = 0.0f;                   // 0x00468385
        MagicV[2] = MagicV[2] * 50.0f;      // 0x00468378..0x004683A5
        Light[0] = 1.0f;                    // 0x0046838D
        Light[1] = 1.0f;                    // 0x00468395
        Light[2] = 1.0f;                    // 0x0046839D
        MagicP[0] = o->Position[0] + MagicV[0];             // 0x004683AC..0x004683B5
        MagicP[1] = MagicP[1] + MagicV[1];                  // 0x004683BC..0x004683CA
        MagicP[2] = MagicP[2] + MagicV[2];                  // 0x004683D1..0x004683DF
        CreateParticle(BITMAP_FIRE, MagicP, MagicA, Light, 8, o->Scale * 2.5f, 0);    // 0x004683E6..0x004683FC
        SpriteRot = (float)(rand() % 360);  // 0x00468405..0x00468426
        SpriteScale = o->Scale * 3.0f;      // 0x00468429..0x00468435
        CreateSprite(BITMAP_SHINY + 1, MagicP, SpriteScale, Light, 0, SpriteRot, 0);   // 0x0046843E
    L_00468443:
        if (o->SubType == 1)                // 0x00468443..0x0046844C
        {
            CheckTargetRange(o);            // 0x00468453
        }
        goto L_004698FA;                    // 0x0046845B

    case 0x109:                             // L_00468460
        if ((o->Owner->ViewSkillState & 0x20) != 0x20)           // 0x00468460..0x0046846F
        {
            goto L_00468F73;
        }
        if (o->Owner->Live == 0)            // 0x00468475 / 0x00468478
        {
            goto L_00468F73;
        }
        if (LifeTime <= 50)                 // 0x0046847E / 0x00468481 JLE
        {
            goto L_004698FA;
        }
        for (Count = 3; Count != 0; Count--)    // 0x0046848D MOV EDI,3 .. 0x00468542 / 0x00468543
        {
            EfPos[0] = (float)(rand() % 40 - 20);           // 0x00468492..0x004684AA
            EfPos[1] = (float)(rand() % 40 - 20);           // 0x004684AE..0x004684C6
            EfPos[2] = (float)(rand() % 100);               // 0x004684CA..0x004684EF
            EfAng[0] = 0.0f;                                // 0x004684D5
            EfAng[1] = 0.0f;                                // 0x004684DF
            EfAng[2] = (float)(rand() % 360);               // 0x004684F3..0x0046851C
            CreateEffect(MODEL_BIG_STONE1 + rand() % 2, EfPos, EfAng, o->Light, 5, o, -1, 0, 0);    // 0x0046853A
        }
        goto L_004698FA;                    // 0x00468549

    case 0x106:                             // L_0046854E
    case 0x107:
        o->Position[0] = o->Direction[0] + o->Position[0];  // 0x0046854E..0x0046855B
        o->Position[1] = o->Position[1] + o->Direction[1];  // 0x0046855E..0x00468567
        o->Position[2] = o->Direction[2] + o->Position[2];  // 0x0046856A..0x00468573
        // 0x00468576..0x004685AE: Direction * 0.9f; the extended ST0 of the first FST stays on the stack.
        DirX87 = (double)o->Direction[0] * 0.9f;
        o->Direction[0] = (float)DirX87;
        DirTmp1 = o->Direction[1] * 0.9f;                   // S+0x38
        o->Direction[1] = DirTmp1;
        DirTmp2 = o->Direction[2] * 0.9f;                   // S+0x3C
        o->Direction[2] = DirTmp2;
        o->Position[2] = o->Position[2] + o->Gravity;     // 0x004685B4..0x004685BD
        if (o->SubType == 1)                // 0x004685C0 JNZ (flags of the CMP at 0x00468557)
        {
            o->Direction[0] = (float)(DirX87 * 1.1f);       // 0x004685C2 / 0x004685C8
            o->Direction[1] = DirTmp1 * 1.1f;               // 0x004685CE..0x004685D8
            o->Direction[2] = DirTmp2 * 1.1f;               // 0x004685DE..0x004685E8
        }
        o->Gravity = o->Gravity - 4.0f;                 // 0x004685F2..0x00468606
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x0046860C
        // 0x00468611: FCOM Position[2] + TEST AH,0x41 / JNZ 0x00468732 skips with <=, == or NaN.
        if (!(Height > o->Position[2]))
        {
            goto L_00468732;
        }
        o->Position[2] = (float)Height;     // 0x00468622
        D8Mul = (double)o->Gravity * -0.5f;               // 0x00468625..0x0046862B
        goto L_00468715;                    // 0x00468631

    case 0x104:                             // L_00468636
    case 0x105:
        o->Position[0] = o->Direction[0] + o->Position[0];  // 0x00468636..0x00468643
        o->Position[1] = o->Position[1] + o->Direction[1];  // 0x00468646..0x0046864F
        o->Position[2] = o->Direction[2] + o->Position[2];  // 0x00468652..0x0046865B
        DirX87 = (double)o->Direction[0] * 0.9f;            // 0x0046865E..0x0046866A
        o->Direction[0] = (float)DirX87;
        DirTmp1 = o->Direction[1] * 0.9f;                   // 0x00468670..0x00468680
        o->Direction[1] = DirTmp1;
        DirTmp2 = o->Direction[2] * 0.9f;                   // 0x00468686..0x00468696
        o->Direction[2] = DirTmp2;
        o->Position[2] = o->Position[2] + o->Gravity;     // 0x0046869C..0x004686A5
        if (o->SubType == 1)                // 0x004686A8 JNZ
        {
            o->Direction[0] = (float)(DirX87 * 1.1f);       // 0x004686AA / 0x004686B0
            o->Direction[1] = DirTmp1 * 1.1f;               // 0x004686B6..0x004686C0
            o->Direction[2] = DirTmp2 * 1.1f;               // 0x004686C6..0x004686D0
        }
        o->Gravity = o->Gravity - 3.0f;                 // 0x004686DA..0x004686EE
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x004686F4
        if (!(Height > o->Position[2]))     // 0x004686F9..0x00468704 (JNZ 0x00468732)
        {
            goto L_00468732;
        }
        o->Position[2] = (float)Height;     // 0x00468706
        D8Mul = (double)o->Gravity * -0.2f;               // 0x00468709..0x0046870F
    L_00468715:
        o->Gravity = (float)D8Mul;        // 0x00468715
        o->LifeTime = o->LifeTime + -5;   // 0x0046872A / 0x0046872D
        AngleScale = (double)o->Scale * 128.0f;             // 0x00468721..0x00468724
        goto L_00468740;                    // 0x00468730
    L_00468732:
        AngleScale = (double)o->Scale * 16.0f;              // 0x00468734..0x00468737
    L_00468740:
        o->Angle[0] = (float)((double)o->Angle[0] - AngleScale);    // 0x00468740 FSUBR [EDI] / 0x00468742
        if (rand() % 10 != 0)               // 0x00468744..0x00468753
        {
            goto L_004698FA;
        }
        // 0x00468759..0x00468770: the position is S+0x2C, which NO branch of this case stores (stack garbage:
        // original bug, preserved). EfPos has no initializer on purpose (runtime_checks off).
        CreateParticle(BITMAP_SMOKE + 1, EfPos, o->Angle, Light, 0, 1.0f, 0);
        goto L_004698FA;                    // 0x00468778

    L_0046877D:                             // Type == 0x1F0 (from 0x00465576)
        SubTypeReg = o->SubType;            // 0x0046877D
        if (SubTypeReg == 1)                // 0x00468780 / 0x00468783
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 12, o, 100.0f, -1, 0);   // 0x0046879E
            goto L_004698FA;                // 0x004687A6
        }
        if (SubTypeReg != 0)                // 0x004687AB CMP EAX,EBP (EBP = 0) / 0x004687AD
        {
            goto L_004698FA;
        }
        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 4, o, 50.0f, -1, 0);     // 0x004687CC
        goto L_004698FA;                    // 0x004687D4

    case 0xE4:                              // L_00469AB9
    case 0xE5:
    case 0xE6:
        // 0x00469ABF..0x00469B07: (int)Position[1] / 100 and (int)Position[0] / 100 (the division by
        // 100 comes from the VC6 IMUL 0x51EB851F / SAR 5 / SHR 0x1F; in C it is plain `/ 100`).
        WallY = (int)o->Position[1] / 100;
        WallX = (int)o->Position[0] / 100;
        Wall = TerrainWall[TERRAIN_INDEX(WallX, WallY)];    // 0x00469AF3 / 0x00469AF8
        if ((Wall & 8) != 8)                // 0x00469B01..0x00469B07
        {
            Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x00469B14
            // 0x00469B19: FCOM Position[2] + TEST AH,0x41 / JNZ 0x00469B93 skips with <=, == or NaN.
            if (Height > o->Position[2])
            {
                o->Position[2] = (float)Height;                 // 0x00469B26
                o->Live = 0;                                    // 0x00469B29
                TmpInt = rand() % 8 - 8;                        // 0x00469B2C..0x00469B3D (signed remainder by 8)
                EarthQuake = (float)((double)TmpInt * 0.1f);    // 0x00469B4F..0x00469B59
                for (Count = 5; Count != 0; Count--)            // 0x00469B4A MOV EBP,5 .. 0x00469B8E / 0x00469B8F
                {
                    CreateEffect(MODEL_BIG_METEO1 + 3 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);   // 0x00469B86
                }
            }
        }
        // L_00469B95 (does not go through L_004698FA: exits directly, 0x00469BEF..0x00469BF9):
        o->Position[0] = o->Direction[0] + o->Position[0];      // 0x00469B95..0x00469BB0
        o->Position[1] = o->Direction[1] + o->Position[1];      // 0x00469BB2..0x00469BC2
        o->Position[2] = o->Direction[2] + o->Position[2];      // 0x00469BC8..0x00469BD1
        o->Angle[0] = (float)((double)10.0f / o->Scale + o->Angle[0]);  // 0x00469BD7..0x00469BE5 (FDIV / FADD / FSTP)
        CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 3, 1.0f, 0);    // 0x00469BE7
        return;                             // 0x00469BF9

    default:                                // Type < 0xBE, 0x10A..0x1EF and the Types without action: JA / table -> L_004698FA
        goto L_004698FA;
    }

L_004687D9:                                 // Type > 0x1F0 (from 0x00465570): comparison tree
    // 0x004687D9..0x0046881A: Type > 0x4B0 -> L_00468F46 (table 0x00469D54); 0x4B0 -> L_00468DF9;
    // > 0x498 -> L_00468C40 (table 0x00469D1C); 0x498 -> L_00468BB9; > 0x47E -> L_00468B4E (only 0x490);
    // 0x47E -> L_00468A05; 0x1F1 -> L_004688FE; 0x238 -> L_00468820; the rest goes to L_004698FA. Each
    // target (and each entry of the two tables, checked against the bytes of main.exe) becomes a case.
    switch (Type)
    {
    case 0x238:                             // L_00468820
        Height = RequestTerrainHeight(o->Position[0], o->Position[1]);  // 0x0046882B
        // 0x00468830: FCOMP Position[2] + TEST AH,0x41 / JNZ 0x004688B9 skips with <=, == or NaN.
        if (Height > o->Position[2])
        {
            EfPos[0] = o->Position[0];                      // 0x00468857
            EfPos[1] = o->Position[1];                      // 0x00468870
            EfPos[2] = (float)((double)o->Position[2] + 80.0f);     // 0x0046883D / 0x0046884D / 0x00468865
            CreateParticle(BITMAP_EXPLOTION, EfPos, o->Angle, Light, 0, 1.0f, 0);  // 0x00468874
            for (Count = 6; Count != 0; Count--)            // 0x0046887C MOV EBX,6 .. 0x004688B4 JNZ
            {
                CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);   // 0x004688AB
            }
            o->Live = 0;                                    // 0x004688B6
        }
        // L_004688B9:
        Light[2] = Luminosity;                              // 0x004688D3 (raw DWORD)
        Light[0] = Luminosity * 0.2f;                       // 0x004688B9..0x004688DA
        Light[1] = Luminosity * 0.4f;                       // 0x004688DE..0x004688ED
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x004688F1
        goto L_004698FA;                    // 0x004688F9

    case 0x1F1:                             // L_004688FE
        EfV2[0] = 0.0f;                     // 0x004688FE (S+0x110)
        EfV2[1] = -100.0f;                  // 0x00468909 (0xC2C80000)
        EfV2[2] = 0.0f;                     // 0x00468914
        for (Count = 3; Count != 0; Count--)    // 0x00468922 MOV EBP,3 .. 0x004689F9 DEC / JNZ
        {
            EfAng[0] = (float)(rand() % 90);                // 0x00468927..0x00468947
            EfAng[1] = 0.0f;                                // 0x00468932
            EfAng[2] = (float)(rand() % 360);               // 0x0046894E..0x00468973
            AngleMatrix(EfAng, EfMatrix);                   // 0x0046897A
            VectorRotate(EfV2, EfMatrix, EfRot);            // 0x00468997
            EfRot[0] = o->Position[0] - EfRot[0];           // 0x0046899C..0x004689B9
            EfRot[1] = o->Position[1] - EfRot[1];           // 0x004689C0..0x004689D9
            EfRot[2] = o->Position[2] - EfRot[2];           // 0x004689E0..0x004689EA
            CreateJoint(BITMAP_JOINT_HEALING, EfRot, o->Position, EfAng, 6, 0, 5.0f, -1, 0);   // 0x004689F1
        }
        goto L_004698FA;                    // 0x00468A00

    case 0x47E:                             // L_00468A05
        SubTypeReg = o->SubType;            // 0x00468A05
        if (SubTypeReg == 0)                // 0x00468A08 CMP EAX,EBP (EBP = 0)
        {
            o->Position[0] = o->Direction[0] + o->Position[0];  // 0x00468A0C..0x00468A25
            o->Position[1] = o->Direction[1] + o->Position[1];  // 0x00468A27..0x00468A3B
            o->Position[2] = o->Direction[2] + o->Position[2];  // 0x00468A3E..0x00468A47
            o->Direction[2] = o->Direction[2] - 0.01f;          // 0x00468A4A..0x00468A56
            CreateParticle(BITMAP_LIGHT, o->Position, o->Angle, o->Light, 1, o->Scale, 0);     // 0x00468A5C
            // 0x00468A61..0x00468A75: FCOMP -2.0f + TEST AH,1 / JZ: zeroes with Direction[2] < -2.0 or NaN.
            if (o->Direction[2] < -2.0f || o->Direction[2] != o->Direction[2])
            {
                o->LifeTime = 0;           // 0x00468A7B (EBP)
            }
            goto L_004698FA;                // 0x00468A7E
        }
        if (SubTypeReg != 1)                // 0x00468A83 / 0x00468A86
        {
            goto L_004698FA;
        }
        if (o->Owner != NULL && o->Owner->Live == 1 && (o->Owner->ViewSkillState & 0x10) == 0x10)   // 0x00468A8C..0x00468AA4
        {
            o->LifeTime = 10;              // 0x00468AA6
        }
        else
        {
            o->LifeTime = 0;               // 0x00468AAF (EBP)
        }
        Light[0] = 1.0f;                    // 0x00468AB2
        Light[1] = 0.5f;                    // 0x00468ABA (0x3F000000)
        Light[2] = 0.1f;                    // 0x00468AC2 (0x3DCCCCCD)
        Rnd = rand() % 7;                   // 0x00468ACA..0x00468AD8 (EDI)
        // 0x00468AE6 / 0x00468B20: byte table at 0x00554B9C read directly and backwards (0x00554BA3 - i;
        // with i = 0 it reads the next byte of the table, 0: read past the end preserved).
        // 0x00468AEC..0x00468B09: the Angle and the S+0x58, which no branch of this case stores (stack garbage:
        // original bug, preserved; EfAng has no initializer, runtime_checks off).
        SpriteScale = (float)s_ParticleTab[Rnd];            // 0x00468AE6 / 0x00468AF8..0x00468AFF
        CreateParticle(BITMAP_LIGHT, o->Position, EfAng, Light, 4, SpriteScale, o->Owner);     // 0x00468B09
        SpriteScale = (float)s_ParticleTab[7 - Rnd];        // 0x00468B14..0x00468B34
        CreateParticle(BITMAP_LIGHT, o->Position, EfAng, Light, 4, SpriteScale, o->Owner);     // 0x00468B41
        goto L_004698FA;                    // 0x00468B49

    case 0x490:                             // L_00468B4E
        if (LifeTime != 30)                 // 0x00468B59 / 0x00468B5C
        {
            goto L_004698FA;
        }
        EfPos[0] = o->Position[0];          // 0x00468B62 / 0x00468B6E
        EfPos[1] = o->Position[1];          // 0x00468B65 / 0x00468B79
        EfPos[2] = o->Position[2] + 100.0f; // 0x00468B7D / 0x00468B8D / 0x00468BA1
        // 0x00468B68 / 0x00468B72: CL / DX are partial writes; the callee reads SkillIndex and PKKey as
        // WORD / short: passes the correct value.
        CreateJoint(BITMAP_JOINT_FORCE, EfPos, EfPos, o->HeadAngle, 0, o->Owner, 150.0f, o->PKKey, (WORD)o->Unknown85);  // 0x00468BAC
        goto L_004698FA;                    // 0x00468BB4

    case 0x498:                             // L_00468BB9
        // 0x00468BB9..0x00468BEB: the same ST0 (LifeTime * 0.1f) in Light[0..2] (FST, FST, FSTP).
        Light[0] = (float)((double)LifeTime * 0.1f);
        Light[1] = (float)((double)LifeTime * 0.1f);
        Light[2] = (float)((double)LifeTime * 0.1f);
        EfPos[0] = o->Position[0];          // 0x00468BC6 (S+0xDC)
        EfPos[1] = o->Position[1];          // 0x00468BD3
        EfPos[2] = o->Position[2];          // 0x00468BDA
        for (Count = 0; Count < 0x12; Count++)  // 0x00468BE1 XOR EDI,EDI .. 0x00468C36 / 0x00468C39 JL
        {
            EfPos[2] = EfPos[2] + 24.0f;    // 0x00468BEF..0x00468C00
            CreateParticle(BITMAP_SPARK + 1, EfPos, o->Angle, Light, 1, (Count == 0) ? 12.0f : 6.0f, 0);   // 0x00468C2D
        }
        goto L_004698FA;                    // 0x00468C3B

    case 0x4AB:                             // L_00468C5D
        CreateParticle(BITMAP_FIRE, o->Position, o->Angle, Light, 9, 1.0f, o->Owner);     // 0x00468C7D
        goto L_004698FA;                    // 0x00468C85

    case 0x4AC:                             // L_00468C8A
        Light[0] = 1.0f;                    // 0x00468CA4 (S+0x18..)
        Light[1] = 1.0f;
        Light[2] = 1.0f;
        CreateParticle(BITMAP_FIRE + 1, o->Position, o->Angle, Light, 1, 1.0f, 0);    // 0x00468CBC
        Light[2] = Luminosity * 0.3f;       // 0x00468CE5..0x00468CF4
        Light[0] = Luminosity;              // 0x00468CDB (raw DWORD)
        Light[1] = Luminosity * 0.6f;       // 0x00468CC1..0x00468CE1
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00468CF8
        goto L_004698FA;                    // 0x00468D00

    case 0x49C:                             // L_00468D05
        Luminosity = (float)((double)LifeTime * 0.2f);      // 0x00468D05..0x00468D14 (FSTP S+0x14)
        if (o->SubType == 0)                // 0x00468D0C..0x00468D18
        {
            Light[0] = Luminosity;          // 0x00468D37..0x00468D43 (DWORDs)
            Light[1] = Luminosity;
            Light[2] = Luminosity;
        }
        else if (o->SubType == 1)           // 0x00468D1A / 0x00468D1B
        {
            Light[0] = 1.0f;                // 0x00468D1D
            Light[1] = 0.8f;                // 0x00468D25 (0x3F4CCCCD)
            Light[2] = 0.2f;                // 0x00468D2D (0x3E4CCCCD)
        }
        CreateParticle(BITMAP_ENERGY, o->Position, o->Angle, Light, 0, 1.0f, 0);   // 0x00468D66
        CreateParticle(BITMAP_SPARK + 1, o->Position, o->Angle, Light, 0, 4.0f, 0);    // 0x00468D80
        Light[2] = Luminosity;              // 0x00468D9F (raw DWORD)
        Light[0] = Luminosity * 0.2f;       // 0x00468D85..0x00468DA5
        Light[1] = Luminosity * 0.4f;       // 0x00468DA9..0x00468DB8
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00468DBC
        CheckTargetRange(o);                // 0x00468DC5
        goto L_004698FA;                    // 0x00468DCD

    case 0x4A7:                             // L_00468DD2
        // 0x00468DD2..0x00468DF4: ST0 = LifeTime * 0.2f continues (FLD ST0) to the three uses and the FSTP of L_00467E1E.
        Light2X87 = (double)LifeTime * 0.2f;
        Light[0] = (float)(Light2X87 * 0.2f);               // 0x00468DDC..0x00468DE4
        Light[1] = (float)(Light2X87 * 0.5f);               // 0x00468DE8..0x00468DF0
        goto L_00467E1E;                    // 0x00468DF4

    case 0x4B0:                             // L_00468DF9
        if (rand() % 8 == 0)                // 0x00468DF9..0x00468E0A
        {
            CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);   // 0x00468E38
        }
        for (Count = 6; Count != 0; Count--)    // 0x00468E46 MOV EBP,6 .. 0x00468EB8 / 0x00468EB9 JNZ
        {
            EfPos[0] = (float)(rand() % 50 - 25);           // 0x00468E4B..0x00468E63
            Rnd = rand() % 50 - 25;                         // 0x00468E67..0x00468E8D
            EfPos[2] = o->Position[2];                      // 0x00468E94 / 0x00468EA1 (raw DWORD)
            EfPos[0] = EfPos[0] + o->Position[0];           // 0x00468E9B..0x00468EA5
            EfPos[1] = (float)((double)Rnd + o->Position[1]);   // 0x00468E97 FILD / 0x00468EA9 / 0x00468EAC
            CreateParticle(BITMAP_FLAME, EfPos, o->Angle, Light, 0, 1.0f, 0);  // 0x00468EB0
        }
        Light[0] = Luminosity;              // 0x00468ED5 (raw DWORD)
        Light[1] = Luminosity * 0.4f;       // 0x00468EBB..0x00468EDE
        Light[2] = 0.0f;                    // 0x00468EE4
        AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);     // 0x00468EEC
        if (o->Owner != (OBJECT*)Hero)      // 0x00468EF1..0x00468F02
        {
            goto L_004698FA;
        }
        if (o->LifeTime % 20 != 0)         // 0x00468F08..0x00468F15 (signed IDIV)
        {
            goto L_004698FA;
        }
        AttackCharacterRange(o->Unknown85, o->Position, 150.0f, o->Weapon, o->PKKey);   // 0x00468F39
        goto L_004698FA;                    // 0x00468F41

    case 0x4FA:                             // L_00468F65 (0x00468F46: Type - 0x4DF, tabela 0x00469D54)
        if (o->Owner->Live == 0)            // 0x00468F65..0x00468F6E
        {
            o->LifeTime = 0;               // 0x00468F70 (EBP)
            goto L_00468F73;
        }
        // 0x00468F7B..0x00468F87: unsigned SubType > 3 goes to the end; table 0x00469E0C: 0 -> L_00468F8E,
        // 1 and 3 -> L_00468F9F, 2 -> L_004690EF.
        if ((unsigned int)o->SubType > 3)
        {
            goto L_004698FA;
        }
        if (o->SubType == 2)
        {
            // L_004690EF: ST0 = LifeTime * 0.1f stored three times (FST, FST, FSTP).
            LightPair[0][0] = (float)((double)LifeTime * 0.1f);
            LightPair[0][1] = (float)((double)LifeTime * 0.1f);
            LightPair[0][2] = (float)((double)LifeTime * 0.1f);
            CreateSprite(BITMAP_SKULL, o->Position, 1.5f, LightPair[0], o->Owner, 0, 0);   // 0x00469127
            goto L_004698FA;                // 0x0046912F
        }
        if (o->SubType == 0)                // L_00468F8E
        {
            if ((o->ViewSkillState & 0x40) == 0x40)              // 0x00468F8E..0x00468F96
            {
                o->LifeTime = 10;          // 0x00468F98
            }
        }
        // L_00468F9F:
        for (Count = 0; Count < 3; Count++)                 // 0x00468F9F XOR EDI,EDI .. 0x004690DD / 0x004690E4
        {
            IdxF = (float)Count;            // 0x00468FA8..0x00468FB2 (FSTP float S+0x24)
            // 0x00468FB6..0x00468FCD: ST0 = LifeTime * 0.17f + IdxF * 2.0943952f; with SubType == 3 the FCHS inverts.
            AngleSum = (double)o->LifeTime * 0.17f + (double)IdxF * 2.0943951606750488f;
            if (o->SubType == 3)            // 0x00468FCB JNZ skips the FCHS
            {
                AngleSum = -AngleSum;
            }
            // 0x00468FCF..0x00468FFE: sin(IdxF * 15.37f + WorldTime * 0.0031f) * 20.0f + 50.0f (FSIN on the stack), stored in S+0x24.
            RadiusF = (float)(sin((double)IdxF * 15.369999885559082 + (double)WorldTime * 0.0031f) * 20.0f + 50.0f);
            // 0x00469002..0x00469024: FSIN / FCOS over AngleSum still on the stack.
            EfPos[0] = (float)(sin(AngleSum) * RadiusF + o->Owner->Position[0]);        // 0x0046900D
            EfPos[1] = (float)(cos(AngleSum) * RadiusF + o->Owner->Position[1]);       // 0x0046901D
            // 0x00469024..0x00469043: 200.0f (SubType != 3) or 250.0f (== 3) * owner's Scale + owner's Position[2].
            if (o->SubType == 3)
            {
                EfPos[2] = (float)((double)250.0f * o->Owner->Scale + o->Owner->Position[2]);
            }
            else
            {
                EfPos[2] = (float)((double)200.0f * o->Owner->Scale + o->Owner->Position[2]);
            }
            LightArr[0][0] = 0.65f;         // 0x0046904B (0x3F266666) .. 0x00469079
            LightArr[0][1] = 0.65f;
            LightArr[0][2] = 0.65f;
            LightArr[1][0] = 0.1f;          // 0x0046908C (0x3DCCCCCD)
            LightArr[1][1] = 1.0f;          // 0x00469097
            LightArr[1][2] = 1.0f;          // 0x004690A2
            CreateParticle(BITMAP_FLAME, EfPos, o->Angle, LightArr[o->SubType == 3 ? 1 : 0], 5, 0.4f, 0);  // 0x004690AD (SETZ)
            CreateSprite(BITMAP_SKULL, EfPos, 1.0f, Light, o->Owner, 0, 0);    // 0x004690D4 (Light = S+0x18)
        }
        goto L_004698FA;                    // 0x004690EA

    case 0x4F0:                             // L_00469134
    case 0x4F1:
        if (o->SubType < 1)                 // 0x00469134..0x0046913A
        {
            goto L_004698FA;
        }
        if (o->SubType == 4)                // 0x00469140 / 0x00469143
        {
            goto L_004698FA;
        }
        EmitBuffSparkJointsPerTick(o);                    // 0x0046914A
        goto L_004698FA;                    // 0x00469152

    case 0x4F3:                             // L_00469157
        if (o->SubType == 1)                // 0x00469157 / 0x0046915B
        {
            // 0x0046915D..0x004691C2: the owner's BMD (Models + Type * 188), BodyOrigin = StartPosition, and the
            // TransformPosition (thiscall) with the bone 33 matrix (+0x630).
            EfV[0] = 0.0f;                  // 0x00469169
            EfV[1] = 0.0f;                  // 0x00469171
            EfV[2] = 10.0f;                 // 0x0046917C (0x41200000)
            Models[o->Owner->Type].BodyOrigin[0] = o->StartPosition[0];    // 0x004691A3
            Models[o->Owner->Type].BodyOrigin[1] = o->StartPosition[1];    // 0x004691AC
            Models[o->Owner->Type].BodyOrigin[2] = o->StartPosition[2];    // 0x004691B5
            Models[o->Owner->Type].TransformPosition(o->Owner->BoneTransform[33], EfV, o->Position, true);  // 0x004691C2
        }
        for (Count = 3; Count != 0; Count--)    // 0x004691CA MOV EBP,3 .. 0x004693E8 / 0x004693E9
        {
            EfV[0] = 0.0f;                  // 0x004691D4 (S+0x64)
            EfV[1] = 120.0f;                // 0x004691DC (0x42F00000)
            EfV[2] = 0.0f;                  // 0x004691E4
            EfAng[1] = 0.0f;                // 0x004691F7
            EfAng[0] = (float)(rand() % 360);   // 0x004691EC..0x00469209
            EfAng[2] = (float)(rand() % 360);   // 0x0046920D..0x0046922F
            AngleMatrix(EfAng, EfMatrix);   // 0x00469233
            VectorRotate(EfV, EfMatrix, EfRot);     // 0x0046924A
            EfPos[0] = EfRot[0] + o->Position[0];   // 0x0046924F..0x0046925D
            EfPos[1] = EfRot[1] + o->Position[1];   // 0x00469261..0x00469268
            EfPos[2] = EfRot[2] + o->Position[2];   // 0x0046926C..0x00469273
            if (o->SubType == 1)            // 0x00469255 / 0x0046925B CMP EAX,EBX (EBX = 1) / 0x00469277 JNZ
            {
                if (o->LifeTime % 2 == 0)  // 0x0046927D..0x0046928D (signed remainder)
                {
                    CreateJoint(BITMAP_JOINT_THUNDER, EfPos, o->Position, EfAng, 3, 0, 10.0f, 10, 10);     // 0x004692AC
                }
                else
                {
                    CreateParticle(BITMAP_SPARK + 1, EfPos, EfAng, Light, 2, (float)((double)(rand() % 50 + 10) * 0.01f), o);  // 0x004692EF
                }
                SpriteRot = (float)(rand() % 360);                  // 0x004692F9..0x00469315
                SpriteScale = (float)((double)(rand() % 8 + 8) * 0.2f);     // 0x0046931A..0x00469337
                CreateSprite(BITMAP_SHINY + 1, o->Position, SpriteScale, o->Light, o, SpriteRot, 0);   // 0x00469346
            }
            else
            {
                SpriteRot = (float)(rand() % 360);                  // 0x00469352..0x0046936E
                SpriteScale = (float)((double)(rand() % 8 + 8) * 0.3f);     // 0x00469373..0x00469390
                CreateSprite(BITMAP_SHINY + 1, o->Position, SpriteScale, o->Light, o, SpriteRot, 0);   // 0x0046939F
                CreateParticle(BITMAP_SPARK + 1, EfPos, EfAng, Light, 2, (float)((double)(rand() % 50 + 10) * 0.01f), o);  // 0x004693E0
            }
        }
        goto L_004698FA;                    // 0x004693EF

    case 0x4E0:                             // L_004693F4
        if (LifeTime % 5 != 0)              // 0x004693F4..0x00469400 (signed IDIV)
        {
            goto L_004698FA;
        }
        if (rand() % 3 != 0)                // 0x00469406..0x00469415
        {
            goto L_004698FA;
        }
        CreateEffect(0x4DF, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);  // 0x00469435
        goto L_004698FA;                    // 0x0046943D

    case 0x4DF:                             // L_00469442
        if (LifeTime == 1)                  // 0x00469442 / 0x00469445
        {
            Rnd = rand() % 30;              // 0x0046944B..0x00469458 (EBP)
            Light[0] = (float)((double)(rand() % 3) * 0.3f + 0.4f);     // 0x0046945A..0x0046947B
            TmpInt = rand() % 4;            // 0x0046947F..0x00469490 (signed remainder by 4)
            Light[2] = 0.0f;                // 0x00469494
            Light[1] = (float)((double)TmpInt * 0.1f);      // 0x0046949C..0x004694AE
            for (Count = 0x50; Count != 0; Count--)         // 0x004694A3 MOV EDI,0x50 .. 0x004694D1 / 0x004694D2
            {
                CreateParticle(BITMAP_FIRECRACKER, o->Position, o->Angle, Light, Rnd, 1.0f, 0);  // 0x004694C9
            }
            PlayBuffer(SOUND_FIRECRACKER2, o, 0);         // 0x004694D9
        }
        CreateParticle(BITMAP_FIRECRACKER, o->Position, o->Angle, o->Light, -1, 1.0f, 0);    // 0x004694FF
        Light[0] = Luminosity * 0.4f;       // 0x00469504..0x0046951F
        Light[1] = Luminosity * 0.3f;       // 0x00469523..0x0046952F
        Light[2] = Luminosity * 0.2f;       // 0x00469533..0x0046953D
        AddTerrainLight(o->Position[0], o->Position[1], Light, 1, PrimaryTerrainLight);     // 0x00469541
        goto L_004698FA;                    // 0x00469549

    case 0x595:                             // L_0046954E
        if (o->Owner->Live == 0)            // 0x0046954E..0x00469557
        {
            o->LifeTime = 0;               // L_00468A7B (EBP)
            goto L_004698FA;
        }
        if ((o->Owner->ViewSkillState & 2) != 2) // 0x0046955D..0x00469566
        {
            o->LifeTime = 0;               // L_00468A7B (EBP)
            goto L_004698FA;
        }
        if (LifeTime < 0x14)                // 0x0046956C / 0x0046956F JL
        {
            o->LifeTime = 0x1E;            // 0x004695C2
            goto L_004698FA;
        }
        o->Position[0] = o->Owner->Position[0];             // 0x00469571 / 0x00469580
        o->Position[1] = o->Owner->Position[1];             // 0x00469582 / 0x0046958A
        // 0x00469577: the owner's +0x15C (inside the OBJECT OBB; name not confirmed).
        o->Position[2] = (float)(((double)*(float*)((BYTE*)o->Owner + 0x15C) + o->Owner->Position[2]) + 80.0f);  // 0x00469577..0x004695A7
        CreateParticle(0x595, o->Position, o->Angle, o->Light, (30 - LifeTime) / 2, 1.0f, 0);   // 0x004695B5
        goto L_004698FA;                    // 0x004695BD

    case 0x4F7:                             // L_004695CE
        if (LifeTime > 15)                  // 0x004695CE / 0x004695D1 JG
        {
            goto L_004698FA;
        }
        Rnd = rand() % 1000;                // 0x004695D7..0x004695E7
        o->Position[0] = (float)(sin((double)Rnd * 0.01f) * 10.0f + o->StartPosition[0]);  // 0x004695EB..0x00469603
        Rnd = rand() % 1000;                // 0x00469605..0x00469613
        o->Position[1] = (float)(sin((double)Rnd * 0.01f) * 10.0f + o->StartPosition[1]);  // 0x00469625..0x00469645
        o->Position[2] = o->Position[2] + o->Gravity;     // 0x00469648..0x00469651
        o->Gravity = o->Gravity - 2.0f;                 // 0x00469654..0x00469660
        o->StartPosition[0] = o->StartPosition[0] - 10.0f;        // 0x00469666..0x00469672
        CreateParticle(BITMAP_FIRE + 2, o->Position, o->Angle, Light, 7, 1.0f, 0);    // 0x00469678 (Light = S+0x18)
        Light[0] = 0.5f;                    // 0x00469680
        Light[1] = 0.5f;                    // 0x00469688
        Light[2] = 0.5f;                    // 0x00469690
        SpriteRot = (float)(rand() % 360);  // 0x00469699..0x004696B3
        TmpInt = rand() % 4 + 4;            // 0x004696B8..0x004696CD
        SpriteScale = (float)((double)TmpInt * 0.2f);       // 0x004696D1..0x004696DB
        CreateSprite(BITMAP_SHINY + 1, o->Position, SpriteScale, Light, o, SpriteRot, 0);  // 0x004696E4
        Light[0] = 1.0f;                    // 0x004696EC
        Light[1] = 1.0f;                    // 0x004696F4
        Light[2] = 1.0f;                    // 0x004696FC
        SpriteRot = (float)(rand() % 360);  // 0x00469705..0x0046971F
        CreateSprite(BITMAP_LIGHT, o->Position, 1.0f, Light, o, SpriteRot, 0);     // 0x0046972F
        goto L_004698FA;                    // 0x00469737

    case 0x566:                             // L_0046973C
        // 0x0046973C..0x0046976F: Light = (L * 0.5f, L * 0.5f, L * 0.8f); the FST / FSTP store the same ST0.
        Light[0] = Luminosity * 0.5f;
        Light[1] = Luminosity * 0.5f;
        Light[2] = Luminosity * 0.8f;
        AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);     // 0x00469773
        EfAng[0] = o->Angle[0];             // 0x0046977B / 0x004697A2 (raw DWORD)
        EfAng[1] = o->Angle[1];             // 0x0046977E / 0x004697A6
        EfAng[2] = o->Angle[2] + 90.0f;     // 0x00469778..0x004697AA
        Light[0] = 1.0f;                    // 0x0046978A (S+0x18..)
        Light[1] = 1.0f;
        Light[2] = 1.0f;
        TmpInt = rand() % 3 + 2;            // 0x004697AE..0x004697C5
        TmpInt2 = 15 - o->LifeTime;        // 0x004697C9..0x004697DB
        // 0x004697CE..0x004697ED: (FILD r) * ((FILD (15 - LifeTime)) * 0.05f), a single store.
        o->Scale = (float)((double)TmpInt * ((double)TmpInt2 * 0.05f));
        AngleMatrix(EfAng, EfMatrix);       // 0x004697F0
        EfV[0] = 0.0f;                      // 0x0046980A
        EfV[1] = 20.0f;                     // 0x00469815 (0x41A00000)
        EfV[2] = 0.0f;                      // 0x00469820
        VectorRotate(EfV, EfMatrix, EfRot);                 // 0x0046982B
        o->StartPosition[0] = EfRot[0] + o->Position[0];       // 0x00469830..0x00469849
        o->StartPosition[1] = EfRot[1] + o->Position[1];       // 0x0046984B..0x0046985A
        o->StartPosition[2] = EfRot[2] + o->Position[2];       // 0x00469860..0x00469867
        CreateParticle(BITMAP_FIRE + 2, o->StartPosition, o->Angle, Light, 10, o->Scale, 0);     // 0x0046986D
        EfV[0] = 0.0f;                      // 0x00469887
        EfV[1] = -20.0f;                    // 0x0046988F (0xC1A00000)
        EfV[2] = 0.0f;                      // 0x00469897
        VectorRotate(EfV, EfMatrix, EfRot);                 // 0x0046989F
        o->StartPosition[0] = EfRot[0] + o->Position[0];       // 0x004698A4..0x004698B8
        o->StartPosition[1] = EfRot[1] + o->Position[1];       // 0x004698BA..0x004698C8
        o->StartPosition[2] = EfRot[2] + o->Position[2];       // 0x004698CE..0x004698D5
        CreateParticle(BITMAP_FIRE + 2, o->StartPosition, o->Angle, Light, 10, o->Scale, 0);     // 0x004698DB
        if (o->LifeTime == 1)              // 0x004698E0..0x004698E9
        {
            CreateBomb2(o->Position, 1);   // 0x004698EE (PUSH 1 / PUSH EBP; EBP = &o->Position since 0x0046974C)
        }
        goto L_004698FA;                    // 0x004698F6

    default:                                // Types without action and outside the table: JA / entry 0x00469CF8.. -> L_004698FA
        goto L_004698FA;
    }

L_00468F73:
    o->Live = 0;                            // 0x00468F73 (continues to L_004698FA)

L_004698FA:                                 // common end: BMD animation, MoveParticle, life countdown
    // 0x004698FA..0x00469926: Types 0xEE, 0xEF, 0xF4 and (0xC5 / 0xC6 with SubType 5) jump to L_00469A56.
    if (o->Type == 0xEE || o->Type == 0xEF || o->Type == 0xF4)
    {
        goto L_00469A56;
    }
    if (o->Type == 0xC5 || o->Type == 0xC6)
    {
        if (o->SubType == 5)
        {
            goto L_00469A56;
        }
    }
    if (o->Type >= 0xAE && o->Type < 0x10D)     // 0x00469932..0x0046993C (JL / JGE, signed)
    {
        Models[o->Type].CurrentAction = o->CurrentAction;       // 0x0046994F..0x00469962
        Models[o->Type].PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction,
                                      o->Velocity, o->Position, o->Angle);      // 0x00469982 (thiscall)
    }
    if (o->Type >= 0x4BA && o->Type <= 0x4BC)   // 0x0046998B..0x00469995
    {
        goto L_00469A56;
    }
    if ((short)o->Type == 0xD1 || (short)o->Type == 0x10A)      // 0x0046999B..0x004699B1 (0xD1, 0xD1 + 0x22 + 0x17 = 0x10A)
    {
        MoveParticle(o, 0);                 // 0x00469A4B / 0x00469A4E
    }
    else if ((short)o->Type == 0xF3)        // 0x004699A9 (0xD1 + 0x22)
    {
        EfAng[0] = o->Angle[0];             // 0x004699BE..0x004699C7 (copy of the Angle into S+0x11C)
        EfAng[1] = o->Angle[1];
        EfAng[2] = o->Angle[2];             // 0x004699E5
        AngleMatrix(EfAng, EfMatrix);       // 0x004699EC
        VectorRotate(o->Direction, EfMatrix, EfRot);        // 0x00469A08
        o->StartPosition[0] = EfRot[0] + o->StartPosition[0];     // 0x00469A0D..0x00469A1D
        o->StartPosition[1] = EfRot[1] + o->StartPosition[1];     // 0x00469A23..0x00469A30
        o->StartPosition[2] = EfRot[2] + o->StartPosition[2];     // 0x00469A36..0x00469A43
    }
    else
    {
        MoveParticle(o, 1);                 // 0x00469A4D (PUSH 1)
    }
L_00469A56:
    o->LifeTime = o->LifeTime - 1;        // 0x00469A56..0x00469A5C
    if (o->LifeTime <= 0)                  // 0x00469A5F JLE
    {
        o->Live = 0;                        // 0x00469BFA
        return;
    }
    if (o->Type == 0xBF)                    // 0x00469A65..0x00469A6E (MOVSX)
    {
        if (o->SubType != 3)                // 0x00469A90..0x00469A94
        {
            return;
        }
    }
    else if (o->Type == 0x47E)              // 0x00469A70
    {
        if (o->SubType != 0)                // 0x00469A7B..0x00469A80
        {
            return;
        }
    }
    else
    {
        return;                             // 0x00469A75 JNZ 0x00469BFD
    }
    if (o->LifeTime % 2 == 0)              // 0x00469A86..0x00469AA7 (signed remainder; JZ exits)
    {
        return;
    }
    // 0x00469AAD..0x00469AB4: EBX = 0x186, EBP = 0 and JMP 0x004654E8: re-executes the body without the prologue.
    goto L_004654E8;
}
#pragma runtime_checks("", restore)

// @ 0x00469E20 - moves each live effect. The index advances on every pass, live or not.
void MoveEffects(void)
{
    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        OBJECT* o = &Effects[i];
        if (o->Live)
        {
            MoveEffect(o, i);
        }
    }
}

// @ 0x00469E50 - the weapon spin (effect 0xEF): rotates the copy of the owner's weapon (model 0x190 + Weapon)
// over the effect, draws it and returns Position / Angle / Type.
//
// Direction[2] loses 30 per call and STAYS that way (only Position, Angle and Type are restored).
// x87: `Spin` and `Height` stay on the stack after the FST (0x00469EA1 / 0x00469EE5): Angle[2] and
// BodyOrigin[2] come from the extended value, not from the stored float - hence double. The three light sums
// end in FSTP into the local vector (floats). Type: MOVSX / FILD / FSTP float (0x00469F05..0x00469F24)
// and, at the end, FLD / crt_ftol.
void RenderWheelWeapon(OBJECT* o)
{
    vec3_t SavedPosition, SavedAngle, Light;
    float  SavedAlpha;
    float  SavedType;

    SavedPosition[1] = o->Position[1];
    SavedPosition[2] = o->Position[2];
    SavedPosition[0] = o->Position[0];
    SavedAngle[1] = o->Angle[1];
    SavedAngle[2] = o->Angle[2];
    SavedAngle[0] = o->Angle[0];
    SavedAlpha = o->Alpha;
    int Weapon = o->Owner->Weapon + 0x190;
    BMD* b = &Models[Weapon];

    double Spin = (double)o->Direction[2] - 30.f;
    o->Direction[2] = (float)Spin;
    o->Angle[2] = (float)(Spin + o->Angle[2]);
    o->Angle[1] = 90.f;
    double Height = (double)o->Position[2] + 100.f;
    o->Position[2] = (float)Height;
    b->BodyOrigin[2] = (float)Height;
    b->CurrentAction = o->CurrentAction;
    b->Skin = Hero->Class & 7;
    SavedType = (float)(int)o->Type;
    b->BodyOrigin[0] = o->Position[0];
    b->BodyOrigin[1] = o->Position[1];
    o->Type = (short)Weapon;

    ItemObjectAttribute(o);
    b->Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, false);
    RequestTerrainLight(o->Position[0], o->Position[1], Light);
    Light[0] = Light[0] + o->Light[0];
    Light[1] = Light[1] + o->Light[1];
    Light[2] = Light[2] + o->Light[2];
    RenderPartObject(o, Weapon, Light, SavedAlpha, o->Owner->WeaponLevel << 3, 0, 1, 1, 1, 0, 2);
    o->Type = (short)(int)SavedType;
    o->Position[1] = SavedPosition[1];
    o->Position[2] = SavedPosition[2];
    o->Position[0] = SavedPosition[0];
    o->Angle[1] = SavedAngle[1];
    o->Angle[2] = SavedAngle[2];
    o->Angle[0] = SavedAngle[0];
}

// @ 0x0046A010 - the fury strike (effect 0xF4): with LifeTime > 5, draws the copy of the owner's weapon
// (model 0x190 + Weapon) at the effect point, with the Angle copied and the terrain light + Light.
//
// The test is FILD LifeTime / FCOMP 5.0f / TEST AH,0x41 / JNZ (0x0046A018): exits with <= 5 (the converted
// integer is never NaN). Type: MOVSX / FILD / FSTP float and, at the end, FLD / crt_ftol, as in
// RenderWheelWeapon. The three light sums end in FSTP into the local vector (floats).
void RenderFuryStrike(OBJECT* o)
{
    if ((double)o->LifeTime > 5.f)
    {
        vec3_t Light, Angle;
        float  SavedAlpha = o->Alpha;
        int Weapon = o->Owner->Weapon + 0x190;
        BMD* b = &Models[Weapon];

        b->BodyOrigin[0] = o->Position[0];
        b->Skin = Hero->Class & 7;
        float SavedType = (float)(int)o->Type;
        b->CurrentAction = o->CurrentAction;
        b->BodyOrigin[1] = o->Position[1];
        b->BodyOrigin[2] = o->Position[2];
        o->Type = (short)Weapon;

        ItemObjectAttribute(o);
        RequestTerrainLight(o->Position[0], o->Position[1], Light);
        Light[0] = Light[0] + o->Light[0];
        Angle[0] = o->Angle[0];
        Angle[1] = o->Angle[1];
        Angle[2] = o->Angle[2];
        Light[1] = Light[1] + o->Light[1];
        Light[2] = Light[2] + o->Light[2];
        b->Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, Angle, o->HeadAngle, false, false);
        RenderPartObject(o, Weapon, Light, SavedAlpha, o->Owner->WeaponLevel << 3, 0, 1, 1, 1, 0, 2);
        o->Type = (short)(int)SavedType;
    }
}

// @ 0x0046A180 - dead code (no caller; the same computation is embedded in case 0x10A of RenderEffects).
// Model 0x10A (MODEL_SPEARSKILL in 5.2) with Light[k] = (LifeTime * o->Light[k]) * 0.05f. The FILD of
// LifeTime (int, converted) stays on the x87 stack during the loop: the middle product does not go through memory
// (double); only the result is stored as float. Light is a contiguous vec3_t in the frame.
void RenderSkillSpear(OBJECT* o)
{
    vec3_t Light;

    Models[0x10A].Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, false);
    double LifeTime = (double)o->LifeTime;
    o->BlendMeshLight = 1.f;
    for (int i = 0; i < 3; i++)
    {
        Light[i] = (float)(LifeTime * o->Light[i] * 0.05f);
    }
    RenderPartObject(o, 0x10A, Light, 1.f, 0, 0, 1, 1, 1, 0, 0x42);
}

// @ 0x0046A220 - draws the live effect-models inside the frustum (the result goes to Visible).
//
// The dispatch is the binary's: Type compared signed (MOVSX) and a switch on Type - 0xB6 (unsigned JA,
// limit 0x3E) for those below 0x103. The test `Type < 0x104` after `Type > 0x103` never
// fires, but it is in the binary. 0x108 / 0x109 / 0x10B and Type < 0xB6 fall into the final 16-bit
// test (0xBE <= Type < 0x10D).
void RenderEffects(void)
{
    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        OBJECT* o = &Effects[i];
        if (!o->Live)
        {
            continue;
        }

        o->Visible = TestFrustrum(o->Position, 400.f);
        if (!o->Visible)
        {
            continue;
        }

        int Type = o->Type;

        if (Type > 0x103)
        {
            if (Type > 0x10C)
            {
                if (Type == 0x238)
                {
                    goto Render;
                }
                if (Type <= 0x4B9 || Type > 0x4BC)
                {
                    goto Default;
                }

                // [ESP+0x14..0x1C]
                vec3_t p;
                p[0] = o->Position[0];
                p[1] = o->Position[1];
                p[2] = o->Position[2];
                for (int j = 30; j != 0; j--)
                {
                    CreateSprite(BITMAP_SPARK + 1, p, o->Scale, o->Light, o, 0, 0);
                    // FLD / FADD Direction / FSTP float, component by component, before use.
                    p[0] = p[0] + o->Direction[0];
                    p[1] = p[1] + o->Direction[1];
                    p[2] = p[2] + o->Direction[2];
                    AddTerrainLight(p[0], p[1], o->Light, 2, PrimaryTerrainLight);
                }
                continue;
            }
            if (Type == 0x10C)
            {
                goto Render;
            }
            if (Type < 0x104)
            {
                goto Default;
            }
            if (Type <= 0x107)
            {
                goto Render;
            }
            if (Type != 0x10A)
            {
                goto Default;
            }

            Models[0x10A].Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, false);
            o->BlendMeshLight = 1.f;

            // [ESP+0x20..0x28]. The FILD of LifeTime (int) stays in ST0 during the loop; each pass FLD
            // ST0 / FMUL Light[k] / FMUL 0.05f / FSTP float: the middle product does not go through memory.
            vec3_t Light;
            double Life = (double)o->LifeTime;
            for (int k = 0; k < 3; k++)
            {
                Light[k] = (float)(Life * o->Light[k] * 0.05f);
            }
            RenderPartObject(o, 0x10A, Light, 1.f, 0, 0, 1, 1, 1, 0, 0x42);
            continue;
        }

        if (Type == 0x103)
        {
            int Life = o->LifeTime;
            if (Life >= 10)
            {
                continue;
            }
            // FILD / FMUL 0.1f / FSTP float.
            o->BlendMeshLight = (float)((double)Life * 0.1f);
            goto Render;
        }

        switch (Type)
        {
        case 0xB6:
        case 0xB9:
            goto Render;
        case 0xEE:
        case 0xF3:
            continue;
        case 0xEF:
            RenderWheelWeapon(o);
            continue;
        case 0xF4:
            RenderFuryStrike(o);
            continue;
        default:
            goto Default;
        }

Default:
        // CMP CX (the Type word, signed).
        if (o->Type < 0xBE || o->Type >= 0x10D)
        {
            continue;
        }
Render:
        RenderObjectModel(o, 0, 0, 0);
    }
}

// @ 0x0046A4C0 - ground decals of the live and visible effects (0x4F0, 0x4F1, 0x4B0, 0x4A7), with a single
// RenderTerrainAlphaBitmap at the end.
//
// Original bugs, preserved: Size and Light have function scope. 0x4F0 with SubType > 4 does not
// store Light and 0x4F1 with SubType 2 and LifeTime <= 10 does not store Size: the decal uses the value of the
// last effect that stored it. The first time the original reads stack garbage (MOV EDI,[ESP+0x8] at
// 0x0046A4C5, a local never stored; Light in the frame [ESP+0x14..0x1C]).
//
// Luminosity lives only on the x87 stack (never FSTP float): double.
void RenderEffectShadows(void)
{
    // DELIBERATE DEVIATION: zeroed. The original starts with stack garbage (see above); VS2022 in Debug
    // would flag (/RTCu) the read of an uninitialized local.
    vec3_t Light = { 0.f, 0.f, 0.f };
    float  Size = 0.f;

    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        OBJECT* o = &Effects[i];
        if (!o->Live)
        {
            continue;
        }
        if (!o->Visible)
        {
            continue;
        }

        // 0x0046A4E7: the result is discarded, but the call consumes the generator.
        rand();
        EnableAlphaBlend();

        int    Texture;
        float  SizeX, SizeY;
        double Luminosity;

        switch (o->Type)
        {
        case 0x4F0:
        {
            int Life = o->LifeTime;
            Luminosity = 1.f;
            if (Life < 5)
            {
                // FILD / FMUL 0.2f / FSUBR 1.0f.
                Luminosity = 1.f - (double)(5 - Life) * 0.2f;
            }
            if (o->SubType == 4)
            {
                Size = o->Scale;
                // FCOM 1.0f + TEST AH,0x40 / JZ: enters with equal OR unordered (NaN).
                if (Luminosity == 1.f || Luminosity != Luminosity)
                {
                    // FILD / FMUL 0.05f / FSIN / FADD 0.5f, on the x87.
                    Luminosity = sin((double)(60 - Life) * 0.05f) + 0.5f;
                }
            }
            else
            {
                // FSTP float [ESP+0x8].
                Size = (float)((double)(20 - Life) * 0.15f);
            }

            switch (o->SubType)
            {
            case 0:
            case 1:
                Light[0] = (float)(Luminosity * 0.4f);
                Light[1] = (float)(Luminosity * 0.6f);
                Light[2] = (float)Luminosity;
                break;
            case 2:
                Light[0] = (float)(Luminosity * 0.4f);
                Light[1] = (float)Luminosity;
                Light[2] = (float)(Luminosity * 0.6f);
                break;
            case 3:
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.6f);
                Light[2] = (float)(Luminosity * 0.4f);
                break;
            case 4:
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.5f);
                Light[2] = (float)(Luminosity * 0.1f);
                break;
            default:
                // 0x0046A610: only FSTP ST0 - Light stays the one from the previous pass (bug, see above).
                break;
            }
            Texture = 0x4F0;
            SizeX = Size;
            SizeY = Size;
            break;
        }
        case 0x4F1:
        {
            EnableAlphaBlend();
            // __ftol / CDQ / IDIV 3600 (signed remainder) / FILD / FMUL 0.1f / FSTP float [ESP+0xC].
            float Rotation = (float)((double)((int)WorldTime % 3600) * 0.1f);
            // FLD 1.0f / FST float [ESP+0x10]: the 1.0 stays in ST0.
            float One = 1.f;
            Luminosity = 1.f;
            if (o->SubType != 2)
            {
                RenderCircle(0x4F1, o->Position, 90.f, 130.f, 200.f, Rotation, 0, 0);
                RenderCircle(0x4F1, o->Position, 90.f, 130.f, 200.f, -Rotation, 0, 0);
                int Life = o->LifeTime;
                if (Life < 5)
                {
                    Luminosity = 1.f - (double)(5 - Life) * 0.2f;
                }
                else
                {
                    Luminosity = One;
                }
                Size = (float)((double)(20 - Life) * 0.15f);
            }
            else
            {
                int Life = o->LifeTime;
                if (Life > 10)
                {
                    Size = (float)((double)(20 - Life) * 0.55f);
                }
                else
                {
                    // Size is NOT stored here (bug, see above).
                    Luminosity = 1.f - (double)(10 - Life) * 0.1f;
                }
            }
            Light[0] = (float)Luminosity;
            Light[1] = (float)(Luminosity * 0.4f);
            Light[2] = (float)(Luminosity * 0.2f);
            // The decal texture is 0x4F0, not the 0x4F1 of the circles.
            Texture = 0x4F0;
            SizeX = Size;
            SizeY = Size;
            break;
        }
        case 0x4B0:
        {
            // Signed remainder (AND 0x80000003 / JNS / DEC / OR / INC); FILD / FMUL 0.1f, three FSTs.
            int r = rand() % 4 + 8;
            Luminosity = (double)r * 0.1f;
            Light[0] = (float)Luminosity;
            Light[1] = (float)Luminosity;
            Light[2] = (float)Luminosity;
            Texture = 0x4B0;
            SizeX = 2.f;
            SizeY = 2.f;
            break;
        }
        case 0x4A7:
        {
            // FLD Scale / FADD 0.2f / FST [frame 0x10] / FSTP Scale: the same rounded value twice.
            float Scale = (float)((double)o->Scale + 0.2f);
            o->Scale = Scale;
            Luminosity = (double)o->LifeTime * 0.1f;
            Light[0] = (float)Luminosity;
            Light[1] = (float)Luminosity;
            Light[2] = (float)Luminosity;
            Texture = 0x4A7;
            SizeX = Scale;
            SizeY = Scale;
            break;
        }
        default:
            continue;
        }

        RenderTerrainAlphaBitmap(Texture, o->Position[0], o->Position[1], SizeX, SizeY, Light, -o->Angle[2], 1.f);
    }
}
