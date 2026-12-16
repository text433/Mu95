// GOBoid.cpp - the "bugs" (the little critter that follows the player) and the boids. Module of the 0.97d binary that
// comes after ZzzObject (ReleaseSceneModels 0x004FB280; the exact boundary, 0x004FB3A0 or
// 0x004FB580, was not checked): DeleteBug 0x004FB580, CreateBug 0x004FB5B0, MoveBugs 0x004FB7D0,
// RenderBugs 0x004FBF50, RenderBoids 0x004FC080, MoveBoids 0x004FC460... In 5.2 these functions (and
// the fish) are in GOBoid.cpp - hence the name. The neighbors not yet ported are in
// globals.cpp.
//
// Ported in this file:
//   0x004FB580  DeleteBug  (Ghidra and 5.2 name)
//   0x004FB5B0  CreateBug  (Ghidra and 5.2 name)
//   0x004FB7D0  MoveBugs   (Ghidra and 5.2 name)
//   0x004FBF50  RenderBugs (Ghidra and 5.2 name)
//   0x004FC060  DeleteBoids (Ghidra and 5.2 name); global Boids 0x0889AFD0
//   0x004FC080  RenderBoids (Ghidra and 5.2 name)
//   0x004FC460  MoveBoids   (Ghidra and 5.2 name)
//   0x004FD7E0  RenderFishs (Ghidra and 5.2 name)
//   0x004FD900  MoveFishs   (Ghidra and 5.2 name)
//
// Calls: RequestTerrainHeight 0x004F2A90 and TestFrustrum2D 0x004F4580 (ZzzLodTerrain), RenderObjectModel 0x004F75C0 (ZzzObject), CreateSprite 0x00477370
// (ZzzEffectSprite); CRT rand 0x0053D633. MoveBugs: Alpha 0x0043D5D0, SetAction 0x0043D830,
// CreateAngle 0x0043D060 and TurnAngle2 0x0043D1C0 (ZzzAI), BMD::PlayAnimation 0x0043FAB0, CreateParticle
// 0x004731A0, TERRAIN_INDEX_REPEAT 0x004F2050, AngleMatrix 0x004F5340, VectorRotate 0x004F5640;
// __ftol 0x0053D6A8.
//
// Globals: Butterfles 0x088A0538 (OBJECT[10], stride 0x1BC; RenderBugs walks with the pointer at
// +0x160, from 0x088A0698 to 0x088A17F0; MoveBugs at Owner, +0xFC, from 0x088A0634 to 0x088A178C).
// MoveBugs: SceneFlag 0x0055C540, Models 0x05D9D3BC, TerrainWall 0x0888AF90, World 0x005557B8.
//
// MoveBugs constants: types 175 (0xAF; spark 0x4C4 with light 0.4 / 0.6 / 1, radius 100), 195 /
// 267 (mounts that copy the owner), MODEL_HELPER / MODEL_HELPER + 1 (follow the owner, radius 150).
// 0.01f (0x0054D594) position -> tile; 0.1f (0x0054D4F4) fade and Z direction step; 10.f / 30.f
// (0x0054D488 / 0x0054D834) lower the 267; 0.34f (0x3EAE147B) Velocity; 20.f maximum turn;
// -0.1f (0x0054D9BC) Y direction; 100.f / 200.f (0x0054D4F0 / 0x0054D844) height range above the
// owner, 1.5f (0x0054D8DC) the Z direction step.
//
// Constants: MODEL_PLAYER (390) and MODEL_HELPER (816, 0x330) - the only ones accepted; 0x331 =
// MODEL_HELPER + 1. 195 / 267: scale 0.9f (in 5.2 the same branch is MODEL_PEGASUS / MODEL_UNICON;
// names not checked against the 0.97d numbering). CreateBug: scale 0.7f, LifeTime 30,
// light 3.f, Velocity 0.5f. RenderBugs: 0.01f (0x0054D4F8, position -> tile and luminosity), range
// -20.f; sprite 0x47E (1150; BITMAP_LIGHT in 5.2, name not checked) with light 0.5 / 0.8 / 0.6
// (0x0054D504 / 0x0054D530 / 0x0054D534) of the luminosity.
//
// SpdMu97x graft points (petextended): RenderObjectModel CALL in RenderBugs 0x004FBFC9; PlayAnimation CALL
// 0x004FBD29 and entry of the "follow the owner" 0x004FBD32 in MoveBugs.
//
// Boids and fish - calls: RenderPartObjectBodyColor 0x004FF9C0, BMD::TransformPosition
// 0x0043F9B0, BMD::RenderBodyShadow 0x00440F00, EnableAlphaTest 0x0050C580, glColor4f (IAT
// 0x0054D2FC, a slot that the DLL does not swap), CreateEffect 0x0045F7C0, PlayBuffer 0x00404A60,
// AddTerrainLight 0x004F2C50, LoadMonsterAssets 0x005046F0, CreateJoint 0x0046BEC0, absf 0x0050D900,
// MoveBoid 0x0043D690 (globals.cpp).
//
// Boid globals: Boids 0x0889AFD0 (OBJECT[40]; RenderBoids walks with the pointer at Alpha, +0x168,
// from 0x0889B138 to 0x0889F698), Fishs 0x088A21B0 (OBJECT[10]; RenderFishs walks at Type, +0x02;
// MoveFishs at Light, +0xE8, to 0x088A33F0), EnableEvent 0x088A3310, MoveSceneFrame 0x088A6F20,
// Hero 0x08033C40, WorldTime 0x05D9B46C, BoneTransform 0x06EE5100 (bones 1 and 11), PrimaryTerrainLight
// 0x086CA928, TerrainMappingLayer1 0x085BA5D4, TerrainWall 0x0888AF90.
//
// Boid and fish constants: the model types (0xAE Lorencia eagle, 0xAF Noria, 0xB0
// Dungeon / Lost Tower bat, 0xB6 / 0xB7 Atlans, 0xB8 Blood Castle, 0x10A the one of world 10,
// 0x12D the event bird; fish 0xB1 / 0xB2 / 0xB3 / 0xB5 and 0xB8..0xBD), the sprites 0x47E /
// 0x4A7, the particle 0x4AB, the effect 0xBF, the trail 0x4EA and the sounds 12 / 13 / 14 / 15 / 46 / 109 /
// 294 stay raw (names not checked in 0.97d). LifeTime, Gravity and AI are those of 5.2; Gravity
// is read by MoveBoid as the maximum turn and AI is the eagle's state 0..3. .rdata floats: 90.f
// (0x0054D830) the drawing turn; 0.01f (0x0054D4F8 / 0x0054D594) position -> tile; 1500.f / 4000.f /
// 600.f the death / event / sound distances; 0.0003f (0x0054DD20) the phase of the 0x10A curve.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Sound/DSPlaySound.h"

// @ 0x004FB580 - turns off every Butterfles bug whose owner is Owner (does not stop at the first).
void DeleteBug(OBJECT* Owner)
{
    for (int i = 0; i < MAX_BUTTERFLES; i++)
    {
        OBJECT* o = &Butterfles[i];
        if (o->Live && o->Owner == Owner)
        {
            o->Live = false;
        }
    }
}

// @ 0x004FB5B0 - puts the bug Type of Owner in the first free Butterfles entry (only for a player
// owner or MODEL_HELPER itself), with the starting position that the type asks for.
//
// Different from 5.2: all in one function (no CreateBugSub, no Chaos Castle test); only the cases
// 195 / 267, MODEL_HELPER and MODEL_HELPER + 1. LinkBone is not read. Order of the writes: that of the
// binary (0x004FB5EF-0x004FB69B).
void CreateBug(int Type, vec3_t Position, OBJECT* Owner, int SubType, int LinkBone)
{
    if (Owner->Type != MODEL_PLAYER && Type != MODEL_HELPER)
    {
        return;
    }

    for (int i = 0; i < MAX_BUTTERFLES; i++)
    {
        OBJECT* o = &Butterfles[i];
        if (!o->Live)
        {
            o->SubType = SubType;
            o->HiddenMesh = -1;
            o->BlendMesh = -1;
            o->BlendMeshLight = 1.f;
            o->AlphaTarget = 1.f;
            o->Type = Type;
            o->Live = true;
            o->Visible = false;
            o->LightEnable = true;
            o->ContrastEnable = false;
            o->AlphaEnable = false;
            o->EnableBoneMatrix = false;
            o->Owner = Owner;
            o->Scale = 0.7f;
            o->LifeTime = 30;                      // LifeTime in 5.2
            o->Alpha = 0.f;
            VectorCopy(Position, o->Position);
            VectorCopy(Owner->Angle, o->Angle);
            o->PriorAnimationFrame = 0.f;
            o->AnimationFrame = 0.f;
            Vector(3.f, 3.f, 3.f, o->Light);
            o->Velocity = 0.5f;

            // The switch is on the stored Type (MOVSX of the word, 0x004FB679), not on the received int.
            switch (o->Type)
            {
            case 195:
            case 267:
                o->Scale = 0.9f;
                break;
            case MODEL_HELPER:
                o->BlendMesh = 1;
                // Each coordinate: FILD of the remainder + FADD of the owner's, one rounding (FSTP float).
                // The three rand() calls in order, one per line.
                o->Position[0] = Owner->Position[0] + (float)(rand() % 512 - 256);
                o->Position[1] = Owner->Position[1] + (float)(rand() % 512 - 256);
                o->Position[2] = Owner->Position[2] + (float)(rand() % 128 + 128);
                break;
            case MODEL_HELPER + 1:
                o->Position[0] = Owner->Position[0] + (float)(rand() % 128 - 64);
                o->Position[1] = Owner->Position[1] + (float)(rand() % 128 - 64);
                o->Position[2] = Owner->Position[2];
                {
                    // The height goes from ST0 to a float (FSTP float ptr [esp + 0x14]) before the rand().
                    float Height = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
                    o->Position[2] = Height + (float)(rand() % 100);
                }
                break;
            }
            return;
        }
    }
}

// @ 0x004FB7D0 - moves the live bugs: the mounts (195 / 267) copy the owner's position, angle and action;
// 175 emits sparks; MODEL_HELPER / MODEL_HELPER + 1 fly behind the owner. All animate.
//
// Different from 5.2: all in one function (no MoveBug), without the Doppelganger return and only the types
// below. In the main scene, a bug whose owner died or is not a player (Kind 1, KIND_PLAYER in 5.2)
// dies before Alpha.
void MoveBugs(void)
{
    // The follow radius lives in a frame slot that only the types 175 / MODEL_HELPER / MODEL_HELPER + 1
    // write; those that follow the owner always write it first (150), as in the original.
    float FlyRange;

    for (int i = 0; i < MAX_BUTTERFLES; i++)
    {
        OBJECT* o = &Butterfles[i];
        if (!o->Live)
        {
            continue;
        }

        if (SceneFlag == MAIN_SCENE)
        {
            if (!o->Owner->Live || o->Owner->Kind != 1)
            {
                o->Live = false;
                continue;
            }
        }

        Alpha(o);

        // Only the owner's X and Y, read after Alpha (0x004FB81C-0x004FB826).
        vec3_t TargetPosition;
        TargetPosition[0] = o->Owner->Position[0];
        TargetPosition[1] = o->Owner->Position[1];

        // The model is of this iteration's Type, computed before the dispatch (0x004FB847).
        BMD* b = &Models[o->Type];

        vec3_t Light;
        switch (o->Type)
        {
        case 175:
            FlyRange = 100.f;
            Vector(0.4f, 0.6f, 1.f, Light);
            if (rand() % 2 == 0)
            {
                CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, Light, 1, 1.f, NULL);
            }
            break;
        case 195:
        case 267:   // MODEL_PEGASUS / MODEL_UNICON in 5.2 (names not checked in 0.97d)
        {
            // The products go from the x87 stack straight to __ftol, without passing through float: double. y is
            // converted before x (0x004FB8C9-0x004FB8E1).
            int y = (int)((double)o->Owner->Position[1] * 0.01f);
            int x = (int)((double)o->Owner->Position[0] * 0.01f);

            // Bit 0x01 of TerrainWall: safe zone (TW_SAFEZONE in 5.2). It only erases the bug: it does not copy
            // position, angle or action, and Velocity / Live stay as they are.
            if ((TerrainWall[TERRAIN_INDEX_REPEAT(x, y)] & 0x01) == 0x01)
            {
                o->Alpha = 0.f;
                break;
            }

            // Teleport 1 / 2: TELEPORT_BEGIN / TELEPORT in 5.2.
            if (o->Owner->Teleport == 1 || o->Owner->Teleport == 2)
            {
                // FST stores the rounded Alpha, but FCOMP compares the difference still on the x87 stack
                // (double). TEST AH,0x1 (0x004FB931): negative or NaN zeroes.
                double Fade = (double)o->Alpha - 0.1f;
                o->Alpha = (float)Fade;
                if (!(Fade >= 0.f))
                {
                    o->Alpha = 0.f;
                }
            }
            else
            {
                o->Alpha = 1.f;
            }

            o->Position[0] = o->Owner->Position[0];
            o->Position[1] = o->Owner->Position[1];
            // FST float ptr [ESP + 0x14] and FSTP into the bug: the owner's height goes in whole before the adjustment.
            float Height = o->Owner->Position[2];
            o->Position[2] = Height;
            if (o->Type == 267)
            {
                if (World == WD_8TARKAN || World == WD_10HEAVEN)
                {
                    o->Position[2] = Height - 10.f;
                }
                else if (World != -1)
                {
                    o->Position[2] = Height - 30.f;
                }
            }
            VectorCopy(o->Owner->Angle, o->Angle);

            // Owner's action (BYTE, unsigned ranges). The numbers are actions of MODEL_PLAYER of 0.97d
            // with no checked name: 13..33 and 80 / 81 walking, 64 / 65, 34..55.
            BYTE Action = o->Owner->CurrentAction;
            if ((Action >= 13 && Action <= 33) || Action == 80 || Action == 81)
            {
                if (o->Type == 267 && (World == WD_8TARKAN || World == WD_10HEAVEN))
                {
                    SetAction(o, 3);
                }
                else
                {
                    SetAction(o, 2);
                }

                if (rand() % 2 == 0 && World != WD_10HEAVEN)
                {
                    // Hoof dust. Each coordinate: FILD of the remainder + FADD of the bug's, one
                    // rounding (FSTP float). World is reread after the third rand().
                    vec3_t Position;
                    Vector(1.f, 1.f, 1.f, Light);
                    Position[0] = (float)(rand() % 64 - 32) + o->Position[0];
                    Position[1] = (float)(rand() % 64 - 32) + o->Position[1];
                    Position[2] = (float)(rand() % 32 - 16) + o->Position[2];
                    if (World == WD_2DEVIAS)
                    {
                        CreateParticle(BITMAP_SMOKE, Position, o->Angle, Light, 0, 1.f, NULL);
                    }
                    else
                    {
                        CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, Light, 0, 1.f, NULL);    // BITMAP_SMOKE + 1 in 5.2
                    }
                }
            }
            else if (Action == 64 || Action == 65)
            {
                // Without the type test (0x004FBAAC): applies to 195 too.
                if (World == WD_8TARKAN || World == WD_10HEAVEN)
                {
                    SetAction(o, 7);
                }
                else
                {
                    SetAction(o, 6);
                }
            }
            else if (Action >= 34 && Action <= 55)
            {
                if (o->Type == 267)
                {
                    if (World == WD_8TARKAN || World == WD_10HEAVEN)
                    {
                        SetAction(o, 5);
                    }
                    else
                    {
                        SetAction(o, 4);
                    }
                }
                else
                {
                    SetAction(o, 3);
                }
            }
            else
            {
                if (o->Type == 267 && (World == WD_8TARKAN || World == WD_10HEAVEN))
                {
                    SetAction(o, 1);
                }
                else
                {
                    SetAction(o, 0);
                }
            }

            // Even if Live is zeroed here, the animation below still runs in this iteration.
            o->Velocity = 0.34f;
            o->Live = o->Owner->Live;
            break;
        }
        case MODEL_HELPER:
        {
            // Four 0x497 sparks (BITMAP_SPARK in 5.2) around the bug. X and Y pass through float
            // (FSTP) before the sum; Z stays integer and goes to the stack (FILD) - no difference in value.
            vec3_t HelperLight;
            Vector(0.4f, 0.4f, 0.4f, HelperLight);
            for (int j = 0; j < 4; j++)
            {
                vec3_t Position;
                Position[0] = (float)(rand() % 16 - 8);
                Position[1] = (float)(rand() % 16 - 8);
                int Random = rand() % 16 - 8;
                Position[0] = Position[0] + o->Position[0];
                Position[1] = Position[1] + o->Position[1];
                Position[2] = (float)Random + o->Position[2];
                CreateParticle(BITMAP_SPARK, Position, o->Angle, HelperLight, 1, 1.f, NULL);
            }
        }
            // no break: falls into MODEL_HELPER + 1 (0x004FBCED)
        case MODEL_HELPER + 1:
            FlyRange = 150.f;
            break;
        }

        b->CurrentAction = o->CurrentAction;
        b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, o->Velocity, o->Position, o->Angle);

        if (o->Type != MODEL_HELPER && o->Type != MODEL_HELPER + 1)
        {
            continue;
        }

        float x = o->Position[0];   // [ESP + 0x1C]
        float y = o->Position[1];   // [ESP + 0x18]

        // Differences, squares and sum on the x87 stack (0x004FBD48-0x004FBD68): double. FST stores a
        // float copy of the distance; the first comparison uses the sum still on the stack.
        double dx = (double)TargetPosition[0] - x;
        double dy = (double)TargetPosition[1] - y;
        double DistanceExt = dy * dy + dx * dx;
        float Distance = (float)DistanceExt;
        float Range = FlyRange * FlyRange;      // FSTP float ptr [ESP + 0x14]
        // TEST AH,0x1 + JNZ (0x004FBD84): less or NaN jumps, like the >= here.
        if (DistanceExt >= Range)
        {
            float Angle = (float)CreateAngle(x, y, TargetPosition[0], TargetPosition[1]);   // FSTP float
            o->Angle[2] = (float)TurnAngle2(o->Angle[2], Angle, 20.f);
        }

        AngleMatrix(o->Angle, o->Matrix);
        vec3_t p;
        VectorRotate(o->Direction, o->Matrix, p);
        VectorAdd(p, o->Position, o->Position);

        o->Position[2] = (float)(rand() % 16 - 8) + o->Position[2];

        if (rand() % 32 == 0)
        {
            // Second comparison: with the already-rounded distance (FLD float ptr [ESP + 0x24]).
            // TEST AH,0x1 + JNZ (0x004FBE41): less or NaN goes to the near case, like the else here.
            if (Distance >= Range)
            {
                o->Direction[1] = (float)(rand() % 64 + 128) * -0.1f;
            }
            else
            {
                // The product passes through float (FSTP [ESP + 0x20]) before the angle's rand().
                float DirectionY = (float)(rand() % 64 + 16) * -0.1f;
                o->Angle[2] = (float)(rand() % 360);
                o->Direction[1] = DirectionY;
            }
            o->Direction[0] = 0.f;
            o->Direction[2] = (float)(rand() % 64 - 32) * 0.1f;
        }

        // The height sums stay on the x87 stack until the FCOMP: double.
        // TEST AH,0x41 (0x004FBEFA): only the ordered greater goes up; NaN does not, like the > here.
        if ((double)o->Owner->Position[2] + 100.f > o->Position[2])
        {
            o->Direction[2] += 1.5f;
        }
        // TEST AH,0x1 + JZ (0x004FBF1F): less OR unordered goes down - here the !(>=).
        if (!((double)o->Owner->Position[2] + 200.f >= o->Position[2]))
        {
            o->Direction[2] -= 1.5f;
        }
    }
}

// @ 0x004FBF50 - draws the live bugs in the view frustum (the result stays in o->Visible) whose owner
// is a player (or that are MODEL_HELPER); MODEL_HELPER also gets a light sprite per drawing.
//
// Different from 5.2: no bForceRender, no per-scene scale swap and no Cloaking state
// (RenderObjectModel always with 0, 0, 0); a bug that fails the owner test is only skipped.
void RenderBugs(void)
{
    for (int i = 0; i < MAX_BUTTERFLES; i++)
    {
        OBJECT* o = &Butterfles[i];
        if (o->Live)
        {
            // Each argument goes from the x87 stack straight to the argument's float (FSTP float ptr [ESP]).
            o->Visible = TestFrustrum2D(o->Position[0] * 0.01f, o->Position[1] * 0.01f, -20.f);
            if (o->Visible)
            {
                if (o->Owner->Type == MODEL_PLAYER || o->Type == MODEL_HELPER)
                {
                    RenderObjectModel(o, 0, 0, 0);

                    // The rand() and the luminosity come before the type test (0x004FBFD1-0x004FBFF0);
                    // the luminosity stays on the x87 stack (double) and each color goes from it straight to the
                    // Light float.
                    double Luminosity = (double)(rand() % 30 + 70) * 0.01f;
                    if (o->Type == MODEL_HELPER)
                    {
                        vec3_t Light;
                        Light[0] = (float)(Luminosity * 0.5f);
                        Light[1] = (float)(Luminosity * 0.8f);
                        Light[2] = (float)(Luminosity * 0.6f);
                        CreateSprite(BITMAP_LIGHT, o->Position, 1.f, Light, o, 0.f, 0);   // 1150
                    }
                }
            }
        }
    }
}

// @ 0x004FC060 - erases the birds: zeroes only Live of the 40 Boids (from 0x0889AFD0 to the exclusive
// limit 0x0889F530, stride 0x1BC). Nothing else is cleared.
void DeleteBoids(void)
{
    for (int i = 0; i < MAX_BOIDS; i++)
    {
        Boids[i].Live = false;
    }
}

// @ 0x004FC080 - draws the live boids in the view frustum (the result stays in o->Visible), with the
// glow / sparks of some types and the shadow (outside world 10). Angle[2] gets +90 only during
// the drawing, for every boid except Type 0x10A.
void RenderBoids(void)
{
    vec3_t p;
    vec3_t Light;
    vec3_t Position;
    vec3_t SpriteLight;

    for (int i = 0; i < MAX_BOIDS; i++)
    {
        OBJECT* o = &Boids[i];

        if (o->Type != 0x10A)
        {
            o->Angle[2] += 90.f;
        }

        if (o->Live)
        {
            // Each argument goes from the x87 stack straight to the argument's float (FSTP float ptr [ESP]).
            o->Visible = TestFrustrum2D(o->Position[0] * 0.01f, o->Position[1] * 0.01f, -20.f);
            if (o->Visible)
            {
                // 0x004FC102: the visible 0x10A jumps straight to the next - neither draws nor (since it
                // did not turn) undoes the turn.
                if (o->Type == 0x10A)
                {
                    continue;
                }

                RenderObjectModel(o, 1, 0, 0);

                if (o->Type == 0x12D && o->SubType == 1)
                {
                    RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_BRIGHT | RENDER_METAL, 1.f, -1);
                    RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_BRIGHT | RENDER_CHROME, 1.f, -1);
                }

                if (o->Type == 0xAF)
                {
                    // The luminosity stays on the x87 stack (double); each color goes from it straight to the
                    // float. The second and third are the same product (FST + FSTP).
                    double Luminosity = (double)(rand() % 32 + 64) * 0.01f;
                    SpriteLight[0] = (float)(Luminosity * 0.2f);
                    SpriteLight[1] = (float)(Luminosity * 0.4f);
                    SpriteLight[2] = (float)(Luminosity * 0.4f);
                    CreateSprite(BITMAP_LIGHT, o->Position, 1.f, SpriteLight, o, 0.f, 0);     // 1150
                }

                // Computed before the event test (0x004FC1E7) and used in the rest of the iteration.
                BMD* b = &Models[o->Type];

                if (EnableEvent && o->Type == 0x12D)
                {
                    Position[0] = 0.f;
                    Position[1] = -50.f;
                    Position[2] = 0.f;
                    b->TransformPosition(BoneTransform[11], Position, p, false);
                    Light[0] = 1.f;
                    Light[1] = 0.f;
                    Light[2] = 0.f;
                    CreateSprite(BITMAP_LIGHTNING + 1, p, 1.f, Light, o, 0.f, 0);
                    Light[0] = 1.f;
                    Light[1] = 1.f;
                    Light[2] = 1.f;
                    CreateParticle(BITMAP_FIRE, p, o->Angle, Light, 0, 1.f, NULL);
                }

                if (o->Type == 0xB8)
                {
                    Position[0] = -5.f;
                    Position[1] = 0.f;
                    Position[2] = 0.f;
                    b->TransformPosition(BoneTransform[1], Position, p, true);
                    // FST stores Light[0] and the value continues extended into Light[1] (double).
                    double Luminosity = (double)(rand() % 32 + 128) * 0.01f;
                    Light[2] = 0.f;
                    Light[0] = (float)Luminosity;
                    Light[1] = (float)(Luminosity * 0.2f);
                    CreateSprite(BITMAP_LIGHT, p, 0.1f, Light, o, 0.f, 0);
                    Position[0] = 5.f;
                    Position[1] = 0.f;
                    Position[2] = 0.f;
                    b->TransformPosition(BoneTransform[1], Position, p, true);
                    CreateSprite(BITMAP_LIGHT, p, 0.1f, Light, o, 0.f, 0);
                }

                if (World != WD_10HEAVEN)
                {
                    EnableAlphaTest(true);
                    glColor4f(0.f, 0.f, 0.f, 0.2f);
                    p[0] = o->Position[0];
                    p[1] = o->Position[1];
                    p[2] = o->Position[2];
                    // The height goes rounded to the vector's float (FSTP [ESP+0x20]).
                    p[2] = (float)RequestTerrainHeight(p[0], p[1]);
                    b->BodyOrigin[0] = p[0];
                    b->BodyOrigin[1] = p[1];
                    b->BodyOrigin[2] = p[2];
                    b->RenderBodyShadow(-1, -1);
                }
            }
        }

        // 0x004FC426: reached with the boid dead, invisible or after the drawing.
        if (o->Type != 0x10A)
        {
            o->Angle[2] -= 90.f;
        }
    }
}

// @ 0x004FC460 - creates and moves the Boids (eagles, bats, Atlans birds, the event
// bird 0x12D...). Outside worlds 7 and 10 only the first 5; in 10, the first 13.
//
// Two early exits of the original, preserved: on the world 7 spawn with the hero at y >= 128 tiles
// the boid stays dead and the function returns; on the world 10 spawn with i < 3 the event bird is born and
// the function returns. In both cases the following boids stay still in this frame.
void MoveBoids(void)
{
    vec3_t p;
    vec3_t Angle;
    vec3_t Light;
    vec3_t Out;

    // DELIBERATE DEVIATION: 0x004FC463-0x004FC644 - the original reads MoveSceneFrame (0x088A6F20) between
    // the memory protection routines (g_ProtHash 0x055C4C20: virtual hash, ProtHash584_Insert /
    // ProtHash584_FindIndex, ProtHash4_Decrypt / ProtHash4_Encrypt, CErrorReport_Write "Hash table
    // full - GetIndex"). Anti-trainer, not game logic: here it reads directly. The local copy
    // ([ESP+0x28]) is the binary's; only the Type 0x10A curve uses it.
    int Frame = MoveSceneFrame;

    if (EnableEvent)
    {
        CHARACTER* c = Hero;    // loaded before the rand() calls (0x004FC651)
        if (rand() % 40 == 0)
        {
            p[0] = (float)((double)(rand() % 600 - 200) + Hero->Object.Position[0]);
            p[1] = (float)((double)(rand() % 400 + 200) + Hero->Object.Position[1]);
            p[2] = Hero->Object.Position[2] + 300.f;
            Angle[0] = 0.f;
            Angle[1] = 0.f;
            Angle[2] = 0.f;
            Light[0] = 1.f;
            Light[1] = 1.f;
            Light[2] = 1.f;
            CreateEffect(MODEL_FIRE, p, Angle, Light, 3, NULL, -1, 0, 0);
            PlayBuffer(SOUND_METEORITE01, NULL, 0);
        }
        Light[0] = -0.3f;
        Light[1] = -0.3f;
        Light[2] = -0.2f;
        AddTerrainLight(c->Object.Position[0], c->Object.Position[1], Light, 16, PrimaryTerrainLight);
    }

    if (World == WD_10HEAVEN && rand() % 10 == 0)
    {
        p[0] = (float)((double)(rand() % 5000 - 2500) + Hero->Object.Position[0]);
        p[1] = (float)((double)(rand() % 5000 - 2500) + Hero->Object.Position[1]);
        p[2] = Hero->Object.Position[2] - 1000.f;
        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = 0.f;
        Light[0] = 1.f;
        Light[1] = 1.f;
        Light[2] = 1.f;
        CreateEffect(0x47E, p, Angle, Light, 0, NULL, -1, 0, 0);
    }

    // Hero's tile, once: decides the world 7 spawn, the turn at 180 and the 0xB8 sound. The
    // products go from the x87 stack straight to __ftol (double); y is converted before x (0x004FC840).
    int y = (int)((double)Hero->Object.Position[1] * 0.01f);
    int x = (int)((double)Hero->Object.Position[0] * 0.01f);
    int HeroIndex = TERRAIN_INDEX_REPEAT(x, y);

    for (int i = 0; i < MAX_BOIDS; i++)
    {
        // Limit per world on each iteration (0x004FC872): 40 in 7, 13 in 10, 5 in the others.
        int CurrentWorld = World;
        if (CurrentWorld != WD_7ATLANSE)
        {
            if (CurrentWorld == WD_10HEAVEN)
            {
                if (i >= 13)
                {
                    break;
                }
            }
            else if (i >= 5)
            {
                break;
            }
        }

        OBJECT* o = &Boids[i];

        // Sound of the iteration: the original pushes the arguments in each branch and jumps to a single CALL
        // (0x004FD667).
        int SoundBuffer;
        OBJECT* SoundObject;

        if (!o->Live)
        {
            if (EnableEvent)
            {
                // No memset; with rand() different from 0 the boid stays dead.
                if (rand() % 300 == 0)
                {
                    o->Live = true;     // before the CALL (0x004FC8D5)
                    LoadMonsterAssets(31);
                    o->Type = 0x12D;
                    int Random = rand() % 3;
                    o->Alpha = 1.f;
                    o->AlphaTarget = 1.f;
                    o->Velocity = 0.5f;
                    o->LightEnable = true;
                    o->AlphaEnable = false;
                    o->SubType = 0;
                    o->HiddenMesh = -1;
                    o->BlendMesh = -1;
                    o->Scale = (float)(Random + 6) * 0.1f;
                    o->LifeTime = rand() % 128 + 128;     // LifeTime in 5.2
                    int RandomTimer = rand() % 10;
                    o->Angle[0] = 0.f;
                    o->Angle[1] = 0.f;
                    o->Angle[2] = -90.f;
                    o->Timer = (float)RandomTimer * 0.1f;
                    if (EnableEvent == 3)
                    {
                        o->SubType = 1;
                    }
                    o->Position[0] = (float)((double)(rand() % 600 - 100) + Hero->Object.Position[0]);
                    o->Position[1] = (float)((double)(rand() % 400 + 200) + Hero->Object.Position[1]);
                    o->Position[2] = Hero->Object.Position[2] + 300.f;
                }
            }
            else if (CurrentWorld == WD_0LORENCIA || CurrentWorld == WD_1DUNGEON || CurrentWorld == WD_3NORIA || CurrentWorld == WD_4LOSTTOWER
                || CurrentWorld == WD_10HEAVEN
                || (CurrentWorld == WD_7ATLANSE && (TerrainWall[HeroIndex] == 0 || TerrainWall[HeroIndex] == 2))
                || (CurrentWorld != WD_7ATLANSE && CurrentWorld >= WD_11BLOODCASTLE1 && CurrentWorld <= WD_11BLOODCASTLE1 + 5))
            {
                memset(o, 0, sizeof(OBJECT));   // REP STOSD, 0x6F dwords
                o->Live = true;
                o->Velocity = 1.f;
                o->LightEnable = true;
                o->LifeTime = 0;
                o->SubType = 0;
                o->Light[0] = 0.5f;
                o->Light[1] = 0.5f;
                o->Light[2] = 0.5f;
                o->Alpha = 0.f;
                o->AlphaTarget = 1.f;
                o->Gravity = 13.f;            // Gravity in 5.2: maximum turn of MoveBoid
                o->AI = 0;
                o->CurrentAction = 0;

                if (CurrentWorld == WD_0LORENCIA)
                {
                    o->Type = 0xAE;
                }
                else if (CurrentWorld == WD_1DUNGEON || CurrentWorld == WD_4LOSTTOWER)
                {
                    o->Type = 0xB0;
                }
                else if (CurrentWorld == WD_3NORIA)
                {
                    o->Type = 0xAF;
                    o->Velocity = 0.3f;
                    o->LightEnable = false;
                    o->Light[0] = 1.f;
                    o->Light[1] = 1.f;
                    o->Light[2] = 1.f;
                }
                else if (CurrentWorld == WD_10HEAVEN)
                {
                    if (i < 3)
                    {
                        // 0x004FD69A (at the end of the function in the binary): the event bird 0x12D on top
                        // of what was written above, and the function ends here (RET 0x004FD7C7).
                        o->Live = true;
                        LoadMonsterAssets(31);
                        o->Type = 0x12D;
                        int Random = rand() % 3;
                        o->Alpha = 1.f;
                        o->AlphaTarget = 1.f;
                        o->Scale = (float)(Random + 6) * 0.05f;
                        o->Velocity = (float)(rand() % 10 + 10) * 0.02f;
                        int RandomTurn = rand() % 10;
                        o->LightEnable = true;
                        o->AlphaEnable = false;
                        o->SubType = 0;
                        o->CurrentAction = 7;
                        o->HiddenMesh = -1;
                        o->BlendMesh = -1;
                        o->Gravity = (float)(RandomTurn + 10) * 0.05f;
                        SetAction(o, 7);
                        o->Angle[0] = 0.f;
                        o->Angle[1] = 0.f;
                        o->Angle[2] = (float)(rand() % 360);
                        o->Position[0] = (float)((double)(rand() % 4000 - 2000) + Hero->Object.Position[0]);
                        o->Position[1] = (float)((double)(rand() % 4000 - 2000) + Hero->Object.Position[1]);
                        o->Position[2] = Hero->Object.Position[2] - 600.f;
                        return;
                    }
                    o->Type = 0x10A;
                    o->Velocity = 2.2f;
                    o->LightEnable = false;
                    o->LifeTime = 9600;
                    o->AI = 2;
                    o->Light[0] = 1.f;
                    o->Light[1] = 1.f;
                    o->Light[2] = 1.f;
                }
                else if (CurrentWorld == WD_7ATLANSE)
                {
                    // FCOMP 128 + TEST AH,0x1 + JZ (0x004FCB3B): less OR unordered continues; otherwise
                    // the boid dies and the function ends (0x004FD7C8). The product stays on the x87 stack.
                    double HeroY = (double)Hero->Object.Position[1] * 0.01f;
                    if (!(HeroY < 128.f || HeroY != HeroY))
                    {
                        o->Live = false;
                        return;
                    }
                    o->Gravity = 15.f;
                    o->Type = 0xB6 + rand() % 2;
                    if (rand() % 100 < 90)
                    {
                        o->Velocity = 0.3f;
                    }
                    else
                    {
                        o->Velocity = 0.25f;
                    }
                    o->LightEnable = false;
                    o->Light[0] = 1.f;
                    o->Light[1] = 1.f;
                    o->Light[2] = 1.f;
                }
                else if (CurrentWorld >= WD_11BLOODCASTLE1 && CurrentWorld <= WD_11BLOODCASTLE1 + 5)
                {
                    o->Type = 0xB8;
                }

                // 0x004FCBA2 - common
                o->AlphaEnable = true;
                o->Scale = 0.8f;
                o->ShadowScale = 10.f;
                o->HiddenMesh = -1;
                o->BlendMesh = -1;
                o->Timer = (float)(rand() % 314) * 0.01f;
                o->Position[0] = (float)((double)(rand() % 1024 - 512) + Hero->Object.Position[0]);
                o->Position[1] = (float)((double)(rand() % 1024 - 512) + Hero->Object.Position[1]);
                o->Position[2] = Hero->Object.Position[2];
                if (o->Type == 0x10A)
                {
                    o->Position[2] = Hero->Object.Position[2];
                    // The 0x10A is only born in world 10: the version with SubType 3 is unreachable.
                    if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5)
                    {
                        CreateJoint(BITMAP_INVENTORY + 6, o->Position, o->Position, o->Angle, 3, o, 25.f, -1, 0);
                    }
                    else
                    {
                        CreateJoint(BITMAP_INVENTORY + 6, o->Position, o->Position, o->Angle, 1, o, 25.f, -1, 0);
                    }
                }
                else
                {
                    // The height goes from ST0 to a float (FSTP [ESP+0x24]) before the rand().
                    float Height = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
                    o->Position[2] = (float)((double)(rand() % 200 + 150) + Height);
                }
                o->Angle[0] = 0.f;
                o->Angle[1] = 0.f;
                o->Angle[2] = 0.f;
                if (o->Type == 0x10A)
                {
                    o->Angle[2] = (float)(rand() % 360);
                }
            }

            if (!o->Live)   // 0x004FCD0B
            {
                continue;
            }
        }

        // ---- live boid (0x004FCD14) ----
        float AnimationSpeed = 1.f;
        BMD* b = &Models[o->Type];
        if (o->Type == 0x12D)
        {
            AnimationSpeed = 0.5f;
        }

        if (EnableEvent && o->Type == 0x12D)
        {
            SetAction(o, 7);
            b->CurrentAction = o->CurrentAction;
            b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, AnimationSpeed, o->Position, o->Angle);
            AngleMatrix(o->Angle, o->Matrix);
            p[0] = o->Scale * 40.f;
            p[1] = 0.f;
            p[2] = 0.f;
            VectorRotate(p, o->Matrix, Out);
            o->Position[0] = Out[0] + o->Position[0];
            o->Position[1] = Out[1] + o->Position[1];
            o->Position[2] = Out[2] + o->Position[2];
            // The height stays on the x87 stack for the sum (double).
            o->Position[2] = (float)(RequestTerrainHeight(o->Position[0], o->Position[1]) + 300.f);
            // absf receives the sine rounded to float (FSTP [ESP]); the rest on the x87 stack.
            o->Position[2] = (float)((double)o->Position[2] - (double)absf((float)sin((double)o->Timer)) * 100.f + 100.f);
            o->LifeTime--;     // stored before the test (0x004FCE35)
            o->Timer = (float)((double)o->Scale * 0.05f + o->Timer);
            if (o->LifeTime <= 0)
            {
                o->Live = false;
            }
            if (rand() % 128 == 0)
            {
                SoundBuffer = 0x126;
                SoundObject = NULL;
                goto PlaySound;
            }
            goto AlphaStep;
        }

        b->CurrentAction = o->CurrentAction;
        b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, AnimationSpeed, o->Position, o->Angle);

        if (o->Type == 0xAE || o->Type == 0xB8)
        {
            // 0x004FD127 - eagle: states 0..3 in AI, four tests in sequence (the freshly
            // changed state already enters the next test in the same frame).
            if (o->AI == 0)
            {
                // Signed remainder (AND 0x80001FFF).
                if ((int)WorldTime % 8192 < 2048)
                {
                    // Differences, squares, sum and root on the x87 stack (double), without storing.
                    double dx = (double)o->Position[0] - Hero->Object.Position[0];
                    double dy = (double)o->Position[1] - Hero->Object.Position[1];
                    double Distance = sqrt(dy * dy + dx * dx);
                    // TEST AH,0x1 + JNZ (0x004FD180): less than 200 or NaN jumps; TEST AH,0x41 + JZ
                    // (0x004FD18D): only less than or equal to 400 enters.
                    if (!(Distance < 200.f || Distance != Distance) && Distance <= 400.f)
                    {
                        o->AI = 1;
                    }
                }
                o->Velocity = 1.f;
                // FST: the new Z stays on the x87 stack for the two tests.
                double z = (double)(rand() % 16 - 8) + o->Position[2];
                o->Position[2] = (float)z;
                // TEST AH,0x1 + JZ (0x004FD1D1): less OR unordered goes up.
                if (z < 200.f || z != z)
                {
                    o->Direction[2] = 10.f;
                }
                // TEST AH,0x41 + JNZ (0x004FD1EC): only the ordered greater goes down.
                else if (z > 600.f)
                {
                    o->Direction[2] = -10.f;
                }
            }
            if (o->AI == 1)
            {
                o->Direction[2] = -20.f;    // stored before the CALL
                double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                // TEST AH,0x41 + JNZ (0x004FD222): only the ordered greater enters.
                if (Height > o->Position[2])
                {
                    o->AI = 3;
                    o->Velocity = 1.1f;
                    o->Direction[2] = 20.f;
                    o->CurrentAction = 0;
                }
            }
            if (o->AI == 2)
            {
                // Hero's action as BYTE (JNC, unsigned).
                if (Hero->Object.CurrentAction >= 13 || rand() % 256 == 0)
                {
                    o->AI = 3;
                    o->Velocity = 1.1f;
                    o->Direction[2] = 20.f;
                    o->CurrentAction = 0;
                }
            }
            if (o->AI == 3)
            {
                o->Position[2] = (float)((double)(rand() % 16 - 8) + o->Position[2]);
                // FST: the test uses the value still on the x87 stack.
                double Velocity = (double)o->Velocity - 0.005f;
                o->Velocity = (float)Velocity;
                // TEST AH,0x41 + JZ (0x004FD2DD): only greater than 1 continues; NaN goes back to state 0.
                if (!(Velocity > 1.f))
                {
                    o->AI = 0;
                }
            }
        }
        else if (o->Type == 0xB0)
        {
            o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
            o->Position[2] = (float)((double)o->Position[2] - (double)absf((float)sin((double)o->Timer)) * 150.f + 350.f);
            o->Timer = o->Timer + 0.2f;
        }
        else if (o->Type == 0xAF)
        {
            if (rand() % 32 == 0)
            {
                o->Angle[2] = (float)(rand() % 360);
                o->Direction[2] = (float)(rand() % 15 - 7);
            }
            // The RequestTerrainHeight arguments are read before Direction[2] is stored.
            float PositionX = o->Position[0];
            float PositionY = o->Position[1];
            o->Direction[2] = (float)((double)(rand() % 15 - 7) * 0.2f + o->Direction[2]);
            // The height stays on the x87 stack for the two tests (FLD ST0).
            double Height = RequestTerrainHeight(PositionX, PositionY);
            // TEST AH,0x41 + JNZ (0x004FCFBF): only the ordered greater enters.
            if (Height + 50.f > o->Position[2])
            {
                o->Direction[2] = (float)((double)o->Direction[2] * 0.8f + 1.f);
            }
            // TEST AH,0x1 + JZ (0x004FCFE7): less OR unordered enters.
            double Ceiling = Height + 300.f;
            if (Ceiling < o->Position[2] || Ceiling != Ceiling)
            {
                o->Direction[2] = (float)((double)o->Direction[2] * 0.8f - 1.f);
            }
            o->Position[2] = (float)((double)(rand() % 15 - 7) * 0.3f + o->Position[2]);
        }
        else if (o->Type == 0x10A)
        {
            // The sine comes out first and stays on the x87 stack while the phases are built as integers.
            double Sin = sin((double)o->Angle[2]);
            int PhaseA = Frame + i * 5161 + 17732;
            int PhaseB = Frame + i * 41273 + 34571;
            o->Position[0] = (float)(Sin * o->Velocity + o->Position[0]);
            o->Position[1] = (float)((double)o->Position[1] - cos((double)o->Angle[2]) * o->Velocity);
            // FILD of the integer phase (without passing through float).
            o->Angle[2] = (float)(sin((double)PhaseA * 0.0003f) * cos((double)PhaseB * 0.0003f) * 0.01f + o->Angle[2]);
            double dx = (double)o->Position[0] - Hero->Object.Position[0];
            double dy = (double)o->Position[1] - Hero->Object.Position[1];
            double Distance = sqrt(dy * dy + dx * dx);
            // TEST AH,0x1 + JNZ (0x004FD0E5): less OR unordered survives.
            if (!(Distance < 1500.f || Distance != Distance))
            {
                o->Live = false;
            }
            if (rand() % 5120 == 0)
            {
                o->Live = false;
            }
            // Unreachable in practice (the 0x10A is only born in world 10).
            if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5 && o->LifeTime <= 0)
            {
                o->Live = false;
            }
        }

        // 0x004FD2E6 - common to the branches above; state 2 (the 0x10A) moves only along the curve.
        if (o->AI != 2)
        {
            if (o->Type != 0xAF || rand() % 4 == 0)
            {
                MoveBoid(o, i, Boids, MAX_BOIDS);
            }
            AngleMatrix(o->Angle, o->Matrix);

            if (World == WD_7ATLANSE)
            {
                // TEST AH,0x1 + JZ (0x004FD355): less OR unordered.
                if (o->Timer < 5.f || o->Timer != o->Timer)
                {
                    if (i < 35)
                    {
                        int Random = rand() % 16 + 8;
                        p[1] = 0.f;
                        p[2] = o->Direction[2];
                        o->Gravity = 15.f;
                        p[0] = (float)Random * o->Velocity;
                    }
                    else
                    {
                        int Random = rand() % 16 + 16;
                        p[1] = 0.f;
                        p[2] = o->Direction[2];
                        o->Gravity = 15.f;
                        p[0] = (float)Random * o->Velocity;
                    }
                }
                else
                {
                    int Random = rand() % 32 + 32;
                    p[1] = 0.f;
                    p[2] = o->Direction[2];
                    o->Gravity = 5.f;
                    p[0] = (float)Random * o->Velocity;
                }
                // FST: the test uses the value still on the x87 stack.
                double Timer = (double)o->Timer + 0.1f;
                o->Timer = (float)Timer;
                // TEST AH,0x1 + JNZ (0x004FD44C): only the ordered greater or equal zeroes.
                if (!(Timer < 10.f || Timer != Timer))
                {
                    o->Timer = 0.f;
                }
            }
            else
            {
                p[1] = 0.f;
                p[2] = o->Direction[2];
                p[0] = o->Velocity * 25.f;
            }

            VectorRotate(p, o->Matrix, Out);
            // x stays on the x87 stack (FST, not FSTP) until the distance; y passes through float ([ESP+0x18]) and is
            // copied to Position[1] before the FSTP of Position[2] (0x004FD4BB).
            double PositionX = (double)Out[0] + o->Position[0];
            float MaxDistance = 1500.f;
            o->Position[0] = (float)PositionX;
            float PositionY = Out[1] + o->Position[1];
            float PositionZ = Out[2] + o->Position[2];
            o->Position[1] = PositionY;
            o->Position[2] = PositionZ;
            o->Direction[0] = (float)((double)Out[0] * 3.f + PositionX);
            o->Direction[1] = (float)((double)Out[1] * 3.f + PositionY);
            double dx = PositionX - Hero->Object.Position[0];
            double dy = (double)PositionY - Hero->Object.Position[1];
            float Distance = (float)sqrt(dy * dy + dx * dx);    // FSTP [ESP+0x24]
            // The flags of the CMP Type,0x12D of 0x004FD495.
            if (o->Type == 0x12D)
            {
                MaxDistance = 4000.f;
            }
            else if (rand() % 512 == 0)
            {
                o->Live = false;
            }
            // TEST AH,0x1 + JNZ (0x004FD53B): less OR unordered survives.
            if (!(Distance < MaxDistance || Distance != Distance))
            {
                o->Live = false;
            }
        }

        // 0x004FD540 - turn at 180 in world 7 when the hero is on a tile 1 of TerrainWall.
        if (o->LifeTime <= 0 && World == WD_7ATLANSE && TerrainWall[HeroIndex] == 1)
        {
            // FST: the test and the - 360 use the value still on the x87 stack.
            double TurnAngle = (double)o->Angle[2] + 180.f;
            o->Angle[2] = (float)TurnAngle;
            // TEST AH,0x1 + JNZ (0x004FD574): only the ordered greater or equal turns back.
            if (!(TurnAngle < 360.f || TurnAngle != TurnAngle))
            {
                o->Angle[2] = (float)(TurnAngle - 360.f);
            }
            o->LifeTime = 10;
            o->SubType++;
        }
        if (o->SubType >= 2)
        {
            o->Live = false;
        }
        o->LifeTime--;

        {
            double dx = (double)o->Position[0] - Hero->Object.Position[0];
            double dy = (double)o->Position[1] - Hero->Object.Position[1];
            double Distance = sqrt(dy * dy + dx * dx);
            // TEST AH,0x1 + JZ (0x004FD5CC): less OR unordered plays the sounds.
            if (Distance < 600.f || Distance != Distance)
            {
                if (o->Type == 0xAE)
                {
                    if (rand() % 512 == 0)
                    {
                        PlayBuffer(SOUND_BIRD01, o, 0);  // own CALL (0x004FD5F6)
                    }
                    if (rand() % 512 == 0)
                    {
                        SoundBuffer = 0xD;
                        SoundObject = o;
                        goto PlaySound;
                    }
                }
                else if (o->Type == 0xB0)
                {
                    if (rand() % 256 == 0)
                    {
                        SoundBuffer = 0xE;
                        SoundObject = o;
                        goto PlaySound;
                    }
                }
                else if (o->Type == 0xB8)
                {
                    if (TerrainWall[HeroIndex] == 1 && rand() % 128 == 0)
                    {
                        SoundBuffer = 0x6D;
                        SoundObject = o;
                        goto PlaySound;
                    }
                }
            }
        }
        goto AlphaStep;

    PlaySound:
        PlayBuffer(SoundBuffer, SoundObject, 0);   // 0x004FD667
    AlphaStep:
        Alpha(o);   // 0x004FD66F
    }
}

// @ 0x004FD7E0 - draws the live fish in the view frustum (the result stays in o->Visible), with the
// shadow outside world 10 and types 0xBC / 0xBD. Angle[2] gets +90 only during the drawing, for
// every fish (alive or not).
void RenderFishs(void)
{
    // Only [0] and [1] are stored; [2] never (0x004FD8A0-0x004FD8C6).
    vec3_t Position;

    for (int i = 0; i < MAX_FISHS; i++)
    {
        OBJECT* o = &Fishs[i];

        o->Angle[2] += 90.f;

        if (o->Live)
        {
            // Each argument goes from the x87 stack straight to the argument's float (FSTP float ptr [ESP]).
            o->Visible = TestFrustrum2D(o->Position[0] * 0.01f, o->Position[1] * 0.01f, -20.f);
            if (o->Visible)
            {
                RenderObjectModel(o, 0, 0, 0);
                if (o->Type != 0xBC && o->Type != 0xBD && World != WD_10HEAVEN)
                {
                    EnableAlphaTest(true);
                    glColor4f(0.f, 0.f, 0.f, 0.2f);
                    BMD* b = &Models[o->Type];
                    Position[0] = o->Position[0];
                    Position[1] = o->Position[1];
                    // The height goes rounded straight to BodyOrigin[2], before [0] and [1].
                    b->BodyOrigin[2] = (float)RequestTerrainHeight(Position[0], Position[1]);
                    b->BodyOrigin[0] = Position[0];
                    b->BodyOrigin[1] = Position[1];
                    b->RenderBodyShadow(-1, -1);
                }
            }
        }

        o->Angle[2] -= 90.f;
    }
}

// @ 0x004FD900 - creates and moves the Fishs. Outside worlds 7 and 8 only the first 3.
void MoveFishs(void)
{
    vec3_t p;
    vec3_t Out;

    for (int i = 0; i < MAX_FISHS; i++)
    {
        OBJECT* o = &Fishs[i];

        // CMP ESI, &Fishs[3] (0x004FD924): jumps to the increment, not to the exit.
        if (World != WD_7ATLANSE && World != WD_8TARKAN && i >= 3)
        {
            continue;
        }

        if (!o->Live)
        {
            o->Position[0] = (float)((double)(rand() % 1024 - 512) + Hero->Object.Position[0]);
            o->Position[1] = (float)((double)(rand() % 1024 - 512) + Hero->Object.Position[1]);
            o->Position[2] = Hero->Object.Position[2];
            // The products go from the x87 stack straight to __ftol (double); y is converted before x
            // (0x004FD9B1), from the already-stored float.
            int y = (int)((double)o->Position[1] * 0.01f);
            int x = (int)((double)o->Position[0] * 0.01f);
            int Index = TERRAIN_INDEX_REPEAT(x, y);

            // Water: layer 5 in Lorencia; TerrainWall below 8 (JC, unsigned) in Dungeon and in
            // Stadium; 0 or 2 in Atlans and Tarkan. In the other worlds it does not create.
            bool Spawn;
            if (World == WD_0LORENCIA)
            {
                Spawn = (TerrainMappingLayer1[Index] == 5);
            }
            else if (World == WD_1DUNGEON || World == WD_6STADIUM)
            {
                Spawn = (TerrainWall[Index] < 8);
            }
            else if (World == WD_7ATLANSE || World == WD_8TARKAN)
            {
                Spawn = (TerrainWall[Index] == 0 || TerrainWall[Index] == 2);
            }
            else
            {
                Spawn = false;
            }

            if (Spawn)  // 0x004FDA3E
            {
                o->Light[0] = 0.5f;
                o->Light[1] = 0.5f;
                o->Light[2] = 0.5f;
                o->Live = true;
                o->Alpha = 0.f;
                o->AlphaTarget = 1.f;
                o->HiddenMesh = -1;
                o->Angle[0] = 0.f;
                o->Angle[1] = 0.f;
                o->Angle[2] = 0.f;
                o->LightEnable = true;
                o->AlphaEnable = true;
                o->SubType = 0;
                o->BlendMesh = -1;
                o->LifeTime = rand() % 128;            // LifeTime in 5.2
                int Random = rand() % 4 + 4;
                o->Gravity = 13.f;                    // Gravity in 5.2: maximum turn of MoveBoid
                o->FishSpawned = 1;
                float Scale = (float)Random * 0.1f;     // FSTP [ESP+0x10]
                o->Scale = Scale;

                switch (World)    // table 0x004FE13C
                {
                case WD_0LORENCIA:
                    o->Type = 0xB5;
                    o->AlphaTarget = (float)(rand() % 2 + 2) * 0.1f;
                    o->Velocity = 0.6f / o->Scale;
                    break;
                case WD_1DUNGEON:
                    o->Velocity = 0.6f / Scale;         // FDIV [ESP+0x10]
                    o->Type = 0xB1;
                    break;
                case WD_6STADIUM:
                    o->Velocity = 0.6f / Scale;
                    o->Type = 0xB2;
                    break;
                case WD_7ATLANSE:
                {
                    o->Scale = (float)(rand() % 2 + 8) * 0.1f;
                    // FCOMP 128 + TEST AH,0x1 + JZ (0x004FDC4D): less OR unordered is the near case. The
                    // product stays on the x87 stack.
                    double HeroY = (double)Hero->Object.Position[1] * 0.01f;
                    if (HeroY < 128.f || HeroY != HeroY)
                    {
                        int Kind = rand() % 4;
                        o->Velocity = 1.f / o->Scale;
                        o->Type = 0xB8 + Kind;
                        if (rand() % 2 != 0)
                        {
                            o->Gravity = 3.f;
                        }
                        else
                        {
                            o->Gravity = 2.f;
                        }
                    }
                    else
                    {
                        o->Type = 0xBC + rand() % 2;
                        // Always true: the type was just 0xBC or 0xBD.
                        if (o->Type == 0xBC || o->Type == 0xBD)
                        {
                            o->BlendMesh = 0;
                            o->BlendMeshLight = 1.f;
                        }
                        o->Velocity = 0.5f / o->Scale;
                        if (rand() % 2 == 0)
                        {
                            o->Gravity = 1.f;
                        }
                        else
                        {
                            o->Gravity = 2.f;
                        }
                    }
                    o->Timer = (float)(rand() % 32) * 0.1f;
                    // The height goes from ST0 to a float (FSTP [ESP+0x18]) before the rand().
                    float Height = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
                    o->Position[2] = (float)((double)(rand() % 150 + 50) + Height);
                    break;
                }
                case WD_8TARKAN:
                {
                    o->Type = 0xB3;
                    // FST stores Scale and the value continues extended on the x87 stack: the 2.5 / s divides by the
                    // extended value (FDIV ST0,ST1, 0x004FDBD5), not by the stored float - double.
                    double ScaleExt = (double)(rand() % 4 + 8) * 0.1f;
                    o->EyeLeft[0] = o->Position[0];
                    o->Gravity = 9.f;
                    o->LifeTime = 100;
                    o->EyeLeft[1] = o->Position[1];
                    o->EyeLeft[2] = o->Position[2];
                    o->Scale = (float)ScaleExt;
                    o->Velocity = (float)(2.5f / ScaleExt);
                    CreateJoint(BITMAP_JOINT_ENERGY, o->Position, o->Position, o->Angle, 4, o, 30.f, -1, 0);
                    break;
                }
                default:
                    // 2..5 and above 8: nothing (unreachable because of the filter above).
                    break;
                }
            }

            if (!o->Live)   // 0x004FDD63
            {
                continue;
            }
        }

        // ---- live fish (0x004FDD71) ----
        BMD* b = &Models[o->Type];
        b->CurrentAction = o->CurrentAction;
        // Speed goes rounded to the argument's float (FSTP [ESP]).
        b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, o->Velocity * 0.5f, o->Position, o->Angle);

        if (o->Type == 0xBC || o->Type == 0xBD)
        {
            o->BlendMeshLight = (float)(sin((double)o->Timer) * 0.4f + 0.5f);
            o->Timer = o->Timer + 0.1f;
        }

        // In the range 0xB5..0xBF (signed) always nothing; outside it, only with LifeTime > 0.
        if ((o->Type >= 0xB5 && o->Type <= 0xBF) || o->LifeTime > 0)
        {
            // A single CALL (0x004FDE1D); the branches only push the action.
            SetAction(o, (o->Type == 0xB2) ? 1 : 0);
            MoveBoid(o, i, Fishs, MAX_FISHS);
            AngleMatrix(o->Angle, o->Matrix);
            int Random = rand() % 4 + 6;
            p[1] = 0.f;
            p[2] = 0.f;
            p[0] = (float)Random * o->Velocity;
            VectorRotate(p, o->Matrix, Out);
            // FST into the copy + FSTP into the field: the same float.
            float PositionX = Out[0] + o->Position[0];
            o->Position[0] = PositionX;
            float PositionY = Out[1] + o->Position[1];
            o->Position[1] = PositionY;
            o->Position[2] = Out[2] + o->Position[2];
            if (World != WD_7ATLANSE)
            {
                o->Position[2] = (float)RequestTerrainHeight(PositionX, PositionY);
            }
            o->Direction[0] = (float)((double)Out[0] * 3.f + o->Position[0]);
            o->Direction[1] = (float)((double)Out[1] * 3.f + o->Position[1]);

            // y before x (0x004FDF10).
            int TileY = (int)((double)o->Position[1] * 0.01f);
            int TileX = (int)((double)o->Position[0] * 0.01f);
            int Index = TERRAIN_INDEX_REPEAT(TileX, TileY);

            // Left the water: the conditions jump to the iteration (0x004FE067) in this order; the 0xB5 in the water
            // and the 0xB1 below 8 still fall into the per-world tests. In 8 the limit is CL (the low byte
            // of World = 8). TerrainWall comparisons unsigned (JNC / JC).
            bool Turn;
            if (o->Type == 0xB5 && TerrainMappingLayer1[Index] != 5)
            {
                Turn = true;
            }
            else if (o->Type == 0xB1 && TerrainWall[Index] >= 8)
            {
                Turn = true;
            }
            else if (World == WD_7ATLANSE)
            {
                Turn = (TerrainWall[Index] == 1 || TerrainWall[Index] >= 8);
            }
            else if (World == WD_8TARKAN)
            {
                Turn = (TerrainWall[Index] == 1 || TerrainWall[Index] >= 8);
            }
            else
            {
                Turn = false;
            }

            if (Turn)   // 0x004FE067
            {
                // FST into the float copy + FSTP into the field; the test and the - 360 use the already-rounded copy
                // (FLD [ESP+0x10]), not the extended value.
                float TurnAngle = (float)((double)o->Angle[2] + 180.f);
                o->Angle[2] = TurnAngle;
                // TEST AH,0x1 + JNZ (0x004FE08C): only the ordered greater or equal turns back.
                if (!(TurnAngle < 360.f || TurnAngle != TurnAngle))
                {
                    o->Angle[2] = TurnAngle - 360.f;
                }
                o->SubType = o->SubType + 1;
            }
            else if (o->SubType > 0)    // 0x004FDF81
            {
                o->SubType = o->SubType - 1;
            }

            if (o->SubType >= 2)
            {
                o->Live = false;
            }

            if (o->Type == 0xB3)
            {
                o->EyeLeft[0] = o->Position[0];
                o->EyeLeft[1] = o->Position[1];
                o->EyeLeft[2] = o->Position[2];
            }

            // Differences, squares, sum and root on the x87 stack (double), without storing; the root stays for
            // the two tests.
            double dx = (double)o->Position[0] - Hero->Object.Position[0];
            double dy = (double)o->Position[1] - Hero->Object.Position[1];
            double Distance = sqrt(dy * dy + dx * dx);
            // TEST AH,0x1 + JNZ (0x004FDFF9): less OR unordered survives.
            if (!(Distance < 1500.f || Distance != Distance))
            {
                o->Live = false;
            }
            // TEST AH,0x1 + JZ (0x004FE00D): less OR unordered.
            if ((Distance < 600.f || Distance != Distance) && o->Type == 0xB1)
            {
                if (rand() % 256 == 0)
                {
                    PlayBuffer(SOUND_RAT01, o, 0);
                }
            }
        }
        else
        {
            SetAction(o, 0);    // 0x004FE0B3
        }

        // 0x004FE0BB
        o->LifeTime--;
        if (o->LifeTime <= 0 && o->Type != 0xB2 && rand() % 64 == 0)
        {
            o->LifeTime = rand() % 128;
        }

        Alpha(o);
    }
}
