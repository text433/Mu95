// ZzzEffectFireLeave.cpp - the leaves / rain drops of the weather (Leaves). Module of the 0.97d binary between
// ZzzEffectBlurSpark (CreateFire 0x0046AE70, skull 0x0046B080) and ZzzEffectJoint (CreateJoint
// 0x0046BEC0); the lower boundary was not checked. In 5.2 RenderLeaves / MoveLeaves are in
// ZzzEffectFireLeave.cpp - hence the name.
//
// Ported in this file:
//   0x0046B1F0  RenderLeaves (Ghidra and 5.2 name)
//   0x0046B300  MoveLeaves   (Ghidra and 5.2 name)
//
// RenderLeaves: EnableAlphaTest 0x0050C580, EnableAlphaBlend 0x0050C610, BindTexture 0x0050C380,
// RenderSprite 0x0050CC10 and RenderPlane3D 0x0050CB10 (ZzzOpenglUtil), AngleMatrix 0x004F5340
// (ZzzMathLib); OpenGL via the IAT: glColor3f 0x0054D334 (a slot the SpdMu97x DLL swaps,
// SPD_GL_COLOR_FIX), glPushMatrix 0x0054D2DC, glTranslatef 0x0054D35C, glPopMatrix 0x0054D2E0.
//
// MoveLeaves: rand 0x0053D633 and __ftol 0x0053D6A8 (CRT), AngleMatrix 0x004F5340 / VectorRotate
// 0x004F5640 (ZzzMathLib), RequestTerrainHeight 0x004F2A90 (ZzzLodTerrain), CreateParticle 0x004731A0
// (ZzzEffectParticle).
//
// Globals: Leaves 0x08159E98 (PARTICLE[200], stride 0x70; RenderLeaves walks with the pointer at Scale,
// +0x0C, from 0x08159EA4 to 0x0815F624; MoveLeaves at Light[1], +0x2C, starting at 0x08159EC4),
// World 0x005557B8, WorldTime 0x05D9B46C, Hero 0x08033C40, CameraPosition 0x088A35F4 (only
// [1]), RainTarget 0x08173E48, RainCurrent 0x08173E4C and the unnamed DAT_00554BC0 / DAT_08173E50 /
// DAT_08173E54 (globals.h).
//
// Constants: types (texture / particle) 0x64 (leaf), 0x65 (large Devias leaf), 0x66 (drop:
// plane 1 x 20), 0x67 / 0x68 (particles of the drop on the ground) - names not checked, left raw. Floats
// from .rdata: 0.001f (0x0054D500) and 0.0005f / 50.f (0x0054DA30 / 0x0054D598) the sine phases; -0.1f
// (0x0054D9BC), 400.f (0x0054D838) and 3.2f (0x0054DA2C) the Velocity[0] of the leaf; 0.1f (0x0054D4F4) and
// 0.02f (0x0054D904) the drift steps; 10.f (0x0054D488) the drop above the ground; 0.05f (0x0054D85C) the
// fade on the ground; 200000.f (0x0054DA28) the square of the maximum distance to the starting point.

#include "stdafx.h"


// @ 0x0046B1F0 - draws the live leaves / drops of Leaves: sprite in Devias, rotated plane in the rest.
void RenderLeaves(void)
{
    float Matrix[3][4];

    if (World == WD_2DEVIAS || World == WD_7ATLANSE || World == WD_10HEAVEN)
    {
        EnableAlphaBlend();
    }
    else
    {
        EnableAlphaTest(true);
    }

    glColor3f(1.f, 1.f, 1.f);

    for (int i = 0; i < MAX_LEAVES; i++)
    {
        PARTICLE* o = &Leaves[i];
        if (!o->Live)
        {
            continue;
        }

        BindTexture(o->Type);

        // World is re-read for each leaf (0x0046B255).
        if (World == WD_2DEVIAS)
        {
            // Scale is read once and pushed twice; the original also stores it in a frame slot
            // (0x0046B27C) that nobody reads - the local copy below.
            float Scale = o->Scale;
            RenderSprite(o->Type, o->Position, Scale, Scale, o->Light, 0.f, 0.f, 0.f, 1.f, 1.f);
        }
        else
        {
            glPushMatrix();
            glTranslatef(o->Position[0], o->Position[1], o->Position[2]);
            AngleMatrix(o->Angle, Matrix);
            // A single CALL (0x0046B2DB); the branches only push the measurements.
            if (o->Type == 0x66)
            {
                RenderPlane3D(1.f, 20.f, Matrix);
            }
            else
            {
                RenderPlane3D(3.f, 3.f, Matrix);
            }
            glPopMatrix();
        }
    }
}

// @ 0x0046B300 - creates and moves the leaves / drops of Leaves according to the world (80 entries; 200 in world 9).
//
// The binary exits with AL = 1 (0x0046BEA5 / 0x0046BEB1), but the only caller (MoveMainScene,
// 0x00520487) does not read it: void.
void MoveLeaves(void)
{
    if (World == WD_10HEAVEN)
    {
        RainTarget = 100;
    }

    if (RainCurrent > RainTarget)
    {
        RainCurrent--;
    }
    else if (RainCurrent < RainTarget)
    {
        RainCurrent++;
    }

    // Product and sine on the x87 stack until __ftol (double).
    DAT_00554BC0 = ((int)sin((double)WorldTime * 0.001f) + 3) * 10;
    DAT_08173E50 = (int)sin((double)WorldTime * 0.0005f + 50.f) * 20;
    DAT_08173E54 = (DAT_08173E54 + 20) % 2000;

    // NEG / SBB / AND -120 / ADD 200 (0x0046B38F).
    int Count = (World == WD_9DEVILSQUARE) ? 200 : 80;

    for (int i = 0; i < Count; i++)
    {
        PARTICLE* o = &Leaves[i];
        int CurrentWorld = World;    // EDI, re-read on every iteration (0x0046B3BF)

        if (!o->Live)
        {
            o->Light[0] = 1.f;
            o->Light[1] = 1.f;
            o->Light[2] = 1.f;
            // Before knowing the world (0x0046B3DE): outside the worlds handled below (and in world 10 with i
            // above the rain limit) the leaf stays alive with no new type or position, as in the original.
            o->Live = true;

            if (CurrentWorld == WD_9DEVILSQUARE)
            {
                o->Type = 0x66;
                // CMP ESI, &Leaves[300] (0x0046B3E8): with at most 200 iterations, always true; the
                // lower branch is unreachable and stays as in the binary.
                if (i < 300)
                {
                    o->Position[0] = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                    o->Position[1] = (float)((double)(rand() % 1400 - 500) + Hero->Object.Position[1]);
                    o->Position[2] = (float)((double)(rand() % 200 + 300) + Hero->Object.Position[2]);
                }
                else
                {
                    o->Position[0] = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                    // FILD / FADD / FISUB without storing in between (0x0046B4AD).
                    o->Position[1] = (float)((double)(rand() % 300 + 1000) + Hero->Object.Position[1] - (double)DAT_08173E54);
                    o->Position[2] = (float)((double)(rand() % 200 + 300) + Hero->Object.Position[2]);
                }

                if (rand() % 2 == 0)
                {
                    o->Angle[0] = (float)(-20 - rand() % 20);
                }
                else
                {
                    o->Angle[0] = (float)(-30 - rand() % 20 - DAT_08173E50);
                }
                o->Angle[1] = 0.f;
                o->Angle[2] = 0.f;

                vec3_t p;
                float Matrix[3][4];
                p[0] = 0.f;
                p[1] = 0.f;
                p[2] = -(float)(rand() % 40 + DAT_00554BC0);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(p, Matrix, o->Velocity);
            }
            else if (CurrentWorld == WD_0LORENCIA)
            {
                o->Type = 0x64;
                float x = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                float y = (float)((double)(rand() % 1400 - 500) + Hero->Object.Position[1]);
                // FST + FSTP (0x0046B62C): Position[2] and StartPosition[2] receive the same float.
                double z = (double)(rand() % 300 + 50) + Hero->Object.Position[2];
                o->Position[0] = x;
                o->Position[1] = y;
                o->StartPosition[0] = x;
                o->StartPosition[1] = y;
                o->Position[2] = (float)z;
                o->StartPosition[2] = (float)z;

                // FST stores and leaves v on the x87 stack (double): 3.2 - v uses the extended value.
                double v = (double)(rand() % 64 + 64) * -0.1f;
                o->Velocity[0] = (float)v;
                // TEST AH,0x41 + JNZ (0x0046B669): only the ordered greater-than enters, like the > here.
                if ((double)CameraPosition[1] + 400.f > y)
                {
                    o->Velocity[0] = (float)(3.2f - v);
                }
                o->Velocity[1] = (float)(rand() % 32 - 16) * 0.1f;
                o->Velocity[2] = (float)(rand() % 32 - 16) * 0.1f;
                o->TurningForce[0] = (float)(rand() % 16 - 8) * 0.1f;
                o->TurningForce[1] = (float)(rand() % 64 - 32) * 0.1f;
                o->TurningForce[2] = (float)(rand() % 16 - 8) * 0.1f;
            }
            else if (CurrentWorld == WD_10HEAVEN)
            {
                // Signed division by 100 (IMUL 0x51EB851F / SAR 5, 0x0046B742).
                if (i < RainCurrent * 200 / 100)
                {
                    o->Type = 0x66;
                    o->Position[0] = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                    o->Position[1] = (float)((double)(rand() % 1400 - 500) + Hero->Object.Position[1]);
                    // The height stays on the x87 stack while the Angle and the vector are stored (0x0046B801).
                    double z = (double)(rand() % 200 + 200) + Hero->Object.Position[2];
                    o->Angle[0] = -30.f;
                    o->Angle[1] = 0.f;
                    o->Angle[2] = 0.f;

                    vec3_t p;
                    float Matrix[3][4];
                    p[0] = 0.f;
                    p[1] = 0.f;
                    o->Position[2] = (float)z;
                    p[2] = -(float)(rand() % 24 + 20);
                    AngleMatrix(o->Angle, Matrix);
                    VectorRotate(p, Matrix, o->Velocity);
                }
            }
            else if (CurrentWorld == WD_2DEVIAS)
            {
                o->Type = 0x64;
                o->Scale = 5.f;
                if (rand() % 10 == 0)
                {
                    o->Type = 0x65;
                    o->Scale = 10.f;
                }
                o->Position[0] = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                o->Position[1] = (float)((double)(rand() % 1400 - 500) + Hero->Object.Position[1]);
                double z = (double)(rand() % 200 + 200) + Hero->Object.Position[2];
                o->Angle[0] = -30.f;
                o->Angle[1] = 0.f;
                o->Angle[2] = 0.f;

                vec3_t p;
                float Matrix[3][4];
                p[0] = 0.f;
                p[1] = 0.f;
                o->Position[2] = (float)z;
                p[2] = -(float)(rand() % 16 + 8);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(p, Matrix, o->Velocity);
            }
            else if (CurrentWorld == WD_3NORIA || CurrentWorld == WD_7ATLANSE)
            {
                // Copy of the world 0 block (another piece of code in the binary, 0x0046B970).
                o->Type = 0x64;
                float x = (float)((double)(rand() % 1600 - 800) + Hero->Object.Position[0]);
                float y = (float)((double)(rand() % 1400 - 500) + Hero->Object.Position[1]);
                double z = (double)(rand() % 300 + 50) + Hero->Object.Position[2];
                o->Position[0] = x;
                o->Position[1] = y;
                o->StartPosition[0] = x;
                o->StartPosition[1] = y;
                o->Position[2] = (float)z;
                o->StartPosition[2] = (float)z;

                double v = (double)(rand() % 64 + 64) * -0.1f;
                o->Velocity[0] = (float)v;
                // TEST AH,0x41 + JNZ (0x0046BA37).
                if ((double)CameraPosition[1] + 400.f > y)
                {
                    o->Velocity[0] = (float)(3.2f - v);
                }
                o->Velocity[1] = (float)(rand() % 32 - 16) * 0.1f;
                o->Velocity[2] = (float)(rand() % 32 - 16) * 0.1f;
                o->TurningForce[0] = (float)(rand() % 16 - 8) * 0.1f;
                o->TurningForce[1] = (float)(rand() % 64 - 32) * 0.1f;
                o->TurningForce[2] = (float)(rand() % 16 - 8) * 0.1f;
            }
            continue;
        }

        // ---- live leaf (0x0046BB0D) ----
        if (CurrentWorld == WD_9DEVILSQUARE)
        {
            o->Position[0] = o->Velocity[0] + o->Position[0];
            o->Position[1] = o->Velocity[1] + o->Position[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            // TEST AH,0x41 + JNZ (0x0046BB52): only the ordered greater-than enters.
            if (Height > o->Position[2])
            {
                o->Live = false;
                o->Position[2] = (float)(Height + 10.f);
                if (rand() % 4 == 0)
                {
                    CreateParticle(0x67, o->Position, o->Angle, o->Light, 0, 1.f, NULL);
                }
                else
                {
                    CreateParticle(0x68, o->Position, o->Angle, o->Light, 0, 1.f, NULL);
                }
            }
        }

        // 0x0046BBA9 - applies to every live world, including world 9 which just passed above (World
        // is re-read here).
        if (World != WD_0LORENCIA && World != WD_10HEAVEN)
        {
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            // TEST AH,0x1 + JNZ (0x0046BBD7): less-than OR unordered goes to the drift.
            if (!(Height < o->Position[2] || Height != Height))
            {
                o->Position[2] = (float)Height;
                // FST: L0 stays on the x87 stack for the test.
                double Light0 = (double)o->Light[0] - 0.05f;
                o->Light[0] = (float)Light0;
                o->Light[1] -= 0.05f;
                o->Light[2] -= 0.05f;
                // TEST AH,0x41 + JZ (0x0046BC09): stays alive only with L0 > 0 (NaN kills).
                if (!(Light0 > 0.f))
                {
                    o->Live = false;
                }
            }
            else
            {
                o->Velocity[0] = (float)((double)(rand() % 16 - 8) * 0.1f + o->Velocity[0]);
                o->Velocity[1] = (float)((double)(rand() % 16 - 8) * 0.1f + o->Velocity[1]);
                // FST: Velocity[2] stays on the x87 stack and is added directly to Position[2].
                double Velocity2 = (double)(rand() % 16 - 8) * 0.1f + o->Velocity[2];
                o->Velocity[2] = (float)Velocity2;
                o->Position[0] = o->Position[0] + o->Velocity[0];
                o->Position[1] = o->Velocity[1] + o->Position[1];
                o->Position[2] = (float)(Velocity2 + o->Position[2]);
            }
        }
        else if (o->Type == 0x66)
        {
            // Worlds 0 and 10: the drop falls.
            o->Position[0] = o->Velocity[0] + o->Position[0];
            o->Position[1] = o->Velocity[1] + o->Position[1];
            o->Position[2] = o->Velocity[2] + o->Position[2];
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            // TEST AH,0x41 + JNZ (0x0046BCF3).
            if (Height > o->Position[2])
            {
                o->Live = false;
                o->Position[2] = (float)(Height + 10.f);
                if (World != WD_10HEAVEN)
                {
                    CreateParticle(0x67, o->Position, o->Angle, o->Light, 0, 1.f, NULL);
                }
            }
        }
        else
        {
            // Worlds 0 and 10, leaf: drifts and rotates.
            o->Velocity[0] = (float)((double)(rand() % 16 - 8) * 0.1f + o->Velocity[0]);
            o->Velocity[1] = (float)((double)(rand() % 16 - 8) * 0.1f + o->Velocity[1]);
            double Velocity2 = (double)(rand() % 16 - 8) * 0.1f + o->Velocity[2];
            o->Velocity[2] = (float)Velocity2;
            o->Position[0] = o->Position[0] + o->Velocity[0];
            o->Position[1] = o->Velocity[1] + o->Position[1];
            o->Position[2] = (float)(Velocity2 + o->Position[2]);

            o->TurningForce[0] = (float)((double)(rand() % 8 - 4) * 0.02f + o->TurningForce[0]);
            o->TurningForce[1] = (float)((double)(rand() % 16 - 8) * 0.02f + o->TurningForce[1]);
            double TurningForce2 = (double)(rand() % 8 - 4) * 0.02f + o->TurningForce[2];
            o->TurningForce[2] = (float)TurningForce2;
            o->Angle[0] = o->TurningForce[0] + o->Angle[0];
            o->Angle[1] = o->TurningForce[1] + o->Angle[1];
            o->Angle[2] = (float)(TurningForce2 + o->Angle[2]);

            // Square of the distance to the starting point, all on the x87 stack, no root; order of the sums
            // of the instructions (0x0046BE52): (dz * dz + dy * dy) + dx * dx.
            double dx = (double)o->StartPosition[0] - o->Position[0];
            double dy = (double)o->StartPosition[1] - o->Position[1];
            double dz = (double)o->StartPosition[2] - o->Position[2];
            double Distance = (dz * dz + dy * dy) + dx * dx;
            // TEST AH,0x1 + JNZ (0x0046BE85): less-than OR unordered stays alive.
            if (!(Distance < 200000.f || Distance != Distance))
            {
                o->Live = false;
            }
        }
    }
}
