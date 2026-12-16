// ZzzEffectMagicSkill.cpp - effect circle, arrows and planes. Module of the 0.97d binary from
// RenderCircle 0x00471EA0 to RenderPlanes 0x00473090 (passing through CreateArrows 0x00472B90 and
// RenderPlane 0x00472F10): after ZzzEffectJoint (GetMagicScrew
// 0x00471D90) and before ZzzEffectParticle (HandPosition 0x004730F0). In 5.2 RenderCircle, CreateArrow and CreateArrows
// are in ZzzEffectMagicSkill.cpp, hence the name.
//
// Ported in this file:
//   0x00471D90  GetMagicScrew (Ghidra, 0.97k and 5.2 name; MoveSceneFrame 0x088A6F20)
//   0x00471EA0  RenderCircle (5.2 name)
//   0x004721E0  CreateMagicShiny (5.2 name, 2026-11-23; Models 0x05D9D3BC, BMD::TransformPosition 0x0043F9B0, CreateParticle
//               0x004731A0; particle 0x4CF; light 1.0 / 0.5 / 0.2 = 0x3F800000 / 0x3F000000 / 0x3E4CCCCD)
//   0x004722B0  CreateTeleportBegin (0.97k and 5.2 name; SetAttackSpeed 0x00443040, SetAction
//               0x0043D830, CreateEffect 0x0045F7C0, PlayBuffer 0x00404A60)
//   0x00472310  CreateTeleportEnd   (same)
//   0x00472370  CreateArrow (5.2 name; the only caller is CreateArrows)
//   0x00472B90  CreateArrows (Ghidra and 5.2 name)
//   0x00472F10  RenderPlane (5.2 name; renamed in Ghidra) - BindTexture 0x0050C380, EnableAlphaBlend
//               0x0050C610, DisableAlphaBlend 0x0050C500; glPushMatrix 0x0054D2DC, glTranslatef
//               0x0054D35C, glRotatef 0x0054D2E8, glBegin 0x0054D324, glTexCoord2f 0x0054D31C,
//               glVertex3fv 0x0054D300, glEnd 0x0054D328, glPopMatrix 0x0054D2E0; GL_QUADS = 7
//   0x00473010  MovePlanes (Ghidra and 5.2 name)
//   0x00473090  RenderPlanes (Ghidra and 5.2 name)
//
// RenderCircle: BindTexture 0x0050C380, TEXCOORD 0x0050CAF0, AngleIMatrix 0x004F5420, VectorRotate
// 0x004F5640; IAT slots glBegin 0x0054D324, glTexCoord2f 0x0054D31C, glColor3fv 0x0054D318,
// glVertex3fv 0x0054D300, glEnd 0x0054D328. Floats from .rdata: 1/12 = 0.0833333358f (0x0054DA9C,
// u step per segment), 1.0f (0x0054D56C), 30.0f (0x0054D834, degrees per segment), 12.0f
// (0x0054D6CC, number of segments). GL_QUADS = 7.
//
// CreateArrow: Hero 0x08033C40; CharacterMachine 0x081F1364 (Equipment[0/1].Type at +0x218 / +0x25C);
// CurrentSkillEx 0x05D9B380 (stored with the SKKey byte, always); CreateEffect 0x0045F7C0;
// PlayBuffer 0x00404A60. Constants:
//   +0x190 (MODEL_ITEM, 400) - on the hero the Equipment Type becomes a model index (if != -1); on the
//          other characters the CHARACTER's Weapon[].Type is already a model and goes in as is.
//   0x218 (MODEL_BOW + 8) / 0x210 (MODEL_BOW) - start of the crossbow ranges (right hand, Weapon[0])
//          and bow ranges (left hand, Weapon[1]) of the two switches.
//   Effect types: crossbow 0xD9 / 0xE0 / 0xDD / 0xDB / 0xDA / 0xDF / 0xF2; bow 0xD8 / 0xDC / 0xDE /
//          0xF3 (raw: 0.97d names not checked).
//   Sounds 0x41 (65, with SKKey 0x34) and 0x65 (101, with SKKey 0x33), raw.
//   SKKey 0x34 / 0x33 (52 / 51) = the single-arrow skills (AT_SKILL_PIERCING / AT_SKILL_PARALYZE
//          in 5.2, not checked against the 0.97d numbering: stays raw). With 0x34 the SubType becomes 2.
//
// CreateArrows: CreateArrow (one arrow); CharacterMachine 0x081F1364 (PacketSerial, BYTE at +0x580).
// 15.f (0x0054D828) / 30.f (0x0054D834) = spread of the three-arrow fan, in degrees on Angle[2].
//
// Planes (MovePlanes / RenderPlanes, 5.2 names; neighbors of CreateArrows in the binary): Planes
// 0x081741D0 (OBJECT[100], stride 0x1BC, up to 0x0817EF40). MovePlanes: MoveParticle 0x004649E0;
// 0.1f (0x0054D4F4), 0.6f (0x0054D534) and 0.8f (0x0054D530), the color of the last 10 ticks.
// RenderPlanes: RenderPlane 0x00472F10; glColor3f through slot 0x0054D334 (read once
// into EDI before the loop).

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Sound/DSPlaySound.h"


// @ 0x00471D90 - unit vector that rotates with MoveSceneFrame: three phases (iParam + MoveSceneFrame,
// with offsets 55555 and 11111 in the other two) and three speeds (fSpeedRate * 0.048 /
// 0.0613 / 0.1113) build the vector in vResult (rotation of A, B and C).
//
// DELIBERATE DEVIATION: the original opens and closes the memory protection (ProtHash4_Lock 0x0043C3F0,
// ProtHash584_FindIndex / _Find 0x00404030 / 0x004040D0, ProtHash4_Encrypt 0x00422D70) around the
// read of MoveSceneFrame; the port reads directly.
//
// x87: the three angles, senoA, cossenoA, cossenoC and the X / Y terms stay on the x87 stack (double). Only
// fatorB, fatorC, senoC, componenteZ and componenteXY go through a 32-bit FSTP (float). The phases
// enter as a signed 32-bit integer (FIMUL / FILD). Sum of Y: cossenoC * cossenoA +
// senoC * componenteXY; X: cossenoC * componenteXY - senoC * cossenoA. Output in the order Z, Y, X.
void GetMagicScrew(int iParam, float* vResult, float fSpeedRate)
{
    int    fase;
    int    faseA;
    int    faseC;
    double anguloA;
    double anguloB;
    double anguloC;
    double senoA;
    double cossenoA;
    double cossenoC;
    float  fatorB;
    float  fatorC;
    float  senoC;
    float  componenteZ;
    float  componenteXY;

    fase = (int)((unsigned int)iParam + (unsigned int)MoveSceneFrame);

    anguloA = (double)fSpeedRate * 0.048f;      // 0x0054DA90
    fatorB = (float)((double)fSpeedRate * 0.0613f);   // 0x0054DA8C
    faseA = (int)((unsigned int)fase + 0xD903u);      // 55555
    faseC = (int)((unsigned int)fase + 0x2B67u);      // 11111
    fatorC = (float)((double)fSpeedRate * 0.1113f);   // 0x0054DA98
    anguloA = anguloA * (double)faseA;

    senoA = sin(anguloA);
    anguloB = (double)fase * fatorB;
    componenteZ = (float)(cos(anguloB) * senoA);
    componenteXY = (float)(sin(anguloB) * senoA);
    cossenoA = cos(anguloA);
    anguloC = (double)faseC * fatorC;
    senoC = (float)sin(anguloC);
    cossenoC = cos(anguloC);

    vResult[2] = componenteZ;
    vResult[1] = (float)(cossenoC * cossenoA + (double)senoC * componenteXY);
    vResult[0] = (float)(cossenoC * componenteXY - (double)senoC * cossenoA);
}

// @ 0x00471EA0 - 12-segment truncated cone around ObjectPosition, with the texture Type: radius
// ScaleBottom at the bottom (color 1.0) and ScaleTop at height Height (color LightTop), rotated by Rotation
// degrees; TextureV shifts the texture's v.
//
// x87: u0 and u1 are stored as float (FSTP) and Next too (FST), but u1 comes from Next still on the
// stack - since i is always a small integer, i + 1 is exact and it comes to the same. Each angle (i * 30 +
// Rotation) and each sum v + ObjectPosition is a single computation, stored as float.
void RenderCircle(int Type, vec3_t ObjectPosition, float ScaleBottom, float ScaleTop, float Height, float Rotation, float LightTop, float TextureV)
{
    float  i;
    float  Next;
    float  u0;
    float  u1;
    vec3_t p;
    vec3_t v[4];
    vec3_t Angle;
    vec3_t Light[4];
    float  t[4][2];
    float  Matrix1[3][4];
    float  Matrix2[3][4];

    BindTexture(Type);

    Light[0][0] = 1.f;
    Light[0][1] = 1.f;
    Light[0][2] = 1.f;
    Light[1][0] = 1.f;
    Light[1][1] = 1.f;
    Light[1][2] = 1.f;
    Light[2][0] = LightTop;
    Light[2][1] = LightTop;
    Light[2][2] = LightTop;
    Light[3][0] = LightTop;
    Light[3][1] = LightTop;
    Light[3][2] = LightTop;

    i = 0.f;
    do
    {
        u0 = i * 0.0833333358f;     // 1/12 as float (0x0054DA9C)
        TEXCOORD(t[0], u0, 1.f);

        Next = i + 1.f;
        u1 = Next * 0.0833333358f;
        TEXCOORD(t[1], u1, 1.f);
        TEXCOORD(t[2], u1, 0.f);
        TEXCOORD(t[3], u0, 0.f);

        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = i * 30.f + Rotation;
        AngleIMatrix(Angle, Matrix1);
        Angle[2] = Next * 30.f + Rotation;
        AngleIMatrix(Angle, Matrix2);

        p[0] = 0.f;
        p[1] = ScaleBottom;
        p[2] = 0.f;
        VectorRotate(p, Matrix1, v[0]);

        v[0][0] = v[0][0] + ObjectPosition[0];
        p[1] = ScaleBottom;
        p[0] = 0.f;
        p[2] = 0.f;
        v[0][1] = v[0][1] + ObjectPosition[1];
        v[0][2] = v[0][2] + ObjectPosition[2];
        VectorRotate(p, Matrix2, v[1]);

        v[1][0] = v[1][0] + ObjectPosition[0];
        p[1] = ScaleTop;
        p[2] = Height;
        v[1][1] = v[1][1] + ObjectPosition[1];
        p[0] = 0.f;
        v[1][2] = v[1][2] + ObjectPosition[2];
        VectorRotate(p, Matrix2, v[2]);

        v[2][0] = v[2][0] + ObjectPosition[0];
        p[1] = ScaleTop;
        p[2] = Height;
        v[2][1] = v[2][1] + ObjectPosition[1];
        p[0] = 0.f;
        v[2][2] = v[2][2] + ObjectPosition[2];
        VectorRotate(p, Matrix1, v[3]);

        v[3][0] = v[3][0] + ObjectPosition[0];
        v[3][1] = v[3][1] + ObjectPosition[1];
        v[3][2] = v[3][2] + ObjectPosition[2];

        glBegin(GL_QUADS);
        for (int j = 0; j < 4; j++)
        {
            glTexCoord2f(t[j][0], TextureV + t[j][1]);
            glColor3fv(Light[j]);
            glVertex3fv(v[j]);
        }
        glEnd();

        i = Next;
    }
    // FCOMP 12.0 / TEST AH,0x1 / JNZ (0x004721C0): repeats with i < 12 or NaN (C0 lit on
    // unordered). i is never NaN here, but the condition is the original's.
    while (i < 12.f || i != i);
}

// @ 0x004721E0 - effect (particle 0x4CF, light 1.0 / 0.5 / 0.2) at the tip of weapon Arg of the character: the
// position is the origin (0, 0, 0) transformed by bone Weapon[Arg].LinkBone (BMD::TransformPosition with
// Translate = true); two particles at the same position, SubType Arg and Arg + 2, Scale 0, owner c. No name
// checked (called with (c, 0) by ReceiveMagicPosition). Arg is not verified (Weapon[2]).
void CreateMagicShiny(CHARACTER* c, int Arg)
{
    vec3_t Origin;
    vec3_t Position;
    vec3_t Light;

    Origin[0] = 0.f;
    Origin[1] = 0.f;
    Origin[2] = 0.f;
    Models[c->Object.Type].TransformPosition(c->Object.BoneTransform[c->Weapon[Arg].LinkBone], Origin, Position, true);

    Light[0] = 1.f;
    Light[1] = 0.5f;
    Light[2] = 0.2f;
    CreateParticle(BITMAP_SHINY + 1, Position, c->Object.Angle, Light, Arg, 0, &c->Object);
    CreateParticle(BITMAP_SHINY + 1, Position, c->Object.Angle, Light, Arg + 2, 0, &c->Object);
}

// @ 0x004722B0 - start of the teleport (CreateTeleportBegin in 0.97k and 5.2): animation 0x57, the
// object disappears (AlphaTarget 0, Teleport 1), effect 0x498 and sound 0x58.
void CreateTeleportBegin(OBJECT* o)
{
    SetAttackSpeed();
    SetAction(o, 0x57);

    o->AlphaTarget = 0.f;
    o->Teleport = 1;

    CreateEffect(0x498, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);
    PlayBuffer(SOUND_MAGIC, 0, 0);
}

// @ 0x00472310 - end of the teleport (CreateTeleportEnd in 0.97k and 5.2): like the start, but the
// object reappears (AnimationFrame 5.0 - the bits are 0x40A00000, not the 4.5 of the 0.97k
// comment -, Teleport 3, AlphaTarget 1). Order of the stores: AnimationFrame, Teleport, AlphaTarget.
void CreateTeleportEnd(OBJECT* o)
{
    SetAttackSpeed();
    SetAction(o, 0x57);

    o->AnimationFrame = 5.f;
    o->Teleport = 3;
    o->AlphaTarget = 1.f;

    CreateEffect(0x498, o->Position, o->Angle, o->Light, 0, 0, -1, 0, 0);
    PlayBuffer(SOUND_MAGIC, 0, 0);
}

// @ 0x00472370 - one arrow: picks the effect by the crossbow in the right hand and then by the bow in the
// left hand (with both valid, two effects come out). On the hero the weapons come from CharacterMachine;
// on the others, from CHARACTER. Stores CurrentSkillEx and plays the sound of skills 0x34 / 0x33.
//
// DELIBERATE DEVIATION: on the hero path the original opens and closes the memory protection of the
// CharacterMachine around the read of Equipment[0/1].Type - the ProtHash584 embedded by the
// compiler (FindIndex / Find / Insert / Decrypt on opening, 0x004723A7-0x00472643; FindIndex /
// Find / Encrypt on closing, 0x00472667-0x0047283B and 0x004728F6-0x00472908; same instructions as
// ProtHash584_FindIndex / _Find / _Insert / _Decrypt / _Encrypt 0x00404030 / 0x004040D0 /
// 0x00403F70 / 0x00404210 / 0x004042A0, g_ProtHash 0x055C4C20, "Hash table full!!! - GetIndex" /
// "- Insert" in CErrorReport). The port reads directly. The closing, when the slot counter returns to 0
// (the normal case), fills the CharacterMachine with rand() % 256 and calls rand() 0x584 times (0x00472806,
// the same re-encryption as ProtHash584_Encrypt, which calls rand 0x0053D633 at 0x004042FC): without it, the
// port's rand() sequence advances less with each hero arrow. On the "not found" paths of the
// second probe (0x0047256E and 0x00472799) the original reads and stores the counter at [0 + 0x584] -
// a null access unreachable in practice, which belongs to the protection and is not ported.
//
// The weapon tests above the table of each switch are no longer Webzen's: the distribution patched
// the two JAs to snippets glued into the stub (0x004728B8 -> 0x08B69448-0x08B69464, and 0x00472A6B ->
// 0x08B6947B-0x08B69492 / 0x08B69417-0x08B69439). The snippets are what the binary executes and are
// ported in the flow. Webzen's JAs are unsigned (a type below the range, including -1, falls into them);
// the stub comparisons are SIGNED (JL / JG), so a negative exits with no effect.
void CreateArrow(CHARACTER* c, OBJECT* o, OBJECT* to, int SkillIndex, BYTE Skill, BYTE SKKey)
{
    int Right = c->Weapon[0].Type;
    int Left = c->Weapon[1].Type;
    int SubType = 0;

    if (c == Hero)
    {
        Right = CharacterMachine->Equipment[0].Type;
        Left = CharacterMachine->Equipment[1].Type;

        if (Right != -1)
            Right += MODEL_ITEM;
        if (Left != -1)
            Left += MODEL_ITEM;
    }

    if (SKKey == 0x34)
    {
        SubType = 2;
        PlayBuffer(SOUND_BOW01, o, 0);
    }
    CurrentSkillEx = SKKey;
    if (SKKey == 0x33)
    {
        PlayBuffer(SOUND_ICEARROW, o, 0);
    }

    // crossbow (right hand): unsigned JA at 0x004728B8, 9-entry table at 0x00472B40
    int Index = Right - (MODEL_BOW + 8);
    if ((unsigned int)Index > 8)
    {
        // Snippet from the distribution in the stub, 0x08B69448-0x08B69464 (reached by the patched JA of
        // 0x004728B8). Signed comparisons; 0xA and 0x12..0x18 enter as case 8 (effect 0xF2),
        // the rest jumps to 0x00472A5B (no crossbow effect).
        if (Index == 0x0A)
        {
            Index = 8;
        }
        else
        {
            if (Index < 0x12)
                goto NoCrossbow;
            if (Index > 0x18)
                goto NoCrossbow;
            Index = 8;
        }
        // 0x08B69464: JMP 0x004728BE (back to the switch)
    }

    switch (Index)
    {
    case 0:
        CreateEffect(MODEL_ARROW_STEEL, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 1:
    case 5:
        CreateEffect(MODEL_ARROW_WING, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 2:
        CreateEffect(MODEL_ARROW_SAW, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 3:
        CreateEffect(MODEL_ARROW_LASER, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 4:
        CreateEffect(MODEL_ARROW_THUNDER, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 6:
        CreateEffect(MODEL_ARROW_BOMB, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 7:
        break;
    case 8:
        CreateEffect(MODEL_ARROW_DOUBLE, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    }

NoCrossbow:
    // bow (left hand): unsigned JA at 0x00472A6B, byte index 0x00472B78 -> table 0x00472B64
    Index = Left - MODEL_BOW;
    if ((unsigned int)Index > 0x11)
    {
        // Snippet from the distribution in the stub, 0x08B6947B-0x08B69492 and 0x08B69417-0x08B69439 (reached
        // by the patched JA of 0x00472A6B). Signed comparisons; outside 0x13..0x1A it exits with no effect
        // (0x00472B38). 0x14 / 0x15 become 4 (0xD8), 0x16 becomes 2 (0xDC), the rest becomes 0x11 (0xF3).
        if (Index < 0x13)
            return;
        if (Index > 0x1A)
            return;

        if (Index == 0x14 || Index == 0x15)
            Index = 4;
        else if (Index == 0x16)
            Index = 2;
        else
            Index = 0x11;
        // 0x08B69492: JMP 0x00472A71 (back to the table lookup)
    }

    switch (Index)
    {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
        CreateEffect(MODEL_ARROW, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 2:
        CreateEffect(MODEL_ARROW_V, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 6:
        CreateEffect(MODEL_ARROW_NATURE, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    case 0x11:
        CreateEffect(0xF3, o->Position, o->Angle, o->Light, SubType, o, o->PKKey, (WORD)SkillIndex, Skill);
        break;
    }
}

// @ 0x00472B90 - archer's arrows: with SKKey 0x34 / 0x33, one arrow; otherwise one and, if the low
// byte of Skill is not zero, two more, at +15 and -15 degrees of the object's Angle[2] (which returns to the
// starting value). The single arrow and the fan increment the CharacterMachine's PacketSerial (BYTE:
// wraps from 255 to 0); the lone arrow of the common case without Skill does not.
//
// Differs from 5.2: no weapon test (five-arrow fan) and Skill is only tested against zero,
// AFTER the first arrow. Each angle adjustment is FLD / FADD|FSUB / FSTP float.
//
// DELIBERATE DEVIATION: in the original, each ++PacketSerial is surrounded by the CharacterMachine memory
// protection (g_ProtHash 0x055C4C20: ProtHash584_FindIndex / _Find / _Insert / _Decrypt /
// _Encrypt 0x00404030 / 0x004040D0 / 0x00403F70 / 0x00404210 / 0x004042A0, the virtual Hash at +0x0C,
// operator new of 0x585 and "Hash table full!!! - GetIndex" in CErrorReport; 0x00472C26-0x00472CFC and
// 0x00472D25-0x00472EFA). The port reads and writes directly. The closing, when the slot counter returns to
// 0 (the normal case), re-encrypts through ProtHash584_Encrypt, which calls rand() 0x584 times (rand 0x0053D633
// at 0x004042FC): without it, the port's rand() sequence advances less with each shot.
void CreateArrows(CHARACTER* c, OBJECT* o, OBJECT* to, int SkillIndex, BYTE Skill, BYTE SKKey)
{
    if (SKKey == 0x34 || SKKey == 0x33)
    {
        CreateArrow(c, o, to, SkillIndex, Skill, SKKey);
        CharacterMachine->PacketSerial++;
    }
    else
    {
        CreateArrow(c, o, to, SkillIndex, Skill, SKKey);
        if (Skill)
        {
            o->Angle[2] += 15.f;
            CreateArrow(c, o, to, SkillIndex, Skill, SKKey);
            o->Angle[2] -= 30.f;
            CreateArrow(c, o, to, SkillIndex, Skill, SKKey);
            o->Angle[2] += 15.f;
            CharacterMachine->PacketSerial++;
        }
    }
}

// @ 0x00472F10 - draws a quad of texture Texture, with side 2 x Scale, at Position and rotated by Angle
// degrees around the Z axis, with additive blending (EnableAlphaBlend). The four vertices are
// contiguous in the frame (v0..v3, 3 floats each, z = 0) and glVertex3fv receives the pointer of each one.
// The drawing order is v0, v2, v3, v1 with texture coordinates (0,1), (1,1), (1,0), (0,0).
// x87: -Scale (FCHS) is stored by FST float in three positions and FSTP in the fourth; exact float.
void RenderPlane(int Texture, vec3_t Position, float Scale, float Angle)
{
    float Vertices[4][3];

    BindTexture(Texture);
    EnableAlphaBlend();
    glPushMatrix();
    glTranslatef(Position[0], Position[1], Position[2]);
    glRotatef(Angle, 0.f, 0.f, 1.f);

    Vertices[0][0] = -Scale;
    Vertices[0][1] = -Scale;
    Vertices[0][2] = 0.f;
    Vertices[1][0] = Scale;
    Vertices[1][1] = -Scale;
    Vertices[1][2] = 0.f;
    Vertices[2][0] = -Scale;
    Vertices[2][1] = Scale;
    Vertices[2][2] = 0.f;
    Vertices[3][0] = Scale;
    Vertices[3][1] = Scale;
    Vertices[3][2] = 0.f;

    glBegin(GL_QUADS);
    glTexCoord2f(0.f, 1.f);
    glVertex3fv(Vertices[0]);
    glTexCoord2f(1.f, 1.f);
    glVertex3fv(Vertices[2]);
    glTexCoord2f(1.f, 0.f);
    glVertex3fv(Vertices[3]);
    glTexCoord2f(0.f, 0.f);
    glVertex3fv(Vertices[1]);
    glEnd();

    glPopMatrix();
    DisableAlphaBlend();
}

// @ 0x00473010 - the planes live LifeTime ticks (LifeTime in 5.2): each tick they move (MoveParticle with
// rotation), rotate Angle[2] backwards by the time remaining and, in the last 10, darken.
//
// LifeTime is decremented and tested (<= 0 erases) before MoveParticle, and re-read after it.
void MovePlanes(void)
{
    for (int i = 0; i < MAX_PLANES; i++)
    {
        OBJECT* o = &Planes[i];
        if (o->Live)
        {
            o->LifeTime--;
            if (o->LifeTime <= 0)
            {
                o->Live = false;
            }
            MoveParticle(o, 1);

            int LifeTime = o->LifeTime;
            if (LifeTime < 10)
            {
                // x87: the product stays on the stack - Light[1] receives it by FST (0x0047305D) and Light[0] /
                // Light[2] come from the unrounded value (FLD ST0 / FMUL 0.6f; FMUL 0.8f). Hence
                // double. Stored in the binary's order: [0], [1], [2].
                double L = (double)LifeTime * 0.1f;
                o->Light[0] = (float)(L * 0.6f);
                o->Light[1] = (float)L;
                o->Light[2] = (float)(L * 0.8f);
            }
            // FILD LifeTime / FSUBR Angle[2] / FSTP float: the integer enters without rounding to float.
            o->Angle[2] = (float)((double)o->Angle[2] - (double)LifeTime);
        }
    }
}

// @ 0x00473090 - draws each live plane in the Light color, with texture Type (short, signed), of
// size Scale and rotated by Angle[2].
void RenderPlanes(void)
{
    for (int i = 0; i < MAX_PLANES; i++)
    {
        OBJECT* o = &Planes[i];
        if (o->Live)
        {
            glColor3f(o->Light[0], o->Light[1], o->Light[2]);
            RenderPlane(o->Type, o->Position, o->Scale, o->Angle[2]);
        }
    }
}
