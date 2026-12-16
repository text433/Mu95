// ZzzEffectPoint.cpp - damage numbers (Points). Module of the 0.97d binary of RenderPoints 0x004770D0 and
// MovePoints 0x00477120: after ZzzEffectParticle (RenderParticles 0x004769A0) and before
// ZzzEffectPointer (CreatePointer 0x00477190). In 5.2 CreatePoint / MovePoints / RenderPoints are in
// ZzzEffectPoint.cpp, hence the name.
//
// Ported in this file:
//   0x00477060  CreatePoint  (Ghidra and 5.2 name) - 140.f (0x0054D944) above Position;
//               Unknown48 (Gravity in 5.2) = 10.f (immediate 0x41200000); the color goes in Angle
//   0x004770D0  RenderPoints (Ghidra and 5.2 name; here without argument)
//   0x00477120  MovePoints   (Ghidra and 5.2 name)
//
// RenderPoints: EnableAlphaTest 0x0050C580, DisableDepthTest 0x0050C3F0 (ZzzOpenglUtil), RenderNumber
// 0x0050CFD0 (ZzzOpenglUtil). 0.4f (0x0054D89C) = factor of Alpha over Unknown48.
//
// MovePoints: no calls. 0.3f (0x0054D8A0) = Unknown48 step (Gravity in 5.2), 0.f (0x0054D580),
// 5.f (0x0054D6C8) = Scale step, 15.f (0x0054D828, and the immediate 0x41700000) = Scale floor.
//
// Globals: Points 0x0817F478 (PARTICLE[100], stride 0x70, up to 0x08182038 = Pointers). The loops walk
// with the pointer at +0x48 (RenderPoints) / +0x18 (MovePoints) and read the other fields by offset.

#include "stdafx.h"

// @ 0x00477060 - puts the number Value (-1 = "MISS") in the first free entry of Points, 140 above
// Position, with color Color (in Angle) and size Scale. Full table: nothing.
void CreatePoint(vec3_t Position, int Value, vec3_t Color, float Scale)
{
    for (int i = 0; i < MAX_POINTS; i++)
    {
        PARTICLE* o = &Points[i];
        if (!o->Live)
        {
            o->Live = true;
            o->Type = Value;
            o->Position[0] = Position[0];
            o->Position[1] = Position[1];
            o->Position[2] = Position[2] + 140.f;
            VectorCopy(Color, o->Angle);
            o->Unknown48 = 10.f;
            o->Scale = Scale;
            o->LifeTime = 0;
            return;
        }
    }
}

// @ 0x004770D0 - draws each live damage number: the value (Type) at Position, in color Angle, with
// Alpha = Unknown48 * 0.4f (rounded to float on the stack, FSTP float ptr [ESP]) and size Scale.
//
// Different from 5.2: without the argument (byRenderOneMore) and without the height tests - draws every live one.
void RenderPoints(void)
{
    EnableAlphaTest(true);
    DisableDepthTest();
    for (int i = 0; i < MAX_POINTS; i++)
    {
        PARTICLE* o = &Points[i];
        if (o->Live)
        {
            RenderNumber(o->Position, o->Type, o->Angle, o->Unknown48 * 0.4f, o->Scale);
        }
    }
}

// @ 0x00477120 - after the delay (LifeTime goes below 0), the number rises Unknown48 per tick, the
// Unknown48 drops 0.3 (ran out: erases) and the Scale drops 5, with floor 15.
//
// Different from 5.2: without the bEnableMove test and without Type != -2 - always rises and shrinks. LifeTime is
// decremented on every live iteration; the jump is the DEC's own JNS.
//
// x87: each subtraction is stored by FST (without P) and the comparison uses the value left on the stack, not
// the stored one - hence double. NaN: the TEST AH,0x41 / JZ erases with NaN, and the TEST AH,0x1 / JZ puts 15 with
// NaN; the port writes both conditions with `x != x` (VS2022's < / <= gives false with NaN).
void MovePoints(void)
{
    for (int i = 0; i < MAX_POINTS; i++)
    {
        PARTICLE* o = &Points[i];
        if (o->Live)
        {
            o->LifeTime--;
            if (o->LifeTime < 0)
            {
                o->Position[2] = o->Unknown48 + o->Position[2];

                double Gravity = (double)o->Unknown48 - 0.3f;
                o->Unknown48 = (float)Gravity;
                if (Gravity <= 0.f || Gravity != Gravity)
                {
                    o->Live = false;
                }

                double Scale = (double)o->Scale - 5.f;
                o->Scale = (float)Scale;
                if (Scale < 15.f || Scale != Scale)
                {
                    o->Scale = 15.f;
                }
            }
        }
    }
}
