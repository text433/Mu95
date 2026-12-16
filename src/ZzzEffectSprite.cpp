// ZzzEffectSprite.cpp - sprites (Sprites). Module of the 0.97d binary of CreateSprite 0x00477370,
// RenderSprite 0x00477420, RenderSprites 0x004774E0 and CheckSprites 0x00477540 - the same sequence
// as 5.2's zzzeffectsprite.cpp (CreateSprite, RenderSprite(o, Owner), RenderSprites,
// CheckSprites), hence the name. Before it comes ZzzEffectPointer (CreatePointer / MovePointers around
// 0x00477190-0x00477240; ZzzEffectPointer.cpp); after it, ZzzInfomation (0x00477560).
//
// Ported in this file:
//   0x00477370  CreateSprite  (Ghidra and 5.2 name)
//   0x00477420  RenderSprite  (5.2's RenderSprite(o, Owner); FUN_ in Ghidra)
//   0x004774E0  RenderSprites (Ghidra and 5.2 name)
//   0x00477540  CheckSprites  (Ghidra and 5.2 name)
//
// Calls: EnableAlphaBlend 0x0050C610, EnableAlphaBlendMinus 0x0050C690, EnableAlphaTest
// 0x0050C580; RenderSprite(Texture, ...) 0x0050CC10 (the one of ZzzOpenglUtil.cpp).
//
// Globals: Sprites 0x08184BF8 (OBJECT[1000], stride 0x1BC; the RenderSprites loop walks with the
// pointer at +0x04 up to 0x081F125C, the CreateSprite one at +0x00 up to 0x081F1258); Bitmaps 0x088A6FC0
// (stride 0x38: Width at 0x088A6FE0, Height at 0x088A6FE4).
//
// RenderSprite constants: 0.1f (0x0054D4F4), AnimationFrame step; 1.f (0x0054D56C) and 0.2f
// (0x0054D6DC), the limits; u, v = 0 and uWidth, vHeight = 1 (the whole texture square).

#include "stdafx.h"

// @ 0x00477370 - puts the sprite in the first free Sprites entry and returns its index (0 with the
// table full - the same value as index 0, as in 5.2).
//
// Different from 5.2: only the order of the writes (the binary's, 0x00477394-0x0047740B).
int CreateSprite(int Type, vec3_t Position, float Scale, vec3_t Light, OBJECT* Owner, float Rotation, int SubType)
{
    for (int i = 0; i < MAX_SPRITES; i++)
    {
        OBJECT* o = &Sprites[i];
        if (!o->Live)
        {
            o->Type = Type;
            o->SubType = SubType;
            o->Owner = Owner;
            o->Scale = Scale;
            o->Angle[2] = Rotation;
            o->Live = true;
            o->AnimationFrame = 1.f;
            VectorCopy(Position, o->Position);
            VectorCopy(Position, o->StartPosition);    // StartPosition in 5.2
            VectorCopy(Light, o->Light);
            return i;
        }
    }
    return 0;
}

// @ 0x00477420 - grows (Visible on) or shrinks the sprite's size by 0.1 per drawing, between
// 0.2 and 1, and draws the Type texture at its size times Scale. Owner is not read.
//
// Different from 5.2: no BITMAP_FORMATION_MARK and the other special cases; always the whole square.
void RenderSprite(OBJECT* o, OBJECT* Owner)
{
    // FADD / FST float / FCOMP: AnimationFrame is stored rounded, but the comparison uses the value
    // that stayed in the register - hence the sum in double.
    if (o->Visible)
    {
        double Frame = (double)o->AnimationFrame + 0.1f;
        o->AnimationFrame = (float)Frame;
        // TEST AH,0x41 / JNZ: only clamps to 1 if Frame > 1 (with NaN it does not clamp).
        if (Frame > 1.f)
        {
            o->AnimationFrame = 1.f;
        }
    }
    else
    {
        double Frame = (double)o->AnimationFrame - 0.1f;
        o->AnimationFrame = (float)Frame;
        // TEST AH,0x01 / JZ: clamps to 0.2 if Frame < 0.2 - and also with NaN (unordered sets C0).
        if (Frame < 0.2f || Frame != Frame)
        {
            o->AnimationFrame = 0.2f;
        }
    }

    // FLD Scale / FMUL AnimationFrame: the product stays on the x87 stack (double); each side goes from it
    // straight to the argument's float (FSTP float ptr [ESP]).
    double Scale = (double)o->Scale * o->AnimationFrame;
    BITMAP_t* b = &Bitmaps[o->Type];
    RenderSprite(o->Type, o->Position, (float)(Scale * b->Width), (float)(Scale * b->Height), o->Light, o->Angle[2], 0.f, 0.f, 1.f, 1.f);
}

// @ 0x004774E0 - draws each live sprite, with the SubType blend (0 add, 1 subtract, 2 alpha), and
// releases it right after: the sprite lasts one drawing.
//
// Different from 5.2: no byRenderOneMore argument, no BITMAP_FORMATION_MARK and no SubType 3.
void RenderSprites(void)
{
    for (int i = 0; i < MAX_SPRITES; i++)
    {
        OBJECT* o = &Sprites[i];
        if (o->Live)
        {
            if (o->SubType == 0)
            {
                EnableAlphaBlend();
            }
            else if (o->SubType == 1)
            {
                EnableAlphaBlendMinus();
            }
            else if (o->SubType == 2)
            {
                EnableAlphaTest(true);
            }
            RenderSprite(o, o->Owner);
            o->Live = false;
        }
    }
}

// @ 0x00477540 - marks every live sprite as visible (Visible = 1).
void CheckSprites(void)
{
    for (int i = 0; i < MAX_SPRITES; i++)
    {
        OBJECT* o = &Sprites[i];
        if (o->Live)
        {
            o->Visible = true;
        }
    }
}
