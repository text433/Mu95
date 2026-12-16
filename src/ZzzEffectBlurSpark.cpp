// ZzzEffectBlurSpark.cpp - weapon trails (Blur). Module of the 0.97d binary that starts around
// 0x0046A9A0 (CreateBlur in the 97d table), right after RenderEffectShadows (0x0046A4C0, ZzzEffect),
// and continues with MoveBlurs 0x0046AA30, RenderBlurs 0x0046AA60, CreateSpark 0x0046AC20, CreateFire
// 0x0046AE70... In 5.2 CreateBlur / MoveBlurs / RenderBlurs / CreateSpark are in
// ZzzEffectBlurSpark.cpp - hence the name.
//
// Ported in this file:
//   0x0046A8E0  AddBlur (Ghidra name and port 0.97k; in 5.2 the body is part of CreateBlur)
//   0x0046A9A0  CreateBlur (Ghidra, 97d table and 5.2 name)
//   0x0046AA30  MoveBlurs (5.2 and port 0.97k name; FUN_ in Ghidra)
//   0x0046AA60  RenderBlurs (5.2 and 97d table name; FUN_ in Ghidra before the Objetos1 batch; the
//               port called it RenderObjects until now - the body is 5.2's RenderBlurs)
//   0x0046AC20  CreateSpark (Ghidra, 97d table and 5.2 name)
//   0x0046AD00  CreateBlood (5.2 name, which has it in ZzzEffectBlurSpark.cpp after
//               CreateSpark; renamed in Ghidra)
//   0x0046AE70  CreateFire (5.2 name; renamed in Ghidra)
//   0x0046B080  CheckSkull (5.2 name; FUN_0046b080 in Ghidra)
//
// CreateBlur: two searches in Blur (stride 0x2F0, limit 0x081721D0, signed JL) - the owner's live
// trail, otherwise the first free one. Calls AddBlur 0x0046A8E0, which stores Type / Light and puts the pair of
// points in the history. LifeTime 30, or 15 with Short (NEG / SBB / AND 0xFFFFFFF1 / ADD 0x1E).
//
// AddBlur: no calls; Number limit 0x1D (29 = MAX_BLUR_TAILS - 1).
//
// CreateSpark: particles 0x498 (one) and 0x497 (twenty), CreateParticle 0x004731A0 (globals.cpp);
// AngleMatrix 0x004F5340 / VectorRotate 0x004F5640 (ZzzMathLib); rand 0x0053D633 (CRT). Immediates
// 1.0f (0x3F800000, light and scale) and 50.0f (0x42480000, the Y offset).
//
// CreateBlood: Models 0x05D9D3BC (BoneHead at +0x54), BoneTransform (+0x114, 0x30 per bone); effect
// 0xC7 (ten, on Type 0x11D), ground pointer 0x4B5 (no confirmed name); 0.1f (0x0054D4F4) = size
// step (8..11 * 0.1f). Calls CreateEffect 0x0045F7C0 (globals.cpp), BMD::TransformPosition
// 0x0043F9B0 (ZzzBMD, Translate = 1) and CreatePointer 0x00477190 (ZzzEffectPointer).
//
// CreateFire: AngleMatrix 0x004F5340 / VectorRotate 0x004F5640 (ZzzMathLib), CreateParticle 0x004731A0
// (ZzzEffectParticle), AddTerrainLight 0x004F2C50 (globals.cpp), rand 0x0053D633 (CRT). Global
// PrimaryTerrainLight 0x086CA928. Floats: 0.1f (0x0054D4F4, light step), 0.6f (0x0054D534) and 0.4f
// (0x0054D89C), the fire color; immediate 1.0f (0x3F800000, the scale). Particles 0x4AB (fire, BITMAP_FIRE
// in 5.2) and 0x4C4 (smoke, BITMAP_SMOKE in 5.2), names not confirmed in 0.97d: they stay raw. 4 = radius
// of AddTerrainLight in tiles.
//
// CheckSkull: PlayBuffer 0x00404A60 (DSPlaySound); Hero 0x08033C40. Floats (.rdata): 0.1f (0x0054D4F4,
// Direction[0] limit), 50.0f (0x0054D598, distance), -0.4f (0x0054D984), -4.0f (0x0054DA24),
// 0.6f (0x0054D534, the friction). Hero action 0x0D..0x21; sound 0x5E.
//
// Calls: EnableAlphaBlend 0x0050C610, EnableAlphaBlendMinus 0x0050C690, BindTexture 0x0050C380;
// OpenGL via the IAT: glBegin 0x0054D324, glColor3f 0x0054D334, glTexCoord2f 0x0054D31C, glVertex3fv
// 0x0054D300, glEnd 0x0054D328.
//
// Globals: Blur 0x0815FC10 (BLUR[100], stride 0x2F0). MoveBlurs walks with the pointer at Number
// (0x0815FC20 = Blur + 0x10, up to 0x081721E0) and reads Live / LifeTime at -0x10 / -0x08.
//
// Constants: BITMAP_BLUR 0x48D (1165); GL_TRIANGLE_FAN (6); 1.0f (0x0054D56C), the light when the owner
// has Level != 0.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Sound/DSPlaySound.h"


// @ 0x0046A8E0 - stores Type / Light in the trail, pushes the history one point back and puts the pair
// (p1, p2) at index 0; Number grows by 1, capped at 29.
//
// Original order: Type, Light[0], Light[1], reads Number, Light[2]; the shift goes from Number - 1
// down to 0 (p1 and then p2, X / Y / Z), without checking capacity first - with Number = 29 it still copies
// index 28 to 29. Number + 1 is read before the copies of the new points and stored whole; only
// afterwards, if >= 29 (signed JL), it becomes 29: two stores, from the original, preserved. All copies
// are 32-bit MOVs (the float bits pass through intact).
void AddBlur(BLUR* b, vec3_t p1, vec3_t p2, vec3_t Light, int Type)
{
    b->Type = Type;
    b->Light[0] = Light[0];
    b->Light[1] = Light[1];
    b->Light[2] = Light[2];

    // DEC / JS (0x0046A901 / 0x0046A905): Number <= 0 skips the shift.
    for (int i = b->Number - 1; i >= 0; i--)
    {
        b->p1[i + 1][0] = b->p1[i][0];
        b->p1[i + 1][1] = b->p1[i][1];
        b->p1[i + 1][2] = b->p1[i][2];
        b->p2[i + 1][0] = b->p2[i][0];
        b->p2[i + 1][1] = b->p2[i][1];
        b->p2[i + 1][2] = b->p2[i][2];
    }

    // 0x0046A94E: Number reread and incremented before copying the new points.
    int Number = b->Number + 1;
    b->p1[0][0] = p1[0];
    b->p1[0][1] = p1[1];
    b->p1[0][2] = p1[2];
    b->p2[0][0] = p2[0];
    b->p2[0][1] = p2[1];
    b->p2[0][2] = p2[2];

    b->Number = Number;
    if (Number >= MAX_BLUR_TAILS - 1)
    {
        b->Number = MAX_BLUR_TAILS - 1;
    }
}

// @ 0x0046A9A0 - owner's weapon trail: continues its live trail or opens a new one in the first
// free slot (no slot, nothing). The existing trail does not have Live / Number / LifeTime reset.
void CreateBlur(CHARACTER* Owner, vec3_t p1, vec3_t p2, vec3_t Light, int Type, bool Short)
{
    for (int i = 0; i < MAX_BLURS; i++)
    {
        BLUR* b = &Blur[i];
        if (b->Live && b->Owner == Owner)
        {
            AddBlur(b, p1, p2, Light, Type);
            return;
        }
    }

    for (int i = 0; i < MAX_BLURS; i++)
    {
        BLUR* b = &Blur[i];
        if (!b->Live)
        {
            b->Owner = Owner;
            b->Live = true;
            b->Number = 0;
            if (Short)
            {
                b->LifeTime = 15;
            }
            else
            {
                b->LifeTime = 30;
            }
            AddBlur(b, p1, p2, Light, Type);
            return;
        }
    }
}

// @ 0x0046AA30 - ages the trails: each tick LifeTime drops by 1; when exhausted, each tick removes one
// point (Number) and, with no points, the trail dies. Both counters are stored before the test
// (DEC / CMP / MOV / JG, signed).
//
// Different from 5.2: there is no point shifting nor MoveObjectBlurs.
void MoveBlurs(void)
{
    for (int i = 0; i < MAX_BLURS; i++)
    {
        BLUR* b = &Blur[i];
        if (b->Live)
        {
            b->LifeTime--;
            if (b->LifeTime <= 0)
            {
                b->Number--;
                if (b->Number <= 0)
                {
                    b->Live = false;
                }
            }
        }
    }
}

// @ 0x0046AA60 - draws each live trail with two or more points as a ribbon of triangle fans
// between p1 and p2, with the light falling along the ribbon when the owner has Level 0.
//
// Different from 5.2: the texture is always BITMAP_BLUR + (Type - 3 if Type > 2) and the blend adds only
// with Type <= 2; there is no BITMAP_BLUR2 nor RenderObjectBlurs.
void RenderBlurs(void)
{
    for (int i = 0; i < MAX_BLURS; i++)
    {
        BLUR* b = &Blur[i];
        if (b->Live)
        {
            int Type = b->Type;
            if (b->Owner->Level == 0 && Type <= 2)
            {
                EnableAlphaBlend();
            }
            else
            {
                EnableAlphaBlendMinus();
            }

            if (Type > 2)
            {
                Type -= 3;
            }

            if (b->Number >= 2)
            {
                BindTexture(BITMAP_BLUR + Type);
                for (int j = 0; j < b->Number - 1; j++)
                {
                    glBegin(GL_TRIANGLE_FAN);

                    // The light (FILD / FIDIV, or the 1.0f) stays on the x87 stack and multiplies the three colors
                    // without going through float - double. TexU is stored as float (FSTP float ptr).
                    double Light;
                    if (b->Owner->Level == 0)
                    {
                        Light = (double)(b->Number - j) / (double)b->Number;
                    }
                    else
                    {
                        Light = 1.f;
                    }
                    glColor3f((float)(Light * b->Light[0]), (float)(Light * b->Light[1]), (float)(Light * b->Light[2]));
                    float TexU = (float)((double)j / (double)b->Number);
                    glTexCoord2f(TexU, 1.f);
                    glVertex3fv(b->p1[j]);
                    glTexCoord2f(TexU, 0.f);
                    glVertex3fv(b->p2[j]);

                    if (b->Owner->Level == 0)
                    {
                        Light = (double)(b->Number - j - 1) / (double)b->Number;
                    }
                    else
                    {
                        Light = 1.f;
                    }
                    glColor3f((float)(Light * b->Light[0]), (float)(Light * b->Light[1]), (float)(Light * b->Light[2]));
                    TexU = (float)((double)(j + 1) / (double)b->Number);
                    glTexCoord2f(TexU, 0.f);
                    glVertex3fv(b->p2[j + 1]);
                    glTexCoord2f(TexU, 1.f);
                    glVertex3fv(b->p1[j + 1]);
                    glEnd();
                }
            }
        }
    }
}

// @ 0x0046AC20 - strike sparks: one 0x498 particle and twenty 0x497 at Position, with the Angle of the
// target tc.
//
// The Type is not read. The offset (0, 50, 0) rotated by Angle and added to Position is computed
// (each sum in FSTP float), but no call uses it: the particles all come out at Position. Each
// loop iteration spends two rand() without using the result (0x0046ACC9 / 0x0046ACCE). All from the original,
// preserved.
void CreateSpark(int Type, CHARACTER* tc, vec3_t Position, vec3_t Angle)
{
    // [ESP+0x0C] / [ESP+0x18] / [ESP+0x24] / [ESP+0x30]
    vec3_t p, Light, Offset;
    float  Matrix[3][4];

    Vector(1.f, 1.f, 1.f, Light);
    CreateParticle(BITMAP_SPARK + 1, Position, tc->Object.Angle, Light, 0, 1.f, NULL);

    Vector(0.f, 50.f, 0.f, Offset);
    AngleMatrix(Angle, Matrix);
    VectorRotate(Offset, Matrix, p);
    VectorAdd(p, Position, p);

    for (int i = 0; i < 20; i++)
    {
        rand();
        rand();
        CreateParticle(BITMAP_SPARK, Position, tc->Object.Angle, Light, 0, 1.f, NULL);
    }
}

// @ 0x0046AD00 - blood of the character that dies: two ground stains (CreatePointer 0x4B5) at the
// origin of the head bone, randomly offset. Type 0x11D (MODEL_MONSTER01 + 15) disappears and releases
// ten 0xC7 effects; Types 0x115 / 0x11C / 0x120 do not bleed.
//
// BoneHead is tested before everything: a model without a head (-1) does nothing, not even Type 0x11D. The
// bone offset (BoneHead * 0x30) comes from the read at the start; Models[Type] and BoneTransform
// are reread each iteration. Draws per iteration, in this order: X, Y, size, rotation (signed
// remainders, IDIV / AND 0x80000003). The size goes to float (FSTP float [ESP], 0x0046AE2F) before the
// rotation draw.
//
// Different from 5.2: only the three excluded Types and 0x11D; without the cases of other versions.
void CreateBlood(OBJECT* o)
{
    int BoneHead = Models[o->Type].BoneHead;
    if (BoneHead == -1)
    {
        return;
    }

    if (o->Type == 0x11D)       // MODEL_MONSTER01 + 15
    {
        o->Live = false;
        for (int i = 0; i < 10; i++)
        {
            CreateEffect(MODEL_ICE_SMALL, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
        }
        return;
    }

    // MODEL_MONSTER01 + 7 / + 14 / + 18
    if (o->Type == 0x115 || o->Type == 0x11C || o->Type == 0x120)
    {
        return;
    }

    for (int i = 0; i < 2; i++)
    {
        // [ESP+0x10] / [ESP+0x1C]
        vec3_t p, Position;
        p[0] = (float)(rand() % 100 - 50);
        int RandY = rand() % 100 - 50;
        p[2] = 0.f;
        p[1] = (float)RandY;
        Models[o->Type].TransformPosition(o->BoneTransform[BoneHead], p, Position, true);

        float Scale = (float)(rand() % 4 + 8) * 0.1f;
        float Rotation = (float)(rand() % 360);
        CreatePointer(BITMAP_BLOOD, Position, Rotation, o->Light, Scale);
    }
}

// @ 0x0046AE70 - fire (Type 0) or smoke (Type 1 / 2, SubType 0 / 2) attached to the object, at the point
// (x, y, z) rotated by o->Angle, randomly offset by -8..7 on each axis. The fire lights the terrain
// around it; the smoke takes the object's own light.
//
// Order of rand(): x, y, z; then, Type 0: % 6, % 2 and (only with even) % 4; Type 1 / 2: % 2. Signed
// remainders (AND 0x8000000F / JNS, CDQ / IDIV), C's %. Type outside 0..2 only spends the first three.
void CreateFire(int Type, OBJECT* o, float x, float y, float z)
{
    // [ESP+0x08] / [ESP+0x14] / [ESP+0x20] / [ESP+0x2C], after the PUSH ESI / EDI
    vec3_t Position, Light, p;
    float  Matrix[3][4];

    AngleMatrix(o->Angle, Matrix);
    p[0] = x;
    p[1] = y;
    p[2] = z;
    VectorRotate(p, Matrix, Position);
    // FLD Position / FADD o->Position / FSTP float, component by component.
    Position[0] = Position[0] + o->Position[0];
    Position[1] = Position[1] + o->Position[1];
    Position[2] = Position[2] + o->Position[2];

    // FILD (rand() % 16 - 8) / FADD Position / FSTP float.
    Position[0] = (float)(rand() % 16 - 8) + Position[0];
    Position[1] = (float)(rand() % 16 - 8) + Position[1];
    Position[2] = (float)(rand() % 16 - 8) + Position[2];

    switch (Type)
    {
    case 0:
    {
        // x87: the product stays on the stack - the FST (0x0046AFF7) stores Light[0] and keeps it, and Light[1] /
        // Light[2] come from the unrounded value (FLD ST0 / FMUL 0.6f; FMUL 0.4f). Hence double.
        double L = (double)(rand() % 6 + 6) * 0.1f;
        Light[0] = (float)L;
        Light[1] = (float)(L * 0.6f);
        Light[2] = (float)(L * 0.4f);
        if (rand() % 2 == 0)
        {
            CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, rand() % 4, 1.f, NULL);
        }
        AddTerrainLight(Position[0], Position[1], Light, 4, PrimaryTerrainLight);
        break;
    }
    case 1:
        if (rand() % 2 == 0)
        {
            CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 0, 1.f, NULL);
        }
        break;
    case 2:
        if (rand() % 2 == 0)
        {
            CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 2, 1.f, NULL);
        }
        break;
    }
}

// @ 0x0046B080 - the Lost Tower skulls: if the hero is walking / running (action 0x0D..0x21) less
// than 50 from the object and Direction[0] is still < 0.1, the skull is pushed away from the hero
// (Direction = -0.4 * distance, HeadAngle = -4 * distance, sound 0x5E); then, on every call,
// Direction and HeadAngle lose 40% (x 0.6) and are added to Position and Angle.
//
// x87 (the original's locals stay on the FPU stack): x and y are the hero - object difference without
// rounding (FLD / FSUB, 0x0046B0C4 / 0x0046B0CB); y is stored as float at [ESP+0x24] (FST,
// 0x0046B0D2) but ST0 stays extended, and the distance uses extended y * rounded y
// (FMUL [ESP+0x24], 0x0046B0D6) + x * x (FLD ST1 / FMUL ST2) - hence x, y double and yMem float. The
// Direction[1] / HeadAngle[0] come from yMem (FLD [ESP+0x30], 0x0046B10C / 0x0046B125); the
// Direction[0] / HeadAngle[1] come from the extended x. In the final step the Direction[0] product stays on the
// stack after the FST (0x0046B14A) and goes straight into the Position[0] sum (FADD, 0x0046B1AC); the other
// five go through memory (FST / FSTP, then FLD).
// NaN: the FCOMP + TEST AH,1 / JZ tests (0x0046B0BF, 0x0046B0EA) enter the branch with unordered,
// so the conditions are `< k || x != x`.
void CheckSkull(OBJECT* o)
{
    float          HeroX = Hero->Object.Position[0];
    float          HeroY = Hero->Object.Position[1];
    unsigned char  Action = Hero->Object.CurrentAction;

    if (Action >= 0x0D && Action <= 0x21 && (o->Direction[0] < 0.1f || o->Direction[0] != o->Direction[0]))
    {
        double x = (double)HeroX - o->Position[0];
        double y = (double)HeroY - o->Position[1];
        float  yMem = (float)y;
        double Distance = sqrt(y * yMem + x * x);

        if (Distance < 50.f || Distance != Distance)
        {
            o->Direction[2] = 0.f;
            o->Direction[0] = (float)(x * -0.4f);
            o->Direction[1] = (float)((double)yMem * -0.4f);
            o->HeadAngle[1] = (float)(x * -4.f);
            o->HeadAngle[0] = (float)((double)yMem * -4.f);
            PlayBuffer(SOUND_BONE2, o, 0);
        }
    }

    // The Direction[0] product stays on the x87 stack (FST, 0x0046B14A) until the final sum (0x0046B1AC).
    double dx = (double)o->Direction[0] * 0.6f;
    o->Direction[0] = (float)dx;
    float dy = (float)((double)o->Direction[1] * 0.6f);
    o->Direction[1] = dy;
    float dz = (float)((double)o->Direction[2] * 0.6f);
    o->Direction[2] = dz;
    float ax = (float)((double)o->HeadAngle[0] * 0.6f);
    o->HeadAngle[0] = ax;
    float ay = (float)((double)o->HeadAngle[1] * 0.6f);
    o->HeadAngle[1] = ay;
    float az = (float)((double)o->HeadAngle[2] * 0.6f);
    o->HeadAngle[2] = az;

    o->Position[0] = (float)(dx + o->Position[0]);
    o->Position[1] = dy + o->Position[1];
    o->Position[2] = dz + o->Position[2];
    o->Angle[0] = ax + o->Angle[0];
    o->Angle[1] = ay + o->Angle[1];
    o->Angle[2] = az + o->Angle[2];
}
