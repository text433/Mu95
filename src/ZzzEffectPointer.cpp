// ZzzEffectPointer.cpp - pointers on the ground (Pointers). Module of the 0.97d binary from 0x00477190 to
// 0x00477370: between ZzzEffectPoint (RenderPoints 0x004770D0, ZzzEffectPoint.cpp) and
// ZzzEffectSprite (CreateSprite 0x00477370) - the place of 5.2's ZzzEffectPointer.cpp
// (CreatePointer / MovePointers / RenderPointers), hence the name.
//
// Ported in this file:
//   0x00477190  CreatePointer (5.2 name; renamed in Ghidra)
//   0x00477240  MovePointers  (Ghidra and 5.2 name)
//   0x004772F0  RenderPointers (5.2 name; renamed in Ghidra)
//
// Globals: Pointers 0x08182038 (PARTICLE[100], stride 0x70; DAT_ in Ghidra, Pointers in 5.2; the loop
// stops at 0x08184BF8, the start of Sprites).
//
// Constants of CreatePointer: 9999 (0x270F) = initial minimum LifeTime of the oldest search; 1.f
// (0x3F800000) = Alpha; types 0x4B5 / 0x4B6 / 0x4D8 get LifeTime = rand() % 32 + 50 (0x4B5 =
// BITMAP_BLOOD in 5.2; the others without a confirmed name).
//
// MovePointers: RequestTerrainLight 0x004F2EF0 (ZzzLodTerrain). Floats: 0.05f (0x0054D85C) = step of the
// Scale of type 7, 0.1f (0x0054D4F4) = its floor; 0.004f (0x0054D4BC) = growth of 0x4B5; 0.02f
// (0x0054D904) = Alpha per life tick in the last 50. Type 7 = port's BITMAP_CURSOR + 5 (the
// destination marker); 0x4B5 / 0x4B6 / 0x4D8 (blood, blood + 1, footprint in 5.2) raw.
//
// RenderPointers: EnableAlphaBlend 0x0050C610, EnableAlphaTest 0x0050C580, RenderTerrainAlphaBitmap
// 0x004F4140 (ZzzLodTerrain); Bitmaps 0x088A6FC0 (Components at +0x28; 3 = RGB texture, no alpha).

#include "stdafx.h"

// @ 0x00477190 - puts the pointer in the first free entry of Pointers. With the table full, only turns off
// the entry with the smallest LifeTime (the first, on a tie) and exits, without creating the new one.
//
// Original bug preserved: the "oldest" starts with the bits of Type (EDX receives the argument
// at 0x00477190, is never zeroed). With the table full and no LifeTime below 9999, the
// `MOV byte ptr [EDX],0x0` at 0x004771BA stores zero at the numeric address of Type - the port does the same.
//
// LifeTime is only stored for types 0x4B5, 0x4B6 and 0x4D8; in the others the previous entry's stays.
// Float copies by MOV (bits), no x87. The order of the writes is the binary's (0x004771C7-
// 0x0047720B).
void CreatePointer(int Type, vec3_t Position, float Angle, vec3_t Light, float Scale)
{
    int Min = 9999;
    PARTICLE* Oldest = (PARTICLE*)Type;
    for (int i = 0; i < MAX_POINTERS; i++)
    {
        PARTICLE* o = &Pointers[i];
        if (!o->Live)
        {
            o->Live = true;
            o->Type = Type;
            VectorCopy(Position, o->Position);
            VectorCopy(Light, o->Light);
            o->Angle[2] = Angle;
            o->Alpha = 1.f;
            o->Scale = Scale;
            if (Type == 0x4B5 || Type == 0x4B6 || Type == 0x4D8)
            {
                o->LifeTime = rand() % 32 + 50;
            }
            return;
        }
        if (o->LifeTime < Min)
        {
            Min = o->LifeTime;
            Oldest = o;
        }
    }
    Oldest->Live = false;
}

// @ 0x00477240 - the pointers on the ground: the LifeTime of every live one drops 1; type 7 (click destination)
// shrinks 0.05 and disappears below 0.1; 0x4B5 (blood) grows 0.004; 0x4B5 / 0x4B6 / 0x4D8 take the terrain's
// light, disappear with LifeTime <= 0 and fade in the last 50 ticks. Other types only age.
//
// Different from 5.2: in the common block, RequestTerrainLight(Position[0], Position[1], Light) in place of
// Vector(0.1f, 0, 0, Light).
//
// The dispatch is a chain of signed CMP / Jcc: > 0x4B6 only 0x4D8 enters; >= 0x4B5 goes to 0x00477298;
// below, only 7. The JNZ at 0x00477298 reuses the flags of the CMP EAX,0x4B5 that came before (that of
// 0x00477264 through the JGE, or that of 0x00477293 through 0x4D8): only 0x4B5 falls into the growth. The switch below
// reproduces the effect, with 0x4B5 falling into the common block.
//
// x87: in type 7 the FST stores the Scale and the comparison uses the stack value (double); with NaN, the TEST
// AH,0x1 / JZ deletes (`x != x`). The common block's LifeTime is re-read after the call.
void MovePointers(void)
{
    for (int i = 0; i < MAX_POINTERS; i++)
    {
        PARTICLE* o = &Pointers[i];
        if (!o->Live)
        {
            continue;
        }

        o->LifeTime--;

        switch (o->Type)
        {
        case 7:
        {
            double Scale = (double)o->Scale - 0.05f;
            o->Scale = (float)Scale;
            if (Scale < 0.1f || Scale != Scale)
            {
                o->Live = false;
            }
            break;
        }
        case 0x4B5:
            o->Scale = o->Scale + 0.004f;
            // continues in the common block
        case 0x4B6:
        case 0x4D8:
        {
            RequestTerrainLight(o->Position[0], o->Position[1], o->Light);
            int LifeTime = o->LifeTime;
            if (LifeTime <= 0)
            {
                o->Live = false;
            }
            if (LifeTime < 50)
            {
                // FILD LifeTime / FMUL 0.02f / FSTP float: the integer enters without rounding to float.
                o->Alpha = (float)((double)LifeTime * 0.02f);
            }
            break;
        }
        }
    }
}

// @ 0x004772F0 - draws the live pointers lying on the ground (RenderTerrainAlphaBitmap), with blend
// for RGB texture (Components == 3) and alpha test for the others.
//
// Different from 5.2: RenderTerrainAlphaBitmap without the Height argument (8 arguments). The angle goes
// negated (FLD / FCHS / FSTP float straight into the argument).
void RenderPointers(void)
{
    EnableAlphaBlend();
    for (int i = 0; i < MAX_POINTERS; i++)
    {
        PARTICLE* o = &Pointers[i];
        if (o->Live)
        {
            if (Bitmaps[o->Type].Components == 3)
            {
                EnableAlphaBlend();
            }
            else
            {
                EnableAlphaTest(true);
            }
            RenderTerrainAlphaBitmap(o->Type, o->Position[0], o->Position[1], o->Scale, o->Scale, o->Light, -o->Angle[2], o->Alpha);
        }
    }
}
